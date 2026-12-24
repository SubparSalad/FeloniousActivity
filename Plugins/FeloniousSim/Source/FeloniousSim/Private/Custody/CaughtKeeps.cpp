// What getting caught takes. See CaughtKeeps.h.

#include "Custody/CaughtKeeps.h"

#include <algorithm>
#include <cmath>

namespace CustodySim
{
	namespace
	{
		using CaseSim::ECaught;
		using SkillSim::EHolding;

		// What's left of a number of cents, people or bags, to the nearest whole one.
		std::int64_t LeftOf(std::int64_t Amount, double Share)
		{
			return Amount <= 0 ? 0 : std::clamp<std::int64_t>(std::llround(static_cast<double>(Amount) * Share), 0, Amount);
		}

		bool HasBank(const FHoldings& Has)
		{
			return Has.Money != nullptr && Has.MoneySetup != nullptr && Has.Money->bEnabled;
		}

		void SetJar(const FHoldings& Has, FCents Cash)
		{
			Has.Economy->Cash = Cash;
			if (Has.JarBricks != nullptr)
			{
				CashSim::OpenToPay(*Has.JarBricks, Cash);
			}
		}

		FCents TakeJar(const FHoldings& Has, double Share)
		{
			const FCents Left = LeftOf(Has.Economy->Cash, Share);
			const FCents Taken = Has.Economy->Cash - Left;
			if (Taken > 0)
			{
				SetJar(Has, Left);
			}
			return std::max<FCents>(Taken, 0);
		}

		void TakeBags(const FHoldings& Has, double Share, FLost& Lost)
		{
			if (Has.Bags == nullptr)
			{
				return;
			}
			const size_t Left = static_cast<size_t>(LeftOf(static_cast<std::int64_t>(Has.Bags->size()), Share));
			while (Has.Bags->size() > Left)
			{
				Lost.Grams += Has.Bags->back().TrueGrams;
				++Lost.Bags;
				Has.Bags->pop_back();
			}
		}

		// With somebody still home, whoever they're serving and tonight's order aren't the arrest's to take.
		bool StaysForWhoeverIsHome(const FHoldings& Has, const EconomySim::FOrder& Order)
		{
			using EconomySim::EOrderStatus;
			const bool bAtTheDoor = Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling;
			const bool bTonight = (Order.Status == EOrderStatus::Texted || Order.Status == EOrderStatus::Accepted || Order.Status == EOrderStatus::PushedByText
				|| Order.Status == EOrderStatus::Offered)
				&& CaseSim::DayOf(Order.VisitMinute) <= CaseSim::DayOf(Has.Economy->Minute);
			return Has.bSomebodyStillHome && (bAtTheDoor || bTonight);
		}

		// Whoever stands at the partner's door, or is expected there tonight, isn't among those who hear and stay away.
		bool IsServedByWhoeverIsHome(const FHoldings& Has, int Customer)
		{
			return std::any_of(Has.Economy->Orders.begin(), Has.Economy->Orders.end(),
				[&Has, Customer](const EconomySim::FOrder& Order) { return Order.Customer == Customer && StaysForWhoeverIsHome(Has, Order); });
		}

		// The regulars who trust you least stop texting. Their last text is the model's own. Whoever
		// trusted you most comes back first, one every RegularBackDays, a little warier than you met them.
		int LoseRegulars(const FHoldings& Has, const FData& Data, double Share, FHeard& OutHeard)
		{
			EconomySim::FEconomy& Economy = *Has.Economy;
			const EconomySim::FSetup& Setup = *Has.Setup;
			if (Economy.bEvicted || !Setup.Trust.bEnabled || Share >= 1.0)
			{
				return 0; // nobody remembers anything before demo version 3, or once the run is over
			}
			const double Stops = static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust);
			const int Today = CaseSim::DayOf(Economy.Minute);
			std::vector<size_t> Texting;
			int Waiting = 0; // scared off before this, and not back yet
			for (size_t Index = 0; Index < std::min(Setup.Customers.size(), Economy.Regulars.size()); ++Index)
			{
				const EconomySim::FRegular& Regular = Economy.Regulars[Index];
				if (Regular.bIntroduced && !Setup.Customers[Index].bUndercover && Regular.Trust >= Stops)
				{
					if (Regular.WellDay > Today)
					{
						++Waiting;
					}
					else if (!Regular.bElsewhere && !IsServedByWhoeverIsHome(Has, static_cast<int>(Index))) // whoever buys from a rival crew has already gone
					{
						Texting.push_back(Index);
					}
				}
			}
			std::stable_sort(Texting.begin(), Texting.end(), [&Economy](size_t A, size_t B) { return Economy.Regulars[A].Trust > Economy.Regulars[B].Trust; });
			const size_t Left = static_cast<size_t>(LeftOf(static_cast<std::int64_t>(Texting.size()), Share));
			for (size_t Index = Left; Index < Texting.size(); ++Index)
			{
				const int Customer = static_cast<int>(Texting[Index]);
				EconomySim::FRegular& Regular = Economy.Regulars[Texting[Index]];
				if (Data.Rules.RegularBackDays > 0)
				{
					const double Back = static_cast<double>(Setup.Customers[Texting[Index]].StartingTrust) * static_cast<double>(Data.Rules.RegularBackTrustPercent) / 100.0;
					Regular.Trust = std::min(Regular.Trust, std::max(Back, Stops));
					Regular.WellDay = Today + Data.Rules.RegularBackDays * ++Waiting;
				}
				else
				{
					Regular.Trust = 0.0;
				}
				Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
					[&Has, Customer](const EconomySim::FOrder& Order) { return Order.Customer == Customer && !StaysForWhoeverIsHome(Has, Order); }), Economy.Orders.end());
				EconomySim::FEvent Goodbye;
				Goodbye.Type = EconomySim::EEventType::StoppedTexting;
				Goodbye.Minute = Economy.Minute;
				Goodbye.Customer = Customer;
				Goodbye.Line = EconomySim::ELine::StopsTexting;
				Goodbye.TrustLevel = EconomySim::TrustLevelOf(Economy, Setup, Customer);
				OutHeard.Economy.push_back(Goodbye);
			}
			return static_cast<int>(Texting.size() - Left);
		}

		// Everybody who works for you or buys from you, and the bank: what a column takes that isn't in the room.
		void TakeTheRest(const FHoldings& Has, const FData& Data, const SkillSim::FCarryover& Carryover, ECaught From, ECaught To, FLost& Lost, FHeard& OutHeard)
		{
			Lost.Regulars += LoseRegulars(Has, Data, ShareLeft(Carryover, EHolding::Regulars, From, To), OutHeard);
			const double Crew = ShareLeft(Carryover, EHolding::Crew, From, To);
			if (Has.Crew != nullptr && Has.CrewData != nullptr && Crew < 1.0)
			{
				Lost.Crew += CrewSim::BossCaught(*Has.Crew, *Has.CrewData, static_cast<float>(Crew * 100.0), OutHeard.Crew);
			}
			if (HasBank(Has))
			{
				// Lawyers and frozen accounts take it, so it isn't spending anybody sees.
				const FCents Left = LeftOf(Has.Money->Bank, ShareLeft(Carryover, EHolding::CleanMoney, From, To));
				Lost.CleanMoney += std::max<FCents>(Has.Money->Bank - Left, 0);
				Has.Money->Bank = Has.Money->Bank > Left ? Left : Has.Money->Bank;
			}
		}
	}

	double ShareLeft(const SkillSim::FCarryover& Carryover, SkillSim::EHolding Holding, CaseSim::ECaught From, CaseSim::ECaught To)
	{
		const auto Column = [&](ECaught Caught)
		{
			SkillSim::EOutcome Outcome = SkillSim::EOutcome::Warning;
			const int Name = static_cast<int>(Caught);
			const bool bNamed = Name >= 0 && Name < CaseSim::CaughtCount && SkillSim::FindOutcome(CaseSim::CaughtNames[Name], Outcome);
			return bNamed ? static_cast<double>(SkillSim::KeptShare(Carryover, Holding, Outcome)) : 1.0;
		};
		const double Before = Column(From);
		const double After = Column(To);
		// Nothing was left by the first one, so whatever is there now was earned since.
		return Before > After && Before > 0.0 ? After / Before : 1.0;
	}

	FLost SearchHome(const FHoldings& Has, const FData& Data, const SkillSim::FCarryover& Carryover, CaseSim::FSearch& Search, FMinute Minute, CraftSim::FRandom& Random, FHeard& OutHeard)
	{
		FLost Lost;
		Lost.JarCash = TakeJar(Has, ShareLeft(Carryover, EHolding::DirtyCash, ECaught::None, ECaught::Raid));
		TakeBags(Has, ShareLeft(Carryover, EHolding::Product, ECaught::None, ECaught::Raid), Lost);
		if (Has.Stash != nullptr && Has.StashData != nullptr)
		{
			const StashSim::FFound Found = StashSim::Search(*Has.Stash, *Has.StashData, Minute, Random);
			Lost.bFoundStash = Found.bFound;
			Lost.StashCash = Found.Cash;
			Lost.Bags += static_cast<int>(Found.Bags.size());
			Lost.Grams += Found.ProductGrams;
		}
		Search.ProductGrams = Lost.Grams;
		Search.CashCents = Lost.JarCash + Lost.StashCash;
		TakeTheRest(Has, Data, Carryover, ECaught::None, ECaught::Raid, Lost, OutHeard);
		return Lost;
	}

	FLost TakeFor(const FHoldings& Has, const FData& Data, const SkillSim::FCarryover& Carryover, CaseSim::ECaught From, CaseSim::ECaught To, FHeard& OutHeard)
	{
		FLost Lost;
		Lost.JarCash = TakeJar(Has, ShareLeft(Carryover, EHolding::DirtyCash, From, To));
		TakeBags(Has, ShareLeft(Carryover, EHolding::Product, From, To), Lost);
		TakeTheRest(Has, Data, Carryover, From, To, Lost, OutHeard);
		return Lost;
	}

	int RentWaits(const FHoldings& Has, const FCustody& Custody, const FData& Data, int Bill)
	{
		const int Call = Custody.Docket.Call;
		const bool bCalled = Call >= 0 && Call < std::min(Data.CallCount, MaxCalls) && Data.Calls[Call].bActive && Data.Calls[Call].Effect == ECallEffect::RentWaits;
		if (!bCalled || Bill < 0 || Bill >= static_cast<int>(Has.Economy->Bills.size()))
		{
			return 0;
		}
		const int Days = static_cast<int>(Data.Calls[Call].EffectAmount);
		EconomySim::FBillState& Rent = Has.Economy->Bills[static_cast<size_t>(Bill)];
		Rent.NextDueDay = std::max(Rent.NextDueDay, CaseSim::DayOf(Has.Economy->Minute)) + Days;
		Rent.DaysLate = 0;
		return Days;
	}

	void BillsWait(const FHoldings& Has, const FCustody& Custody, const FData& Data, int HomeDay, int RentBill)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		EconomySim::FEconomy& Economy = *Has.Economy;
		for (size_t Index = 0; Index < std::min(Economy.Bills.size(), Has.Setup->Bills.size()); ++Index)
		{
			EconomySim::FBillState& Bill = Economy.Bills[Index];
			const int Called = static_cast<int>(Index) == RentBill ? Custody.RentWaitDays : 0;
			const int Due = (Data.Rules.RentWeeksOwedAfterStay > 0 ? LastDayOfGrace(Data, HomeDay) : HomeDay + std::max(Has.Setup->Bills[Index].IntervalDays, 1)) + Called;
			if (Bill.NextDueDay < Due)
			{
				Bill.NextDueDay = Due;
				Bill.DaysLate = 0;
			}
		}
	}

	void WhileAway(const FHoldings& Has, const FCustody& Custody, const FData& Data, int HomeDay, int RentBill)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		EconomySim::FEconomy& Economy = *Has.Economy;
		const int Today = CaseSim::DayOf(Economy.Minute);
		Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
			[&Has](const EconomySim::FOrder& Order) { return !StaysForWhoeverIsHome(Has, Order); }), Economy.Orders.end());
		for (EconomySim::FRegular& Regular : Economy.Regulars)
		{
			// Whoever was going to stay away a while still does, counted from the day you're back.
			Regular.WellDay = HomeDay > Today ? HomeDay + std::max(Regular.WellDay - Today, 0) : Regular.WellDay;
		}
		BillsWait(Has, Custody, Data, HomeDay, RentBill);
	}

	void HomeEarly(const FHoldings& Has, int Expected)
	{
		const int Today = CaseSim::DayOf(Has.Economy->Minute);
		for (EconomySim::FRegular& Regular : Has.Economy->Regulars)
		{
			Regular.WellDay -= Expected > Today && Regular.WellDay >= Expected ? Expected - Today : 0;
		}
	}

	namespace
	{
		// The places past the studio have bills and letters of their own, and so does the man who reads a shop's books.
		void PlacesWait(const FHoldings& Has, const FData& Data, std::int64_t Minute, int HomeDay, bool bLong, FHeard& OutHeard)
		{
			if (Data.Rules.bEnabled && Has.Property != nullptr && Has.PropertyData != nullptr)
			{
				// A letter counts the days you're home, so the places have to be up to the day you're taken.
				PropertySim::AdvanceTo(*Has.Property, *Has.PropertyData, Minute, OutHeard.Property);
				PropertySim::LockedUp(*Has.Property, *Has.PropertyData, HomeDay, bLong, OutHeard.Property);
			}
			if (Data.Rules.bEnabled && Has.Fronts != nullptr && Has.FrontData != nullptr)
			{
				FrontSim::LockedUp(*Has.Fronts, *Has.FrontData, HomeDay, OutHeard.Fronts);
			}
		}
	}

	FLost Follow(const FHoldings& Has, const FCustody& Custody, const FData& Data, const SkillSim::FCarryover& Carryover, const FEvent& Event,
		int RentBill, FHeard& OutHeard)
	{
		switch (Event.Type)
		{
		case EEventType::Takes:
			return TakeFor(Has, Data, Carryover, Event.From, Event.To, OutHeard);
		case EEventType::Booked:
			BillsWait(Has, Custody, Data, CaseSim::DayOf(Event.Minute), RentBill);
			PlacesWait(Has, Data, Event.Minute, CaseSim::DayOf(Event.Minute), false, OutHeard);
			break;
		case EEventType::WentInside:
			WhileAway(Has, Custody, Data, Event.Index, RentBill);
			PlacesWait(Has, Data, Event.Minute, Event.Index, false, OutHeard);
			break;
		case EEventType::CameHome:
			HomeEarly(Has, Event.Index);
			if (Data.Rules.bEnabled && Has.Property != nullptr && Has.PropertyData != nullptr)
			{
				PropertySim::AdvanceTo(*Has.Property, *Has.PropertyData, Event.Minute, OutHeard.Property);
				PropertySim::CameHome(*Has.Property, *Has.PropertyData);
			}
			if (Data.Rules.bEnabled && Has.Fronts != nullptr && Has.FrontData != nullptr)
			{
				FrontSim::CameHome(*Has.Fronts, *Has.FrontData);
			}
			// Somebody who waited inside is sentenced first and sent home second, and home under a monitor still can't earn.
			if (Custody.Phase == EPhase::ServingAtHome && (Custody.Terms.Sets >> static_cast<unsigned>(ERuleSet::HouseArrest) & 1u) != 0)
			{
				PlacesWait(Has, Data, Event.Minute, CaseSim::DayOf(Event.Minute) + Custody.Terms.Days, false, OutHeard);
			}
			break;
		case EEventType::Sentenced:
			if (Event.Index >= 0 && Event.Index < std::min(Data.LadderCount, MaxLadder))
			{
				const ESentence Kind = Data.Ladder[Event.Index].Kind;
				const int LastDay = CaseSim::DayOf(Event.Minute) + Data.Ladder[Event.Index].Days;
				if (Kind == ESentence::HouseArrest)
				{
					// Nobody can earn the rent from inside an ankle monitor either.
					BillsWait(Has, Custody, Data, LastDay, RentBill);
				}
				if (Kind == ESentence::HouseArrest || Kind == ESentence::Prison)
				{
					PlacesWait(Has, Data, Event.Minute, LastDay, Kind == ESentence::Prison, OutHeard);
				}
			}
			break;
		default:
			break;
		}
		return FLost{};
	}

	FCents PurseOf(const FHoldings& Has)
	{
		FCents Purse = std::max<FCents>(Has.Economy->Cash, 0);
		Purse += Has.Stash != nullptr ? std::max<FCents>(Has.Stash->Cash, 0) : 0;
		Purse += HasBank(Has) ? std::max<FCents>(Has.Money->Bank, 0) : 0;
		return Purse;
	}

	namespace
	{
		// Each amount has to be there.
		void Hand(const FHoldings& Has, FCents FromJar, FCents FromStash, FCents FromBank, LaunderingSim::FSignals& OutSignals)
		{
			if (FromJar > 0)
			{
				SetJar(Has, Has.Economy->Cash - FromJar);
			}
			if (FromStash > 0)
			{
				Has.Stash->Cash -= FromStash;
				CashSim::OpenToPay(Has.Stash->Bricks, Has.Stash->Cash);
			}
			if (HasBank(Has) && FromJar + FromStash > 0)
			{
				LaunderingSim::FCashPurchase Purchase;
				Purchase.Amount = FromJar + FromStash;
				Purchase.bSellerReports = true;
				LaunderingSim::PayCash(*Has.Money, *Has.MoneySetup, Purchase, OutSignals);
			}
			if (FromBank > 0)
			{
				LaunderingSim::PayFromBank(*Has.Money, *Has.MoneySetup, FromBank);
			}
		}

		FCents InStash(const FHoldings& Has) { return Has.Stash != nullptr ? std::max<FCents>(Has.Stash->Cash, 0) : 0; }
		FCents InBank(const FHoldings& Has) { return HasBank(Has) ? std::max<FCents>(Has.Money->Bank, 0) : 0; }
	}

	bool PayFrom(const FHoldings& Has, FCents Amount, LaunderingSim::FSignals& OutSignals)
	{
		if (Amount < 0 || Amount > PurseOf(Has))
		{
			return false;
		}
		const FCents FromJar = std::clamp<FCents>(Has.Economy->Cash, 0, Amount);
		const FCents FromStash = std::min(InStash(Has), Amount - FromJar);
		Hand(Has, FromJar, FromStash, Amount - FromJar - FromStash, OutSignals);
		return true;
	}

	void PutBack(const FHoldings& Has, FCents Amount)
	{
		Has.Economy->Cash += std::max<FCents>(Amount, 0); // loose, in an envelope with a window
	}

	void Settle(const FHoldings& Has, FCustody& Custody, FCents Purse, LaunderingSim::FSignals& OutSignals)
	{
		if (HasBank(Has))
		{
			// No more than the bank holds (which is what a save holds): the rest is cash, below.
			const FCents Room = std::max<FCents>(LaunderingSim::MostOnTheBooks - Has.Money->Bank, 0);
			Has.Money->Bank += std::min(Custody.ToBank, Room);
		}
		Custody.ToBank = 0; // with no bank it's cash like the rest
		const FCents Now = PurseOf(Has);
		if (Purse > Now)
		{
			PutBack(Has, Purse - Now);
		}
		else if (Purse < Now)
		{
			// The collector goes to the bank first and the jar last. Anything else was paid by hand.
			const FCents Amount = Now - std::max<FCents>(Purse, 0);
			const FCents Collected = std::min(Custody.Collected, Amount);
			const FCents FromBank = std::min(InBank(Has), Collected);
			const FCents FromStash = std::min(InStash(Has), Collected - FromBank);
			Hand(Has, Collected - FromBank - FromStash, FromStash, FromBank, OutSignals);
			PayFrom(Has, Amount - Collected, OutSignals);
		}
		Custody.Collected = 0;
	}

	EResult PayWayOut(const FHoldings& Has, FCustody& Custody, const FFile& File, const FData& Data, int Route, const FHelpers& Helpers,
		FEvents& OutEvents, LaunderingSim::FSignals& OutSignals)
	{
		const FCents Bank = HasBank(Has) ? Has.Money->Bank : 0;
		FCents Purse = PurseOf(Has);
		const EResult Result = ChooseRoute(Custody, File, Data, Route, Helpers, Purse, OutEvents);
		Settle(Has, Custody, Purse, OutSignals);
		if (Result == EResult::Done)
		{
			Custody.Docket.FromBank = HasBank(Has) ? Bank - Has.Money->Bank : 0;
		}
		return Result;
	}
}
