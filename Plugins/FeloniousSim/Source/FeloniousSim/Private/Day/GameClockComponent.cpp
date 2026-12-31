// The game's one clock. See GameClockComponent.h.

#include "Day/GameClockComponent.h"

#include "Core/GameRulesRow.h"
#include "Day/GameClock.h"
#include "Debug/DebugRoom.h"
#include "Economy/EconomyComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Net/UnrealNetwork.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Sky/SkyModel.h"
#include "UObject/UObjectIterator.h"

#include "../Saving/SaveLimits.h"

namespace
{
	template <class ComponentClass>
	TArray<ComponentClass*> FindAllIn(const UWorld& World)
	{
		TArray<ComponentClass*> Found;
		for (TObjectIterator<ComponentClass> It; It; ++It)
		{
			if (IsValid(*It) && It->IsRegistered() && It->GetWorld() == &World)
			{
				Found.Add(*It);
			}
		}
		return Found;
	}
}

UGameClockComponent::UGameClockComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

UGameClockComponent* UGameClockComponent::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UGameClockComponent>() : nullptr;
}

void UGameClockComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UGameClockComponent, Minute);
	DOREPLIFETIME(UGameClockComponent, Seed);
}

bool UGameClockComponent::HasServerAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
}

void UGameClockComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!HasServerAuthority())
	{
		return;
	}
	LoadRules();
	Restore();
	PickSeed();
	bStarted = true;
}

void UGameClockComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Quitting, or leaving for another level: the minute as it stands.
	if (bStarted)
	{
		WriteToSave();
		bStarted = false;
	}
	Super::EndPlay(EndPlayReason);
}

void UGameClockComponent::LoadRules()
{
	static const FString Context(TEXT("UGameClockComponent"));
	const FGameRulesRow* Row = GameRules.GetRow<FGameRulesRow>(Context);
	if (Row == nullptr)
	{
		UE_LOG(LogFeloniousSim, Error, TEXT("%s: no Game Rules row, so no time passes. Build the room's clock level (Tools/build-studio-level.py clock) or pick a row of DT_GameRules."),
			*GetPathNameSafe(this));
		bKeepSaveUntouched = true; // a clock that never started must not overwrite a day, or begin one at midnight
		return;
	}
	RealMinutesPerGameDay = Row->RealMinutesPerGameDay;
	Minute = Row->NewRunClockMinute;
}

void UGameClockComponent::Restore()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	SaveRun = Save ? Save->GetRunNumber() : -1;
	const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Clock, FString()) : nullptr;
	if (Section != nullptr)
	{
		SaveSim::FClockSave Saved;
		std::string Problem;
		if (SaveSim::ReadClock(*Section, Saved, Problem))
		{
			Minute = Saved.GameMinutes;
			return;
		}
		bKeepSaveUntouched = true;
		UE_LOG(LogFeloniousSim, Error, TEXT("%s: couldn't load the clock from the save (%s). The save is left as it is."),
			*GetPathNameSafe(this), UTF8_TO_TCHAR(Problem.c_str()));
	}
	// No clock to go by. A new run starts where the rules say, but money that is already further
	// on sets the time: it never goes backwards, and would stand still until the clock caught up.
	const SaveSim::FSection* Money = Save ? Save->FindSection(SaveSim::Section::Money, FString()) : nullptr;
	std::int64_t Reached = 0;
	if (Money != nullptr && SaveSim::ReadEconomyMinute(*Money, Reached))
	{
		Minute = FMath::Max<int64>(Minute, Reached);
	}
}

void UGameClockComponent::PickSeed()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	SaveSim::FRunInfoSave Info;
	std::string Problem;
	const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::RunInfo, FString()) : nullptr;
	const bool bRead = Section != nullptr && SaveSim::ReadRunInfo(*Section, Info, Problem);
	if (Info.Seed == 0)
	{
		// A different night for every run, but a first one clear enough to see it.
		std::uint64_t Try = FPlatformTime::Cycles64() | 1;
		for (int32 Count = 0; Count < 200; ++Count, Try += 2)
		{
			const SkySim::FWeather Weather = SkySim::Weather(Minute, Try);
			if (Weather.Cloud < 0.45 && Weather.Fog < 0.05 && Weather.Rain <= 0.0)
			{
				break;
			}
		}
		Info.Seed = Try;
		// After Delete Save there is no run info until something writes it. A damaged one is left alone.
		if (Save != nullptr && (bRead || Section == nullptr))
		{
			Save->WriteSection(SaveSim::Section::RunInfo, FString(), SaveSim::WriteRunInfo(Info), SaveRun);
		}
	}
	Seed = static_cast<int64>(Info.Seed);
}

void UGameClockComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (bStarted && bRunning)
	{
		Advance(ClockSim::Run(Part, DeltaTime, RealMinutesPerGameDay));
	}
}

void UGameClockComponent::SkipMinutes(int64 Minutes)
{
	if (HasServerAuthority() && bStarted)
	{
		Advance(Minutes);
		WriteToSave();
	}
}

void UGameClockComponent::SetRunning(bool bRun)
{
	bRunning = bRun;
}

void UGameClockComponent::DebugSetMinute(int64 NewMinute)
{
	if (HasServerAuthority() && SaveSim::Limits::IsMinute(NewMinute))
	{
		SetMinute(NewMinute);
		Part = 0.0;
	}
}

void UGameClockComponent::Advance(int64 Minutes)
{
	// The last minute a save can hold is thousands of years away; the clock would stop there.
	const int64 To = Minutes > 0 && SaveSim::Limits::IsMinute(Minute + Minutes) ? Minute + Minutes : Minute;
	while (Minute < To)
	{
		SetMinute(ClockSim::NextStop(Minute, To));
		if (Minute % ClockSim::MinutesPerHour == 0)
		{
			PassHour();
		}
		else if (const UWorld* World = GetWorld())
		{
			for (UEconomyComponent* Economy : FindAllIn<UEconomyComponent>(*World))
			{
				if (!Economy->bRunOwnClock)
				{
					Economy->AdvanceToMinute(Minute);
				}
			}
		}
	}
}

void UGameClockComponent::PassHour()
{
	const UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}
	// The hour, what it did and the time go into the save as one action, so a crash can't keep
	// a plant that grew an hour the clock never saw.
	FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
	for (UPlantGrowthComponent* Plant : FindAllIn<UPlantGrowthComponent>(*World))
	{
		if (!Plant->bRunOwnClock)
		{
			Plant->AdvanceGameHours(1);
		}
	}
	for (UProductBatchComponent* Batch : FindAllIn<UProductBatchComponent>(*World))
	{
		if (!Batch->bRunOwnClock && Batch->bFollowsGameClock)
		{
			Batch->AdvanceGameHours(1);
		}
	}
	for (UEconomyComponent* Economy : FindAllIn<UEconomyComponent>(*World))
	{
		if (!Economy->bRunOwnClock)
		{
			Economy->AdvanceToMinute(Minute);
		}
	}
	WriteToSave();
}

void UGameClockComponent::SetMinute(int64 NewMinute)
{
	Minute = NewMinute;
}

void UGameClockComponent::WriteToSave()
{
	USaveGameSubsystem* Save = bKeepSaveUntouched || !HasServerAuthority() ? nullptr : USaveGameSubsystem::Get(this);
	if (Save != nullptr)
	{
		SaveSim::FClockSave Clock;
		Clock.GameMinutes = Minute;
		Save->WriteSection(SaveSim::Section::Clock, FString(), SaveSim::WriteClock(Clock), SaveRun);
	}
}

#if FA_WITH_DEBUG_ROOM
namespace
{
	FString Read(int64 Minute)
	{
		return FString::Printf(TEXT("day %lld, %02lld:%02lld"), static_cast<long long>(1 + Minute / ClockSim::MinutesPerDay),
			static_cast<long long>((Minute / ClockSim::MinutesPerHour) % 24), static_cast<long long>(Minute % ClockSim::MinutesPerHour));
	}

	// "fa.SkipHours" and the like move this clock, which moves everything by it.
	bool SkipClockHours(UWorld& World, int32 Hours)
	{
		UGameClockComponent* Clock = UGameClockComponent::Get(&World);
		if (Clock == nullptr)
		{
			return false;
		}
		Clock->SkipMinutes(Hours * ClockSim::MinutesPerHour);
		return true;
	}

	// "fa.Clock 20 0" waits out the time until it next reads 8 p.m.; "stop" and "go" hold and release it.
	void DebugClock(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		UGameClockComponent* Clock = UGameClockComponent::Get(&World);
		if (Clock == nullptr)
		{
			FeloniousDebug::Say(Out, TEXT("This level has no clock."));
			return;
		}
		const FString First = Args.Num() > 0 ? Args[0] : FString();
		if (First == TEXT("stop") || First == TEXT("go"))
		{
			Clock->SetRunning(First == TEXT("go"));
		}
		else if (First.IsNumeric())
		{
			const int32 Minutes = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0;
			Clock->SkipMinutes(ClockSim::NextAt(Clock->GetMinute(), FCString::Atoi(*First), Minutes) - Clock->GetMinute());
		}
		else if (!First.IsEmpty())
		{
			FeloniousDebug::Say(Out, TEXT("Say a time, stop or go: fa.Clock 20 0"));
			return;
		}
		FeloniousDebug::Say(Out, FString::Printf(TEXT("%s%s."), *Read(Clock->GetMinute()), Clock->IsRunning() ? TEXT("") : TEXT(", stopped")));
	}

	void ClockLines(UWorld& World, TArray<FString>& Lines)
	{
		if (const UGameClockComponent* Clock = UGameClockComponent::Get(&World))
		{
			Lines.Add(FString::Printf(TEXT("Clock: %s, %s."), *Read(Clock->GetMinute()), Clock->IsRunning() ? TEXT("running") : TEXT("stopped")));
		}
	}

	const FeloniousDebug::FCommand ClockCommand(TEXT("fa.Clock"),
		TEXT("Reads the clock, or waits until a time (fa.Clock 20 0), or holds it (stop, go)."), &DebugClock);

	const struct FClockDebug
	{
		FClockDebug()
		{
			FeloniousDebug::SetTimeSkipper(&SkipClockHours);
			FeloniousDebug::AddReadout(&ClockLines);
		}
	} ClockDebug;
}
#endif
