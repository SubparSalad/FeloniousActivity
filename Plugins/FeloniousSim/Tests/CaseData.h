// Reads the case file numbers for the tests: the five tables in Data/Law, the
// same files Unreal imports, for one row of DT_CaseRules. Rows from a later
// release than that row's Release are left out, as the game does.
//
// Every evidence kind, source, track, line, warrant, heat event, money signal
// and crew signal is matched to a name in CaseModel.h or HeatModel.h, so a typo in a
// table fails the tests instead of quietly doing nothing in the game.

#pragma once

#include "Case/CaseModel.h"
#include "HeatData.h" // the cell readers
#include "PlantData.h" // the CSV reader

#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	struct FCaseDataLoad
	{
		CaseSim::FData Data;
		std::vector<std::string> ChargeNames; // DT_CaseCharges row names, by index into Data.Charges
		std::vector<std::string> Problems;
	};

	// A True or False cell.
	inline bool CaseBoolCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
		const std::string& Where, std::vector<std::string>& Problems)
	{
		const std::string Text = Cell(Table, Row, Column);
		if (Text != "True" && Text != "False")
		{
			Problems.push_back(Where + ": " + Column + " must be True or False, not '" + Text + "'");
		}
		return Text == "True";
	}

	// A cell that must be one of a list of names. Returns its index, or Fallback after reporting a problem.
	inline int CaseNameCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
		const char* const* Names, int Count, const std::string& What, const std::string& Where,
		std::vector<std::string>& Problems, int Fallback = 0)
	{
		const std::string Text = Cell(Table, Row, Column);
		const int Index = CaseSim::FindName(Names, Count, Text.c_str());
		if (Index < 0)
		{
			Problems.push_back(Where + ": " + Column + " '" + Text + "' isn't " + What + " the case file knows");
			return Fallback;
		}
		return Index;
	}

	// An evidence kind, or None.
	inline CaseSim::EEvidence CaseEvidenceCell(const FCsvTable& Table, const std::vector<std::string>& Row,
		const std::string& Column, const std::string& Where, std::vector<std::string>& Problems)
	{
		if (Cell(Table, Row, Column) == "None")
		{
			return CaseSim::NoEvidence;
		}
		return static_cast<CaseSim::EEvidence>(CaseNameCell(Table, Row, Column, CaseSim::EvidenceNames,
			CaseSim::EvidenceCount, "an evidence kind", Where, Problems, CaseSim::EvidenceCount));
	}

	inline int CaseReleaseCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Where,
		std::vector<std::string>& Problems)
	{
		return CaseNameCell(Table, Row, "Release", CaseSim::ReleaseNames, CaseSim::ReleaseCount, "a release", Where,
			Problems, CaseSim::ReleaseCount);
	}

	inline FCsvTable ReadCaseTable(const std::string& DataFolder, const std::string& Name, std::vector<std::string>& Problems)
	{
		FCsvTable Table = ReadCsv(DataFolder + "/Law/" + Name + ".csv");
		Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
		if (Table.Rows.empty())
		{
			Problems.push_back(Name + ".csv is missing or has no rows");
		}
		return Table;
	}

	// RulesRow: the row of DT_CaseRules to play, such as Stage2.
	inline FCaseDataLoad LoadCaseData(const std::string& DataFolder, const std::string& RulesRow)
	{
		using namespace CaseSim;
		FCaseDataLoad Load;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		int Release = 0;
		const FCsvTable Rules = ReadCaseTable(DataFolder, "DT_CaseRules", Problems);
		bool bFoundRules = false;
		for (const std::vector<std::string>& Row : Rules.Rows)
		{
			if (Row.empty() || Row[0] != RulesRow)
			{
				continue;
			}
			bFoundRules = true;
			const std::string Where = "DT_CaseRules.csv row " + RulesRow;
			FRules& Out = Data.Rules;
			Out.bEnabled = true;
			Release = CaseReleaseCell(Rules, Row, Where, Problems);
			Out.Release = static_cast<ERelease>(Release < ReleaseCount ? Release : 0);
			NumberCell(Rules, Row, "OpenCaseAt", Out.OpenCaseAt, Where, Problems);
			NumberCell(Rules, Row, "ColdBelow", Out.ColdBelow, Where, Problems);
			Out.ColdAfterDays = WholeCell(Rules, Row, "ColdAfterDays", Where, Problems);
			NumberCell(Rules, Row, "ReasonableSuspicionAt", Out.ReasonableSuspicionAt, Where, Problems);
			NumberCell(Rules, Row, "ProbableCauseAt", Out.ProbableCauseAt, Where, Problems);
			NumberCell(Rules, Row, "BeyondDoubtAt", Out.BeyondDoubtAt, Where, Problems);
			NumberCell(Rules, Row, "SourceCountsFrom", Out.SourceCountsFrom, Where, Problems);
			NumberCell(Rules, Row, "CorroborationPercent", Out.CorroborationPercent, Where, Problems);
			Out.MaxCorroboratingSources = WholeCell(Rules, Row, "MaxCorroboratingSources", Where, Problems);
			NumberCell(Rules, Row, "UnconfirmedShare", Out.UnconfirmedShare, Where, Problems);
			Out.ConfirmsPerDay = WholeCell(Rules, Row, "ConfirmsPerDay", Where, Problems);
			Out.ReviewHour = WholeCell(Rules, Row, "ReviewHour", Where, Problems);
			NumberCell(Rules, Row, "LabPendingShare", Out.LabPendingShare, Where, Problems);
			Out.RetryWarrantDays = WholeCell(Rules, Row, "RetryWarrantDays", Where, Problems);
			Out.ServeHour = WholeCell(Rules, Row, "ServeHour", Where, Problems);
			NumberCell(Rules, Row, "EmptySearchCutPercent", Out.EmptySearchCutPercent, Where, Problems);
			NumberCell(Rules, Row, "SkippedStepChance", Out.SkippedStepChance, Where, Problems);
			NumberCell(Rules, Row, "SkippedStepShare", Out.SkippedStepShare, Where, Problems);
			NumberCell(Rules, Row, "CustodyGapChance", Out.CustodyGapChance, Where, Problems);
			NumberCell(Rules, Row, "WhisperChancePerDay", Out.WhisperChancePerDay, Where, Problems);
			NumberCell(Rules, Row, "FalseWhisperChancePerDay", Out.FalseWhisperChancePerDay, Where, Problems);
		}
		if (!bFoundRules)
		{
			Problems.push_back("DT_CaseRules.csv has no row " + RulesRow);
		}
		const auto InUse = [&Release](int RowRelease) { return RowRelease <= Release; };

		const FCsvTable Evidence = ReadCaseTable(DataFolder, "DT_CaseEvidence", Problems);
		bool bKindSeen[EvidenceCount] = {};
		for (const std::vector<std::string>& Row : Evidence.Rows)
		{
			const std::string Where = "DT_CaseEvidence.csv row " + Row[0];
			const int Kind = FindName(EvidenceNames, EvidenceCount, Row[0].c_str());
			if (Kind < 0)
			{
				Problems.push_back(Where + ": the case file has no evidence by this name, so nothing would ever add it");
				continue;
			}
			if (bKindSeen[Kind])
			{
				Problems.push_back(Where + ": the row name is used twice");
			}
			bKindSeen[Kind] = true;
			FEvidenceRow& Out = Data.Evidence[Kind];
			const int RowRelease = CaseReleaseCell(Evidence, Row, Where, Problems);
			Out.Source = static_cast<ESource>(CaseNameCell(Evidence, Row, "Source", SourceNames, SourceCount, "a source", Where, Problems));
			Out.Track = static_cast<ETrack>(CaseNameCell(Evidence, Row, "Track", TrackNames, TrackCount, "a track", Where, Problems));
			NumberCell(Evidence, Row, "Strength", Out.Strength, Where, Problems);
			NumberCell(Evidence, Row, "MaxStrength", Out.MaxStrength, Where, Problems);
			NumberCell(Evidence, Row, "FadeDays", Out.FadeDays, Where, Problems);
			Out.LabDays = WholeCell(Evidence, Row, "LabDays", Where, Problems);
			Out.MergeDays = WholeCell(Evidence, Row, "MergeDays", Where, Problems);
			Out.bNeedsConfirming = CaseBoolCell(Evidence, Row, "bNeedsConfirming", Where, Problems);
			Out.bNeedsOpenCase = CaseBoolCell(Evidence, Row, "bNeedsOpenCase", Where, Problems);
			Out.bOpensCase = CaseBoolCell(Evidence, Row, "bOpensCase", Where, Problems);
			Out.bSeizes = CaseBoolCell(Evidence, Row, "bSeizes", Where, Problems);
			Out.bChainOfCustody = CaseBoolCell(Evidence, Row, "bChainOfCustody", Where, Problems);
			Out.bActive = InUse(RowRelease);
		}
		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			if (!bKindSeen[Kind])
			{
				Problems.push_back(std::string("DT_CaseEvidence.csv has no row ") + EvidenceNames[Kind]);
			}
		}

		const FCsvTable Feeds = ReadCaseTable(DataFolder, "DT_CaseFeeds", Problems);
		bool bHeatSeen[HeatSim::EventCount] = {};
		bool bMoneySeen[MoneySignalCount] = {};
		bool bCrewSeen[CrewSignalCount] = {};
		for (const std::vector<std::string>& Row : Feeds.Rows)
		{
			const std::string Where = "DT_CaseFeeds.csv row " + Row[0];
			const std::string Feed = Cell(Feeds, Row, "Feed");
			FFeedRow* Out = nullptr;
			if (Feed == "Heat")
			{
				const int Event = HeatSim::FindName(HeatSim::EventNames, HeatSim::EventCount, Row[0].c_str());
				if (Event < 0)
				{
					Problems.push_back(Where + ": the heat model has no event by this name");
					continue;
				}
				if (bHeatSeen[Event])
				{
					Problems.push_back(Where + ": the row name is used twice");
				}
				bHeatSeen[Event] = true;
				Out = &Data.HeatFeeds[Event];
			}
			else if (Feed == "Money")
			{
				const int Signal = FindMoneySignal(Row[0].c_str());
				if (Signal < 0)
				{
					Problems.push_back(Where + ": the laundering code sends no money signal by this name");
					continue;
				}
				if (bMoneySeen[Signal])
				{
					Problems.push_back(Where + ": the row name is used twice");
				}
				bMoneySeen[Signal] = true;
				Out = &Data.MoneyFeeds[Signal];
			}
			else if (Feed == "Crew")
			{
				const int Signal = FindCrewSignal(Row[0].c_str());
				if (Signal < 0)
				{
					Problems.push_back(Where + ": the crew model sends no crew signal by this name");
					continue;
				}
				if (bCrewSeen[Signal])
				{
					Problems.push_back(Where + ": the row name is used twice");
				}
				bCrewSeen[Signal] = true;
				Out = &Data.CrewFeeds[Signal];
			}
			else
			{
				Problems.push_back(Where + ": Feed must be Heat, Money or Crew, not '" + Feed + "'");
				continue;
			}
			const int RowRelease = CaseReleaseCell(Feeds, Row, Where, Problems);
			Out->Evidence = CaseEvidenceCell(Feeds, Row, "Evidence", Where, Problems);
			NumberCell(Feeds, Row, "StrengthPerUnit", Out->StrengthPerUnit, Where, Problems);
			Out->bActive = InUse(RowRelease) && Out->Evidence != NoEvidence;
		}
		for (int Event = 0; Event < HeatSim::EventCount; ++Event)
		{
			if (!bHeatSeen[Event])
			{
				Problems.push_back(std::string("DT_CaseFeeds.csv has no row for the heat event ") + HeatSim::EventNames[Event]);
			}
		}
		for (int Signal = 0; Signal < MoneySignalCount; ++Signal)
		{
			if (!bMoneySeen[Signal])
			{
				Problems.push_back(std::string("DT_CaseFeeds.csv has no row for the money signal ") + MoneySignalNames[Signal]);
			}
		}
		for (int Signal = 0; Signal < CrewSignalCount; ++Signal)
		{
			if (!bCrewSeen[Signal])
			{
				Problems.push_back(std::string("DT_CaseFeeds.csv has no row for the crew signal ") + CrewSignalNames[Signal]);
			}
		}

		const FCsvTable Warrants = ReadCaseTable(DataFolder, "DT_CaseWarrants", Problems);
		bool bWarrantSeen[WarrantCount] = {};
		for (const std::vector<std::string>& Row : Warrants.Rows)
		{
			const std::string Where = "DT_CaseWarrants.csv row " + Row[0];
			const int Type = FindName(WarrantNames, WarrantCount, Row[0].c_str());
			if (Type < 0)
			{
				Problems.push_back(Where + ": the case file has no warrant by this name");
				continue;
			}
			bWarrantSeen[Type] = true;
			FWarrantRow& Out = Data.Warrants[Type];
			const int RowRelease = CaseReleaseCell(Warrants, Row, Where, Problems);
			Out.NeedsLine = static_cast<ELine>(CaseNameCell(Warrants, Row, "NeedsLine", LineNames, LineCount, "a line", Where, Problems));
			Out.MinSources = WholeCell(Warrants, Row, "MinSources", Where, Problems);
			NumberCell(Warrants, Row, "FreshDays", Out.FreshDays, Where, Problems);
			NumberCell(Warrants, Row, "StaleShare", Out.StaleShare, Where, Problems);
			NumberCell(Warrants, Row, "ComeBackShare", Out.ComeBackShare, Where, Problems);
			Out.ValidDays = WholeCell(Warrants, Row, "ValidDays", Where, Problems);
			Out.bNamesPlace = CaseBoolCell(Warrants, Row, "bNamesPlace", Where, Problems);
			Out.MaxItems = WholeCell(Warrants, Row, "MaxItems", Where, Problems);
			Out.bActive = InUse(RowRelease);
		}
		for (int Type = 0; Type < WarrantCount; ++Type)
		{
			if (!bWarrantSeen[Type])
			{
				Problems.push_back(std::string("DT_CaseWarrants.csv has no row ") + WarrantNames[Type]);
			}
		}

		const FCsvTable Charges = ReadCaseTable(DataFolder, "DT_CaseCharges", Problems);
		std::map<std::string, int> Groups;
		for (const std::vector<std::string>& Row : Charges.Rows)
		{
			const std::string Where = "DT_CaseCharges.csv row " + Row[0];
			if (Data.ChargeCount >= MaxCharges)
			{
				Problems.push_back(Where + ": more charges than the case file allows");
				continue;
			}
			FChargeRow& Out = Data.Charges[Data.ChargeCount++];
			Load.ChargeNames.push_back(Row[0]);
			const int RowRelease = CaseReleaseCell(Charges, Row, Where, Problems);
			const std::string Group = Cell(Charges, Row, "Group");
			const auto Found = Groups.find(Group);
			Out.Group = Found != Groups.end() ? Found->second : (Groups[Group] = static_cast<int>(Groups.size()));
			Out.Track = static_cast<ETrack>(CaseNameCell(Charges, Row, "Track", TrackNames, TrackCount, "a track", Where, Problems));
			Out.Needs = CaseEvidenceCell(Charges, Row, "NeedsEvidence", Where, Problems);
			Out.AlsoNeeds = CaseEvidenceCell(Charges, Row, "AlsoNeeds", Where, Problems);
			NumberCell(Charges, Row, "MinGrams", Out.MinGrams, Where, Problems);
			NumberCell(Charges, Row, "MinTrackStrength", Out.MinTrackStrength, Where, Problems);
			Out.Severity = WholeCell(Charges, Row, "Severity", Where, Problems);
			float BailUSD = 0.f;
			NumberCell(Charges, Row, "BailUSD", BailUSD, Where, Problems);
			Out.BailCents = std::llround(static_cast<double>(BailUSD) * 100.0);
			Out.bActive = InUse(RowRelease);
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}

	// The case file for one DT_GameRules preset, such as FullDemo, the way the game
	// switches it: the DT_CaseRules row the preset's CaseRules column names, or a
	// switched-off case file for None. OutRulesRow gets the name the preset gives.
	inline FCaseDataLoad LoadCaseDataForPreset(const std::string& DataFolder, const std::string& Preset, std::string* OutRulesRow = nullptr)
	{
		const FCsvTable Game = ReadCsv(DataFolder + "/Core/DT_GameRules.csv");
		for (const std::vector<std::string>& Row : Game.Rows)
		{
			if (Row.empty() || Row[0] != Preset)
			{
				continue;
			}
			const std::string RulesRow = Cell(Game, Row, "CaseRules");
			if (OutRulesRow != nullptr)
			{
				*OutRulesRow = RulesRow;
			}
			if (RulesRow == "None")
			{
				return FCaseDataLoad{};
			}
			return LoadCaseData(DataFolder, RulesRow);
		}
		FCaseDataLoad Missing;
		Missing.Problems.push_back("Core/DT_GameRules.csv has no row " + Preset);
		return Missing;
	}
}
