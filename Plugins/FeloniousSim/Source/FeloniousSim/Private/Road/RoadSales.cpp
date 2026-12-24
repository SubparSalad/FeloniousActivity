// Joins "bring it" orders to the road's deliveries. See RoadSales.h.

#include "Road/RoadSales.h"

#include <algorithm>

namespace RoadSim
{
	namespace
	{
		const EconomySim::FOrder* OpenOrder(const EconomySim::FEconomy& Economy, int OrderId)
		{
			for (const EconomySim::FOrder& Order : Economy.Orders)
			{
				if (Order.Id == OrderId)
				{
					return &Order;
				}
			}
			return nullptr;
		}

		// An order you've said you'll bring and haven't yet.
		bool OnTheWay(const EconomySim::FEconomy& Economy, int OrderId)
		{
			const EconomySim::FOrder* Order = OpenOrder(Economy, OrderId);
			return !Economy.bEvicted && Order != nullptr && Order->bBringIt && Order->Status == EconomySim::EOrderStatus::Accepted;
		}
	}

	EResult AcceptToBring(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int OrderId, std::uint32_t Place, float WindowHours, EconomySim::FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		const EconomySim::FOrder* Order = OpenOrder(Economy, OrderId);
		if (Order == nullptr)
		{
			return EResult::NoSuchOrder;
		}
		if (Economy.bEvicted || Order->Status != EconomySim::EOrderStatus::Texted)
		{
			return EResult::NotNow;
		}
		const EResult Added = AddDelivery(Road, Data, OrderId, Order->Customer, Place, Order->VisitMinute, WindowHours);
		if (Added != EResult::Done)
		{
			return Added;
		}
		// The first minute the road no longer waits.
		const EconomySim::FMinute GiveUp = FindDelivery(Road, OrderId)->Until + Data.Rules.LateMinutes + 1;
		EconomySim::AcceptToBring(Economy, Setup, OrderId, GiveUp, OutEvents);
		return EResult::Done;
	}

	EArrival ArriveAtTheirs(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int Player, int OrderId, EconomySim::FEvents& OutEvents, int BroughtBy)
	{
		if (!Data.Rules.bEnabled || !OnTheWay(Economy, OrderId))
		{
			return EArrival::NotExpected;
		}
		const EArrival Arrival = HandOver(Road, Data, Player, OrderId, BroughtBy);
		if (Arrival == EArrival::OnTime || Arrival == EArrival::Late)
		{
			const EconomySim::FMinute Late = Economy.Minute - FindDelivery(Road, OrderId)->Until;
			EconomySim::ArrivedAtTheirs(Economy, Setup, OrderId, Arrival == EArrival::Late ? std::max<EconomySim::FMinute>(1, Late) : 0, OutEvents);
		}
		return Arrival;
	}

	EResult CanSellAtTheirs(const FRoad& Road, const FData& Data, const EconomySim::FEconomy& Economy, int Player, int OrderId)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		const EconomySim::FOrder* Order = OpenOrder(Economy, OrderId);
		if (Order == nullptr || !Order->bBringIt)
		{
			return EResult::NoSuchOrder;
		}
		const bool bAtTheirs = Order->Status == EconomySim::EOrderStatus::AtDoor || Order->Status == EconomySim::EOrderStatus::Haggling;
		const bool bFree = Player >= 0 && Player < MaxPlayers && Road.Travelers[Player].Stop.Step == EStep::None;
		return bAtTheirs && bFree && !Economy.bEvicted ? EResult::Done : EResult::NotNow;
	}

	EResult CallOffSale(FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		int OrderId, EconomySim::FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (!OnTheWay(Economy, OrderId))
		{
			return EResult::NoSuchOrder;
		}
		EArrival Arrival = EArrival::NotExpected;
		const EResult Result = CallOff(Road, Data, OrderId, Arrival);
		if (Result == EResult::Done)
		{
			EconomySim::CallOffBringing(Economy, Setup, OrderId, Arrival == EArrival::Missed, OutEvents);
		}
		return Result;
	}

	void AfterLoading(const FRoad& Road, const FData& Data, EconomySim::FEconomy& Economy)
	{
		for (EconomySim::FOrder& Order : Economy.Orders)
		{
			if (!Order.bBringIt || Order.Status != EconomySim::EOrderStatus::Accepted)
			{
				Order.bBringIt = Order.bBringIt && Data.Rules.bEnabled; // with no road, nobody can be at theirs
				continue;
			}
			const FDelivery* Delivery = Data.Rules.bEnabled ? FindDelivery(Road, Order.Id) : nullptr;
			Order.bBringIt = Delivery != nullptr && Delivery->State == EDelivery::Waiting;
			Order.LeaveMinute = Order.bBringIt ? Delivery->Until + Data.Rules.LateMinutes + 1 : 0;
		}
	}

	int CallOffDropped(FRoad& Road, const FData& Data, const EconomySim::FEconomy& Economy)
	{
		int Dropped = 0;
		for (const FDelivery& Delivery : Road.Deliveries)
		{
			// Past the deadline the road reports the give-up itself.
			if (Delivery.State != EDelivery::Waiting || Economy.Minute > Delivery.Until + Data.Rules.LateMinutes
				|| OnTheWay(Economy, Delivery.Order))
			{
				continue;
			}
			EArrival Ignored = EArrival::NotExpected;
			Dropped += CallOff(Road, Data, Delivery.Order, Ignored) == EResult::Done ? 1 : 0;
		}
		return Dropped;
	}
}
