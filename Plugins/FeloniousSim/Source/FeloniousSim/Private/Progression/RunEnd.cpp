#include "Progression/RunEnd.h"

namespace RunEndSim
{
	namespace
	{
		// The first bill is the rent, as in the day's summary (DayModel.cpp, MoneyLine). The
		// others, such as power, aren't counted by the card and don't hold the ending back.
		constexpr int RentBill = 0;

		double Dollars(EconomySim::FCents Cents)
		{
			return static_cast<double>(Cents) / static_cast<double>(EconomySim::CentsPerDollar);
		}

		bool RentIsLate(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup)
		{
			return !Economy.Bills.empty() && !Setup.Bills.empty() && Economy.Bills[RentBill].DaysLate > 0;
		}
	}

	EEnding EndOf(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, int LastDay)
	{
		if (Economy.bEvicted)
		{
			return EEnding::Evicted;
		}
		if (LastDay <= 0 || EconomySim::DayOf(Economy.Minute) <= LastDay || RentIsLate(Economy, Setup))
		{
			return EEnding::Running;
		}
		return EEnding::Finished;
	}

	void CountEvents(FRunTally& Tally, const EconomySim::FEvents& Events, int LastDay)
	{
		for (const EconomySim::FEvent& Event : Events)
		{
			// Money, bags and grams stop at the midnight that ends the last day.
			const bool bInTime = LastDay <= 0 || EconomySim::DayOf(Event.Minute) <= LastDay;
			switch (Event.Type)
			{
			case EconomySim::EEventType::SaleCompleted:
				if (bInTime)
				{
					Tally.Earned += Event.bOnCredit ? 0 : Event.Amount; // credit counts when it is paid back
					Tally.Bags += 1;
					Tally.Grams += Event.Grams;
				}
				break;
			case EconomySim::EEventType::Tipped:
			case EconomySim::EEventType::CreditRepaid:
			case EconomySim::EEventType::PreRollsSold:
				Tally.Earned += bInTime ? Event.Amount : 0;
				break;
			case EconomySim::EEventType::WalkedAway:
			case EconomySim::EEventType::VisitorLeft:
				Tally.CustomersLost += 1;
				break;
			case EconomySim::EEventType::BillPaid:
				Tally.RentsPaid += Event.Bill == RentBill && Event.Amount > 0 ? 1 : 0; // a bill of nothing isn't a rent
				break;
			case EconomySim::EEventType::BillMissed:
				Tally.LateNights += Event.Bill == RentBill ? 1 : 0;
				break;
			default:
				break;
			}
		}
	}

	void CountHarvest(FRunTally& Tally, const PlantSim::FQuality& Quality)
	{
		Tally.Harvests += 1;
		NoteOwnBud(Tally, Quality);
	}

	void NoteOwnBud(FRunTally& Tally, const PlantSim::FQuality& Quality)
	{
		// Bud cut wet has no score to judge yet: it is noted once it is dry enough to sell.
		if (Quality.bReadyToSell && Quality.Overall > Tally.BestScore)
		{
			Tally.BestScore = Quality.Overall;
			Tally.BestGrade = Quality.Grade;
		}
	}

	FRunCard MakeRunCard(const FRunTally& Tally, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const FRunCardRules& Rules, int LastDay, float LeftGrams)
	{
		FRunCard Card;
		Card.Ending = EndOf(Economy, Setup, LastDay);
		Card.Day = Card.Ending == EEnding::Evicted ? Economy.Yesterday.Day
			: EconomySim::DayOf(Economy.Minute) - (Card.Ending == EEnding::Finished ? 1 : 0);
		Card.RentsPaid = Tally.RentsPaid;
		Card.RentsDue = Tally.RentsPaid + (RentIsLate(Economy, Setup) ? 1 : 0);
		Card.LateNights = Tally.LateNights;
		Card.EarnedUSD = Dollars(Tally.Earned);
		Card.TargetUSD = Rules.EarnedUSD;
		Card.CashUSD = Dollars(Economy.Cash);
		Card.Harvests = Tally.Harvests;
		Card.BestScore = Tally.BestScore;
		Card.GoodScore = Rules.GoodBudScore;
		Card.BestGrade = Tally.BestGrade;
		Card.Bags = Tally.Bags;
		Card.Grams = Tally.Grams;
		Card.CustomersLost = Tally.CustomersLost;
		Card.LeftGrams = LeftGrams;
		Card.bKeptRoom = Tally.LateNights == 0 && !Economy.bEvicted;
		Card.bGoodBud = Tally.Harvests > 0 && Tally.BestScore >= Rules.GoodBudScore;
		Card.bEarnedEnough = Card.EarnedUSD >= Rules.EarnedUSD;
		if (Card.Ending != EEnding::Evicted)
		{
			Card.Stars = (Card.bKeptRoom ? 1 : 0) + (Card.bGoodBud ? 1 : 0) + (Card.bEarnedEnough ? 1 : 0);
		}
		return Card;
	}

	bool TakeRunCard(FKeptCard& Kept, const FRunTally& Tally, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const FRunCardRules& Rules, int LastDay, float LeftGrams)
	{
		const EEnding Ending = EndOf(Economy, Setup, LastDay);
		const bool bEvictedSince = Kept.bTaken && Kept.Card.Ending == EEnding::Finished && Ending == EEnding::Evicted;
		if (Ending == EEnding::Running || (Kept.bTaken && !bEvictedSince))
		{
			return false;
		}
		Kept.bTaken = true;
		Kept.Card = MakeRunCard(Tally, Economy, Setup, Rules, LastDay, LeftGrams);
		return true;
	}
}
