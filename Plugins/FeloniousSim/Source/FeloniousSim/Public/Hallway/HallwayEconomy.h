// Joins the hallway model to the selling code: who is at or near the door because
// of an order. The economy keeps the clock: a customer knocks at the order's
// VisitMinute and gives up at its LeaveMinute, and nothing here changes either.

#pragma once

#include "Economy/EconomyModel.h"
#include "Hallway/HallwayModel.h"

namespace HallwaySim
{
	// Every customer on their way or at the door: accepted orders due within
	// LookAheadMinutes (long enough for the slowest walk down the hallway), and
	// everyone already knocking or haggling.
	std::vector<FCaller> CallersFromOrders(const FSetup& Setup, const EconomySim::FEconomy& Economy,
		const EconomySim::FSetup& Selling, FMinute LookAheadMinutes);
}
