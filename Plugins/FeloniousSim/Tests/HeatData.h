// Reads the heat numbers for the tests: Data/Heat/DT_HeatEvents.csv,
// Data/Heat/DT_HeatLevels.csv, one row of Data/Heat/DT_HeatRules.csv and one row
// of Data/Core/DT_GameRules.csv, the same files Unreal imports. Rows from a later demo version than the game rules
// row's DemoVersion are left out, as the game does.
//
// Every heat event and response is matched to a name in HeatModel.h, so a typo
// in a row name, NoticedBy or ResponseEvent fails the tests instead of quietly
// doing nothing in the game.

#pragma once

#include "Heat/HeatModel.h"
#include "PlantData.h" // the CSV reader

#include <string>
#include <vector>

namespace SimTest
{
	struct FHeatDataLoad
	{
		HeatSim::FData Data;
		int DemoVersion = 0;
		std::vector<std::string> LevelNames; // DT_HeatLevels row names in use, in order
		std::vector<std::string> Problems;
	};

	inline std::string Cell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column)
	{
		const int Index = ColumnIndex(Table, Column);
		return Index >= 0 && Index < static_cast<int>(Row.size()) ? Row[static_cast<size_t>(Index)] : "";
	}

	inline bool NumberCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
		float& Out, const std::string& Where, std::vector<std::string>& Problems)
	{
		if (ColumnIndex(Table, Column) < 0)
		{
			Problems.push_back(Where + ": column " + Column + " is missing");
			return false;
		}
		if (!ParseNumber(Cell(Table, Row, Column), Out))
		{
			Problems.push_back(Where + ": " + Column + " isn't a number: '" + Cell(Table, Row, Column) + "'");
			return false;
		}
		return true;
	}

	inline int WholeCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
		const std::string& Where, std::vector<std::string>& Problems)
	{
		float Value = 0.f;
		NumberCell(Table, Row, Column, Value, Where, Problems);
		return static_cast<int>(Value);
	}

	// GameRulesRow: the row of DT_GameRules to play, such as FullDemo or VersionOne.
	// HeatRulesRow: the row of DT_HeatRules, Demo unless a test says otherwise.
	// AsVersion: play that row as another demo version, to see what an earlier build has; 0 keeps its own.
	inline FHeatDataLoad LoadHeatData(const std::string& DataFolder, const std::string& GameRulesRow,
		const std::string& HeatRulesRow = "Demo", int AsVersion = 0)
	{
		FHeatDataLoad Load;
		HeatSim::FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		const FCsvTable Rules = ReadCsv(DataFolder + "/Core/DT_GameRules.csv");
		Problems.insert(Problems.end(), Rules.Problems.begin(), Rules.Problems.end());
		bool bFoundRules = false;
		for (const std::vector<std::string>& Row : Rules.Rows)
		{
			if (Row.empty() || Row[0] != GameRulesRow)
			{
				continue;
			}
			bFoundRules = true;
			const std::string Where = "DT_GameRules.csv row " + GameRulesRow;
			Load.DemoVersion = AsVersion > 0 ? AsVersion : WholeCell(Rules, Row, "DemoVersion", Where, Problems);
			Data.Rules.WakeUpHour = WholeCell(Rules, Row, "WakeUpHour", Where, Problems);
			Data.Rules.NightStartHour = WholeCell(Rules, Row, "NightStartHour", Where, Problems);
			Data.Rules.NightEndHour = WholeCell(Rules, Row, "NightEndHour", Where, Problems);
			Data.Rules.MaxVisitorsPerDay = WholeCell(Rules, Row, "MaxVisitorsPerDay", Where, Problems);
			NumberCell(Rules, Row, "NightNoiseLimitDb", Data.Rules.NightNoiseLimitDb, Where, Problems);
			NumberCell(Rules, Row, "PowerSpikePercent", Data.Rules.PowerSpikePercent, Where, Problems);
		}
		if (!bFoundRules)
		{
			Problems.push_back("DT_GameRules.csv has no row " + GameRulesRow);
		}

		const FCsvTable HeatRules = ReadCsv(DataFolder + "/Heat/DT_HeatRules.csv");
		Problems.insert(Problems.end(), HeatRules.Problems.begin(), HeatRules.Problems.end());
		bool bFoundHeatRules = false;
		for (const std::vector<std::string>& Row : HeatRules.Rows)
		{
			if (Row.empty() || Row[0] != HeatRulesRow)
			{
				continue;
			}
			bFoundHeatRules = true;
			const std::string Where = "DT_HeatRules.csv row " + HeatRulesRow;
			HeatSim::FResponseRules& Out = Data.Responses;
			Out.InspectionDelayDays = WholeCell(HeatRules, Row, "InspectionDelayDays", Where, Problems);
			Out.InspectionHour = WholeCell(HeatRules, Row, "InspectionHour", Where, Problems);
			NumberCell(HeatRules, Row, "InspectionOdorLimit", Out.InspectionOdorLimit, Where, Problems);
			NumberCell(HeatRules, Row, "InspectionGrowSeenTimes", Out.InspectionGrowSeenTimes, Where, Problems);
			NumberCell(HeatRules, Row, "KnockHideSeconds", Out.KnockHideSeconds, Where, Problems);
			NumberCell(HeatRules, Row, "KnockPassedHeatCutPercent", Out.KnockPassedHeatCutPercent, Where, Problems);
		}
		if (!bFoundHeatRules)
		{
			Problems.push_back("DT_HeatRules.csv has no row " + HeatRulesRow);
		}

		const FCsvTable Events = ReadCsv(DataFolder + "/Heat/DT_HeatEvents.csv");
		Problems.insert(Problems.end(), Events.Problems.begin(), Events.Problems.end());
		bool bSeen[HeatSim::EventCount] = {};
		for (const std::vector<std::string>& Row : Events.Rows)
		{
			const std::string Where = "DT_HeatEvents.csv row " + Row[0];
			const int Index = HeatSim::FindName(HeatSim::EventNames, HeatSim::EventCount, Row[0].c_str());
			if (Index < 0)
			{
				Problems.push_back(Where + ": the heat model has no event by this name, so nothing would ever add it");
				continue;
			}
			if (bSeen[Index])
			{
				Problems.push_back(Where + ": the row name is used twice");
			}
			bSeen[Index] = true;
			HeatSim::FEventRow& Out = Data.Events[Index];
			const int Version = WholeCell(Events, Row, "Version", Where, Problems);
			NumberCell(Events, Row, "HeatAdded", Out.HeatAdded, Where, Problems);
			NumberCell(Events, Row, "FadeDays", Out.FadeDays, Where, Problems);
			const std::string Witness = Cell(Events, Row, "NoticedBy");
			const int WitnessIndex = HeatSim::FindName(HeatSim::WitnessNames, HeatSim::WitnessCount, Witness.c_str());
			if (WitnessIndex < 0)
			{
				Problems.push_back(Where + ": NoticedBy '" + Witness + "' isn't a witness the heat model knows");
			}
			else
			{
				Out.NoticedBy = static_cast<HeatSim::EWitness>(WitnessIndex);
			}
			Out.bActive = Version <= Load.DemoVersion;
		}
		for (int Index = 0; Index < HeatSim::EventCount; ++Index)
		{
			if (!bSeen[Index])
			{
				Problems.push_back(std::string("DT_HeatEvents.csv has no row ") + HeatSim::EventNames[Index]);
			}
		}

		const FCsvTable Levels = ReadCsv(DataFolder + "/Heat/DT_HeatLevels.csv");
		Problems.insert(Problems.end(), Levels.Problems.begin(), Levels.Problems.end());
		for (const std::vector<std::string>& Row : Levels.Rows)
		{
			const std::string Where = "DT_HeatLevels.csv row " + Row[0];
			HeatSim::FLevelRow Level;
			const int Version = WholeCell(Levels, Row, "Version", Where, Problems);
			NumberCell(Levels, Row, "MinHeat", Level.MinHeat, Where, Problems);
			NumberCell(Levels, Row, "ChancePerDay", Level.ChancePerDay, Where, Problems);
			const std::string Response = Cell(Levels, Row, "ResponseEvent");
			const int ResponseIndex = HeatSim::FindName(HeatSim::ResponseNames, HeatSim::ResponseCount, Response.c_str());
			if (ResponseIndex < 0)
			{
				Problems.push_back(Where + ": ResponseEvent '" + Response + "' isn't a response the heat model knows");
			}
			else
			{
				Level.Response = static_cast<HeatSim::EResponse>(ResponseIndex);
			}
			const std::string Once = Cell(Levels, Row, "bOnlyOnce");
			if (Once != "True" && Once != "False")
			{
				Problems.push_back(Where + ": bOnlyOnce must be True or False, not '" + Once + "'");
			}
			Level.bOnlyOnce = Once == "True";
			if (Version > Load.DemoVersion)
			{
				continue;
			}
			if (Data.LevelCount >= HeatSim::MaxLevels)
			{
				Problems.push_back(Where + ": more levels than the heat model allows");
				continue;
			}
			Data.Levels[Data.LevelCount++] = Level;
			Load.LevelNames.push_back(Row[0]);
		}

		HeatSim::ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}
}
