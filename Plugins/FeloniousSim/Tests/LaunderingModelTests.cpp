// Tests for the money-washing model: dirty cash and clean money, a front with
// believable takings, the Cover meter and the money signals for the case file.
// They play the Standard row of DT_MoneyRules with the real DT_MoneyLaws and
// DT_FrontTypes rows, and check that the one-room demo's presets keep the whole
// thing switched off. Run with: bash Tools/test-sim.sh
//
// Most checks read their numbers from the tables (the report limit, the tax rate,
// the laundromat's sales), so retuning a number only fails a test when it breaks a
// rule, such as Cover going amber before it goes red.

#include "EconomyData.h"
#include "LaunderingData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Laundering/LaunderingModel.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace
{
	using namespace LaunderingSim;

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FLaunderingData& Standard()
	{
		static const SimTest::FLaunderingData Loaded = SimTest::LoadMoneyRules(Root() + "/Data", "Standard");
		return Loaded;
	}

	const FSetup& Setup()
	{
		return Standard().Setup;
	}

	int Laundromat()
	{
		return Standard().FrontType("Laundromat");
	}

	const FFrontType& LaundromatRow()
	{
		static const FFrontType Missing;
		const int Index = Laundromat();
		return Index >= 0 ? Setup().FrontTypes[static_cast<size_t>(Index)] : Missing;
	}

	constexpr FCents Dollars(double Amount)
	{
		return static_cast<FCents>(Amount * 100.0 + (Amount >= 0 ? 0.5 : -0.5));
	}

	std::string Cash(FCents Cents)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "%s$%.2f", Cents < 0 ? "-" : "", static_cast<double>(Cents < 0 ? -Cents : Cents) / 100.0);
		return Buffer;
	}

	FMinute At(int Day, int Hour)
	{
		return StartOfDay(Day) + Hour * MinutesPerHour;
	}

	// A new player at 7 a.m. on day 1, with this much in the bank.
	FMoney NewPlayer(FCents Bank = 0)
	{
		FMoney Money = NewMoney(Setup(), At(1, 7));
		Money.Bank = Bank;
		return Money;
	}

	int Count(const FSignals& Signals, ESignal Signal)
	{
		int Found = 0;
		for (const FSignal& Fact : Signals)
		{
			Found += Fact.Signal == Signal ? 1 : 0;
		}
		return Found;
	}

	const FSignal* Last(const FSignals& Signals, ESignal Signal)
	{
		for (auto It = Signals.rbegin(); It != Signals.rend(); ++It)
		{
			if (It->Signal == Signal)
			{
				return &*It;
			}
		}
		return nullptr;
	}

	void Advance(FMoney& Money, FMinute Minute, FSignals& Signals)
	{
		FEvents Events;
		AdvanceTo(Money, Setup(), Minute, Signals, Events);
	}

	void Advance(FMoney& Money, FMinute Minute)
	{
		FSignals Signals;
		Advance(Money, Minute, Signals);
	}

	// A player who owns a laundromat whose first (short) week has already closed,
	// so the open week is a full one. Bank holds Bank once the front is paid for.
	FMoney WithLaundromat(int& Front, FCents Bank)
	{
		FMoney Money = NewPlayer(LaundromatRow().Price + Bank);
		BuyFront(Money, Setup(), Laundromat(), Front);
		Advance(Money, Money.NextBooksMinute);
		Money.Bank = Bank;
		Money.Salary.clear();
		Money.Fronts[0].Debt = 0;
		return Money;
	}

	// Everything in a money state, so two states can be compared field by field.
	std::string Snapshot(const FMoney& Money)
	{
		std::string Out = std::to_string(Money.bEnabled) + "|" + std::to_string(Money.Minute) + "|" + std::to_string(Money.Bank)
			+ "|" + std::to_string(Money.NextBooksMinute) + "|fronts " + std::to_string(Money.Fronts.size())
			+ "|deposits " + std::to_string(Money.Deposits.size()) + "|payments " + std::to_string(Money.Payments.size())
			+ "|visible " + std::to_string(Money.Visible.size()) + "|salary " + std::to_string(Money.Salary.size());
		for (const FFront& Front : Money.Fronts)
		{
			Out += "|" + std::to_string(Front.Type) + "," + std::to_string(Front.Machines) + "," + std::to_string(Front.ThisWeek.RealSales);
		}
		return Out;
	}
}

SIM_TEST("money tables: the Standard row of DT_MoneyRules loads with its laws and the laundromat, every column spelled right and in range")
{
	for (const std::string& Problem : Standard().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Setup().bEnabled, "a preset that names a DT_MoneyRules row switches money washing on");
	EXPECT_TRUE(Laundromat() >= 0, "DT_FrontTypes has the slice's Laundromat row");
	EXPECT_GT(Setup().Laws.CashDepositReportLimit, 0, "the cash deposit report is in force in the Default jurisdiction");
	EXPECT_GT(Setup().Laws.StructuringWindowHours, 0, "the structuring rule is in force");
	EXPECT_GT(Setup().Laws.CashPurchaseReportLimit, 0, "the cash purchase report is in force");
	EXPECT_GT(Setup().Laws.IncomeTaxPercent, 0.f, "income tax is in force");
	EXPECT_GT(Setup().Rules.BaseCoverPerMonth, 0, "a Broke start's life explains some income");
}

SIM_TEST("money washing is switched off in both one-room demo presets: their MoneyRules is None, so the model loads switched off")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FLaunderingData Demo = SimTest::LoadLaunderingData(Root() + "/Data", Preset);
		for (const std::string& Problem : Demo.Problems)
		{
			EXPECT_TRUE(false, std::string(Preset) + ": " + Problem);
		}
		EXPECT_TRUE(Demo.RulesRow == "None", std::string(Preset) + "'s MoneyRules is None, not " + Demo.RulesRow);
		EXPECT_TRUE(!Demo.Setup.bEnabled, std::string(Preset) + " loads with money washing switched off");
		EXPECT_TRUE(ValidateSetup(Demo.Setup).empty(), std::string(Preset) + ": a switched-off setup has nothing to check");
	}
}

SIM_TEST("switched off, every money call answers Off, sends nothing and changes nothing")
{
	const FSetup Off; // what a demo preset loads
	FMoney Money = NewMoney(Off, At(1, 7));
	const std::string Before = Snapshot(Money);
	FSignals Signals;
	FEvents Events;
	int Front = 0;
	FCashPurchase Car;
	Car.Amount = Dollars(25000);
	Car.Seller = 1;
	Car.bSellerReports = true;
	Car.bVisible = true;

	EXPECT_TRUE(DepositCash(Money, Off, Dollars(50000), Signals) == EResult::Off, "DepositCash is off");
	EXPECT_TRUE(PayCash(Money, Off, Car, Signals) == EResult::Off, "PayCash is off");
	EXPECT_TRUE(PayFromBank(Money, Off, Dollars(1)) == EResult::Off, "PayFromBank is off");
	FCents Jar = 0;
	EXPECT_TRUE(TakeOutCash(Money, Off, Dollars(1), Jar) == EResult::Off && Jar == 0, "TakeOutCash is off");
	EXPECT_TRUE(BuyFront(Money, Off, 0, Front) == EResult::Off && Front == -1, "BuyFront is off and opens nothing");
	EXPECT_TRUE(SetOpenHours(Money, Off, 0, 100) == EResult::Off, "SetOpenHours is off");
	EXPECT_TRUE(BuyMachines(Money, Off, 0, 1) == EResult::Off, "BuyMachines is off");
	EXPECT_TRUE(RecordRealSales(Money, Off, 0, Dollars(100)) == EResult::Off, "RecordRealSales is off");
	EXPECT_TRUE(BuySupplies(Money, Off, 0, Dollars(100)) == EResult::Off, "BuySupplies is off");
	EXPECT_TRUE(PutCashThroughTill(Money, Off, 0, Dollars(100)) == EResult::Off, "PutCashThroughTill is off");
	AdvanceTo(Money, Off, At(60, 7), Signals, Events);

	EXPECT_TRUE(Signals.empty(), "no money signal reaches the case file");
	EXPECT_TRUE(Events.empty(), "no books close and no Cover check runs");
	EXPECT_TRUE(Snapshot(Money) == Before, "the money state is untouched: " + Snapshot(Money));
	const FCoverMeter Meter = CoverMeter(Money, Off);
	EXPECT_TRUE(Meter.Explained == 0 && Meter.Visible == 0 && Meter.Band == ECoverBand::Green, "the Cover meter shows nothing");
	const FFrontLimit Limit = FrontLimit(Money, Off, 0);
	EXPECT_TRUE(Limit.Believable == 0 && Limit.Room == 0, "no front, no room");

	// Even the real setup does nothing to a state made while switched off.
	EXPECT_TRUE(DepositCash(Money, Setup(), Dollars(500), Signals) == EResult::Off, "a switched-off state stays off under any setup");
	EXPECT_TRUE(Snapshot(Money) == Before, "still untouched");
}

SIM_TEST("a day's cash deposits over the report limit send a large cash report sized by the day's total, then one for each further deposit that day")
{
	const FCents Limit = Setup().Laws.CashDepositReportLimit;
	FMoney Money = NewPlayer();
	FSignals Signals;
	EXPECT_TRUE(DepositCash(Money, Setup(), Limit, Signals) == EResult::Done, "a deposit goes in");
	EXPECT_TRUE(Signals.empty(), "exactly the limit isn't over it: nothing is reported");
	Advance(Money, At(1, 9));
	DepositCash(Money, Setup(), Dollars(1), Signals);
	EXPECT_TRUE(Count(Signals, ESignal::LargeCashReport) == 1, "one dollar more the same day tips the day over: one report");
	const FSignal* Report = Last(Signals, ESignal::LargeCashReport);
	EXPECT_TRUE(Report && Report->AmountCents == Limit + Dollars(1), "the report carries the day's total");
	const auto Limits = [Limit](FCents Amount) { return static_cast<float>(static_cast<double>(Amount) / static_cast<double>(Limit)); };
	EXPECT_TRUE(Report && Report->Size == Limits(Limit + Dollars(1)), "its size is the day's total in report limits, so a dollar over is about 1");
	EXPECT_TRUE(Report && Report->Link == ELink::Person && Report->LinkId == 0, "it points at the player");
	EXPECT_TRUE(Report && Report->Minute == At(1, 9), "it is dated when it happened");
	DepositCash(Money, Setup(), Dollars(2000), Signals);
	EXPECT_TRUE(Count(Signals, ESignal::LargeCashReport) == 2, "a further deposit on a reported day is reported too");
	Report = Last(Signals, ESignal::LargeCashReport);
	EXPECT_TRUE(Report && Report->AmountCents == Dollars(2000) && Report->Size == Limits(Dollars(2000)), "for that deposit alone, so nothing counts twice");
	EXPECT_TRUE(Count(Signals, ESignal::StructuringFlag) == 0, "a reported day isn't a split deposit");
	EXPECT_TRUE(Money.Bank == Limit + Dollars(2001), "every deposit is in the bank: " + Cash(Money.Bank));

	Advance(Money, At(2, 9));
	DepositCash(Money, Setup(), Limit + Dollars(500), Signals);
	EXPECT_TRUE(Count(Signals, ESignal::LargeCashReport) == 3, "a new day over the limit is a new report");
	Report = Last(Signals, ESignal::LargeCashReport);
	EXPECT_TRUE(Report && Report->Size == Limits(Limit + Dollars(500)), "sized by that day's money only");
	EXPECT_TRUE(DepositCash(Money, Setup(), 0, Signals) == EResult::BadAmount, "a deposit of nothing is refused");
}

SIM_TEST("the bank's reports add up to the day's money however the day is cut up: a small first deposit over the line doesn't lock in a small report")
{
	const FCents Limit = Setup().Laws.CashDepositReportLimit;
	const FCents All = Limit * 27;
	const auto Reported = [](const std::vector<FCents>& Parts)
	{
		FMoney Money = NewPlayer();
		FSignals Signals;
		for (const FCents Part : Parts)
		{
			DepositCash(Money, Setup(), Part, Signals);
		}
		double Size = 0.0;
		for (const FSignal& Fact : Signals)
		{
			Size += Fact.Signal == ESignal::LargeCashReport ? static_cast<double>(Fact.Size) : 0.0;
		}
		return Size;
	};
	EXPECT_TRUE(std::fabs(Reported({ All }) - 27.0) < 0.001, "27 limits in one go: " + std::to_string(Reported({ All })));
	EXPECT_TRUE(std::fabs(Reported({ Limit + Dollars(1), All - Limit - Dollars(1) }) - 27.0) < 0.001, "the same with a dollar over the line going in first");
	EXPECT_TRUE(std::fabs(Reported({ Limit, All - Limit }) - 27.0) < 0.001, "the same with exactly the limit going in first");
	EXPECT_TRUE(std::fabs(Reported(std::vector<FCents>(30, All / 30)) - 27.0) < 0.001, "and in 30 pieces on one day");
}

SIM_TEST("splitting deposits so no day goes over the limit sets off a structuring flag, while the same money in one deposit is only reported")
{
	const FCents Limit = Setup().Laws.CashDepositReportLimit;
	const FCents Part = Limit * 3 / 10;

	FMoney Split = NewPlayer();
	FSignals SplitSignals;
	for (int Day = 1; Day <= 4; ++Day)
	{
		Advance(Split, At(Day, 10));
		DepositCash(Split, Setup(), Part, SplitSignals);
		EXPECT_TRUE(Count(SplitSignals, ESignal::StructuringFlag) == (Day == 4 ? 1 : 0),
			"day " + std::to_string(Day) + ": the flag comes when the parts add up to more than the limit");
	}
	EXPECT_TRUE(Count(SplitSignals, ESignal::LargeCashReport) == 0, "no single day was over the limit");
	const FSignal* Flag = Last(SplitSignals, ESignal::StructuringFlag);
	EXPECT_TRUE(Flag && Flag->AmountCents == Part * 4 && Flag->Size == 1.f, "the flag carries the split total");
	Advance(Split, At(5, 10));
	DepositCash(Split, Setup(), Part, SplitSignals);
	EXPECT_TRUE(Count(SplitSignals, ESignal::StructuringFlag) == 1, "deposits already in a flag don't count again: the next one starts a new count");

	FMoney Whole = NewPlayer();
	FSignals WholeSignals;
	DepositCash(Whole, Setup(), Part * 4, WholeSignals);
	EXPECT_TRUE(Count(WholeSignals, ESignal::LargeCashReport) == 1 && Count(WholeSignals, ESignal::StructuringFlag) == 0,
		"the same money in one deposit is one large cash report and no flag: splitting is the trap");

	// The check looks back over the law's window from DT_MoneyLaws.
	const int WindowDays = Setup().Laws.StructuringWindowHours / 24;
	FMoney Apart = NewPlayer();
	FSignals ApartSignals;
	DepositCash(Apart, Setup(), Limit * 6 / 10, ApartSignals);
	Advance(Apart, At(1 + WindowDays + 1, 10));
	DepositCash(Apart, Setup(), Limit * 6 / 10, ApartSignals);
	EXPECT_TRUE(Count(ApartSignals, ESignal::StructuringFlag) == 0, "deposits further apart than the window are judged separately");
	FMoney Close = NewPlayer();
	FSignals CloseSignals;
	DepositCash(Close, Setup(), Limit * 6 / 10, CloseSignals);
	Advance(Close, At(WindowDays, 10));
	DepositCash(Close, Setup(), Limit * 6 / 10, CloseSignals);
	EXPECT_TRUE(Count(CloseSignals, ESignal::StructuringFlag) == 1, "inside the window they add up");
}

SIM_TEST("cash payments to a seller who reports add up within the related-payment window and send a big cash purchase report")
{
	const FCents Limit = Setup().Laws.CashPurchaseReportLimit;
	const int Hours = Setup().Laws.RelatedPaymentHours;
	FMoney Money = NewPlayer(Limit * 3);
	FSignals Signals;
	const auto Pay = [&Money, &Signals](FCents Amount, int Seller, bool bReports, bool bVisible)
	{
		FCashPurchase Purchase;
		Purchase.Amount = Amount;
		Purchase.Seller = Seller;
		Purchase.bSellerReports = bReports;
		Purchase.bVisible = bVisible;
		return PayCash(Money, Setup(), Purchase, Signals);
	};

	Pay(Limit * 6 / 10, 1, true, true); // a down payment at the car dealer...
	Advance(Money, Money.Minute + 2 * MinutesPerHour);
	Pay(Limit * 6 / 10, 1, true, true); // ...and the rest the same afternoon
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 1, "related payments to one seller add up: one report");
	const FSignal* Report = Last(Signals, ESignal::BigCashPurchase);
	EXPECT_TRUE(Report && Report->AmountCents == Limit * 12 / 10, "the report carries both payments");

	Pay(Limit * 6 / 10, 2, true, false);
	Pay(Limit * 6 / 10, 3, true, false);
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 1, "payments to two different sellers don't add up");

	Pay(Limit * 6 / 10, 4, true, false);
	Advance(Money, Money.Minute + (Hours + 1) * MinutesPerHour);
	Pay(Limit * 6 / 10, 4, true, false);
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 1, "payments further apart than the window aren't related");

	Pay(Limit * 2, -1, false, false);
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 1, "a seller who doesn't report sends nothing");
	Pay(Limit + Dollars(1), -1, true, false);
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 2, "one payment over the limit to a reporting seller is reported alone");

	const FCents BankBefore = Money.Bank;
	EXPECT_TRUE(PayFromBank(Money, Setup(), Limit * 2) == EResult::Done, "clean money pays");
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 2 && Money.Bank == BankBefore - Limit * 2, "paying from the bank sends nothing");
	EXPECT_TRUE(PayFromBank(Money, Setup(), Money.Bank + 1) == EResult::NotEnoughMoney, "the bank can't pay more than it holds");
	EXPECT_TRUE(Pay(0, 1, true, true) == EResult::BadAmount, "a payment of nothing is refused");
	EXPECT_TRUE(CoverMeter(Money, Setup()).Visible == Limit * 12 / 10, "only the visible payments (the car) count against Cover");
}

SIM_TEST("the cash machine moves clean money to the jar, cent for cent, and putting it back is a deposit like any other")
{
	FMoney Money = NewMoney(Setup(), At(1, 7));
	Money.Bank = Dollars(500);
	const FCents Cover = CoverMeter(Money, Setup()).Visible;
	FCents Jar = Dollars(12);
	EXPECT_TRUE(TakeOutCash(Money, Setup(), Dollars(160), Jar) == EResult::Done, "the rent comes out");
	EXPECT_TRUE(Jar == Dollars(172) && Money.Bank == Dollars(340), "what leaves the bank is in the jar");
	EXPECT_TRUE(CoverMeter(Money, Setup()).Visible == Cover, "taking it out needs no explaining");
	EXPECT_TRUE(TakeOutCash(Money, Setup(), Dollars(341), Jar) == EResult::NotEnoughMoney, "no more than the bank holds");
	EXPECT_TRUE(TakeOutCash(Money, Setup(), 0, Jar) == EResult::BadAmount && TakeOutCash(Money, Setup(), -Dollars(5), Jar) == EResult::BadAmount, "and nothing isn't an amount");
	EXPECT_TRUE(Jar == Dollars(172) && Money.Bank == Dollars(340), "a refusal moves nothing");

	FSignals Signals;
	EXPECT_TRUE(DepositCash(Money, Setup(), Dollars(160), Signals) == EResult::Done, "it can go back");
	EXPECT_TRUE(CoverMeter(Money, Setup()).Visible > Cover, "but that's a deposit, and has to be explained again");
}

SIM_TEST("a front's believable takings are the least of its capacity, its supplies and its customers, and capacity grows with hours and machines")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(100000));
	EXPECT_TRUE(Front == 0, "the first front is front 0");

	FFrontLimit Limit = FrontLimit(Money, Setup(), Front);
	EXPECT_TRUE(Limit.Capacity == Row.TypicalWeeklySales, "at the standard hours and machines, capacity is the typical week: " + Cash(Limit.Capacity));
	EXPECT_TRUE(Limit.SupplySupport == 0 && Limit.TrafficSupport == 0 && Limit.Room == 0, "no extra supplies and no customers yet: no room");

	const FCents Real = Row.TypicalWeeklySales / 2;
	RecordRealSales(Money, Setup(), Front, Real);
	BuySupplies(Money, Setup(), Front, Row.TypicalWeeklySales / 4);
	Limit = FrontLimit(Money, Setup(), Front);
	const FCents Traffic = static_cast<FCents>(std::llround(static_cast<double>(Real) * (100.0 + Row.UncountedTradePercent) / 100.0));
	const FCents Supplied = Real + static_cast<FCents>(std::llround(static_cast<double>(Row.TypicalWeeklySales / 4) * 100.0 / Row.SupplyCostPercent));
	EXPECT_TRUE(Limit.TrafficSupport == Traffic, "customers seen plus uncounted trade: " + Cash(Limit.TrafficSupport));
	EXPECT_TRUE(Limit.SupplySupport == Supplied, "real sales plus what the extra supplies could make: " + Cash(Limit.SupplySupport));
	const FCents Least = std::min(Limit.Capacity, std::min(Supplied, Traffic));
	EXPECT_TRUE(Limit.Believable == Least, "believable is the least of the three");
	EXPECT_TRUE(Limit.Room == Limit.Believable - Real, "the room is what's left over real sales: " + Cash(Limit.Room));

	EXPECT_TRUE(SetOpenHours(Money, Setup(), Front, HoursPerWeek) == EResult::Done, "open all hours");
	const FCents AllHours = static_cast<FCents>(std::llround(static_cast<double>(Row.TypicalWeeklySales) * HoursPerWeek / Row.StandardOpenHoursPerWeek));
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Capacity == AllHours, "more hours, more it could sell: " + Cash(FrontLimit(Money, Setup(), Front).Capacity));
	SetOpenHours(Money, Setup(), Front, Row.StandardOpenHoursPerWeek);
	const int Extra = Row.MaxMachines - Row.StandardMachines;
	EXPECT_TRUE(BuyMachines(Money, Setup(), Front, Extra) == EResult::Done, "machines up to what the building fits");
	const FCents MoreMachines = static_cast<FCents>(std::llround(static_cast<double>(Row.TypicalWeeklySales) * Row.MaxMachines / Row.StandardMachines));
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Capacity == MoreMachines, "more machines, more it could sell");
	EXPECT_TRUE(Money.Bank == Dollars(100000) - Row.TypicalWeeklySales / 4 - Row.MachinePrice * Extra, "supplies and machines came out of the bank");
}

SIM_TEST("cash through the till up to the room blends in: the books add up, profit is taxed, and the rest is clean pay that raises Cover")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(5000));
	const FCents Real = Row.TypicalWeeklySales * 6 / 10;
	RecordRealSales(Money, Setup(), Front, Real);
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Room == 0, "real customers' own supplies make no room: washing needs extra supplies");
	const FCents Extra = static_cast<FCents>(std::llround(static_cast<double>(Row.TypicalWeeklySales) * Row.SupplyCostPercent / 100.0));
	BuySupplies(Money, Setup(), Front, Extra);
	const FCents Room = FrontLimit(Money, Setup(), Front).Room;
	EXPECT_GT(Room, 0, "a busy laundromat with extra supplies to match has room");
	EXPECT_TRUE(PutCashThroughTill(Money, Setup(), Front, Room) == EResult::Done, "cash goes through the till");
	const FCents BankBefore = Money.Bank;

	FSignals Signals;
	FEvents Events;
	AdvanceTo(Money, Setup(), Money.NextBooksMinute, Signals, Events);
	const FBooks& Books = Money.Fronts[0].LastWeek;
	EXPECT_TRUE(Count(Signals, ESignal::FrontDoesntAddUp) == 0, "cash up to the room doesn't stand out");
	EXPECT_TRUE(Books.Reported == Real + Room && Books.Reported == Books.Believable, "declared: real sales plus the cash, right at the line");
	const FCents CustomerSupplies = static_cast<FCents>(std::llround(static_cast<double>(Real) * Row.SupplyCostPercent / 100.0));
	EXPECT_TRUE(Books.CustomerSupplies == CustomerSupplies, "real customers' supplies are paid from the takings: " + Cash(Books.CustomerSupplies));
	EXPECT_TRUE(Books.Profit == Books.Reported - CustomerSupplies - Extra - Row.WeeklyFixedCosts,
		"profit is sales less every supply and the fixed costs: " + Cash(Books.Profit));
	const FCents Tax = static_cast<FCents>(std::llround(static_cast<double>(Books.Profit) * Setup().Laws.IncomeTaxPercent / 100.0));
	EXPECT_TRUE(Books.Tax == Tax, "tax is the law's share of the profit: " + Cash(Books.Tax));
	EXPECT_TRUE(Money.Bank - BankBefore == Books.Reported - CustomerSupplies - Row.WeeklyFixedCosts - Tax,
		"the week's takings less customers' supplies, fixed costs and tax land in the bank");
	EXPECT_TRUE(Books.PaidToOwner == Money.Bank - BankBefore && Books.DebtAfter == 0, "the ledger says what was paid");

	const FCoverMeter Meter = CoverMeter(Money, Setup());
	EXPECT_TRUE(Meter.Explained == Setup().Rules.BaseCoverPerMonth + Books.Profit - Tax,
		"Cover is the base plus the taxed profit: " + Cash(Meter.Explained));
	EXPECT_TRUE(Money.Fronts[0].ThisWeek.RealSales == 0 && Money.Fronts[0].ThisWeek.ClosedAt == Money.Minute, "a fresh week opens");
	EXPECT_TRUE(Events.size() == 2 && Events[0].Type == EEventType::BooksClosed && Events[1].Type == EEventType::CoverChecked,
		"the books close, then Cover is checked");
}

SIM_TEST("cash beyond the room makes the books not add up: the front sends FrontDoesntAddUp, sized by the gap over what it can explain")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(5000));
	RecordRealSales(Money, Setup(), Front, Row.TypicalWeeklySales / 2);
	BuySupplies(Money, Setup(), Front, Row.TypicalWeeklySales / 4);
	const FFrontLimit Limit = FrontLimit(Money, Setup(), Front);
	const FCents Over = Dollars(500);
	PutCashThroughTill(Money, Setup(), Front, Limit.Room + Over);
	FSignals Signals;
	Advance(Money, Money.NextBooksMinute, Signals);
	const FSignal* Gap = Last(Signals, ESignal::FrontDoesntAddUp);
	EXPECT_TRUE(Gap != nullptr, "the books don't add up");
	EXPECT_TRUE(Gap && Gap->AmountCents == Over, "the gap is what went past the line: " + Cash(Gap ? Gap->AmountCents : 0));
	const float Share = static_cast<float>(static_cast<double>(Over) / static_cast<double>(Limit.Believable));
	EXPECT_TRUE(Gap && std::fabs(Gap->Size - Share) < 1e-5f, "Size is the gap as a share of the believable takings");
	EXPECT_TRUE(Gap && Gap->Link == ELink::Front && Gap->LinkId == Front, "it points at the front");
	EXPECT_TRUE(Money.Fronts[0].LastWeek.Tax > 0, "the overreported week is still taxed as declared");
}

SIM_TEST("a front with no customers can wash nothing: its room is zero, and any cash through its till stands out (#27)")
{
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(5000));
	BuySupplies(Money, Setup(), Front, Dollars(2000));
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Room == 0, "plenty of supplies, no customers: no room");
	PutCashThroughTill(Money, Setup(), Front, Dollars(100));
	FSignals Signals;
	Advance(Money, Money.NextBooksMinute, Signals);
	const FSignal* Gap = Last(Signals, ESignal::FrontDoesntAddUp);
	EXPECT_TRUE(Gap && Gap->Size == MaxGapShare, "a front that can explain nothing sends the largest size");
}

SIM_TEST("a front can only wash what it could earn: over 300 random weeks, cash up to the room never stands out and a dollar more always does (#27)")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(10000000));
	std::uint64_t State = 12345;
	const auto Random = [&State](double Most)
	{
		State = State * 6364136223846793005ull + 1442695040888963407ull;
		return Most * static_cast<double>(State >> 11) / static_cast<double>(1ull << 53);
	};
	int Bad = 0;
	int Washed = 0;
	for (int Week = 0; Week < 300; ++Week)
	{
		SetOpenHours(Money, Setup(), Front, 1 + static_cast<int>(Random(HoursPerWeek - 1)));
		const FCents Real = static_cast<FCents>(Random(1.5 * static_cast<double>(Row.TypicalWeeklySales)));
		const FCents Supplies = static_cast<FCents>(Random(0.5 * static_cast<double>(Row.TypicalWeeklySales)));
		if (Real > 0)
		{
			RecordRealSales(Money, Setup(), Front, Real);
		}
		if (Supplies > 0)
		{
			BuySupplies(Money, Setup(), Front, Supplies);
		}
		const bool bOneDollarMore = Week % 2 == 1;
		const FCents Room = FrontLimit(Money, Setup(), Front).Room;
		const FCents Cash = Room + (bOneDollarMore ? Dollars(1) : 0);
		if (Cash > 0)
		{
			PutCashThroughTill(Money, Setup(), Front, Cash);
		}
		Washed += Room > 0 ? 1 : 0;
		FSignals Signals;
		Advance(Money, Money.NextBooksMinute, Signals);
		const bool bStoodOut = Count(Signals, ESignal::FrontDoesntAddUp) == 1;
		Bad += bStoodOut != bOneDollarMore ? 1 : 0;
		Bad += Money.Fronts[0].LastWeek.Reported > Money.Fronts[0].LastWeek.Believable + (bOneDollarMore ? Dollars(1) : 0) ? 1 : 0;
	}
	EXPECT_TRUE(Bad == 0, std::to_string(Bad) + " weeks broke the line");
	EXPECT_GT(Washed, 100, "most random weeks had room to wash something");
}

SIM_TEST("a losing week is paid from the bank, what the bank can't cover becomes debt, and the next profits pay the debt off first")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Row.WeeklyFixedCosts / 2);
	Advance(Money, Money.NextBooksMinute); // a week with no customers
	const FBooks& Empty = Money.Fronts[0].LastWeek;
	EXPECT_TRUE(Empty.Profit == -Row.WeeklyFixedCosts && Empty.Tax == 0, "an empty week loses its fixed costs, untaxed");
	EXPECT_TRUE(Empty.OwnerPaidIn == Row.WeeklyFixedCosts / 2 && Money.Bank == 0, "the owner pays what the bank holds");
	EXPECT_TRUE(Money.Fronts[0].Debt == Row.WeeklyFixedCosts - Row.WeeklyFixedCosts / 2, "the rest is debt: " + Cash(Money.Fronts[0].Debt));

	RecordRealSales(Money, Setup(), Front, Row.TypicalWeeklySales);
	Advance(Money, Money.NextBooksMinute);
	const FBooks& Good = Money.Fronts[0].LastWeek;
	const FCents Net = Good.Reported - Good.CustomerSupplies - Good.FixedCosts - Good.Tax;
	EXPECT_TRUE(Good.DebtAfter == 0 && Money.Fronts[0].Debt == 0, "a good week pays the debt off");
	EXPECT_TRUE(Good.PaidToOwner == Net - (Row.WeeklyFixedCosts - Row.WeeklyFixedCosts / 2), "the owner gets what's left after the debt");
	EXPECT_TRUE(Money.Bank == Good.PaidToOwner, "and only that reaches the bank");
}

SIM_TEST("opening late costs an attendant's wage for every extra hour, and a new card on the door counts from the next week (#96)")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(100000));
	EXPECT_GT(Row.ExtraHourCost, 0, "an extra hour costs something");
	Advance(Money, Money.NextBooksMinute - 1);
	EXPECT_TRUE(SetOpenHours(Money, Setup(), Front, HoursPerWeek) == EResult::Done, "around the clock, a minute before the books close");
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Capacity == Row.TypicalWeeklySales && Money.Fronts[0].OpenHoursPerWeek == Row.StandardOpenHoursPerWeek,
		"does nothing for this week");
	Advance(Money, Money.NextBooksMinute);
	EXPECT_TRUE(Money.Fronts[0].LastWeek.FixedCosts == Row.WeeklyFixedCosts, "and costs nothing in it");
	EXPECT_TRUE(Money.Fronts[0].OpenHoursPerWeek == HoursPerWeek && Money.Fronts[0].NextOpenHours == 0, "the new week has the new hours");

	Advance(Money, Money.NextBooksMinute - 1);
	SetOpenHours(Money, Setup(), Front, Row.StandardOpenHoursPerWeek);
	Advance(Money, Money.NextBooksMinute);
	EXPECT_TRUE(Money.Fronts[0].LastWeek.FixedCosts == Row.WeeklyFixedCosts + Row.ExtraHourCost * (HoursPerWeek - Row.StandardOpenHoursPerWeek),
		"every hour past the usual ones is paid for, even if the card changes back at the last minute: " + Cash(Money.Fronts[0].LastWeek.FixedCosts));
	Advance(Money, Money.NextBooksMinute);
	EXPECT_TRUE(Money.Fronts[0].LastWeek.FixedCosts == Row.WeeklyFixedCosts, "back at the usual hours, back to the usual costs");

	Advance(Money, Money.Minute + 60);
	SetOpenHours(Money, Setup(), Front, 40);
	SetOpenHours(Money, Setup(), Front, Row.StandardOpenHoursPerWeek);
	EXPECT_TRUE(Money.Fronts[0].NextOpenHours == 0, "changing your mind leaves the hours alone");
	SetOpenHours(Money, Setup(), Front, 40);
	Advance(Money, Money.NextBooksMinute);
	Advance(Money, Money.NextBooksMinute);
	EXPECT_TRUE(Money.Fronts[0].LastWeek.FixedCosts == Row.WeeklyFixedCosts, "shorter hours don't make the rent cheaper");

	// The issue's sum: a shop that hides all it can, open all week or at the usual hours.
	const auto Leaves = [&Row](int Hours)
	{
		int Shop = -1;
		FMoney Week = WithLaundromat(Shop, Dollars(100000));
		Advance(Week, Week.NextBooksMinute);
		SetOpenHours(Week, Setup(), Shop, Hours);
		const FCents Before = Week.Bank;
		RecordRealSales(Week, Setup(), Shop, Row.TypicalWeeklySales);
		const FFrontLimit Limit = FrontLimit(Week, Setup(), Shop);
		const FCents Hides = std::min(Limit.Capacity, Limit.TrafficSupport) - Row.TypicalWeeklySales;
		if (Hides > 0)
		{
			BuySupplies(Week, Setup(), Shop, static_cast<FCents>(static_cast<double>(Hides) * Row.SupplyCostPercent / 100.0));
		}
		PutCashThroughTill(Week, Setup(), Shop, FrontLimit(Week, Setup(), Shop).Room);
		Advance(Week, Week.NextBooksMinute);
		return Week.Bank - Before;
	};
	EXPECT_LT(Leaves(HoursPerWeek), Leaves(Row.StandardOpenHoursPerWeek), "even a full shop does worse open all night");
}

SIM_TEST("the first week's capacity and fixed costs count only the days the front was owned")
{
	const FFrontType& Row = LaundromatRow();
	FMoney Money = NewPlayer(Row.Price + Dollars(5000));
	Advance(Money, At(4, 7));
	int Front = -1;
	EXPECT_TRUE(BuyFront(Money, Setup(), Laundromat(), Front) == EResult::Done, "bought on day 4");
	const FMinute Close = Money.NextBooksMinute;
	const double Share = static_cast<double>(Close - At(4, 7)) / static_cast<double>(DaysPerWeek * MinutesPerDay);
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Capacity == static_cast<FCents>(std::llround(static_cast<double>(Row.TypicalWeeklySales) * Share)),
		"a short first week can sell less");
	Advance(Money, Close);
	EXPECT_TRUE(Money.Fronts[0].LastWeek.FixedCosts == static_cast<FCents>(std::llround(static_cast<double>(Row.WeeklyFixedCosts) * Share)),
		"and pays its share of a week's fixed costs: " + Cash(Money.Fronts[0].LastWeek.FixedCosts));
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Capacity == Row.TypicalWeeklySales, "every later week is a full one");
}

SIM_TEST("the books close every week on BooksDay at BooksHour, and a night's sleep in one jump closes the same weeks as ticking every hour")
{
	const FFrontType& Row = LaundromatRow();
	const auto Play = [&Row](bool bHourly)
	{
		FMoney Money = NewPlayer(Row.Price + Dollars(20000));
		int Front = -1;
		BuyFront(Money, Setup(), Laundromat(), Front);
		FSignals Signals;
		FEvents Events;
		for (int Day = 1; Day <= 35; ++Day)
		{
			RecordRealSales(Money, Setup(), Front, Row.TypicalWeeklySales / 7);
			if (bHourly)
			{
				for (int Hour = 1; Hour <= 24; ++Hour)
				{
					AdvanceTo(Money, Setup(), At(Day, 7) + Hour * MinutesPerHour, Signals, Events);
				}
			}
			else
			{
				AdvanceTo(Money, Setup(), At(Day + 1, 7), Signals, Events);
			}
		}
		return std::make_pair(Money, Events);
	};
	const auto [Hourly, HourlyEvents] = Play(true);
	const auto [Jumps, JumpEvents] = Play(false);
	int Closed = 0;
	FMinute Previous = -1;
	for (const FEvent& Event : HourlyEvents)
	{
		if (Event.Type != EEventType::BooksClosed)
		{
			continue;
		}
		++Closed;
		EXPECT_TRUE(WeekdayOf(Setup().Rules, DayOf(Event.Minute)) == Setup().Rules.BooksDay, "on the books day");
		EXPECT_TRUE(Event.Minute % MinutesPerDay == Setup().Rules.BooksHour * MinutesPerHour, "at the books hour");
		EXPECT_TRUE(Previous < 0 || Event.Minute - Previous == DaysPerWeek * MinutesPerDay, "a week apart");
		Previous = Event.Minute;
	}
	EXPECT_TRUE(Closed == 5, "five weeks close in 35 days: " + std::to_string(Closed));
	EXPECT_TRUE(Hourly.Bank == Jumps.Bank && HourlyEvents.size() == JumpEvents.size(), "jumping a night gives the same books as ticking hourly");
}

SIM_TEST("the Cover meter: green within Cover, amber up to CoverAmberPercent over, red beyond, and a weekly LifestyleGap while the gap lasts")
{
	const FCents Cover = Setup().Rules.BaseCoverPerMonth;
	const float Amber = Setup().Rules.CoverAmberPercent / 100.f;
	FMoney Money = NewPlayer();
	FSignals Signals;
	FCashPurchase Spend;
	Spend.bVisible = true;
	const auto Buy = [&Money, &Signals, &Spend](FCents Amount)
	{
		Spend.Amount = Amount;
		PayCash(Money, Setup(), Spend, Signals);
	};
	Buy(Cover * 9 / 10);
	EXPECT_TRUE(CoverMeter(Money, Setup()).Band == ECoverBand::Green, "spending within Cover is green");
	Buy(static_cast<FCents>(static_cast<double>(Cover) * (0.1 + Amber / 2.0)));
	EXPECT_TRUE(CoverMeter(Money, Setup()).Band == ECoverBand::Amber, "a little over is amber");
	Buy(static_cast<FCents>(static_cast<double>(Cover) * Amber));
	const FCoverMeter Red = CoverMeter(Money, Setup());
	EXPECT_TRUE(Red.Band == ECoverBand::Red, "further over is red");
	EXPECT_TRUE(Red.Gap == Red.Visible - Red.Explained && std::fabs(Red.GapShare - static_cast<float>(static_cast<double>(Red.Gap) / static_cast<double>(Cover))) < 1e-5f,
		"the gap share is the gap over what Cover explains");

	Advance(Money, At(40, 7), Signals);
	int Weeks = 0;
	FMinute LastGap = 0;
	for (const FSignal& Fact : Signals)
	{
		if (Fact.Signal == ESignal::LifestyleGap)
		{
			++Weeks;
			LastGap = Fact.Minute;
			EXPECT_TRUE(Fact.Link == ELink::Person && Fact.AmountCents == Red.Gap, "each week's signal carries the gap");
			EXPECT_TRUE(std::fabs(Fact.Size - Red.GapShare) < 1e-5f, "sized by the gap share");
		}
	}
	EXPECT_TRUE(Weeks == 4, "one signal a week while the spending is within the last 30 days: " + std::to_string(Weeks));
	EXPECT_TRUE(LastGap < At(1, 7) + DaysPerMonth * MinutesPerDay, "no signal once the spending is a month old");
	EXPECT_TRUE(CoverMeter(Money, Setup()).Band == ECoverBand::Green, "a month later the meter is green again");

	FMoney Deposits = NewPlayer();
	FSignals Quiet;
	DepositCash(Deposits, Setup(), Cover * 2, Quiet);
	EXPECT_TRUE(CoverMeter(Deposits, Setup()).Visible == Cover * 2, "cash deposits count against Cover too");
}

SIM_TEST("buying a front and machines needs clean money in the bank, and the building only fits so many machines")
{
	const FFrontType& Row = LaundromatRow();
	FMoney Money = NewPlayer(Row.Price - 1);
	int Front = -1;
	EXPECT_TRUE(BuyFront(Money, Setup(), Laundromat(), Front) == EResult::NotEnoughMoney && Front == -1, "a cent short buys nothing");
	EXPECT_TRUE(BuyFront(Money, Setup(), 99, Front) == EResult::NoSuchFront, "no such front type");
	Money.Bank = Row.Price;
	EXPECT_TRUE(BuyFront(Money, Setup(), Laundromat(), Front) == EResult::Done && Money.Bank == 0, "the price comes out of the bank");
	EXPECT_TRUE(Money.Fronts[0].Machines == Row.StandardMachines && Money.Fronts[0].OpenHoursPerWeek == Row.StandardOpenHoursPerWeek,
		"it comes with the standard machines and hours");
	EXPECT_TRUE(BuyMachines(Money, Setup(), Front, 1) == EResult::NotEnoughMoney, "machines cost clean money");
	Money.Bank = Row.MachinePrice * 100;
	EXPECT_TRUE(BuyMachines(Money, Setup(), Front, Row.MaxMachines - Row.StandardMachines + 1) == EResult::NoRoom, "the building fits only so many");
	EXPECT_TRUE(BuyMachines(Money, Setup(), Front, std::numeric_limits<int>::max()) == EResult::NoRoom && Money.Fronts[0].Machines == Row.StandardMachines,
		"two billion machines don't fit either, however the sum comes out");
	EXPECT_TRUE(BuyMachines(Money, Setup(), Front, 0) == EResult::BadAmount, "zero machines is no purchase");
	EXPECT_TRUE(SetOpenHours(Money, Setup(), Front, HoursPerWeek + 1) == EResult::BadAmount && SetOpenHours(Money, Setup(), Front, 0) == EResult::BadAmount,
		"a week has 1 to 168 opening hours");
	EXPECT_TRUE(RecordRealSales(Money, Setup(), 7, Dollars(10)) == EResult::NoSuchFront, "no front 7");
	EXPECT_TRUE(BuySupplies(Money, Setup(), Front, Money.Bank + 1) == EResult::NotEnoughMoney, "supplies are paid from the bank");
	Money.Bank = Row.MachinePrice;
	EXPECT_TRUE(BuyMachines(Money, Setup(), Front, 1) == EResult::Done && Money.Bank == 0, "the last dollar buys a machine");
	Money.Bank = Dollars(40);
	EXPECT_TRUE(BuySupplies(Money, Setup(), Front, Dollars(40)) == EResult::Done && Money.Bank == 0, "or supplies");
	Money.Bank = Dollars(40);
	EXPECT_TRUE(PayFromBank(Money, Setup(), Dollars(40)) == EResult::Done && Money.Bank == 0, "or anything else");
}

SIM_TEST("a day or a payment that was already reported isn't held against the player a second time")
{
	const FLaws& Laws = Setup().Laws;
	FMoney Money = NewPlayer();
	FSignals Signals;
	DepositCash(Money, Setup(), Laws.CashDepositReportLimit * 6 / 10, Signals);
	DepositCash(Money, Setup(), Laws.CashDepositReportLimit * 6 / 10, Signals);
	EXPECT_TRUE(Count(Signals, ESignal::LargeCashReport) == 1, "the day is reported");
	Advance(Money, At(2, 9));
	DepositCash(Money, Setup(), Laws.CashDepositReportLimit * 6 / 10, Signals);
	EXPECT_TRUE(Count(Signals, ESignal::StructuringFlag) == 0, "so nothing from it counts as split the next day");

	// Seller 0 is a real seller: only a number below 0 is nobody in particular.
	const auto Pay = [&Money, &Signals](FCents Amount)
	{
		FCashPurchase Purchase;
		Purchase.Amount = Amount;
		Purchase.Seller = 0;
		Purchase.bSellerReports = true;
		PayCash(Money, Setup(), Purchase, Signals);
	};
	Pay(Laws.CashPurchaseReportLimit / 2);
	Pay(Laws.CashPurchaseReportLimit - Laws.CashPurchaseReportLimit / 2);
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 0, "payments of exactly the limit aren't over it");
	Pay(Dollars(1));
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 1, "a dollar more is");
	Pay(Dollars(1));
	EXPECT_TRUE(Count(Signals, ESignal::BigCashPurchase) == 1, "and the next dollar doesn't report the same payments again");
}

SIM_TEST("a new player's money starts on their first morning with the table's starting bank, and day 7 of a week that began on Monday is a Sunday")
{
	FSetup Rich = Setup();
	Rich.Rules.StartingBank = Dollars(1234);
	Rich.Rules.StartDayOfWeek = EWeekday::Monday;
	Rich.Rules.BooksDay = EWeekday::Sunday;
	Rich.Rules.BooksHour = 23;
	const FMoney Money = NewMoney(Rich, At(1, 7));
	EXPECT_TRUE(Money.Bank == Dollars(1234) && Money.Minute == At(1, 7), "the bank and the clock");
	EXPECT_TRUE(WeekdayOf(Rich.Rules, 1) == EWeekday::Monday && WeekdayOf(Rich.Rules, 7) == EWeekday::Sunday && WeekdayOf(Rich.Rules, 8) == EWeekday::Monday,
		"the week runs Monday to Sunday");
	EXPECT_TRUE(Money.NextBooksMinute == At(7, 23), "so the first books close on day 7 at 11 p.m.");
}

SIM_TEST("the closed week's ledger says what each limit was and what's still owed, as the player saw it before closing")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(200));
	RecordRealSales(Money, Setup(), Front, Row.WeeklyFixedCosts / 4);
	BuySupplies(Money, Setup(), Front, Dollars(100));
	const FFrontLimit Seen = FrontLimit(Money, Setup(), Front);
	Advance(Money, Money.NextBooksMinute);
	const FBooks& Books = Money.Fronts[0].LastWeek;
	EXPECT_TRUE(Books.Capacity == Seen.Capacity && Books.SupplySupport == Seen.SupplySupport && Books.TrafficSupport == Seen.TrafficSupport
		&& Books.Believable == Seen.Believable, "the same limits");
	EXPECT_TRUE(Books.DebtAfter > 0 && Books.DebtAfter == Money.Fronts[0].Debt, "a bad week leaves a debt: " + Cash(Books.DebtAfter));
	EXPECT_TRUE(Books.ClosedAt == Money.Minute, "and the hour it closed");
}

SIM_TEST("a year of daily business keeps only the records some rule still looks at, so a save doesn't grow for ever")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(10000));
	FSignals Signals;
	for (int Day = 10; Day <= 375; ++Day)
	{
		Advance(Money, At(Day, 12), Signals);
		RecordRealSales(Money, Setup(), Front, Row.TypicalWeeklySales / 7);
		DepositCash(Money, Setup(), Dollars(10), Signals);
		FCashPurchase Dinner;
		Dinner.Amount = Dollars(20);
		Dinner.Seller = 5;
		Dinner.bSellerReports = true;
		Dinner.bVisible = true;
		PayCash(Money, Setup(), Dinner, Signals);
	}
	const size_t WindowDays = static_cast<size_t>(Setup().Laws.StructuringWindowHours / 24);
	EXPECT_TRUE(Money.Deposits.size() <= WindowDays + 1, "a deposit a day: " + std::to_string(Money.Deposits.size()) + " kept");
	EXPECT_TRUE(Money.Payments.size() <= static_cast<size_t>(Setup().Laws.RelatedPaymentHours / 24) + 1, "a payment a day: " + std::to_string(Money.Payments.size()) + " kept");
	EXPECT_TRUE(Money.Visible.size() <= 2 * (static_cast<size_t>(DaysPerMonth) + 1), "two things seen a day: " + std::to_string(Money.Visible.size()) + " kept");
	EXPECT_TRUE(Money.Salary.size() <= static_cast<size_t>(DaysPerMonth / DaysPerWeek) + 1, "a pay a week: " + std::to_string(Money.Salary.size()) + " kept");
}

SIM_TEST("the setup check names every money number that is out of its range, and passes the real tables")
{
	EXPECT_TRUE(ValidateSetup(Setup()).empty(), "the real tables pass");
	const auto Named = [](const char* Name, const auto& Break)
	{
		FSetup Broken = Setup();
		Break(Broken);
		const std::vector<std::string> Problems = ValidateSetup(Broken);
		EXPECT_TRUE(std::any_of(Problems.begin(), Problems.end(), [Name](const std::string& Problem) { return Problem.find(Name) != std::string::npos; }),
			std::string(Name) + " out of range is named");
	};
	constexpr FCents TooMuch = Dollars(100000001);
	for (const FCents Money : { FCents(-1), TooMuch })
	{
		Named("StartingBankUSD", [Money](FSetup& Broken) { Broken.Rules.StartingBank = Money; });
		Named("BaseCoverPerMonthUSD", [Money](FSetup& Broken) { Broken.Rules.BaseCoverPerMonth = Money; });
		Named("CashDepositReport AmountUSD", [Money](FSetup& Broken) { Broken.Laws.CashDepositReportLimit = Money; });
		Named("CashPurchaseReport AmountUSD", [Money](FSetup& Broken) { Broken.Laws.CashPurchaseReportLimit = Money; });
		Named("PriceUSD", [Money](FSetup& Broken) { Broken.FrontTypes[0].Price = Money; });
		Named("TypicalWeeklySalesUSD", [Money](FSetup& Broken) { Broken.FrontTypes[0].TypicalWeeklySales = Money; });
		Named("MachinePriceUSD", [Money](FSetup& Broken) { Broken.FrontTypes[0].MachinePrice = Money; });
		Named("WeeklyFixedCostsUSD", [Money](FSetup& Broken) { Broken.FrontTypes[0].WeeklyFixedCosts = Money; });
		Named("ExtraHourCostUSD", [Money](FSetup& Broken) { Broken.FrontTypes[0].ExtraHourCost = Money; });
	}
	for (const int Hours : { -1, 24 * 400 })
	{
		Named("BooksHour", [Hours](FSetup& Broken) { Broken.Rules.BooksHour = Hours; });
		Named("Structuring WindowHours", [Hours](FSetup& Broken) { Broken.Laws.StructuringWindowHours = Hours; });
		Named("CashPurchaseReport WindowHours", [Hours](FSetup& Broken) { Broken.Laws.RelatedPaymentHours = Hours; });
		Named("StandardOpenHoursPerWeek", [Hours](FSetup& Broken) { Broken.FrontTypes[0].StandardOpenHoursPerWeek = Hours; });
	}
	for (const float Percent : { -1.f, 1001.f, std::numeric_limits<float>::quiet_NaN() })
	{
		Named("CoverAmberPercent", [Percent](FSetup& Broken) { Broken.Rules.CoverAmberPercent = Percent; });
		Named("IncomeTax Percent", [Percent](FSetup& Broken) { Broken.Laws.IncomeTaxPercent = Percent; });
		Named("SupplyCostPercent", [Percent](FSetup& Broken) { Broken.FrontTypes[0].SupplyCostPercent = Percent; });
		Named("UncountedTradePercent", [Percent](FSetup& Broken) { Broken.FrontTypes[0].UncountedTradePercent = Percent; });
	}
	Named("BooksHour", [](FSetup& Broken) { Broken.Rules.BooksHour = 24; });
	Named("StandardMachines must", [](FSetup& Broken) { Broken.FrontTypes[0].StandardMachines = 0; });
	Named("MaxMachines", [](FSetup& Broken) { Broken.FrontTypes[0].MaxMachines = Broken.FrontTypes[0].StandardMachines - 1; });
	Named("at least one front type", [](FSetup& Broken) { Broken.FrontTypes.clear(); });
}

SIM_TEST("empty or nonsense money data can't crash the model, and the setup check names the mistakes")
{
	FSetup Broken;
	Broken.bEnabled = true;
	Broken.Rules.BooksHour = 30;
	Broken.Laws.IncomeTaxPercent = 150.f;
	Broken.Laws.StructuringWindowHours = 24;
	FFrontType Bad;
	Bad.Name = "Bad";
	Bad.StandardMachines = 5;
	Bad.MaxMachines = 2;
	Broken.FrontTypes.push_back(Bad);
	const std::vector<std::string> Problems = ValidateSetup(Broken);
	const auto Mentions = [&Problems](const char* Text)
	{
		for (const std::string& Problem : Problems)
		{
			if (Problem.find(Text) != std::string::npos)
			{
				return true;
			}
		}
		return false;
	};
	EXPECT_TRUE(Mentions("BooksHour"), "a books hour of 30 is named");
	EXPECT_TRUE(Mentions("IncomeTax"), "a tax of 150% is named");
	EXPECT_TRUE(Mentions("no limit to split deposits under"), "structuring without a report limit is named");
	EXPECT_TRUE(Mentions("MaxMachines"), "fewer machines than standard is named");
	EXPECT_TRUE(Mentions("TypicalWeeklySalesUSD"), "a front that sells nothing is named");

	// Run it anyway: nothing divides by zero or runs away.
	FMoney Money = NewMoney(Broken, 0);
	Money.Bank = Dollars(1000);
	int Front = -1;
	FSignals Signals;
	FEvents Events;
	BuyFront(Money, Broken, 0, Front);
	RecordRealSales(Money, Broken, Front, Dollars(10));
	PutCashThroughTill(Money, Broken, Front, Dollars(10));
	AdvanceTo(Money, Broken, At(30, 0), Signals, Events);
	EXPECT_TRUE(!Events.empty(), "the clock still runs");
}

SIM_TEST("tuning readout: a laundromat's first twelve weeks, washing up to its room each week, and how long a Broke start saves for one")
{
	const FFrontType& Row = LaundromatRow();
	// Two owners with the same customers: one washes cash up to the room each week,
	// one runs it straight. The difference in clean money is what washing keeps.
	int Front = -1;
	FMoney Washer = WithLaundromat(Front, Dollars(20000));
	FMoney Straight = WithLaundromat(Front, Dollars(20000));
	FCents TotalWashed = 0;
	int Flags = 0;
	std::printf("    week  real sales  extra supplies    washed  clean pay (washer)  clean pay (straight)\n");
	for (int Week = 1; Week <= 12; ++Week)
	{
		// Customers grow from 40% to 100% of a typical week. The washer buys extra
		// supplies for what the front could believably sell on top of them.
		const double Busy = 0.4 + 0.6 * static_cast<double>(Week - 1) / 11.0;
		const FCents Real = static_cast<FCents>(static_cast<double>(Row.TypicalWeeklySales) * Busy);
		const double OnTop = std::min(static_cast<double>(Row.TypicalWeeklySales),
			static_cast<double>(Real) * (100.0 + Row.UncountedTradePercent) / 100.0) - static_cast<double>(Real);
		const FCents Supplied = static_cast<FCents>(std::llround(std::max(0.0, OnTop) * Row.SupplyCostPercent / 100.0));
		FCents Washed = 0;
		for (FMoney* Owner : { &Washer, &Straight })
		{
			RecordRealSales(*Owner, Setup(), Front, Real);
			if (Owner == &Washer && Supplied > 0)
			{
				BuySupplies(*Owner, Setup(), Front, Supplied);
			}
			if (Owner == &Washer)
			{
				Washed = FrontLimit(Washer, Setup(), Front).Room;
				if (Washed > 0)
				{
					PutCashThroughTill(Washer, Setup(), Front, Washed);
				}
			}
			FSignals Signals;
			Advance(*Owner, Owner->NextBooksMinute, Signals);
			Flags += Count(Signals, ESignal::FrontDoesntAddUp);
		}
		TotalWashed += Washed;
		std::printf("    %4d  %10s  %14s  %8s  %18s  %20s\n", Week, Cash(Real).c_str(), Cash(Supplied).c_str(), Cash(Washed).c_str(),
			Cash(Washer.Fronts[0].LastWeek.Profit - Washer.Fronts[0].LastWeek.Tax).c_str(),
			Cash(Straight.Fronts[0].LastWeek.Profit - Straight.Fronts[0].LastWeek.Tax).c_str());
	}
	const FCents Kept = Washer.Bank - Straight.Bank;
	std::printf("    washed %s of dirty cash in 12 weeks; %s more clean money than running it straight: %.0f%% kept\n",
		Cash(TotalWashed).c_str(), Cash(Kept).c_str(), TotalWashed > 0 ? 100.0 * static_cast<double>(Kept) / static_cast<double>(TotalWashed) : 0.0);
	EXPECT_TRUE(Flags == 0, "washing up to the room never stands out");
	EXPECT_GT(TotalWashed, 0, "a growing laundromat has room to wash");
	EXPECT_LT(Kept, TotalWashed, "washing always costs something: tax and matching supplies");

	const FCents Cover = Setup().Rules.BaseCoverPerMonth;
	std::printf("    a Broke start that banks its whole Cover (%s a month) and spends no cash where people see needs %.1f months to take over a laundromat (%s)\n",
		Cash(Cover).c_str(), static_cast<double>(Row.Price) / static_cast<double>(std::max<FCents>(1, Cover)), Cash(Row.Price).c_str());
}

namespace
{
	namespace Econ = EconomySim;

	// A scripted one-room-demo player with stock to spare: accepts every order,
	// hands over the bag asked for and meets every haggle in the middle.
	Econ::FEvents React(Econ::FEconomy& Economy, const Econ::FSetup& Selling, const Econ::FEvents& Events)
	{
		Econ::FEvents Queue = Events;
		for (size_t Index = 0; Index < Queue.size(); ++Index)
		{
			const Econ::FEvent Event = Queue[Index];
			Econ::FEvents More;
			if (Event.Type == Econ::EEventType::OrderTexted)
			{
				Econ::AnswerOrder(Economy, Selling, Event.OrderId, true, More);
			}
			else if (Event.Type == Econ::EEventType::VisitorArrived)
			{
				const Econ::FOrder* Order = Econ::FindOrder(Economy, Event.OrderId);
				if (Order)
				{
					Econ::FBag Bag;
					Bag.Grams = Selling.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
					if (Econ::OfferBag(Economy, Selling, Event.OrderId, Bag, More) == Econ::EOfferResult::Haggling)
					{
						Econ::AnswerHaggle(Economy, Selling, Event.OrderId, Econ::EHaggleAnswer::MeetInMiddle, More);
					}
				}
			}
			Queue.insert(Queue.end(), More.begin(), More.end());
		}
		return Econ::FEvents(Queue.begin() + static_cast<std::ptrdiff_t>(Events.size()), Queue.end());
	}

	struct FDemoRun
	{
		std::string Economy; // every economy event and the end state, as text
		FMoney Money;
		int Signals = 0;
		int MoneyEvents = 0;
		FCents Deposited = 0;
	};

	// Plays 14 days of the demo's selling. With a money setup, every day's takings
	// and every bill are also handed to the money layer, the way the stage 3 slice
	// will: the night's cash banked, rent paid in cash to the landlord.
	FDemoRun PlayDemo(const Econ::FSetup& Selling, const FSetup* MoneySetup)
	{
		FDemoRun Run;
		Econ::FEvents Events;
		Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, 7, Events);
		if (MoneySetup)
		{
			Run.Money = NewMoney(*MoneySetup, Economy.Minute);
		}
		FSignals Signals;
		FEvents MoneyEvents;
		const auto Record = [&Run](const Econ::FEvents& List)
		{
			for (const Econ::FEvent& Event : List)
			{
				Run.Economy += std::to_string(static_cast<int>(Event.Type)) + "@" + std::to_string(Event.Minute) + ":" + std::to_string(Event.Amount)
					+ "," + std::to_string(Event.Customer) + "," + std::to_string(static_cast<int>(Event.Line)) + ";";
			}
		};
		Record(Events);
		const Econ::FMinute End = Econ::StartOfDay(15) + Selling.Rules.WakeUpHour * Econ::MinutesPerHour;
		while (Economy.Minute < End)
		{
			Events.clear();
			Econ::AdvanceTo(Economy, Selling, Economy.Minute + 10, Events);
			const Econ::FEvents Caused = React(Economy, Selling, Events);
			Record(Events);
			Record(Caused);
			if (!MoneySetup)
			{
				continue;
			}
			AdvanceTo(Run.Money, *MoneySetup, Economy.Minute, Signals, MoneyEvents);
			for (const Econ::FEvent& Event : Events)
			{
				if (Event.Type == Econ::EEventType::DayEnded && Economy.Yesterday.MoneyIn > 0)
				{
					DepositCash(Run.Money, *MoneySetup, Economy.Yesterday.MoneyIn, Signals);
					Run.Deposited += Economy.Yesterday.MoneyIn;
				}
				if (Event.Type == Econ::EEventType::BillPaid)
				{
					FCashPurchase Rent;
					Rent.Amount = Event.Amount;
					Rent.Seller = 0;
					Rent.bSellerReports = true;
					PayCash(Run.Money, *MoneySetup, Rent, Signals);
				}
			}
		}
		Run.Economy += "cash " + std::to_string(Economy.Cash) + " evicted " + std::to_string(Economy.bEvicted);
		Run.Signals = static_cast<int>(Signals.size());
		Run.MoneyEvents = static_cast<int>(MoneyEvents.size());
		return Run;
	}
}

SIM_TEST("the one-room demo plays exactly the same with the money layer attached: switched off it stays empty, and switched on it never touches the selling")
{
	// The selling model plays version one so far (bills by the unit, such as
	// electricity, come with version 2), so both demo presets' money setups ride
	// along on version one's selling.
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FLaunderingData Demo = SimTest::LoadLaunderingData(Root() + "/Data", Preset);
		const std::string Name = Preset;
		if (!Selling.Problems.empty() || !Demo.Problems.empty())
		{
			EXPECT_TRUE(false, Name + ": the demo's tables load cleanly");
			continue;
		}
		const FDemoRun Plain = PlayDemo(Selling.Setup, nullptr);
		const FDemoRun Attached = PlayDemo(Selling.Setup, &Demo.Setup);
		EXPECT_TRUE(Plain.Economy.size() > 200, Name + ": the scripted fortnight sells something");
		EXPECT_TRUE(Attached.Economy == Plain.Economy, Name + ": every text, knock, sale and rent day is the same");
		EXPECT_TRUE(Attached.Signals == 0 && Attached.MoneyEvents == 0, Name + ": no money signal and no books");
		EXPECT_TRUE(Snapshot(Attached.Money) == Snapshot(FMoney{}), Name + ": the money layer stays empty: " + Snapshot(Attached.Money));

		// The same fortnight with the slice's money rules on: the mirrored calls do
		// register, and still the selling is untouched.
		const FDemoRun On = PlayDemo(Selling.Setup, &Setup());
		EXPECT_TRUE(On.Economy == Plain.Economy, Name + ": money rules switched on still never change the selling");
		EXPECT_TRUE(On.Money.Bank == On.Deposited, Name + ": switched on, the banked takings are in the bank (rent went in cash)");
		EXPECT_TRUE(On.Deposited > 0 && CoverMeter(On.Money, Setup()).Visible > 0, Name + ": switched on, the deposits count against Cover");
		EXPECT_GT(On.MoneyEvents, 0, Name + ": switched on, the weekly checks run");
	}
}

SIM_TEST("a front bought on terms: a little now, then half of what each week leaves, and never a cent more than the price")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Poor = NewPlayer(Row.DownPayment - 1);
	EXPECT_TRUE(Row.DownPayment > 0 && BuyFrontOnTerms(Poor, Setup(), Laundromat(), Front) == EResult::NotEnoughMoney && Poor.Fronts.empty(), "the down payment has to be there");
	FMoney Money = NewPlayer(Row.DownPayment);
	EXPECT_TRUE(BuyFrontOnTerms(Money, Setup(), Laundromat(), Front) == EResult::Done && Money.Bank == 0 && Money.Fronts[0].SellerOwed == Row.Price - Row.DownPayment, "the rest is owed");
	FCents Paid = Row.DownPayment;
	FCents Kept = 0;
	int Weeks = 0;
	while (Money.Fronts[0].SellerOwed > 0 && Weeks < 200)
	{
		RecordRealSales(Money, Setup(), Front, Row.TypicalWeeklySales);
		const FCents Bank = Money.Bank;
		const FCents Owed = Money.Fronts[0].SellerOwed;
		Advance(Money, Money.NextBooksMinute);
		const FBooks& Page = Money.Fronts[0].LastWeek;
		++Weeks;
		EXPECT_TRUE(Owed - Money.Fronts[0].SellerOwed == Page.PaidToSeller && Page.PaidToSeller <= Owed, "what she gets comes off what she's owed");
		EXPECT_TRUE(Page.Profit - Page.Tax == Page.PaidToOwner + Page.PaidToSeller && Money.Bank == Bank + Page.PaidToOwner, "and every cent after tax goes to one of you");
		EXPECT_TRUE(Page.PaidToOwner >= Page.PaidToSeller || Page.PaidToSeller - Page.PaidToOwner <= 1, "never more than half to her");
		Paid += Page.PaidToSeller;
		Kept += Page.PaidToOwner;
	}
	EXPECT_TRUE(Paid == Row.Price && Weeks > 5 && Weeks < 40, "in " + std::to_string(Weeks) + " full weeks she has " + Cash(Paid));
	FCents Salary = 0;
	for (const FDated& Pay : Money.Salary)
	{
		Salary += Pay.Amount;
	}
	EXPECT_TRUE(Salary <= Kept, "her half never explains your spending");

	// A losing week isn't her problem, and asks nothing of what she is owed.
	FMoney Quiet = NewPlayer(Row.DownPayment + Dollars(5000));
	BuyFrontOnTerms(Quiet, Setup(), Laundromat(), Front);
	const FCents Owed = Quiet.Fronts[0].SellerOwed;
	Advance(Quiet, Quiet.NextBooksMinute);
	EXPECT_TRUE(Quiet.Fronts[0].LastWeek.Profit < 0 && Quiet.Fronts[0].LastWeek.PaidToSeller == 0 && Quiet.Fronts[0].SellerOwed == Owed, "a week that loses money pays her nothing");
	FCents Taken = 0;
	EXPECT_TRUE(PaySeller(Quiet, Setup(), Front, 0, Taken) == EResult::BadAmount && PaySeller(Quiet, Setup(), Front, Owed, Taken) == EResult::NotEnoughMoney && Taken == 0, "she takes real money, that you have");
	EXPECT_TRUE(TakeOffPrice(Quiet, Setup(), Front, Owed - 100) == EResult::Done && PaySeller(Quiet, Setup(), Front, Dollars(50), Taken) == EResult::Done && Taken == 100 && Quiet.Fronts[0].SellerOwed == 0, "and only what's left");
	EXPECT_TRUE(TakeOffPrice(Quiet, Setup(), Front, Dollars(1000)) == EResult::Done && Quiet.Fronts[0].SellerOwed == 0, "a favor never turns into money back");
}

SIM_TEST("what a shop's code knows about it changes what the books can hide, and a front without one is as before")
{
	const FFrontType& Row = LaundromatRow();
	int Front = -1;
	FMoney Money = WithLaundromat(Front, Dollars(1000));
	RecordRealSales(Money, Setup(), Front, Dollars(1000));
	const FFrontLimit Before = FrontLimit(Money, Setup(), Front);
	EXPECT_TRUE(SetShop(Money, Setup(), Front, Row.StandardMachines / 2, 10.f, Dollars(25)) == EResult::Done, "half the machines, and ten points more trade nobody counts");
	const FFrontLimit After = FrontLimit(Money, Setup(), Front);
	EXPECT_TRUE(Before.Capacity == Row.TypicalWeeklySales && After.Capacity == Row.TypicalWeeklySales / 2 && After.TrafficSupport == Before.TrafficSupport + Dollars(100), "half as much could have been washed");
	Advance(Money, Money.NextBooksMinute);
	EXPECT_TRUE(Money.Fronts[0].LastWeek.FixedCosts == Row.WeeklyFixedCosts + Dollars(25), "and the week costs more");
	EXPECT_TRUE(SetShop(Money, Setup(), Front, -1, 0.f, 0) == EResult::Done, "back to nothing special");
	RecordRealSales(Money, Setup(), Front, Dollars(1000));
	EXPECT_TRUE(FrontLimit(Money, Setup(), Front).Capacity == Before.Capacity && FrontLimit(Money, Setup(), Front).TrafficSupport == Before.TrafficSupport, "it's a front like any other again");
	EXPECT_TRUE(SetShop(Money, Setup(), Front, Row.StandardMachines + 1, 0.f, 0) == EResult::BadAmount && SetShop(Money, Setup(), Front, 1, std::numeric_limits<float>::quiet_NaN(), 0) == EResult::BadAmount
		&& SetShop(Money, Setup(), Front, 1, 0.f, -1) == EResult::BadAmount && SetShop(Money, Setup(), 9, 1, 0.f, 0) == EResult::NoSuchFront, "and nonsense is refused");
}

// ---------------------------------------------------------------------------
// Amounts nobody has (bug hunt, 23 December 2026)

SIM_TEST("money past what the books can hold is refused: the bank never wraps around, and what's left is still a number a save can hold")
{
	const FCents Giant = std::numeric_limits<FCents>::max();
	FMoney Money = NewPlayer(Dollars(1000));
	FSignals Signals;
	const std::string Before = Snapshot(Money);
	EXPECT_TRUE(DepositCash(Money, Setup(), Giant, Signals) == EResult::BadAmount, "the largest number there is isn't a deposit");
	EXPECT_TRUE(DepositCash(Money, Setup(), MostOnTheBooks, Signals) == EResult::BadAmount, "nor is one that takes the bank past what the books hold");
	FCashPurchase Purchase;
	Purchase.Amount = Giant;
	Purchase.Seller = 3;
	Purchase.bSellerReports = true;
	Purchase.bVisible = true;
	EXPECT_TRUE(PayCash(Money, Setup(), Purchase, Signals) == EResult::BadAmount, "nor is it a cash payment");
	FCents Jar = Giant - 5;
	EXPECT_TRUE(TakeOutCash(Money, Setup(), Dollars(10), Jar) == EResult::BadAmount && Jar == Giant - 5, "and a jar that full takes no more");
	EXPECT_TRUE(Snapshot(Money) == Before && Signals.empty(), "none of that changed anything");

	EXPECT_TRUE(DepositCash(Money, Setup(), MostOnTheBooks - Dollars(1000), Signals) == EResult::Done && Money.Bank == MostOnTheBooks, "all the room there is, in one deposit");
	EXPECT_TRUE(DepositCash(Money, Setup(), 1, Signals) == EResult::BadAmount && Money.Bank == MostOnTheBooks, "and then not a cent more");
	Purchase.Amount = Dollars(1001);
	EXPECT_TRUE(PayCash(Money, Setup(), Purchase, Signals) == EResult::BadAmount, "what was seen spent has the same room");
	Purchase.Amount = Dollars(1000);
	EXPECT_TRUE(PayCash(Money, Setup(), Purchase, Signals) == EResult::Done, "and takes what fits");
	const FCoverMeter Meter = CoverMeter(Money, Setup());
	EXPECT_TRUE(Meter.Visible == MostOnTheBooks && Meter.Gap > 0, "the cover meter adds it up without losing count: " + Cash(Meter.Visible));
	FCents Pocket = 0;
	EXPECT_TRUE(TakeOutCash(Money, Setup(), MostOnTheBooks, Pocket) == EResult::Done && Pocket == MostOnTheBooks && Money.Bank == 0, "and it all comes out again, cent for cent");
}
