// The number columns of DT_HaggleRules and DT_HaggleReasons, and the haggling columns of
// DT_Customers, in plain C++. Works like Growing/PlantModelColumns.h: each number is listed
// once with a range that catches typing mistakes, and the automated tests read the CSV files
// with these lists.
//
// Adding a number column: add the field to its struct in Haggle.h, a line here, the column in
// the CSV, the property in the row struct and the entry in TABLES in Tools/check-data.py.

#pragma once

#include "Economy/Haggle.h"
#include "Growing/PlantModelColumns.h"

#include <cmath>

namespace HaggleSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_HaggleRules: the row name is Demo, then the word columns below, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "TextShare", &FRules::TextShare, 0.f, 1.f },
		{ "AfterThinBag", &FRules::AfterThinBag, 0.f, 1.f },
		{ "BluffWalkShare", &FRules::BluffWalkShare, 0.f, 1.f },
		{ "CaughtWalkPush", &FRules::CaughtWalkPush, 0.f, 20.f },
		{ "MostWalkChance", &FRules::MostWalkChance, 0.f, 1.f },
		{ "FairBagGrams", &FRules::FairBagGrams, 0.f, 5.f },
		{ "EyeNoticeShare", &FRules::EyeNoticeShare, 0.01f, 1.f },
		{ "MostExtraShare", &FRules::MostExtraShare, 0.f, 5.f },
		{ "FullGiftShare", &FRules::FullGiftShare, 0.01f, 5.f },
		{ "ThinBagUrge", &FRules::ThinBagUrge, -1.f, 0.f },
		{ "FatBagUrge", &FRules::FatBagUrge, 0.f, 1.f },
		{ "KindUrge", &FRules::KindUrge, 0.f, 1.f },
		{ "NamesPriceUpToShare", &FRules::NamesPriceUpToShare, 0.f, 5.f },
		{ "NamedPriceShare", &FRules::NamedPriceShare, 0.1f, 1.f },
	};

	inline constexpr const char* RulesTextColumns[] = { "Version", "Notes" };

	// DT_HaggleReasons: one row for each reason.
	inline constexpr TNumberColumn<FReason> ReasonNumberColumns[] = {
		{ "Amount", &FReason::Amount, 0.f, 100.f },
		{ "OfferOff", &FReason::OfferOff, 0.f, 0.9f },
		{ "WalkPush", &FReason::WalkPush, 0.f, 20.f },
		{ "Weight", &FReason::Weight, 0.f, 100.f },
	};

	inline constexpr const char* ReasonTextColumns[] = { "Version", "Where", "TrueWhen", "bCanBluff", "Offer", "Notes" };

	// DT_Customers: only the columns that haggling reads.
	inline constexpr TNumberColumn<FPerson> PersonNumberColumns[] = {
		{ "DiscountTryChance", &FPerson::DiscountTryChance, 0.f, 1.f },
		{ "BluffShare", &FPerson::BluffShare, 0.f, 1.f },
		{ "TakesExtraChance", &FPerson::TakesExtraChance, 0.f, 1.f },
		{ "NoticesAtHomeChance", &FPerson::NoticesAtHomeChance, 0.f, 1.f },
	};

	// The words of the tables, for whoever reads them. Unreal's enums in HaggleRows.h have the same ones.
	template <typename TEnum>
	struct TWord
	{
		const char* Word;
		TEnum Value;
	};
	inline constexpr TWord<EWhere> WhereWords[] = { { "Door", EWhere::Door }, { "Text", EWhere::Text }, { "Either", EWhere::Either } };
	inline constexpr TWord<ETrueWhen> TrueWhenWords[] = {
		{ "PaydayNear", ETrueWhen::PaydayNear }, { "VisitsAtLeast", ETrueWhen::VisitsAtLeast },
		{ "BagLooksThin", ETrueWhen::BagLooksThin }, { "LastBagThin", ETrueWhen::LastBagThin },
		{ "WorseBud", ETrueWhen::WorseBud }, { "OverRoundTen", ETrueWhen::OverRoundTen },
	};
	inline constexpr TWord<EOffer> OfferWords[] = { { "Share", EOffer::Share }, { "RoundTen", EOffer::RoundTen } };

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
		bool bAnyTrue = false;
		for (const FReason& Reason : Data.Reasons)
		{
			Problems += CheckRanges(Reason, ReasonNumberColumns, Report);
			Require(Reason.Offer != EOffer::Share || Reason.OfferOff > 0.f, "OfferOff", "must be above 0, or they'd push for nothing");
			Require(Reason.TrueWhen != ETrueWhen::BagLooksThin || (Reason.bCanBluff && Reason.Where == EWhere::Door), "bCanBluff",
				"must be True, at the Door, for BagLooksThin: a bag that shows it's thin never needs a push");
			bAnyTrue = bAnyTrue || (Reason.Weight > 0.f && Reason.TrueWhen != ETrueWhen::BagLooksThin);
		}
		Require(bAnyTrue, "Weight", "is above 0 for no reason that can be true, so nobody honest would ever push");
		for (const FPerson& Person : Data.People)
		{
			Problems += CheckRanges(Person, PersonNumberColumns, Report);
			Require(!Person.bNeverHaggles || Person.DiscountTryChance == 0.f, "DiscountTryChance", "must be 0 for somebody who never haggles");
		}
		return Problems;
	}
}
