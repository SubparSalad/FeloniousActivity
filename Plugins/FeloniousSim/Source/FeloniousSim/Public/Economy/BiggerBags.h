// Regulars order bigger bags, in plain C++. The design is "Regulars order bigger bags" in
// docs/proposals/lamps-and-gear.md, build step 3. The selling model asks it when it plans an
// order, prices a bag, counts a sale and fills their week's money. The switch is BagsToStepUp
// in DT_GameRules, on in the browser game's presets (GrowersCut and Phone).
//
// In short: two fair bags in a row and a regular asks for the next size up. A thin one they
// notice sends them back a size, and so does a bigger bag they ask for and don't get. A half and an ounce go at a share of the usual price a gram,
// and their week's money grows with the bag.
//
// Nothing here keeps anything or changes anything. Each function is handed what it needs to
// know and gives back the answer, as the haggling rules do (Haggle.h). The caller keeps one
// FState for each regular.
//
// While the rule is off, and before BiggerBagsFromDay, every function answers as the game does
// without it.
// No Unreal headers, like the other models.

#pragma once

#include "Economy/EconomyModel.h"

#include <cstdint>
#include <vector>

namespace BiggerBagSim
{
	using EconomySim::FCents;

	// The bigger-bag columns of DT_GameRules. The share of the price each size goes at is PriceShare in
	// DT_PackageSizes (FPackageSize), 1 for the small ones.
	struct FRules
	{
		int BiggerBagsFromDay = 0; // the first day anything here happens
		int BagsToStepUp = 0;      // fair bags in a row before they ask for the next size (0: never, and nothing else here happens either)
		int BagsAWeekCovered = 0;  // their week's money covers this many bags of the size they're on
	};

	// The bigger-bag part of one row of DT_Customers. Both are indexes into the package sizes.
	struct FPerson
	{
		int UsualOrder = -1; // where they start, and never go under
		int TopOrder = -1;   // the biggest they ever ask for
	};

	// What is remembered about one regular.
	using FState = EconomySim::FBiggerBag;

	// The rule's columns, out of the selling model's.
	FRules RulesOf(const EconomySim::FRules& Rules);

	// Whether any of this happens on this day.
	bool IsOn(const FRules& Rules, int Day);

	// How a bag went down.
	enum class EBagResult : std::uint8_t
	{
		Fair,       // sold, and nothing wrong with it as far as they know. A short one they never
		            // noticed counts too: else light bags would keep them on the dearer small sizes
		NoticedThin // short, and they noticed: back one size
	};

	// What one bag did.
	struct FStep
	{
		FState State;            // what to remember now
		bool bSteppedUp = false; // they ask for a bigger size from now, and State.bToSay says their next text has to tell you
	};

	// The size they ask for now, always between their usual and their top size.
	int SizeNow(const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, const FState& State);

	// The state after one bag on this day. Sizes are stepped through by their grams.
	FStep AfterBag(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, EBagResult Bag, int Day);

	// The share of a price a gram that this size goes at for this customer today. 1 up to their
	// usual size, which their own PaysPerGram is for already. 0 when the size's share is broken.
	float ShareOf(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, int Package, int Day);

	// What they pay for a bag of this size without haggling, in whole dollars: PaysPerGram at the
	// size's share. Scale is what the bud is worth to them (EconomySim::QualityPriceScale, with
	// trust's part when it's on), so better bud fetches more in every size.
	// 0 for a size that isn't there or a broken number.
	FCents BagWorth(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person, FCents PaysPerGram,
		int Package, float Scale, int Day);

	// The size to ask for with this much of the week's money left: the size they're on, or the
	// biggest under it that MoneyLeft covers at what the bud last fetched. Never under their
	// usual, where the selling model has its own rule for being out of money.
	int AsksFor(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, FCents PaysPerGram, FCents MoneyLeft, float LastScale, int Day);

	// Their money for a week, set on payday: enough for BagsAWeekCovered bags of the size they're
	// on at what the bud last fetched (LastScale, as in BagWorth), never less than that many of
	// Good bud, and never less than their own WeeklyBudget.
	FCents WeekMoney(const FRules& Rules, const std::vector<EconomySim::FPackageSize>& Sizes, const FPerson& Person,
		const FState& State, FCents PaysPerGram, FCents WeeklyBudget, float LastScale, int Day);
}
