// Turns the selling code's orders into callers. See HallwayEconomy.h.

#include "Hallway/HallwayEconomy.h"

namespace HallwaySim
{
	std::vector<FCaller> CallersFromOrders(const FSetup& Setup, const EconomySim::FEconomy& Economy,
		const EconomySim::FSetup& Selling, FMinute LookAheadMinutes)
	{
		std::vector<FCaller> Callers;
		for (const EconomySim::FOrder& Order : Economy.Orders)
		{
			const bool bHere = Order.Status == EconomySim::EOrderStatus::AtDoor || Order.Status == EconomySim::EOrderStatus::Haggling;
			const bool bComing = (Order.Status == EconomySim::EOrderStatus::Accepted || Order.Status == EconomySim::EOrderStatus::PushedByText)
				&& Order.VisitMinute <= Economy.Minute + LookAheadMinutes;
			if (Order.bBringIt || (!bHere && !bComing) || Order.Customer < 0 || Order.Customer >= static_cast<int>(Selling.Customers.size()))
			{
				continue;
			}
			FCaller Caller;
			Caller.Id = Order.Id;
			Caller.Person = FindPerson(Setup, Selling.Customers[static_cast<size_t>(Order.Customer)].Name);
			Caller.VisitMinute = Order.VisitMinute;
			Caller.LeaveMinute = bHere ? Order.LeaveMinute : Order.VisitMinute + Selling.Rules.DoorWaitMinutes;
			Callers.push_back(Caller);
		}
		return Callers;
	}
}
