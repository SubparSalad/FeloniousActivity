// Listens to the room the way a test can: what runs at each hour, whether every sound in the tables is in the game, and
// what doors, lights, seeds and a buzz play.
// Run it in the game, without a window, in a game of its own (from the repository):
//   ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor-Cmd $PWD/FeloniousActivity.uproject /Game/FeloniousActivity/Maps/L_Studio -game -RenderOffscreen -nosound -unattended -ExecCmds="Automation RunTests FeloniousActivity.Sounds; Quit"
// Like that it proves what was decided, not that anything is heard. For that, leave out -nosound, put SDL_AUDIODRIVER=dummy in front so
// that no speaker plays it, and add -SoundTake=60: every loop must then have a voice, and a minute of the evening goes to Saved/Sounds/Evening.wav, with a phone buzz halfway. -NoRecordings plays only the sounds in the game.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/RoomSoundsComponent.h"
#include "Audio/SoundscapeRow.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Day/GameClockComponent.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interact/LightToggle.h"
#include "Interact/SeedBox.h"
#include "Interact/StudioDoor.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"

namespace SoundsPlay
{
	UWorld* World()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.WorldType == EWorldType::Game || Context.WorldType == EWorldType::PIE)
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	URoomSoundsComponent* Sounds() { return URoomSoundsComponent::Find(World()); }

	template <class T>
	T* Tagged(FName Tag)
	{
		for (TActorIterator<T> It(World()); It; ++It)
		{
			if (It->ActorHasTag(Tag))
			{
				return *It;
			}
		}
		return nullptr;
	}

	bool Ready()
	{
		return Sounds() && Sounds()->GetBook() && Sounds()->IsSettled() && Tagged<AStudioDoor>(TEXT("Closet_Door")) && Tagged<AStudioDoor>(TEXT("FrontDoor"))
			&& World()->GetFirstPlayerController() && World()->GetFirstPlayerController()->GetPawn();
	}

	void SetHour(int32 Hour)
	{
		UGameClockComponent* Clock = UGameClockComponent::Get(World());
		Clock->SetRunning(false);
		Clock->DebugSetMinute((Clock->GetMinute() / 1440 + 1) * 1440 + Hour * 60);
		Sounds()->Step();
	}

	FString Running()
	{
		TArray<FString> Names;
		for (const TPair<FName, float>& Pair : Sounds()->GetRunning())
		{
			Names.Add(Pair.Key.ToString());
		}
		Names.Sort();
		return FString::Join(Names, TEXT(" "));
	}

	float Loudness(FName Row) { return Sounds()->GetRunning().FindRef(Row); }

	template <class TRow>
	void ForVersionOne(const TCHAR* Table, TFunctionRef<void(FName, const TRow&)> Do)
	{
		const UDataTable* Rows = LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Table, Table));
		if (Rows)
		{
			Rows->ForeachRow<TRow>(TEXT("SoundsPlay"), [&Do](const FName& Name, const TRow& Row)
			{
				if (Row.Version == 1)
				{
					Do(Name, Row);
				}
			});
		}
	}

	struct FStep
	{
		float Wait = 0.f;
		TFunction<void()> Run;
		TFunction<bool()> When; // not before this, if it's there
	};
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FSoundSteps, FAutomationTestBase*, Test, TSharedRef<TArray<SoundsPlay::FStep>>, Steps);

bool FSoundSteps::Update()
{
	if (Steps->IsEmpty())
	{
		return true;
	}
	const double Waited = FPlatformTime::Seconds() - StartTime;
	if (!SoundsPlay::Ready())
	{
		if (Waited < 60.0)
		{
			return false;
		}
		Test->AddError(TEXT("The room has no sounds. Run it with -game on L_Studio, after Tools/build-sounds.py."));
		return true;
	}
	if (Waited < (*Steps)[0].Wait || ((*Steps)[0].When && !(*Steps)[0].When() && Waited < 40.0))
	{
		return false;
	}
	const SoundsPlay::FStep Step = (*Steps)[0];
	Steps->RemoveAt(0);
	Step.Run();
	StartTime = FPlatformTime::Seconds();
	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSoundsPlayTest, "FeloniousActivity.Sounds",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSoundsPlayTest::RunTest(const FString&)
{
	using SoundsPlay::ForVersionOne;
	using SoundsPlay::FStep;
	using SoundsPlay::Loudness;
	using SoundsPlay::Running;
	using SoundsPlay::SetHour;
	using SoundsPlay::Sounds;
	using SoundsPlay::Tagged;
	using SoundsPlay::World;
	const TSharedRef<TArray<FStep>> Steps = MakeShared<TArray<FStep>>();
	const auto Then = [Steps](float Wait, TFunction<void()> Run) { Steps->Add({ Wait, MoveTemp(Run), nullptr }); };
	const auto Once = [Steps](TFunction<bool()> When, TFunction<void()> Run) { Steps->Add({ 0.5f, MoveTemp(Run), MoveTemp(When) }); };
	const auto NotDucked = [] { return !Sounds()->IsDucked(); }; // the new day may bring a text or a knock of its own

	// The clock with your eyes shut.
	Then(1.f, [this] { SetHour(10); });
	Then(0.f, [this] { TestEqual(TEXT("at ten in the morning"), Running(), FString(TEXT("BuildingDay Hallway LampHum RoomTone StreetDay"))); });
	Then(0.f, [this] { SetHour(19); });
	Then(0.f, [this] { TestEqual(TEXT("at seven in the evening"), Running(), FString(TEXT("BuildingEvening Hallway LampHum Neighbor4C RoomTone StreetDay"))); });
	Then(0.f, [this] { SetHour(23); });
	Then(0.f, [this] { TestEqual(TEXT("at eleven at night"), Running(), FString(TEXT("BuildingNight Hallway LampHum RoomTone StreetNight"))); });

	// Everything the tables name is there to be heard.
	Then(0.f, [this]
	{
		int32 Hands = 0;
		ForVersionOne<FHandSoundRow>(TEXT("DT_HandSounds"), [this, &Hands](FName Row, const FHandSoundRow&)
		{
			++Hands;
			TestTrue(Row.ToString() + TEXT(" plays"), Sounds()->PlayHand(Row, FVector::ZeroVector) && Sounds()->TimesHeard(Row) > 0);
		});
		TestTrue(TEXT("The table of hand sounds is in the game"), Hands > 30);
		ForVersionOne<FSoundscapeRow>(TEXT("DT_Soundscape"), [this](FName Row, const FSoundscapeRow& Sound)
		{
			TestTrue(FString::Printf(TEXT("%s has its place, %s"), *Row.ToString(), *Sound.Place.ToString()),
				Sound.Place == TEXT("Room") || Tagged<AActor>(Sound.Place));
		});
		for (const TPair<FName, FString>& Pair : Sounds()->GetProblems())
		{
			AddError(FString::Printf(TEXT("%s is silent: %s"), *Pair.Key.ToString(), *Pair.Value));
		}
		const URoomSoundSet* Set = URoomSoundSet::Load();
		TestEqual(TEXT("volume groups"), Set ? Set->Classes.Num() : 0, 5);
	});

	// A door lets more in.
	Then(4.f, [this]
	{
		const float Hall = Loudness(TEXT("Hallway"));
		const float Lamp = Loudness(TEXT("LampHum"));
		AStudioDoor* Front = Tagged<AStudioDoor>(TEXT("FrontDoor"));
		AStudioDoor* Closet = Tagged<AStudioDoor>(TEXT("Closet_Door"));
		const bool bClosetWasOpen = Closet->IsOpen();
		TestFalse(TEXT("The front door starts shut"), Front->IsOpen());
		const int32 Creaks = Sounds()->GetHeard().Num();
		Front->Use(FVector::ZeroVector);
		Closet->Use(FVector::ZeroVector);
		Sounds()->Step();
		TestTrue(TEXT("The hallway is louder with the door open"), Loudness(TEXT("Hallway")) > 1.5f * Hall);
		TestTrue(TEXT("The lamp is louder with the closet open"), bClosetWasOpen ? Loudness(TEXT("LampHum")) < Lamp : Loudness(TEXT("LampHum")) > Lamp);
		TestTrue(TEXT("Both doors made a sound"), Sounds()->GetHeard().Num() >= FMath::Min(Creaks + 2, 64));
		Front->Use(FVector::ZeroVector);
		Closet->Use(FVector::ZeroVector);
		Sounds()->Step();
		TestEqual(TEXT("and as before when it's shut again"), Loudness(TEXT("Hallway")), Hall);
	});
	Then(0.f, [this]
	{
		const int32 On = Sounds()->TimesHeard(TEXT("LightSwitch_On"));
		const int32 Off = Sounds()->TimesHeard(TEXT("LightSwitch_Off"));
		TActorIterator<ALightToggle> Switch(World());
		if (TestTrue(TEXT("There is a light switch"), static_cast<bool>(Switch)))
		{
			Switch->Use(FVector::ZeroVector);
			Switch->Use(FVector::ZeroVector);
			TestTrue(TEXT("The switch clicks both ways"),
				Sounds()->TimesHeard(TEXT("LightSwitch_On")) == On + 1 && Sounds()->TimesHeard(TEXT("LightSwitch_Off")) == Off + 1);
		}
		const int32 Rattles = Sounds()->TimesHeard(TEXT("SeedPacketRattle"));
		TActorIterator<ASeedBox> Seeds(World());
		if (TestTrue(TEXT("There is a seed box"), static_cast<bool>(Seeds)))
		{
			Seeds->Use(FVector::ZeroVector);
			Seeds->Use(FVector::ZeroVector);
			TestEqual(TEXT("The seeds rattle each time"), Sounds()->TimesHeard(TEXT("SeedPacketRattle")), Rattles + 2);
		}
	});

	// A buzz is never missed under the record.
	Then(0.f, [this] { SetHour(19); });
	Once(NotDucked, [this]
	{
		TestFalse(TEXT("Nothing is turned down yet"), Sounds()->IsDucked());
		Sounds()->PlayHand(TEXT("PhoneBuzz"), Tagged<AStudioDoor>(TEXT("FrontDoor"))->GetActorLocation());
		TestTrue(TEXT("The record drops under the buzz"), Sounds()->IsDucked());
	});
	Once(NotDucked, [this] { TestFalse(TEXT("and comes back"), Sounds()->IsDucked()); });
	Then(8.f, [this]
	{
		if (!World()->GetAudioDeviceRaw())
		{
			AddInfo(TEXT("No sound card, so only the decisions were checked."));
			return;
		}
		for (const TPair<FName, float>& Pair : Sounds()->GetRunning())
		{
			const TObjectPtr<UAudioComponent>* Voice = Sounds()->GetLoops().Find(Pair.Key);
			TestTrue(Pair.Key.ToString() + TEXT(" has a voice"), Voice && IsValid(*Voice) && (*Voice)->IsPlaying());
		}
	});

	// The real mix, to measure.
	float Take = 0.f;
	if (FParse::Value(FCommandLine::Get(), TEXT("SoundTake="), Take))
	{
		Then(8.f, [Take] { UAudioMixerBlueprintLibrary::StartRecordingOutput(World(), Take); });
		Then(0.5f * Take, [] { Sounds()->PlayHand(TEXT("PhoneBuzz"), World()->GetFirstPlayerController()->GetPawn()->GetActorLocation()); });
		Then(0.5f * Take, []
		{
			UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(World(), EAudioRecordingExportType::WavFile, TEXT("Evening"),
				FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Sounds")));
		});
		Then(3.f, [] {});
	}
	ADD_LATENT_AUTOMATION_COMMAND(FSoundSteps(this, Steps));
	return true;
}

#endif
