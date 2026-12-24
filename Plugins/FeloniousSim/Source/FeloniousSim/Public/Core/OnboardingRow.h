// The row type of DT_Onboarding: the nudges for a player who stalls in the first ten
// minutes (docs/demo/first-ten-minutes.md, "Nudges for a player who stalls").
//
// The CSV source is Data/Core/DT_Onboarding.csv at the top of the repository. Import it
// in the Content Browser (Import, pick the CSV, choose Onboarding Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV. Version one
// needs it in build week 22, when the server times each step and tells every PC which
// nudge to play.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "OnboardingRow.generated.h"

/** What a step's stall time is counted in, or which system times it instead. */
UENUM(BlueprintType)
enum class EOnboardingClock : uint8
{
	/** StallFor is real seconds while the player is awake. */
	RealSeconds,
	/** StallFor is game minutes. */
	GameMinutes,
	/** The phone's own numbers in DT_GameRules time it. StallFor is 0. */
	Phone,
	/** The visitor's knocking times it: KnockAgainMinutes in DT_HallPeople and DoorWaitMinutes in DT_GameRules. StallFor is 0. */
	Door
};

/** How often a step's nudge may play. Every timer starts again after a sleep. */
UENUM(BlueprintType)
enum class EOnboardingPlays : uint8
{
	OncePerDay,
	/** Once each time nothing is pending. */
	OncePerQuietStretch,
	/** Again and again until the step is done, as its Clock's system decides. */
	UntilDone
};

/** One row of DT_Onboarding: one step a new player has to find, and what the room does when they don't. The row name is the step, and the session log's name for its nudge. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FOnboardingRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds the step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version", meta = (ClampMin = "1", ClampMax = "6"))
	int32 Version = 1;

	/** The step's place in the first ten minutes, from 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step", meta = (ClampMin = "1", ClampMax = "99"))
	int32 Order = 1;

	/** The game event that finishes the step, such as Room.Closet.Opened. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	FName CompletesOn;

	/** What starts the timer: another row of this table, or Awake, NothingPending, NightStart, TextArrives or Knock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	FName StartsAfter;

	/** What StallFor counts, or which system times the step instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	EOnboardingClock Clock = EOnboardingClock::RealSeconds;

	/** How long the player may stall before the nudge, in the Clock's unit. 0 when the Clock is Phone or Door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing", meta = (ClampMin = "0", ClampMax = "3600"))
	float StallFor = 0.f;

	/** How often the nudge may play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	EOnboardingPlays Plays = EOnboardingPlays::OncePerDay;

	/** The Blueprint the nudge happens at, such as BP_SoilBag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nudge")
	FName NudgeTarget;

	/** The sound it plays there, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nudge")
	FName NudgeSound;

	/** The curve of its small movement, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nudge")
	FName NudgeMotion;

	/** What the player sees and hears, for whoever reads the table. Never shown in game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Notes;
};
