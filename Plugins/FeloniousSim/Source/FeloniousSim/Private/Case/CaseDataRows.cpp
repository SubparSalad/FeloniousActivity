// Copies the case file's data tables into the plain C++ case file.
// Tools/test-sim.sh checks that every number column is copied.

#include "Case/CaseDataRows.h"

namespace
{
	int32 FindModelName(const char* const* Names, int32 Count, const FName& Name)
	{
		return CaseSim::FindName(Names, Count, TCHAR_TO_UTF8(*Name.ToString()));
	}

	bool HasRowType(const UDataTable* Table, const UScriptStruct* RowType)
	{
		return Table != nullptr && Table->GetRowStruct() != nullptr && Table->GetRowStruct()->IsChildOf(RowType);
	}

	// A column that must hold one of the case file's names. Reports a problem and returns Fallback if not.
	int32 NameColumn(const FName& Value, const char* const* Names, int32 Count, const TCHAR* Table, const FName& Row,
		const TCHAR* Column, TArray<FString>& OutProblems, int32 Fallback = 0)
	{
		const int32 Index = FindModelName(Names, Count, Value);
		if (Index < 0)
		{
			OutProblems.Add(FString::Printf(TEXT("%s row %s: %s %s isn't a name the case file knows"),
				Table, *Row.ToString(), Column, *Value.ToString()));
			return Fallback;
		}
		return Index;
	}

	CaseSim::EEvidence EvidenceColumn(const FName& Value, const TCHAR* Table, const FName& Row, const TCHAR* Column,
		TArray<FString>& OutProblems)
	{
		if (Value.IsNone())
		{
			return CaseSim::NoEvidence;
		}
		return static_cast<CaseSim::EEvidence>(NameColumn(Value, CaseSim::EvidenceNames, CaseSim::EvidenceCount, Table, Row,
			Column, OutProblems, CaseSim::EvidenceCount));
	}

	int32 ReleaseColumn(const FName& Value, const TCHAR* Table, const FName& Row, TArray<FString>& OutProblems)
	{
		return NameColumn(Value, CaseSim::ReleaseNames, CaseSim::ReleaseCount, Table, Row, TEXT("Release"), OutProblems,
			CaseSim::ReleaseCount);
	}
}

bool BuildCaseData(const UDataTable* RulesTable, FName RulesRowName, const UDataTable* EvidenceTable,
	const UDataTable* FeedsTable, const UDataTable* WarrantsTable, const UDataTable* ChargesTable,
	CaseSim::FData& OutData, TArray<FName>& OutChargeNames, TArray<FString>& OutProblems)
{
	using namespace CaseSim;
	const int32 ProblemsBefore = OutProblems.Num();
	OutData = FData{};
	OutChargeNames.Reset();
	if (RulesRowName.IsNone())
	{
		return true; // switched off: before stage 2
	}

	int32 Release = 0;
	if (!HasRowType(RulesTable, FCaseRulesRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_CaseRules is missing or isn't a Case Rules Row table"));
	}
	else if (const FCaseRulesRow* Found = RulesTable->FindRow<FCaseRulesRow>(RulesRowName, TEXT("BuildCaseData"), false))
	{
		const FCaseRulesRow& Row = *Found;
		FRules& Out = OutData.Rules;
		Out.bEnabled = true;
		Release = ReleaseColumn(Row.Release, TEXT("DT_CaseRules"), RulesRowName, OutProblems);
		Out.Release = static_cast<ERelease>(Release < ReleaseCount ? Release : 0);
		Out.OpenCaseAt = Row.OpenCaseAt;
		Out.ColdBelow = Row.ColdBelow;
		Out.ColdAfterDays = Row.ColdAfterDays;
		Out.ReasonableSuspicionAt = Row.ReasonableSuspicionAt;
		Out.ProbableCauseAt = Row.ProbableCauseAt;
		Out.BeyondDoubtAt = Row.BeyondDoubtAt;
		Out.SourceCountsFrom = Row.SourceCountsFrom;
		Out.CorroborationPercent = Row.CorroborationPercent;
		Out.MaxCorroboratingSources = Row.MaxCorroboratingSources;
		Out.UnconfirmedShare = Row.UnconfirmedShare;
		Out.ConfirmsPerDay = Row.ConfirmsPerDay;
		Out.ReviewHour = Row.ReviewHour;
		Out.LabPendingShare = Row.LabPendingShare;
		Out.RetryWarrantDays = Row.RetryWarrantDays;
		Out.ServeHour = Row.ServeHour;
		Out.EmptySearchCutPercent = Row.EmptySearchCutPercent;
		Out.SkippedStepChance = Row.SkippedStepChance;
		Out.SkippedStepShare = Row.SkippedStepShare;
		Out.CustodyGapChance = Row.CustodyGapChance;
		Out.WhisperChancePerDay = Row.WhisperChancePerDay;
		Out.FalseWhisperChancePerDay = Row.FalseWhisperChancePerDay;
	}
	else
	{
		OutProblems.Add(FString::Printf(TEXT("DT_CaseRules has no row %s"), *RulesRowName.ToString()));
	}

	if (!HasRowType(EvidenceTable, FCaseEvidenceRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_CaseEvidence is missing or isn't a Case Evidence Row table"));
	}
	else
	{
		bool bSeen[EvidenceCount] = {};
		for (const TPair<FName, uint8*>& Pair : EvidenceTable->GetRowMap())
		{
			const FCaseEvidenceRow& Row = *reinterpret_cast<const FCaseEvidenceRow*>(Pair.Value);
			const int32 Kind = FindModelName(EvidenceNames, EvidenceCount, Pair.Key);
			if (Kind < 0)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseEvidence row %s: the case file has no evidence by this name"), *Pair.Key.ToString()));
				continue;
			}
			bSeen[Kind] = true;
			FEvidenceRow& Out = OutData.Evidence[Kind];
			const TCHAR* Table = TEXT("DT_CaseEvidence");
			Out.Source = static_cast<ESource>(NameColumn(Row.Source, SourceNames, SourceCount, Table, Pair.Key, TEXT("Source"), OutProblems));
			Out.Track = static_cast<ETrack>(NameColumn(Row.Track, TrackNames, TrackCount, Table, Pair.Key, TEXT("Track"), OutProblems));
			Out.Strength = Row.Strength;
			Out.MaxStrength = Row.MaxStrength;
			Out.FadeDays = Row.FadeDays;
			Out.LabDays = Row.LabDays;
			Out.MergeDays = Row.MergeDays;
			Out.bNeedsConfirming = Row.bNeedsConfirming;
			Out.bNeedsOpenCase = Row.bNeedsOpenCase;
			Out.bOpensCase = Row.bOpensCase;
			Out.bSeizes = Row.bSeizes;
			Out.bChainOfCustody = Row.bChainOfCustody;
			Out.bActive = ReleaseColumn(Row.Release, Table, Pair.Key, OutProblems) <= Release;
		}
		for (int32 Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			if (!bSeen[Kind])
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseEvidence has no row %s"), UTF8_TO_TCHAR(EvidenceNames[Kind])));
			}
		}
	}

	if (!HasRowType(FeedsTable, FCaseFeedRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_CaseFeeds is missing or isn't a Case Feed Row table"));
	}
	else
	{
		bool bHeatSeen[HeatSim::EventCount] = {};
		bool bMoneySeen[MoneySignalCount] = {};
		bool bCrewSeen[CrewSignalCount] = {};
		for (const TPair<FName, uint8*>& Pair : FeedsTable->GetRowMap())
		{
			const FCaseFeedRow& Row = *reinterpret_cast<const FCaseFeedRow*>(Pair.Value);
			const TCHAR* Table = TEXT("DT_CaseFeeds");
			FFeedRow* Out = nullptr;
			if (Row.Feed == FName(TEXT("Heat")))
			{
				const int32 Event = HeatSim::FindName(HeatSim::EventNames, HeatSim::EventCount, TCHAR_TO_UTF8(*Pair.Key.ToString()));
				if (Event >= 0)
				{
					bHeatSeen[Event] = true;
					Out = &OutData.HeatFeeds[Event];
				}
			}
			else if (Row.Feed == FName(TEXT("Money")))
			{
				const int32 Signal = FindMoneySignal(TCHAR_TO_UTF8(*Pair.Key.ToString()));
				if (Signal >= 0)
				{
					bMoneySeen[Signal] = true;
					Out = &OutData.MoneyFeeds[Signal];
				}
			}
			else if (Row.Feed == FName(TEXT("Crew")))
			{
				const int32 Signal = FindCrewSignal(TCHAR_TO_UTF8(*Pair.Key.ToString()));
				if (Signal >= 0)
				{
					bCrewSeen[Signal] = true;
					Out = &OutData.CrewFeeds[Signal];
				}
			}
			if (Out == nullptr)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseFeeds row %s: Feed %s with this row name isn't a heat event, money signal or crew signal the case file knows"),
					*Pair.Key.ToString(), *Row.Feed.ToString()));
				continue;
			}
			Out->Evidence = EvidenceColumn(Row.Evidence, Table, Pair.Key, TEXT("Evidence"), OutProblems);
			Out->StrengthPerUnit = Row.StrengthPerUnit;
			Out->bActive = ReleaseColumn(Row.Release, Table, Pair.Key, OutProblems) <= Release && Out->Evidence != NoEvidence;
		}
		for (int32 Event = 0; Event < HeatSim::EventCount; ++Event)
		{
			if (!bHeatSeen[Event])
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseFeeds has no row for the heat event %s"), UTF8_TO_TCHAR(HeatSim::EventNames[Event])));
			}
		}
		for (int32 Signal = 0; Signal < MoneySignalCount; ++Signal)
		{
			if (!bMoneySeen[Signal])
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseFeeds has no row for the money signal %s"), UTF8_TO_TCHAR(MoneySignalNames[Signal])));
			}
		}
		for (int32 Signal = 0; Signal < CrewSignalCount; ++Signal)
		{
			if (!bCrewSeen[Signal])
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseFeeds has no row for the crew signal %s"), UTF8_TO_TCHAR(CrewSignalNames[Signal])));
			}
		}
	}

	if (!HasRowType(WarrantsTable, FCaseWarrantRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_CaseWarrants is missing or isn't a Case Warrant Row table"));
	}
	else
	{
		bool bSeen[WarrantCount] = {};
		for (const TPair<FName, uint8*>& Pair : WarrantsTable->GetRowMap())
		{
			const FCaseWarrantRow& Row = *reinterpret_cast<const FCaseWarrantRow*>(Pair.Value);
			const TCHAR* Table = TEXT("DT_CaseWarrants");
			const int32 Type = FindModelName(WarrantNames, WarrantCount, Pair.Key);
			if (Type < 0)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseWarrants row %s: the case file has no warrant by this name"), *Pair.Key.ToString()));
				continue;
			}
			bSeen[Type] = true;
			FWarrantRow& Out = OutData.Warrants[Type];
			Out.NeedsLine = static_cast<ELine>(NameColumn(Row.NeedsLine, LineNames, LineCount, Table, Pair.Key, TEXT("NeedsLine"), OutProblems));
			Out.MinSources = Row.MinSources;
			Out.FreshDays = Row.FreshDays;
			Out.StaleShare = Row.StaleShare;
			Out.ComeBackShare = Row.ComeBackShare;
			Out.ValidDays = Row.ValidDays;
			Out.bNamesPlace = Row.bNamesPlace;
			Out.MaxItems = Row.MaxItems;
			Out.bActive = ReleaseColumn(Row.Release, Table, Pair.Key, OutProblems) <= Release;
		}
		for (int32 Type = 0; Type < WarrantCount; ++Type)
		{
			if (!bSeen[Type])
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseWarrants has no row %s"), UTF8_TO_TCHAR(WarrantNames[Type])));
			}
		}
	}

	if (!HasRowType(ChargesTable, FCaseChargeRow::StaticStruct()))
	{
		OutProblems.Add(TEXT("DT_CaseCharges is missing or isn't a Case Charge Row table"));
	}
	else
	{
		TMap<FName, int32> Groups;
		for (const TPair<FName, uint8*>& Pair : ChargesTable->GetRowMap())
		{
			const FCaseChargeRow& Row = *reinterpret_cast<const FCaseChargeRow*>(Pair.Value);
			const TCHAR* Table = TEXT("DT_CaseCharges");
			if (OutData.ChargeCount >= MaxCharges)
			{
				OutProblems.Add(FString::Printf(TEXT("DT_CaseCharges row %s: more charges than the case file allows"), *Pair.Key.ToString()));
				continue;
			}
			FChargeRow& Out = OutData.Charges[OutData.ChargeCount++];
			OutChargeNames.Add(Pair.Key);
			const int32* Group = Groups.Find(Row.Group);
			Out.Group = Group != nullptr ? *Group : Groups.Add(Row.Group, Groups.Num());
			Out.Track = static_cast<ETrack>(NameColumn(Row.Track, TrackNames, TrackCount, Table, Pair.Key, TEXT("Track"), OutProblems));
			Out.Needs = EvidenceColumn(Row.NeedsEvidence, Table, Pair.Key, TEXT("NeedsEvidence"), OutProblems);
			Out.AlsoNeeds = EvidenceColumn(Row.AlsoNeeds, Table, Pair.Key, TEXT("AlsoNeeds"), OutProblems);
			Out.MinGrams = Row.MinGrams;
			Out.MinTrackStrength = Row.MinTrackStrength;
			Out.Severity = Row.Severity;
			Out.BailCents = FMath::RoundToInt64(static_cast<double>(Row.BailUSD) * 100.0);
			Out.bActive = ReleaseColumn(Row.Release, Table, Pair.Key, OutProblems) <= Release;
		}
	}

	ValidateData(OutData, [&OutProblems](const char* Where, const char* Problem)
	{
		OutProblems.Add(FString::Printf(TEXT("%s: %s"), UTF8_TO_TCHAR(Where), UTF8_TO_TCHAR(Problem)));
	});
	return OutProblems.Num() == ProblemsBefore;
}
