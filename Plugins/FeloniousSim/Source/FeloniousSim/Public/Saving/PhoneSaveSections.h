// The phone's log in the save: section 4, the texts the phone still shows, which of them were
// read, and how each order ended (Phone/PhoneLog.h). One per save: everybody in the room shares
// the phone.
//
// Without it, a game that was closed would open with an empty phone: the orders come back with
// the money side, but the texts, the read marks, the rent reminder and what became of older
// orders would be gone.
//
// Write it in the same action as whatever changed it. An order's event changes the money side and
// the phone at once, so a crash can't leave an order open in one and ended in the other. The Economy
// component keeps its save action open while it sends its events, so write this one while handling
// them. Reading a thread changes the phone's light too (section 3): open an FSaveActionScope around
// the two.
//
// After loading, call PhoneSim::MatchOrders once with the money side as it loaded, and not before
// Economy's Get View is Ready: beside a money side that has no orders yet, every open order would
// be marked as called off. A customer who
// is gone from the tables takes their open order with them. A save from before this section has
// none: give it PhoneWhenMissing, and its open orders can still be answered.
//
// No sentence is saved, only the row of its line and the values that go in it. So never rename a
// row of a table that holds texts: an old save's bubble would have nothing to show.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/EconomyModel.h"
#include "Phone/PhoneLog.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t PhoneVersion = 1;

	FSection WritePhone(const PhoneSim::FLog& Log);

	// False, with a message for the player in OutProblem, if the section is damaged, cut short or
	// saved by a newer version of the game; Out is left as it was.
	bool ReadPhone(const FSection& Section, PhoneSim::FLog& Out, std::string& OutProblem);

	// What a save without section 4 holds: the open orders its money side came back with, each with
	// a card and an entry that has no words. The older texts are gone.
	PhoneSim::FLog PhoneWhenMissing(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup);
}
