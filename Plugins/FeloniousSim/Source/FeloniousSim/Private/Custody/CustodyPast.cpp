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
		// Somebody who owes you has a reason to want you gone. Somebody else's debt says nothing about them.
		bool& bOwes = Past.bHelps[static_cast<int>(EHelp::CustomerOwes)]; // the story's flag is about Lenny
		const bool bTalked = Known.Talked >= 0 && static_cast<size_t>(Known.Talked) < Setup.Customers.size();
		bOwes = bTalked && ((bOwes && Setup.Customers[static_cast<size_t>(Known.Talked)].Name == AlwaysOffers)
			|| (Setup.Trust.bEnabled && static_cast<size_t>(Known.Talked) < Economy.Regulars.size() && Economy.Regulars[static_cast<size_t>(Known.Talked)].Owed > 0));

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
