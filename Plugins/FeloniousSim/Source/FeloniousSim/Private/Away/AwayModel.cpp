#include "Away/AwayModel.h"

#include <algorithm>
#include <cmath>

namespace AwaySim
{
	namespace
	{
		constexpr FSec SecondsPerHour = 60 * 60;
		constexpr FSec SecondsPerDay = 24 * SecondsPerHour;

		// Zero for a clock that went backwards, and never past MaxDays, so no sum overflows.
		FSec Since(FSec Then, FSec Now)
		{
			return std::clamp<FSec>(Now - Then, 0, MaxDays * SecondsPerDay);
		}

		FSec Seconds(float Value, FSec Unit)
		{
			return static_cast<FSec>(std::llround(static_cast<double>(Value) * static_cast<double>(Unit)));
		}

		// How long the crew has been gone, and how the time splits.
		struct FAbsence
		{
			FSec Away = 0;
			FSec Vacation = 0; // of Away
			FSec Business = 0; // the businesses ran: after the vacation, up to the window
			FSec Police = 0;   // the police worked: up to the window, vacation or not
		};

		FAbsence AbsenceAt(const FAway& Away, const FRules& Rules, FSec Now)
		{
			FAbsence Absence;
			if (!Rules.bEnabled || Away.Online > 0 || Away.LeftAt <= 0)
			{
				return Absence;
			}
			Absence.Away = Since(Away.LeftAt, Now);
			if (Away.VacationFrom > 0)
			{
				Absence.Vacation = std::min(Absence.Away, Away.VacationDays * SecondsPerDay);
			}
			const FSec Window = Seconds(Rules.RunWindowDays, SecondsPerDay);
			Absence.Business = std::min(Absence.Away - Absence.Vacation, Window);
			Absence.Police = std::min(Absence.Away, Window);
			return Absence;
		}

		int Take(FSec Ran, int& Done)
		{
			const int Hours = static_cast<int>(Ran / SecondsPerHour);
			const int New = std::max(Hours - Done, 0);
			Done += New;
			return New;
		}

		std::vector<FHeld>::iterator FindHeld(FAway& Away, const std::string& Suspect)
		{
			return std::find_if(Away.Held.begin(), Away.Held.end(), [&Suspect](const FHeld& Held) { return Held.Suspect == Suspect; });
		}

		// A warrant that's waiting for somebody doesn't run out in the meantime.
		void Keep(CaseSim::FCase& Case)
		{
			Case.Warrant.ExpiresAtMinute = std::max(Case.Warrant.ExpiresAtMinute, Case.Minute + CaseSim::MinutesPerDay);
		}

		// The seal holds against a warrant signed while its crew was on vacation. One signed
		// before they left, even if they'd already declared it, finds the stash as it is.
		bool Sealed(const FAway& Away, const FHeld& Held)
		{
			return Away.VacationFrom > 0 && Held.SignedAt >= Away.VacationFrom
				&& Held.SignedAt <= Away.VacationFrom + Away.VacationDays * SecondsPerDay;
		}

		bool SearchWaits(const FRules& Rules, const FAway& Away, const FHeld& Held, FSec Now)
		{
			return Held.Type == CaseSim::EWarrant::Search && Held.bWaiting && Rules.PaperRaids > 0.f && !Away.bRaidedThisAbsence
				&& !CountsOnline(Away, Rules, Now) && Away.Online == 0 && Since(Held.SignedAt, Now) >= Seconds(Rules.WarrantWaitHours, SecondsPerHour);
		}

		EServe OnEmptyHome(const FRules& Rules, const FHeld& Held)
		{
			return Held.bSignedOnline && Rules.FullSearchIfSignedOnline > 0.f ? EServe::FullSearch : EServe::Paper;
		}
	}

	bool CountsOnline(const FAway& Away, const FRules& Rules, FSec Now)
	{
		if (!Rules.bEnabled || Away.Online > 0)
		{
			return true;
		}
		return Away.LeftAt > 0 && Since(Away.LeftAt, Now) < Seconds(Rules.OfflineAfterMinutes, 60);
	}

	void Beat(FAway& Away, FSec Now, int Day)
	{
		if (Away.Online > 0)
		{
			Away.SeenAt = Now;
			Away.SeenDay = Day;
		}
	}

	void Left(FAway& Away, const FRules& Rules, FSec Now, int Day)
	{
		if (!Rules.bEnabled || Away.Online <= 0)
		{
			return;
		}
		Beat(Away, Now, Day);
		if (--Away.Online > 0)
		{
			return;
		}
		Away.LeftAt = Now;
		Away.LeftDay = Day;
		Away.BusinessHoursRun = 0;
		Away.PoliceHoursRun = 0;
		Away.VacationFrom = Away.VacationDays > 0 ? Now : 0;
	}

	FCameBack Joined(FAway& Away, const FRules& Rules, FSec Now, bool bDealers)
	{
		FCameBack Back;
		if (!Rules.bEnabled)
		{
			return Back;
		}
		const bool bWasAway = Away.Online == 0 && Away.LeftAt > 0 && !CountsOnline(Away, Rules, Now);
		if (bWasAway)
		{
			const FAbsence Absence = AbsenceAt(Away, Rules, Now);
			const double AwayDays = static_cast<double>(Absence.Away) / SecondsPerDay;
			const FSec Unserved = Absence.Away - (bDealers ? Absence.Business : 0);
			const double UnservedDays = static_cast<double>(Unserved) / SecondsPerDay;

			Back.bWasAway = true;
			Back.bVacation = Away.VacationFrom > 0;
			Back.BillDays = static_cast<int>(Absence.Business / SecondsPerDay);
			Back.LeftDay = Away.LeftDay;
			Back.RegularsDriftPercent = static_cast<float>(std::clamp((UnservedDays - Rules.RegularsWaitDays) * Rules.RegularsDriftPercentPerDay,
				0.0, static_cast<double>(Rules.RegularsDriftMostPercent)));
			Back.WinBackTimes = Back.bVacation ? Rules.WinBackTimes : 1.f;
			// A vacation lets your blocks go. Otherwise your share halves as it goes unworked.
			Back.TurfLeftPercent = Back.bVacation ? 0.f : static_cast<float>(100.0 * std::pow(0.5, AwayDays / Rules.TurfHalfLifeDays));

			FReport& Report = Away.Report;
			Report.bUnread = true;
			Report.AwayHours = std::min(Report.AwayHours + static_cast<int>(Absence.Away / SecondsPerHour), MaxDays * 24);
			Report.bVacation = Report.bVacation || Back.bVacation;
			Report.BusinessHours = std::min(Report.BusinessHours + static_cast<int>(Absence.Business / SecondsPerHour), MaxDays * 24);
			Report.PoliceHours = std::min(Report.PoliceHours + static_cast<int>(Absence.Police / SecondsPerHour), MaxDays * 24);
			const FSec Run = Absence.Away - Absence.Vacation;
			Report.bClosed = Report.bClosed || Run > Seconds(Rules.RunWindowDays, SecondsPerDay);
			Report.bDormant = Report.bDormant || Run >= Seconds(Rules.DormantAfterDays, SecondsPerDay);
			Report.RegularsDriftPercent = std::max(Report.RegularsDriftPercent, Back.RegularsDriftPercent);
			Report.TurfLeftPercent *= Back.TurfLeftPercent / 100.f;

			for (FHeld& Held : Away.Held)
			{
				Held.bWaiting = true;
			}
			Away.bRaidedThisAbsence = false;
			Away.BackAt = Now;
		}
		if (Away.Online == 0)
		{
			// A vacation ends the moment somebody is back. Back before the crew ever counted as
			// away, it never started and is still declared.
			if (bWasAway && Away.VacationFrom > 0)
			{
				Away.VacationDays = 0;
				Away.VacationAgainAt = Now + Seconds(Rules.VacationCooldownDays, SecondsPerDay);
			}
			Away.VacationFrom = 0;
			Away.LeftAt = 0;
			Away.BusinessHoursRun = 0;
			Away.PoliceHoursRun = 0;
			if (Away.BackAt == 0)
			{
				Away.BackAt = Now;
			}
		}
		Away.Online = std::min(Away.Online + 1, MaxOnline);
		Away.SeenAt = Now;
		return Back;
	}

	void AfterLoad(FAway& Away, const FRules& Rules)
	{
		if (!Rules.bEnabled || Away.Online <= 0)
		{
			return;
		}
		Away.Online = 1;
		Left(Away, Rules, Away.SeenAt, Away.SeenDay);
	}

	void ReadReport(FAway& Away)
	{
		Away.Report = FReport{};
	}

	EResult DeclareVacation(FAway& Away, const FRules& Rules, int Days, FSec Now)
	{
		if (!Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Away.Online <= 0)
		{
			return EResult::NobodyHere;
		}
		if (Days < 1 || Days > static_cast<int>(Rules.VacationMostDays))
		{
			return EResult::BadDays;
		}
		if (Away.VacationDays > 0)
		{
			return EResult::AlreadyOne;
		}
		if (Now < Away.VacationAgainAt)
		{
			return EResult::TooSoon;
		}
		Away.VacationDays = Days;
		return EResult::Done;
	}

	EResult CancelVacation(FAway& Away, const FRules& Rules)
	{
		if (!Rules.bEnabled)
		{
			return EResult::Off;
		}
		if (Away.Online <= 0)
		{
			return EResult::NobodyHere;
		}
		if (Away.VacationDays <= 0)
		{
			return EResult::NoVacation;
		}
		Away.VacationDays = 0;
		Away.VacationFrom = 0;
		return EResult::Done;
	}

	bool OnVacation(const FAway& Away, const FRules& Rules, FSec Now)
	{
		return Rules.bEnabled && Away.Online == 0 && Away.VacationFrom > 0
			&& Since(Away.VacationFrom, Now) < Away.VacationDays * SecondsPerDay;
	}

	int TakeBusinessHours(FAway& Away, const FRules& Rules, FSec Now)
	{
		return Take(AbsenceAt(Away, Rules, Now).Business, Away.BusinessHoursRun);
	}

	int TakePoliceHours(FAway& Away, const FRules& Rules, FSec Now)
	{
		return Take(AbsenceAt(Away, Rules, Now).Police, Away.PoliceHoursRun);
	}

	EServe Step(FAway& Away, const FRules& Rules, const std::string& Suspect, bool bSuspectOnline, CaseSim::FCase& Case, FSec Now)
	{
		const CaseSim::FWarrant& Warrant = Case.Warrant;
		if (!Rules.bEnabled)
		{
			return Warrant.bActive && Warrant.bServed ? EServe::Live : EServe::Wait; // the case file's own timing
		}
		auto Found = FindHeld(Away, Suspect);
		if (!Warrant.bActive || Case.bWorkedByPlayer) // a player cop serves their own
		{
			if (Found != Away.Held.end())
			{
				Away.Held.erase(Found);
			}
			return EServe::Wait;
		}
		const bool bCounted = CountsOnline(Away, Rules, Now);
		if (Found == Away.Held.end() || Found->Type != Warrant.Type || Found->ApprovedMinute != Warrant.ApprovedAtMinute)
		{
			if (Found == Away.Held.end())
			{
				if (static_cast<int>(Away.Held.size()) >= MaxHeld)
				{
					Away.Held.erase(Away.Held.begin());
				}
				Away.Held.emplace_back();
				Found = Away.Held.end() - 1;
			}
			*Found = FHeld{ Suspect, Warrant.Type, Warrant.ApprovedAtMinute, Now, bCounted, !bCounted, 0, 0, 0 };
		}
		FHeld& Held = *Found;
		const bool bArrest = Held.Type == CaseSim::EWarrant::Arrest;
		if (!bCounted)
		{
			Held.bWaiting = true;
		}
		if (bArrest && !bSuspectOnline) // nobody is arrested while they're away
		{
			Held.bWaiting = true;
			if (Held.SuspectBackAt > 0)
			{
				Held.SuspectSpent += Since(Held.SuspectBackAt, Now);
				Held.SuspectBackAt = 0;
			}
		}
		if (Held.bWaiting || Warrant.bServed)
		{
			Keep(Case);
		}
		if (bArrest && !bSuspectOnline)
		{
			return EServe::Wait;
		}
		if (!Held.bWaiting)
		{
			return Warrant.bServed ? EServe::Live : EServe::Wait;
		}
		if (bArrest)
		{
			// The grace is for the first minutes somebody is back, not a way to stay free: an
			// arrest's counts up over visits, so logging out and in again doesn't start it over.
			if (Held.SuspectBackAt > 0 && Since(Held.SuspectSeenAt, Now) > Seconds(Rules.OfflineAfterMinutes, 60))
			{
				Held.SuspectSpent += Since(Held.SuspectBackAt, Held.SuspectSeenAt); // they left unseen
				Held.SuspectBackAt = 0;
			}
			if (Held.SuspectBackAt == 0)
			{
				Held.SuspectBackAt = Now;
			}
			Held.SuspectSeenAt = Now;
		}
		if (Away.Online > 0)
		{
			const FSec Here = bArrest ? Held.SuspectSpent + Since(std::max(Away.BackAt, Held.SuspectBackAt), Now) : Since(Away.BackAt, Now);
			return Here >= Seconds(Rules.LoginGraceMinutes, 60) ? EServe::Live : EServe::Wait;
		}
		return SearchWaits(Rules, Away, Held, Now) ? OnEmptyHome(Rules, Held) : EServe::Wait;
	}

	FRaid ServeWhileAway(FAway& Away, const FRules& Rules, const std::string& Suspect, EServe How, FSec Now, const FFinds& Finds,
		const CustodySim::FHoldings& Has, const CustodySim::FData& Custody, const SkillSim::FCarryover& Carryover,
		CaseSim::FCase& Case, const CaseSim::FData& CaseData, CraftSim::FRandom& Random, CustodySim::FHeard& OutHeard)
	{
		FRaid Raid;
		const auto Found = FindHeld(Away, Suspect);
		if (!Rules.bEnabled || Found == Away.Held.end() || !Case.Warrant.bActive || Case.bWorkedByPlayer
			|| Found->ApprovedMinute != Case.Warrant.ApprovedAtMinute || Found->Type != Case.Warrant.Type
			|| !SearchWaits(Rules, Away, *Found, Now) || How != OnEmptyHome(Rules, *Found))
		{
			return Raid;
		}
		Raid.bServed = true;
		Raid.bStashSealed = Sealed(Away, *Found);

		// Plain view first: the jar and the bags, and what a raid takes besides.
		CustodySim::FHoldings InSight = Has;
		InSight.Stash = nullptr;
		CaseSim::FSearch Search;
		Raid.Lost = CustodySim::SearchHome(InSight, Custody, Carryover, Search, Case.Minute, Random, OutHeard);

		// Then the hiding spot. On paper only if the case file points at it; a full search has
		// the usual chance to find it. Either way the secure part of it stays (O22).
		if (Has.Stash != nullptr && Has.StashData != nullptr && Has.Stash->bBuilt && !Raid.bStashSealed)
		{
			StashSim::FStash& Stash = *Has.Stash;
			bool bFound = Finds.bCaseNamesStash;
			if (!bFound && How == EServe::FullSearch)
			{
				bFound = !StashSim::Overlooked(StashSim::SpotOf(Stash, *Has.StashData, Case.Minute).Concealment, Random);
			}
			if (bFound)
			{
				Raid.Lost.bFoundStash = true;
				const FCents KeptCash = std::min(Stash.Cash, static_cast<FCents>(std::llround(static_cast<double>(Rules.SecureCashUSD) * 100.0)));
				Raid.Lost.StashCash = Stash.Cash - KeptCash;
				if (Raid.Lost.StashCash > 0)
				{
					Stash.Cash = KeptCash;
					Stash.Bricks.clear(); // what's left is loose
				}
				const size_t KeptBags = static_cast<size_t>(Rules.SecureBags);
				while (Stash.Bags.size() > KeptBags)
				{
					Raid.Lost.Grams += Stash.Bags.back().Bag.TrueGrams;
					++Raid.Lost.Bags;
					Stash.Bags.pop_back();
				}
			}
		}

		Search.Basis = CaseSim::EBasis::Warrant;
		Search.Place = Case.Warrant.Place;
		Search.ProductGrams = Raid.Lost.Grams;
		Search.CashCents = Raid.Lost.JarCash + Raid.Lost.StashCash;
		Search.bGrowFound = Finds.bGrowInSight;
		Search.bPackagingFound = Finds.bPackagingInSight;
		Search.bNotebookFound = Finds.bNotebookInSight;
		Raid.Result = CaseSim::ResolveSearch(Case, CaseData, Search);
		Raid.bGrowTaken = Finds.bGrowInSight;

		FReport& Report = Away.Report;
		Report.bUnread = true;
		Report.bRaided = true;
		Report.bFullSearch = Report.bFullSearch || How == EServe::FullSearch;
		Report.CashTaken += Raid.Lost.JarCash + Raid.Lost.StashCash;
		Report.BagsTaken += Raid.Lost.Bags;
		Report.GramsTaken += Raid.Lost.Grams;
		Report.bGrowTaken = Report.bGrowTaken || Raid.bGrowTaken;
		Report.bStashFound = Report.bStashFound || Raid.Lost.bFoundStash;
		Away.bRaidedThisAbsence = true;
		Away.Held.erase(FindHeld(Away, Suspect));
		return Raid;
	}

	bool PlayersMayRob(const FAway& Away, const FRules& Rules, EPlace Place, FSec Now)
	{
		if (CountsOnline(Away, Rules, Now))
		{
			return true;
		}
		const FSec Vacation = Away.VacationFrom > 0 ? Away.VacationDays * SecondsPerDay : 0; // the window starts after it
		return Place == EPlace::StaffedCorner && !OnVacation(Away, Rules, Now) && Away.LeftAt > 0
			&& Since(Away.LeftAt, Now) <= Vacation + Seconds(Rules.RunWindowDays, SecondsPerDay);
	}

	bool RivalsMayMove(const FAway& Away, const FRules& Rules, FSec Now)
	{
		return CountsOnline(Away, Rules, Now);
	}

	bool LeavingCountsAsArrest(const FRules& Rules, const FTrouble& Trouble, FSec GoneFor)
	{
		return Rules.bEnabled && Rules.LogOffArrestSeconds > 0.f && GoneFor >= Seconds(Rules.LogOffArrestSeconds, 1)
			&& (Trouble.bCuffed || Trouble.bChased || Trouble.bPoliceInSight);
	}

	FBeforeYouGo BeforeYouGo(const CustodySim::FHoldings& Has, bool bGrowInRoom)
	{
		FBeforeYouGo Look;
		Look.bGrowInSight = bGrowInRoom;
		if (Has.Economy != nullptr)
		{
			Look.CashInSight = Has.Economy->Cash;
		}
		if (Has.Bags != nullptr)
		{
			Look.BagsInSight = static_cast<int>(Has.Bags->size());
		}
		if (Has.Stash != nullptr)
		{
			Look.CashHidden = Has.Stash->Cash;
			Look.BagsHidden = static_cast<int>(Has.Stash->Bags.size());
		}
		if (Has.Money != nullptr)
		{
			Look.Banked = Has.Money->Bank;
		}
		return Look;
	}

	void PushBills(EconomySim::FEconomy& Economy, int LeftDay, int ReturnDay, int BillDays)
	{
		if (LeftDay <= 0 || ReturnDay < LeftDay || BillDays < 0)
		{
			return;
		}
		for (EconomySim::FBillState& Bill : Economy.Bills)
		{
			if (Bill.NextDueDay >= LeftDay)
			{
				Bill.NextDueDay = ReturnDay + std::max(Bill.NextDueDay - LeftDay - BillDays, 0);
			}
		}
	}
}
