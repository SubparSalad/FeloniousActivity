// Tests for the money side in the save (Saving/EconomySaveSections.h): every field
// comes back, a run saved and loaded every few hours plays exactly like one that
// never was, rows are matched by name, and a damaged save is refused.

#include "DoorWatch.h"
#include "EconomyData.h"
#include "PreRollData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace EconomySim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const FSetup& Setup()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne");
		return Loaded.Setup;
	}

	FMinute RunStart(const FSetup& ForSetup)
	{
		return static_cast<FMinute>(ForSetup.Rules.WakeUpHour) * MinutesPerHour;
	}

	FEconomy Fresh(const FSetup& ForSetup, std::uint64_t Seed = 1)
	{
		FEvents Ignored;
		return NewEconomy(ForSetup, RunStart(ForSetup), Seed, Ignored);
	}

	using SimTest::SameBits;

	bool SameLedger(const FDayLedger& A, const FDayLedger& B)
	{
		return A.Day == B.Day && A.MoneyIn == B.MoneyIn && A.MoneyOut == B.MoneyOut && A.BagsSold == B.BagsSold
			&& SameBits(A.GramsSold, B.GramsSold) && A.OrdersTexted == B.OrdersTexted && A.CustomersLost == B.CustomersLost
			&& A.CashAtEnd == B.CashAtEnd && A.Tips == B.Tips && A.CreditGiven == B.CreditGiven && A.CreditRepaid == B.CreditRepaid
			&& A.CustomersSick == B.CustomersSick && A.PreRollsSold == B.PreRollsSold;
	}

	bool SameOrder(const FOrder& A, const FOrder& B)
	{
		return A.Id == B.Id && A.Customer == B.Customer && A.Package == B.Package && A.Status == B.Status
			&& A.bFirstOrder == B.bFirstOrder && A.TextMinute == B.TextMinute && A.VisitMinute == B.VisitMinute
			&& A.LeaveMinute == B.LeaveMinute && SameBits(A.Bag.Grams, B.Bag.Grams) && A.Bag.Grade == B.Bag.Grade
			&& SameBits(A.Bag.Safety, B.Bag.Safety)
			&& A.AskPrice == B.AskPrice && A.OfferPrice == B.OfferPrice && A.MiddlePrice == B.MiddlePrice
			&& A.bOnCredit == B.bOnCredit && A.KnockMinute == B.KnockMinute && A.bWaitingSent == B.bWaitingSent
			&& A.bDoorAnswered == B.bDoorAnswered && A.PreRolls == B.PreRolls;
	}

	// Every field of the economy, compared bit for bit. A field added to FEconomy must be added here too.
	// (The regulars' memory, saved only from demo version 3, is compared in RegularsModelTests.cpp.)
	bool SameEconomy(const FEconomy& A, const FEconomy& B)
	{
		bool bSame = A.Minute == B.Minute && A.Cash == B.Cash && A.PricePerGram == B.PricePerGram
			&& SameLedger(A.Today, B.Today) && SameLedger(A.Yesterday, B.Yesterday) && A.NextOrderId == B.NextOrderId
			&& A.RandomState == B.RandomState && A.bEvicted == B.bEvicted
			&& A.Customers.size() == B.Customers.size() && A.Orders.size() == B.Orders.size() && A.Bills.size() == B.Bills.size();
		for (size_t Index = 0; bSame && Index < A.Customers.size(); ++Index)
		{
			const FCustomerState& X = A.Customers[Index];
			const FCustomerState& Y = B.Customers[Index];
			bSame = SameBits(X.Urge, Y.Urge) && X.BudgetLeft == Y.BudgetLeft && X.bHasTexted == Y.bHasTexted && X.Visits == Y.Visits;
		}
		for (size_t Index = 0; bSame && Index < A.Orders.size(); ++Index)
		{
			bSame = SameOrder(A.Orders[Index], B.Orders[Index]);
		}
		for (size_t Index = 0; bSame && Index < A.Bills.size(); ++Index)
		{
			bSame = A.Bills[Index].NextDueDay == B.Bills[Index].NextDueDay && A.Bills[Index].DaysLate == B.Bills[Index].DaysLate;
		}
		return bSame;
	}

	bool SameEvents(const FEvents& A, const FEvents& B)
	{
		if (A.size() != B.size())
		{
			return false;
		}
		for (size_t Index = 0; Index < A.size(); ++Index)
		{
			const FEvent& X = A[Index];
			const FEvent& Y = B[Index];
			if (X.Type != Y.Type || X.Minute != Y.Minute || X.OrderId != Y.OrderId || X.Customer != Y.Customer || X.Package != Y.Package
				|| X.Bill != Y.Bill || X.Amount != Y.Amount || !SameBits(X.Grams, Y.Grams) || X.VisitMinute != Y.VisitMinute
				|| X.bFirstVisit != Y.bFirstVisit || X.Line != Y.Line || X.BagLine != Y.BagLine)
			{
				return false;
			}
		}
		return true;
	}

	// Saves the economy and loads it back into a fresh one, as quitting and starting the game again does.
	FEconomy SaveAndLoad(const FEconomy& Economy, const FSetup& ForSetup, std::vector<std::string>* OutNotes = nullptr)
	{
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, ForSetup);
		FEconomy Loaded = Fresh(ForSetup, 999); // a different seed: everything must come from the save
		std::vector<std::string> Notes;
		std::string Problem;
		EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, ForSetup, Loaded, Notes, Problem), "the money side loads: " + Problem);
		if (OutNotes != nullptr)
		{
			*OutNotes = Notes;
		}
		return Loaded;
	}

	// A player who answers every order, hands over the bag that was ordered, and answers
	// haggling by turns. Reacts to the events in order, including the ones it causes.
	void React(FEconomy& Economy, const FSetup& ForSetup, FEvents& Events, size_t& Seen)
	{
		while (Seen < Events.size())
		{
			const FEvent Event = Events[Seen++];
			if (Event.Type == EEventType::OrderTexted)
			{
				AnswerOrder(Economy, ForSetup, Event.OrderId, Event.OrderId % 5 != 0, Events);
			}
			else if (Event.Type == EEventType::VisitorArrived)
			{
				const float Grams = ForSetup.PackageSizes[static_cast<size_t>(Event.Package)].Grams;
				OfferBag(Economy, ForSetup, Event.OrderId, FBag{ Grams, PlantSim::EGrade::Good, 100.f }, Events);
			}
			else if (Event.Type == EEventType::HaggleStarted)
			{
				AnswerHaggle(Economy, ForSetup, Event.OrderId, Event.OrderId % 2 == 0 ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle, Events);
			}
		}
	}

	// Demo version 3, where the regulars remember, so every part of the money side is saved.
	const FSetup& VersionThree()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 3);
		return Loaded.Setup;
	}

	// A version 3 run some days in, played on until at least one order is open.
	FEconomy PlayedDays(int Days)
	{
		const FSetup& S = VersionThree();
		FEconomy Economy = Fresh(S, 7);
		FEvents Events;
		size_t Seen = 0;
		for (FMinute Minute = RunStart(S); Economy.Orders.empty() || Minute < Days * MinutesPerDay; Minute += MinutesPerHour)
		{
			AdvanceTo(Economy, S, Minute, Events);
			React(Economy, S, Events, Seen);
		}
		return Economy;
	}

	bool LoadsWithRegulars(const SaveSim::FEconomySave& Save)
	{
		FEconomy Loaded = Fresh(VersionThree());
		std::vector<std::string> Notes;
		std::string Problem;
		const bool bLoaded = SaveSim::ReadEconomy(&Save.Money, &Save.Orders, &Save.Bills, &Save.Regulars, VersionThree(), Loaded, Notes, Problem);
		EXPECT_TRUE(bLoaded == Problem.empty(), "a refusal says why, and only a refusal does: " + Problem);
		return bLoaded;
	}

	// An economy with a different value in every saved field.
	FEconomy EveryFieldSet()
	{
		const FSetup& S = Setup();
		FEconomy Economy = Fresh(S);
		Economy.Minute = 12345;
		Economy.Cash = 6789;
		Economy.PricePerGram = 1234;
		Economy.Today = FDayLedger{ 9, 111, 222, 3, 10.5f, 4, 5, 333, 12, 34, 56, 2, 13 };
		Economy.Yesterday = FDayLedger{ 8, 444, 555, 6, 21.25f, 7, 8, 666, 78, 90, 21, 3, 14 };
		for (size_t Index = 0; Index < Economy.Customers.size(); ++Index)
		{
			FCustomerState& State = Economy.Customers[Index];
			State.Urge = 0.25 + 0.5 * static_cast<double>(Index) + 1e-9;
			State.BudgetLeft = 1000 + static_cast<FCents>(Index);
			State.bHasTexted = Index % 2 == 0;
			State.Visits = static_cast<int>(Index) + 2;
		}
		Economy.Orders.clear();
		for (int Status = 0; Status <= static_cast<int>(EOrderStatus::Haggling); ++Status)
		{
			FOrder Order;
			Order.Id = 40 + Status;
			Order.Customer = Status % static_cast<int>(S.Customers.size());
			Order.Package = Status % static_cast<int>(S.PackageSizes.size());
			Order.Status = static_cast<EOrderStatus>(Status);
			Order.bFirstOrder = Status % 2 == 1;
			Order.TextMinute = 1000 + Status;
			Order.VisitMinute = 2000 + Status;
			Order.LeaveMinute = 3000 + Status;
			Order.Bag = FBag{ 3.3f + static_cast<float>(Status), static_cast<PlantSim::EGrade>(Status % GradeCount), 12.5f * static_cast<float>(Status) };
			Order.AskPrice = 4000 + Status;
			Order.OfferPrice = 5000 + Status;
			Order.MiddlePrice = 6000 + Status;
			Order.KnockMinute = 2500 + Status;
			Order.bOnCredit = Status % 2 == 0;
			Order.bWaitingSent = Status % 3 == 0;
			Order.bDoorAnswered = Status % 3 == 1;
			Order.PreRolls = Status % 4;
			Economy.Orders.push_back(Order);
		}
		Economy.NextOrderId = 77;
		Economy.RandomState = 0x123456789ABCDEF0ull;
		Economy.Bills[0] = FBillState{ 14, 1 };
		Economy.bEvicted = true;
		return Economy;
	}
}

SIM_TEST("every field of the money side survives a save, bit for bit")
{
	const FEconomy Before = EveryFieldSet();
	const FEconomy After = SaveAndLoad(Before, Setup());
	EXPECT_TRUE(SameEconomy(Before, After), "cash, price, ledgers, every regular, every order, the random stream, rent and eviction all come back");
}

SIM_TEST("a run saved and loaded every five hours plays exactly like one that never was")
{
	const FSetup& S = Setup();
	for (std::uint64_t Seed : { 1u, 7u, 42u })
	{
		FEconomy Straight = Fresh(S, Seed);
		FEconomy Reloaded = Fresh(S, Seed);
		FEvents StraightEvents;
		FEvents ReloadedEvents;
		size_t StraightSeen = 0;
		size_t ReloadedSeen = 0;
		int Loads = 0;
		for (FMinute Minute = RunStart(S) + MinutesPerHour; Minute <= StartOfDay(22); Minute += MinutesPerHour)
		{
			AdvanceTo(Straight, S, Minute, StraightEvents);
			React(Straight, S, StraightEvents, StraightSeen);
			AdvanceTo(Reloaded, S, Minute, ReloadedEvents);
			React(Reloaded, S, ReloadedEvents, ReloadedSeen);
			if ((Minute / MinutesPerHour) % 5 == 0)
			{
				Reloaded = SaveAndLoad(Reloaded, S);
				++Loads;
			}
		}
		EXPECT_TRUE(Loads > 60, "the run was saved and loaded many times");
		EXPECT_TRUE(SameEvents(StraightEvents, ReloadedEvents), "every text, knock, sale and rent day comes at the same minute with the same amounts, seed " + SimTest::Num(static_cast<double>(Seed)));
		EXPECT_TRUE(SameEconomy(Straight, Reloaded), "the two runs end in exactly the same state, seed " + SimTest::Num(static_cast<double>(Seed)));
		int Sales = 0;
		for (const FEvent& Event : StraightEvents)
		{
			Sales += Event.Type == EEventType::SaleCompleted ? 1 : 0;
		}
		EXPECT_TRUE(Sales > 10, "the test run really sold things");
	}
}

SIM_TEST("rows are matched by name: a regular dropped from the tables is left out with a note, one added since starts fresh")
{
	const FSetup& S = Setup();
	FEconomy Played = Fresh(S, 3);
	FEvents Events;
	size_t Seen = 0;
	for (FMinute Minute = RunStart(S) + MinutesPerHour; Minute <= StartOfDay(20) + 12 * MinutesPerHour; Minute += MinutesPerHour)
	{
		AdvanceTo(Played, S, Minute, Events);
		React(Played, S, Events, Seen);
	}
	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Played, S);

	// The tables change: Kai is gone, the others swap places, a new regular and a new bill arrive.
	FSetup Patched = S;
	Patched.Customers.clear();
	int Lenny = -1;
	int Nadia = -1;
	for (size_t Index = 0; Index < S.Customers.size(); ++Index)
	{
		Lenny = S.Customers[Index].Name == "Lenny" ? static_cast<int>(Index) : Lenny;
		Nadia = S.Customers[Index].Name == "Nadia" ? static_cast<int>(Index) : Nadia;
	}
	EXPECT_TRUE(Lenny >= 0 && Nadia >= 0, "Lenny and Nadia are in the tables");
	if (Lenny < 0 || Nadia < 0)
	{
		return;
	}
	Patched.Customers.push_back(S.Customers[static_cast<size_t>(Nadia)]);
	Patched.Customers.push_back(S.Customers[static_cast<size_t>(Lenny)]);
	FCustomer Newcomer = S.Customers[static_cast<size_t>(Lenny)];
	Newcomer.Name = "Newcomer";
	Patched.Customers.push_back(Newcomer);
	Patched.Bills.push_back(FBill{ "Water", 2500, 7, 7 });

	FEconomy Loaded = Fresh(Patched, 999);
	const FEconomy FreshPatched = Loaded;
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Patched, Loaded, Notes, Problem), "loads into the changed tables: " + Problem);

	const auto SameCustomer = [](const FCustomerState& A, const FCustomerState& B)
	{
		return SameBits(A.Urge, B.Urge) && A.BudgetLeft == B.BudgetLeft && A.bHasTexted == B.bHasTexted && A.Visits == B.Visits;
	};
	EXPECT_TRUE(SameCustomer(Loaded.Customers[0], Played.Customers[static_cast<size_t>(Nadia)]), "Nadia keeps her saved state in her new place");
	EXPECT_TRUE(SameCustomer(Loaded.Customers[1], Played.Customers[static_cast<size_t>(Lenny)]), "Lenny keeps his saved state in his new place");
	EXPECT_TRUE(SameCustomer(Loaded.Customers[2], FreshPatched.Customers[2]), "the newcomer starts fresh");
	bool bNoteForKai = false;
	for (const std::string& Note : Notes)
	{
		bNoteForKai = bNoteForKai || Note.find("Kai") != std::string::npos;
	}
	EXPECT_TRUE(bNoteForKai, "a note says Kai was left out");
	for (const FOrder& Order : Loaded.Orders)
	{
		EXPECT_TRUE(Order.Customer >= 0 && Order.Customer < 2, "every order kept belongs to a regular still in the tables");
	}
	EXPECT_TRUE(Loaded.Bills.size() == 2 && Loaded.Bills[1].NextDueDay > DayOf(Loaded.Minute), "a bill added since falls due after today, not tonight or in the past");
	EXPECT_TRUE(Loaded.Cash == Played.Cash && Loaded.Minute == Played.Minute, "cash and time come back");

	// And the patched run keeps playing without breaking.
	FEvents After;
	AdvanceTo(Loaded, Patched, Loaded.Minute + 10 * MinutesPerDay, After);
	EXPECT_TRUE(Loaded.Cash >= 0, "the jar never goes negative after the patch");
}

SIM_TEST("a save from before there was rent isn't evicted its first night, whatever day it was saved on")
{
	const FSetup& S = Setup();
	FSetup NoBills = S;
	NoBills.Bills.clear();
	for (int Day = 1; Day <= 15; ++Day)
	{
		const std::string On = "saved on day " + std::to_string(Day);
		FEconomy Before = Fresh(NoBills);
		FEvents Ignored;
		AdvanceTo(Before, NoBills, StartOfDay(Day) + 23 * MinutesPerHour, Ignored);
		Before.Cash = 0;
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Before, NoBills);
		FEconomy Loaded = Fresh(S, 999);
		std::vector<std::string> Notes;
		std::string Problem;
		EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, S, Loaded, Notes, Problem), On + ", it loads: " + Problem);
		EXPECT_TRUE(DaysUntilDue(Loaded, 0) >= 1, On + ", the first rent is at least a day ahead");
		FEvents Night;
		AdvanceTo(Loaded, S, StartOfDay(Day + 1) + 7 * MinutesPerHour, Night);
		EXPECT_TRUE(!Loaded.bEvicted && Loaded.Bills[0].DaysLate == 0, On + ", nobody is evicted overnight");
	}
}

SIM_TEST("a save fits even when Unreal spells the row names with other capitals")
{
	// Unreal's names ignore capitals. The editor gives a row's name back as the table
	// spells it, but a packaged game may give back another spelling it met first. A run
	// saved in one has to load in the other.
	const FSetup& S = Setup();
	const FEconomy Saved = EveryFieldSet();
	FSetup Respelled = S;
	const auto SwapCapitals = [](std::string& Name)
	{
		for (char& Letter : Name)
		{
			const bool bSmall = Letter >= 'a' && Letter <= 'z';
			const bool bCapital = Letter >= 'A' && Letter <= 'Z';
			Letter = static_cast<char>(bSmall ? Letter - 'a' + 'A' : bCapital ? Letter - 'A' + 'a' : Letter);
		}
	};
	for (FCustomer& Customer : Respelled.Customers)
	{
		SwapCapitals(Customer.Name);
	}
	for (FPackageSize& Package : Respelled.PackageSizes)
	{
		SwapCapitals(Package.Name);
	}
	for (FBill& Bill : Respelled.Bills)
	{
		SwapCapitals(Bill.Name);
	}
	EXPECT_TRUE(Respelled.Customers[0].Name != S.Customers[0].Name, "the test really changed the spelling");

	const SaveSim::FEconomySave Written = SaveSim::WriteEconomy(Saved, S);
	FEconomy Loaded = Fresh(Respelled, 999);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Written.Money, &Written.Orders, &Written.Bills, Respelled, Loaded, Notes, Problem), "it loads: " + Problem);
	EXPECT_TRUE(Notes.empty(), "nobody and nothing is left out" + (Notes.empty() ? std::string() : ", but: " + Notes[0]));
	EXPECT_TRUE(SameEconomy(Saved, Loaded), "every regular, order and bill comes back");

	SaveSim::FRegularsSave Regulars = SaveSim::CaptureRegulars(Saved, S);
	EXPECT_TRUE(SaveSim::RestoreRegulars(Regulars, Respelled, Loaded) == 0, "every regular's memory finds its owner too");
}

SIM_TEST("a damaged or newer money save is refused, and the fresh economy is left as it was")
{
	const FSetup& S = Setup();
	const FEconomy Good = EveryFieldSet();
	const auto Refused = [&S](const SaveSim::FSection* Money, const SaveSim::FSection* Orders, const SaveSim::FSection* Bills, const std::string& Why)
	{
		FEconomy Target = Fresh(S, 5);
		const FEconomy Untouched = Target;
		std::vector<std::string> Notes;
		std::string Problem;
		const bool bLoaded = SaveSim::ReadEconomy(Money, Orders, Bills, S, Target, Notes, Problem);
		EXPECT_TRUE(!bLoaded && !Problem.empty(), "refused: " + Why);
		EXPECT_TRUE(SameEconomy(Target, Untouched), "nothing half-loaded: " + Why);
	};
	const auto Broken = [&S](FEconomy Economy) { return SaveSim::WriteEconomy(Economy, S); };

	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Good, S);
	Refused(&Saved.Money, nullptr, &Saved.Bills, "the orders section is missing");
	Refused(nullptr, &Saved.Orders, &Saved.Bills, "the money section is missing");

	SaveSim::FSection Newer = Saved.Money;
	Newer.Version = SaveSim::MoneyVersion + 1;
	Refused(&Newer, &Saved.Orders, &Saved.Bills, "the money section is from a newer game");
	SaveSim::FSection Zero = Saved.Bills;
	Zero.Version = 0;
	Refused(&Saved.Money, &Saved.Orders, &Zero, "version 0");
	SaveSim::FSection CutOff = Saved.Orders;
	CutOff.Payload.resize(CutOff.Payload.size() / 2);
	Refused(&Saved.Money, &CutOff, &Saved.Bills, "a cut-off orders section");

	FEconomy NotANumber = Good;
	NotANumber.Customers[0].Urge = std::numeric_limits<double>::quiet_NaN();
	SaveSim::FEconomySave Bad = Broken(NotANumber);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "a customer's urge is not a number");

	FEconomy Negative = Good;
	Negative.Cash = -1;
	Bad = Broken(Negative);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "negative cash");

	FEconomy BadStatus = Good;
	BadStatus.Orders[0].Status = static_cast<EOrderStatus>(9);
	Bad = Broken(BadStatus);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "an order status that doesn't exist");

	FEconomy BadGrade = Good;
	BadGrade.Orders[0].Bag.Grade = static_cast<PlantSim::EGrade>(7);
	Bad = Broken(BadGrade);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "a bag grade that doesn't exist");

	FEconomy SameId = Good;
	SameId.Orders[1].Id = SameId.Orders[0].Id;
	Bad = Broken(SameId);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "two orders with the same id");

	FEconomy BadBag = Good;
	BadBag.Orders[0].Bag.Grams = std::numeric_limits<float>::infinity();
	Bad = Broken(BadBag);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "a bag weight that is not a number");

	FEconomy BadBill = Good;
	BadBill.Bills[0].NextDueDay = 0;
	Bad = Broken(BadBill);
	Refused(&Bad.Money, &Bad.Orders, &Bad.Bills, "a bill due on day 0");

	// The whole-save check refuses a newer money section before anything reads it.
	SaveSim::FSections Sections;
	Sections[SaveSim::FSectionId{ SaveSim::Section::Money, "" }] = Newer;
	std::string Problem;
	EXPECT_TRUE(!SaveSim::CheckVersions(Sections, Problem), "the version check knows the money sections and refuses a newer one");
}

SIM_TEST("money side: a number at the very top of its range is refused, before it can overflow on the next sale or hour")
{
	constexpr std::int64_t Highest64 = std::numeric_limits<std::int64_t>::max();
	constexpr std::int32_t Highest32 = std::numeric_limits<std::int32_t>::max();
	const FSetup& S = VersionThree();
	EXPECT_TRUE(LoadsWithRegulars(SaveSim::WriteEconomy(PlayedDays(6), S)), "the run it starts from loads");
	const std::vector<std::pair<const char*, std::function<void(FEconomy&)>>> Cases = {
		{ "the minute", [](FEconomy& E) { E.Minute = Highest64; } },
		{ "the cash", [](FEconomy& E) { E.Cash = Highest64; } },
		{ "the price per gram", [](FEconomy& E) { E.PricePerGram = Highest64; } },
		{ "the day", [](FEconomy& E) { E.Today.Day = Highest32; } },
		{ "the day's bags sold", [](FEconomy& E) { E.Today.BagsSold = Highest32; } },
		{ "the day's pre-rolls sold", [](FEconomy& E) { E.Today.PreRollsSold = Highest32; } },
		{ "the day's grams sold", [](FEconomy& E) { E.Today.GramsSold = 3.4e38f; } },
		{ "the day's order texts", [](FEconomy& E) { E.Today.OrdersTexted = Highest32; } },
		{ "the day's lost customers", [](FEconomy& E) { E.Today.CustomersLost = Highest32; } },
		{ "the day's money in", [](FEconomy& E) { E.Today.MoneyIn = Highest64; } },
		{ "the day's money out", [](FEconomy& E) { E.Today.MoneyOut = Highest64; } },
		{ "the day's last cash", [](FEconomy& E) { E.Today.CashAtEnd = Highest64; } },
		{ "the day's tips", [](FEconomy& E) { E.Today.Tips = Highest64; } },
		{ "the day's credit given", [](FEconomy& E) { E.Today.CreditGiven = Highest64; } },
		{ "the day's credit paid back", [](FEconomy& E) { E.Today.CreditRepaid = Highest64; } },
		{ "yesterday's money in", [](FEconomy& E) { E.Yesterday.MoneyIn = Highest64; } },
		{ "how much a customer wants", [](FEconomy& E) { E.Customers[0].Urge = 1e300; } },
		{ "a customer's budget", [](FEconomy& E) { E.Customers[0].BudgetLeft = Highest64; } },
		{ "a customer's visits", [](FEconomy& E) { E.Customers[0].Visits = Highest32; } },
		{ "the next order's number", [](FEconomy& E) { E.NextOrderId = Highest32; } },
		{ "an order's number", [](FEconomy& E) { E.Orders[0].Id = Highest32; } },
		{ "an order's text", [](FEconomy& E) { E.Orders[0].TextMinute = Highest64; } },
		{ "an order's visit", [](FEconomy& E) { E.Orders[0].VisitMinute = Highest64; } },
		{ "an order's end", [](FEconomy& E) { E.Orders[0].LeaveMinute = Highest64; } },
		{ "an order's knock", [](FEconomy& E) { E.Orders[0].KnockMinute = Highest64; } },
		{ "an order's bag", [](FEconomy& E) { E.Orders[0].Bag.Grams = 3.4e38f; } },
		{ "an asking price", [](FEconomy& E) { E.Orders[0].AskPrice = Highest64; } },
		{ "an offer", [](FEconomy& E) { E.Orders[0].OfferPrice = Highest64; } },
		{ "the pre-rolls sold on a visit", [](FEconomy& E) { E.Orders[0].PreRolls = Highest32; } },
		{ "a middle price", [](FEconomy& E) { E.Orders[0].MiddlePrice = Highest64; } },
		{ "a bill's next day", [](FEconomy& E) { E.Bills[0].NextDueDay = Highest32; } },
		{ "a bill's days late", [](FEconomy& E) { E.Bills[0].DaysLate = Highest32; } },
		{ "a regular's debt", [](FEconomy& E) { E.Regulars[0].Owed = Highest64; } },
		{ "a regular's last price", [](FEconomy& E) { E.Regulars[0].LastPaidPerGram = 1e300; } },
		{ "a regular's first day", [](FEconomy& E) { E.Regulars[0].IntroducedDay = Highest32; } },
		{ "a memory's minute", [](FEconomy& E) { E.Regulars[0].Memories.assign(1, FMemory{}); E.Regulars[0].Memories[0].Minute = Highest64; } },
		{ "a memory's strength", [](FEconomy& E) { E.Regulars[0].Memories.assign(1, FMemory{}); E.Regulars[0].Memories[0].Strength = 1e300; } },
	};
	for (const auto& [What, Break] : Cases)
	{
		FEconomy Economy = PlayedDays(6);
		Break(Economy);
		EXPECT_TRUE(!LoadsWithRegulars(SaveSim::WriteEconomy(Economy, S)), std::string(What) + " at the top of its range should be refused");
	}
}

SIM_TEST("money side: a run a thousand times longer and richer than any player's still loads, plays on and loads again")
{
	const FSetup& S = VersionThree();
	FEconomy LastNumber = PlayedDays(6);
	LastNumber.Orders[0].Id = 1'999'999'999;
	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(LastNumber, S);
	EXPECT_TRUE(LoadsWithRegulars(Saved), "the highest order number there may be loads");
	std::vector<std::string> Notes;
	std::string Problem;
	SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, S, LastNumber, Notes, Problem);
	EXPECT_TRUE(LoadsWithRegulars(SaveSim::WriteEconomy(LastNumber, S)), "and saved again it still loads, though the next order's number is one more");

	FEconomy Economy = PlayedDays(6);
	Economy.Orders.clear();
	Economy.Minute = StartOfDay(500'000); // about 1,370 in-game years
	Economy.Cash = 5'000'000'000'000'000; // fifty trillion dollars
	Economy.NextOrderId = 500'000'000;
	Economy.Customers[0].Visits = 500'000'000;
	Economy.Bills[0] = FBillState{ 500'002, 0 };
	Economy.Today = FDayLedger();
	Economy.Today.Day = 500'000;
	EXPECT_TRUE(LoadsWithRegulars(SaveSim::WriteEconomy(Economy, S)), "it loads");
	FEvents Events;
	size_t Seen = 0;
	for (int Hour = 0; Hour < 30 * 24; ++Hour)
	{
		AdvanceTo(Economy, S, Economy.Minute + MinutesPerHour, Events);
		React(Economy, S, Events, Seen);
	}
	EXPECT_TRUE(Economy.NextOrderId > 500'000'000 && !Economy.bEvicted, "a month later the regulars still order and the rent is paid");
	EXPECT_TRUE(LoadsWithRegulars(SaveSim::WriteEconomy(Economy, S)), "and it still loads");
}

// A regular remembers the price per gram and the size of a debt, so those may be as big as an
// order's price may be. The save stress test found the save that loaded once and never again.
SIM_TEST("money side: a regular who paid the most an order may cost remembers it, and the save still loads")
{
	const FSetup& S = VersionThree();
	constexpr FCents Most = 5'000'000'000'000'000; // fifty trillion dollars
	for (const bool bOnCredit : { false, true })
	{
		FEconomy Economy = PlayedDays(6);
		FEvents Events;
		FOrder* Order = nullptr;
		for (int Hour = 0; Hour < 30 * 24 && Order == nullptr; ++Hour)
		{
			AdvanceTo(Economy, S, Economy.Minute + 10, Events);
			for (FOrder& Open : Economy.Orders)
			{
				if (Open.Status == EOrderStatus::Texted)
				{
					AnswerOrder(Economy, S, Open.Id, true, Events);
					break;
				}
				if (Open.Status == EOrderStatus::AtDoor && Economy.Regulars[static_cast<size_t>(Open.Customer)].bHasBought)
				{
					Order = &Open;
					break;
				}
			}
		}
		EXPECT_TRUE(Order != nullptr, "a regular who has bought before is at the door");
		if (Order == nullptr)
		{
			return;
		}
		const size_t Customer = static_cast<size_t>(Order->Customer);
		const int Id = Order->Id;
		Order->Status = EOrderStatus::Haggling; // with the bag handed over and the price in the middle still to be agreed
		Order->Bag = FBag{ S.PackageSizes[static_cast<size_t>(Order->Package)].Grams, PlantSim::EGrade::Good };
		Order->AskPrice = Order->OfferPrice = Order->MiddlePrice = Most;
		Order->bOnCredit = bOnCredit;
		EXPECT_TRUE(LoadsWithRegulars(SaveSim::WriteEconomy(Economy, S)), "the order loads before it is sold");
		AnswerHaggle(Economy, S, Id, EHaggleAnswer::MeetInMiddle, Events);
		EXPECT_TRUE(Economy.Regulars[Customer].LastPaidPerGram > 1e12, "it is sold, and they remember the price");
		EXPECT_TRUE(LoadsWithRegulars(SaveSim::WriteEconomy(Economy, S)), bOnCredit ? "sold on credit, the save loads again" : "sold for cash, the save loads again");
	}
}

SIM_TEST("money side: a new order never takes the number of one that is still open, even if the save's own count is behind")
{
	const FSetup& S = VersionThree();
	FEconomy Economy = PlayedDays(6);
	const int Open = Economy.Orders.back().Id;
	Economy.NextOrderId = 1;
	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, S);
	FEconomy Loaded = Fresh(S);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, S, Loaded, Notes, Problem), "it loads: " + Problem);
	EXPECT_TRUE(Loaded.NextOrderId > Open, "the next order's number is past every open one");
}

SIM_TEST("money side: a garbled day, customer, order, bill or regular is refused, not quietly swapped for a fresh one")
{
	const SaveSim::FEconomySave Good = SaveSim::WriteEconomy(PlayedDays(6), VersionThree());
	// The same section with one more copy of a field that should hold a set of fields,
	// and holds bytes that aren't one, or a plain number, or a set with nothing in it.
	const auto With = [&Good](SaveSim::FSection SaveSim::FEconomySave::*Part, std::uint16_t Tag, int Kind)
	{
		SaveSim::FFieldWriter Writer;
		if (Kind == 0)
		{
			Writer.WriteString(Tag, "abc");
		}
		else if (Kind == 1)
		{
			Writer.WriteObject(Tag, SaveSim::FFieldWriter());
		}
		else
		{
			Writer.WriteInt32(Tag, 5);
		}
		SaveSim::FBytes Extra = Writer.TakeBytes();
		if (Kind == 0)
		{
			Extra[2] = static_cast<std::uint8_t>(SaveSim::EFieldType::Object);
		}
		SaveSim::FEconomySave Save = Good;
		SaveSim::FBytes& Payload = (Save.*Part).Payload;
		Payload.insert(Payload.end(), Extra.begin(), Extra.end());
		return Save;
	};
	using FSave = SaveSim::FEconomySave;
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Money, 4, 0)), "a garbled day's money is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Money, 4, 2)), "a day's money that is a plain number is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Money, 5, 0)), "a garbled yesterday is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Orders, 1, 0)), "a garbled customer is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Orders, 1, 1)), "a customer with no name is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Orders, 2, 0)), "a garbled order is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Bills, 1, 0)), "a garbled bill is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Bills, 1, 1)), "a bill with no name is refused");
	EXPECT_TRUE(!LoadsWithRegulars(With(&FSave::Regulars, 2, 0)), "a garbled regular is refused");
}

SIM_TEST("money side: bytes that belong to another section, or to nothing, are refused, not loaded as a fresh cash jar")
{
	const SaveSim::FEconomySave Good = SaveSim::WriteEconomy(PlayedDays(6), VersionThree());
	SaveSim::FSection Empty;
	Empty.Version = 1;
	const std::pair<const char*, SaveSim::FSection> Bytes[] = {
		{ "nothing", Empty }, { "the clock", SaveSim::WriteClock({ 600 }) }, { "the cash jar", Good.Money },
		{ "the orders", Good.Orders }, { "the bills", Good.Bills }, { "the regulars", Good.Regulars },
	};
	const std::pair<const char*, SaveSim::FSection SaveSim::FEconomySave::*> Parts[] = {
		{ "the cash jar", &SaveSim::FEconomySave::Money }, { "the orders", &SaveSim::FEconomySave::Orders },
		{ "the bills", &SaveSim::FEconomySave::Bills }, { "the regulars", &SaveSim::FEconomySave::Regulars },
	};
	for (const auto& [Place, Part] : Parts)
	{
		for (const auto& [Name, Section] : Bytes)
		{
			SaveSim::FEconomySave Save = Good;
			Save.*Part = SaveSim::FSection{ (Good.*Part).Version, Section.Payload };
			const bool bOwn = std::string(Place) == Name;
			EXPECT_TRUE(LoadsWithRegulars(Save) == bOwn, std::string(Name) + "'s bytes as " + Place + (bOwn ? " load" : " are refused"));
		}
	}
}

SIM_TEST("the money side goes into the save store as one action and comes back after the game restarts")
{
	const FSetup& S = Setup();
	SimTest::FMemoryStorage Disk;
	const FEconomy Before = EveryFieldSet();
	{
		SaveSim::FSaveStore Store(Disk, "Run");
		Store.Load(SaveSim::CheckVersions);
		EXPECT_TRUE(Store.Apply(SaveSim::EconomyChanges(SaveSim::WriteEconomy(Before, S))), "the three sections are saved");
	}
	SaveSim::FSaveStore Reopened(Disk, "Run");
	const SaveSim::FLoadReport Report = Reopened.Load(SaveSim::CheckVersions);
	EXPECT_TRUE(Report.bLoaded, "the save loads again: " + Report.Problem);
	EXPECT_TRUE(Report.JournalRecordsApplied == 1, "cash, customers and rent were one journal record, so a crash keeps all of them or none");
	FEconomy After = Fresh(S, 999);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(Reopened.Find(SaveSim::Section::Money, ""), Reopened.Find(SaveSim::Section::Orders, ""),
		Reopened.Find(SaveSim::Section::Bills, ""), S, After, Notes, Problem), "the money side reads back: " + Problem);
	EXPECT_TRUE(SameEconomy(Before, After), "and it is exactly what was saved");
	EXPECT_TRUE(Notes.empty(), "with nothing left out");
}

// ---- An old save in a newer game ----

namespace
{
	// Everything the money side saves, regulars included, as one run of bytes to compare.
	SaveSim::FBytes SavedBytes(const FEconomy& Economy, const FSetup& ForSetup)
	{
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, ForSetup);
		SaveSim::FBytes Out = Saved.Money.Payload;
		for (const SaveSim::FSection* Section : { &Saved.Orders, &Saved.Bills, Saved.bHasRegulars ? &Saved.Regulars : nullptr })
		{
			if (Section != nullptr)
			{
				Out.insert(Out.end(), Section->Payload.begin(), Section->Payload.end());
			}
		}
		return Out;
	}

	// Saved and loaded into a game started with another seed, regulars and all. False if it won't load.
	bool SaveAndLoadAll(FEconomy& InOut, const FSetup& ForSetup)
	{
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(InOut, ForSetup);
		FEconomy Loaded = Fresh(ForSetup, 999);
		std::vector<std::string> Notes;
		std::string Problem;
		if (!SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Saved.bHasRegulars ? &Saved.Regulars : nullptr, ForSetup, Loaded, Notes, Problem) || !Notes.empty())
		{
			return false;
		}
		InOut = Loaded;
		return true;
	}
}

SIM_TEST("money side: the week saved by demo version one loads in versions 1 to 5, saves again the same, and plays three more weeks like a run that never stops")
{
	// The save is the played week kept in Tests/Fixtures: day 5, three orders open, rent two days off.
	bool bRead = false;
	SimTest::FMemoryStorage Disk;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/WeekVersion1/Run.fasave.hex", bRead);
	SaveSim::FLoadReport Report;
	const SaveSim::FSections Old = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bRead && Report.bLoaded, "the saved week is there to load");
	const auto Find = [&Old](std::uint16_t Type) -> const SaveSim::FSection*
	{
		const auto Found = Old.find(SaveSim::FSectionId{ Type, "" });
		return Found != Old.end() ? &Found->second : nullptr;
	};
	EXPECT_TRUE(Find(SaveSim::Section::Money) != nullptr && Find(SaveSim::Section::Regulars) == nullptr, "it has money, and nothing yet about what the regulars remember");

	for (int Version = 1; Version <= 5; ++Version)
	{
		const std::string In = "demo version " + std::to_string(Version) + ": ";
		const SimTest::FEconomyData Data = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", Version);
		const FSetup& S = Data.Setup;
		FEconomy Loaded = Fresh(S);
		std::vector<std::string> Notes;
		std::string Problem;
		const bool bLoaded = SaveSim::ReadEconomy(Find(SaveSim::Section::Money), Find(SaveSim::Section::Orders), Find(SaveSim::Section::Bills),
			Find(SaveSim::Section::Regulars), S, Loaded, Notes, Problem);
		EXPECT_TRUE(bLoaded && Notes.empty(), In + "the old week loads, with nobody left out: " + Problem + (Notes.empty() ? "" : Notes[0]));
		if (!bLoaded)
		{
			continue;
		}
		EXPECT_TRUE(DayOf(Loaded.Minute) == 5 && Loaded.Cash == 12700 && Loaded.Orders.size() == 3 && Loaded.NextOrderId == 11 && !Loaded.bEvicted,
			In + "the day, the cash and the open orders are the old run's");
		EXPECT_TRUE(Loaded.Bills.size() == 1 && Loaded.Bills[0].NextDueDay == 7 && Loaded.Bills[0].DaysLate == 0, In + "and rent is still due on day 7");

		FEconomy Again = Loaded;
		EXPECT_TRUE(SaveAndLoadAll(Again, S) && SavedBytes(Again, S) == SavedBytes(Loaded, S), In + "saved by this version and loaded, it is the same run to the byte");

		// Three more weeks, one played straight and one that quits and loads every hour.
		FEconomy Straight = Loaded;
		FEconomy Reloaded = Loaded;
		FEvents StraightEvents;
		FEvents ReloadedEvents;
		size_t StraightSeen = 0;
		size_t ReloadedSeen = 0;
		bool bAlwaysLoaded = true;
		const FMinute Start = (Loaded.Minute / MinutesPerHour + 1) * MinutesPerHour;
		for (FMinute Minute = Start; Minute <= Start + 21 * MinutesPerDay; Minute += MinutesPerHour)
		{
			AdvanceTo(Straight, S, Minute, StraightEvents);
			React(Straight, S, StraightEvents, StraightSeen);
			AdvanceTo(Reloaded, S, Minute, ReloadedEvents);
			React(Reloaded, S, ReloadedEvents, ReloadedSeen);
			bAlwaysLoaded = SaveAndLoadAll(Reloaded, S) && bAlwaysLoaded;
		}
		int Sales = 0;
		int RentDays = 0;
		for (const FEvent& Event : StraightEvents)
		{
			Sales += Event.Type == EEventType::SaleCompleted ? 1 : 0;
			RentDays += Event.Type == EEventType::BillPaid || Event.Type == EEventType::BillMissed ? 1 : 0;
		}
		std::printf("    demo version %d: %zu events in three more weeks, %d sales, %d rent days\n", Version, StraightEvents.size(), Sales, RentDays);
		EXPECT_TRUE(bAlwaysLoaded, In + "every hourly save of the three weeks loads");
		EXPECT_TRUE(SameEvents(StraightEvents, ReloadedEvents), In + "every text, knock, sale and rent day comes at the same minute for the same money");
		EXPECT_TRUE(SavedBytes(Straight, S) == SavedBytes(Reloaded, S), In + "and the two runs end as the same save, to the byte");
		EXPECT_TRUE(Sales > 10 && RentDays >= 2, In + "the old run really went on selling and paying rent");
	}
}

SIM_TEST("money side: a bill due further off than a year is a mistake in the table, so a run never saves a rent day it can't read back")
{
	const FSetup& S = Setup();
	EXPECT_TRUE(ValidateSetup(S).empty() && S.Bills.size() == 1, "the game's own tables are fine, with rent as their one bill");
	for (const int Days : { 365, 366, 2'000'001, std::numeric_limits<int>::max() })
	{
		const bool bFine = Days <= 365;
		for (const bool bFirstDay : { true, false })
		{
			FSetup Odd = S;
			(bFirstDay ? Odd.Bills[0].FirstDueDay : Odd.Bills[0].IntervalDays) = Days;
			const std::string What = std::string(bFirstDay ? "FirstDueDay " : "IntervalDays ") + std::to_string(Days);
			EXPECT_TRUE(ValidateSetup(Odd).empty() == bFine, What + (bFine ? " is fine" : " is reported"));
			if (bFine)
			{
				// Whatever the check lets through, a run with it saves and loads, on the first day and after the first rent.
				FEconomy Economy = Fresh(Odd);
				FEvents Events;
				EXPECT_TRUE(SaveAndLoadAll(Economy, Odd), What + ": the run loads on its first day");
				Economy.Cash = 100'000'00;
				AdvanceTo(Economy, Odd, StartOfDay(Odd.Bills[0].FirstDueDay + 2), Events);
				EXPECT_TRUE(Economy.Bills[0].NextDueDay > Odd.Bills[0].FirstDueDay && SaveAndLoadAll(Economy, Odd), What + ": and after rent was taken");
			}
		}
	}
}

// ---- Somebody at the door when you quit ----

SIM_TEST("quit and play again at any moment of a visit, in versions 1, 3 and 4: whoever was at the door is there again, with the very knock that was sent")
{
	for (const int Version : { 1, 3, 4 })
	{
		const std::string In = "demo version " + std::to_string(Version);
		const SimTest::FEconomyData Data = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", Version);
		const SimTest::FPreRollDataLoad PreRolls = SimTest::LoadPreRollData(RepoRoot() + "/Data", "VersionOne", Version);
		SimTest::FDoorSeen Seen;
		long Loads = 0;
		bool bAlwaysLoaded = true;
		// Saves and loads before every look with somebody at the door, and once in a while without.
		const auto Reload = [&](FEconomy& Economy)
		{
			if (!VisitorsAtDoor(Economy, Data.Setup).empty() || Economy.Minute % MinutesPerHour == 0)
			{
				++Loads;
				bAlwaysLoaded = SaveAndLoadAll(Economy, Data.Setup) && bAlwaysLoaded;
			}
		};
		for (std::uint64_t Seed = 1; Seed <= 30; ++Seed)
		{
			SimTest::WatchTheDoor(Data.Setup, Seed, 21, Seen, &PreRolls.Data, Reload);
		}
		SimTest::PrintDoorSeen((In + ", saved and loaded " + std::to_string(Loads) + " times").c_str(), Seen);
		EXPECT_TRUE(bAlwaysLoaded, In + ": every save loads");
		EXPECT_TRUE(Seen.Wrong == 0, In + ": " + std::to_string(Seen.Wrong) + " looks were wrong. The first: " + Seen.FirstWrong);
		EXPECT_TRUE(Loads > 5000 && Seen.Opened > 500 && Seen.Haggling > 500 && Seen.Together > 50 && Seen.FirstVisits > 50, In + ": there was enough to look at");
		EXPECT_TRUE(Version < 3 || (Seen.Remembering > 500 && Seen.Loyal > 500 && Seen.Wary > 500 && Seen.ChangedSince > 50), In + ": and enough to remember");
	}
}

SIM_TEST("a save made in version 1 with somebody at the door, loaded in version 3: they're there with the usual hello, and can be sold to")
{
	const FSetup& Old = Setup();
	const FSetup& New = VersionThree();
	FEconomy Economy = Fresh(Old, 3);
	FEvents Events;
	size_t Seen = 0;
	FEvents Knocks;
	SetPricePerGram(Economy, Old, Old.Rules.PlayerMinPricePerGram); // cheap enough for anybody, and fixed at the yes
	while (Knocks.empty() && Economy.Minute < 30 * MinutesPerDay)
	{
		const size_t Before = Events.size();
		AdvanceTo(Economy, Old, Economy.Minute + MinutesPerHour, Events);
		for (size_t Index = Before; Index < Events.size(); ++Index)
		{
			if (Events[Index].Type == EEventType::VisitorArrived)
			{
				Knocks.push_back(Events[Index]);
			}
		}
		if (Knocks.empty())
		{
			React(Economy, Old, Events, Seen);
		}
	}
	EXPECT_TRUE(Knocks.size() == 1, "somebody knocks");
	if (Knocks.empty())
	{
		return;
	}
	// Twice: as version 1 saves it, and as a save from before the minute of the knock was kept.
	for (const bool bNoKnockMinute : { false, true })
	{
		for (FOrder& Order : Economy.Orders)
		{
			Order.KnockMinute = bNoKnockMinute ? 0 : Order.KnockMinute;
		}
		const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, Old);
		FEconomy Loaded = Fresh(New, 999);
		std::vector<std::string> Notes;
		std::string Problem;
		EXPECT_TRUE(!Saved.bHasRegulars && SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, nullptr, New, Loaded, Notes, Problem) && Notes.empty(),
			"the old save loads in version 3: " + Problem);
		EXPECT_TRUE(SimTest::EventTexts(VisitorsAtDoor(Loaded, New)) == SimTest::EventTexts(Knocks),
			"the knock is the same one:\n      " + SimTest::EventTexts(VisitorsAtDoor(Loaded, New)) + "\n    was\n      " + SimTest::EventTexts(Knocks));
		FEvents After;
		const FBag Bag{ New.PackageSizes[static_cast<size_t>(Knocks[0].Package)].Grams, PlantSim::EGrade::Good, 100.f };
		const EOfferResult Result = OfferBag(Loaded, New, Knocks[0].OrderId, Bag, After);
		EXPECT_TRUE(Result == EOfferResult::Sold && VisitorsAtDoor(Loaded, New).empty(), "they buy (" + std::to_string(static_cast<int>(Result)) + "), and then nobody is there");
	}
}
