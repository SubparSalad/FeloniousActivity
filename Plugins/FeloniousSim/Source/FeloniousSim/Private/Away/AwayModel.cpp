#include "Away/AwayModel.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace AwaySim
{
	namespace
	{
		constexpr FSec SecondsPerHour = 60 * 60;
		constexpr FSec SecondsPerDay = 24 * SecondsPerHour;

		// What the server's clock says, held to the years a clock can say.
		FSec Clock(FSec Now)
		{
			return std::clamp<FSec>(Now, 0, MaxSecond);
		}

		// Zero for a clock that went backwards, and never past MaxDays, so no sum overflows.
		FSec Since(FSec Then, FSec Now)
		{
			return std::clamp<FSec>(Clock(Now) - Clock(Then), 0, MaxDays * SecondsPerDay);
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

		// Whole hours of what ran in this absence and of the part hour brought into it, less
		// the hours already handed out.
		int Take(FSec Ran, FSec Carry, int& Done)
		{
			const int Hours = static_cast<int>((std::clamp<FSec>(Carry, 0, SecondsPerHour - 1) + Ran) / SecondsPerHour);
			const int New = std::max(Hours - Done, 0);
			Done += New;
			return New;
		}

		// A time moved on by a length of time, and never past the end of the clock.
		FSec Later(FSec Then, FSec By)
		{
			return Clock(Clock(Then) + std::clamp<FSec>(By, 0, MaxSecond));
		}

		// The server is up now.
		void Seen(FAway& Away, FSec Now)
		{
			Away.SeenAt = std::max(Away.SeenAt, Now);
		}

		// Of every 100 regulars, how many have gone to rivals after going unserved this long.
		double Drift(const FRules& Rules, FSec Unserved)
		{
			const double Days = static_cast<double>(Unserved) / SecondsPerDay;
			return std::clamp((Days - Rules.RegularsWaitDays) * Rules.RegularsDriftPercentPerDay, 0.0,
				std::clamp(static_cast<double>(Rules.RegularsDriftMostPercent), 0.0, 100.0));
		}

		// The target of a waiting warrant is gone: its time on up to now counts, and no more.
		void TargetGone(FHeld& Held, FSec Now)
		{
			if (Held.SeenAt > 0)
			{
				Held.TimeOn = std::min(std::max<FSec>(Held.TimeOn, 0) + Since(Held.SeenAt, Now), MaxDays * SecondsPerDay);
				Held.SeenAt = 0;
			}
		}

		// Police begin waiting for its target. The grace starts from nothing, once.
		void BeginWaiting(FHeld& Held)
		{
			if (!Held.bWaiting)
			{
				Held.bWaiting = true;
				Held.SeenAt = 0;
				Held.TimeOn = 0;
			}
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
		Now = Clock(Now);
		Away.SeenAt = Now;
		Away.SeenDay = Day;
	}

	void Left(FAway& Away, const FRules& Rules, FSec Now, int Day)
	{
		Now = Clock(Now);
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
		for (FHeld& Held : Away.Held)
		{
			TargetGone(Held, Now);
		}
	}

	FCameBack Joined(FAway& Away, const FRules& Rules, FSec Now, int Day, bool bDealers)
	{
		Now = Clock(Now);
		FCameBack Back;
		if (!Rules.bEnabled)
		{
			return Back;
		}
		const bool bEmpty = Away.Online <= 0;
		const bool bWasAway = bEmpty && Away.LeftAt > 0 && !CountsOnline(Away, Rules, Now);
		if (bEmpty && Away.LeftAt > 0)
		{
			// However short it was, the time nobody was on counts: what didn't fill an hour is
			// kept for the next absence, so coming back every hour stops neither police nor shops.
			const FAbsence Absence = AbsenceAt(Away, Rules, Now);
			Away.BusinessCarry = (std::clamp<FSec>(Away.BusinessCarry, 0, SecondsPerHour - 1) + Absence.Business) % SecondsPerHour;
			Away.PoliceCarry = (std::clamp<FSec>(Away.PoliceCarry, 0, SecondsPerHour - 1) + Absence.Police) % SecondsPerHour;
			FReport& Report = Away.Report;
			Report.BusinessHours = std::min(Report.BusinessHours + std::max(Away.BusinessHoursRun, 0), MaxDays * 24);
			Report.PoliceHours = std::min(Report.PoliceHours + std::max(Away.PoliceHoursRun, 0), MaxDays * 24);
			if (bWasAway)
			{
				const double AwayDays = static_cast<double>(Absence.Away) / SecondsPerDay;
				// Dealers serve the regulars while the businesses run, and their wait starts over.
				// Otherwise it goes on from the last absence: only a sale ends it (ServedRegulars).
				const bool bServed = bDealers && Absence.Business > 0;
				const double Before = bServed ? 0.0 : Drift(Rules, Away.Unserved);
				Away.Unserved = std::min((bServed ? 0 : std::max<FSec>(Away.Unserved, 0)) + Absence.Away - (bServed ? Absence.Business : 0),
					MaxDays * SecondsPerDay);
				const double After = Drift(Rules, Away.Unserved);

				Back.bWasAway = true;
				Back.bVacation = Away.VacationFrom > 0;
				Back.LeftDay = Away.LeftDay;
				Back.BusinessHours = std::max(Away.BusinessHoursRun, 0);
				// Of the regulars still here. Those who left over earlier absences are gone already.
				Back.RegularsDriftPercent = Before < 100.0 ? static_cast<float>(std::max(After - Before, 0.0) / (100.0 - Before) * 100.0) : 0.f;
				Back.WinBackTimes = Back.bVacation ? Rules.WinBackTimes : 1.f;
				// A vacation lets your blocks go. Otherwise your share halves as it goes unworked.
				Back.TurfLeftPercent = Back.bVacation ? 0.f : static_cast<float>(100.0 * std::pow(0.5, AwayDays / Rules.TurfHalfLifeDays));

				Report.bUnread = true;
				Report.AwayHours = std::min(Report.AwayHours + static_cast<int>(Absence.Away / SecondsPerHour), MaxDays * 24);
				Report.bVacation = Report.bVacation || Back.bVacation;
				const FSec Run = Absence.Away - Absence.Vacation;
				Report.bClosed = Report.bClosed || Run > Seconds(Rules.RunWindowDays, SecondsPerDay);
				Report.bDormant = Report.bDormant || Run >= Seconds(Rules.DormantAfterDays, SecondsPerDay);
				Report.RegularsDriftPercent = 100.f - (100.f - std::clamp(Report.RegularsDriftPercent, 0.f, 100.f)) * (1.f - Back.RegularsDriftPercent / 100.f);
				Report.TurfLeftPercent *= Back.TurfLeftPercent / 100.f;

				for (FHeld& Held : Away.Held)
				{
					BeginWaiting(Held);
				}
				Away.bRaidedThisAbsence = false;
			}
		}
		if (bEmpty)
		{
			// A vacation ends the moment somebody is back. Back before the crew ever counted as
			// away, it never started and is still declared.
			if (bWasAway && Away.VacationFrom > 0)
			{
				Away.VacationDays = 0;
				Away.VacationAgainAt = Later(Now, Seconds(Rules.VacationCooldownDays, SecondsPerDay));
			}
			Away.VacationFrom = 0;
			Away.LeftAt = 0;
			Away.BusinessHoursRun = 0;
			Away.PoliceHoursRun = 0;
			// Somebody is home again: a waiting search's grace runs from here. An arrest's runs
			// when Step sees its own suspect.
			for (FHeld& Held : Away.Held)
			{
				if (Held.bWaiting && Held.Type == CaseSim::EWarrant::Search)
				{
					Held.SeenAt = Now;
				}
			}
		}
		Away.Online = std::min(std::max(Away.Online, 0) + 1, MaxOnline);
		Beat(Away, Now, Day);
		return Back;
	}

	void AfterLoad(FAway& Away, const FRules& Rules, FSec Now)
	{
		Now = Clock(Now);
		if (!Rules.bEnabled)
		{
			return;
		}
		const FSec Down = Away.SeenAt > 0 ? Since(Away.SeenAt, Now) : 0;
		if (Away.Online > 0)
		{
			Away.Online = 1;
			Left(Away, Rules, Away.SeenAt, Away.SeenDay);
		}
		if (Down > 0)
		{
			Away.LeftAt = Away.LeftAt > 0 ? Later(Away.LeftAt, Down) : 0;
			Away.VacationFrom = Away.VacationFrom > 0 ? Later(Away.VacationFrom, Down) : 0;
			Away.VacationAgainAt = Away.VacationAgainAt > 0 ? Later(Away.VacationAgainAt, Down) : 0;
			for (FHeld& Held : Away.Held)
			{
				Held.SignedAt = Later(Held.SignedAt, Down);
			}
		}
		Seen(Away, Now);
	}

	void ServedRegulars(FAway& Away)
	{
		Away.Unserved = 0;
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
		Now = Clock(Now);
		if (!Rules.bEnabled)
		{
			return 0;
		}
		Seen(Away, Now);
		return Take(AbsenceAt(Away, Rules, Now).Business, Away.BusinessCarry, Away.BusinessHoursRun);
	}

	int TakePoliceHours(FAway& Away, const FRules& Rules, FSec Now)
	{
		Now = Clock(Now);
		if (!Rules.bEnabled)
		{
			return 0;
		}
		Seen(Away, Now);
		return Take(AbsenceAt(Away, Rules, Now).Police, Away.PoliceCarry, Away.PoliceHoursRun);
	}

	EconomySim::FSetup SetupForAwayHours(const EconomySim::FSetup& Setup)
	{
		EconomySim::FSetup Out = Setup;
		Out.Rules.EvictionDaysLate = std::numeric_limits<int>::max(); // no number of nights late is more than this
		return Out;
	}

	EServe Step(FAway& Away, const FRules& Rules, const std::string& Suspect, bool bSuspectOnline, CaseSim::FCase& Case, FSec Now)
	{
		Now = Clock(Now);
		const CaseSim::FWarrant& Warrant = Case.Warrant;
		if (!Rules.bEnabled)
		{
			return Warrant.bActive && Warrant.bServed ? EServe::Live : EServe::Wait; // the case file's own timing
		}
		Seen(Away, Now);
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
			*Found = FHeld{ Suspect, Warrant.Type, Warrant.ApprovedAtMinute, Now, bCounted, false, 0, 0 };
		}
		FHeld& Held = *Found;
		const bool bArrest = Held.Type == CaseSim::EWarrant::Arrest;
		// An arrest's target is its suspect. A search's is anybody of the crew.
		const bool bTargetOn = Away.Online > 0 && (!bArrest || bSuspectOnline);
		if (!bCounted || (bArrest && !bSuspectOnline)) // nobody is arrested while they're away
		{
			BeginWaiting(Held);
		}
		if (Held.bWaiting)
		{
			// The grace is for the first minutes somebody is back, not a way to stay free: it
			// counts up over visits, and only while the target is on.
			if (!bTargetOn)
			{
				Held.SeenAt = 0; // they left since the last tick: the part nobody saw isn't counted
			}
			else
			{
				if (Held.SeenAt > 0)
				{
					Held.TimeOn = std::min(std::max<FSec>(Held.TimeOn, 0) + Since(Held.SeenAt, Now), MaxDays * SecondsPerDay);
				}
				Held.SeenAt = Now;
			}
		}
		if (Held.bWaiting || Warrant.bServed)
		{
			Keep(Case);
		}
		if (!Held.bWaiting)
		{
			return Warrant.bServed ? EServe::Live : EServe::Wait;
		}
		if (bTargetOn)
		{
			return Held.TimeOn >= Seconds(Rules.LoginGraceMinutes, 60) ? EServe::Live : EServe::Wait;
		}
		if (bArrest)
		{
			return EServe::Wait;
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
		// It adds up until somebody reads it, and never past what a save holds.
		Report.CashTaken = std::clamp<FCents>(Raid.Lost.JarCash + Raid.Lost.StashCash, 0, MaxCashTaken - std::clamp<FCents>(Report.CashTaken, 0, MaxCashTaken))
			+ std::clamp<FCents>(Report.CashTaken, 0, MaxCashTaken);
		Report.BagsTaken = std::clamp(Raid.Lost.Bags, 0, MaxBagsTaken - std::clamp(Report.BagsTaken, 0, MaxBagsTaken)) + std::clamp(Report.BagsTaken, 0, MaxBagsTaken);
		Report.GramsTaken = std::clamp(Report.GramsTaken + std::max(Raid.Lost.Grams, 0.f), 0.f, MaxGramsTaken);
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

	void PushBills(EconomySim::FEconomy& Economy, const FCameBack& Back, int ServerDay)
	{
		if (!Back.bWasAway || Back.LeftDay <= 0 || ServerDay < Back.LeftDay)
		{
			return;
		}
		// The nights the crew's own clock ran while nobody was on. Hours that many can't have
		// crossed fewer midnights than their whole days, or more than one more.
		const int Least = std::max(Back.BusinessHours, 0) / 24;
		const int Nights = std::clamp(EconomySim::DayOf(Economy.Minute) - Back.LeftDay, Least, Least + 1);
		const int RanTo = Back.LeftDay + Nights;
		for (EconomySim::FBillState& Bill : Economy.Bills)
		{
			if (Bill.NextDueDay >= Back.LeftDay)
			{
				// Not late on leaving. Came due while away: due the day you're back. Days left: still left.
				Bill.NextDueDay = std::max(Bill.NextDueDay, ServerDay + std::max(Bill.NextDueDay - RanTo, 0));
				Bill.DaysLate = 0;
			}
			else
			{
				// Late on leaving and not paid since: the nights that ran while away don't count.
				Bill.DaysLate = std::max(Bill.DaysLate - Nights, 0);
			}
		}
	}
}
