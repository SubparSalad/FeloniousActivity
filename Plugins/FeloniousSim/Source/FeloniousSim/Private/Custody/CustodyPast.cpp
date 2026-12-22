// What helps from before the arrest. See CustodyPast.h.

#include "Custody/CustodyPast.h"

#include <algorithm>
#include <string>

namespace CustodySim
{
	namespace
	{
		// The one who offers before you ask (AskForALetter in DT_DefenseWork).
		constexpr const char* AlwaysOffers = "Lenny";
	}

	FPast PastOf(const FKnown& Known, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const LaunderingSim::FMoney* Money)
	{
		FPast Past;
		std::copy(std::begin(Known.bHelps), std::end(Known.bHelps), std::begin(Past.bHelps));
		Past.bHelps[static_cast<int>(EHelp::None)] = false;

		bool bLoyal = false;
		const size_t Customers = std::min(Setup.Customers.size(), Economy.Regulars.size());
		for (size_t Index = 0; Index < Setup.Customers.size(); ++Index)
		{
			const EconomySim::FCustomer& Customer = Setup.Customers[Index];
			if (Customer.bUndercover)
			{
				continue; // he'd speak all right
			}
			const bool bRemembers = Setup.Trust.bEnabled && Index < Customers;
			if (bRemembers && !Economy.Regulars[Index].bIntroduced)
			{
				continue;
			}
			const EconomySim::ETrustLevel Level = bRemembers ? EconomySim::TrustLevelOf(Economy, Setup, static_cast<int>(Index)) : EconomySim::ETrustLevel::None;
			bLoyal = bLoyal || Level == EconomySim::ETrustLevel::Loyal;
			const bool bOffers = Customer.Name == AlwaysOffers && Level != EconomySim::ETrustLevel::Wary;
			Past.Speakers += Level == EconomySim::ETrustLevel::Loyal || bOffers ? 1 : 0;
			// Somebody who owes you has a reason to want you gone.
			Past.bHelps[static_cast<int>(EHelp::CustomerOwes)] = Past.bHelps[static_cast<int>(EHelp::CustomerOwes)] || (bRemembers && Economy.Regulars[Index].Owed > 0);
		}

		const bool bRentOnTime = !Economy.bEvicted && !Economy.Bills.empty()
			&& std::all_of(Economy.Bills.begin(), Economy.Bills.end(), [](const EconomySim::FBillState& Bill) { return Bill.DaysLate == 0; });
		const bool bJob = Money != nullptr && Money->bEnabled && !Money->Salary.empty();
		Past.Ties = (bRentOnTime ? 1 : 0) + (bJob ? 1 : 0) + (bLoyal ? 1 : 0);
		return Past;
	}

	bool HearOfRent(FCustody& Custody, const EconomySim::FEvents& Events)
	{
		const bool bPaid = std::any_of(Events.begin(), Events.end(), [](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::BillPaid; });
		if (bPaid)
		{
			RentWasPaid(Custody);
		}
		return bPaid;
	}
}
