// The money signals: what the paper trail of the player's money shows, as plain
// facts for the case file. Economy, money and laundering design, "Money as heat".
//
// The money model (LaunderingModel.h) appends one FSignal each time the books show
// something an investigator could notice. A signal is only a fact about money:
// what happened, when, how big and who or what it points to. What police make of
// it (how strong it is as evidence, how fast it fades, whether it waits for an
// open case) belongs to the case file and its own data table, which finds each
// signal by the row names below.
//
// No Unreal headers, so the case file, the tests and the game can all include it.

#pragma once

#include <cstdint>

namespace LaunderingSim
{
	enum class ESignal : std::uint8_t
	{
		LargeCashReport,  // the bank reported cash deposits over the law's limit in one day
		StructuringFlag,  // cash deposits split up so that no day went over the limit, yet together they did
		BigCashPurchase,  // a seller who must report reported cash payments over the limit, counting related payments
		FrontDoesntAddUp, // a front's books claim more sales than the business could believably make
		LifestyleGap,     // visible spending and deposits above the income the player's life can explain (Cover)
		Count
	};
	inline constexpr int SignalCount = static_cast<int>(ESignal::Count);

	// Row names the case file's tables use for each signal, in the order of ESignal.
	inline constexpr const char* SignalNames[SignalCount] = {
		"LargeCashReport", "StructuringFlag", "BigCashPurchase", "FrontDoesntAddUp", "LifestyleGap",
	};

	// What a signal points at.
	enum class ELink : std::uint8_t
	{
		Person, // LinkId is the player's index (0 in solo)
		Front   // LinkId is the front's index in FMoney::Fronts
	};

	struct FSignal
	{
		ESignal Signal = ESignal::LargeCashReport;
		std::int64_t Minute = 0;      // in-game minutes since midnight at the start of day 1, as the economy and heat count
		// How big it is. 1 for one ordinary occurrence (a flag, a purchase).
		// For LargeCashReport: the money reported divided by the report limit, so 27 is
		// 27 times the limit. The sizes of a day's reports add up to the day's total.
		// For FrontDoesntAddUp and LifestyleGap: the gap as a share of what can be
		// explained, so 0.5 means 50% more than the front or Cover supports.
		float Size = 1.f;
		std::int64_t AmountCents = 0; // the money involved: the reported deposits, the payments, or the gap
		ELink Link = ELink::Person;
		int LinkId = 0;
	};
}
