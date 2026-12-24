// Joins the road to the selling model: "bring it" orders (docs/design/vehicles.md, "The
// run"). The selling model holds the order, the road holds the delivery, and these
// calls change both or neither. Keep both clocks in step (AdvanceTo each to the same
// minute); they then give up on the same minute. With the road switched off, every
// call changes nothing.
//
// A delivery is away from home: its events are bAway (no home heat) and it is never
// in the hallway. Cash is handled like a sale at your door (an assumption). When heat is
// wired up, skip bAway events as things the hallway saw, and nothing else: a sale to the
// undercover buyer counts wherever it happens.
//
// These calls also tell the regulars' memory (BroughtLate, NeverBrought, LeftTheirDoor). A
// caller that uses them must not record RoadSim::TrustEventName as well, or it counts twice.

#pragma once

#include "Economy/EconomyModel.h"
#include "Road/RoadModel.h"

namespace RoadSim
{
	// Answers a text with "I'll bring it". Their window opens at the time they named
	// and lasts WindowHours (MeetingWindowHours in DT_Customers). Place is where they
	// live on the road's map.
	EResult AcceptToBring(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int OrderId, std::uint32_t Place, float WindowHours, EconomySim::FEvents& OutEvents);

	// Player is at their door. OnTime or Late: the order is now AtDoor, so offer the
	// bag with OfferBag, asking CanSellAtTheirs first each time. Anything else changes nothing. BroughtBy: as in HandOver.
	// The road counts the drop as handed over here, however the sale then goes.
	EArrival ArriveAtTheirs(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int Player, int OrderId, EconomySim::FEvents& OutEvents, int BroughtBy = -1);

	// Ask this before every EconomySim call that sells on a "bring it" order: OfferBag,
	// AnswerHaggle, GiveSample and PreRollSim::SellAtDoor. Those don't know where anybody is.
	// Done: Player reached that door and no officer has them. The server also checks that
	// they're still standing there. For an order at your own door it says NoSuchOrder: don't ask.
	EResult CanSellAtTheirs(const FRoad& Road, const FData& Data, const EconomySim::FEconomy& Economy, int Player, int OrderId);

	// "Can't make it", before you arrive. Once their window has opened it is a missed
	// meeting. After arriving, use EconomySim::SendAway.
	EResult CallOffSale(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int OrderId, EconomySim::FEvents& OutEvents);

	// Call once after loading both. An order whose delivery the road no longer has (its section was
	// refused, or the road is switched off) comes to you instead, and both give up on the same minute.
	// With the road switched off, somebody whose door you were at stands at yours.
	void AfterLoading(const FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy);

	// Takes off the road any delivery whose order ended for another reason (they got
	// sick, stopped texting, or an arrest cleared your orders). Call after advancing, and right
	// after anything else that clears orders. Returns how many.
	int CallOffDropped(FRoad& Road, const FData& Data, const EconomySim::FEconomy& Economy);
}
