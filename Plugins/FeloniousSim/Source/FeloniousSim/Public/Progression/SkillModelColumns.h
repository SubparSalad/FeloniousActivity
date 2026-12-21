// The number columns of DT_SkillRules, in plain C++.
//
// Works like Growing/PlantModelColumns.h: each number the skill model reads is
// listed once with its name and a sanity range, so the tests fail on a missing,
// misspelled or out-of-range column. The crafting model reads the first four
// columns too (Crafting/CraftModelColumns.h); this list is the whole row.
// The word columns of the other skill tables are checked by Tools/check-data.py
// and Tests/SkillData.h.

#pragma once

#include "Growing/PlantModelColumns.h"
#include "Progression/SkillModel.h"

#include <cmath>

namespace SkillSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_SkillRules: the row name is the preset, then these, then Notes.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "SkillXpScale", &FRules::SkillXpScale, 0.f, 10.f },
		{ "XpFirstLevel", &FRules::XpFirstLevel, 1.f, 100000.f },
		{ "XpGrowth", &FRules::XpGrowth, 1.f, 5.f },
		{ "MaxSkillLevel", &FRules::MaxSkillLevel, 0.f, 100.f },
		{ "RepeatsBeforeFalloff", &FRules::RepeatsBeforeFalloff, 0.f, 100.f },
		{ "RepeatFalloff", &FRules::RepeatFalloff, 0.f, 1.f },
		{ "SelfTaughtCap", &FRules::SelfTaughtCap, 0.f, 100.f },
		{ "AboveCapShare", &FRules::AboveCapShare, 0.f, 1.f },
		{ "LessonCapRaise", &FRules::LessonCapRaise, 0.f, 10.f },
		{ "RustAfterDays", &FRules::RustAfterDays, 0.f, 365.f },
		{ "RustPercentPerDay", &FRules::RustPercentPerDay, 0.f, 100.f },
		{ "InsideDaysPerYear", &FRules::InsideDaysPerYear, 0.f, 365.f },
		{ "SkippedSentenceShare", &FRules::SkippedSentenceShare, 0.f, 1.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Notes" };

	// The columns above that count things, so they must be whole numbers.
	inline constexpr float FRules::* WholeRulesColumns[] = {
		&FRules::MaxSkillLevel, &FRules::RepeatsBeforeFalloff, &FRules::SelfTaughtCap,
		&FRules::LessonCapRaise, &FRules::RustAfterDays, &FRules::InsideDaysPerYear,
	};

	template <typename TReport>
	int ValidateRules(const FRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, RulesNumberColumns, Report);
		for (const TNumberColumn<FRules>& Column : RulesNumberColumns)
		{
			for (float FRules::* Whole : WholeRulesColumns)
			{
				if (Column.Member == Whole && std::floor(Rules.*Whole) != Rules.*Whole)
				{
					Report(Column.Name, "must be a whole number");
					++Problems;
				}
			}
		}
		if (Rules.SelfTaughtCap > Rules.MaxSkillLevel)
		{
			Report("SelfTaughtCap", "must not be above MaxSkillLevel");
			++Problems;
		}
		return Problems;
	}
}
