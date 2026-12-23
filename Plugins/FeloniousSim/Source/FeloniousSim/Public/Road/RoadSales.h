// Joins the road to the selling model: "bring it" orders (docs/vehicles.md, "The
// run"). The selling model holds the order, the road holds the delivery, and these
// calls change both or neither. Keep both clocks in step (AdvanceTo each to the same
// minute); they then give up on the same minute. With the road switched off, every
// call changes nothing.
//
// A delivery is away from home: its events are bAway (no home heat) and it is never
// in the hallway. Cash is handled like a sale at your door (an assumption).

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
	// bag with OfferBag. Anything else changes nothing. BroughtBy: as in HandOver.
	// The road counts the drop as handed over here, however the sale then goes.
	EArrival ArriveAtTheirs(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int Player, int OrderId, EconomySim::FEvents& OutEvents, int BroughtBy = -1);

	// "Can't make it", before you arrive. Once their window has opened it is a missed
	// meeting. After arriving, use EconomySim::SendAway.
	EResult CallOffSale(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int OrderId, EconomySim::FEvents& OutEvents);

	// Takes off the road any delivery whose order ended for another reason (they got
	// sick or stopped texting). Call after advancing. Returns how many.
	int CallOffDropped(FRoad& Road, const FData& Data, const EconomySim::FEconomy& Economy);
}
