// The number columns of DT_StashRules, and the three columns of DT_Equipment that a
// hiding spot reads, in plain C++.
//
// Works like Growing/PlantModelColumns.h: each number the stash model reads is listed
// once with its name in the table and a sanity range. The automated tests use these
// lists to read the CSV files and fail on a missing, misspelled or out-of-range column.
// The ranges only catch typing mistakes; balance lives in the data tables.
// Tools/check-data.py checks the links between tables.
//
// Adding a number column: add the field to the struct in StashModel.h, add a line here,
// add it to the CSV, to the row struct in Data/row-structs.md and to TABLES in
// Tools/check-data.py. The tests and the repo check say which of those steps is missing.

#pragma once

#include "Growing/PlantModelColumns.h"
#include "Storage/StashModel.h"

namespace StashSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_StashRules: the row name is Demo, then the word columns below, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "LitersPer100Grams", &FRules::LitersPer100Grams, 0.1f, 10.f },
		{ "LitersPer1000USD", &FRules::LitersPer1000USD, 0.01f, 10.f },
		{ "FreshDays", &FRules::FreshDays, 0.f, 30.f },
		{ "FreshConcealmentPercent", &FRules::FreshConcealmentPercent, 0.f, 100.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Version", "Notes" };

	// DT_Equipment: what a hiding spot reads from its row. The ranges are the ones for any
	// gear; ValidateData below is stricter about a hiding spot.
	inline constexpr TNumberColumn<FSpotRow> SpotNumberColumns[] = {
		{ "SizeLiters", &FSpotRow::SizeLiters, 0.f, 1000.f },
		{ "SmellReductionPercent", &FSpotRow::SmellReductionPercent, 0.f, 100.f },
		{ "EffectAmount", &FSpotRow::BestConcealment, 0.f, 10000.f },
	};

	// Checks what the tables gave the model. Report(Column, Problem) is called once per
	// problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = CheckRanges(Data.Rules, RulesNumberColumns, Report) + CheckRanges(Data.Spot, SpotNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Data.Spot.SizeLiters > 0.f, "SizeLiters", "must be above 0, or it holds nothing");
		Require(Data.Spot.BestConcealment > 0.f && Data.Spot.BestConcealment < 100.f, "EffectAmount",
			"must be above 0 and below 100: a hiding spot hides something, and nothing is hidden for certain");
		Require(!(Data.Rules.FreshDays > 0.f && Data.Rules.FreshConcealmentPercent >= 100.f), "FreshConcealmentPercent",
			"must be below 100 while FreshDays is above 0, or new work is as hard to find as old");
		Require(Data.Bricks.Rules.BrickLitersPer1000USD < Data.Rules.LitersPer1000USD, "BrickLitersPer1000USD",
			"must be below LitersPer1000USD, or banding cash saves no room");
		return Problems;
	}
}
