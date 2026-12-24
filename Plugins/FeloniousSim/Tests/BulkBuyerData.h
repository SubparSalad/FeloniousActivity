// Reads the numbers for Val, who buys the extra, for the tests: the Val row of
// Data/Economy/DT_BulkBuyers.csv and her price from the preset's ContactBuysPerGramUSD in
// DT_GameRules, the same files Unreal will import. She loads switched on or off by the preset's
// bBuysExtra: a test that wants her in another preset switches bEnabled on.

#pragma once

#include "HeatData.h" // the cell readers
#include "PlantData.h"

#include "Economy/BulkBuyers.h"
#include "Economy/BulkBuyersColumns.h"

#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FBulkBuyerDataLoad
	{
		BulkBuyerSim::FData Data;
		std::vector<std::string> Problems;
	};

	// Preset is a row of DT_GameRules.
	inline FBulkBuyerDataLoad LoadBulkBuyerData(const std::string& DataFolder, const std::string& Preset)
	{
		FBulkBuyerDataLoad Load;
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
		const FCsvTable Buyers = ReadCsv(DataFolder + "/Economy/DT_BulkBuyers.csv");
		const std::vector<std::string>* GameRow = RowOf(Game, "DT_GameRules.csv", Preset);
		const std::vector<std::string>* Val = RowOf(Buyers, "DT_BulkBuyers.csv", "Val");
		if (GameRow == nullptr || Val == nullptr)
		{
			return Load;
		}

		const std::string Where = "DT_BulkBuyers.csv row Val";
		const std::vector<std::string> Text(std::begin(BulkBuyerSim::RulesTextColumns), std::end(BulkBuyerSim::RulesTextColumns));
		CheckHeader(Buyers, Text, BulkBuyerSim::RulesNumberColumns, "DT_BulkBuyers.csv", Problems);
		ReadNumbers(Buyers, *Val, BulkBuyerSim::RulesNumberColumns, Load.Data.Rules, Where, Problems);

		// Monday first, the order of EconomySim::EWeekday.
		const char* const Days[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
		bool bDay = false;
		for (int Index = 0; Index < 7; ++Index)
		{
			if (Cell(Buyers, *Val, "Weekday") == Days[Index])
			{
				Load.Data.Weekday = static_cast<EconomySim::EWeekday>(Index);
				bDay = true;
			}
		}
		if (!bDay)
		{
			Problems.push_back(Where + ": Weekday is not a day of the week");
		}

		Load.Data.bEnabled = Cell(Game, *GameRow, "bBuysExtra") == "True";

		float Price = 0.f;
		NumberCell(Game, *GameRow, "ContactBuysPerGramUSD", Price, "DT_GameRules.csv row " + Preset, Problems);
		if (!EconomySim::DollarsToCents(static_cast<double>(Price), Load.Data.PaysPerGram))
		{
			Problems.push_back("DT_GameRules.csv row " + Preset + ": ContactBuysPerGramUSD is not an amount of money");
		}

		BulkBuyerSim::ValidateData(Load.Data, [&Problems](const char* Column, const char* Problem)
		{
			Problems.push_back(std::string("the bulk buyer's ") + Column + " " + Problem);
		});
		return Load;
	}
}
