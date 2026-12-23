// When a run is over and what its card says (Progression/RunEnd.h), checked to the
// minute. That a careful run really gets three stars and a careless one at most one
// is measured with whole runs in WeekPlaythroughTests.cpp, which has the players.

#include "EconomyData.h"
#include "RunEndData.h"
#include "TestFramework.h"

#include "Progression/RunEnd.h"

#include <cstdlib>
#include <string>

namespace
{
	using EconomySim::FCents;
	using EconomySim::FMinute;
	using RunEndSim::EEnding;

	constexpr int LastDay = 14;

	std::string Data()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const EconomySim::FSetup& Setup()
	{
		static const EconomySim::FSetup Loaded = SimTest::LoadEconomyData(Data(), "VersionOne").Setup;
		return Loaded;
	}

	// Version one evicts the same night; the full demo gives a few days to catch up.
	const EconomySim::FSetup& WithGrace()
	{
		static const EconomySim::FSetup Changed = []
		{
			EconomySim::FSetup Out = Setup();
			Out.Rules.EvictionDaysLate = 3;
			return Out;
		}();
		return Changed;
	}

	// The same with a second bill, such as power, due the same days as the rent.
	const EconomySim::FSetup& WithPower()
	{
		static const EconomySim::FSetup Changed = []
		{
			EconomySim::FSetup Out = WithGrace();
			Out.Bills.push_back({ "Electricity", 500, Out.Bills[0].IntervalDays, Out.Bills[0].FirstDueDay });
			return Out;
		}();
		return Changed;
	}

	// A run at its first morning, with this much in the jar. Nobody answers the phone.
	EconomySim::FEconomy Start(FCents Cash, const EconomySim::FSetup& Rules = Setup())
	{
		EconomySim::FEvents Events;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Rules,
			Rules.Rules.WakeUpHour * EconomySim::MinutesPerHour, 1, Events);
		Economy.Cash = Cash;
		return Economy;
	}

	void To(EconomySim::FEconomy& Economy, FMinute Minute, RunEndSim::FRunTally& Tally, const EconomySim::FSetup& Rules = Setup())
	{
		EconomySim::FEvents Events;
		EconomySim::AdvanceTo(Economy, Rules, Minute, Events);
		RunEndSim::CountEvents(Tally, Events, LastDay);
	}

	EEnding End(const EconomySim::FEconomy& Economy, int Last = LastDay)
	{
		return RunEndSim::EndOf(Economy, Setup(), Last);
	}

	constexpr FCents Plenty = 1000000;
}

SIM_TEST("run end: finished at the first minute after the last day, and not one before")
{
	RunEndSim::FRunTally Tally;
	EconomySim::FEconomy Economy = Start(Plenty);
	const FMinute Over = EconomySim::StartOfDay(LastDay + 1);
	To(Economy, Over - 1, Tally);
	EXPECT_TRUE(End(Economy) == EEnding::Running, "a minute before midnight the last day is still on");
	To(Economy, Over, Tally);
	EXPECT_TRUE(End(Economy) == EEnding::Finished, "at midnight it is over");
	EXPECT_TRUE(End(Economy, 0) == EEnding::Running, "a game with no last day never finishes");
	To(Economy, EconomySim::StartOfDay(LastDay + 6), Tally);
	EXPECT_TRUE(End(Economy) == EEnding::Finished, "the card can be asked for again after Keep playing");
}

SIM_TEST("run end: a late rent holds the ending back, and paying it lets the run finish")
{
	RunEndSim::FRunTally Tally;
	EconomySim::FEconomy Economy = Start(Plenty);
	const int Due = Setup().Bills[0].FirstDueDay;
	To(Economy, EconomySim::StartOfDay(Due), Tally, WithGrace());
	Economy.Cash = 0;
	To(Economy, EconomySim::StartOfDay(Due + 1), Tally, WithGrace());
	EXPECT_TRUE(End(Economy, Due) == EEnding::Running, "the last day is over but the rent is late");
	Economy.Cash = Plenty;
	To(Economy, EconomySim::StartOfDay(Due + 2), Tally, WithGrace());
	EXPECT_TRUE(End(Economy, Due) == EEnding::Finished, "paid the next night");
	const RunEndSim::FRunCard Card = RunEndSim::MakeRunCard(Tally, Economy, Setup(), SimTest::LoadRunCardRules(Data()), Due, 0.f);
	EXPECT_TRUE(!Card.bKeptRoom && Card.LateNights == 1 && Card.RentsPaid == 1 && Card.RentsDue == 1 && Card.Day == Due + 1,
		"one late night, one rent paid of one, a day longer than planned");
}

SIM_TEST("run end: evicted at once, and an eviction is worth no stars")
{
	RunEndSim::FRunTally Tally;
	EconomySim::FEconomy Economy = Start(0);
	const int Out = Setup().Bills[0].FirstDueDay + Setup().Rules.EvictionDaysLate;
	To(Economy, EconomySim::StartOfDay(Out + 1) - 1, Tally);
	EXPECT_TRUE(End(Economy) == EEnding::Running, "a minute before the night that evicts");
	To(Economy, EconomySim::StartOfDay(Out + 1), Tally);
	EXPECT_TRUE(End(Economy) == EEnding::Evicted, "evicted that midnight");
	To(Economy, EconomySim::StartOfDay(LastDay + 3), Tally);
	EXPECT_TRUE(End(Economy) == EEnding::Evicted && End(Economy, 0) == EEnding::Evicted, "and it stays so");
	PlantSim::FQuality Great;
	Great.Overall = 100.f;
	Great.bReadyToSell = true;
	RunEndSim::CountHarvest(Tally, Great);
	Tally.Earned = Plenty;
	const RunEndSim::FRunCard Card = RunEndSim::MakeRunCard(Tally, Economy, Setup(), SimTest::LoadRunCardRules(Data()), LastDay, 3.f);
	EXPECT_TRUE(Card.Stars == 0 && !Card.bKeptRoom && Card.bGoodBud && Card.bEarnedEnough, "no stars, whatever else was done");
	EXPECT_TRUE(Card.Day == Out && Card.RentsPaid == 0 && Card.RentsDue == 1 && Card.LeftGrams == 3.f, "the card tells the day and the rent");
}

SIM_TEST("run card: it counts money, bags, lost customers and your own best bud, and each threshold is reached exactly")
{
	const RunEndSim::FRunCardRules Rules = SimTest::LoadRunCardRules(Data());
	RunEndSim::FRunTally Tally;
	EconomySim::FEvents Events(5);
	Events[0].Type = EconomySim::EEventType::SaleCompleted;
	Events[0].Amount = static_cast<FCents>(Rules.EarnedUSD) * EconomySim::CentsPerDollar - 500;
	Events[0].Grams = 3.5f;
	Events[1].Type = EconomySim::EEventType::SaleCompleted; // on the book: not money yet
	Events[1].Amount = 500;
	Events[1].Grams = 1.f;
	Events[1].bOnCredit = true;
	Events[2].Type = EconomySim::EEventType::Tipped;
	Events[2].Amount = 500;
	Events[3].Type = EconomySim::EEventType::WalkedAway;
	Events[4].Type = EconomySim::EEventType::VisitorLeft;
	RunEndSim::CountEvents(Tally, Events, LastDay);
	PlantSim::FQuality Cut;
	Cut.Overall = Rules.GoodBudScore;
	Cut.Grade = PlantSim::EGrade::Good;
	Cut.bReadyToSell = true;
	RunEndSim::CountHarvest(Tally, Cut);
	PlantSim::FQuality Worse;
	Worse.Overall = Rules.GoodBudScore - 1.f;
	Worse.bReadyToSell = true;
	RunEndSim::CountHarvest(Tally, Worse);
	EconomySim::FEconomy Economy = Start(Plenty);
	RunEndSim::FRunTally Nights;
	To(Economy, EconomySim::StartOfDay(LastDay + 1), Nights);
	const RunEndSim::FRunCard Card = RunEndSim::MakeRunCard(Tally, Economy, Setup(), Rules, LastDay, 0.f);
	EXPECT_TRUE(Card.Bags == 2 && Card.Grams == 4.5f && Card.CustomersLost == 2 && Card.Harvests == 2, "what was counted");
	EXPECT_TRUE(Card.EarnedUSD == Rules.EarnedUSD && Card.bEarnedEnough, "exactly the target is enough");
	EXPECT_TRUE(Card.BestScore == Rules.GoodBudScore && Card.BestGrade == PlantSim::EGrade::Good && Card.bGoodBud, "the best of your own harvests");
	EXPECT_TRUE(Card.Stars == 3 && Card.Day == LastDay && Card.Ending == EEnding::Finished, "three stars on day 14");
	const RunEndSim::FRunCard Nothing = RunEndSim::MakeRunCard({}, Economy, Setup(), Rules, LastDay, 0.f);
	EXPECT_TRUE(!Nothing.bGoodBud && !Nothing.bEarnedEnough && Nothing.Stars == 1, "the starting jar alone earns no bud star");
	EXPECT_TRUE(Card.CashUSD == static_cast<double>(Economy.Cash) / EconomySim::CentsPerDollar && Card.TargetUSD == Rules.EarnedUSD
		&& Card.GoodScore == Rules.GoodBudScore, "the jar and the two targets are on the card");
	RunEndSim::FRunTally Uncut;
	RunEndSim::NoteOwnBud(Uncut, Cut);
	EXPECT_TRUE(!RunEndSim::MakeRunCard(Uncut, Economy, Setup(), Rules, LastDay, 0.f).bGoodBud, "no bud star without a harvest");

	// A bill of nothing isn't a rent, and nobody lost after the last day counts.
	EconomySim::FEvents Later(2);
	Later[0].Type = EconomySim::EEventType::BillPaid;
	Later[0].Bill = 0;
	Later[0].Amount = 0;
	Later[1].Type = EconomySim::EEventType::WalkedAway;
	Later[1].Minute = EconomySim::StartOfDay(LastDay + 1);
	RunEndSim::FRunTally After;
	RunEndSim::CountEvents(After, Later, LastDay);
	EXPECT_TRUE(After.RentsPaid == 0 && After.CustomersLost == 0, "neither is counted");

	EconomySim::FEconomy Early = Start(Plenty);
	RunEndSim::FRunTally EarlyNights;
	To(Early, EconomySim::StartOfDay(3), EarlyNights);
	EXPECT_TRUE(RunEndSim::MakeRunCard({}, Early, Setup(), Rules, LastDay, 0.f).Day == 3, "a running card says which day it is");
}

SIM_TEST("run card: it is taken once, when the run is over, and nothing later changes it")
{
	const RunEndSim::FRunCardRules Rules = SimTest::LoadRunCardRules(Data());
	const EconomySim::FSetup& Grace = WithGrace();
	RunEndSim::FRunTally Tally;
	RunEndSim::FKeptCard Kept;
	EconomySim::FEconomy Economy = Start(Plenty);
	float LeftGrams = 3.f;
	const auto Take = [&] { return RunEndSim::TakeRunCard(Kept, Tally, Economy, Grace, Rules, LastDay, LeftGrams); };

	To(Economy, EconomySim::StartOfDay(LastDay + 1) - 1, Tally, Grace);
	EXPECT_TRUE(!Take() && !Kept.bTaken, "no card a minute before the last midnight");
	To(Economy, EconomySim::StartOfDay(LastDay + 1), Tally, Grace);
	EXPECT_TRUE(Take() && Kept.bTaken && Kept.Card.Ending == EEnding::Finished && Kept.Card.Day == LastDay && Kept.Card.LeftGrams == 3.f,
		"one at that midnight");
	const RunEndSim::FRunCard First = Kept.Card;
	EXPECT_TRUE(!Take(), "never twice");

	// Keep playing: a harvest, a late rent on day 21, paid the next night.
	LeftGrams = 30.f;
	PlantSim::FQuality Great;
	Great.Overall = 100.f;
	Great.bReadyToSell = true;
	RunEndSim::CountHarvest(Tally, Great);
	To(Economy, EconomySim::StartOfDay(21), Tally, Grace);
	Economy.Cash = 0;
	To(Economy, EconomySim::StartOfDay(22), Tally, Grace);
	EXPECT_TRUE(!Take(), "a late rent is not an ending");
	Economy.Cash = Plenty;
	To(Economy, EconomySim::StartOfDay(23), Tally, Grace);
	EXPECT_TRUE(!Take(), "nor is being square again");
	EXPECT_TRUE(Kept.Card.Ending == EEnding::Finished && Kept.Card.Day == First.Day && Kept.Card.Stars == First.Stars
		&& Kept.Card.CashUSD == First.CashUSD && Kept.Card.Harvests == 0 && Kept.Card.RentsPaid == First.RentsPaid
		&& Kept.Card.LateNights == 0 && Kept.Card.LeftGrams == 3.f, "the card is as it was");

	// The rent of day 28 is never paid: out after the night of day 31.
	Economy.Cash = 0;
	To(Economy, EconomySim::StartOfDay(32) - 1, Tally, Grace);
	EXPECT_TRUE(!Take(), "still late, not out");
	To(Economy, EconomySim::StartOfDay(32), Tally, Grace);
	EXPECT_TRUE(Economy.bEvicted && !Take(), "a later eviction has its own screen");
	EXPECT_TRUE(Kept.Card.Ending == EEnding::Finished && Kept.Card.Stars == First.Stars && Kept.Card.Day == First.Day, "the card stays");
}

SIM_TEST("run card: a late last rent holds it back to the last night it can be paid, and then the run is over either way")
{
	const RunEndSim::FRunCardRules Rules = SimTest::LoadRunCardRules(Data());
	const EconomySim::FSetup& Grace = WithGrace();
	const FMinute LastChance = EconomySim::StartOfDay(LastDay + 4); // the midnight after three nights late
	RunEndSim::FRunTally Tally;
	EconomySim::FEconomy Economy = Start(Plenty);
	To(Economy, EconomySim::StartOfDay(LastDay), Tally, Grace); // the first rent is paid
	Economy.Cash = 0;
	To(Economy, LastChance - 1, Tally, Grace); // the last one isn't
	RunEndSim::FKeptCard Waiting;
	EXPECT_TRUE(!RunEndSim::TakeRunCard(Waiting, Tally, Economy, Grace, Rules, LastDay, 0.f) && !Waiting.bTaken, "no card while it is late");

	EconomySim::FEconomy Paying = Economy;
	RunEndSim::FRunTally PayingTally = Tally;
	EconomySim::FEvents Sale(1); // what earns the rent is sold after the last day, so it isn't on the card
	Sale[0].Type = EconomySim::EEventType::SaleCompleted;
	Sale[0].Minute = Paying.Minute;
	Sale[0].Amount = Plenty;
	Sale[0].Grams = 5.f;
	RunEndSim::CountEvents(PayingTally, Sale, LastDay);
	Paying.Cash = Plenty;
	To(Paying, LastChance, PayingTally, Grace);
	RunEndSim::FKeptCard Paid;
	EXPECT_TRUE(RunEndSim::TakeRunCard(Paid, PayingTally, Paying, Grace, Rules, LastDay, 0.f) && Paid.Card.Ending == EEnding::Finished,
		"paid on the last night it could be");
	EXPECT_TRUE(Paid.Card.Day == LastDay + 3 && Paid.Card.RentsPaid == 2 && Paid.Card.RentsDue == 2 && Paid.Card.LateNights == 3
		&& !Paid.Card.bKeptRoom, "both rents paid, three nights late");
	EXPECT_TRUE(Paid.Card.Bags == 0 && Paid.Card.Grams == 0.f && Paid.Card.EarnedUSD == 0.0, "and nothing sold since day 14 counted");

	To(Economy, LastChance, Tally, Grace);
	RunEndSim::FKeptCard Out;
	EXPECT_TRUE(RunEndSim::TakeRunCard(Out, Tally, Economy, Grace, Rules, LastDay, 0.f) && Out.Card.Ending == EEnding::Evicted,
		"not paid: evicted");
	EXPECT_TRUE(Out.Card.Day == LastDay + 3 && Out.Card.Stars == 0 && Out.Card.RentsPaid == 1 && Out.Card.RentsDue == 2
		&& Out.Card.LateNights == 4, "one rent of two, four nights late");
}

SIM_TEST("run card: wet bud is a harvest, but it isn't judged until it is ready to sell")
{
	RunEndSim::FRunTally Tally;
	PlantSim::FQuality Wet; // cut wet: not ready to sell
	Wet.Overall = 100.f;
	Wet.Grade = PlantSim::EGrade::Exotic;
	RunEndSim::CountHarvest(Tally, Wet);
	RunEndSim::NoteOwnBud(Tally, Wet);
	EXPECT_TRUE(Tally.Harvests == 1 && Tally.BestScore == 0.f && Tally.BestGrade == PlantSim::EGrade::Shake, "a harvest with no score");
	PlantSim::FQuality Dry = Wet;
	Dry.Overall = 70.f;
	Dry.Grade = PlantSim::EGrade::Good;
	Dry.bReadyToSell = true;
	RunEndSim::NoteOwnBud(Tally, Dry);
	EXPECT_TRUE(Tally.Harvests == 1 && Tally.BestScore == 70.f && Tally.BestGrade == PlantSim::EGrade::Good, "judged once it is dry");
}

SIM_TEST("run card: money, bags and grams stop at the midnight that ends the last day")
{
	const FMinute Over = EconomySim::StartOfDay(LastDay + 1);
	for (const EconomySim::EEventType Type : { EconomySim::EEventType::SaleCompleted, EconomySim::EEventType::Tipped,
		EconomySim::EEventType::CreditRepaid, EconomySim::EEventType::PreRollsSold })
	{
		EconomySim::FEvents Events(2);
		for (EconomySim::FEvent& Event : Events)
		{
			Event.Type = Type;
			Event.Amount = 100;
			Event.Grams = 1.f;
		}
		Events[0].Minute = Over - 1;
		Events[1].Minute = Over;
		const bool bSale = Type == EconomySim::EEventType::SaleCompleted;
		RunEndSim::FRunTally Tally;
		RunEndSim::CountEvents(Tally, Events, LastDay);
		EXPECT_TRUE(Tally.Earned == 100 && Tally.Bags == (bSale ? 1 : 0) && Tally.Grams == (bSale ? 1.f : 0.f),
			"the minute before midnight counts, midnight doesn't");
		RunEndSim::FRunTally Endless;
		RunEndSim::CountEvents(Endless, Events, 0);
		EXPECT_TRUE(Endless.Earned == 200 && Endless.Bags == (bSale ? 2 : 0), "with no last day everything counts");
	}
}

SIM_TEST("run end: only the first bill is rent")
{
	const RunEndSim::FRunCardRules Rules = SimTest::LoadRunCardRules(Data());
	const EconomySim::FSetup& Power = WithPower();
	const int Due = Power.Bills[0].FirstDueDay;
	RunEndSim::FRunTally Tally;
	EconomySim::FEconomy Economy = Start(Power.Bills[0].Amount, Power); // the rent and no more
	To(Economy, EconomySim::StartOfDay(Due + 1), Tally, Power);
	const RunEndSim::FRunCard Card = RunEndSim::MakeRunCard(Tally, Economy, Power, Rules, Due, 0.f);
	EXPECT_TRUE(Card.Ending == EEnding::Finished && Card.bKeptRoom && Card.LateNights == 0 && Card.RentsPaid == 1 && Card.RentsDue == 1,
		"an unpaid power bill isn't a late rent and doesn't hold the ending back");

	EconomySim::FEconomy Unpaid = Economy;
	RunEndSim::FRunTally UnpaidTally = Tally;
	Economy.Cash = Plenty;
	To(Economy, EconomySim::StartOfDay(Due + 2), Tally, Power);
	EXPECT_TRUE(Tally.RentsPaid == 1 && Tally.LateNights == 0, "paying the power late isn't paying rent");

	To(Unpaid, EconomySim::StartOfDay(Due + 4), UnpaidTally, Power);
	const RunEndSim::FRunCard Evicted = RunEndSim::MakeRunCard(UnpaidTally, Unpaid, Power, Rules, Due, 0.f);
	EXPECT_TRUE(Evicted.Ending == EEnding::Evicted && !Evicted.bKeptRoom && Evicted.LateNights == 0 && Evicted.RentsDue == 1,
		"left unpaid it still puts you out");
}
