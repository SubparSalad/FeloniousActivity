// Automated tests for the rules for while you're away (Away/AwayModel.h): who counts as
// there, what runs and for how long, vacations, and police with a warrant for an empty home.
// They play DT_AwayRules against the real case file, jar, stash and search.
// Run them with: bash Tools/test-sim.sh

#include "AwayData.h"
#include "CaseData.h"
#include "CustodyData.h"
#include "EconomyData.h"
#include "LaunderingData.h"
#include "SkillData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Away/AwayModel.h"
#include "Case/CaseModel.h"
#include "Progression/Carryover.h"

#include <cstdlib>
#include <string>
#include <vector>

using namespace AwaySim;

namespace
{
	std::string Data()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const FRules& Rules()
	{
		static const FRules Loaded = SimTest::LoadAwayData(Data()).Rules;
		return Loaded;
	}
	const CaseSim::FData& CaseRules()
	{
		static const CaseSim::FData Loaded = SimTest::LoadCaseData(Data(), "Stage2").Data;
		return Loaded;
	}
	const CustodySim::FData& CustodyRules()
	{
		static const SimTest::FCustodyDataLoad Loaded = SimTest::LoadCustodyData(Data(), "Stage2");
		return Loaded.Data;
	}
	const SkillSim::FCarryover& Carryover()
	{
		static std::vector<std::string> Problems;
		static const SkillSim::FCarryover Loaded = SimTest::LoadCarryover(Data(), Problems);
		return Loaded;
	}
	const SimTest::FEconomyData& Trade()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(Data(), "VersionOne", 3);
		return Loaded;
	}

	constexpr FSec Minute = 60;
	constexpr FSec Hour = 60 * Minute;
	constexpr FSec Day = 24 * Hour;
	constexpr FSec Start = 1'000'000'000; // any real time will do

	constexpr CaseSim::FLink Me{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };

	// A crew with one member on, who came at Start.
	FAway OneOn()
	{
		FAway Away;
		Joined(Away, Rules(), Start, 10, false);
		return Away;
	}

	// The same, with that member gone again at Start + 1 hour.
	FAway AllGone(FSec At = Start + Hour)
	{
		FAway Away = OneOn();
		Left(Away, Rules(), At, 10);
		return Away;
	}

	CaseSim::FCase Case()
	{
		return CaseSim::NewCase(CaseRules(), 5, Me, Home, 10 * CaseSim::MinutesPerDay);
	}

	// A search warrant a judge has just signed, without the weeks of police work before it.
	void Sign(CaseSim::FCase& File, CaseSim::EWarrant Type = CaseSim::EWarrant::Search)
	{
		File.Warrant = CaseSim::FWarrant{};
		File.Warrant.bActive = true;
		File.Warrant.Type = Type;
		File.Warrant.Place = Type == CaseSim::EWarrant::Search ? Home : Me;
		File.Warrant.ApprovedAtMinute = File.Minute;
		File.Warrant.ServeAtMinute = File.Minute + 8 * 60;
		File.Warrant.ExpiresAtMinute = File.Warrant.ServeAtMinute + 3 * CaseSim::MinutesPerDay;
	}

	// $900 in the jar, six bags out, $2,000 and four bags under the floor, $1,000 banked.
	struct FHouse
	{
		EconomySim::FEconomy Economy;
		std::vector<CraftSim::FBag> Bags;
		StashSim::FStash Stash;
		StashSim::FData StashData = SimTest::LoadStashData(Data(), "FullDemo").Data;
		LaunderingSim::FSetup MoneySetup = SimTest::LoadMoneyRules(Data(), "Standard").Setup;
		LaunderingSim::FMoney Money;
		CraftSim::FRandom Random = CraftSim::SeededRandom(3);
		CustodySim::FHeard Heard;

		FHouse()
		{
			EconomySim::FEvents Events;
			Economy = EconomySim::NewEconomy(Trade().Setup, 9 * 24 * 60 + 9 * 60, 7, Events);
			Economy.Cash = 90'000;
			CraftSim::FBag Bag;
			Bag.TrueGrams = Bag.ShownGrams = Bag.TargetGrams = 3.5f;
			Bags.assign(6, Bag);
			CraftSim::FCraftResult Work;
			Work.Finish = 0.9f;
			Work.OutputAmount = 1.f;
			EXPECT_TRUE(StashSim::Build(Stash, StashData, Work, 9 * 24 * 60) == StashSim::EResult::Done, "a stash under the floor");
			int Id = 0;
			StashSim::FCents Jar = 200'000;
			for (int Index = 0; Index < 4; ++Index)
			{
				EXPECT_TRUE(StashSim::PutBag(Stash, StashData, Bag, Id) == StashSim::EResult::Done, "a bag under the floor");
			}
			EXPECT_TRUE(StashSim::PutCash(Stash, StashData, Jar, 200'000) == StashSim::EResult::Done, "and $2,000");
			Money = LaunderingSim::NewMoney(MoneySetup, 9 * 24 * 60);
			Money.Bank = 100'000;
		}

		CustodySim::FHoldings Has()
		{
			CustodySim::FHoldings All;
			All.Economy = &Economy;
			All.Setup = &Trade().Setup;
			All.Bags = &Bags;
			All.Stash = &Stash;
			All.StashData = &StashData;
			All.Money = &Money;
			All.MoneySetup = &MoneySetup;
			return All;
		}

		FRaid Serve(FAway& Away, CaseSim::FCase& File, EServe How, FSec At, const FFinds& Finds = {})
		{
			return ServeWhileAway(Away, Rules(), "p1", How, At, Finds, Has(), CustodyRules(), Carryover(), File, CaseRules(), Random, Heard);
		}
	};
}

SIM_TEST("away: away rules read from the table")
{
	const SimTest::FAwayDataLoad Load = SimTest::LoadAwayData(Data());
	EXPECT_TRUE(Load.Problems.empty(), Load.Problems.empty() ? "no problems" : Load.Problems.front().c_str());
	EXPECT_TRUE(Load.Release == "Update4", "the offline rules wait for community servers");
}

SIM_TEST("away: away rules switched off do nothing")
{
	const FRules Off;
	FAway Away;
	Joined(Away, Off, Start, 10, false);
	Left(Away, Off, Start + Hour, 10);
	EXPECT_TRUE(Away.Online == 0 && Away.LeftAt == 0, "nothing is tracked");
	EXPECT_TRUE(CountsOnline(Away, Off, Start + 30 * Day), "nobody counts as away");
	EXPECT_TRUE(TakeBusinessHours(Away, Off, Start + 30 * Day) == 0 && TakePoliceHours(Away, Off, Start + 30 * Day) == 0, "nothing runs");
	EXPECT_TRUE(DeclareVacation(Away, Off, 5, Start) == EResult::Off, "no vacations");
	EXPECT_TRUE(!LeavingCountsAsArrest(Off, { true, true, true }, Day), "no arrests for leaving");
	CaseSim::FCase File = Case();
	Sign(File);
	EXPECT_TRUE(Step(Away, Off, "p1", true, File, Start) == EServe::Wait, "police keep the case file's hour");
	File.Warrant.bServed = true;
	EXPECT_TRUE(Step(Away, Off, "p1", true, File, Start) == EServe::Live, "and come when it says");
	EXPECT_TRUE(Away.Held.empty(), "nothing is held");
}

SIM_TEST("away: a crew counts as on for fifteen minutes after leaving")
{
	FAway Away = AllGone(Start);
	EXPECT_TRUE(CountsOnline(Away, Rules(), Start + 14 * Minute), "still on at 14 minutes");
	EXPECT_TRUE(!CountsOnline(Away, Rules(), Start + 15 * Minute), "away at 15");
	EXPECT_TRUE(RivalsMayMove(Away, Rules(), Start + 14 * Minute) && !RivalsMayMove(Away, Rules(), Start + 15 * Minute), "rivals wait for them");
	EXPECT_TRUE(PlayersMayRob(Away, Rules(), EPlace::Stash, Start + 14 * Minute), "logging out mid-robbery saves nothing");
	EXPECT_TRUE(!PlayersMayRob(Away, Rules(), EPlace::Stash, Start + 15 * Minute), "then the stash is safe");
	EXPECT_TRUE(PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, Start + Day), "a working corner can still be robbed");
	EXPECT_TRUE(!PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, Start + 8 * Day), "not once it shut");
}

SIM_TEST("away: an hour away runs one hour for a week at most")
{
	FAway Away = AllGone(Start);
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 5 * Hour + 30 * Minute) == 5, "five hours");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 5 * Hour + 45 * Minute) == 0, "not twice");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 4 * Hour) == 0, "a clock that goes back gives nothing");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 100 * Day) == 7 * 24 - 5, "a week at most");
	EXPECT_TRUE(TakePoliceHours(Away, Rules(), Start + 100 * Day) == 7 * 24, "police too");

	const FCameBack Back = Joined(Away, Rules(), Start + 100 * Day, 10, false);
	EXPECT_TRUE(Back.bWasAway && !Back.bVacation && Back.BusinessHours == 168, "a week of business hours, for the rent");
	EXPECT_TRUE(Away.Report.bUnread && Away.Report.AwayHours == 2400 && Away.Report.BusinessHours == 168, "the report says so");
	EXPECT_TRUE(Away.Report.bClosed && Away.Report.bDormant, "shut, and dormant past 14 days");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 101 * Day) == 0, "nothing left while somebody is on");
}

SIM_TEST("away: hours come out the same in many steps or one")
{
	FAway Steps = AllGone(Start);
	int Total = 0;
	for (FSec At = Start; At <= Start + 3 * Day; At += 7 * Minute)
	{
		Total += TakeBusinessHours(Steps, Rules(), At);
	}
	Total += TakeBusinessHours(Steps, Rules(), Start + 3 * Day);
	EXPECT_TRUE(Total == 72, "three days are 72 hours however often the server asks");
}

SIM_TEST("away: a short trip out is not an absence")
{
	FAway Away = AllGone(Start);
	const FCameBack Back = Joined(Away, Rules(), Start + 10 * Minute, 10, false);
	EXPECT_TRUE(!Back.bWasAway && !Away.Report.bUnread, "no report after ten minutes");
}

SIM_TEST("away: a second member keeps the crew on")
{
	FAway Away = OneOn();
	Joined(Away, Rules(), Start + Minute, 10, false);
	Left(Away, Rules(), Start + Hour, 10);
	EXPECT_TRUE(Away.Online == 1 && CountsOnline(Away, Rules(), Start + 10 * Day), "one member keeps it on");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 10 * Day) == 0, "so nothing runs as away");
}

SIM_TEST("away: a vacation stops the businesses but not the police")
{
	FAway Away = OneOn();
	EXPECT_TRUE(DeclareVacation(Away, Rules(), 31, Start) == EResult::BadDays, "30 days at most");
	EXPECT_TRUE(DeclareVacation(Away, Rules(), 10, Start) == EResult::Done, "ten days");
	EXPECT_TRUE(DeclareVacation(Away, Rules(), 5, Start) == EResult::AlreadyOne, "one at a time");
	Left(Away, Rules(), Start, 10);
	EXPECT_TRUE(OnVacation(Away, Rules(), Start + 5 * Day), "on vacation");
	EXPECT_TRUE(!PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, Start + 5 * Day), "the corners are shut");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 5 * Day) == 0, "nothing of theirs runs");
	EXPECT_TRUE(TakePoliceHours(Away, Rules(), Start + 5 * Day) == 120, "police keep at it");
	EXPECT_TRUE(!OnVacation(Away, Rules(), Start + 10 * Day), "over after ten days");
	EXPECT_TRUE(TakeBusinessHours(Away, Rules(), Start + 12 * Day) == 48, "then the ordinary rules");

	const FCameBack Back = Joined(Away, Rules(), Start + 12 * Day, 10, false);
	EXPECT_TRUE(Back.bVacation && Back.TurfLeftPercent == 0.f && Back.WinBackTimes == 2.f, "the blocks let go, regulars easier to win back");
	EXPECT_TRUE(DeclareVacation(Away, Rules(), 5, Start + 20 * Day) == EResult::TooSoon, "not again for two weeks");
	EXPECT_TRUE(DeclareVacation(Away, Rules(), 5, Start + 27 * Day) == EResult::Done, "then again");
}

SIM_TEST("away: a vacation can be called off before leaving")
{
	FAway Away = OneOn();
	DeclareVacation(Away, Rules(), 10, Start);
	EXPECT_TRUE(CancelVacation(Away, Rules()) == EResult::Done, "called off");
	Left(Away, Rules(), Start, 10);
	EXPECT_TRUE(!OnVacation(Away, Rules(), Start + Day), "so it never starts");
}

SIM_TEST("away: coming straight back keeps the declared vacation")
{
	FAway Away = OneOn();
	DeclareVacation(Away, Rules(), 10, Start);
	Left(Away, Rules(), Start, 10);
	Joined(Away, Rules(), Start + 5 * Minute, 10, false);
	EXPECT_TRUE(Away.VacationDays == 10 && Away.VacationFrom == 0, "not started, not spent");
	Left(Away, Rules(), Start + Hour, 10);
	EXPECT_TRUE(OnVacation(Away, Rules(), Start + Day), "it starts when they really leave");
}

SIM_TEST("away: unserved regulars drift after three days but never all")
{
	struct FTry { int Days; bool bDealers; float Drift; };
	for (const FTry& Try : { FTry{ 2, false, 0.f }, FTry{ 5, false, 20.f }, FTry{ 60, false, 50.f }, FTry{ 8, true, 0.f }, FTry{ 12, true, 20.f } })
	{
		FAway Away = AllGone(Start);
		const FCameBack Back = Joined(Away, Rules(), Start + Try.Days * Day, 10, Try.bDealers);
		EXPECT_NEAR(Back.RegularsDriftPercent, Try.Drift, 0.01f, "drift");
	}
}

SIM_TEST("away: your share of a block halves every week away")
{
	FAway Away = AllGone(Start);
	const FCameBack Back = Joined(Away, Rules(), Start + 14 * Day, 10, false);
	EXPECT_NEAR(Back.TurfLeftPercent, 25.f, 0.01f, "a quarter after two weeks");
}

SIM_TEST("away: rent stands still except for the days that ran")
{
	// Left on day 10. The businesses ran their week, seven nights, and the crew's clock stopped on day 17.
	FCameBack Back;
	Back.bWasAway = true;
	Back.LeftDay = 10;
	Back.BusinessHours = 7 * 24;
	EconomySim::FEconomy Economy;
	Economy.Minute = EconomySim::StartOfDay(17) + 9 * 60;
	// Came due on the second night away and went unpaid for five; due in twenty days; two nights late on leaving.
	Economy.Bills = { { 12, 5 }, { 30, 0 }, { 8, 2 + 7 } };
	PushBills(Economy, Back, 220);
	EXPECT_TRUE(Economy.Bills[0].NextDueDay == 220 && Economy.Bills[0].DaysLate == 0, "came due while away: due today, not late");
	EXPECT_TRUE(Economy.Bills[1].NextDueDay == 233, "thirteen days still to go");
	EXPECT_TRUE(Economy.Bills[2].NextDueDay == 8 && Economy.Bills[2].DaysLate == 2, "a late bill is as late as it was");

	EconomySim::FEconomy Untouched;
	Untouched.Bills = { { 12, 5 } };
	PushBills(Untouched, FCameBack{}, 220);
	EXPECT_TRUE(Untouched.Bills[0].NextDueDay == 12 && Untouched.Bills[0].DaysLate == 5, "nothing moves for somebody who wasn't away");
}

SIM_TEST("away: rent moved after the clock already jumped is a night out at most")
{
	// The server is asked to move the bills first and the crew's clock after. One that does it the
	// other way round would have every night of a long absence taken off a late bill.
	FCameBack Back;
	Back.bWasAway = true;
	Back.LeftDay = 10;
	Back.BusinessHours = 7 * 24;
	EconomySim::FEconomy Economy;
	Economy.Minute = EconomySim::StartOfDay(220) + 9 * 60; // already the server's day
	Economy.Bills = { { 30, 0 }, { 8, 20 } };
	PushBills(Economy, Back, 220);
	EXPECT_TRUE(Economy.Bills[0].NextDueDay == 232, "twelve days to go where thirteen were right");
	EXPECT_TRUE(Economy.Bills[1].DaysLate == 12, "eight nights taken off where seven ran, not all 210");
}

SIM_TEST("away: a warrant signed while away becomes a paper raid after a day")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File);
	const FSec Signed = Start + Hour;
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Signed) == EServe::Wait, "waits for them");
	File.Warrant.bServed = true; // police o'clock comes and goes
	File.Minute += 5 * CaseSim::MinutesPerDay;
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Signed + 23 * Hour) == EServe::Wait, "still waiting at 23 hours");
	EXPECT_TRUE(File.Warrant.ExpiresAtMinute > File.Minute, "and it doesn't run out");
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Signed + 24 * Hour) == EServe::Paper, "then on paper");
}

SIM_TEST("away: logging off never turns a search into a paper raid")
{
	FAway Away = OneOn();
	CaseSim::FCase File = Case();
	Sign(File);
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start) == EServe::Wait, "not yet police o'clock");
	Left(Away, Rules(), Start + Minute, 10);
	File.Warrant.bServed = true;
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + 10 * Minute) == EServe::Live, "police come while they still count as on");
	File.Warrant.bServed = false;
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + 25 * Hour) == EServe::FullSearch, "gone longer, every spot is searched");
}

SIM_TEST("away: a waiting warrant is played when they come back but not at once")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File);
	Step(Away, Rules(), "p1", false, File, Start + Hour);
	Joined(Away, Rules(), Start + 3 * Hour, 10, false);
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 3 * Hour + 9 * Minute) == EServe::Wait, "not in the first ten minutes");
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 3 * Hour + 10 * Minute) == EServe::Live, "then live");
}

SIM_TEST("away: peeking in and leaving does not move the clock")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File);
	const FSec Signed = Start + Hour;
	Step(Away, Rules(), "p1", false, File, Signed);
	Joined(Away, Rules(), Signed + 20 * Hour, 10, false);
	Left(Away, Rules(), Signed + 20 * Hour + 9 * Minute, 10);
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Signed + 20 * Hour + 30 * Minute) == EServe::Wait, "not yet");
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Signed + 24 * Hour) == EServe::Paper, "the same day it was due anyway");
}

SIM_TEST("away: nobody is arrested while away")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File, CaseSim::EWarrant::Arrest);
	File.Warrant.bServed = true;
	File.Minute += 30 * CaseSim::MinutesPerDay;
	for (int Hours = 1; Hours <= 200; Hours += 7)
	{
		EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + Hours * Hour) == EServe::Wait, "no arrest while away");
	}
	EXPECT_TRUE(File.Warrant.ExpiresAtMinute > File.Minute, "the warrant waits for them");
	Joined(Away, Rules(), Start + 300 * Hour, 10, false);
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 300 * Hour) == EServe::Wait, "not at once");
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 300 * Hour + 10 * Minute) == EServe::Live, "then");
}

SIM_TEST("away: logging out and in again does not start an arrest's grace over")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File, CaseSim::EWarrant::Arrest);
	Step(Away, Rules(), "p1", false, File, Start + Hour);
	Joined(Away, Rules(), Start + 2 * Hour, 10, false);
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 2 * Hour) == EServe::Wait, "not at once");
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 2 * Hour + 9 * Minute) == EServe::Wait, "still not");
	Left(Away, Rules(), Start + 2 * Hour + 9 * Minute, 10);
	Step(Away, Rules(), "p1", false, File, Start + 2 * Hour + 9 * Minute);
	Joined(Away, Rules(), Start + 5 * Hour, 10, false);
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 5 * Hour) == EServe::Wait, "one minute left");
	EXPECT_TRUE(Step(Away, Rules(), "p1", true, File, Start + 5 * Hour + Minute) == EServe::Live, "then police");
}

SIM_TEST("away: after a vacation the corners can be robbed while they run")
{
	FAway Away = OneOn();
	DeclareVacation(Away, Rules(), 10, Start);
	Left(Away, Rules(), Start, 10);
	EXPECT_TRUE(!PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, Start + 5 * Day), "shut during it");
	EXPECT_TRUE(PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, Start + 12 * Day), "working again");
	EXPECT_TRUE(!PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, Start + 18 * Day), "shut after the window");
}

SIM_TEST("away: a paper raid takes what is in sight and leaves the hiding spot")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File);
	FHouse House;
	Step(Away, Rules(), "p1", false, File, Start + Hour);
	const EServe How = Step(Away, Rules(), "p1", false, File, Start + 25 * Hour);
	EXPECT_TRUE(How == EServe::Paper, "a paper raid");
	FFinds Finds;
	Finds.bGrowInSight = true;
	const FRaid Raid = House.Serve(Away, File, How, Start + 25 * Hour, Finds);
	EXPECT_TRUE(Raid.bServed, "served");
	EXPECT_TRUE(House.Economy.Cash == 0 && House.Bags.empty(), "the jar and the bags are gone");
	EXPECT_TRUE(House.Stash.Cash == 200'000 && House.Stash.Bags.size() == 4, "the floor isn't looked under");
	EXPECT_TRUE(House.Money.Bank == 100'000, "nor the bank");
	EXPECT_TRUE(Raid.bGrowTaken && Raid.Result.SearchItem != 0, "and the case file has it");
	EXPECT_TRUE(!File.Warrant.bActive, "the warrant is used");
	EXPECT_TRUE(Away.Report.bRaided && Away.Report.CashTaken == 90'000 && Away.Report.BagsTaken == 6 && !Away.Report.bStashFound, "the report");
	EXPECT_TRUE(!House.Serve(Away, File, How, Start + 25 * Hour, Finds).bServed, "once");
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + 26 * Hour) == EServe::Wait, "nothing more to do");
}

SIM_TEST("away: a paper raid that knows the spot still leaves something")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File);
	FHouse House;
	Step(Away, Rules(), "p1", false, File, Start + Hour);
	FFinds Finds;
	Finds.bCaseNamesStash = true;
	const FRaid Raid = House.Serve(Away, File, EServe::Paper, Start + Hour, Finds);
	EXPECT_TRUE(!Raid.bServed, "not before it's due");
	Step(Away, Rules(), "p1", false, File, Start + 25 * Hour);
	const FRaid Due = House.Serve(Away, File, EServe::Paper, Start + 25 * Hour, Finds);
	EXPECT_TRUE(Due.bServed && Due.Lost.bFoundStash, "the case file led them to it");
	EXPECT_TRUE(House.Stash.Cash == 50'000 && House.Stash.Bags.size() == 2, "$500 and two bags stay");
	EXPECT_TRUE(Due.Lost.StashCash == 150'000 && Away.Report.BagsTaken == 8, "the rest is listed");
}

SIM_TEST("away: a vacation seals the hiding spot")
{
	FAway Away = OneOn();
	DeclareVacation(Away, Rules(), 10, Start);
	Left(Away, Rules(), Start + Hour, 10);
	CaseSim::FCase File = Case();
	Sign(File);
	FHouse House;
	Step(Away, Rules(), "p1", false, File, Start + 2 * Hour);
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + 26 * Hour) == EServe::Paper, "a vacation doesn't stop police");
	FFinds Finds;
	Finds.bCaseNamesStash = true;
	const FRaid Raid = House.Serve(Away, File, EServe::Paper, Start + 26 * Hour, Finds);
	EXPECT_TRUE(Raid.bServed && Raid.bStashSealed && House.Stash.Cash == 200'000, "sealed");
}

SIM_TEST("away: declaring a vacation does not seal a warrant already signed")
{
	FAway Away = OneOn();
	CaseSim::FCase File = Case();
	Sign(File);
	Step(Away, Rules(), "p1", true, File, Start);
	DeclareVacation(Away, Rules(), 10, Start + Minute);
	Left(Away, Rules(), Start + 2 * Minute, 10);
	FHouse House;
	const EServe How = Step(Away, Rules(), "p1", false, File, Start + 25 * Hour);
	EXPECT_TRUE(How == EServe::FullSearch, "signed while they were on");
	FFinds Finds;
	Finds.bCaseNamesStash = true;
	const FRaid Raid = House.Serve(Away, File, How, Start + 25 * Hour, Finds);
	EXPECT_TRUE(Raid.bServed && !Raid.bStashSealed && Raid.Lost.bFoundStash, "no seal after the fact");
	EXPECT_TRUE(Away.Report.bFullSearch, "the report says it was a full search");
}

SIM_TEST("away: only one raid while away")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	FHouse House;
	Sign(File);
	Step(Away, Rules(), "p1", false, File, Start + Hour);
	Step(Away, Rules(), "p1", false, File, Start + 25 * Hour);
	EXPECT_TRUE(House.Serve(Away, File, EServe::Paper, Start + 25 * Hour).bServed, "the first");
	House.Economy.Cash = 10'000;
	File.Minute += CaseSim::MinutesPerDay;
	Sign(File);
	Step(Away, Rules(), "p1", false, File, Start + 30 * Hour);
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + 60 * Hour) == EServe::Wait, "the second waits for them");
}

SIM_TEST("away: leaving in trouble is an arrest")
{
	EXPECT_TRUE(!LeavingCountsAsArrest(Rules(), { false, true, false }, 59), "a short drop is fine");
	EXPECT_TRUE(LeavingCountsAsArrest(Rules(), { false, true, false }, 60), "a minute in a chase isn't");
	EXPECT_TRUE(!LeavingCountsAsArrest(Rules(), {}, Day), "leaving in peace never");
}

SIM_TEST("away: after a crash they left when last seen")
{
	FAway Away = OneOn();
	Beat(Away, Start + 3 * Hour, 12);
	AfterLoad(Away, Rules(), Start + 3 * Hour);
	EXPECT_TRUE(Away.Online == 0 && Away.LeftAt == Start + 3 * Hour && Away.LeftDay == 12, "left at the last heartbeat");
}

SIM_TEST("away: time the server was down is nobody's time away")
{
	// Everybody left, a search was signed an hour later, and two hours after that the server went down for two days.
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	Sign(File);
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Start + Hour) == EServe::Wait, "it waits");
	EXPECT_TRUE(TakePoliceHours(Away, Rules(), Start + 3 * Hour) == 3, "three hours ran before it went down");
	Beat(Away, Start + 3 * Hour, 10);
	const FSec Up = Start + 3 * Hour + 2 * Day;
	AfterLoad(Away, Rules(), Up);
	EXPECT_TRUE(Away.LeftAt == Start + 2 * Day, "the absence is three hours old, as when it went down");
	EXPECT_TRUE(TakePoliceHours(Away, Rules(), Up) == 0 && TakeBusinessHours(Away, Rules(), Up + 59 * Minute) == 3, "no hour ran in the dark");
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Up + 21 * Hour) == EServe::Wait, "23 hours of its day to log in have gone by, not 71");
	EXPECT_TRUE(Step(Away, Rules(), "p1", false, File, Up + 22 * Hour) == EServe::Paper, "24 hours the server was up for");

	// Somebody on when it died left then, and has the usual quarter of an hour from when it's back.
	FAway On = OneOn();
	Beat(On, Start + Hour, 10);
	AfterLoad(On, Rules(), Start + Hour + 2 * Day);
	EXPECT_TRUE(On.Online == 0 && CountsOnline(On, Rules(), Start + Hour + 2 * Day + 14 * Minute), "still counted as on");
	EXPECT_TRUE(!CountsOnline(On, Rules(), Start + Hour + 2 * Day + 15 * Minute), "and away after it");
}

SIM_TEST("away: before you go shows only what you know")
{
	FHouse House;
	const FBeforeYouGo Look = BeforeYouGo(House.Has(), true);
	EXPECT_TRUE(Look.CashInSight == 90'000 && Look.BagsInSight == 6 && Look.bGrowInSight, "at risk");
	EXPECT_TRUE(Look.CashHidden == 200'000 && Look.BagsHidden == 4 && Look.Banked == 100'000, "safe");
}

SIM_TEST("away: the detective still gets an arrest warrant after a paper raid")
{
	FAway Away = AllGone(Start);
	CaseSim::FCase File = Case();
	CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::SmellComplaint, 1.f, Home, CaseSim::EBasis::Report, 0);
	CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::NeighborTip, 1.f, Home, CaseSim::EBasis::Report, 0);
	CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
	CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);

	FHouse House;
	bool bRaided = false;
	bool bArrestAsked = false;
	for (int Hours = 1; Hours <= 40 * 24 && !bArrestAsked; ++Hours)
	{
		CaseSim::AdvanceGameHour(File, CaseRules());
		const EServe How = Step(Away, Rules(), "p1", false, File, Start + Hours * Hour);
		EXPECT_TRUE(How != EServe::Live, "nobody home, so nothing is played");
		if (How == EServe::Paper)
		{
			bRaided = House.Serve(Away, File, How, Start + Hours * Hour).bServed;
		}
		bArrestAsked = File.Warrant.bActive && File.Warrant.Type == CaseSim::EWarrant::Arrest;
	}
	EXPECT_TRUE(bRaided, "the search happened on paper");
	EXPECT_TRUE(bArrestAsked, "and then an arrest warrant, to wait for them");
}
