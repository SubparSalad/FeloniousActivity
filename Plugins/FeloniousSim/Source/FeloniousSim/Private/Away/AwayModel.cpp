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

		// bStillGone: asked while they're still away, for the hours to run now. Asked as they come
		// back, the answer is final.
		FAbsence AbsenceAt(const FAway& Away, const FRules& Rules, FSec Now, bool bStillGone = false)
		{
			FAbsence Absence;
			if (!Rules.bEnabled || Away.Online > 0 || Away.LeftAt <= 0)
			{
				return Absence;
			}
			Absence.Away = Since(Away.LeftAt, Now);
			// A vacation starts once the crew counts as away. Until then the time is ordinary time,
			// so a crew that keeps stepping out for a few minutes freezes nothing with one declared.
			if (Away.VacationFrom > 0 && Absence.Away >= Seconds(Rules.OfflineAfterMinutes, 60))
			{
				Absence.Vacation = std::min(Absence.Away, Away.VacationDays * SecondsPerDay);
			}
			else if (Away.VacationFrom > 0 && bStillGone)
			{
				// Not known yet whether this is the vacation. No business hour runs until it is, or
				// an hour could run that the vacation then covers.
				Absence.Vacation = Absence.Away;
			}
			const FSec Window = Seconds(Rules.RunWindowDays, SecondsPerDay);
			Absence.Business = std::min(Absence.Away - Absence.Vacation, Window);
			Absence.Police = std::min(Absence.Away, Window);
			return Absence;
		}

		// Whole hours of what ran in this absence and of the part hour brought into it, less
		// the hours already handed out.
		// What an absence leaves unrun for the next one: the part of an hour that didn't fill, and
		// any whole hours the server hadn't run yet. Never more than the window holds.
		FSec Unrun(FSec Carry, FSec Ran, int Done, FSec Window)
		{
			const FSec Most = std::clamp<FSec>(Window, 0, MaxDays * SecondsPerDay);
			return std::clamp<FSec>(std::clamp<FSec>(Carry, 0, Most) + Ran - static_cast<FSec>(std::max(Done, 0)) * SecondsPerHour, 0, Most);
		}
		// A save can say more was left unrun than the window holds. It is read as the window, so a
		// damaged save can't hand out years of hours at once, or count past what a save holds.
		int Take(FSec Ran, FSec Carry, FSec Window, int& Done)
		{
			const FSec Most = std::clamp<FSec>(Window, 0, MaxDays * SecondsPerDay);
			const int Hours = static_cast<int>(std::min<FSec>((std::clamp<FSec>(Carry, 0, Most) + Ran) / SecondsPerHour, MaxDays * 24));
			const int New = std::max(Hours - Done, 0);
			Done += New;
			return New;
		}

		int DayKept(int Day)
		{
			return std::clamp(Day, 0, MaxDay);
		}

		// A time moved on by a length of time, and never past the end of the clock.
		FSec Later(FSec Then, FSec By)
		{
			return Clock(Clock(Then) + std::clamp<FSec>(By, 0, MaxSecond));
		}

		// Every time in a case file, moved on by the same minutes. Each struct is taken apart whole, so
		// if a line with brackets stops compiling, a value was added to that struct in CaseModel.h:
		// name it here, and move it too if it is a time.
		void MoveClock(CaseSim::FCase& Case, std::int64_t By)
		{
			auto& [Minute, RandomState, State, CaseNumber, OpenedAtMinute, ColdReviews, Items, ItemCount, NextItemId, FadedAway, Suspect, Tied,
				TiedCount, Warrant, NextWarrantAtMinute, bHasApproved, LastApproved, bSearchedSinceOpen, Arrests, HeatSeen, Searches, SearchCount,
				bWorkedByPlayer] = Case;
			Minute += By;
			OpenedAtMinute += OpenedAtMinute > 0 ? By : 0; // 0: no open case
			NextWarrantAtMinute += NextWarrantAtMinute > 0 ? By : 0;
			for (int Index = 0; Index < std::clamp(ItemCount, 0, CaseSim::MaxItems); ++Index)
			{
				auto& [Id, ItemCase, Kind, From, FeedIndex, Strength, Grams, Cents, AddedAtMinute, LastAtMinute, Reports, Links, LinkCount, Basis, Custody,
					Excluded, LedBy, bConfirmed, bWithCourt] = Items[Index];
				AddedAtMinute += By;
				LastAtMinute += By;
			}
			auto& [bActive, Type, Place, ApprovedAtMinute, ServeAtMinute, ExpiresAtMinute, bServed] = Warrant;
			if (bActive)
			{
				ApprovedAtMinute += By;
				ServeAtMinute += By;
				ExpiresAtMinute += By;
			}
			// A ruling (LastApproved, Searches) holds no time, and neither does the rest.
		}

		// The server is up now.
		// The same for the selling side: every day and minute it keeps moves on by whole days, so an
		// order agreed for six o'clock still knocks at six, a bill has as many days left, and nobody
		// forgot more than they had. 0 stands for "none" in most of them, and stays 0.
		void MoveClock(EconomySim::FEconomy& Economy, int Days)
		{
			const std::int64_t By = static_cast<std::int64_t>(Days) * EconomySim::MinutesPerDay;
			const auto Later = [By](std::int64_t& AtMinute) { AtMinute += AtMinute > 0 ? By : 0; };
			const auto LaterDay = [Days](int& OnDay) { OnDay = OnDay > 0 ? static_cast<int>(std::min<std::int64_t>(static_cast<std::int64_t>(OnDay) + Days, MaxDay)) : OnDay; };
			auto& [Minute, Cash, PricePerGram, Customers, Orders, Bills, Today, Yesterday, NextOrderId, RandomState, bEvicted, RegularsRandomState,
				Regulars, OffersRandomState] = Economy;
			Minute += By;
			for (auto& Order : Orders)
			{
				auto& [Id, Customer, Package, Status, bFirstOrder, TextMinute, VisitMinute, LeaveMinute, Bag, AskPrice, OfferPrice, MiddlePrice, KnockMinute,
					bOnCredit, bWaitingSent, bDoorAnswered, bBringIt, PreRolls, Haggle, Offer] = Order;
				Later(TextMinute);
				Later(VisitMinute);
				Later(LeaveMinute);
				Later(KnockMinute);
				Later(Offer.AnswerMinute);
			}
			for (auto& Bill : Bills)
			{
				auto& [NextDueDay, DaysLate] = Bill;
				NextDueDay = static_cast<int>(std::min<std::int64_t>(static_cast<std::int64_t>(NextDueDay) + Days, MaxDay)); // day 0 or before is a day too
			}
			for (EconomySim::FDayLedger* Ledger : { &Today, &Yesterday })
			{
				auto& [Day, MoneyIn, MoneyOut, BagsSold, GramsSold, OrdersTexted, CustomersLost, CashAtEnd, Tips, CreditGiven, CreditRepaid, CustomersSick,
					PreRollsSold] = *Ledger;
				LaterDay(Day);
			}
			for (auto& Regular : Regulars)
			{
				auto& [Trust, Memories, bHasBought, LastPaidPerGram, LastGrade, Owed, bAskedCreditThisWeek, bIntroduced, IntroducedDay, SickMinute, WellDay,
					SampleMinute, SampleGrade, bElsewhere] = Regular;
				LaterDay(IntroducedDay);
				Later(SickMinute);
				LaterDay(WellDay);
				Later(SampleMinute);
				for (auto& Memory : Memories)
				{
					auto& [Event, HappenedMinute, Strength, Detail, LastSaidInTextDay, LastSaidAtDoorDay] = Memory;
					Later(HappenedMinute);
					LaterDay(LastSaidInTextDay);
					LaterDay(LastSaidAtDoorDay);
				}
			}
			// A customer's urge and budget, the ledgers' sums and the dice hold no time.
		}

		void Seen(FAway& Away, FSec Now)
		{
			Away.SeenAt = std::max(Away.SeenAt, Now);
		}

		// Of every 100 regulars, how many are still yours after going unserved this long. Never
		// none, so that one share can be divided by another.
		double Remaining(const FRules& Rules, FSec Unserved)
		{
			const double Days = static_cast<double>(Unserved) / SecondsPerDay;
			return 100.0 - std::clamp((Days - Rules.RegularsWaitDays) * Rules.RegularsDriftPercentPerDay, 0.0,
				std::clamp(static_cast<double>(Rules.RegularsDriftMostPercent), 0.0, 99.0));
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

		// The target's ten minutes back are used up: police were coming live.
		bool GraceUsed(const FRules& Rules, const FHeld& Held)
		{
			return Held.bWaiting && Held.TimeOn >= Seconds(Rules.LoginGraceMinutes, 60);
		}
		bool SearchWaits(const FRules& Rules, const FAway& Away, const FHeld& Held, FSec Now)
		{
			if (Held.Type != CaseSim::EWarrant::Search || !Held.bWaiting || Rules.PaperRaids <= 0.f || Away.bRaidedThisAbsence || Away.Online != 0
				|| Away.LeftAt <= 0 || Since(Held.SignedAt, Now) < Seconds(Rules.WarrantWaitHours, SecondsPerHour))
			{
				return false;
			}
			// Nobody is on, and the warrant has waited its day.
			// - Nobody has been back since it began waiting: the home is searched now. Whether the
			//   crew still counts as on for a few minutes doesn't matter, or stepping in for a second
			//   every quarter of an hour would hold it off for good.
			// - Somebody was back, and their ten minutes weren't up: a dropped connection isn't an
			//   empty home. Police wait until the crew counts as away.
			// - Their ten minutes were up and police were coming: logging out at the door doesn't
			//   make it a lighter raid. It is searched now, and in full (OnEmptyHome).
			return Held.TimeOn <= 0 || GraceUsed(Rules, Held) || !CountsOnline(Away, Rules, Now);
		}
		EServe OnEmptyHome(const FRules& Rules, const FHeld& Held)
		{
			return (Held.bSignedOnline && Rules.FullSearchIfSignedOnline > 0.f) || GraceUsed(Rules, Held) ? EServe::FullSearch : EServe::Paper;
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
		Away.SeenDay = DayKept(Day);
		// Nothing kept here happened after now. If the server's clock was set back, or once said
		// something far ahead, a crew would otherwise count as only just gone until it caught up.
		Away.LeftAt = std::min(Away.LeftAt, Now);
		Away.VacationFrom = std::min(Away.VacationFrom, Now);
		for (FHeld& Held : Away.Held)
		{
			Held.SignedAt = std::min(Held.SignedAt, Now);
			Held.SeenAt = std::min(Held.SeenAt, Now);
			Held.GoneAt = std::min(Held.GoneAt, Now);
		}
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
		Away.LeftAt = std::max<FSec>(Now, 1); // 0 would mean somebody is on
		Away.LeftDay = DayKept(Day);
		Away.BusinessHoursRun = 0;
		Away.PoliceHoursRun = 0;
		Away.bRaidedThisAbsence = false; // a new absence, however short the last one was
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
			const FSec Window = Seconds(Rules.RunWindowDays, SecondsPerDay);
			Away.BusinessCarry = Unrun(Away.BusinessCarry, Absence.Business, Away.BusinessHoursRun, Window);
			Away.PoliceCarry = Unrun(Away.PoliceCarry, Absence.Police, Away.PoliceHoursRun, Window);
			FReport& Report = Away.Report;
			Report.BusinessHours = std::min(Report.BusinessHours + std::max(Away.BusinessHoursRun, 0), MaxDays * 24);
			Report.PoliceHours = std::min(Report.PoliceHours + std::max(Away.PoliceHoursRun, 0), MaxDays * 24);
			// The regulars. They wait through a vacation and through any time nobody serves them, on
			// from the last absence: only a sale ends the wait (ServedRegulars), or dealers who were
			// left to serve them while the businesses ran. The vacation comes first, then the
			// businesses run, then they shut.
			const bool bServed = bDealers && Absence.Business >= SecondsPerHour; // the dealers worked an hour of it at least
			const FSec Most = MaxDays * SecondsPerDay;
			const FSec Waited = std::clamp<FSec>(Away.Unserved, 0, Most);
			const FSec WaitedOn = std::min(Waited + (bServed ? Absence.Vacation : Absence.Away), Most);
			double Kept = Remaining(Rules, WaitedOn) / Remaining(Rules, Waited); // of those still here
			Away.Unserved = WaitedOn;
			if (bServed)
			{
				Away.Unserved = std::clamp<FSec>(Absence.Away - Absence.Vacation - Absence.Business, 0, Most); // since the businesses shut
				Kept *= Remaining(Rules, Away.Unserved) / 100.0;
			}
			Back.RegularsDriftPercent = static_cast<float>(std::clamp((1.0 - Kept) * 100.0, 0.0, 100.0));
			Report.RegularsDriftPercent = 100.f - (100.f - std::clamp(Report.RegularsDriftPercent, 0.f, 100.f)) * (1.f - Back.RegularsDriftPercent / 100.f);
			if (bWasAway)
			{
				const double AwayDays = static_cast<double>(Absence.Away) / SecondsPerDay;

				Back.bWasAway = true;
				Back.bVacation = Away.VacationFrom > 0;
				Back.LeftDay = Away.LeftDay;
				Back.WinBackTimes = Back.bVacation ? Rules.WinBackTimes : 1.f;
				// A vacation lets your blocks go. Otherwise your share halves as it goes unworked.
				Back.TurfLeftPercent = Back.bVacation ? 0.f : static_cast<float>(100.0 * std::pow(0.5, AwayDays / Rules.TurfHalfLifeDays));

				Report.bUnread = true;
				Report.AwayHours = std::min(Report.AwayHours + static_cast<int>(Absence.Away / SecondsPerHour), MaxDays * 24);
				Report.bVacation = Report.bVacation || Back.bVacation;
				const FSec Run = Absence.Away - Absence.Vacation;
				Report.bClosed = Report.bClosed || Run > Seconds(Rules.RunWindowDays, SecondsPerDay);
				Report.bDormant = Report.bDormant || Run >= Seconds(Rules.DormantAfterDays, SecondsPerDay);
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
		const bool bCutOff = Away.Online > 0;
		if (bCutOff)
		{
			Away.Online = 1;
			Left(Away, Rules, Away.SeenAt, Away.SeenDay);
			// They didn't leave: the server did. A vacation they had declared hasn't started, and
			// is still declared for when they do leave.
			Away.VacationFrom = 0;
		}
		if (Down > 0)
		{
			Away.LeftAt = Away.LeftAt > 0 ? Later(Away.LeftAt, Down) : 0;
			Away.VacationFrom = Away.VacationFrom > 0 ? Later(Away.VacationFrom, Down) : 0;
			Away.VacationAgainAt = Away.VacationAgainAt > 0 ? Later(Away.VacationAgainAt, Down) : 0;
			for (FHeld& Held : Away.Held)
			{
				Held.SignedAt = Later(Held.SignedAt, Down);
				Held.GoneAt = Held.GoneAt > 0 ? Later(Held.GoneAt, Down) : 0;
			}
		}
		if (bCutOff)
		{
			// And nobody is home to answer for it, so they count as away at once: no robbing the
			// stash and no live raid in the quarter of an hour somebody who logs out is still "there".
			Away.LeftAt = std::max<FSec>(Now - Seconds(Rules.OfflineAfterMinutes, 60), 1);
			// But they were home a moment ago, and can't be back before the server is. A search
			// that was waiting for them isn't served on paper before they have had as long to
			// come back as anybody whose connection dropped.
			const FSec Soonest = Later(Now, Seconds(Rules.OfflineAfterMinutes, 60)) - Seconds(Rules.WarrantWaitHours, SecondsPerHour);
			for (FHeld& Held : Away.Held)
			{
				Held.SignedAt = std::clamp<FSec>(std::max(Held.SignedAt, Soonest), 0, Now);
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
		return Rules.bEnabled && Away.Online == 0 && Away.VacationFrom > 0 && Away.LeftAt > 0
			&& Since(Away.LeftAt, Now) >= Seconds(Rules.OfflineAfterMinutes, 60) // it starts once they count as away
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
		if (Away.Online > 0 || Away.LeftAt <= 0)
		{
			return 0; // somebody is on: what earlier absences left unrun waits for the next one
		}
		return Take(AbsenceAt(Away, Rules, Now, true).Business, Away.BusinessCarry, Seconds(Rules.RunWindowDays, SecondsPerDay), Away.BusinessHoursRun);
	}

	int TakePoliceHours(FAway& Away, const FRules& Rules, FSec Now)
	{
		Now = Clock(Now);
		if (!Rules.bEnabled)
		{
			return 0;
		}
		Seen(Away, Now);
		if (Away.Online > 0 || Away.LeftAt <= 0)
		{
			return 0;
		}
		return Take(AbsenceAt(Away, Rules, Now, true).Police, Away.PoliceCarry, Seconds(Rules.RunWindowDays, SecondsPerDay), Away.PoliceHoursRun);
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
		if (Suspect.empty()) // every case file is somebody's: nothing is kept, or saved, for nobody
		{
			return EServe::Wait;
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
					// No room, which takes more suspects than can be on at once. Police wait. Pushing
					// another suspect's warrant out would start its times over, and with enough
					// suspects taking turns nobody's would ever be served.
					return EServe::Wait;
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
		// When police begin waiting for the target, who then gets the grace on coming back. A search:
		// once the crew counts as away. An arrest: once its suspect has been gone as long as that
		// takes, so a dropped connection neither buys ten minutes nor brings police early.
		if (bArrest && bSuspectOnline)
		{
			Held.GoneAt = 0;
		}
		else if (bArrest && Held.GoneAt <= 0)
		{
			Held.GoneAt = Away.Online <= 0 && Away.LeftAt > 0 ? Away.LeftAt : std::max<FSec>(Now, 1);
		}
		if (bArrest ? !bSuspectOnline && Since(Held.GoneAt, Now) >= Seconds(Rules.OfflineAfterMinutes, 60) : !bCounted)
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
		if (Held.bWaiting || Warrant.bServed || (bArrest && !bSuspectOnline))
		{
			Keep(Case);
		}
		if (bArrest && !bSuspectOnline)
		{
			return EServe::Wait; // nobody is arrested while they're away, however briefly
		}
		if (!Held.bWaiting)
		{
			return Warrant.bServed ? EServe::Live : EServe::Wait;
		}
		if (bTargetOn)
		{
			return Held.TimeOn >= Seconds(Rules.LoginGraceMinutes, 60) ? EServe::Live : EServe::Wait;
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

	void Forget(FAway& Away, const std::string& Suspect)
	{
		const auto Found = FindHeld(Away, Suspect);
		if (Found != Away.Held.end())
		{
			Away.Held.erase(Found);
		}
	}

	bool OwedOnLeaving(const EconomySim::FEconomy& Economy, int LeftDay)
	{
		return LeftDay > 0 && std::any_of(Economy.Bills.begin(), Economy.Bills.end(),
			[LeftDay](const EconomySim::FBillState& Bill) { return Bill.NextDueDay < LeftDay; });
	}

	void BringEconomyBack(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FCameBack& Back, std::int64_t ServerMinute,
		EconomySim::FEvents& OutEvents)
	{
		// Which bills waited for the crew: those not yet overdue on the day they left.
		std::vector<bool> bWaited(Economy.Bills.size(), false);
		for (size_t Index = 0; Back.bWasAway && Index < Economy.Bills.size(); ++Index)
		{
			bWaited[Index] = Back.LeftDay <= 0 || Economy.Bills[Index].NextDueDay >= Back.LeftDay;
		}
		const bool bSheltered = Back.bWasAway && !OwedOnLeaving(Economy, Back.LeftDay);
		const std::int64_t Behind = ServerMinute - Economy.Minute;
		if (Behind > 0)
		{
			// Whole days are skipped only for a crew that was away. A short drop is all run.
			const int Days = Back.bWasAway ? static_cast<int>(std::min<std::int64_t>(Behind / EconomySim::MinutesPerDay, MaxDay)) : 0;
			MoveClock(Economy, Days);
			if (Economy.Minute < ServerMinute)
			{
				EconomySim::AdvanceTo(Economy, bSheltered ? SetupForAwayHours(Setup) : Setup, ServerMinute, OutEvents);
			}
		}
		for (size_t Index = 0; Index < Economy.Bills.size(); ++Index)
		{
			if (bWaited[Index])
			{
				Economy.Bills[Index].DaysLate = 0; // due the day you're back, and not late
			}
		}
	}

	int BringCaseBack(FAway& Away, const std::string& Suspect, CaseSim::FCase& Case, std::int64_t ServerMinute)
	{
		const std::int64_t Behind = ServerMinute - Case.Minute;
		if (Behind <= 0)
		{
			return 0;
		}
		const std::int64_t By = std::min<std::int64_t>(Behind / CaseSim::MinutesPerDay, MaxDay) * CaseSim::MinutesPerDay;
		if (By > 0)
		{
			// The warrant held here is known by the minute it was approved, which moves with the file.
			const auto Found = FindHeld(Away, Suspect);
			const bool bSame = Found != Away.Held.end() && Case.Warrant.bActive && Found->Type == Case.Warrant.Type
				&& Found->ApprovedMinute == Case.Warrant.ApprovedAtMinute;
			MoveClock(Case, By);
			if (bSame)
			{
				Found->ApprovedMinute = Case.Warrant.ApprovedAtMinute;
			}
		}
		return static_cast<int>((ServerMinute - Case.Minute) / CaseSim::MinutesPerHour);
	}
}
