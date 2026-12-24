// Automated tests for running a front business: customers, machines, the way it's kept, the
// Sunday page, the soap and the investigator's visit. They read the real data tables, so they
// also check that the laundromat plays the way docs/design/fronts.md wants: dropping by is worth it
// and clocking in isn't, writing in what the week can hide never brings a letter, a truthful
// answer never makes anything worse, and a slow week never costs you the shop.
// Run them with: bash Tools/test-sim.sh

#include "FrontRun.h"
#include "SaveCoverage.h"
#include "TestFramework.h"

#include "Fronts/FrontModel.h"
#include "Saving/FrontSaveSections.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace FrontSim;
using SimTest::EWrites;
using SimTest::FFrontRun;
using SimTest::FOwner;
using SimTest::FWeekLog;
using SimTest::Num;

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	constexpr FCents Usd(std::int64_t Dollars) { return Dollars * 100; }
	int Row(const std::vector<std::string>& Names, const char* Name) { return SimTest::FFrontDataLoad::Row(Names, Name); }
	const SimTest::FFrontDataLoad& Tables() { return SimTest::FrontTables(); }
	const FKind& Laundromat() { return Tables().Data.Kinds[static_cast<std::size_t>(SimTest::FrontMoneyTables().FrontType("Laundromat"))]; }
	const LaunderingSim::FFrontType& LaundromatType() { return SimTest::FrontMoneyTables().Setup.FrontTypes[static_cast<std::size_t>(SimTest::FrontMoneyTables().FrontType("Laundromat"))]; }

	// Everything the model and the books remember, to compare two of them.
	std::string Told(const FFrontRun& Run)
	{
		std::string Text;
		const auto Add = [&Text](auto Value) { Text += std::to_string(Value) + " "; };
		Add(Run.Fronts.Minute);
		Add(Run.Fronts.RandomState);
		Add(Run.Fronts.PlayerRandomState);
		for (const FShop& Shop : Run.Fronts.Shops)
		{
			for (const std::int64_t Value : { std::int64_t(Shop.Front), std::int64_t(Shop.Upgrades), std::int64_t(Shop.Served), std::int64_t(Shop.TurnedAway), std::int64_t(Shop.DaysSeen),
				std::int64_t(Shop.WorkingSum), std::int64_t(Shop.GivenAway), std::int64_t(Shop.bPageWritten), std::int64_t(Shop.bPageFits), Shop.WrittenIn, std::int64_t(Shop.News), std::int64_t(Shop.NextNews),
				std::int64_t(Shop.bHeardNext), std::int64_t(Shop.Ordered), std::int64_t(Shop.OnTruck), std::int64_t(Shop.Pile), std::int64_t(Shop.OnTable), std::int64_t(Shop.MoppedOn),
				std::int64_t(Shop.LintedOn), std::int64_t(Shop.FoldedOn), std::int64_t(Shop.FindsSeen), std::int64_t(Shop.FindsHeld), std::int64_t(Shop.WeeksClosed),
				std::int64_t(Shop.LastClosedOn), std::int64_t(Shop.LastWeek.Words), std::int64_t(Shop.LastWeek.News), std::int64_t(Shop.LastWeek.TurnedAway), Shop.WaitingCents,
				std::int64_t(Shop.Visit.Step), std::int64_t(Shop.Visit.LetterDay), std::int64_t(Shop.Visit.Day), std::int64_t(Shop.LastVisitOn), std::int64_t(Shop.InOrder) })
			{
				Add(Value);
			}
			for (const double Value : { double(Shop.WordPercent), double(Shop.Care), Shop.CareSum, double(Shop.LastWeek.FullPercent), double(Shop.WaitingSize) })
			{
				Add(Value);
			}
			for (const int Machines : Shop.InUse)
			{
				Add(Machines);
			}
			for (const FBroken& Broken : Shop.Broken)
			{
				Add(Broken.Machine * 1000 + Broken.Fault * 10 + Broken.bOld);
				Add(Broken.FixedOn);
			}
			for (const FAsked& Asked : Shop.Visit.Asked)
			{
				Add(Asked.Question * 10 + static_cast<int>(Asked.Answer));
			}
		}
		Add(Run.Money.Bank);
		for (const LaunderingSim::FFront& Front : Run.Money.Fronts)
		{
			for (const std::int64_t Value : { Front.ThisWeek.RealSales, Front.ThisWeek.ExtraSupplies, Front.LastWeek.RealSales, Front.LastWeek.Believable, Front.LastWeek.Reported,
				Front.LastWeek.PaidToOwner, Front.LastWeek.PaidToSeller, Front.SellerOwed, std::int64_t(Front.WorkingMachines), Front.Debt })
			{
				Add(Value);
			}
		}
		Add(Run.Signals.size());
		Add(Run.Events.size());
		return Text;
	}

	// A shop in its third week, after the first visit, kept well.
	FFrontRun Settled(std::uint64_t Seed = 5)
	{
		FFrontRun Run(Seed);
		SimTest::PlayWeeks(Run, FOwner{ { 2, 4, 6 }, EWrites::Nothing, 0 }, 3);
		return Run;
	}

	// Writes this much over what the week can hide, whatever the soap says, and closes the books.
	void WriteTooMuch(FFrontRun& Run, FCents Over)
	{
		const int Sunday = LaunderingSim::DayOf(Run.Money.NextBooksMinute);
		Run.GoTo(Sunday, 22);
		const FCents Soap = Usd(2000);
		Run.Money.Bank += Soap;
		LaunderingSim::BuySupplies(Run.Money, Run.Setup, Run.Front, Soap);
		const FPage Page = PageOf(Run.Fronts, Run.World(), Run.Front, true);
		const EResult Wrote = WritePage(Run.Fronts, Run.World(), Run.Front, Page.Line + Over, 0);
		EXPECT_TRUE(Wrote == EResult::Done, "the page should take it, with soap to spare");
		Run.GoTo(Sunday + 1, 0);
	}

	struct FAverage
	{
		double Full = 0.0, Clean = 0.0, Washed = 0.0, Owed = 0.0, Pile = 0.0, Bad = 0.0, Signals = 0.0, Worst = 1e9;
	};

	FAverage Average(const FOwner& Owner, int Runs = 60, int Weeks = 12)
	{
		FAverage Out;
		for (int Number = 0; Number < Runs; ++Number)
		{
			FFrontRun Run(static_cast<std::uint64_t>(Number) * 7919 + 17);
			const std::vector<FWeekLog> Log = SimTest::PlayWeeks(Run, Owner, Weeks);
			double Total = 0.0;
			for (std::size_t Week = 0; Week < Log.size(); ++Week)
			{
				Total += Log[Week].Clean;
				Out.Worst = std::min(Out.Worst, Total);
				Out.Bad += Log[Week].bLetter ? 1.0 / Runs : 0.0;
				Out.Washed += Log[Week].Washed / Runs / Weeks;
				Out.Full += Week + 2 >= Log.size() ? Log[Week].Full / Runs / 2 : 0.0;
				Out.Clean += Week + 4 >= Log.size() ? Log[Week].Clean / Runs / 4 : 0.0;
			}
			Out.Owed += Log.back().Owed / Runs;
			Out.Pile += static_cast<double>(Log.back().Pile) / Runs;
			Out.Signals += static_cast<double>(Run.Letters()) / Runs;
		}
		return Out;
	}

	bool IsNear(double Value, double Wanted, double Within) { return std::abs(Value - Wanted) <= Within; }
}

SIM_TEST("fronts: the tables load, and no demo preset has a front to run")
{
	for (const std::string& Problem : SimTest::FrontMoneyTables().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	for (const std::string& Problem : Tables().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Laundromat().bActive, "the laundromat should be there to run in stage 3");
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FFrontDataLoad Load = SimTest::LoadFrontDataForPreset(Root() + "/Data", Preset, SimTest::FrontMoneyTables());
		EXPECT_TRUE(Load.Problems.empty() && Load.RulesRow == "None" && !Load.Data.bEnabled, std::string(Preset) + " should have no front to run");
	}
	const SimTest::FFrontDataLoad Whole = SimTest::LoadFrontDataForPreset(Root() + "/Data", "FullGame", SimTest::FrontMoneyTables());
	EXPECT_TRUE(Whole.Problems.empty() && Whole.Data.bEnabled, "the whole game should have one");
	EXPECT_TRUE(!Tables().Data.Questions[static_cast<std::size_t>(Row(Tables().QuestionNames, "Hours_Late"))].bActive, "a question about late nights waits for Update 2");
}

SIM_TEST("fronts: switched off, nothing happens except the books")
{
	FFrontRun Off, Plain;
	Off.Data = FData{};
	Off.Fronts = NewFronts(Off.Data, 1, 420);
	const FWorld World = Off.World();
	int Number = 7;
	FCents Cents = 7;
	EWords Words;
	EAnswered Answered;
	EXPECT_TRUE(Off.Buy() == EResult::Off && Off.Front == -1, "there should be nothing to buy");
	LaunderingSim::BuyFront(Off.Money, Off.Setup, SimTest::FrontMoneyTables().FrontType("Laundromat"), Off.Front);
	LaunderingSim::BuyFront(Plain.Money, Plain.Setup, SimTest::FrontMoneyTables().FrontType("Laundromat"), Plain.Front);
	EXPECT_TRUE(SayHello(Off.Fronts, World, 0, Words) == EResult::Off && Mop(Off.Fronts, World, 0) == EResult::Off && ClearLint(Off.Fronts, World, 0, true, Number) == EResult::Off
		&& Fold(Off.Fronts, World, 0, 0, true, Number) == EResult::Off && FixMachine(Off.Fronts, World, 0, 0, true, Cents, Number, Off.Events) == EResult::Off
		&& CallRepairman(Off.Fronts, World, 0, 0, Cents) == EResult::Off && FillTable(Off.Fronts, World, 0) == EResult::Off && ReturnFind(Off.Fronts, World, 0, 0, Off.Events) == EResult::Off
		&& KeepFind(Off.Fronts, World, 0, 0, Cents) == EResult::Off && BuyUpgrade(Off.Fronts, World, 0, 0) == EResult::Off && WritePage(Off.Fronts, World, 0, 0, 0) == EResult::Off
		&& PaySeller(Off.Fronts, World, 0, 100, Cents, Off.Events) == EResult::Off && Answer(Off.Fronts, World, 0, EReply::Truth, Answered, Off.Signals, Off.Events) == EResult::Off,
		"every call should say it's off");
	EXPECT_TRUE(!PageOf(Off.Fronts, World, 0, true).bCanWrite && RoomOf(Off.Fronts, World, 0).Machines == 0 && !IsIn(Off.Fronts, World, 0, 0), "there should be nothing to look at");
	Off.GoTo(30, 0);
	LaunderingSim::AdvanceTo(Plain.Money, Plain.Setup, LaunderingSim::StartOfDay(30), Plain.Signals, Plain.MoneyEvents);
	EXPECT_TRUE(Off.Money.Bank == Plain.Money.Bank && Off.MoneyEvents.size() == Plain.MoneyEvents.size() && Off.Signals.size() == Plain.Signals.size() && !Off.MoneyEvents.empty(),
		"the books should run as they always did");
	EXPECT_TRUE(Off.Fronts.Minute == 0 && Off.Fronts.Shops.empty() && Off.Events.empty(), "and the shop should remember nothing");
}

SIM_TEST("fronts: a front bought the old way keeps working beside a shop")
{
	FFrontRun Run(3, 40'000);
	EXPECT_TRUE(Run.Buy() == EResult::Done, "the shop should be yours");
	int Old = -1;
	LaunderingSim::BuyFront(Run.Money, Run.Setup, SimTest::FrontMoneyTables().FrontType("Laundromat"), Old);
	Run.GoTo(7, 12);
	LaunderingSim::BuySupplies(Run.Money, Run.Setup, Old, Usd(700));
	LaunderingSim::PutCashThroughTill(Run.Money, Run.Setup, Old, Usd(2500));
	Run.GoTo(8, 0);
	EXPECT_TRUE(Run.Letters() == 1 && Run.Signals.front().LinkId == Old, "its bad page should go straight to the case file, as before");
	EXPECT_TRUE(!(Run.Shop().WaitingSize > 0.f), "and never wait for the shop's visit");
	EXPECT_TRUE(Mop(Run.Fronts, Run.World(), Old) == EResult::NoSuchShop, "it has no shop to mop");
}

SIM_TEST("fronts: you pay Lorna a little now and the rest out of the takings")
{
	FFrontRun Poor(1, 499);
	EXPECT_TRUE(Poor.Buy() == EResult::NotEnoughMoney && Poor.Fronts.Shops.empty() && Poor.Money.Bank == Usd(499), "$499 doesn't buy it");
	FFrontRun Run(1, 500);
	EXPECT_TRUE(Run.Buy() == EResult::Done && Run.Money.Bank == Usd(500) - LaundromatType().DownPayment, "the down payment should be all of it today");
	EXPECT_TRUE(Run.Books().SellerOwed == LaundromatType().Price - LaundromatType().DownPayment, "and the rest is owed");
	EXPECT_TRUE(static_cast<int>(Run.Shop().Broken.size()) == Laundromat().BrokenAtStart, "some machines should be dead");
	const FRoom Room = RoomOf(Run.Fronts, Run.World(), Run.Front);
	EXPECT_TRUE(Room.Working == Room.Machines - Laundromat().BrokenAtStart && Room.bOpen && Room.People == 0, "the rest should run, in an open and empty shop");
	SimTest::PlayWeeks(Run, FOwner{ { 2, 4, 6 }, EWrites::Nothing, 0 }, 6);
	const LaunderingSim::FBooks& Page = Run.Books().LastWeek;
	EXPECT_TRUE(Page.PaidToSeller > 0 && std::abs(Page.PaidToSeller - Page.PaidToOwner) <= 1, "half of what the week leaves should be hers");

	FCents Paid = 0;
	const FCents Owed = Run.Books().SellerOwed;
	Run.Money.Bank = Usd(20'000);
	EXPECT_TRUE(PaySeller(Run.Fronts, Run.World(), Run.Front, Usd(15'000), Paid, Run.Events) == EResult::Done && Paid == Owed && Run.Books().SellerOwed == 0, "you can pay the rest early, and never more");
	EXPECT_TRUE(Run.Money.Bank == Usd(20'000) - Owed && Run.Count(EEvent::SellerPaidOff) == 1, "then she hands you her keys");
	Run.GoTo(LaunderingSim::DayOf(Run.Fronts.Minute) + 7, 0);
	EXPECT_TRUE(Run.Books().LastWeek.PaidToSeller == 0 && Run.Count(EEvent::SellerPaidOff) == 1, "after that every week is yours");
}

SIM_TEST("fronts: customers come by the hour, and what they pay is what the books say")
{
	FFrontRun Run(11);
	Run.Buy();
	std::vector<int> ByDay(7, 0);
	int Night = 0;
	Run.GoTo(1, 23);
	for (int Week = 0; Week < 20; ++Week)
	{
		for (int Day = 1; Day <= 7; ++Day)
		{
			for (int Hour = 0; Hour < 24; ++Hour)
			{
				const int Before = Run.Shop().Served + Run.Shop().TurnedAway;
				const FCents Sold = Run.Books().ThisWeek.RealSales;
				Run.GoTo(1 + Week * 7 + Day, Hour);
				const int Came = std::max(0, Run.Shop().Served + Run.Shop().TurnedAway - Before);
				const int Weekday = static_cast<int>(LaunderingSim::WeekdayOf(Run.Setup.Rules, 1 + Week * 7 + Day));
				ByDay[static_cast<std::size_t>(Weekday)] += Came;
				Night += Hour < 7 || Hour >= 21 ? Came : 0;
				const FRoom Room = RoomOf(Run.Fronts, Run.World(), Run.Front);
				if (Room.Working - Room.Free > Room.Working || Room.Free < 0 || (Run.Books().ThisWeek.RealSales < Sold && Hour != 23))
				{
					EXPECT_TRUE(false, "more machines are in use than there are, or sales went away");
				}
			}
			EXPECT_TRUE(Run.Books().ThisWeek.RealSales == Laundromat().SpendPerVisit * Run.Shop().Served, "every sale should be a customer");
		}
	}
	EXPECT_TRUE(Night == 0, "nobody should come while the door is shut");
	EXPECT_TRUE(ByDay[6] > ByDay[1] * 3 / 2, "a Sunday should be much busier than a Tuesday: " + std::to_string(ByDay[6]) + " to " + std::to_string(ByDay[1]));
}

SIM_TEST("fronts: one long step plays the same as an hour at a time")
{
	FFrontRun Long(21), Short(21), Odd(21);
	for (FFrontRun* Run : { &Long, &Short, &Odd })
	{
		Run->Buy();
	}
	Long.GoTo(60, 0);
	for (LaunderingSim::FMinute Minute = 420; Minute <= LaunderingSim::StartOfDay(60); Minute += 60)
	{
		Short.AdvanceTo(Minute);
	}
	for (LaunderingSim::FMinute Minute = 420; Minute < LaunderingSim::StartOfDay(60); Minute += 37)
	{
		Odd.AdvanceTo(Minute);
	}
	Odd.GoTo(60, 0);
	EXPECT_TRUE(Told(Long) == Told(Short), "an hour at a time should end in the same place");
	EXPECT_TRUE(Told(Long) == Told(Odd), "and so should any other step");
	const std::string Before = Told(Long);
	Long.GoTo(30, 0);
	EXPECT_TRUE(Told(Long) == Before, "the clock never runs back");
}

SIM_TEST("fronts: a machine you fix counts, and takes something off the price if it was dead when you came")
{
	FFrontRun Run(2);
	Run.Buy();
	const FCents Owed = Run.Books().SellerOwed;
	const int Broken = static_cast<int>(Run.Shop().Broken.size());
	FCents Cost = 0;
	int Found = -1;
	const int Machine = Run.Shop().Broken.front().Machine;
	const int Fault = Run.Shop().Broken.front().Fault;
	EXPECT_TRUE(FixMachine(Run.Fronts, Run.World(), Run.Front, Machine, false, Cost, Found, Run.Events) == EResult::Done, "it should run");
	EXPECT_TRUE(Cost == Run.Data.Faults[static_cast<std::size_t>(Fault)].Part, "for the price of the part");
	EXPECT_TRUE(static_cast<int>(Run.Shop().Broken.size()) == Broken - 1 && Run.Books().SellerOwed == Owed - Laundromat().OffPerOldMachine, "and Lorna takes something off");
	EXPECT_TRUE(FixMachine(Run.Fronts, Run.World(), Run.Front, Machine, false, Cost, Found, Run.Events) == EResult::NothingToDo && Cost == 0, "once");
	EXPECT_TRUE(FixMachine(Run.Fronts, Run.World(), Run.Front, -5, false, Cost, Found, Run.Events) == EResult::NothingToDo, "there is no such machine");
	EXPECT_TRUE(Run.Count(EEvent::MachineFixed) == 1 && Run.Last(EEvent::MachineFixed)->bByYou, "it's your work");

	// Dead machines hold the week back in the books, and running ones don't.
	Run.GoTo(8, 1);
	const FCents Held = Run.Books().LastWeek.Capacity;
	while (!Run.Shop().Broken.empty())
	{
		FixMachine(Run.Fronts, Run.World(), Run.Front, Run.Shop().Broken.back().Machine, false, Cost, Found, Run.Events);
	}
	Run.Data.Kinds[static_cast<std::size_t>(Run.Books().Type)].NewFaultsPerWeek = 0.f;
	Run.GoTo(22, 0);
	EXPECT_TRUE(Run.Books().LastWeek.Capacity > Held && Run.Books().LastWeek.Capacity == LaundromatType().TypicalWeeklySales, "with everything running, a visitor can count a full shop");
}

SIM_TEST("fronts: a new fault gets fixed without you, and an old one waits for you or the repairman")
{
	FFrontRun Run(4);
	Run.Data.Kinds[static_cast<std::size_t>(SimTest::FrontMoneyTables().FrontType("Laundromat"))].NewFaultsPerWeek = 7.f; // one every night
	Run.Buy();
	Run.GoTo(2, 0);
	EXPECT_TRUE(Run.Count(EEvent::MachineBroke) == 1, "something should break");
	const int Machine = Run.Last(EEvent::MachineBroke)->Index;
	const auto IsBroken = [&Run](int Which) { return std::any_of(Run.Shop().Broken.begin(), Run.Shop().Broken.end(), [Which](const FBroken& Each) { return Each.Machine == Which; }); };
	Run.GoTo(1 + Laundromat().AttendantFixDays, 23);
	EXPECT_TRUE(IsBroken(Machine), "Lorna needs a few days");
	Run.GoTo(2 + Laundromat().AttendantFixDays, 0);
	const FEvent* const Fixed = Run.Last(EEvent::MachineFixed);
	EXPECT_TRUE(Fixed && Fixed->Index == Machine && !Fixed->bByYou, "and then it runs");
	Run.GoTo(40, 0);
	EXPECT_TRUE(std::count_if(Run.Shop().Broken.begin(), Run.Shop().Broken.end(), [](const FBroken& Each) { return Each.bOld; }) == Laundromat().BrokenAtStart, "nobody fixes the old ones");

	const FBroken Old = Run.Shop().Broken.front();
	const FFaultRow& Fault = Run.Data.Faults[static_cast<std::size_t>(Old.Fault)];
	const FCents Owed = Run.Books().SellerOwed;
	FCents Cost = 0;
	EXPECT_TRUE(CallRepairman(Run.Fronts, Run.World(), Run.Front, Old.Machine, Cost) == EResult::Done && Cost == Fault.Repairman, "the repairman comes for money");
	EXPECT_TRUE(CallRepairman(Run.Fronts, Run.World(), Run.Front, Old.Machine, Cost) == EResult::NothingToDo && Cost == 0, "calling twice costs nothing more");
	Run.GoTo(40 + Fault.RepairmanDays, 0);
	EXPECT_TRUE(!IsBroken(Old.Machine) || !Run.Shop().Broken.front().bOld, "then it runs again");
	EXPECT_TRUE(Run.Books().SellerOwed <= Owed - Laundromat().OffPerOldMachine, "and it still comes off the price");
}

SIM_TEST("fronts: looking after it brings people, and it wears off")
{
	FFrontRun Run(6);
	Run.Buy();
	int Found = -1;
	const float Hers = Laundromat().AttendantCare;
	EXPECT_TRUE(Mop(Run.Fronts, Run.World(), Run.Front) == EResult::Done && Run.Shop().Care > Hers, "a mop helps");
	const float Mopped = Run.Shop().Care;
	EXPECT_TRUE(Mop(Run.Fronts, Run.World(), Run.Front) == EResult::NothingToDo && !(Run.Shop().Care > Mopped), "a clean floor can't get cleaner");
	EXPECT_TRUE(ClearLint(Run.Fronts, Run.World(), Run.Front, false, Found) == EResult::Done && Run.Shop().Care > Mopped, "and the lint is a job of its own");
	Run.GoTo(2, 0);
	EXPECT_TRUE(Run.Shop().Care > Hers && Mop(Run.Fronts, Run.World(), Run.Front) == EResult::Done, "tomorrow there's more to do");
	Run.GoTo(12, 0);
	EXPECT_TRUE(!(Run.Shop().Care > Hers) && !(Run.Shop().Care < Hers), "left alone, it's as Lorna keeps it, and no worse");

	const FAverage Never = Average(FOwner{ {}, EWrites::Nothing, 0 }), Often = Average(FOwner{ { 2, 4, 6 }, EWrites::Nothing, 0 });
	EXPECT_TRUE(Often.Full > Never.Full + 15.0, "a shop you look after should fill up: " + Num(Often.Full) + "% to " + Num(Never.Full) + "%");
}

SIM_TEST("fronts: a full shop sends people away, and they tell others")
{
	FFrontRun Run(8);
	Run.Buy();
	Run.Shop().WordPercent = 100.f;
	while (Run.Shop().Broken.size() < 34)
	{
		// Nearly everything is dead.
		int Machine = 0;
		while (std::any_of(Run.Shop().Broken.begin(), Run.Shop().Broken.end(), [Machine](const FBroken& Each) { return Each.Machine == Machine; }))
		{
			++Machine;
		}
		Run.Shop().Broken.push_back(FBroken{ Machine, 0, true, 0 });
	}
	Run.GoTo(7, 22);
	EXPECT_TRUE(Run.Shop().TurnedAway > Run.Shop().Served && Run.Count(EEvent::CustomerLeft) > 10, "most should find nothing free");
	Run.GoTo(8, 0);
	EXPECT_TRUE(Run.Shop().WordPercent < 90.f && Run.Shop().LastWeek.TurnedAway > 0, "and the shop's name should suffer");
}

SIM_TEST("fronts: the page is for Sunday, once, and never without soap")
{
	FFrontRun Run(9);
	Run.Buy();
	const auto Write = [&Run](FCents Cash, int Boxes) { return WritePage(Run.Fronts, Run.World(), Run.Front, Cash, Boxes); };
	EXPECT_TRUE(Write(0, 1) == EResult::NotNow, "not on a Monday");
	Run.GoTo(7, 6);
	EXPECT_TRUE(Write(0, 1) == EResult::NotNow && !PageOf(Run.Fronts, Run.World(), Run.Front, true).bCanWrite, "not before the shop opens");
	Run.GoTo(7, 12);
	const FPage Page = PageOf(Run.Fronts, Run.World(), Run.Front, false);
	EXPECT_TRUE(Page.bCanWrite && Page.InTheBoxes == Run.Books().ThisWeek.RealSales && Page.SoapFor == 0 && Page.Line == -1, "the first page has no soap to hide behind, and no line you can see");
	EXPECT_TRUE(Write(Usd(1), 1) == EResult::NoSoap, "no soap, no lie");
	EXPECT_TRUE(Write(-1, 1) == EResult::BadAmount && Write(0, -1) == EResult::BadAmount && Write(0, Page.MostBoxes + 1) == EResult::BadAmount, "and no nonsense");
	EXPECT_TRUE(Write(0, 4) == EResult::Done, "a page with an order for next week");
	EXPECT_TRUE(Write(0, 4) == EResult::NotNow, "once");
	Run.GoTo(8, 6);
	EXPECT_TRUE(Run.Shop().OnTruck == 4 && Run.Shop().Pile == 0 && Run.Count(EEvent::PageClosed) == 1, "it closes at night, and the truck is on its way");
	const FCents Bank = Run.Money.Bank;
	Run.GoTo(8, 7);
	EXPECT_TRUE(Run.Shop().Pile == 4 && Run.Money.Bank == Bank - 4 * Laundromat().BoxPrice && Run.Last(EEvent::SoapCame)->Count == 4, "Monday morning it comes, out of the bank");
	Run.GoTo(14, 22);
	const FPage Second = PageOf(Run.Fronts, Run.World(), Run.Front, true);
	EXPECT_TRUE(Second.SoapFor == 4 * Second.BoxWashes && Second.Line > 0 && Second.Line <= Second.SoapFor, "now the soap washes something");
	EXPECT_TRUE(Write(Second.SoapFor + 100, 0) == EResult::NoSoap && Write(Second.Line, 0) == EResult::Done, "up to what it could have");
	Run.GoTo(15, 8);
	EXPECT_TRUE(Run.Books().LastWeek.CashThroughTill == Second.Line && Run.Letters() == 0 && !(Run.Shop().WaitingSize > 0.f), "and up to the line, nobody asks");
	EXPECT_TRUE(Run.Count(EEvent::WeekClean) == 2 && Run.Count(EEvent::SoapCame) == 1, "two clean weeks, and no truck without an order");
}

SIM_TEST("fronts: the truck leaves what the bank can pay for")
{
	FFrontRun Run(9);
	Run.Buy();
	Run.GoTo(7, 12);
	WritePage(Run.Fronts, Run.World(), Run.Front, 0, 10);
	Run.GoTo(8, 0);
	Run.Money.Bank = 3 * Laundromat().BoxPrice + 50;
	Run.GoTo(8, 7);
	EXPECT_TRUE(Run.Shop().Pile == 3 && Run.Money.Bank == 50 && Run.Last(EEvent::SoapCame)->Count == 3 && Run.Shop().OnTruck == 0, "three boxes, and the rest goes back");
	Run.GoTo(14, 12);
	WritePage(Run.Fronts, Run.World(), Run.Front, 0, 10);
	Run.GoTo(15, 0);
	Run.Money.Bank = -Usd(20);
	Run.GoTo(15, 7);
	EXPECT_TRUE(Run.Shop().Pile == 3 && Run.Money.Bank == -Usd(20) && Run.Last(EEvent::SoapCame)->Count == 0, "with nothing in the bank, nothing");
}

SIM_TEST("fronts: Lorna's words say how close the page was")
{
	const auto After = [](FCents OfLine, bool bWrite) // in percent of what the week could hide
	{
		FFrontRun Run = Settled(31);
		const int Sunday = LaunderingSim::DayOf(Run.Money.NextBooksMinute);
		Run.GoTo(Sunday, 22);
		Run.Money.Bank += Usd(1000);
		LaunderingSim::BuySupplies(Run.Money, Run.Setup, Run.Front, Usd(1000));
		const FCents Line = PageOf(Run.Fronts, Run.World(), Run.Front, true).Line;
		if (bWrite)
		{
			EXPECT_TRUE(WritePage(Run.Fronts, Run.World(), Run.Front, Line * OfLine / 100, 0) == EResult::Done, "the page should take " + std::to_string(OfLine) + "%");
		}
		Run.GoTo(Sunday + 1, 8);
		EWords Words;
		SayHello(Run.Fronts, Run.World(), Run.Front, Words);
		return Words;
	};
	const EWords Honest = After(0, true);
	EXPECT_TRUE(Honest == EWords::HonestQuiet || Honest == EWords::HonestBusy, "an honest week has words of its own");
	EXPECT_TRUE(After(30, true) == EWords::Under && After(80, true) == EWords::Edge && After(140, true) == EWords::Over && After(250, true) == EWords::FarOver, "then easy, unsure, unhappy, and silent");
	EXPECT_TRUE(After(0, false) == EWords::NoPage, "and she says so when you weren't in");
	FFrontRun New(1);
	New.Buy();
	EWords Words = EWords::Over;
	EXPECT_TRUE(SayHello(New.Fronts, New.World(), New.Front, Words) == EResult::Done && Words == EWords::None, "before the first week there's nothing to say");
}

SIM_TEST("fronts: soap nobody used piles up until people take it for free")
{
	FFrontRun Run(12);
	Run.Buy();
	EXPECT_TRUE(FillTable(Run.Fronts, Run.World(), Run.Front) == EResult::NothingToDo, "there's nothing to put out yet");
	Run.Shop().Pile = 6;
	EXPECT_TRUE(FillTable(Run.Fronts, Run.World(), Run.Front) == EResult::Done && Run.Shop().OnTable == Laundromat().TableBoxes && Run.Shop().Pile == 6 - Laundromat().TableBoxes, "the table takes so many");
	EXPECT_TRUE(FillTable(Run.Fronts, Run.World(), Run.Front) == EResult::NothingToDo, "and no more");
	Run.GoTo(3, 0);
	EXPECT_TRUE(Run.Shop().OnTable == Laundromat().TableBoxes - 2 * Laundromat().TableTakenPerDay && Run.Shop().GivenAway == 2 * Laundromat().TableTakenPerDay, "a day takes its share");
	Run.GoTo(7, 22);
	EXPECT_TRUE(Run.Shop().OnTable == 0 && Run.Shop().GivenAway == Laundromat().TableBoxes, "until it's gone");
}

SIM_TEST("fronts: a page that doesn't add up waits for Mr. Ledbetter, and the letter always comes first")
{
	FFrontRun Run = Settled();
	const FVisitRules& Rules = Run.Data.Visit;
	EXPECT_TRUE(Run.Count(EEvent::VisitAnswered) == 1 && Run.Count(EEvent::AuditPassed) == 1 && Run.Letters() == 0, "the first visit should be routine, and find nothing");
	EXPECT_TRUE(!Run.Last(EEvent::LetterSent)->bAudit, "its letter says so");
	const int Last = Run.Shop().LastVisitOn;
	WriteTooMuch(Run, Usd(800));
	const int Closed = Run.Shop().LastClosedOn;
	EXPECT_TRUE(Run.Letters() == 0 && Run.Shop().WaitingSize > 0.f, "the case file shouldn't hear about it yet");
	EXPECT_TRUE(Run.Shop().LastWeek.Words == EWords::Over || Run.Shop().LastWeek.Words == EWords::FarOver, "Lorna knows");
	const int Day = Run.Shop().Visit.Day;
	EXPECT_TRUE(Day >= Closed + Rules.LetterAfterDays + Rules.VisitAfterLetterDays && Day >= Last + 7 * Rules.LeastWeeksBetween, "he needs his days, and never comes twice in two weeks");
	Run.GoTo(Day - Rules.VisitAfterLetterDays, 6);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Planned, "the letter comes with the morning mail");
	Run.GoTo(Day - Rules.VisitAfterLetterDays, 7);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Lettered && Run.Last(EEvent::LetterSent)->bAudit && Run.Last(EEvent::LetterSent)->Day == Day, "and says which day, and why");
	Run.GoTo(Day, Rules.VisitHour - 1);
	EXPECT_TRUE(QuestionNow(Run.Fronts, Run.Front) == -1, "he's never early");
	const float Waiting = Run.Shop().WaitingSize;
	Run.GoTo(Day, Rules.VisitHour);
	EXPECT_TRUE(QuestionNow(Run.Fronts, Run.Front) >= 0 && Run.Last(EEvent::VisitStarted)->bAudit, "he asks");
	Run.GoTo(Day, Rules.VisitHour + Laundromat().HoursPerVisit);
	EXPECT_TRUE(QuestionNow(Run.Fronts, Run.Front) == -1 && Run.Letters() == 1, "his wash is done, and it goes on");
	const float Sent = Run.Signals.back().Size;
	EXPECT_TRUE(Sent <= Waiting && Sent > 0.f && Run.Signals.back().LinkId == Run.Front && Run.Signals.back().Link == LaunderingSim::ELink::Front, "silence never makes it worse");
	EXPECT_TRUE(!(Run.Shop().WaitingSize > 0.f) && Run.Last(EEvent::VisitAnswered)->bAudit && Run.Count(EEvent::AuditPassed) == 1, "and then it's off the desk");
}

SIM_TEST("fronts: a good answer makes it smaller, a lie the room gives away makes it bigger, and the truth never hurts")
{
	int Helped = 0, Caught = 0;
	for (std::uint64_t Seed = 1; Seed <= 25; ++Seed)
	{
		FFrontRun Ready = Settled(Seed);
		WriteTooMuch(Ready, Usd(800));
		Ready.GoTo(Ready.Shop().Visit.Day, Ready.Data.Visit.VisitHour);
		const float Waiting = Ready.Shop().WaitingSize;
		for (const EReply Reply : { EReply::Truth, EReply::Story, EReply::Silence })
		{
			FFrontRun Run = Ready;
			int Good = 0, Bad = 0, Asked = 0;
			while (QuestionNow(Run.Fronts, Run.Front) >= 0 && Asked < 10)
			{
				EAnswered Answered;
				Answer(Run.Fronts, Run.World(), Run.Front, Reply, Answered, Run.Signals, Run.Events);
				Good += Answered == EAnswered::Helped ? 1 : 0;
				Bad += Answered == EAnswered::Caught ? 1 : 0;
				++Asked;
			}
			EXPECT_TRUE(Asked == Run.Data.Visit.QuestionsToYou && Run.Letters() == 1, "two questions, and then he goes");
			EXPECT_TRUE(Bad == 0 || Reply == EReply::Story, "only a story can give you away");
			EXPECT_TRUE(Good == 0 || Reply != EReply::Silence, "saying nothing helps nobody");
			const int All = Run.Last(EEvent::VisitAnswered)->Count; // Lorna's too
			const double Wanted = static_cast<double>(Waiting) * (1.0 - All * static_cast<double>(Run.Data.Visit.GoodAnswerShare) + Bad * static_cast<double>(Run.Data.Visit.CaughtLieShare));
			EXPECT_TRUE(IsNear(static_cast<double>(Run.Signals.back().Size), Wanted, 1e-4), "each answer should count for its share");
			Helped += Good;
			Caught += Bad;
			EAnswered Late;
			EXPECT_TRUE(Answer(Run.Fronts, Run.World(), Run.Front, EReply::Truth, Late, Run.Signals, Run.Events) == EResult::NothingToDo && Run.Letters() == 1, "he's gone");
		}
	}
	EXPECT_TRUE(Helped > 0 && Caught > 0, "both should happen: " + std::to_string(Helped) + " helped, " + std::to_string(Caught) + " caught");
}

SIM_TEST("fronts: he asks about the weakest thing on the page, never twice about the same")
{
	for (std::uint64_t Seed = 1; Seed <= 25; ++Seed)
	{
		FFrontRun Run = Settled(Seed);
		WriteTooMuch(Run, Usd(500));
		Run.GoTo(Run.Shop().Visit.Day, Run.Data.Visit.VisitHour);
		const LaunderingSim::FBooks& Page = Run.Books().LastWeek;
		const auto Supports = [&Page](ETopic About) { return About == ETopic::Machines ? Page.Capacity : (About == ETopic::Supplies ? Page.SupplySupport : Page.TrafficSupport); };
		const std::vector<FAsked>& Asked = Run.Shop().Visit.Asked;
		EXPECT_TRUE(static_cast<int>(Asked.size()) == Run.Data.Visit.QuestionsToYou, "two questions for you");
		if (Asked.size() == 2)
		{
			const FQuestionRow& One = Run.Data.Questions[static_cast<std::size_t>(Asked[0].Question)];
			const FQuestionRow& Two = Run.Data.Questions[static_cast<std::size_t>(Asked[1].Question)];
			EXPECT_TRUE(One.About != Two.About && !One.bToAttendant && !Two.bToAttendant && One.bActive && Two.bActive, "about two things");
			EXPECT_TRUE(Supports(One.About) <= Supports(Two.About) && Supports(One.About) == std::min({ Page.Capacity, Page.SupplySupport, Page.TrafficSupport }), "the weakest first");
		}
	}
}

SIM_TEST("fronts: honest weeks only ever bring routine visits")
{
	FFrontRun Run(14);
	SimTest::PlayWeeks(Run, FOwner{ { 6 }, EWrites::Nothing, 0 }, 30);
	EXPECT_TRUE(Run.Letters() == 0 && Run.Count(EEvent::LetterSent) >= 3 && Run.Count(EEvent::LetterSent) <= 5, "he looks in every eight weeks: " + std::to_string(Run.Count(EEvent::LetterSent)));
	EXPECT_TRUE(Run.Count(EEvent::AuditPassed) == Run.Count(EEvent::VisitAnswered) && Run.Shop().InOrder == Run.Count(EEvent::AuditPassed), "and writes In order every time");
	int Last = -100;
	for (const FEvent& Event : Run.Events)
	{
		if (Event.Type == EEvent::VisitStarted)
		{
			const int Day = LaunderingSim::DayOf(Event.Minute);
			EXPECT_TRUE(Last < 0 || Day - Last >= 7 * Run.Data.Visit.RoutineEveryWeeks, "never sooner");
			Last = Day;
		}
	}
}

SIM_TEST("fronts: a regular folds a sheet with you, and tells you about next week")
{
	FFrontRun Run(15);
	Run.Buy();
	int Heard = 0, Folds = 0, Radio = 0;
	for (int Day = 2; Day < 400; ++Day)
	{
		Run.GoTo(Day, 7);
		for (int Regular = 0; Regular < static_cast<int>(Run.Data.Regulars.size()); ++Regular)
		{
			const FRegularRow& Who = Run.Data.Regulars[static_cast<std::size_t>(Regular)];
			int Found = -1;
			if (LaunderingSim::WeekdayOf(Run.Setup.Rules, Day) != Who.Day)
			{
				if (Regular == 0)
				{
					EXPECT_TRUE(Fold(Run.Fronts, Run.World(), Run.Front, Regular, false, Found) == EResult::NotHere, "not the day");
				}
				continue;
			}
			Run.GoTo(Day, Who.Hour);
			const int Next = Run.Shop().NextNews;
			const int Before = NewsHeard(Run.Fronts, Run.Front);
			EXPECT_TRUE(IsIn(Run.Fronts, Run.World(), Run.Front, Regular), "they come every week");
			Folds += Fold(Run.Fronts, Run.World(), Run.Front, Regular, false, Found) == EResult::Done ? 1 : 0;
			const bool bTheirs = Run.Data.News[static_cast<std::size_t>(Next)].HeardFrom == Regular;
			EXPECT_TRUE(NewsHeard(Run.Fronts, Run.Front) == (bTheirs || Before >= 0 ? Next : -1), "each knows about one thing");
			Heard += bTheirs ? 1 : 0;
		}
		if (Day % 7 == 3 && NewsHeard(Run.Fronts, Run.Front) < 0)
		{
			EWords Words;
			SayHello(Run.Fronts, Run.World(), Run.Front, Words);
			Radio += NewsHeard(Run.Fronts, Run.Front) >= 0 ? 1 : 0;
		}
	}
	EXPECT_TRUE(Heard > 3 && Folds > 200 && Radio > 3, "a year has news in it");
	int Nothing = -1;
	EXPECT_TRUE(Fold(Run.Fronts, Run.World(), Run.Front, 99, false, Nothing) == EResult::NotHere && Fold(Run.Fronts, Run.World(), Run.Front, -1, false, Nothing) == EResult::NotHere, "nobody by that name");
}

SIM_TEST("fronts: what people lose turns up once, and only the odd sock comes back")
{
	const SimTest::FFrontDataLoad& Load = Tables();
	for (const bool bRivals : { false, true })
	{
		FFrontRun Run(16);
		Run.Buy();
		std::vector<int> Times(Load.FindNames.size(), 0);
		for (int Day = 2; Day < 700; ++Day)
		{
			Run.GoTo(Day, 18);
			int Found = -1;
			FCents Cost = 0;
			const auto Note = [&]
			{
				if (Found >= 0)
				{
					++Times[static_cast<std::size_t>(Found)];
				}
			};
			ClearLint(Run.Fronts, Run.World(), Run.Front, bRivals, Found);
			Note();
			for (int Regular = 0; Regular < static_cast<int>(Run.Data.Regulars.size()); ++Regular)
			{
				Found = -1;
				Fold(Run.Fronts, Run.World(), Run.Front, Regular, bRivals, Found);
				Note();
			}
			if (!Run.Shop().Broken.empty())
			{
				FixMachine(Run.Fronts, Run.World(), Run.Front, Run.Shop().Broken.front().Machine, bRivals, Cost, Found, Run.Events);
				Note();
			}
		}
		for (std::size_t Find = 0; Find < Times.size(); ++Find)
		{
			const FFindRow& What = Load.Data.Finds[Find];
			const int Wanted = What.bNeedsRivals && !bRivals ? 0 : 1;
			EXPECT_TRUE(What.bRepeats ? Times[Find] > 1 : Times[Find] == Wanted || (What.FoundIn == EPlace::Pocket && Times[Find] < Wanted),
				Load.FindNames[Find] + " turned up " + std::to_string(Times[Find]) + " times");
		}
	}
}

SIM_TEST("fronts: giving something back helps the shop's name, and keeping it is only money")
{
	const SimTest::FFrontDataLoad& Load = Tables();
	FFrontRun Run(17);
	Run.Buy();
	const int Ring = Row(Load.FindNames, "Ring"), Marble = Row(Load.FindNames, "Marble"), Twenty = Row(Load.FindNames, "CleanTwenty");
	const auto Bit = [](int Find) { return std::uint64_t{ 1 } << Find; };
	EXPECT_TRUE(ReturnFind(Run.Fronts, Run.World(), Run.Front, Ring, Run.Events) == EResult::NothingToDo, "you haven't found it");
	Run.Shop().FindsHeld = Bit(Ring) | Bit(Twenty);
	const FFindRow& What = Load.Data.Finds[static_cast<std::size_t>(Ring)];
	const FRegularRow& Whose = Load.Data.Regulars[static_cast<std::size_t>(What.Regular)];
	int Day = 2;
	while (LaunderingSim::WeekdayOf(Run.Setup.Rules, Day) != Whose.Day)
	{
		++Day;
	}
	Run.GoTo(Day, Whose.Hour - 1);
	EXPECT_TRUE(ReturnFind(Run.Fronts, Run.World(), Run.Front, Ring, Run.Events) == EResult::NotHere, "she isn't in yet");
	Run.GoTo(Day, Whose.Hour);
	FFrontRun Kept = Run;
	const float Word = Run.Shop().WordPercent;
	EXPECT_TRUE(ReturnFind(Run.Fronts, Run.World(), Run.Front, Ring, Run.Events) == EResult::Done && IsNear(static_cast<double>(Run.Shop().WordPercent - Word), static_cast<double>(What.WordIfReturned), 1e-3), "people hear about it");
	EXPECT_TRUE(ReturnFind(Run.Fronts, Run.World(), Run.Front, Ring, Run.Events) == EResult::NothingToDo && Run.Count(EEvent::FindReturned) == 1, "once");
	FCents Cash = 0;
	EXPECT_TRUE(KeepFind(Kept.Fronts, Kept.World(), Kept.Front, Ring, Cash) == EResult::Done && Cash == What.CashIfKept && !(Kept.Shop().WordPercent > Word), "or it's $60");
	EXPECT_TRUE(ReturnFind(Run.Fronts, Run.World(), Run.Front, Twenty, Run.Events) == EResult::NothingToDo && KeepFind(Run.Fronts, Run.World(), Run.Front, Twenty, Cash) == EResult::Done && Cash > 0, "nobody asks for a twenty");
	EXPECT_TRUE(KeepFind(Run.Fronts, Run.World(), Run.Front, Marble, Cash) == EResult::NothingToDo && KeepFind(Run.Fronts, Run.World(), Run.Front, -1, Cash) == EResult::NothingToDo && KeepFind(Run.Fronts, Run.World(), Run.Front, 64, Cash) == EResult::NothingToDo, "nothing else");
}

SIM_TEST("fronts: an upgrade brings people in, for clean money")
{
	const SimTest::FFrontDataLoad& Load = Tables();
	FFrontRun Run(18, 501);
	Run.Buy();
	const int Sign = Row(Load.UpgradeNames, "Sign");
	EXPECT_TRUE(BuyUpgrade(Run.Fronts, Run.World(), Run.Front, Sign) == EResult::NotEnoughMoney && !HasUpgrade(Run.Shop(), Sign), "not with $1");
	Run.Money.Bank = Usd(1000);
	EXPECT_TRUE(BuyUpgrade(Run.Fronts, Run.World(), Run.Front, Sign) == EResult::Done && Run.Money.Bank == Usd(1000) - Load.Data.Upgrades[static_cast<std::size_t>(Sign)].Price, "it's paid from the bank");
	EXPECT_TRUE(BuyUpgrade(Run.Fronts, Run.World(), Run.Front, Sign) == EResult::NothingToDo, "once");
	EXPECT_TRUE(Run.Books().ExtraWeeklyCosts == Load.Data.Upgrades[static_cast<std::size_t>(Sign)].WeeklyCost, "and its costs are on the books");
	EXPECT_TRUE(BuyUpgrade(Run.Fronts, Run.World(), Run.Front, -1) == EResult::NotOffered && BuyUpgrade(Run.Fronts, Run.World(), Run.Front, 99) == EResult::NotOffered, "there's nothing else by that name");
	for (std::size_t Upgrade = 0; Upgrade < Load.Data.Upgrades.size(); ++Upgrade)
	{
		if (!Load.Data.Upgrades[Upgrade].bActive)
		{
			EXPECT_TRUE(BuyUpgrade(Run.Fronts, Run.World(), Run.Front, static_cast<int>(Upgrade)) == EResult::NotOffered, Load.UpgradeNames[Upgrade] + " is from a later update");
		}
	}
	const FAverage Plain = Average(FOwner{ { 2, 4, 6 }, EWrites::Nothing, 0 }), All = Average(FOwner{ { 2, 4, 6 }, EWrites::Nothing, 5 });
	EXPECT_TRUE(All.Clean >= 1.2 * Plain.Clean, "having them all should be worth it for an honest owner: $" + Num(All.Clean) + " a week to $" + Num(Plain.Clean));
}

SIM_TEST("fronts: twelve weeks play the way the design says")
{
	const FAverage Never = Average(FOwner{ {}, EWrites::Nothing, 0 });
	const FAverage Sundays = Average(FOwner{ { 6 }, EWrites::Line, 0 });
	const FAverage Three = Average(FOwner{ { 2, 4, 6 }, EWrites::Line, 0 });
	const FAverage Daily = Average(FOwner{ { 0, 1, 2, 3, 4, 5, 6 }, EWrites::Line, 0 });
	const FAverage Honest = Average(FOwner{ { 2, 4, 6 }, EWrites::Nothing, 0 });
	const FAverage Greedy = Average(FOwner{ { 2, 4, 6 }, EWrites::Greedy, 0 });
	// The table in docs/design/fronts.md, which Tools/fronts.py plays from the same tables with code of its own.
	const auto Close = [](const char* Who, const FAverage& Found, double Full, double Clean)
	{
		EXPECT_TRUE(IsNear(Found.Full, Full, 4.0) && IsNear(Found.Clean, Clean, 90.0),
			std::string(Who) + ": " + Num(Found.Full) + "% full and $" + Num(Found.Clean) + " a week, where the design says " + Num(Full) + "% and $" + Num(Clean));
	};
	Close("never coming", Never, 47, 120);
	Close("Sundays only", Sundays, 56, 530);
	Close("three visits a week", Three, 74, 880);
	Close("every day", Daily, 80, 930);
	Close("only real sales", Honest, 72, 530);
	Close("all the soap on the truck", Greedy, 74, 1370);
	EXPECT_TRUE(Three.Clean >= 3 * Never.Clean && Daily.Clean <= 1.25 * Three.Clean && Sundays.Clean >= 0.5 * Three.Clean, "dropping by should be worth it, and clocking in shouldn't");
	EXPECT_TRUE(!(Never.Bad + Sundays.Bad + Three.Bad + Daily.Bad + Honest.Bad > 0.0) && !(Three.Signals > 0.0), "writing in what the week can hide should never bring a letter");
	EXPECT_TRUE(Greedy.Bad > 9.0 && Greedy.Signals >= 4.0 && Greedy.Signals <= 6.0, "greed should bring one nearly every week, and a visit every other: " + Num(Greedy.Signals));
	EXPECT_TRUE(Three.Pile <= Tables().Data.Visit.SparePileBoxes && Greedy.Pile > 50.0, "and fill the back room with soap");
	EXPECT_TRUE(Three.Owed > 0.0 && Three.Owed < 3000.0, "Lorna should be mostly paid: $" + Num(Three.Owed) + " left");
	EXPECT_TRUE(Never.Worst > -static_cast<double>(LaundromatType().WeeklyFixedCosts) / 100.0, "and staying away should never cost more than a week's bills: $" + Num(Never.Worst));
}

SIM_TEST("fronts: somebody who only watches keeps the shop, whatever the weeks bring")
{
	for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
	{
		FFrontRun Run(Seed, 500);
		Run.Buy();
		Run.GoTo(365, 0);
		EXPECT_TRUE(Run.Money.Bank >= 0 && Run.Shop().WordPercent > 30.f && Run.Letters() == 0, "a year alone should end with the shop open and nothing owed: $" + Num(static_cast<double>(Run.Money.Bank) / 100.0));
	}
}

SIM_TEST("fronts: numbers no save should have can't break it")
{
	constexpr int Big = std::numeric_limits<int>::max();
	for (const int Value : { -Big, -1, 0, 1, 1000, Big })
	{
		FFrontRun Run(19);
		Run.Buy();
		FShop& Shop = Run.Shop();
		Shop.Broken = { FBroken{ Value, Value, true, Value }, FBroken{ 0, 0, false, Value }, FBroken{ 0, 0, false, 0 } };
		Shop.InUse = { std::max(0, Value), std::max(0, Value), 3 };
		Shop.News = Shop.NextNews = Value;
		Shop.Pile = std::clamp(Value, 0, MostCounted);
		Shop.OnTable = std::clamp(Value, 0, MostCounted);
		Shop.Served = Shop.TurnedAway = std::clamp(Value, 0, MostCounted);
		Shop.Visit.Step = EVisitStep::Here;
		Shop.Visit.Asked = { FAsked{ Value, EAnswered::Waiting } };
		Shop.FindsHeld = ~std::uint64_t{ 0 };
		Shop.Upgrades = ~std::uint32_t{ 0 };
		Shop.LastWeek.News = Value;
		FCents Cost = 0;
		int Found = -1;
		FixMachine(Run.Fronts, Run.World(), Run.Front, Value, true, Cost, Found, Run.Events);
		CallRepairman(Run.Fronts, Run.World(), Run.Front, 0, Cost);
		EAnswered Answered;
		Answer(Run.Fronts, Run.World(), Run.Front, EReply::Story, Answered, Run.Signals, Run.Events);
		SimTest::DropBy(Run, FOwner{ {}, EWrites::Nothing, 0 }, false);
		Run.GoTo(30, 0);
		EXPECT_TRUE(Run.Shop().Pile >= 0 && Run.Shop().Pile <= MostCounted && Run.Shop().WordPercent >= 0.f && Run.Shop().WordPercent <= 100.f && RoomOf(Run.Fronts, Run.World(), Run.Front).Free >= 0, "it should settle down");
	}
	FFrontRun Gone(20);
	Gone.Buy();
	Gone.Shop().Front = 7; // its books are missing
	Gone.GoTo(30, 0);
	EXPECT_TRUE(Mop(Gone.Fronts, Gone.World(), 7) == EResult::NoSuchShop && Gone.Events.empty(), "a shop with no books stands still");
}

SIM_TEST("fronts: a hundred days take well under a second")
{
	const auto Start = std::chrono::steady_clock::now();
	FFrontRun Run(22);
	Run.Buy();
	Run.GoTo(101, 0);
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	EXPECT_TRUE(Seconds < 0.5 * SimTest::SpeedAllowance, "it took " + Num(Seconds) + " seconds");
}

SIM_TEST("fronts: nobody sells you a second laundromat on terms")
{
	FFrontRun Run(1, 5'000);
	EXPECT_TRUE(Run.Buy() == EResult::Done, "the first is yours");
	const FCents Bank = Run.Money.Bank;
	EXPECT_TRUE(Run.Buy() == EResult::AlreadyYours && Run.Money.Bank == Bank && Run.Fronts.Shops.size() == 1 && Run.Money.Fronts.size() == 1, "a second costs nothing and gives nothing");
	Run.Money.Bank = Usd(100'000);
	int Bought = -1;
	EXPECT_TRUE(LaunderingSim::BuyFront(Run.Money, Run.Setup, SimTest::FrontMoneyTables().FrontType("Laundromat"), Bought) == LaunderingSim::EResult::Done, "at the whole price, as before");
}

SIM_TEST("fronts: cash put through the till some other way is not forgiven by a page that fit")
{
	for (const bool bCashFirst : { false, true })
	{
		FFrontRun Run = Settled();
		const int Sunday = LaunderingSim::DayOf(Run.Money.NextBooksMinute);
		Run.GoTo(Sunday, 22);
		const int Clean = Run.Count(EEvent::WeekClean);
		if (bCashFirst)
		{
			LaunderingSim::PutCashThroughTill(Run.Money, Run.Setup, Run.Front, Usd(5000));
		}
		EXPECT_TRUE(WritePage(Run.Fronts, Run.World(), Run.Front, 0, 0) == EResult::Done, "an honest page");
		if (!bCashFirst)
		{
			LaunderingSim::PutCashThroughTill(Run.Money, Run.Setup, Run.Front, Usd(50'000));
		}
		Run.GoTo(Sunday + 1, 0);
		EXPECT_TRUE(Run.Shop().WaitingSize > 0.f && Run.Count(EEvent::WeekClean) == Clean, std::string("it waits for his visit, cash ") + (bCashFirst ? "before" : "after") + " the page");
		EXPECT_TRUE(Run.Shop().LastWeek.Words != EWords::HonestQuiet && Run.Shop().LastWeek.Words != EWords::HonestBusy, "and Lorna goes by the till");
	}
}

SIM_TEST("fronts: Mr. Ledbetter doesn't write while you're locked up, and a visit under way goes on")
{
	FFrontRun Run = Settled();
	const FVisitRules& Rules = Run.Data.Visit;
	WriteTooMuch(Run, Usd(800));
	const int Day = Run.Shop().Visit.Day;
	const float Waiting = Run.Shop().WaitingSize;
	Run.GoTo(Day - Rules.VisitAfterLetterDays, 7);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Lettered, "the letter has come");
	LockedUp(Run.Fronts, Run.Data, Day + 3, Run.Events);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Planned && Run.Count(EEvent::VisitPutOff) == 1, "put off");
	Run.GoTo(Day + 2, 20);
	EXPECT_TRUE(QuestionNow(Run.Fronts, Run.Front) == -1 && Run.Shop().Visit.Step == EVisitStep::Planned && Run.Letters() == 0, "he doesn't come, or write");
	EXPECT_TRUE(Run.Shop().WaitingSize == Waiting, "and what he wrote to you about is still there");
	Run.GoTo(Day + 3, 7);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Lettered && Run.Shop().Visit.Day == Day + 3 + Rules.VisitAfterLetterDays, "a new letter gives the same notice");
	Run.GoTo(Run.Shop().Visit.Day, Rules.VisitHour);
	EXPECT_TRUE(QuestionNow(Run.Fronts, Run.Front) >= 0, "and he asks");
	LockedUp(Run.Fronts, Run.Data, LaunderingSim::DayOf(Run.Fronts.Minute) + 5, Run.Events);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Here, "a visit under way goes on");
}

SIM_TEST("fronts: home early, the letter comes the next morning, and an old page still counts")
{
	FFrontRun Run = Settled();
	const FVisitRules& Rules = Run.Data.Visit;
	WriteTooMuch(Run, Usd(800));
	const int Planned = Run.Shop().Visit.Day;
	LockedUp(Run.Fronts, Run.Data, Planned + 60, Run.Events);
	Run.GoTo(Planned + 10, 8);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Planned && Run.Shop().WaitingSize > 0.f, "waiting");
	CameHome(Run.Fronts, Run.Data);
	Run.GoTo(Planned + 11, 7);
	EXPECT_TRUE(Run.Shop().Visit.Step == EVisitStep::Lettered && Run.Last(EEvent::LetterSent)->bAudit, "the letter comes, about the same page");
	Run.GoTo(Run.Shop().Visit.Day, Rules.VisitHour + Laundromat().HoursPerVisit);
	EXPECT_TRUE(Run.Letters() == 1, "and what he writes down that day goes on the file");
}

SIM_TEST("fronts: a shop clock that disagrees with the bank's goes by the bank")
{
	FFrontRun Run = Settled();
	const LaunderingSim::FMinute Now = Run.Fronts.Minute;
	Run.Fronts.Minute += 60 * 24 * 60;
	Run.Shop().MoppedOn = LaunderingSim::DayOf(Run.Fronts.Minute);
	const int Weeks = Run.Shop().WeeksClosed;
	Run.AdvanceTo(Now + 14 * 24 * 60);
	EXPECT_TRUE(Run.Shop().WeeksClosed >= Weeks + 2, "the books still close");
	EXPECT_TRUE(Run.Shop().MoppedOn <= LaunderingSim::DayOf(Run.Fronts.Minute), "and nothing was done on a day to come");
}

SIM_TEST("fronts: what you do by hand never changes what the world rolls, and the world never changes what you find")
{
	// What the world rolled: the news on both sides of a week, and what broke.
	const auto World = [](const FShop& Shop)
	{
		std::string Text = std::to_string(Shop.News) + " " + std::to_string(Shop.NextNews);
		for (const FBroken& Broken : Shop.Broken)
		{
			Text += " " + std::to_string(Broken.Machine * 100 + Broken.Fault);
		}
		return Text;
	};
	int Moved = 0;
	int Changed = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FFrontRun Run(Seed);
		EXPECT_TRUE(Run.Buy() == EResult::Done, "bought");
		Run.GoTo(6, 12);
		FFrontRun Busy = Run;
		int Regular = 0;
		while (Regular + 1 < static_cast<int>(Busy.Data.Regulars.size()) && !IsIn(Busy.Fronts, Busy.World(), Busy.Front, Regular))
		{
			++Regular;
		}
		int Found = -1;
		ClearLint(Busy.Fronts, Busy.World(), Busy.Front, false, Found);
		Fold(Busy.Fronts, Busy.World(), Busy.Front, Regular, false, Found);
		Run.GoTo(30, 12);
		Busy.GoTo(30, 12);
		Moved += World(Run.Shop()) == World(Busy.Shop()) ? 0 : 1;

		// And the other way round: the same lint trap turns up the same thing after days of the world's rolls.
		FFrontRun Early(Seed);
		EXPECT_TRUE(Early.Buy() == EResult::Done, "bought");
		FFrontRun Late = Early;
		Late.GoTo(5, 12);
		int First = -1;
		int Second = -1;
		ClearLint(Early.Fronts, Early.World(), Early.Front, false, First);
		ClearLint(Late.Fronts, Late.World(), Late.Front, false, Second);
		Changed += First == Second ? 0 : 1;
	}
	EXPECT_TRUE(Moved == 0, "a free chore moved the news or the breakdowns in " + std::to_string(Moved) + " of 40 runs");
	EXPECT_TRUE(Changed == 0, "waiting changed what the lint trap held in " + std::to_string(Changed) + " of 40 runs");
}

SIM_TEST("fronts: a save from before there were two rows of dice opens the same every time, and saving mid-run changes nothing")
{
	const SimTest::FFrontDataLoad& Load = Tables();
	const SaveSim::FFrontNames Names = { Load.FaultNames, Load.FindNames, Load.NewsNames, Load.QuestionNames, Load.UpgradeNames };
	FFrontRun Run(9);
	EXPECT_TRUE(Run.Buy() == EResult::Done, "bought");
	Run.GoTo(6, 12);
	int Found = -1;
	ClearLint(Run.Fronts, Run.World(), Run.Front, false, Found); // your row has moved on from where it started

	std::string Problem;
	const SaveSim::FSection Saved = SaveSim::WriteFronts(Run.Fronts, Names);
	FFrontRun Reloaded = Run;
	Reloaded.Fronts = FFronts();
	EXPECT_TRUE(SaveSim::ReadFronts(Saved, Names, Reloaded.Fronts, Problem), "it loads: " + Problem);
	EXPECT_TRUE(Reloaded.Fronts.PlayerRandomState == Run.Fronts.PlayerRandomState, "with your dice where you left them");

	SaveSim::FSection Old = Saved;
	Old.Payload = SimTest::WithoutField(Saved.Payload, { 5 });
	EXPECT_TRUE(Old.Payload.size() < Saved.Payload.size(), "an old save has no second row");
	FFronts One;
	FFronts Two;
	Two.PlayerRandomState = 123;
	EXPECT_TRUE(SaveSim::ReadFronts(Old, Names, One, Problem) && SaveSim::ReadFronts(Old, Names, Two, Problem), "it opens: " + Problem);
	EXPECT_TRUE(One.RandomState == Run.Fronts.RandomState && One.PlayerRandomState == Two.PlayerRandomState && One.PlayerRandomState == FirstPlayerDice(One.RandomState),
		"the second row comes from the saved one, the same every load");

	FFrontRun Unbroken = Run;
	for (FFrontRun* Each : { &Unbroken, &Reloaded })
	{
		Each->GoTo(20, 9);
		Mop(Each->Fronts, Each->World(), Each->Front);
		ClearLint(Each->Fronts, Each->World(), Each->Front, false, Found);
		Each->GoTo(45, 12);
	}
	EXPECT_TRUE(Told(Unbroken) == Told(Reloaded), "saved and loaded mid-run, it ends the same as an unbroken one");
}

SIM_TEST("fronts: answering early doesn't change what Mr. Ledbetter asks the attendant")
{
	int Visits = 0;
	int Changed = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FFrontRun Run(Seed, 100'000);
		EXPECT_TRUE(Run.Buy() == EResult::Done, "bought");
		for (int Hour = 24; Hour < 24 * 120 && !(Run.Fronts.Shops[0].Visit.Step == EVisitStep::Here); ++Hour)
		{
			Run.AdvanceTo(Hour * MinutesPerHour);
		}
		if (Run.Shop().Visit.Step != EVisitStep::Here)
		{
			continue;
		}
		++Visits;
		FFrontRun Quick = Run;
		EAnswered Answered;
		while (QuestionNow(Quick.Fronts, Quick.Front) >= 0)
		{
			Answer(Quick.Fronts, Quick.World(), Quick.Front, EReply::Truth, Answered, Quick.Signals, Quick.Events);
		}
		Run.AdvanceTo(Run.Fronts.Minute + 12 * MinutesPerHour); // and here he waits until his wash is done
		const auto Hers = [](const FFrontRun& Each)
		{
			std::string Text;
			for (const FAsked& Asked : Each.Fronts.Shops[0].Visit.Asked)
			{
				if (Each.Data.Questions[static_cast<std::size_t>(Asked.Question)].bToAttendant)
				{
					Text += std::to_string(Asked.Question) + " ";
				}
			}
			return Text;
		};
		Changed += Hers(Run) == Hers(Quick) ? 0 : 1;
	}
	EXPECT_TRUE(Visits > 20, "he came: " + std::to_string(Visits) + " of 40");
	EXPECT_TRUE(Changed == 0, "answering early changed the attendant's question in " + std::to_string(Changed) + " visits");
}

SIM_TEST("fronts: the world's row goes by the clock from the start, whenever you buy and whatever you do")
{
	constexpr std::uint64_t RowStep = 0x9E3779B97F4A7C15ull;
	int Moved = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FFrontRun Early(Seed, 100'000);
		FFrontRun Late = Early;
		EXPECT_TRUE(Early.Buy() == EResult::Done, "bought");
		Late.GoTo(1, 8);
		EXPECT_TRUE(Late.Buy() == EResult::Done, "bought an hour later");
		const std::uint64_t Start = Late.Fronts.RandomState;
		const std::int64_t From = Late.Fronts.Minute / 60;
		Early.GoTo(30, 12);
		Late.GoTo(30, 12);
		Moved += Early.Shop().News == Late.Shop().News && Early.Shop().NextNews == Late.Shop().NextNews ? 0 : 1;
		EXPECT_TRUE(Late.Fronts.RandomState == Start + static_cast<std::uint64_t>(Late.Fronts.Minute / 60 - From) * RowStep, "only the clock moves the world's row");
	}
	EXPECT_TRUE(Moved == 0, "buying an hour later changed the news in " + std::to_string(Moved) + " of 40 runs");
}
