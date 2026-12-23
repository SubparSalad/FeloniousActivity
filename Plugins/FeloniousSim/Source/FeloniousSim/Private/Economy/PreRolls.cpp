// Pre-rolls, in plain C++. See PreRolls.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Economy/PreRolls.h"

#include "RegularsHooks.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace PreRollSim
{
	namespace
	{
		using namespace EconomySim;

		// What one costs, in cents. 0 when the table's number is broken: then none are sold.
		FCents PriceOf(const FData& Data)
		{
			FCents Price = 0;
			return DollarsToCents(static_cast<double>(Data.Rules.PriceUSD), Price) ? std::max<FCents>(Price, 0) : 0;
		}

		// A count from a table or a craft, as a whole number. 0 when it's broken.
		int Whole(float Value)
		{
			return std::isfinite(Value) && Value > 0.f ? static_cast<int>(std::min(Value, 1000000.f)) : 0;
		}

		// The money a customer has that's too little for another of the bags they order, less what
		// they owe you. It's what keeps an extra from ever costing you a bag.
		FCents ChangeOf(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order)
		{
			const std::size_t Customer = static_cast<std::size_t>(Order.Customer);
			const FCents Bag = BagPrice(Setup.Customers[Customer].PaysPerGram, Setup.PackageSizes[static_cast<std::size_t>(Order.Package)].Grams);
			const FCents Budget = std::max<FCents>(Economy.Customers[Customer].BudgetLeft, 0);
			const FCents Owed = Customer < Economy.Regulars.size() ? std::max<FCents>(Economy.Regulars[Customer].Owed, 0) : 0;
			const FCents Change = Bag > 0 ? Budget % Bag : Budget;
			return Change > Owed ? Change - Owed : 0;
		}
	}

	EResult CanRoll(const FData& Data, const PlantSim::FBatch& Batch, const PlantSim::FRules& PlantRules)
	{
		if (!Data.bEnabled)
		{
			return EResult::Off;
		}
		// The weight first: an empty batch has no grade to speak of. A recipe that takes nothing makes nothing.
		if (!std::isfinite(Data.ShakeGrams) || !(Data.ShakeGrams > 0.f) || !(PlantSim::WeightGrams(Batch) >= Data.ShakeGrams))
		{
			return EResult::NotEnough;
		}
		const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, PlantRules);
		if (!Quality.bReadyToSell)
		{
			return EResult::NotDry;
		}
		return Quality.Grade == PlantSim::EGrade::Shake ? EResult::Done : EResult::NotShake;
	}

	int HowMany(const CraftSim::FCraftResult& Work)
	{
		if (Work.bRuined || !std::isfinite(Work.Finish))
		{
			return 0;
		}
		return Whole(Work.OutputAmount * std::clamp(Work.Finish, 0.f, 1.f) + 0.5f);
	}

	EResult Roll(FPile& Pile, const FData& Data, PlantSim::FBatch& Batch, const PlantSim::FRules& PlantRules, const CraftSim::FCraftResult& Work)
	{
		const EResult Can = CanRoll(Data, Batch, PlantRules);
		if (Can != EResult::Done)
		{
			return Can;
		}
		const int Made = HowMany(Work);
		if (Made <= 0)
		{
			return EResult::NothingMade;
		}
		const float Safety = PlantSim::GradeBatch(Batch, PlantRules).Safety;
		PlantSim::TakeGrams(Batch, Data.ShakeGrams);
		// An empty pile starts clean: whatever was in it before is sold.
		Pile.Safety = Pile.Count > 0 ? std::min(Pile.Safety, Safety) : Safety;
		Pile.Count = std::max(Pile.Count, 0) + Made;
		return EResult::Done;
	}

	int WillBuy(const FEconomy& Economy, const FSetup& Setup, int OrderId, const FData& Data)
	{
		const FOrder* Order = Data.bEnabled && !Economy.bEvicted ? FindOrder(Economy, OrderId) : nullptr;
		if (Order == nullptr || Order->Status != EOrderStatus::AtDoor || Order->bOnCredit
			|| Order->Customer < 0 || static_cast<std::size_t>(Order->Customer) >= std::min(Setup.Customers.size(), Economy.Customers.size())
			|| Order->Package < 0 || static_cast<std::size_t>(Order->Package) >= Setup.PackageSizes.size())
		{
			return 0;
		}
		const FCents Price = PriceOf(Data);
		if (Price <= 0)
		{
			return 0;
		}
		const FCents StillWanted = std::max(Whole(Data.Rules.MostPerVisit) - std::max(Order->PreRolls, 0), 0);
		return static_cast<int>(std::min(StillWanted, ChangeOf(Economy, Setup, *Order) / Price));
	}

	int SellAtDoor(FEconomy& Economy, const FSetup& Setup, int OrderId, FPile& Pile, int Offered, const FData& Data, FEvents& OutEvents)
	{
		const int Sold = std::min({ Offered, Pile.Count, WillBuy(Economy, Setup, OrderId, Data) });
		if (Sold <= 0)
		{
			return 0;
		}
		AnswerDoor(Economy, Setup, OrderId, OutEvents); // nothing happens if you already have
		const auto Order = std::find_if(Economy.Orders.begin(), Economy.Orders.end(), [OrderId](const FOrder& Open) { return Open.Id == OrderId; });
		if (Order == Economy.Orders.end())
		{
			return 0;
		}

		const FCents Paid = PriceOf(Data) * Sold;
		Pile.Count -= Sold;
		Order->PreRolls += Sold;
		Economy.Cash += Paid;
		Economy.Customers[static_cast<std::size_t>(Order->Customer)].BudgetLeft -= Paid;
		Economy.Today.MoneyIn += Paid;
		Economy.Today.PreRollsSold += Sold;

		FEvent Event;
		Event.Type = EEventType::PreRollsSold;
		Event.Minute = Economy.Minute;
		Event.OrderId = Order->Id;
		Event.Customer = Order->Customer;
		Event.Package = Order->Package;
		Event.VisitMinute = Order->VisitMinute;
		Event.Amount = Paid;
		Event.Count = Sold;
		Event.bAway = Order->bBringIt;
		OutEvents.push_back(Event);
		Regulars::OnProductSold(Economy, Setup, Order->Customer, Pile.Safety);
		return Sold;
	}
}
