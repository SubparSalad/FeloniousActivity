// Copies the hallway data tables into the plain C++ hallway model.
// Tools/test-sim.sh checks that every column the model uses is copied.

#include "Hallway/HallwayDataRows.h"

namespace
{
	std::string ToModelText(const FName& Name)
	{
		return std::string(TCHAR_TO_UTF8(*Name.ToString()));
	}

	bool HasRowType(const UDataTable* Table, const UScriptStruct* RowType)
	{
		return Table != nullptr && Table->GetRowStruct() != nullptr && Table->GetRowStruct()->IsChildOf(RowType);
	}

	// A column that must hold one of the hallway model's names. Reports a problem and returns 0 if not.
	int32 NameColumn(const FName& Value, const char* const* Names, int32 Count, const TCHAR* Table, const FName& Row,
		const TCHAR* Column, TArray<FString>& OutProblems)
	{
		const int32 Index = HallwaySim::FindName(Names, Count, TCHAR_TO_UTF8(*Value.ToString()));
		if (Index < 0)
		{
			OutProblems.Add(FString::Printf(TEXT("%s row %s: %s %s isn't a name the hallway model knows"),
				Table, *Row.ToString(), Column, *Value.ToString()));
			return 0;
		}
		return Index;
	}

	// A column that names a row of DT_HallPeople. Returns -1 for None, which only some columns may hold.
	int32 PersonColumn(const HallwaySim::FSetup& Setup, const FName& Value, bool bNoneIsFine, const TCHAR* Table, const FName& Row,
		const TCHAR* Column, TArray<FString>& OutProblems)
	{
		const int32 Index = HallwaySim::FindPerson(Setup, ToModelText(Value));
		if (Index < 0 && !(bNoneIsFine && Value.IsNone()))
		{
			OutProblems.Add(FString::Printf(TEXT("%s row %s: %s %s isn't in DT_HallPeople in this version"),
				Table, *Row.ToString(), Column, *Value.ToString()));
		}
		return Index;
	}

	int32 ToMinutes(float Hour)
	{
		return FMath::RoundToInt32(Hour * static_cast<float>(HallwaySim::MinutesPerHour));
	}
}

bool BuildHallwayData(const UDataTable* PeopleTable, const UDataTable* RoutinesTable, const UDataTable* VisitsTable,
	const UDataTable* ReactionsTable, int32 DemoVersion, const TArray<FName>& HeatLevelNames, int32 StartDayOfWeek,
	float RealMinutesPerGameDay, HallwaySim::FSetup& OutSetup, TArray<FString>& OutProblems)
{
	using namespace HallwaySim;
	const int32 ProblemsBefore = OutProblems.Num();
	OutSetup = FSetup{};
	OutSetup.StartDayOfWeek = StartDayOfWeek;
	OutSetup.RealMinutesPerGameDay = RealMinutesPerGameDay;

	if (!HasRowType(PeopleTable, FHallPersonRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_HallPeople is missing or isn't a Hall Person Row table"));
		return false;
	}
	const TCHAR* Table = TEXT("DT_HallPeople");
	for (const TPair<FName, uint8*>& Pair : PeopleTable->GetRowMap())
	{
		const FHallPersonRow& Row = *reinterpret_cast<const FHallPersonRow*>(Pair.Value);
		if (Row.Version > DemoVersion)
		{
			continue;
		}
		FPerson Out;
		Out.Name = ToModelText(Pair.Key);
		Out.ComesFrom = static_cast<EFrom>(NameColumn(Row.ComesFrom, FromNames, FromCount, Table, Pair.Key, TEXT("ComesFrom"), OutProblems));
		Out.WalkCmPerSec = Row.WalkCmPerSec;
		Out.KnockAgainMinutes = Row.KnockAgainMinutes;
		Out.IfBusy = static_cast<EWait>(NameColumn(Row.IfBusy, WaitNames, WaitCount, Table, Pair.Key, TEXT("IfBusy"), OutProblems));
		Out.bPolice = Row.bPolice;
		OutSetup.People.push_back(Out);
	}
	// Someone may walk in with a person further down the table, so this is a second pass.
	for (const TPair<FName, uint8*>& Pair : PeopleTable->GetRowMap())
	{
		const FHallPersonRow& Row = *reinterpret_cast<const FHallPersonRow*>(Pair.Value);
		const int32 Index = FindPerson(OutSetup, ToModelText(Pair.Key));
		if (Index >= 0)
		{
			OutSetup.People[static_cast<size_t>(Index)].FirstVisitWith =
				PersonColumn(OutSetup, Row.FirstVisitWith, true, Table, Pair.Key, TEXT("FirstVisitWith"), OutProblems);
		}
	}

	const bool bNeedsRest = DemoVersion >= 2; // version one has only its three regulars
	if (HasRowType(RoutinesTable, FHallRoutineRow::StaticStruct()))
	{
		Table = TEXT("DT_HallRoutines");
		for (const TPair<FName, uint8*>& Pair : RoutinesTable->GetRowMap())
		{
			const FHallRoutineRow& Row = *reinterpret_cast<const FHallRoutineRow*>(Pair.Value);
			if (Row.Version > DemoVersion)
			{
				continue;
			}
			FRoutine Out;
			Out.Name = ToModelText(Pair.Key);
			Out.Person = PersonColumn(OutSetup, Row.Person, false, Table, Pair.Key, TEXT("Person"), OutProblems);
			Out.Days = static_cast<EDays>(NameColumn(Row.Days, DaysNames, DaysCount, Table, Pair.Key, TEXT("Days"), OutProblems));
			Out.FromMinute = ToMinutes(Row.FromHour);
			Out.ToMinute = ToMinutes(Row.ToHour);
			Out.VaryMinutes = Row.VaryMinutes;
			Out.Place = static_cast<EPlace>(NameColumn(Row.Place, PlaceNames, PlaceCount, Table, Pair.Key, TEXT("Place"), OutProblems));
			if (!Row.FromHeat.IsNone())
			{
				const int32 Level = HeatLevelNames.IndexOfByKey(Row.FromHeat);
				if (Level == INDEX_NONE)
				{
					OutProblems.Add(FString::Printf(TEXT("DT_HallRoutines row %s: FromHeat %s isn't a heat level in this version"),
						*Pair.Key.ToString(), *Row.FromHeat.ToString()));
				}
				Out.FromHeat = FMath::Max(0, Level);
			}
			OutSetup.Routines.push_back(Out);
		}
	}
	else if (bNeedsRest)
	{
		OutProblems.Add(TEXT("DT_HallRoutines is missing or isn't a Hall Routine Row table"));
	}

	if (HasRowType(VisitsTable, FHallVisitRow::StaticStruct()))
	{
		Table = TEXT("DT_HallVisits");
		for (const TPair<FName, uint8*>& Pair : VisitsTable->GetRowMap())
		{
			const FHallVisitRow& Row = *reinterpret_cast<const FHallVisitRow*>(Pair.Value);
			if (Row.Version > DemoVersion)
			{
				continue;
			}
			FVisit Out;
			Out.Name = ToModelText(Pair.Key);
			Out.Person = PersonColumn(OutSetup, Row.Person, false, Table, Pair.Key, TEXT("Person"), OutProblems);
			Out.With = PersonColumn(OutSetup, Row.With, true, Table, Pair.Key, TEXT("With"), OutProblems);
			Out.Cause = static_cast<ECause>(NameColumn(Row.Cause, CauseNames, CauseCount, Table, Pair.Key, TEXT("Cause"), OutProblems));
			Out.Day = Row.Day;
			Out.Mood = static_cast<EMood>(NameColumn(Row.Mood, MoodNames, MoodCount, Table, Pair.Key, TEXT("Mood"), OutProblems));
			Out.AfterMinutes = Row.AfterMinutes;
			Out.FromMinute = ToMinutes(Row.FromHour);
			Out.ToMinute = ToMinutes(Row.ToHour);
			Out.bTodayOnly = Row.bTodayOnly;
			Out.Spot = static_cast<ESpot>(NameColumn(Row.Place, SpotNames, SpotCount, Table, Pair.Key, TEXT("Place"), OutProblems));
			Out.WaitMinutes = Row.WaitMinutes;
			Out.IfNoAnswer = static_cast<ENoAnswer>(NameColumn(Row.IfNoAnswer, NoAnswerNames, NoAnswerCount, Table, Pair.Key, TEXT("IfNoAnswer"), OutProblems));
			OutSetup.Visits.push_back(Out);
		}
	}
	else if (bNeedsRest)
	{
		OutProblems.Add(TEXT("DT_HallVisits is missing or isn't a Hall Visit Row table"));
	}

	if (HasRowType(ReactionsTable, FHallReactionRow::StaticStruct()))
	{
		Table = TEXT("DT_HallReactions");
		for (const TPair<FName, uint8*>& Pair : ReactionsTable->GetRowMap())
		{
			const FHallReactionRow& Row = *reinterpret_cast<const FHallReactionRow*>(Pair.Value);
			if (Row.Version > DemoVersion)
			{
				continue;
			}
			FReaction Out;
			Out.Name = ToModelText(Pair.Key);
			Out.Person = PersonColumn(OutSetup, Row.Person, false, Table, Pair.Key, TEXT("Person"), OutProblems);
			Out.Trigger = static_cast<ETrigger>(NameColumn(Row.Trigger, TriggerNames, TriggerCount, Table, Pair.Key, TEXT("Trigger"), OutProblems));
			Out.AtLeast = Row.AtLeast;
			Out.bAnywhere = Row.Where == FName(TEXT("Any"));
			if (!Out.bAnywhere)
			{
				Out.Where = static_cast<EPlace>(NameColumn(Row.Where, PlaceNames, PlaceCount, Table, Pair.Key, TEXT("Where"), OutProblems));
			}
			Out.Priority = Row.Priority;
			OutSetup.Reactions.push_back(Out);
		}
	}
	else if (bNeedsRest)
	{
		OutProblems.Add(TEXT("DT_HallReactions is missing or isn't a Hall Reaction Row table"));
	}

	for (const std::string& Problem : ValidateSetup(OutSetup))
	{
		OutProblems.Add(UTF8_TO_TCHAR(Problem.c_str()));
	}
	return OutProblems.Num() == ProblemsBefore;
}
