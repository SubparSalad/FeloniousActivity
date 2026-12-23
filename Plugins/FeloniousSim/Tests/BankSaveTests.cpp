// Automated tests for saving and loading the clean side of the money (section 34).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - two years of deposits, fronts and weekly books end the same with the game closed and
//     opened again all along, and send the case file the same signals;
//   - a front keeps its place in the list, whatever the tables do;
//   - numbers that would break the model are refused.

#include "LaunderingData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Laundering/LaunderingModel.h"
#include "Saving/BankSaveSections.h"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace LaunderingSim;
using SaveSim::ReadBank;
using SaveSim::WriteBank;
namespace Play = SimTest::PlayBank;

SIM_TEST("bank save: two years of deposits, fronts and books end the same with the game closed after every 1, 4 or 25 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Money.Problems.empty() && Play::Start().bEnabled, "money washing is on in these rules");
	const FMoney Start = Play::Start();
	for (const int Every : { 1, 4, 25 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, 1200, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The two years were worth comparing: everything the model writes down turned up.
	FMoney Played = Start;
	std::string All;
	for (int Number = 1; Number <= 1200; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	for (const char* Signal : SignalNames)
	{
		EXPECT_TRUE(All.find(Signal) != std::string::npos, std::string("the script led to a ") + Signal);
	}
	EXPECT_TRUE(Played.Fronts.size() == 3 && Played.Minute > 700LL * 24 * 60, "three fronts, over about two years");

	// And the check can tell: a bank that forgot what it had already reported would report it again.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, 1200, 4, &Play::Step, [](const FMoney& In, FMoney& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		for (FDeposit& Deposit : Out.Deposits)
		{
			Deposit.bCountedInFlag = false;
		}
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "forgetting which deposits were flagged would be noticed");
}

SIM_TEST("bank save: fronts are saved by name, and one the tables no longer have keeps its place, closed")
{
	FMoney Money = SimTest::SaveSample::Bank();
	FSetup Tables = Play::Tables();
	FFrontType Second = Tables.FrontTypes[0];
	Second.Name = "SecondFront";
	Tables.FrontTypes.push_back(Second);
	Money.Fronts[1].Type = 1;
	const SaveSim::FSection Saved = WriteBank(Money, Tables);

	// The rows change places: each front is still what it was.
	std::swap(Tables.FrontTypes[0], Tables.FrontTypes[1]);
	FMoney Back;
	std::string Problem;
	EXPECT_TRUE(ReadBank(Saved, Tables, Back, Problem) && Back.Fronts.size() == 2 && Back.Fronts[0].Type == 1 && Back.Fronts[1].Type == 0,
		"after the rows swapped places, both fronts are still themselves");

	// The first front's row is gone: the second is still front 1, as the case file knows it.
	Tables.FrontTypes.pop_back();
	EXPECT_TRUE(ReadBank(Saved, Tables, Back, Problem) && Back.Fronts.size() == 2 && Back.Fronts[0].Type == -1 && Back.Fronts[1].Type == 0
		&& Back.Fronts[0].Debt == Money.Fronts[0].Debt, "a front with no row keeps its place and its books");
	FSignals Signals;
	FEvents Events;
	AdvanceTo(Back, Tables, Back.Minute + 21 * 24 * 60, Signals, Events);
	int Bought = -1;
	EXPECT_TRUE(PutCashThroughTill(Back, Tables, 0, 100) != EResult::Done && BuyFront(Back, Tables, 0, Bought) != EResult::Off,
		"the model leaves it closed, and three weeks pass without trouble");
}

SIM_TEST("bank save: money with broken numbers is refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FMoney Money = SimTest::SaveSample::Bank();
		Break(Money);
		FMoney Out;
		Out.Bank = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadBank(WriteBank(Money, Play::Tables()), Play::Tables(), Out, Problem) && !Problem.empty() && Out.Bank == 5 && Out.Fronts.empty(), What + " is refused");
	};
	constexpr FCents TooMuch = std::numeric_limits<FCents>::max();
	Refused("a bank balance below nothing", [](FMoney& Money) { Money.Bank = -1; });
	Refused("more in the bank than numbers go", [](FMoney& Money) { Money.Bank = TooMuch; });
	Refused("a clock from before the game", [](FMoney& Money) { Money.Minute = -1; });
	Refused("a front open 200 hours a week", [](FMoney& Money) { Money.Fronts[0].OpenHoursPerWeek = 200; });
	Refused("a new card on the door for 200 hours a week", [](FMoney& Money) { Money.Fronts[0].NextOpenHours = 200; });
	Refused("a front with a negative number of machines", [](FMoney& Money) { Money.Fronts[1].Machines = -3; });
	Refused("a debt too big to add up", [](FMoney& Money) { Money.Fronts[0].Debt = TooMuch; });
	Refused("a seller who is owed less than nothing", [](FMoney& Money) { Money.Fronts[0].SellerOwed = -1; });
	Refused("a seller who is owed too much to add up", [](FMoney& Money) { Money.Fronts[0].SellerOwed = TooMuch; });
	Refused("more trade nobody counts than there could be", [](FMoney& Money) { Money.Fronts[0].ExtraUncountedPoints = 1e9f; });
	Refused("weekly costs too big to add up", [](FMoney& Money) { Money.Fronts[0].ExtraWeeklyCosts = TooMuch; });
	Refused("a deposit of less than nothing", [](FMoney& Money) { Money.Deposits[0].Amount = -100; });
	Refused("two deposits that are too much together", [](FMoney& Money)
	{
		Money.Deposits[0].Amount = 60'000'000'000'000'000;
		Money.Deposits[1].Amount = 60'000'000'000'000'000;
	});
	Refused("books that should have closed already", [](FMoney& Money) { Money.NextBooksMinute = Money.Minute; });
	Refused("a payment too big to add up", [](FMoney& Money) { Money.Payments[1].Amount = TooMuch; });
}

// Extra supplies make room for about three times their cost in sales, so a week far below the
// most cash there can be could close on books too big to load again. The save stress test found it.
SIM_TEST("bank save: the most a front's open week may hold still closes on books that load again")
{
	constexpr FCents Most = 100'000'000'000'000; // a trillion dollars in one week
	using FWeekAmount = FCents FBooks::*;
	const std::pair<const char*, FWeekAmount> Amounts[] = { { "extra supplies", &FBooks::ExtraSupplies }, { "real sales", &FBooks::RealSales },
		{ "cash through the till", &FBooks::CashThroughTill } };
	for (const auto& [What, Amount] : Amounts)
	{
		FMoney Money = SimTest::SaveSample::Bank();
		Money.Fronts[0].ThisWeek.*Amount = Most;
		FMoney Loaded;
		std::string Problem;
		EXPECT_TRUE(ReadBank(WriteBank(Money, Play::Tables()), Play::Tables(), Loaded, Problem), std::string("a week with a trillion dollars of ") + What + " loads: " + Problem);
		FSignals Signals;
		FEvents Events;
		AdvanceTo(Loaded, Play::Tables(), Loaded.NextBooksMinute, Signals, Events);
		FMoney Again;
		EXPECT_TRUE(ReadBank(WriteBank(Loaded, Play::Tables()), Play::Tables(), Again, Problem), std::string("and loads again once its books have closed on ") + What + ": " + Problem);

		Money.Fronts[0].ThisWeek.*Amount = Most * 700;
		EXPECT_TRUE(!ReadBank(WriteBank(Money, Play::Tables()), Play::Tables(), Again, Problem), std::string("a week with 700 trillion dollars of ") + What + " is refused");
	}
}

// The save stress test put a week at exactly the most a save may hold. It loaded, the next $48 of
// supplies went past that, and the save written after it was refused.
SIM_TEST("bank save: a front whose week is as full as a save may hold takes no more, so the next save loads too")
{
	FMoney Money = SimTest::SaveSample::Bank();
	FBooks& Week = Money.Fronts[0].ThisWeek;
	Week.RealSales = MostInAWeek;
	Week.CashThroughTill = MostInAWeek;
	Week.ExtraSupplies = MostInAWeek - 100;
	FMoney Loaded;
	std::string Problem;
	EXPECT_TRUE(ReadBank(WriteBank(Money, Play::Tables()), Play::Tables(), Loaded, Problem), "the full week loads: " + Problem);

	const FCents Bank = Loaded.Bank;
	EXPECT_TRUE(BuySupplies(Loaded, Play::Tables(), 0, 101) == EResult::NoRoom && Loaded.Bank == Bank, "supplies past the most a week holds aren't sold, and cost nothing");
	EXPECT_TRUE(BuySupplies(Loaded, Play::Tables(), 0, 100) == EResult::Done && Loaded.Bank == Bank - 100, "the last dollar that fits is");
	EXPECT_TRUE(RecordRealSales(Loaded, Play::Tables(), 0, 1) == EResult::NoRoom, "nor can customers pay more than a week holds");
	EXPECT_TRUE(PutCashThroughTill(Loaded, Play::Tables(), 0, std::numeric_limits<FCents>::max()) == EResult::NoRoom, "nor can cash go through the till, however much it is");
	EXPECT_TRUE(ReadBank(WriteBank(Loaded, Play::Tables()), Play::Tables(), Money, Problem), "and the save after that loads: " + Problem);

	FSignals Signals;
	FEvents Events;
	AdvanceTo(Loaded, Play::Tables(), Loaded.NextBooksMinute, Signals, Events);
	EXPECT_TRUE(ReadBank(WriteBank(Loaded, Play::Tables()), Play::Tables(), Money, Problem), "so does the one after the books close: " + Problem);
	EXPECT_TRUE(RecordRealSales(Loaded, Play::Tables(), 0, 100) == EResult::Done, "and a new week starts with room");
}
