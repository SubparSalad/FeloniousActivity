// Joins the first rival crew to the rest of the street. See RivalStreet.h.

#include "Rivals/RivalStreet.h"

#include <algorithm>
#include <cmath>

namespace RivalSim
{
	namespace
	{
		const FResident& ResidentAt(const FResidents& Residents, int Customer)
		{
			static const FResident Nobody{};
			return Customer >= 0 && static_cast<std::size_t>(Customer) < Residents.size() ? Residents[static_cast<std::size_t>(Customer)] : Nobody;
		}

		// What a bag this size costs at the going rate, at the grade they just bought.
		FCents UsualPrice(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const EconomySim::FEvent& Sale)
		{
			if (Sale.Package < 0 || static_cast<std::size_t>(Sale.Package) >= Setup.PackageSizes.size()
				|| static_cast<std::size_t>(Sale.Customer) >= Economy.Regulars.size())
			{
				return 0;
			}
			const int Grade = static_cast<int>(Economy.Regulars[static_cast<std::size_t>(Sale.Customer)].LastGrade);
			const float Times = Grade >= 0 && Grade < EconomySim::GradeCount ? Setup.GradeMultiplier[Grade] : 1.f;
			const EconomySim::FPackageSize& Size = Setup.PackageSizes[static_cast<std::size_t>(Sale.Package)];
			double Street = static_cast<double>(Size.StreetPrice);
			// A bigger bag to a regular goes at a share of the price everywhere, so selling one isn't undercutting:
			// it is held against their usual size's street price a gram, at that share.
			const double Share = static_cast<double>(EconomySim::PriceShareFor(Setup, Sale.Customer,
				Sale.AskedPackage >= 0 ? Sale.AskedPackage : Sale.Package, EconomySim::DayOf(Sale.Minute))); // a smaller one in its place keeps its price a gram
			const int Usual = Setup.Customers[static_cast<std::size_t>(Sale.Customer)].UsualOrder;
			if (Share < 1.0 && Usual >= 0 && static_cast<std::size_t>(Usual) < Setup.PackageSizes.size() && Setup.PackageSizes[static_cast<std::size_t>(Usual)].Grams > 0.f)
			{
				const EconomySim::FPackageSize& Small = Setup.PackageSizes[static_cast<std::size_t>(Usual)];
				Street = static_cast<double>(Small.StreetPrice) / static_cast<double>(Small.Grams) * static_cast<double>(Size.Grams) * Share;
			}
			const double Price = Street * static_cast<double>(Times);
			return std::isfinite(Price) && Price > 0.0 && Price < 1.0e12 ? static_cast<FCents>(std::llround(Price)) : 0;
		}
	}

	FAround LookAround(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FResidents& Residents, int PlayersOnline)
	{
		FAround Around;
		Around.PlayersOnline = std::max(1, PlayersOnline);
		const std::size_t Count = std::min(Setup.Customers.size(), Economy.Regulars.size());
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			const EconomySim::FRegular& Regular = Economy.Regulars[Index];
			const FResident& Resident = ResidentAt(Residents, static_cast<int>(Index));
			// An undercover officer isn't theirs to win, and somebody who has never bought from you isn't yours to lose.
			if (Resident.bNamed && Resident.Block >= 0 && Regular.bIntroduced && Regular.bHasBought && !Regular.bElsewhere && !Setup.Customers[Index].bUndercover
				&& Regular.Trust >= static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust))
			{
				Around.Regulars.push_back({ static_cast<int>(Index), Resident.Block, static_cast<float>(Regular.Trust), Setup.Customers[Index].ReferralChancePerWeek });
			}
		}
		return Around;
	}

	bool VisitFrom(EconomySim::ETrustEvent Memory, EVisit& OutHow)
	{
		switch (Memory)
		{
		case EconomySim::ETrustEvent::FairWeight:
		case EconomySim::ETrustEvent::HeavyBag:
			OutHow = EVisit::Good;
			return true;
		case EconomySim::ETrustEvent::LightBag:
			OutHow = EVisit::Light;
			return true;
		case EconomySim::ETrustEvent::Late:
		case EconomySim::ETrustEvent::BroughtLate:
			OutHow = EVisit::Late;
			return true;
		case EconomySim::ETrustEvent::MissedMeeting:
		case EconomySim::ETrustEvent::NoReply:
		case EconomySim::ETrustEvent::SentAway:
		case EconomySim::ETrustEvent::NeverBrought:
		case EconomySim::ETrustEvent::LeftTheirDoor:
			OutHow = EVisit::Missed;
			return true;
		default:
			return false;
		}
	}

	void HearSales(FRivals& Rivals, const FData& Data, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const FResidents& Residents, const EconomySim::FEvents& Happened, FEvents& OutEvents)
	{
		if (!Data.Rules.bEnabled)
		{
			return;
		}
		for (const EconomySim::FEvent& Event : Happened)
		{
			const FResident& Resident = ResidentAt(Residents, Event.Customer);
			if (Resident.Block < 0)
			{
				continue;
			}
			FVisit Visit;
			Visit.Block = Resident.Block;
			if (Event.Type == EconomySim::EEventType::SaleCompleted)
			{
				RecordSale(Rivals, Data, Resident.Block, Event.Amount, UsualPrice(Economy, Setup, Event));
				continue;
			}
			if (Event.Type == EconomySim::EEventType::OrderDeclined)
			{
				Visit.How = EVisit::TurnedDown;
			}
			else if (Event.Type != EconomySim::EEventType::Remembered || !VisitFrom(Event.TrustEvent, Visit.How))
			{
				continue;
			}
			if (Resident.bNamed && static_cast<std::size_t>(Event.Customer) < Economy.Regulars.size())
			{
				Visit.Customer = Event.Customer;
				Visit.Trust = static_cast<float>(Economy.Regulars[static_cast<std::size_t>(Event.Customer)].Trust);
			}
			RecordVisit(Rivals, Data, Visit, OutEvents);
		}
	}

	int TellRegulars(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FEvents& Happened)
	{
		int Changed = 0;
		for (const FEvent& Event : Happened)
		{
			if (Event.Type == EEvent::RegularLeft || Event.Type == EEvent::RegularBack)
			{
				Changed += EconomySim::SetElsewhere(Economy, Setup, Event.Customer, Event.Type == EEvent::RegularLeft) ? 1 : 0;
			}
		}
		return Changed;
	}

	int MatchRegulars(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FRivals& Rivals)
	{
		int Changed = 0;
		for (std::size_t Index = 0; Index < Economy.Regulars.size(); ++Index)
		{
			const FTie* const Tie = FindTie(Rivals, static_cast<int>(Index));
			Changed += EconomySim::SetElsewhere(Economy, Setup, static_cast<int>(Index), Tie != nullptr && Tie->bAway) ? 1 : 0;
		}
		return Changed;
	}

	bool TellLandlord(HeatSim::FHeat& Home, const HeatSim::FData& HeatData, const FEvents& Happened)
	{
		bool bNotice = false;
		for (const FEvent& Event : Happened)
		{
			if (Event.Type == EEvent::MoveMade && Event.Move == EMove::LandlordWord)
			{
				bNotice = HeatSim::OrderInspection(Home, HeatData) || bNotice;
			}
		}
		return bNotice;
	}
}
