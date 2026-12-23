// The Unreal side of the hallway tables: the row types of DT_HallPeople,
// DT_HallRoutines, DT_HallVisits and DT_HallReactions, and the step that copies
// them into the plain C++ hallway model (HallwayModel.h).
//
// The CSV sources are in Data/Hallway at the top of the repository. Import them
// in the Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV. Version
// one needs only DT_HallPeople.
//
// Each property has the same name as a CSV column; Tools/test-sim.sh fails if
// they drift apart. Columns that name something the code knows are FNames,
// checked against the hallway model's names. The words only a Blueprint reads
// (which knock, which movement, which line) stay in the row: look them up by the
// row's name.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Hallway/HallwayModel.h"
#include "HallwayDataRows.generated.h"

/** One row of DT_HallPeople: someone who comes to your door. The row name is their row in DT_Characters. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHallPersonRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Where they walk from: Stairs or Unit4A. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Walking")
	FName ComesFrom;

	/** Walking speed, in centimetres per real second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Walking")
	float WalkCmPerSec = 0.f;

	/** Which knock they have: the MS_Knock_ sound with this name. None if they never knock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knocking")
	FName Knock;

	/** Game minutes between knocks while nobody opens. 0 knocks once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Knocking")
	int32 KnockAgainMinutes = 0;

	/** Where they wait while someone else is at your door: Behind, Stairs or Home. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waiting")
	FName IfBusy;

	/** True for the deputy: customers keep off the floor while he is on it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waiting")
	bool bPolice = false;

	/** What they do while they wait. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waiting")
	FName Waits;

	/** How they leave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waiting")
	FName Leaves;

	/** Who walks in with them the first time, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Waiting")
	FName FirstVisitWith;

	/** What the peephole shows: a brief for the model and the pose, not text for players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Peephole;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_HallRoutines: where someone is for part of the day, whether or not you're looking. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHallRoutineRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 2;

	/** Row in DT_HallPeople. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FName Person;

	/** Daily, Weekdays, Weekend, or one weekday. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FName Days;

	/** Hour of the day it starts, such as 7.25 for a quarter past seven. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	float FromHour = 0.f;

	/** Hour of the day it ends, up to 24. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	float ToHour = 0.f;

	/** The whole block moves up to this many game minutes earlier or later each day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	int32 VaryMinutes = 0;

	/** Home, Asleep, Out, Peephole, Hallway or Street. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FName Place;

	/** The lowest heat level (row in DT_HeatLevels) it happens at, or None for always. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FName FromHeat;

	/** What it looks and sounds like: a brief for the scene, not text for players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Doing;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_HallVisits: a visit that isn't a customer's order, and what sets it off. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHallVisitRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 2;

	/** Row in DT_HallPeople: who comes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visit")
	FName Person;

	/** Row in DT_HallPeople: who comes along, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visit")
	FName With;

	/** What sets it off, such as RentDue or PoliceKnock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visit")
	FName Cause;

	/** The day it happens, for the cause StoryDay only. 0 for every other cause. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visit")
	int32 Day = 0;

	/** Any, or only while Doreen is Friendly or NotFriendly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visit")
	FName Mood;

	/** Above 0: it comes this many game minutes after its cause, on the minute, if its window is open then. 0: any minute of the window, from the cause on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 AfterMinutes = 0;

	/** Hour of the day its window opens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float FromHour = 0.f;

	/** Hour of the day its window closes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float ToHour = 0.f;

	/** True if it doesn't happen at all once today's window has gone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	bool bTodayOnly = false;

	/** Door, UnderDoor, Inside or Street. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "At the door")
	FName Place;

	/** Game minutes they wait for you to open, counted from when they reach the door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "At the door")
	int32 WaitMinutes = 0;

	/** If nobody opens: Leaves, Note, Tomorrow or OwnKey. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "At the door")
	FName IfNoAnswer;

	/** What plays: a story tag to fire, a scene to start, or the first part of a bark situation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "At the door")
	FString Plays;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_HallReactions: the sign someone gives when they notice something. It never adds heat. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHallReactionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 2;

	/** Row in DT_HallPeople. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notices")
	FName Person;

	/** What they notice: Waited, Smell, Noise, Others, GrowInSight, Police or Knock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notices")
	FName Trigger;

	/** How much of it: minutes waited, smell 0 to 10, dB (louder than this), people waiting, or 1 for yes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notices")
	float AtLeast = 0.f;

	/** Any, or only while they are at this place. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notices")
	FName Where;

	/** The highest one that applies plays first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shows")
	int32 Priority = 1;

	/** The movement they make. One of them is a place and not a movement: WaitsOnStairs. On a Police row it sends them back to the stairs while a deputy is on the floor, and any other Action there keeps them in view. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shows")
	FName Action;

	/** A situation in DT_Barks for them to say, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shows")
	FName Says;

	/** Caption for the sound it makes, for players who read captions. Empty if it is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shows")
	FText Caption;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/**
 * Copies the hallway tables into the hallway model's data, leaving out rows from a demo
 * version later than DemoVersion (the game rules row's DemoVersion). Before version 2 only
 * PeopleTable is needed, and the others may be null.
 * HeatLevelNames is what BuildHeatData gave back, lowest level first (empty when heat is off).
 * StartDayOfWeek is 0 for Monday; it and RealMinutesPerGameDay come from the game rules row.
 * Returns false, with a line per problem in OutProblems, if a table is missing, has the wrong
 * row type, names something the model doesn't know, or would put someone in two places.
 */
FELONIOUSSIM_API bool BuildHallwayData(const UDataTable* PeopleTable, const UDataTable* RoutinesTable,
	const UDataTable* VisitsTable, const UDataTable* ReactionsTable, int32 DemoVersion, const TArray<FName>& HeatLevelNames,
	int32 StartDayOfWeek, float RealMinutesPerGameDay, HallwaySim::FSetup& OutSetup, TArray<FString>& OutProblems);
