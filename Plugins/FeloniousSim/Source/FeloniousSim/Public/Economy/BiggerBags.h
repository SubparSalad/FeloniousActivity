// Regulars order bigger bags, in plain C++. The design is "Regulars order bigger bags" in
// docs/proposals/lamps-and-gear.md, and this is its build step 3's rule by itself. Nothing in
// the game calls it yet: the selling model and the save don't know about it.
//
// In short: two fair bags in a row and a regular asks for the next size up. A thin one they
// notice sends them back a size. A half and an ounce cost less a gram than small bags, and
// their week's money grows with the bag.
//
// Nothing here keeps anything or changes anything. Each function is handed what it needs to
// know and gives back the answer, as the haggling rules do (Haggle.h). The caller keeps one
// FState for each regular.
//
// Before BiggerBagsFromDay every function answers as the game does without this rule.
// No Unreal headers, like the other models.

#pragma once

#include "Economy/EconomyModel.h"

#include <cstdint>
#include <string>
#include <vector>

namespace BiggerBagSim
{
	using EconomySim::FCents;

	// The bigger-bag columns of DT_GameRules.
	struct FRules
	{
		int BiggerBagsFromDay = 0;    // the first day anything here happens
		int BagsToStepUp = 0;         // fair bags in a row before they ask for the next size (0: never)
		float BigBagFromGrams = 0.f;  // a size this big or bigger is priced from the street price (0: none is)
		float BigBagPriceShare = 0.f; // what they pay of the street price for such a size, for Good bud
		int BagsAWeekCovered = 0;     // their week's money covers this many bags of the size they're on
	};

	// The bigger-bag part of one row of DT_Customers. Both are indexes into the package sizes.
	struct FPerson
	{
		std::string Name;
		int UsualOrder = -1; // where they start, and never go under
		int TopOrder = -1;   // the biggest they ever ask for
	};

	// What is remembered about one regular. As it starts out: on their usual size, none counted.
	struct FState
	{
		int Package = -1; // the size they're on, or -1 for their usual. Save the size's name, never the index
		int FairBags = 0; // fair bags in a row on the way to the next size
	};

	// How a bag went down.
	enum class EBagResult : std::uint8_t
	{
		Fair,       // within their own tolerance for weight, sold and not refunded
		Light,      // short, and they didn't notice: the row starts again, the size stays
		NoticedThin // short, and they noticed: back one size
	};

	// What one bag did.
	struct FStep
	{
		FState State;            // what to remember now
		bool bSteppedUp = false; // they ask for a bigger size from now: time for their text
	};

	// The size they ask for now, always between their usual and their top size.
	int SizeNow(const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, const FState& State);

	// The state after one bag on this day. Sizes are stepped through by their grams.
	FStep AfterBag(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, EBagResult Bag, int Day);

	// What they pay for a bag of this size without haggling, in whole dollars. Scale is what the
	// bud is worth to them (EconomySim::QualityPriceScale, with trust's part when it's on).
	// A small size is their own PaysPerGram, as the selling model has it. A big one is
	// BigBagPriceShare of the street price. 0 for a size that isn't there or a broken number.
	FCents BagWorth(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, FCents PaysPerGram,
		int Package, float Scale, int Day);

	// Their money for a week, set on payday: enough for BagsAWeekCovered bags of the size they're
	// on at what the bud last fetched (LastScale, as in BagWorth), never less than that many of
	// Good bud, and never less than their own WeeklyBudget.
	FCents WeekMoney(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, FCents PaysPerGram, FCents WeeklyBudget, float LastScale, int Day);
}
