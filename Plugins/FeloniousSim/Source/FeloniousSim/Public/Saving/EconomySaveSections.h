// The money side in the save: sections 30 (money), 31 (orders) and 32 (bills).
//
// The three sections always change together, as one save action, so after a crash
// the cash, the customers and the rent are never out of step: a sale can't be in the
// jar but missing from the customer, or the other way round.
//
// What they hold is the selling model's state (EconomySim::FEconomy), never its
// tuning: prices, budgets and the rent come from the data tables when the game
// loads. Customers, bag sizes and bills are saved by row name, so the save keeps
// working when rows are added to or removed from the tables.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/EconomyModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	// Section types 30 to 32 are SaveSim::Section::Money, Orders and Bills (SaveSections.h).
	inline constexpr std::uint16_t MoneyVersion = 1;  // cash, your price, today's and yesterday's money
	inline constexpr std::uint16_t OrdersVersion = 1; // each regular, the open orders, the random stream
	inline constexpr std::uint16_t BillsVersion = 1;  // when each bill is due, how late it is, eviction

	// The three sections of the money side.
	struct FEconomySave
	{
		FSection Money;
		FSection Orders;
		FSection Bills;
	};

	FEconomySave WriteEconomy(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup);

	// The three sections as one action, for FSaveStore::Apply.
	std::vector<FChange> EconomyChanges(const FEconomySave& Save);

	// Reads the money side back. InOut must be a fresh economy for this setup
	// (EconomySim::NewEconomy): anything the save doesn't mention, such as a regular
	// added to DT_Customers since, keeps its fresh state. Saved rows that the tables no
	// longer have are dropped, each with a note for the log. Returns false, leaving
	// InOut as it was, if a section is missing, damaged or from a newer game.
	bool ReadEconomy(const FSection* Money, const FSection* Orders, const FSection* Bills, const EconomySim::FSetup& Setup,
		EconomySim::FEconomy& InOut, std::vector<std::string>& OutNotes, std::string& OutProblem);
}
