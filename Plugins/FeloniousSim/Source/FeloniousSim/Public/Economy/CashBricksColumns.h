// The number columns of DT_CashRules, in plain C++. Works like
// Growing/PlantModelColumns.h: each number is listed once with a range that catches
// typing mistakes, and the automated tests read the CSV file with this list.
//
// Adding a number column: add the field to FRules in CashBricks.h, a line here, the
// column in the CSV, the property in Data/row-structs.md and the entry in TABLES in
// Tools/check-data.py.

#pragma once

#include "Economy/CashBricks.h"
#include "Growing/PlantModelColumns.h"

namespace CashSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_CashRules: the row name is Demo, then the word columns below, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "BrickLitersPer1000USD", &FRules::BrickLitersPer1000USD, 0.01f, 10.f },
		{ "CountMinutesPer1000USD", &FRules::CountMinutesPer1000USD, 0.1f, 1000.f },
		{ "CountMinutesPerBrick", &FRules::CountMinutesPerBrick, 0.f, 60.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Version", "Notes" };

	// Checks what the tables gave the model. Report(Column, Problem) is called once per
	// problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = CheckRanges(Data.Rules, RulesNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Data.BrickCash > 0, "Input1Amount", "must be above 0, or a brick has no cash in it");
		const double SameCashLoose = static_cast<double>(Data.BrickCash) / CentsPer1000USD * static_cast<double>(Data.Rules.CountMinutesPer1000USD);
		Require(Data.BrickCash <= 0 || static_cast<double>(Data.Rules.CountMinutesPerBrick) < SameCashLoose, "CountMinutesPerBrick",
			"must be below what the same cash takes loose, or a brick is no quicker to count");
		return Problems;
	}
}
