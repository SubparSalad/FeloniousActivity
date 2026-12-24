// The number columns of DT_BulkBuyers, in plain C++. Works like Growing/PlantModelColumns.h:
// each number is listed once with a range that catches typing mistakes, and the automated
// tests read the CSV file with this list.
//
// Adding a number column: add the field to FRules in BulkBuyers.h, a line here, the column in
// the CSV, the property in BulkBuyerRows.h and Data/row-structs.md, and the entry in TABLES in
// Tools/check-data.py.

#pragma once

#include "Economy/BulkBuyers.h"
#include "Growing/PlantModelColumns.h"

#include <cmath>

namespace BulkBuyerSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_BulkBuyers: the row name is who buys (Val), then the word columns below, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "FirstDay", &FRules::FirstDay, 1.f, 365.f },
		{ "TextFirstHour", &FRules::TextFirstHour, 0.f, 23.f },
		{ "TextLastHour", &FRules::TextLastHour, 0.f, 23.f },
		{ "VisitFirstHour", &FRules::VisitFirstHour, 0.f, 23.f },
		{ "VisitLastHour", &FRules::VisitLastHour, 0.f, 23.f },
		{ "MinSpareGrams", &FRules::MinSpareGrams, 0.1f, 1000.f },
		{ "MostGramsPerVisit", &FRules::MostGramsPerVisit, 0.1f, 1000.f },
		{ "RefuseBelowSafety", &FRules::RefuseBelowSafety, 0.f, 100.f },
		{ "CheapTalkGrams", &FRules::CheapTalkGrams, 0.f, 1000.f },
		{ "CheapTalkDays", &FRules::CheapTalkDays, 0.f, 365.f },
		{ "TalkRisk", &FRules::TalkRisk, 0.f, 1.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Version", "Slice", "Character", "Weekday", "Notes" };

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
		const FRules& Rules = Data.Rules;
		const auto IsWhole = [](float Value) { return !std::isfinite(Value) || std::floor(Value) == Value; };
		Require(IsWhole(Rules.FirstDay), "FirstDay", "must be a whole number");
		Require(IsWhole(Rules.TextFirstHour), "TextFirstHour", "must be a whole hour");
		Require(IsWhole(Rules.TextLastHour), "TextLastHour", "must be a whole hour");
		Require(IsWhole(Rules.VisitFirstHour), "VisitFirstHour", "must be a whole hour");
		Require(IsWhole(Rules.VisitLastHour), "VisitLastHour", "must be a whole hour");
		Require(!(Rules.TextLastHour < Rules.TextFirstHour), "TextLastHour", "is before TextFirstHour");
		Require(!(Rules.VisitLastHour < Rules.VisitFirstHour), "VisitLastHour", "is before VisitFirstHour");
		Require(!(Rules.VisitFirstHour <= Rules.TextLastHour), "VisitFirstHour", "must be after TextLastHour, or she knocks before she has asked");
		Require(!Data.bEnabled || Data.PaysPerGram > 0, "ContactBuysPerGramUSD", "must be above 0 where she buys, or she pays nothing");
		return Problems;
	}
}
