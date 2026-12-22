// The number columns of DT_PreRollRules, in plain C++. Works like
// Growing/PlantModelColumns.h: each number is listed once with a range that catches
// typing mistakes, and the automated tests read the CSV file with this list.
//
// Adding a number column: add the field to FRules in PreRolls.h, a line here, the
// column in the CSV, the property in Data/row-structs.md and the entry in TABLES in
// Tools/check-data.py.

#pragma once

#include "Economy/PreRolls.h"
#include "Growing/PlantModelColumns.h"

#include <cmath>

namespace PreRollSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_PreRollRules: the row name is Demo, then the word columns below, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "PriceUSD", &FRules::PriceUSD, 0.01f, 1000.f },
		{ "MostPerVisit", &FRules::MostPerVisit, 1.f, 100.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Version", "Notes" };

	// Checks what the tables gave the model. Report(Column, Problem) is called once per
	// problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = CheckRanges(Data.Rules, RulesNumberColumns, Report);
		if (std::isfinite(Data.Rules.MostPerVisit) && std::floor(Data.Rules.MostPerVisit) != Data.Rules.MostPerVisit)
		{
			Report("MostPerVisit", "must be a whole number: nobody buys half a pre-roll");
			++Problems;
		}
		if (!(std::isfinite(Data.ShakeGrams) && Data.ShakeGrams > 0.f))
		{
			Report("Input1Amount", "must be above 0, or pre-rolls are made of nothing");
			++Problems;
		}
		return Problems;
	}
}
