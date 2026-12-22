// Reads the stash's numbers for the tests: the Demo row of Data/Crafting/DT_StashRules.csv
// and the Stash_Floorboard row of Data/Growing/DT_Equipment.csv, the same files Unreal will
// import. The stash is on when the Version of both rows is at or below the preset's
// DemoVersion, as the game will do it, so an earlier demo loads it switched off. The cash
// bricks that can go in it load the same way, with a version of their own (CashData.h).

#pragma once

#include "CashData.h"
#include "HeatData.h" // the cell readers
#include "PlantData.h"

#include "Storage/StashModel.h"
#include "Storage/StashModelColumns.h"

#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FStashDataLoad
	{
		StashSim::FData Data;
		int DemoVersion = 0;
		std::vector<std::string> Problems;
	};

	// Preset is a row of DT_GameRules. PlayAsVersion, when above 0, plays it as that demo
	// version instead of its own.
	inline FStashDataLoad LoadStashData(const std::string& DataFolder, const std::string& Preset, int PlayAsVersion = 0)
	{
		FStashDataLoad Load;
		std::vector<std::string>& Problems = Load.Problems;

		// A table's row by name, or nullptr with the problem noted.
		const auto RowOf = [&Problems](const FCsvTable& Table, const std::string& File, const std::string& Name)
		{
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			for (const std::vector<std::string>& Row : Table.Rows)
			{
				if (!Row.empty() && Row[0] == Name)
				{
					return &Row;
				}
			}
			Problems.push_back(File + " has no row " + Name);
			return static_cast<const std::vector<std::string>*>(nullptr);
		};

		const FCsvTable Game = ReadCsv(DataFolder + "/Core/DT_GameRules.csv");
		const FCsvTable Rules = ReadCsv(DataFolder + "/Crafting/DT_StashRules.csv");
		const FCsvTable Gear = ReadCsv(DataFolder + "/Growing/DT_Equipment.csv");
		const std::vector<std::string>* GameRow = RowOf(Game, "DT_GameRules.csv", Preset);
		const std::vector<std::string>* RulesRow = RowOf(Rules, "DT_StashRules.csv", "Demo");
		const std::vector<std::string>* SpotRow = RowOf(Gear, "DT_Equipment.csv", "Stash_Floorboard");
		if (GameRow == nullptr || RulesRow == nullptr || SpotRow == nullptr)
		{
			return Load;
		}

		Load.DemoVersion = PlayAsVersion > 0 ? PlayAsVersion
			: WholeCell(Game, *GameRow, "DemoVersion", "DT_GameRules.csv row " + Preset, Problems);

		const std::string RulesWhere = "DT_StashRules.csv row Demo";
		const std::vector<std::string> RulesText(std::begin(StashSim::RulesTextColumns), std::end(StashSim::RulesTextColumns));
		CheckHeader(Rules, RulesText, StashSim::RulesNumberColumns, "DT_StashRules.csv", Problems);
		ReadNumbers(Rules, *RulesRow, StashSim::RulesNumberColumns, Load.Data.Rules, RulesWhere, Problems);

		const std::string SpotWhere = "DT_Equipment.csv row Stash_Floorboard";
		ReadNumbers(Gear, *SpotRow, StashSim::SpotNumberColumns, Load.Data.Spot, SpotWhere, Problems);
		if (Cell(Gear, *SpotRow, "Effect") != "Concealment")
		{
			Problems.push_back(SpotWhere + ": Effect must be Concealment, or EffectAmount isn't how well it hides");
		}

		Load.Data.bEnabled = WholeCell(Rules, *RulesRow, "Version", RulesWhere, Problems) <= Load.DemoVersion
			&& WholeCell(Gear, *SpotRow, "Version", SpotWhere, Problems) <= Load.DemoVersion;

		const FCashDataLoad Cash = LoadCashData(DataFolder, Preset, PlayAsVersion);
		Load.Data.Bricks = Cash.Data;
		Problems.insert(Problems.end(), Cash.Problems.begin(), Cash.Problems.end());

		StashSim::ValidateData(Load.Data, [&Problems](const char* Column, const char* Problem)
		{
			Problems.push_back(std::string("the stash's ") + Column + " " + Problem);
		});
		return Load;
	}
}
