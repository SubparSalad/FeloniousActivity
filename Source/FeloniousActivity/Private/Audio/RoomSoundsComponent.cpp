#include "Audio/RoomSoundsComponent.h"

#include "Audio/SoundscapeRow.h"
#include "Components/AudioComponent.h"
#include "Core/GameRulesRow.h"
#include "Day/GameClockComponent.h"
#include "Debug/DebugRoom.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Interact/StudioDoor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "TimerManager.h"
#include "UI/Captions.h"

namespace RoomSoundsPlayer
{
	constexpr float StepSeconds = 1.f;
	constexpr int32 MostHeard = 64;
	// A loaded room and a joining player are told of every change there ever was, all at once. Hands are heard after that.
	constexpr double SettleSeconds = 2.0;

	// Data is always in packaged builds (Config/DefaultGame.ini).
	UDataTable* Load(const TCHAR* Name)
	{
		return LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Name, Name));
	}

	AActor* Tagged(UWorld* World, FName Tag)
	{
		for (TActorIterator<AActor> Actor(World); Actor; ++Actor)
		{
			if (Actor->ActorHasTag(Tag))
			{
				return *Actor;
			}
		}
		return nullptr;
	}

	USoundAttenuation* MakeReach(UObject* Outer, float NearCm, float FadeCm)
	{
		USoundAttenuation* Reach = NewObject<USoundAttenuation>(Outer);
		Reach->Attenuation.bAttenuate = true;
		Reach->Attenuation.bSpatialize = true;
		Reach->Attenuation.AttenuationShapeExtents = FVector(NearCm, 0.f, 0.f);
		Reach->Attenuation.FalloffDistance = FadeCm;
		return Reach;
	}
}

URoomSoundsComponent::URoomSoundsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

URoomSoundsComponent* URoomSoundsComponent::Find(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* Game = World ? World->GetGameState() : nullptr;
	return Game ? Game->FindComponentByClass<URoomSoundsComponent>() : nullptr;
}

void URoomSoundsComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetWorld()->GetNetMode() == NM_DedicatedServer)
	{
		return; // nobody listens there
	}
	const UDataTable* GameRules = RoomSoundsPlayer::Load(TEXT("DT_GameRules"));
	const FGameRulesRow* Game = GameRules ? GameRules->FindRow<FGameRulesRow>(TEXT("VersionOne"), TEXT("RoomSounds")) : nullptr;
	URoomSoundBook* New = NewObject<URoomSoundBook>(this);
	if (!Game || !New->SetUp(RoomSoundsPlayer::Load(TEXT("DT_Soundscape")), RoomSoundsPlayer::Load(TEXT("DT_SoundRules")),
		RoomSoundsPlayer::Load(TEXT("DT_HandSounds")), URoomSoundSet::Load(),
		Game->DemoVersion, FPlatformTime::Cycles()))
	{
		UE_LOG(LogTemp, Warning, TEXT("RoomSounds: silent, because a sound table is missing. Run Tools/build-sounds.py."));
		return;
	}
	Book = New;

	const FString Folder = FPaths::ProjectDir() / TEXT("LocalAudio/Room");
	TArray<FString> Files;
	if (!FParse::Param(FCommandLine::Get(), TEXT("NoRecordings")))
	{
		IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.wav")), true, false);
	}
	for (FString& File : Files)
	{
		File = FPaths::GetBaseFilename(File);
	}
	Book->SetRecordings(Folder, Files);

	const FSoundRulesRow& Rules = *Book->GetRules();
	BackgroundReach = RoomSoundsPlayer::MakeReach(this, Rules.BackgroundNearCm, Rules.BackgroundFadeCm);
	HandReach = RoomSoundsPlayer::MakeReach(this, Rules.HandNearCm, Rules.HandFadeCm);
	GetWorld()->GetTimerManager().SetTimer(StepTimer, this, &URoomSoundsComponent::Step, RoomSoundsPlayer::StepSeconds, true, 0.f);
}

void URoomSoundsComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	for (const TPair<FName, TObjectPtr<UAudioComponent>>& Pair : Running)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Stop();
		}
	}
	Running.Empty();
	GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(Reason);
}

FSoundRoom URoomSoundsComponent::Room() const
{
	FSoundRoom Now;
	if (const UGameClockComponent* Clock = GetOwner()->FindComponentByClass<UGameClockComponent>())
	{
		constexpr int64 MinutesPerDay = 24 * 60;
		Now.Hour = static_cast<float>(Clock->GetMinute() % MinutesPerDay) / 60.f;
	}
	if (!Closet.IsValid() || !FrontDoor.IsValid())
	{
		Closet = Cast<AStudioDoor>(RoomSoundsPlayer::Tagged(GetWorld(), TEXT("Closet_Door")));
		FrontDoor = Cast<AStudioDoor>(RoomSoundsPlayer::Tagged(GetWorld(), TEXT("FrontDoor")));
	}
	Now.bClosetOpen = Closet.IsValid() && Closet->IsOpen();
	Now.bFrontDoorOpen = FrontDoor.IsValid() && FrontDoor->IsOpen();
	return Now;
}

bool URoomSoundsComponent::IsSettled() const
{
	return QuietUntil >= 0.0 && GetWorld()->GetTimeSeconds() >= QuietUntil;
}

void URoomSoundsComponent::Step()
{
	if (!Book)
	{
		return;
	}
	if (!IsSettled() && QuietUntil < 0.0 && GetWorld()->GetFirstPlayerController() && GetWorld()->GetFirstPlayerController()->GetPawn())
	{
		QuietUntil = GetWorld()->GetTimeSeconds() + RoomSoundsPlayer::SettleSeconds;
	}
	TArray<FRoomSound> Loops;
	TArray<FRoomSound> Spots;
	Book->Step(Room(), GetWorld()->GetTimeSeconds(), Loops, Spots);
	for (const FRoomSound& Loop : Loops)
	{
		SetLoop(Loop);
	}
	for (const FRoomSound& Spot : Spots)
	{
		PlaySpot(Spot);
	}
}

void URoomSoundsComponent::SetLoop(const FRoomSound& Loop)
{
	// Its thing is gone from the room, or the sound card is: start it again.
	if (Running.Contains(Loop.Row) && !IsValid(Running.FindRef(Loop.Row)))
	{
		Running.Remove(Loop.Row);
		Asked.Remove(Loop.Row);
	}
	if (Asked.FindRef(Loop.Row) == Loop.Volume)
	{
		return;
	}
	UAudioComponent* Playing = Running.FindRef(Loop.Row);
	if (Loop.Volume <= 0.f)
	{
		if (IsValid(Playing))
		{
			Playing->FadeOut(Loop.FadeSeconds, 0.f);
		}
		Running.Remove(Loop.Row);
		Asked.Remove(Loop.Row);
		return;
	}
	if (Loop.Ducks())
	{
		Ducking.Add(Loop.Row);
	}
	const float Volume = bDucked && Loop.Ducks() ? Loop.Volume * Book->GetRules()->DuckTo : Loop.Volume;
	if (Asked.Contains(Loop.Row))
	{
		if (IsValid(Playing))
		{
			Playing->AdjustVolume(Loop.FadeSeconds, Volume);
		}
		Asked.Add(Loop.Row, Loop.Volume);
		return;
	}

	AActor* Place = nullptr;
	if (!FindPlace(Loop, Place))
	{
		return; // asked again in a second: its level may still be loading
	}
	const FFoundSound Found = Book->Find(Loop, nullptr, true);
	Note(Loop, Found);
	if (!Found.Sound)
	{
		return;
	}
	Asked.Add(Loop.Row, Loop.Volume);
	// A random start, so two evenings don't sound the same. A recording has made its own.
	const float From = Found.bRecording ? 0.f : FMath::FRandRange(0.f, Found.Seconds);
	Playing = Place
		? UGameplayStatics::SpawnSoundAttached(Found.Sound, Place->GetRootComponent(), NAME_None, Place->GetComponentsBoundingBox().GetCenter(),
			FRotator::ZeroRotator, EAttachLocation::KeepWorldPosition, true, 1.f, 1.f, From, Loop.bUpClose ? HandReach : BackgroundReach)
		: UGameplayStatics::SpawnSound2D(this, Found.Sound, 1.f, 1.f, From);
	if (Playing) // null without sound
	{
		Playing->FadeIn(Loop.FadeSeconds, Volume, From);
		Running.Add(Loop.Row, Playing);
	}
}

void URoomSoundsComponent::PlaySpot(const FRoomSound& Spot)
{
	AActor* Place = nullptr;
	if (!FindPlace(Spot, Place))
	{
		return;
	}
	const FFoundSound Found = Book->Find(Spot, nullptr, false);
	Note(Spot, Found);
	if (Found.Sound)
	{
		StopLater(Place
			? UGameplayStatics::SpawnSoundAtLocation(this, Found.Sound, Place->GetComponentsBoundingBox().GetCenter(), FRotator::ZeroRotator,
				Spot.Volume, 1.f, 0.f, Spot.bUpClose ? HandReach : BackgroundReach)
			: UGameplayStatics::SpawnSound2D(this, Found.Sound, Spot.Volume), Found);
	}
}

bool URoomSoundsComponent::FindPlace(const FRoomSound& Sound, AActor*& OutPlace)
{
	if (Sound.Place == TEXT("Room"))
	{
		return true;
	}
	OutPlace = RoomSoundsPlayer::Tagged(GetWorld(), Sound.Place);
	if (!OutPlace)
	{
		Problems.Add(Sound.Row, FString::Printf(TEXT("%s isn't in the room"), *Sound.Place.ToString()));
	}
	return OutPlace != nullptr;
}

bool URoomSoundsComponent::PlayHand(FName Row, const FVector& Where)
{
	FRoomSound Sound;
	if (!Book || !Book->Hand(Row, Sound))
	{
		return false;
	}
	PlayAt(Sound, nullptr, Where);
	return true;
}

void URoomSoundsComponent::PlayWave(USoundBase* Wave, const FVector& Where)
{
	if (Book && Wave)
	{
		PlayAt(Book->HandOf(*Wave), Wave, Where);
	}
}

void URoomSoundsComponent::PlayAt(const FRoomSound& Sound, USoundBase* Made, const FVector& Where)
{
	if (!IsSettled())
	{
		++HeldBack;
		return;
	}
	const FFoundSound Found = Book->Find(Sound, Made, false);
	Note(Sound, Found);
	if (!Found.Sound)
	{
		return;
	}
	StopLater(UGameplayStatics::SpawnSoundAtLocation(this, Found.Sound, Where, FRotator::ZeroRotator, Sound.Volume, 1.f, 0.f,
		Sound.bUpClose ? HandReach : BackgroundReach), Found);
	if (Sound.IsCue())
	{
		Duck(Found.Seconds);
	}
}

void URoomSoundsComponent::StopLater(UAudioComponent* Playing, const FFoundSound& Found)
{
	if (Playing && Found.bRecording)
	{
		FTimerHandle Timer; // each sound has its own, and nobody needs it again
		GetWorld()->GetTimerManager().SetTimer(Timer, FTimerDelegate::CreateWeakLambda(Playing, [Playing] { Playing->Stop(); }),
			Found.Seconds + 0.25f, false);
	}
}

void URoomSoundsComponent::Duck(float Seconds)
{
	bDucked = true;
	const FSoundRulesRow& Rules = *Book->GetRules();
	for (const TPair<FName, TObjectPtr<UAudioComponent>>& Pair : Running)
	{
		if (IsValid(Pair.Value) && Ducking.Contains(Pair.Key))
		{
			Pair.Value->AdjustVolume(Rules.DuckInSeconds, Asked.FindRef(Pair.Key) * Rules.DuckTo);
		}
	}
	// A second buzz during the first keeps them down until that one is over too.
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.SetTimer(DuckTimer, this, &URoomSoundsComponent::EndDuck, FMath::Max3(Timers.GetTimerRemaining(DuckTimer), Seconds, 0.1f), false);
}

void URoomSoundsComponent::EndDuck()
{
	bDucked = false;
	for (const TPair<FName, TObjectPtr<UAudioComponent>>& Pair : Running)
	{
		if (IsValid(Pair.Value) && Ducking.Contains(Pair.Key))
		{
			Pair.Value->AdjustVolume(Book->GetRules()->DuckOutSeconds, Asked.FindRef(Pair.Key));
		}
	}
}

void URoomSoundsComponent::Note(const FRoomSound& Sound, const FFoundSound& Found)
{
	if (!Found.Sound)
	{
		Problems.Add(Sound.Row, FString::Printf(TEXT("no sound called %s"), *Found.File));
		return;
	}
	Problems.Remove(Sound.Row);
	++Counts.FindOrAdd(Sound.Row);
	if (Heard.Num() >= RoomSoundsPlayer::MostHeard)
	{
		Heard.RemoveAt(0);
	}
	Heard.Add({ Sound.Row, Found.File, Sound.Volume, Found.bRecording });
	if (UCaptionSubsystem* Captions = GetWorld()->GetSubsystem<UCaptionSubsystem>())
	{
		Captions->ShowSound(Sound.Row); // nothing for a sound without a caption
	}
}

namespace RoomSounds
{
	void Play(const UObject* WorldContext, FName Row, const FVector& Where)
	{
		if (URoomSoundsComponent* Room = URoomSoundsComponent::Find(WorldContext))
		{
			Room->PlayHand(Row, Where);
		}
	}

	void PlayFor(const AActor& Thing, const TCHAR* Row)
	{
		URoomSoundsComponent* Room = URoomSoundsComponent::Find(&Thing);
		// The last tag is the thing's name in the room (Tools/build-studio-level.py). A sealed bag has none.
		const FName Name = Thing.Tags.IsEmpty() ? FName() : Thing.Tags.Last();
		if (Room && !Room->PlayHand(FName(FString::Printf(TEXT("%s_%s"), Row, *Name.ToString())), Thing.GetActorLocation()))
		{
			Room->PlayHand(FName(Row), Thing.GetActorLocation());
		}
	}

	void PlayWave(const UObject* WorldContext, USoundBase* Wave, const FVector& Where)
	{
		if (URoomSoundsComponent* Room = URoomSoundsComponent::Find(WorldContext))
		{
			Room->PlayWave(Wave, Where);
		}
	}
}

#if FA_WITH_DEBUG_ROOM

namespace RoomSoundsDebug
{
	void Describe(const URoomSoundsComponent& Room, TArray<FString>& Lines)
	{
		TArray<FString> Running;
		for (const TPair<FName, float>& Pair : Room.GetRunning())
		{
			Running.Add(FString::Printf(TEXT("%s %.2f"), *Pair.Key.ToString(), Pair.Value));
		}
		Lines.Add(FString::Printf(TEXT("Background: %s"), Running.IsEmpty() ? TEXT("nothing") : *FString::Join(Running, TEXT(", "))));
		if (Room.GetBook())
		{
			Lines.Add(FString::Printf(TEXT("Recordings on this computer: %d"), Room.GetBook()->CountRecordings()));
		}
		TArray<FString> Last;
		const TArray<URoomSoundsComponent::FHeard>& Heard = Room.GetHeard();
		for (int32 Index = FMath::Max(0, Heard.Num() - 6); Index < Heard.Num(); ++Index)
		{
			Last.Add(Heard[Index].File + (Heard[Index].bRecording ? TEXT(" (recording)") : TEXT("")));
		}
		Lines.Add(FString::Printf(TEXT("Last heard: %s"), Last.IsEmpty() ? TEXT("nothing") : *FString::Join(Last, TEXT(", "))));
		for (const TPair<FName, FString>& Pair : Room.GetProblems())
		{
			Lines.Add(FString::Printf(TEXT("Silent: %s, %s"), *Pair.Key.ToString(), *Pair.Value));
		}
	}

	void PlaySound(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		URoomSoundsComponent* Room = URoomSoundsComponent::Find(&World);
		if (!Room)
		{
			FeloniousDebug::Say(Out, TEXT("This level has no room sounds."));
			return;
		}
		if (Args.Num() > 0)
		{
			const APlayerController* Player = World.GetFirstPlayerController();
			const FVector Where = Player && Player->GetPawn() ? Player->GetPawn()->GetActorLocation() : FVector::ZeroVector;
			FeloniousDebug::Say(Out, Room->PlayHand(FName(*Args[0]), Where) ? FString::Printf(TEXT("Played %s"), *Args[0])
				: FString::Printf(TEXT("DT_HandSounds has no row %s"), *Args[0]));
			return;
		}
		TArray<FString> Lines;
		Describe(*Room, Lines);
		for (const FString& Line : Lines)
		{
			FeloniousDebug::Say(Out, Line);
		}
	}

	void ShowSounds(UWorld& World, TArray<FString>& Lines)
	{
		if (const URoomSoundsComponent* Room = URoomSoundsComponent::Find(&World))
		{
			Describe(*Room, Lines);
		}
	}

	const FeloniousDebug::FCommand SoundsCommand(TEXT("fa.Sounds"),
		TEXT("What the room plays now, what was heard last and what is silent and why. With a row of DT_HandSounds it plays that one: fa.Sounds Snip"),
		&PlaySound);
	struct FSoundsReadout
	{
		FSoundsReadout() { FeloniousDebug::AddReadout(&ShowSounds); }
	} SoundsReadout;
}

#endif
