#include "Sleep/StudioBed.h"

#include "Audio/RoomSoundsComponent.h"
#include "Core/GameRulesRow.h"
#include "Day/GameClockComponent.h"
#include "Debug/DebugRoom.h"
#include "Economy/EconomyComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/PottedPlant.h"
#include "Net/UnrealNetwork.h"
#include "Player/FeloniousCharacter.h"
#include "Products/PocketScale.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Sleep/NightUserComponent.h"
#include "Story/BarkBook.h"
#include "UObject/UObjectGlobals.h"

#include <algorithm>

DEFINE_LOG_CATEGORY_STATIC(LogBed, Log, All);

namespace
{
	constexpr double BedAskSeconds = 4.0; // for the second press
	constexpr double BedReachCm = 220.0;  // from the bed's edge. Farther off, you've got up

	const FGameRulesRow* BedRules()
	{
		const UDataTable* Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_GameRules.DT_GameRules"));
		return Table ? Table->FindRow<FGameRulesRow>(TEXT("VersionOne"), TEXT("StudioBed")) : nullptr;
	}

	int32 BedDayOf(int64 Minute)
	{
		return static_cast<int32>(Minute / EconomySim::MinutesPerDay) + 1;
	}
}

AStudioBed::AStudioBed()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

void AStudioBed::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AStudioBed, Users);
	DOREPLIFETIME(AStudioBed, bMorning);
}

void AStudioBed::BeginPlay()
{
	Super::BeginPlay();
	if (const FGameRulesRow* Rules = BedRules())
	{
		Hours = { Rules->WakeUpHour, Rules->NightStartHour, Rules->PassOutHour };
	}
	if (!HasAuthority())
	{
		return;
	}
	// The run number is taken here and never again: after Delete Save the old run plays on until the level opens again.
	const USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	SaveRun = Save ? Save->GetRunNumber() : -1;
	// Whoever is here already, and whoever joins later: their own end has to reach their PC before a night does.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		UNightUserComponent::Give(It->Get());
	}
	FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &AStudioBed::PlayerJoined);
}

void AStudioBed::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	if (UEconomyComponent* Economy = GetEconomy())
	{
		Economy->OnModelEvents.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void AStudioBed::PlayerJoined(AGameModeBase* GameMode, APlayerController* Player)
{
	// The editor can run several games at once, and all of them are told.
	if (Player && Player->GetWorld() == GetWorld())
	{
		UNightUserComponent::Give(Player);
	}
}

UEconomyComponent* AStudioBed::GetEconomy() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
}

UGameClockComponent* AStudioBed::GetClock() const
{
	return UGameClockComponent::Get(this);
}

// ---- The notes for the summary

bool AStudioBed::Begin(UEconomyComponent& Economy, const UGameClockComponent& Clock)
{
	if (bBegun)
	{
		return true;
	}
	if (!Economy.GetView().bReady || Hours.PassOutHour <= 0)
	{
		return false;
	}
	bBegun = true;
	const int64 Now = Clock.GetMinute();
	LastMinute = Now;
	Notes = SaveSim::DayWhenMissing(Now);

	// When the money isn't the save's own run, the day in the save isn't this run's either.
	USaveGameSubsystem* Save = Economy.IsSaving() ? USaveGameSubsystem::Get(this) : nullptr;
	bKeepSaveUntouched = Save == nullptr;
	if (const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Day, FString()) : nullptr)
	{
		SaveSim::FDaySave Saved;
		std::string Problem;
		if (!SaveSim::ReadDay(*Section, Saved, Problem))
		{
			bKeepSaveUntouched = true;
			UE_LOG(LogBed, Error, TEXT("Couldn't load the day from the save (%s). It is left as it is, and today starts afresh."), UTF8_TO_TCHAR(Problem.c_str()));
		}
		else if (Saved.Day.WokeDay <= BedDayOf(Now))
		{
			// Up past the pass-out hour is fine too: they closed the game in that very minute, and fall asleep now.
			Notes = Saved;
		}
		else
		{
			UE_LOG(LogBed, Error, TEXT("The save's day %d is after its clock's day %d, so today starts afresh."), Saved.Day.WokeDay, BedDayOf(Now));
		}
	}
	// A save from before section 3 gets one now: closed after midnight, it would forget since when they've been up.
	WriteNotes();

	if (const FGameRulesRow* Rules = BedRules())
	{
		if (const UDataTable* Barks = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_Barks.DT_Barks")))
		{
			Lines = MakeBarkBook(*Barks, *Rules);
		}
	}
	Economy.OnModelEvents.AddUObject(this, &AStudioBed::HeardMoney);
	return true;
}

void AStudioBed::WriteNotes()
{
	USaveGameSubsystem* Save = bBegun && !bKeepSaveUntouched ? USaveGameSubsystem::Get(this) : nullptr;
	if (Save)
	{
		Save->WriteSection(SaveSim::Section::Day, FString(), SaveSim::WriteDay(Notes), SaveRun);
	}
}

void AStudioBed::HeardMoney(const EconomySim::FEvents& Events)
{
	const DaySim::FDay Before = Notes.Day;
	for (const EconomySim::FEvent& Event : Events)
	{
		DaySim::Heard(Notes.Day, Event);
	}
	// The money tells it inside its own save action, so the light bag is saved with its sale.
	if (Notes.Day.bShorted != Before.bShorted || Notes.Day.bRentPaid != Before.bRentPaid)
	{
		WriteNotes();
	}
}

// The pot is in a level of its own, which can come in after this one.
void AStudioBed::WatchPot()
{
	if (Pot.IsValid())
	{
		return;
	}
	const TActorIterator<APottedPlant> It(GetWorld());
	if (!It || !It->HasActorBegunPlay() || !It->GetGrowth())
	{
		return;
	}
	Pot = *It;
	const FPlantLook Look = Pot->GetGrowth()->GetLook();
	bHadPlant = Look.bHasPlant && Look.Stage != EPlantStage::Dead;
	LastWater = Look.WaterLevel;
	Pot->GetGrowth()->OnLookChanged.AddDynamic(this, &AStudioBed::PotLooksNew);
	Pot->GetGrowth()->OnPlantDied.AddDynamic(this, &AStudioBed::PlantDied);
}

void AStudioBed::PotLooksNew(const FPlantLook& Look)
{
	const bool bHasPlant = Look.bHasPlant && Look.Stage != EPlantStage::Dead;
	const bool bSown = bHasPlant && !bHadPlant;
	// Nothing but a pour makes soil wetter. The first drink of the day is the one that counts.
	const bool bPoured = Look.WaterLevel > LastWater + 0.001f && !Notes.Day.bWatered;
	bHadPlant = bHasPlant;
	LastWater = Look.WaterLevel;
	if (bSown)
	{
		DaySim::SeedPlanted(Notes.Day);
	}
	if (bPoured)
	{
		DaySim::Watered(Notes.Day);
	}
	if (bSown || bPoured)
	{
		WriteNotes();
	}
}

void AStudioBed::PlantDied()
{
	Notes.Day.bPlantDied = true;
	WriteNotes();
}

// ---- Lying down

int32 AStudioBed::GetAsleep() const
{
	return Users.FilterByPredicate([](const FBedUser& Each) { return Each.bLying && Each.Who; }).Num();
}

int32 AStudioBed::GetPlayers() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->PlayerArray.Num() : 0;
}

const FBedUser* AStudioBed::Find(const APawn* User) const
{
	const APlayerState* Who = User ? User->GetPlayerState() : nullptr;
	return Who ? Users.FindByPredicate([Who](const FBedUser& Each) { return Each.Who == Who; }) : nullptr;
}

FText AStudioBed::UsePrompt(const FVector& HitAt) const
{
	const UGameClockComponent* Clock = GetClock();
	return Clock && DaySim::IsNight(Clock->GetMinute(), Hours) ? NSLOCTEXT("Felonious", "BedSleep", "Sleep")
		: NSLOCTEXT("Felonious", "BedSleepEarly", "Sleep until morning");
}

FText AStudioBed::UsePromptFor(const APawn* User, const FVector& HitAt) const
{
	const FBedUser* Mine = Find(User);
	const FText Prompt = !Mine ? UsePrompt(HitAt)
		: Mine->bLying ? NSLOCTEXT("Felonious", "BedGetUp", "Get up")
		: NSLOCTEXT("Felonious", "BedAgain", "Again to sleep");
	const int32 Asleep = GetAsleep();
	return Asleep == 0 ? Prompt : FText::Format(NSLOCTEXT("Felonious", "BedWaiting", "{0} · {1} of {2} asleep"), Prompt, Asleep, GetPlayers());
}

FText AStudioBed::WhyNot(const APawn* User, const FVector& HitAt) const
{
	const UEconomyComponent* Economy = GetEconomy();
	if (!Economy || !GetClock())
	{
		return NSLOCTEXT("Felonious", "BedNotNow", "Not now");
	}
	const FBedUser* Mine = Find(User);
	if (Mine && Mine->bLying)
	{
		return FText::GetEmpty(); // you can always get up
	}
	if (bMorning)
	{
		return NSLOCTEXT("Felonious", "BedMorning", "Not everybody is up yet");
	}
	const FEconomyView Money = Economy->GetView();
	if (Money.Orders.ContainsByPredicate([](const FEconomyOrderView& Order) { return Order.Status == EEconomyOrderStatus::Haggling; }))
	{
		return NSLOCTEXT("Felonious", "BedHaggle", "Somebody is haggling at the door");
	}
	for (TActorIterator<APocketScale> It(GetWorld()); It; ++It)
	{
		if (It->GetUser() && It->GetUser() == User)
		{
			return NSLOCTEXT("Felonious", "BedWeighing", "Finish at the scale first");
		}
	}
	return FText::GetEmpty();
}

void AStudioBed::UseBy(APawn* User, const FVector& HitAt)
{
	APlayerState* Who = User ? User->GetPlayerState() : nullptr;
	// The player's own PC grayed the prompt, but only the server knows for sure.
	if (!HasAuthority() || !bBegun || !Who || !WhyNot(User, HitAt).IsEmpty())
	{
		return;
	}
	const int32 Index = Users.IndexOfByPredicate([Who](const FBedUser& Each) { return Each.Who == Who; });
	if (Index == INDEX_NONE)
	{
		FBedUser& New = Users.AddDefaulted_GetRef();
		New.Who = Who;
		New.AskedAt = FPlatformTime::Seconds();
	}
	else if (Users[Index].bLying)
	{
		Users.RemoveAt(Index);
	}
	else
	{
		Users[Index].bLying = true; // the next tick sees whether that was everybody
		MulticastLieDown();
	}
	ForceNetUpdate();
}

void AStudioBed::MulticastLieDown_Implementation()
{
	RoomSounds::Play(this, TEXT("Mattress_Shift"), GetActorLocation());
}

void AStudioBed::DropWhoLeft()
{
	const FBox Box = GetComponentsBoundingBox();
	const double Now = FPlatformTime::Seconds();
	Users.RemoveAll([&Box, Now](const FBedUser& Each)
	{
		const APawn* Body = Each.Who ? Each.Who->GetPawn() : nullptr;
		return !Body || (!Each.bLying && Now - Each.AskedAt > BedAskSeconds)
			|| FVector::Dist2D(Box.GetClosestPointTo(Body->GetActorLocation()), Body->GetActorLocation()) > BedReachCm;
	});
}

bool AStudioBed::CanNightStart() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!State || State->PlayerArray.IsEmpty())
	{
		return false;
	}
	for (const TObjectPtr<APlayerState>& Who : State->PlayerArray)
	{
		if (!Users.ContainsByPredicate([&Who](const FBedUser& Each) { return Each.bLying && Each.Who == Who; }))
		{
			return false; // still up, or only just joined
		}
	}
	return !GetEconomy()->GetView().Orders.ContainsByPredicate(
		[](const FEconomyOrderView& Order) { return Order.Status == EEconomyOrderStatus::Haggling; });
}

void AStudioBed::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UEconomyComponent* Economy = GetEconomy();
	UGameClockComponent* Clock = GetClock();
	if (!HasAuthority() || !Economy || !Clock || !Begin(*Economy, *Clock))
	{
		return;
	}
	WatchPot();
	if (Economy->GetModel().bEvicted)
	{
		// The run is over, tonight or in the save that was opened. Every player's own component shows it.
		if (Clock->IsRunning())
		{
			Clock->SetRunning(false);
		}
		return;
	}
	if (bMorning)
	{
		Reading.RemoveAll([](const TWeakObjectPtr<APlayerController>& Each) { return !Each.IsValid(); }); // they left the game
		if (Reading.IsEmpty())
		{
			bMorning = false;
			Clock->SetRunning(true);
			ForceNetUpdate();
		}
		return;
	}

	const int64 Now = Clock->GetMinute();
	// Nobody lives through an hour or more between two frames: that is the debug room or a test moving the clock.
	// They have been up since whatever day it is now, or a skip of a day would knock everybody out.
	const bool bJumped = FMath::Abs(Now - LastMinute) >= EconomySim::MinutesPerHour;
	LastMinute = Now;
	if (bJumped && Notes.Day.WokeDay != BedDayOf(Now) && (Now < Notes.Day.WokeDay * EconomySim::MinutesPerDay || DaySim::PassesOut(Now, Notes.Day.WokeDay, Hours)))
	{
		Notes.Day.WokeDay = BedDayOf(Now);
		WriteNotes();
	}

	DropWhoLeft();
	// While somebody holds the clock, for a picture or a test, nobody gets tired either.
	if (Clock->IsRunning() && DaySim::PassesOut(Now, Notes.Day.WokeDay, Hours))
	{
		Night(*Economy, *Clock, true);
	}
	else if (CanNightStart())
	{
		Night(*Economy, *Clock, false);
	}
}

// ---- The night

DaySim::EPlantLine AStudioBed::TakePlantLine(bool& bOutNoPlant, bool& bOutSoaked)
{
	const UPlantGrowthComponent* Growth = Pot.IsValid() ? Pot->GetGrowth() : nullptr;
	bOutNoPlant = true;
	bOutSoaked = false;
	if (!Growth)
	{
		return DaySim::EPlantLine::None; // a level without the pot
	}
	DaySim::FPot Seen;
	if (const PlantSim::FPlant* Plant = Growth->GetPlant())
	{
		Seen.bPlanted = true;
		Seen.Plant = *Plant;
	}
	Seen.LampCm = Growth->GetLampHeightAboveSoilCm();
	Seen.SeedsLeft = 1; // the seed box never runs out
	bOutNoPlant = DaySim::NoPlant(Seen);
	bOutSoaked = !bOutNoPlant && DaySim::RootsSoaked(Seen, Growth->GetModelRules());
	return DaySim::TakePlantLine(Notes.Day, Seen, Growth->GetModelStrain(), Growth->GetModelRules(), Growth->GetModelLamp());
}

FName AStudioBed::PickRow(const char* Situation, const char* Fixed)
{
	if (Fixed)
	{
		return FName(UTF8_TO_TCHAR(Fixed));
	}
	StorySim::FMoment Moment;
	Moment.Speaker = DaySim::SummarySpeaker;
	Moment.Situation = Situation;
	if (Moment.Situation.empty())
	{
		return FName();
	}
	const StorySim::FSaid Said = Lines.Say(Moment, FMath::Min(static_cast<double>(FMath::FRand()), 0.999));
	return Said.Row.empty() ? FName() : FName(UTF8_TO_TCHAR(Said.Row.c_str()));
}

void AStudioBed::Night(UEconomyComponent& Economy, UGameClockComponent& Clock, bool bPassedOut)
{
	Users.Reset();
	Clock.SetRunning(false); // until everybody has read what happened
	for (TActorIterator<APocketScale> It(GetWorld()); It; ++It)
	{
		It->Free();
	}

	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	FNightSummary Summary;
	const int64 Morning = DaySim::NextMorning(Clock.GetMinute(), Hours);
	{
		// The whole night is saved as one: a crash in the middle of it finds everybody still up.
		FSaveActionScope SaveAction(Save);
		bool bNoPlant = true;
		bool bSoaked = false;
		DaySim::EPlantLine Plant = TakePlantLine(bNoPlant, bSoaked);
		while (Clock.GetMinute() < Morning && !Economy.GetModel().bEvicted)
		{
			const int64 Before = Clock.GetMinute();
			Clock.SkipMinutes(std::min<int64>(Morning - Before, EconomySim::MinutesPerHour - Before % EconomySim::MinutesPerHour));
			if (Clock.GetMinute() <= Before)
			{
				UE_LOG(LogBed, Error, TEXT("The clock stands still, so the night ends here."));
				break;
			}
		}
		LastMinute = Clock.GetMinute();
		if (!Economy.GetModel().bEvicted)
		{
			// Whether there was a plant to talk about is asked at bedtime, and whether its roots are soaked in the morning.
			bool bNoPlantNow = true;
			if (Notes.Day.bPlantDied)
			{
				Plant = TakePlantLine(bNoPlantNow, bSoaked);
			}
			else if (const UPlantGrowthComponent* Growth = Pot.IsValid() ? Pot->GetGrowth() : nullptr; Growth && Growth->GetPlant())
			{
				DaySim::FPot Seen;
				Seen.bPlanted = true;
				Seen.Plant = *Growth->GetPlant();
				bSoaked = DaySim::RootsSoaked(Seen, Growth->GetModelRules());
			}
			const DaySim::EMoneyLine Money = DaySim::MoneyLine(Notes.Day, bPassedOut, bNoPlant, Economy.GetModel(), Economy.GetSetup());
			Summary.MoneyLine = PickRow(DaySim::Situation(Money), nullptr);
			Summary.PlantLine = PickRow(DaySim::Situation(Plant), DaySim::FixedRow(Plant, Notes.Day.WokeDay));
			Notes.Day = DaySim::NextDay(Notes.Day, BedDayOf(Clock.GetMinute()), bSoaked);
		}
		WriteNotes();
	}
	// The save can be tidied while the money or the day in it are another run's, left as they are. Then this night isn't in it.
	const bool bTidied = Save && Save->SaveNow();
	Summary.bSaved = bTidied && Economy.IsSaving() && !bKeepSaveUntouched;
	Summary.SaveProblem = Save ? Save->GetProblemRow() : FName();
	const FEconomyView Money = Economy.GetView();
	UE_LOG(LogBed, Log, TEXT("%s until day %d, minute %lld%s. %s."), bPassedOut ? TEXT("Passed out") : TEXT("Slept"), BedDayOf(Clock.GetMinute()),
		static_cast<long long>(Clock.GetMinute()), Money.bEvicted ? TEXT(", evicted") : TEXT(""), Summary.bSaved ? TEXT("Saved") : TEXT("Not saved"));
	if (Money.bEvicted)
	{
		ForceNetUpdate();
		return;
	}

	Summary.Ended = Money.LastDay;
	Summary.Today = BedDayOf(Clock.GetMinute());
	Summary.RentCents = EconomyRows::ToCents(Money.RentUSD);
	Summary.DaysUntilRent = Money.DaysUntilRent;
	bMorning = true;
	Reading.Reset();
	TArray<APlayerController*> Everybody;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* Player = It->Get())
		{
			Everybody.Add(Player);
			Reading.Add(Player);
		}
	}
	for (APlayerController* Player : Everybody)
	{
		MoveToStart(*Player);
		UNightUserComponent::Give(Player)->Show(*this, Summary);
	}
	ForceNetUpdate();
}

void AStudioBed::MoveToStart(APlayerController& Player) const
{
	AGameModeBase* Mode = GetWorld()->GetAuthGameMode();
	APawn* Body = Player.GetPawn();
	const AActor* Start = Mode ? Mode->ChoosePlayerStart(&Player) : nullptr;
	if (Body && Start)
	{
		const FRotator Facing(0.0, Start->GetActorRotation().Yaw, 0.0);
		Body->TeleportTo(Start->GetActorLocation(), Facing, false, true);
		Player.ClientSetRotation(Facing);
	}
}

void AStudioBed::GotUp(APlayerController& Player)
{
	Reading.RemoveAll([&Player](const TWeakObjectPtr<APlayerController>& Each) { return Each == &Player; });
}

void AStudioBed::Describe(TArray<FString>& Out) const
{
	Out.Add(FString::Printf(TEXT("Bed: up since day %d, %d of %d asleep%s"), Notes.Day.WokeDay, GetAsleep(), GetPlayers(),
		bMorning ? TEXT(", and somebody still reads the summary") : TEXT("")));
}

#if FA_WITH_DEBUG_ROOM
namespace
{
	void BedLines(UWorld& World, TArray<FString>& Lines)
	{
		for (TActorIterator<AStudioBed> Bed(&World); Bed; ++Bed)
		{
			Bed->Describe(Lines);
		}
	}

	struct FBedReadout
	{
		FBedReadout() { FeloniousDebug::AddReadout(&BedLines); }
	} BedReadout;
}
#endif
