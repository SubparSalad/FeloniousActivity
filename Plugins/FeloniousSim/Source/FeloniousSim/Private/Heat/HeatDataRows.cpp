// Copies the heat data tables into the plain C++ heat model.
// Tools/test-sim.sh checks that every number column is copied.

#include "Heat/HeatDataRows.h"

namespace
{
	int32 FindModelName(const char* const* Names, int32 Count, const FName& Name)
	{
		return HeatSim::FindName(Names, Count, TCHAR_TO_UTF8(*Name.ToString()));
	}

	bool HasRowType(const UDataTable* Table, const UScriptStruct* RowType)
	{
		return Table != nullptr && Table->GetRowStruct() != nullptr && Table->GetRowStruct()->IsChildOf(RowType);
	}
}

bool BuildHeatData(const UDataTable* EventsTable, const UDataTable* LevelsTable, const UDataTable* RulesTable,
	FName RulesRowName, int32 DemoVersion, const HeatSim::FRules& Rules, HeatSim::FData& OutData, TArray<FString>& OutProblems,
	TArray<FName>* OutLevelNames)
{
	const int32 ProblemsBefore = OutProblems.Num();
	OutData = HeatSim::FData{};
	OutData.Rules = Rules;
	if (OutLevelNames != nullptr)
	{
		OutLevelNames->Reset();
	}

	if (!HasRowType(EventsTable, FHeatEventRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_HeatEvents is missing or isn't a Heat Event Row table"));
	}
	else
	{
		bool bSeen[HeatSim::EventCount] = {};
		for (const TPair<FName, uint8*>& Pair : EventsTable->GetRowMap())
		{
			const FHeatEventRow& Row = *reinterpret_cast<const FHeatEventRow*>(Pair.Value);
			const int32 Index = FindModelName(HeatSim::EventNames, HeatSim::EventCount, Pair.Key);
			if (Index < 0)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_HeatEvents row %s: the heat model has no event by this name"), *Pair.Key.ToString()));
				continue;
			}
			bSeen[Index] = true;
			const int32 Witness = FindModelName(HeatSim::WitnessNames, HeatSim::WitnessCount, Row.NoticedBy);
			if (Witness < 0)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_HeatEvents row %s: NoticedBy %s isn't a witness the heat model knows"),
					*Pair.Key.ToString(), *Row.NoticedBy.ToString()));
			}
			HeatSim::FEventRow& Out = OutData.Events[Index];
			Out.HeatAdded = Row.HeatAdded;
			Out.FadeDays = Row.FadeDays;
			Out.NoticedBy = static_cast<HeatSim::EWitness>(Witness < 0 ? 0 : Witness);
			Out.bActive = Row.Version <= DemoVersion;
		}
		for (int32 Index = 0; Index < HeatSim::EventCount; ++Index)
		{
			if (!bSeen[Index])
			{
				OutProblems.Add(FString::Printf(TEXT("DT_HeatEvents has no row %s"), UTF8_TO_TCHAR(HeatSim::EventNames[Index])));
			}
		}
	}

	if (!HasRowType(LevelsTable, FHeatLevelRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_HeatLevels is missing or isn't a Heat Level Row table"));
	}
	else
	{
		for (const TPair<FName, uint8*>& Pair : LevelsTable->GetRowMap())
		{
			const FHeatLevelRow& Row = *reinterpret_cast<const FHeatLevelRow*>(Pair.Value);
			if (Row.Version > DemoVersion)
			{
				continue;
			}
			const int32 Response = FindModelName(HeatSim::ResponseNames, HeatSim::ResponseCount, Row.ResponseEvent);
			if (Response < 0)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_HeatLevels row %s: ResponseEvent %s isn't a response the heat model knows"),
					*Pair.Key.ToString(), *Row.ResponseEvent.ToString()));
			}
			if (OutData.LevelCount >= HeatSim::MaxLevels)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_HeatLevels row %s: more levels than the heat model allows"), *Pair.Key.ToString()));
				continue;
			}
			HeatSim::FLevelRow& Out = OutData.Levels[OutData.LevelCount++];
			if (OutLevelNames != nullptr)
			{
				OutLevelNames->Add(Pair.Key);
			}
			Out.MinHeat = Row.MinHeat;
			Out.ChancePerDay = Row.ChancePerDay;
			Out.bOnlyOnce = Row.bOnlyOnce;
			Out.Response = static_cast<HeatSim::EResponse>(Response < 0 ? 0 : Response);
		}
	}

	if (!HasRowType(RulesTable, FHeatRulesRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_HeatRules is missing or isn't a Heat Rules Row table"));
	}
	else if (const FHeatRulesRow* Found = RulesTable->FindRow<FHeatRulesRow>(RulesRowName, TEXT("BuildHeatData"), false))
	{
		const FHeatRulesRow& Row = *Found;
		HeatSim::FResponseRules& Out = OutData.Responses;
		Out.InspectionDelayDays = Row.InspectionDelayDays;
		Out.InspectionHour = Row.InspectionHour;
		Out.InspectionOdorLimit = Row.InspectionOdorLimit;
		Out.InspectionGrowSeenTimes = Row.InspectionGrowSeenTimes;
		Out.KnockHideSeconds = Row.KnockHideSeconds;
		Out.KnockPassedHeatCutPercent = Row.KnockPassedHeatCutPercent;
	}
	else
	{
		OutProblems.Add(FString::Printf(TEXT("DT_HeatRules has no row %s"), *RulesRowName.ToString()));
	}

	HeatSim::ValidateData(OutData, [&OutProblems](const char* Where, const char* Problem)
	{
		OutProblems.Add(FString::Printf(TEXT("%s: %s"), UTF8_TO_TCHAR(Where), UTF8_TO_TCHAR(Problem)));
	});
	return OutProblems.Num() == ProblemsBefore;
}
