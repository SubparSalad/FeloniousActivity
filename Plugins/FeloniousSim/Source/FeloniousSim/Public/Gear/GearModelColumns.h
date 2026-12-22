// The number columns of DT_GearWear, in plain C++. Works like
// Growing/PlantModelColumns.h: each number is listed once with a range that catches
// typing mistakes, and the automated tests read the CSV file with this list.
//
// Adding a number column: add the field to FWear in GearModel.h, a line here, the
// column in the CSV, the property in Data/row-structs.md and the entry in TABLES in
// Tools/check-data.py.

#pragma once

#include "Gear/GearModel.h"
#include "Growing/PlantModelColumns.h"

namespace GearSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	inline constexpr TNumberColumn<FWear> WearNumberColumns[] = {
		{ "Life", &FWear::Life, 0.1f, 10000.f },
		{ "LifeVariation", &FWear::LifeVariation, 0.f, 0.9f },
		{ "WornShare", &FWear::WornShare, 0.f, 1.f },
		{ "DriftGrams", &FWear::DriftGrams, 0.f, 1.f },
		{ "SignsFrom", &FWear::SignsFrom, 0.f, 1.f },
		{ "RepairsTo", &FWear::RepairsTo, 0.f, 1.f },
	};

	// The columns that aren't numbers. The two lines are what the player reads when they
	// look at it: the model never sees them.
	inline constexpr const char* WearTextColumns[] = {
		"Version", "WearsBy", "Fails", "SignsLine", "FailedLine", "Notes",
	};

	// Report(Column, Problem) is called once per problem. Returns how many there were.
	template <typename TReport>
	int ValidateWear(const FWear& Wear, TReport&& Report)
	{
		int Problems = CheckRanges(Wear, WearNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Wear.Version >= 1 && Wear.Version <= 6, "Version", "must be a demo version from 1 to 6");
		if (Wear.Fails == EFails::None)
		{
			Require(Wear.WornShare < 1.f || Wear.DriftGrams > 0.f, "WornShare",
				"must be below 1 on gear that never fails and never drifts, or wearing out changes nothing");
		}
		else
		{
			Require(Wear.SignsFrom > 0.f, "SignsFrom", "must be above 0 on gear that fails, so the player can see it coming");
			Require(Wear.RepairsTo * (1.f + Wear.LifeVariation) < 1.f - Wear.LifeVariation, "RepairsTo",
				"is so high that a lucky home repair would outlast an unlucky new one");
		}
		Require(!(Wear.DriftGrams > 0.f) || Wear.WearsBy == EWearsBy::DaysUsed, "DriftGrams",
			"needs WearsBy DaysUsed: a scale drifts with the days it is used");
		return Problems;
	}
}
