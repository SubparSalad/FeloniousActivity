// Reads the road's numbers for the tests: the five tables in Data/Road, the same
// files Unreal will import, for one row of DT_RoadRules, plus the columns the road
// borrows from other tables (the night's hours from DT_GameRules, the length of a
// day, and speeds and room from DT_TravelModes). Rows from a later release than the
// rules row's are left out, as the game will do.
//
// Every place, reason, kind, question and effect is matched to a name in
// RoadModel.h, so a typo in a table fails the tests instead of quietly doing
// nothing in the game.

#pragma once

#include "CrewData.h" // the cell readers and the releases' names
#include "Road/RoadModel.h"

#include <string>
#include <vector>

namespace SimTest
{
	struct FRoadDataLoad
	{
		RoadSim::FData Data;
		std::string RulesRow;                  // the DT_RoadRules row, or None
		std::vector<std::string> VehicleNames; // DT_Vehicles row names, by index into Data.Vehicles
		std::vector<std::string> AnswerNames;  // DT_StopAnswers row names, by index into Data.Answers
		std::vector<std::string> Problems;

		static int Find(const std::vector<std::string>& Names, const std::string& Name)
		{
			for (size_t Index = 0; Index < Names.size(); ++Index)
			{
				if (Names[Index] == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
		int VehicleRow(const std::string& Name) const { return Find(VehicleNames, Name); }
		int AnswerRow(const std::string& Name) const { return Find(AnswerNames, Name); }
	};

	// RulesRow: the row of DT_RoadRules to play, such as Stage3. Preset is the row of
	// DT_GameRules whose night it plays in, and RealMinutesPerDay how long an in-game
	// day takes (48 is the full game's, DT_Pacing's RealPace).
	inline FRoadDataLoad LoadRoadData(const std::string& DataFolder, const std::string& RulesRow,
		const std::string& Preset = "FullDemo", float RealMinutesPerDay = 48.f)
	{
		using namespace CrewDataDetail; // Read, FindRow and CentsCell
		using namespace RoadSim;
		FRoadDataLoad Load;
		Load.RulesRow = RulesRow;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		const FCsvTable RulesTable = Read(DataFolder, "Road/DT_RoadRules.csv", Problems);
		const std::vector<std::string>* Found = FindRow(RulesTable, RulesRow);
		if (Found == nullptr)
		{
			Problems.push_back("DT_RoadRules.csv has no row " + RulesRow);
			return Load;
		}
		const std::string RulesWhere = "DT_RoadRules.csv row " + RulesRow;
		const int Release = CaseReleaseCell(RulesTable, *Found, RulesWhere, Problems);
		const auto InUse = [Release](int RowRelease) { return RowRelease <= Release; };
		FRules& Rules = Data.Rules;
		Rules.bEnabled = true;
		Rules.MinutesPerRealSecond = static_cast<float>(MinutesPerDay) / (RealMinutesPerDay * 60.f);
		const auto Whole = [&](const char* Column) { return WholeCell(RulesTable, *Found, Column, RulesWhere, Problems); };
		const auto Number = [&](const char* Column, float& Out) { NumberCell(RulesTable, *Found, Column, Out, RulesWhere, Problems); };
		Number("SightMeters", Rules.SightMeters);
		Number("PatrolSpeedMps", Rules.PatrolSpeedMps);
		Rules.StopAgainHours = Whole("StopAgainHours");
		Rules.KnownStopAgainDays = Whole("KnownStopAgainDays");
		Rules.WindowSeconds = Whole("WindowSeconds");
		Rules.StopMinutes = Whole("StopMinutes");
		Rules.SearchMinutes = Whole("SearchMinutes");
		Rules.RefusedMinutes = Whole("RefusedMinutes");
		Rules.DogMinutes = Whole("DogMinutes");
		Number("SuspicionStart", Rules.SuspicionStart);
		Number("NightSuspicion", Rules.NightSuspicion);
		Number("KnownSuspicion", Rules.KnownSuspicion);
		Number("FumbleSuspicion", Rules.FumbleSuspicion);
		Number("WrongNameSuspicion", Rules.WrongNameSuspicion);
		Number("WarningChance", Rules.WarningChance);
		Number("OverstepChance", Rules.OverstepChance);
		Number("SmellLimitGrams", Rules.SmellLimitGrams);
		Number("SmellProofShare", Rules.SmellProofShare);
		Number("DogLimitGrams", Rules.DogLimitGrams);
		Number("DogChance", Rules.DogChance);
		Rules.CashQuestion = CentsCell(RulesTable, *Found, "CashQuestionUSD", RulesWhere, Problems);
		Number("LitersPer100Grams", Rules.LitersPer100Grams);
		Rules.EarlyMinutes = Whole("EarlyMinutes");
		Rules.LateMinutes = Whole("LateMinutes");
		Rules.TagWarnDays = Whole("TagWarnDays");
		Rules.TagRenewDays = Whole("TagRenewDays");
		Number("TalkSeconds", Rules.TalkSeconds);

		const FCsvTable Game = Read(DataFolder, "Core/DT_GameRules.csv", Problems);
		if (const std::vector<std::string>* Row = FindRow(Game, Preset))
		{
			const std::string Where = "DT_GameRules.csv row " + Preset;
			Rules.NightStartHour = WholeCell(Game, *Row, "NightStartHour", Where, Problems);
			Rules.NightEndHour = WholeCell(Game, *Row, "NightEndHour", Where, Problems);
		}
		else
		{
			Problems.push_back("DT_GameRules.csv has no row " + Preset);
		}

		const FCsvTable Travel = Read(DataFolder, "World/DT_TravelModes.csv", Problems);
		if (const std::vector<std::string>* Walk = FindRow(Travel, "Walk"))
		{
			NumberCell(Travel, *Walk, "SpeedMps", Data.WalkSpeedMps, "DT_TravelModes.csv row Walk", Problems);
			NumberCell(Travel, *Walk, "CarryLiters", Data.WalkLiters, "DT_TravelModes.csv row Walk", Problems);
		}
		else
		{
			Problems.push_back("DT_TravelModes.csv has no row Walk");
		}

		const FCsvTable Places = Read(DataFolder, "Road/DT_CarryPlaces.csv", Problems);
		bool bPlaceSeen[PlaceCount] = {};
		for (const std::vector<std::string>& Row : Places.Rows)
		{
			const std::string Where = "DT_CarryPlaces.csv row " + Row[0];
			const int Place = CaseSim::FindName(PlaceNames, PlaceCount, Row[0].c_str());
			if (Place < 0)
			{
				Problems.push_back(Where + ": the road model has no place by this name");
				continue;
			}
			bPlaceSeen[Place] = true;
			FPlaceRow& Out = Data.Places[Place];
			NumberCell(Places, Row, "Liters", Out.Liters, Where, Problems);
			Out.bNeedsCar = CaseBoolCell(Places, Row, "bNeedsCar", Where, Problems);
			NumberCell(Places, Row, "HandOverSeconds", Out.HandOverSeconds, Where, Problems);
			NumberCell(Places, Row, "SmellShare", Out.SmellShare, Where, Problems);
			Out.bInSight = CaseBoolCell(Places, Row, "bInSight", Where, Problems);
			Out.bPatDown = CaseBoolCell(Places, Row, "bPatDown", Where, Problems);
			Out.bPatDownInCar = CaseBoolCell(Places, Row, "bPatDownInCar", Where, Problems);
			NumberCell(Places, Row, "FindChance", Out.FindChance, Where, Problems);
			Out.bCostsCar = CaseBoolCell(Places, Row, "bCostsCar", Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Places, Row, Where, Problems));
		}
		for (int Place = 0; Place < PlaceCount; ++Place)
		{
			if (!bPlaceSeen[Place])
			{
				Problems.push_back(std::string("DT_CarryPlaces.csv has no row ") + PlaceNames[Place]);
			}
		}

		const FCsvTable Reasons = Read(DataFolder, "Road/DT_StopReasons.csv", Problems);
		int LastReason = -1;
		bool bReasonSeen[ReasonCount] = {};
		for (const std::vector<std::string>& Row : Reasons.Rows)
		{
			const std::string Where = "DT_StopReasons.csv row " + Row[0];
			const int Reason = CaseSim::FindName(ReasonNames, ReasonCount, Row[0].c_str());
			if (Reason < 0)
			{
				Problems.push_back(Where + ": the road model has no reason by this name");
				continue;
			}
			if (Reason < LastReason)
			{
				Problems.push_back(Where + ": out of order. Officers act on the first reason that catches their eye, in the table's order");
			}
			LastReason = Reason;
			bReasonSeen[Reason] = true;
			FReasonRow& Out = Data.Reasons[Reason];
			Out.Kind = static_cast<EKind>(CaseNameCell(Reasons, Row, "Kind", KindNames, KindCount, "a kind of reason", Where, Problems));
			Out.Applies = static_cast<EApplies>(CaseNameCell(Reasons, Row, "AppliesTo", AppliesNames, AppliesCount,
				"who a reason applies to", Where, Problems));
			NumberCell(Reasons, Row, "StopChanceDay", Out.ChanceDay, Where, Problems);
			NumberCell(Reasons, Row, "StopChanceNight", Out.ChanceNight, Where, Problems);
			Out.Ticket = CentsCell(Reasons, Row, "TicketUSD", Where, Problems);
			Out.Fix = CentsCell(Reasons, Row, "FixUSD", Where, Problems);
			Out.FixMinutes = WholeCell(Reasons, Row, "FixMinutes", Where, Problems);
			NumberCell(Reasons, Row, "ChancePerKm", Out.ChancePerKm, Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Reasons, Row, Where, Problems));
		}
		for (int Reason = 0; Reason < ReasonCount; ++Reason)
		{
			if (!bReasonSeen[Reason])
			{
				Problems.push_back(std::string("DT_StopReasons.csv has no row ") + ReasonNames[Reason]);
			}
		}

		const FCsvTable Answers = Read(DataFolder, "Road/DT_StopAnswers.csv", Problems);
		for (const std::vector<std::string>& Row : Answers.Rows)
		{
			const std::string Where = "DT_StopAnswers.csv row " + Row[0];
			if (Data.AnswerCount >= MaxAnswers)
			{
				Problems.push_back(Where + ": more rows than the road model allows");
				continue;
			}
			FAnswerRow& Out = Data.Answers[Data.AnswerCount++];
			Load.AnswerNames.push_back(Row[0]);
			Out.Question = static_cast<EQuestion>(CaseNameCell(Answers, Row, "Question", QuestionNames, QuestionCount, "a question", Where, Problems));
			Out.Effect = static_cast<EEffect>(CaseNameCell(Answers, Row, "Effect", EffectNames, EffectCount, "an effect", Where, Problems));
			NumberCell(Answers, Row, "Suspicion", Out.Suspicion, Where, Problems);
			Out.NeedsLevel = WholeCell(Answers, Row, "NeedsLevel", Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Answers, Row, Where, Problems));
		}

		const FCsvTable Vehicles = Read(DataFolder, "Road/DT_Vehicles.csv", Problems);
		for (const std::vector<std::string>& Row : Vehicles.Rows)
		{
			const std::string Where = "DT_Vehicles.csv row " + Row[0];
			if (Data.VehicleCount >= MaxVehicleRows)
			{
				Problems.push_back(Where + ": more rows than the road model allows");
				continue;
			}
			FVehicleRow& Out = Data.Vehicles[Data.VehicleCount++];
			Load.VehicleNames.push_back(Row[0]);
			const std::string Mode = Cell(Vehicles, Row, "TravelMode");
			if (const std::vector<std::string>* Way = FindRow(Travel, Mode))
			{
				const std::string ModeWhere = "DT_TravelModes.csv row " + Mode;
				NumberCell(Travel, *Way, "SpeedMps", Out.SpeedMps, ModeWhere, Problems);
				NumberCell(Travel, *Way, "CarryLiters", Out.Liters, ModeWhere, Problems);
				Out.bHasPlates = CaseBoolCell(Travel, *Way, "bHasPlates", ModeWhere, Problems);
				Out.bStoppedAtCheckpoints = CaseBoolCell(Travel, *Way, "bStoppedAtCheckpoints", ModeWhere, Problems);
			}
			else
			{
				Problems.push_back(Where + ": TravelMode " + Mode + " is not a row of DT_TravelModes");
			}
			Out.StartsWith = Cell(Vehicles, Row, "StartsWith") == "None" ? -1
				: CaseNameCell(Vehicles, Row, "StartsWith", ReasonNames, ReasonCount, "a stop reason", Where, Problems, -1);
			Out.TagDays = WholeCell(Vehicles, Row, "TagDays", Where, Problems);
			Out.bInYourName = CaseBoolCell(Vehicles, Row, "bInYourName", Where, Problems);
			NumberCell(Vehicles, Row, "WearTimes", Out.WearTimes, Where, Problems);
			NumberCell(Vehicles, Row, "ParkSeconds", Out.ParkSeconds, Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Vehicles, Row, Where, Problems));
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}

	// The road for one DT_GameRules preset, such as FullDemo, the way the game will
	// switch it: the DT_RoadRules row the preset's RoadRules column names, or no
	// road for None.
	inline FRoadDataLoad LoadRoadDataForPreset(const std::string& DataFolder, const std::string& Preset)
	{
		FRoadDataLoad Load;
		const FCsvTable Game = CrewDataDetail::Read(DataFolder, "Core/DT_GameRules.csv", Load.Problems);
		const std::vector<std::string>* Row = CrewDataDetail::FindRow(Game, Preset);
		if (Row == nullptr)
		{
			Load.Problems.push_back("DT_GameRules.csv has no row " + Preset);
			return Load;
		}
		Load.RulesRow = Cell(Game, *Row, "RoadRules");
		if (Load.RulesRow.empty())
		{
			Load.Problems.push_back("DT_GameRules.csv has no RoadRules column");
		}
		else if (Load.RulesRow != "None")
		{
			float RealMinutes = 0.f;
			NumberCell(Game, *Row, "RealMinutesPerGameDay", RealMinutes, "DT_GameRules.csv row " + Preset, Load.Problems);
			return LoadRoadData(DataFolder, Load.RulesRow, Preset, RealMinutes);
		}
		return Load;
	}
}
