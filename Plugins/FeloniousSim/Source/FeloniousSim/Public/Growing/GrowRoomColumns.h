// The columns of DT_GrowRoomRules, DT_GrowProblems and DT_GrowRemedies, in plain C++.
//
// Like PlantModelColumns.h: every number column is listed once with a sanity range.
// The automated tests read the CSV files in Data/Growing with these lists and fail if
// a column is missing, misspelled or out of range, or if GrowRoomRows.h (the Unreal
// side) drifts from them. The ranges only catch typing mistakes; balance lives in the
// data tables.
//
// Adding a column: add the field to its struct, add a line here, add the same name to
// GrowRoomRows.h and GrowRoomRows.cpp, add the column to the CSV, and add it to TABLES
// in Tools/check-data.py. The tests say which of those steps is missing.

#pragma once

#include "Growing/GrowProblems.h"
#include "Growing/GrowRoom.h"
#include "Growing/PlantModelColumns.h"

namespace PlantSim
{
	// DT_GrowRoomRules: the row name is the preset (the same as in DT_PlantRules), then
	// Version, the switch, SoakedHarvestVersion (a whole number) and these.
	inline constexpr const char* RoomVersionColumn = "Version";
	inline constexpr const char* RoomSwitchColumn = "bGrowProblems";
	inline constexpr const char* RoomSoakedVersionColumn = "SoakedHarvestVersion";

	inline constexpr TNumberColumn<FRoomRules> RoomNumberColumns[] = {
		{ "OutsideTempC", &FRoomRules::OutsideTempC, 0.f, 45.f },
		{ "OutsideHumidity", &FRoomRules::OutsideHumidity, 0.f, 1.f },
		{ "RoomCubicMeters", &FRoomRules::RoomCubicMeters, 0.f, 1000.f },
		{ "HeatLossShut", &FRoomRules::HeatLossShut, 0.f, 1000.f },
		{ "HeatLossOpen", &FRoomRules::HeatLossOpen, 0.f, 1000.f },
		{ "HeatHeld", &FRoomRules::HeatHeld, 0.f, 1000.f },
		{ "AirSwapsShut", &FRoomRules::AirSwapsShut, 0.f, 200.f },
		{ "AirSwapsOpen", &FRoomRules::AirSwapsOpen, 0.f, 200.f },
		{ "AirSwapsPerCoolingWatt", &FRoomRules::AirSwapsPerCoolingWatt, 0.f, 10.f },
		{ "FullAirflow", &FRoomRules::FullAirflow, 0.f, 100.f },
		{ "PotLiters", &FRoomRules::PotLiters, 0.f, 200.f },
		{ "SoilDryingKpa", &FRoomRules::SoilDryingKpa, 0.f, 10.f },
		{ "SoilDryingLeast", &FRoomRules::SoilDryingLeast, 0.f, 1.f },
		{ "SoilDryingMost", &FRoomRules::SoilDryingMost, 0.f, 10.f },
		{ "BudDryingKpa", &FRoomRules::BudDryingKpa, 0.f, 10.f },
		{ "StillAirDrying", &FRoomRules::StillAirDrying, 0.f, 1.f },
		{ "ProblemPressure", &FRoomRules::ProblemPressure, 0.f, 5.f },
		{ "ProblemSpeed", &FRoomRules::ProblemSpeed, 0.f, 5.f },
		{ "HardinessHelps", &FRoomRules::HardinessHelps, 0.f, 1.f },
		{ "StressHelps", &FRoomRules::StressHelps, 0.f, 5.f },
		{ "StartPh", &FRoomRules::StartPh, 0.f, 9.f },
		{ "PhLow", &FRoomRules::PhLow, 0.f, 9.f },
		{ "PhHigh", &FRoomRules::PhHigh, 0.f, 9.f },
		{ "PhLockoutSpan", &FRoomRules::PhLockoutSpan, 0.f, 5.f },
		{ "TapWaterPh", &FRoomRules::TapWaterPh, 0.f, 9.f },
		{ "GoodWaterPh", &FRoomRules::GoodWaterPh, 0.f, 9.f },
		{ "PhPerPot", &FRoomRules::PhPerPot, 0.f, 1.f },
		{ "PhDropPerFeed", &FRoomRules::PhDropPerFeed, 0.f, 5.f },
		{ "ResidueFadePerDay", &FRoomRules::ResidueFadePerDay, 0.f, 5.f },
		{ "ResidueTaint", &FRoomRules::ResidueTaint, 0.f, 100.f },
		{ "SoakedHarvestMoldDays", &FRoomRules::SoakedHarvestMoldDays, 0.f, 30.f },
		{ "MoldSpread", &FRoomRules::MoldSpread, 0.f, 5.f },
		{ "PickOverLoss", &FRoomRules::PickOverLoss, 0.f, 1.f },
		{ "PickOverLeaves", &FRoomRules::PickOverLeaves, 0.f, 1.f },
		{ "JarDampActivity", &FRoomRules::JarDampActivity, 0.f, 1.f },
		{ "JarMoldPace", &FRoomRules::JarMoldPace, 0.f, 1.f },
		{ "BadBatchSafety", &FRoomRules::BadBatchSafety, 0.f, 100.f },
	};

	// Checks every column against its range, and that a row that switches grow problems on
	// has the numbers the air needs. A row that is off may leave them at 0 ("not used in
	// this preset"). Report(Column, Problem) is called once per problem. Returns how many
	// problems there were.
	template <typename TReport>
	int ValidateRoomRules(const FRoomRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, RoomNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Rules.Version >= 1 && Rules.Version <= 6, RoomVersionColumn, "must be a demo version from 1 to 6");
		if (Rules.bGrowProblems)
		{
			Require(Rules.Version >= 4, RoomVersionColumn, "must be 4 or later when grow problems are on: earlier versions play without them");
			Require(Rules.OutsideTempC > 0.f, "OutsideTempC", "must be above 0");
			Require(Rules.OutsideHumidity > 0.f, "OutsideHumidity", "must be above 0");
			Require(Rules.RoomCubicMeters > 0.f, "RoomCubicMeters", "must be above 0");
			Require(Rules.HeatLossShut > 0.f, "HeatLossShut", "must be above 0, or the lamp heats the closet without end");
			Require(Rules.HeatLossOpen >= Rules.HeatLossShut, "HeatLossOpen", "must be at least HeatLossShut");
			Require(Rules.AirSwapsShut > 0.f, "AirSwapsShut", "must be above 0, or damp air never leaves");
			Require(Rules.AirSwapsOpen >= Rules.AirSwapsShut, "AirSwapsOpen", "must be at least AirSwapsShut");
			Require(Rules.FullAirflow > 0.f, "FullAirflow", "must be above 0");
			Require(Rules.SoilDryingKpa > 0.f, "SoilDryingKpa", "must be above 0");
			Require(Rules.SoilDryingMost >= 1.f, "SoilDryingMost", "must be at least 1");
			Require(Rules.BudDryingKpa > 0.f, "BudDryingKpa", "must be above 0");
			Require(Rules.ProblemPressure > 0.f, "ProblemPressure", "must be above 0, or no pest or mold ever grows");
			Require(Rules.ProblemSpeed > 0.f, "ProblemSpeed", "must be above 0, or pests and mold stand still");
			Require(Rules.PhLow > 0.f && Rules.PhLow < Rules.PhHigh, "PhLow", "must be above 0 and below PhHigh");
			Require(Rules.StartPh >= Rules.PhLow && Rules.StartPh <= Rules.PhHigh, "StartPh", "must be between PhLow and PhHigh: fresh soil feeds a plant");
			Require(Rules.GoodWaterPh >= Rules.PhLow && Rules.GoodWaterPh <= Rules.PhHigh, "GoodWaterPh", "must be between PhLow and PhHigh");
			Require(Rules.PhLockoutSpan > 0.f, "PhLockoutSpan", "must be above 0");
			Require(Rules.TapWaterPh > 0.f, "TapWaterPh", "must be above 0");
			Require(Rules.ResidueFadePerDay > 0.f, "ResidueFadePerDay", "must be above 0, or leaf spray never wears off");
			Require(Rules.JarDampActivity > 0.f, "JarDampActivity", "must be above 0");
			Require(Rules.JarMoldPace > 0.f, "JarMoldPace", "must be above 0, or a damp jar never molds");
		}
		// The harvest rules start in version 3, on every row, because version 3 is played on version one's row.
		Require(Rules.SoakedHarvestVersion >= 3 && Rules.SoakedHarvestVersion <= 6, RoomSoakedVersionColumn,
			"must be 3 to 6: versions 1 and 2 play without moldy batches");
		Require(Rules.SoakedHarvestMoldDays > 0.f, "SoakedHarvestMoldDays", "must be above 0");
		Require(Rules.BadBatchSafety > 0.f, "BadBatchSafety", "must be above 0, or nobody ever sees that a batch is bad");
		return Problems;
	}

	// DT_GrowProblems: the row name is the problem, then these four, then the numbers. DisplayName
	// and Notes are for people: the code doesn't read them.
	inline constexpr const char* ProblemVersionColumn = "Version";
	inline constexpr const char* ProblemShapeColumn = "ShapeSign";
	inline constexpr const char* ProblemLivingColumn = "bLiving";
	inline constexpr const char* ProblemTextColumns[] = { "DisplayName", "LooksLike", "ColorHelp" };

	inline constexpr TNumberColumn<FProblemRule> ProblemNumberColumns[] = {
		{ "GrowthPerDay", &FProblemRule::GrowthPerDay, 0.01f, 12.f },
		{ "FadePerDay", &FProblemRule::FadePerDay, 0.01f, 12.f },
		{ "TempFromC", &FProblemRule::TempFromC, 0.f, 60.f },
		{ "TempFullC", &FProblemRule::TempFullC, 0.f, 60.f },
		{ "HumidityFrom", &FProblemRule::HumidityFrom, 0.f, 1.f },
		{ "HumidityFull", &FProblemRule::HumidityFull, 0.f, 1.f },
		{ "WetSoilFrom", &FProblemRule::WetSoilFrom, 0.f, 1.f },
		{ "WetSoilFull", &FProblemRule::WetSoilFull, 0.f, 1.f },
		{ "StillAirShare", &FProblemRule::StillAirShare, 0.f, 1.f },
		{ "NeedsBuds", &FProblemRule::NeedsBuds, 0.f, 1.f },
		{ "AlwaysAround", &FProblemRule::AlwaysAround, 0.f, 0.2f },
		{ "Sheds", &FProblemRule::Sheds, 0.f, 1.f },
		{ "LingersDays", &FProblemRule::LingersDays, 0.f, 100.f },
		{ "SeenFrom", &FProblemRule::SeenFrom, 0.01f, 0.9f },
		{ "LoupeFrom", &FProblemRule::LoupeFrom, 0.01f, 0.9f },
		{ "GoneBelow", &FProblemRule::GoneBelow, 0.f, 0.9f },
		{ "CareLoss", &FProblemRule::CareLoss, 0.f, 1.f },
		{ "BudLossPerDay", &FProblemRule::BudLossPerDay, 0.f, 5.f },
		{ "HarvestMoldDays", &FProblemRule::HarvestMoldDays, 0.f, 30.f },
		{ "HarvestCareLoss", &FProblemRule::HarvestCareLoss, 0.f, 1.f },
	};

	template <typename TReport>
	int ValidateProblem(const FProblemRule& Rule, TReport&& Report)
	{
		int Problems = CheckRanges(Rule, ProblemNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Rule.Version >= 4 && Rule.Version <= 6, ProblemVersionColumn, "must be 4 to 6: earlier versions play without grow problems");
		Require(Rule.Shape != ESign::None, ProblemShapeColumn, "must be a shape sign: a color alone can't be seen by everyone");
		Require(Rule.GoneBelow < Rule.SeenFrom, "GoneBelow", "must be below SeenFrom, or it's cured the moment it shows");
		Require(Rule.LoupeFrom <= Rule.SeenFrom, "LoupeFrom", "must be SeenFrom or less: a loupe never sees less than the eye");
		if (Rule.bLiving)
		{
			Require(Rule.AlwaysAround > 0.f, "AlwaysAround", "must be above 0 for a living problem, or it can never start");
			Require(Rule.AlwaysAround < Rule.GoneBelow, "AlwaysAround", "must be below GoneBelow, or it can never be cured");
			Require(Rule.Sheds <= 0.f || Rule.LingersDays > 0.f, "LingersDays", "must be above 0 when it sheds into the room");
		}
		return Problems;
	}

	// DT_GrowRemedies: the row name is the remedy, then Version, these texts and the numbers.
	// Item is the DT_Equipment row it uses up, or None for something done by hand.
	inline constexpr const char* RemedyVersionColumn = "Version";
	inline constexpr const char* RemedyTextColumns[] = { "DisplayName", "Item", "Notes" };

	inline constexpr TNumberColumn<FRemedy> RemedyNumberColumns[] = {
		{ "SpiderMites", &FRemedy::SpiderMites, 0.f, 10.f },
		{ "FungusGnats", &FRemedy::FungusGnats, 0.f, 10.f },
		{ "PowderyMildew", &FRemedy::PowderyMildew, 0.f, 10.f },
		{ "BudRot", &FRemedy::BudRot, 0.f, 10.f },
		{ "RootRot", &FRemedy::RootRot, 0.f, 10.f },
		{ "WorksDays", &FRemedy::WorksDays, 0.f, 60.f },
		{ "BudsLost", &FRemedy::BudsLost, 0.f, 5.f },
		{ "Residue", &FRemedy::Residue, 0.f, 1.f },
		{ "FixesPh", &FRemedy::FixesPh, 0.f, 1.f },
		{ "CleansRoom", &FRemedy::CleansRoom, 0.f, 1.f },
	};

	template <typename TReport>
	int ValidateRemedy(const FRemedy& Remedy, TReport&& Report)
	{
		int Problems = CheckRanges(Remedy, RemedyNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Remedy.Version >= 4 && Remedy.Version <= 6, RemedyVersionColumn, "must be 4 to 6: earlier versions play without grow problems");
		const float Shares[] = { Remedy.SpiderMites, Remedy.FungusGnats, Remedy.PowderyMildew, Remedy.BudRot, Remedy.RootRot };
		float Most = 0.f;
		for (const float Share : Shares)
		{
			Most = Share > Most ? Share : Most;
		}
		// Used at once, a share is a share; a trap or a helpful bug takes a share a day, so it can be more.
		Require(Remedy.WorksDays > 0.f || Most <= 1.f, "WorksDays", "must be above 0 when a share is above 1");
		Require(Most > 0.f || Remedy.FixesPh > 0.f || Remedy.CleansRoom > 0.f, "SpiderMites", "or another number must be above 0, or the remedy does nothing");
		return Problems;
	}
}
