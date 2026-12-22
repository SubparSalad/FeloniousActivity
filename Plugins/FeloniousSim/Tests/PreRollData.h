// Reads the numbers for pre-rolls for the tests: the Demo row of
// Data/Economy/DT_PreRollRules.csv and the grams that the Roll_PreRolls recipe takes, the
// same files Unreal will import. Pre-rolls are on when the Version of both rows is at or
// below the preset's DemoVersion, as the game will do it, so an earlier demo loads them
// switched off.

#pragma once

#include "HeatData.h" // the cell readers
#include "PlantData.h"

#include "Economy/PreRolls.h"
#include "Economy/PreRollsColumns.h"

#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FPreRollDataLoad
	{
		PreRollSim::FData Data;
		int DemoVersion = 0;
		std::vector<std::string> Problems;
	};

	// Preset is a row of DT_GameRules. PlayAsVersion, when above 0, plays it as that demo
	// version instead of its own.
	inline FPreRollDataLoad LoadPreRollData(const std::string& DataFolder, const std::string& Preset, int PlayAsVersion = 0)
	{
		FPreRollDataLoad Load;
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
		const FCsvTable Rules = ReadCsv(DataFolder + "/Economy/DT_PreRollRules.csv");
		const FCsvTable Recipes = ReadCsv(DataFolder + "/Crafting/DT_Recipes.csv");
		const std::vector<std::string>* GameRow = RowOf(Game, "DT_GameRules.csv", Preset);
		const std::vector<std::string>* RulesRow = RowOf(Rules, "DT_PreRollRules.csv", "Demo");
		const std::vector<std::string>* RecipeRow = RowOf(Recipes, "DT_Recipes.csv", "Roll_PreRolls");
		if (GameRow == nullptr || RulesRow == nullptr || RecipeRow == nullptr)
		{
			return Load;
		}

		Load.DemoVersion = PlayAsVersion > 0 ? PlayAsVersion
			: WholeCell(Game, *GameRow, "DemoVersion", "DT_GameRules.csv row " + Preset, Problems);

		const std::string RulesWhere = "DT_PreRollRules.csv row Demo";
		const std::vector<std::string> RulesText(std::begin(PreRollSim::RulesTextColumns), std::end(PreRollSim::RulesTextColumns));
		CheckHeader(Rules, RulesText, PreRollSim::RulesNumberColumns, "DT_PreRollRules.csv", Problems);
		ReadNumbers(Rules, *RulesRow, PreRollSim::RulesNumberColumns, Load.Data.Rules, RulesWhere, Problems);

		const std::string RecipeWhere = "DT_Recipes.csv row Roll_PreRolls";
		NumberCell(Recipes, *RecipeRow, "Input1Amount", Load.Data.ShakeGrams, RecipeWhere, Problems);

		Load.Data.bEnabled = WholeCell(Rules, *RulesRow, "Version", RulesWhere, Problems) <= Load.DemoVersion
			&& WholeCell(Recipes, *RecipeRow, "Version", RecipeWhere, Problems) <= Load.DemoVersion;

		PreRollSim::ValidateData(Load.Data, [&Problems](const char* Column, const char* Problem)
		{
			Problems.push_back(std::string("the pre-rolls' ") + Column + " " + Problem);
		});
		return Load;
	}
}
