// Tests for bigger bags in the selling model: the order, the price, the week's money, the save
// and the phone. The rule by itself is tested in BiggerBagsTests.cpp, and random players meet it
// in FuzzSellTests.cpp.
//
// No preset has it on yet, so these tests switch it on (BiggerBagWorld.h).

#include "BiggerBagWorld.h"
#include "EconomyData.h"
#include "SaveCoverageLists.h"
#include "SaveFixtureMaker.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Economy/BiggerBags.h"
#include "Economy/EconomyModel.h"
#include "Phone/PhoneLog.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <string>
#include <vector>

using namespace EconomySim;
using SaveSim::FEconomySave;
using SaveSim::FFieldReader;
using SaveSim::FFieldWriter;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const FSetup& Tables(int Version)
	{
		static const FSetup One = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne").Setup;
		static const FSetup Three = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 3).Setup;
		return Version == 1 ? One : Three;
	}

	constexpr int FromDay = 15;

	// Savings enough to outlast the rent, a price everybody pays, and bigger bags from day 15.
	FSetup Bigger(int Version = 1)
	{
		FSetup Setup = SimTest::WhoBuyBigger(Tables(Version), RepoRoot() + "/Data", FromDay);
		Setup.Rules.StartingCash = 20000 * CentsPerDollar;
		Setup.Rules.StartingPricePerGram = 900;
		return Setup;
	}

	template <typename RowType>
	int IndexOf(const std::vector<RowType>& Rows, const std::string& Name)
	{
		for (size_t Index = 0; Index < Rows.size(); ++Index)
		{
			if (Rows[Index].Name == Name)
			{
				return static_cast<int>(Index);
			}
		}
		EXPECT_TRUE(false, "there is a row called " + Name);
		return 0;
	}

	const FBiggerBag& BiggerOf(const FEconomy& Economy, const FSetup& Setup, const char* Who)
	{
		return Economy.Customers[static_cast<size_t>(IndexOf(Setup.Customers, Who))].Bigger;
	}

	// What a player does with a bag: its weight as a share of what was asked for.
	using FHand = std::function<float(const FEconomy&, const FOrder&)>;

	float Exact(const FEconomy&, const FOrder&)
	{
		return 1.f;
	}

	// Says yes to every text and hands every visitor a bag, from where the economy is to the end of LastDay.
	void Play(FEconomy& Economy, const FSetup& Setup, int LastDay, const FHand& Hand, FEvents& Events, const std::function<void()>& EachStep = {})
	{
		const FMinute End = static_cast<FMinute>(LastDay) * MinutesPerDay;
		while (Economy.Minute < End)
		{
			AdvanceTo(Economy, Setup, std::min(End, Economy.Minute + 10), Events);
			const std::vector<FOrder> Open = Economy.Orders;
			for (const FOrder& Order : Open)
			{
				AnswerOrder(Economy, Setup, Order.Id, true, Events);
				if (Order.Status == EOrderStatus::AtDoor)
				{
					FBag Bag;
					Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams * Hand(Economy, Order);
					OfferBag(Economy, Setup, Order.Id, Bag, Events);
				}
			}
			if (EachStep)
			{
				EachStep();
			}
		}
	}

	FEconomy Start(const FSetup& Setup, std::uint64_t Seed, FEvents& Events)
	{
		return NewEconomy(Setup, Setup.Rules.WakeUpHour * MinutesPerHour, Seed, Events);
	}

	bool Load(const FEconomySave& Saved, const FSetup& Setup, FEconomy& Out, std::vector<std::string>& Notes, std::string& Problem)
	{
		FEvents Ignored;
		Out = NewEconomy(Setup, 0, 7, Ignored);
		return SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Saved.bHasRegulars ? &Saved.Regulars : nullptr, Setup, Out, Notes, Problem);
	}

	bool Same(const FEconomySave& Left, const FEconomySave& Right)
	{
		return Left.Money == Right.Money && Left.Orders == Right.Orders && Left.Bills == Right.Bills && Left.bHasRegulars == Right.bHasRegulars
			&& (!Left.bHasRegulars || Left.Regulars == Right.Regulars);
	}
}

SIM_TEST("bigger bags on real orders: fair bags bring each of them up to their top size, one step at a time, and their first text for each says so once")
{
	const FSetup Setup = Bigger();
	FEvents Events;
	FEconomy Economy = Start(Setup, 3, Events);
	Play(Economy, Setup, 70, Exact, Events);
	for (const char* const Name : { "Lenny", "Kai", "Nadia" })
	{
		const int Who = IndexOf(Setup.Customers, Name);
		const FCustomer& Row = Setup.Customers[static_cast<size_t>(Who)];
		std::map<int, int> Said;
		int Biggest = Row.UsualOrder;
		int BagsAtThisSize = 0;
		for (const FEvent& Event : Events)
		{
			if (Event.Customer != Who || (Event.Type != EEventType::OrderTexted && Event.Type != EEventType::SaleCompleted))
			{
				continue;
			}
			const std::string& Size = Setup.PackageSizes[static_cast<size_t>(Event.Package)].Name;
			if (Event.Type == EEventType::SaleCompleted)
			{
				BagsAtThisSize += DayOf(Event.Minute) >= FromDay ? 1 : 0;
				const FCents Full = BagPrice(static_cast<FCents>(std::llround(900.0 * static_cast<double>(PriceShareFor(Setup, Who, Event.Package, DayOf(Event.Minute))))),
					Setup.PackageSizes[static_cast<size_t>(Event.Package)].Grams);
				EXPECT_TRUE(Event.Amount == Full, std::string(Name) + " pays your price at the size's share for " + Size);
				continue;
			}
			EXPECT_TRUE(Event.Package == Row.UsualOrder || DayOf(Event.Minute) >= FromDay, "nothing bigger before day 15");
			if (Event.Package > Biggest)
			{
				EXPECT_TRUE(Event.Package == Biggest + 1 && BagsAtThisSize >= 2, std::string(Name) + " goes up one size at a time, after two bags: " + Size);
				EXPECT_TRUE(Event.MemoryLine == "OrderStepUp_" + Size && Event.Line == ELine::Order, "and says so: " + Event.MemoryLine);
				Biggest = Event.Package;
				BagsAtThisSize = 0;
			}
			Said[Event.Package] += Event.MemoryLine.empty() ? 0 : 1;
		}
		EXPECT_TRUE(Biggest == Row.TopOrder, std::string(Name) + " got to their top size, and no further");
		for (const auto& [Package, Times] : Said)
		{
			EXPECT_TRUE(Times == (Package == Row.UsualOrder ? 0 : 1), std::string(Name) + " says it once for each size");
		}
	}
}

SIM_TEST("bigger bags on real orders: a thin bag they notice takes them back one size, and an unnoticed one doesn't")
{
	const FSetup Setup = Bigger();
	const int Lenny = IndexOf(Setup.Customers, "Lenny");
	FEvents Events;
	FEconomy Economy = Start(Setup, 3, Events);
	Play(Economy, Setup, 60, Exact, Events);
	EXPECT_TRUE(BiggerOf(Economy, Setup, "Lenny").Package == IndexOf(Setup.PackageSizes, "Ounce"), "Lenny is on ounces");
	int Bags = 0;
	Events.clear();
	const auto Thin = [&](float Short)
	{
		return [&Bags, Lenny, Short, &Setup](const FEconomy&, const FOrder& Order)
		{
			const float Grams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
			return Order.Customer == Lenny && Bags++ == 0 ? 1.f - Short / Grams : 1.f;
		};
	};
	FEconomy Unnoticed = Economy;
	Play(Unnoticed, Setup, 64, Thin(0.1f), Events);
	EXPECT_TRUE(Bags > 0 && BiggerOf(Unnoticed, Setup, "Lenny").Package == IndexOf(Setup.PackageSizes, "Ounce"), "a tenth of a gram short: he never knew");
	Bags = 0;
	while (Bags == 0)
	{
		Play(Economy, Setup, DayOf(Economy.Minute), Thin(1.f), Events);
	}
	EXPECT_TRUE(BiggerOf(Economy, Setup, "Lenny").Package == IndexOf(Setup.PackageSizes, "Half") && BiggerOf(Economy, Setup, "Lenny").FairBags == 0, "a gram short: back to halves");
}

SIM_TEST("bigger bags on real orders: switched off, a run is event for event and byte for byte the run of tables that know nothing of them")
{
	for (const int Version : { 1, 3 })
	{
		for (const std::uint64_t Seed : { 1ull, 2ull, 3ull, 4ull })
		{
			FSetup Off = Bigger(Version);
			Off.Rules.BagsToStepUp = 0;
			Off.Rules.bCanOfferLess = Seed % 2 == 0;
			FSetup Never = Off; // every new number as if its column weren't there
			Never.Rules.BiggerBagsFromDay = 0;
			Never.Rules.BagsAWeekCovered = 0;
			for (FPackageSize& Size : Never.PackageSizes)
			{
				Size.PriceShare = 1.f;
			}
			for (FCustomer& Customer : Never.Customers)
			{
				Customer.TopOrder = -1;
			}
			const FHand Hand = [](const FEconomy& Economy, const FOrder& Order) { return (Order.Id + Economy.Today.Day) % 5 == 0 ? 0.85f : 1.f; };
			FEvents Events;
			FEvents Others;
			FEconomy One = Start(Off, Seed, Events);
			FEconomy Other = Start(Never, Seed, Others);
			Play(One, Off, 60, Hand, Events);
			Play(Other, Never, 60, Hand, Others);
			const std::string Where = "version " + std::to_string(Version) + ", seed " + std::to_string(Seed) + ": ";
			EXPECT_TRUE(Events.size() == Others.size() && Events.size() > 100, Where + "as many events");
			for (size_t Index = 0; Index < std::min(Events.size(), Others.size()); ++Index)
			{
				const FEvent& X = Events[Index];
				const FEvent& Y = Others[Index];
				EXPECT_TRUE(X.Type == Y.Type && X.Minute == Y.Minute && X.Customer == Y.Customer && X.OrderId == Y.OrderId && X.Package == Y.Package
					&& X.Amount == Y.Amount && X.Line == Y.Line && X.BagLine == Y.BagLine && X.MemoryLine == Y.MemoryLine && X.TrustEvent == Y.TrustEvent
					&& !(X.Grams < Y.Grams) && !(X.Grams > Y.Grams), Where + "event " + std::to_string(Index) + " is the same");
			}
			const FEconomySave Saved = SaveSim::WriteEconomy(One, Off);
			EXPECT_TRUE(Same(Saved, SaveSim::WriteEconomy(Other, Never)), Where + "the same bytes");
			for (const FFieldReader& Customer : FFieldReader(Saved.Orders.Payload).ReadObjects(1))
			{
				EXPECT_TRUE(!Customer.Has(260), "nothing at number 260");
			}
		}
	}
}

SIM_TEST("bigger bags on real orders: before their day a run plays as if they were switched off")
{
	FSetup Off = Bigger(3);
	Off.Rules.BagsToStepUp = 0;
	FSetup Later = Bigger(3);
	Later.Rules.BiggerBagsFromDay = 31;
	FEvents Events;
	FEvents Others;
	FEconomy One = Start(Off, 5, Events);
	FEconomy Other = Start(Later, 5, Others);
	Play(One, Off, 29, Exact, Events);
	Play(Other, Later, 29, Exact, Others);
	EXPECT_TRUE(Same(SaveSim::WriteEconomy(One, Off), SaveSim::WriteEconomy(Other, Later)), "the same bytes");
}

SIM_TEST("bigger bags on real orders: money to spare never costs the next bag, and paying since payday is remembered")
{
	const FSetup Setup = Bigger();
	const int Lenny = IndexOf(Setup.Customers, "Lenny");
	const int Ounce = IndexOf(Setup.PackageSizes, "Ounce");
	FEvents Events;
	FEconomy Economy = NewEconomy(Setup, StartOfDay(20) + 12 * MinutesPerHour, 7, Events);
	FCustomerState& State = Economy.Customers[static_cast<size_t>(Lenny)];
	const BiggerBagSim::FRules Rules = BiggerBagSim::RulesOf(Setup.Rules);
	const FCustomer& Row = Setup.Customers[static_cast<size_t>(Lenny)];
	const BiggerBagSim::FPerson Person{ Row.UsualOrder, Row.TopOrder };
	FOrder Order;
	Order.Customer = Lenny;
	Order.Package = Ounce;
	for (const float Scale : { 1.f, 1.25f, 1.5f, 2.2f })
	{
		State.Bigger = { Ounce, 0, Scale, false, false };
		State.BudgetLeft = BiggerBagSim::WeekMoney(Rules, Setup.PackageSizes, Person, State.Bigger, Row.PaysPerGram, Row.WeeklyBudget, Scale, 20);
		for (const FCents More : { 0, 700, 4000, 9000 })
		{
			FEconomy Rich = Economy;
			FCents& Budget = Rich.Customers[static_cast<size_t>(Lenny)].BudgetLeft;
			Budget += More;
			Order.AskPrice = BiggerBagSim::BagWorth(Rules, Setup.PackageSizes, Person, Row.PaysPerGram, Ounce, Scale, 20);
			const FCents Spare = MoneyToSpare(Rich, Setup, Order);
			const FCents After = Budget - Order.AskPrice;
			const int Asks = BiggerBagSim::AsksFor(Rules, Setup.PackageSizes, Person, State.Bigger, Row.PaysPerGram, After, Scale, 20);
			EXPECT_TRUE(Asks == Ounce && BiggerBagSim::AsksFor(Rules, Setup.PackageSizes, Person, State.Bigger, Row.PaysPerGram, After - Spare, Scale, 20) == Ounce,
				"spending it all, his next bag is still an ounce, at " + std::to_string(Scale));
			EXPECT_TRUE(Spare >= 0 && Spare < BiggerBagSim::BagWorth(Rules, Setup.PackageSizes, Person, Row.PaysPerGram, Row.UsualOrder, Scale, 20),
				"and it's too little for even his usual");
		}
	}

	// On real visits: sell them everything they can spare, and they still ask for the same bag next.
	int Visits = 0;
	int StepsUp = 0;
	for (const FCents PerGram : { 700, 800, 900, 1000 })
	{
		FSetup Cheap = Setup;
		Cheap.Rules.StartingPricePerGram = PerGram;
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			FEconomy Run = Start(Cheap, Seed, Events);
			Play(Run, Cheap, 50, [&](const FEconomy& At, const FOrder& Visit)
			{
				const size_t Who = static_cast<size_t>(Visit.Customer);
				const FOrder* const Door = FindOrder(At, Visit.Id);
				if (DayOf(At.Minute) < FromDay || Door == nullptr || Door->Status != EOrderStatus::AtDoor || Door->bOnCredit)
				{
					return 1.f;
				}
				const FCustomer& Buyer = Cheap.Customers[Who];
				const auto NextSize = [&](FEconomy Fork)
				{
					FBag Bag;
					Bag.Grams = Cheap.PackageSizes[static_cast<size_t>(Visit.Package)].Grams;
					FEvents Ignored;
					OfferBag(Fork, Cheap, Visit.Id, Bag, Ignored);
					const FCustomerState& Then = Fork.Customers[Who];
					StepsUp += Then.Bigger.Package > At.Customers[Who].Bigger.Package && Then.Bigger.bToSay ? 1 : 0;
					return BiggerBagSim::AsksFor(BiggerBagSim::RulesOf(Cheap.Rules), Cheap.PackageSizes, { Buyer.UsualOrder, Buyer.TopOrder }, Then.Bigger,
						Buyer.PaysPerGram, Then.BudgetLeft, Then.Bigger.LastScale, DayOf(Fork.Minute));
				};
				FEconomy Sold = At;
				Sold.Customers[Who].BudgetLeft -= MoneyToSpare(At, Cheap, *Door);
				EXPECT_TRUE(Sold.Customers[Who].BudgetLeft >= 0 && NextSize(Sold) == NextSize(At), "the extras cost " + Buyer.Name + "'s next bag nothing");
				++Visits;
				return 1.f;
			}, Events);
		}
	}
	EXPECT_TRUE(Visits > 300 && StepsUp > 50, "visits were tried, and some took them up a size");

	// A sale is remembered until their payday, whatever happened to their money since.
	FEconomy Run = Start(Setup, 3, Events);
	size_t Seen = Events.size();
	std::vector<bool> bPaid(Setup.Customers.size(), false);
	int Paid = 0;
	int DayBefore = DayOf(Run.Minute);
	Play(Run, Setup, 45, Exact, Events, [&]
	{
		const int Day = DayOf(Run.Minute);
		for (size_t Index = 0; Index < bPaid.size() && Day != DayBefore; ++Index)
		{
			bPaid[Index] = bPaid[Index] && Setup.Customers[Index].PayDay != WeekdayOf(Setup.Rules, Day);
		}
		DayBefore = Day;
		for (; Seen < Events.size(); ++Seen)
		{
			if (Events[Seen].Type == EEventType::SaleCompleted && DayOf(Events[Seen].Minute) >= FromDay)
			{
				bPaid[static_cast<size_t>(Events[Seen].Customer)] = true;
				++Paid;
			}
		}
		for (size_t Index = 0; Index < bPaid.size(); ++Index)
		{
			EXPECT_TRUE(Run.Customers[Index].Bigger.bBought == bPaid[Index], "bought since payday, day " + std::to_string(Day));
		}
	});
	EXPECT_TRUE(Paid > 10, "bags were sold");
}

SIM_TEST("bigger bags on real orders: the first text for a bigger size says so, even with a memory to talk about")
{
	const FSetup Setup = Bigger(3);
	const int Lenny = IndexOf(Setup.Customers, "Lenny");
	for (const bool bNews : { false, true })
	{
		FEvents Events;
		FEconomy Economy = NewEconomy(Setup, StartOfDay(20), 7, Events);
		FCustomerState& State = Economy.Customers[static_cast<size_t>(Lenny)];
		State.Bigger = { IndexOf(Setup.PackageSizes, "Half"), 0, 1.f, bNews, false };
		State.bHasTexted = true;
		State.Visits = 5;
		State.BudgetLeft = 50000;
		State.Urge = 1.0;
		FRegular& Regular = Economy.Regulars[static_cast<size_t>(Lenny)];
		Regular.bHasBought = true;
		FMemory Light;
		Light.Event = ETrustEvent::LightBag;
		Light.Minute = Economy.Minute;
		Light.Strength = 60.0;
		Light.Detail = 3.f;
		Regular.Memories.push_back(Light);
		const FEvent* First = nullptr;
		for (FMinute Minute = Economy.Minute; First == nullptr && Minute < StartOfDay(30); Minute += 10)
		{
			AdvanceTo(Economy, Setup, Minute, Events);
			for (const FEvent& Event : Events)
			{
				First = First == nullptr && Event.Type == EEventType::OrderTexted && Event.Customer == Lenny && Event.Package == State.Bigger.Package ? &Event : First;
			}
		}
		EXPECT_TRUE(First != nullptr, "Lenny asks for a half");
		if (First == nullptr)
		{
			return;
		}
		EXPECT_TRUE(bNews ? First->MemoryLine == "OrderStepUp_Half" && First->TrustEvent == ETrustEvent::None
			: !First->MemoryLine.empty() && First->MemoryLine.rfind("OrderStepUp_", 0) != 0, "the text is about \"" + First->MemoryLine + "\", line " + std::to_string(static_cast<int>(First->Line)) + " on day " + std::to_string(DayOf(First->Minute)) + (First->bOnCredit ? ", on credit" : ""));
	}
}

SIM_TEST("bigger bags on real orders: whoever paid since payday is short for real, whatever their money says, and credit isn't paying")
{
	// The only reason to push is being short of money, everybody pushes, and nobody bluffs.
	FSetup Setup = Bigger(3);
	Setup.Rules.bDiscountTries = true;
	const int Kai = IndexOf(Setup.Customers, "Kai");
	Setup.Haggle.Reasons.erase(std::remove_if(Setup.Haggle.Reasons.begin(), Setup.Haggle.Reasons.end(),
		[](const HaggleSim::FReason& Reason) { return Reason.TrueWhen != HaggleSim::ETrueWhen::PaydayNear; }), Setup.Haggle.Reasons.end());
	EXPECT_TRUE(Setup.Haggle.Reasons.size() == 1 && Setup.Haggle.People.size() == Setup.Customers.size(), "the reason is there");
	if (Setup.Haggle.Reasons.size() != 1)
	{
		return;
	}
	Setup.Haggle.Reasons[0].Amount = 0.f; // a payday coming up is no reason here
	Setup.Haggle.Reasons[0].bCanBluff = false;
	Setup.Haggle.People[static_cast<size_t>(Kai)].DiscountTryChance = 1.f;
	for (const bool bBought : { false, true })
	{
		int Doors = 0;
		int Pushed = 0;
		FEvents Events;
		FEconomy Economy = Start(Setup, 3, Events);
		Play(Economy, Setup, 60, [&](const FEconomy& At, const FOrder& Visit)
		{
			if (Visit.Customer == Kai && !Visit.bFirstOrder && !Visit.bOnCredit && DayOf(At.Minute) >= FromDay)
			{
				FEconomy Fork = At;
				Fork.Customers[static_cast<size_t>(Kai)].BudgetLeft = 100000; // plenty, so only the flag can tell
				Fork.Customers[static_cast<size_t>(Kai)].Bigger.bBought = bBought;
				FBag Bag;
				Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Visit.Package)].Grams;
				FEvents Ignored;
				OfferBag(Fork, Setup, Visit.Id, Bag, Ignored);
				const FOrder* const Then = FindOrder(Fork, Visit.Id);
				++Doors;
				Pushed += Then != nullptr && Then->Haggle.Reason == 0 && Then->Haggle.bReasonTrue ? 1 : 0;
			}
			return 1.f;
		}, Events);
		EXPECT_TRUE(Doors > 5 && (bBought ? Pushed > 0 : Pushed == 0), std::to_string(Pushed) + " of " + std::to_string(Doors) + " pushed");
	}

	FEvents Events;
	FEconomy Economy = Start(Setup, 3, Events);
	int Credit = 0;
	Play(Economy, Setup, 60, [&](const FEconomy& At, const FOrder& Visit)
	{
		if (DayOf(At.Minute) >= FromDay && Visit.Status == EOrderStatus::AtDoor)
		{
			FEconomy Fork = At;
			for (FOrder& Open : Fork.Orders)
			{
				Open.bOnCredit = Open.bOnCredit || Open.Id == Visit.Id;
			}
			Fork.Customers[static_cast<size_t>(Visit.Customer)].Bigger.bBought = false;
			FBag Bag;
			Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Visit.Package)].Grams;
			FEvents Said;
			OfferBag(Fork, Setup, Visit.Id, Bag, Said);
			if (std::any_of(Said.begin(), Said.end(), [](const FEvent& Event) { return Event.Type == EEventType::SaleCompleted && Event.bOnCredit; }))
			{
				++Credit;
				EXPECT_TRUE(!Fork.Customers[static_cast<size_t>(Visit.Customer)].Bigger.bBought, "a bag on credit isn't paid for");
			}
		}
		return 1.f;
	}, Events);
	EXPECT_TRUE(Credit > 5, "bags went on credit");
}

SIM_TEST("bigger bags switched off: a smaller bag you offered forgives a price only as much as its own rounding")
{
	FSetup Setup = Bigger(3);
	Setup.Rules.BagsToStepUp = 0;
	Setup.Rules.bCanOfferLess = true;
	const int Eighth = IndexOf(Setup.PackageSizes, "Eighth");
	const int Gram = IndexOf(Setup.PackageSizes, "Gram");
	int Tried = 0;
	FEvents Events;
	FEconomy Economy = Start(Setup, 5, Events);
	Play(Economy, Setup, 20, [&](const FEconomy& At, const FOrder& Visit)
	{
		const size_t Who = static_cast<size_t>(Visit.Customer);
		if (Tried < 5 && Visit.Package == Eighth && !Visit.bOnCredit && At.Regulars[Who].bHasBought)
		{
			++Tried;
			// Half a dollar on one gram is 50 cents a gram. Their usual eighth's rounding, 14 more, isn't forgiven.
			for (const double Off : { 40.0, 57.0 })
			{
				FEconomy Fork = At;
				for (FOrder& Open : Fork.Orders)
				{
					if (Open.Id == Visit.Id)
					{
						Open.Package = Gram;
						Open.Offer.Asked = Eighth;
						Open.AskPrice = 900;
					}
				}
				Fork.Regulars[Who].LastPaidPerGram = 900.0 - Off;
				FBag Bag;
				Bag.Grams = 1.f;
				FEvents Said;
				OfferBag(Fork, Setup, Visit.Id, Bag, Said);
				const bool bSold = std::any_of(Said.begin(), Said.end(), [](const FEvent& Event) { return Event.Type == EEventType::SaleCompleted && Event.Amount == 900; });
				const bool bDearer = std::any_of(Said.begin(), Said.end(), [](const FEvent& Event) { return Event.TrustEvent == ETrustEvent::PriceAboveUsual; });
				EXPECT_TRUE(bSold && bDearer == (Off > 50.0), "a gram " + std::to_string(Off) + " cents dearer than last time");
			}
		}
		return 1.f;
	}, Events);
	EXPECT_TRUE(Tried == 5, "eighths were sold");
}

SIM_TEST("bigger bags on real orders: a top size that comes down in the tables is no news, and broken numbers are caught")
{
	const FSetup Setup = Bigger();
	const int Lenny = IndexOf(Setup.Customers, "Lenny");
	FSetup Smaller = Setup;
	Smaller.Customers[static_cast<size_t>(Lenny)].TopOrder = -1;
	const FCustomer& Row = Smaller.Customers[static_cast<size_t>(Lenny)];
	const FBiggerBag OnOunces{ IndexOf(Setup.PackageSizes, "Ounce"), 0, 1.f, true, false };
	const BiggerBagSim::FStep Step = BiggerBagSim::AfterBag(BiggerBagSim::RulesOf(Smaller.Rules), Smaller.PackageSizes, { Row.UsualOrder, Row.TopOrder }, OnOunces,
		BiggerBagSim::EBagResult::Fair, 20);
	EXPECT_TRUE(Step.State.Package == Row.UsualOrder && !Step.State.bToSay && !Step.bSteppedUp, "back on his usual, with nothing to say about it");

	// A save that says so about their usual size, which no run makes: it is dropped at the next bag, and never said.
	FEvents Events;
	FEconomy Economy = NewEconomy(Setup, StartOfDay(20), 7, Events);
	Economy.Customers[static_cast<size_t>(Lenny)].Bigger = { -1, 0, 1.f, true, false };
	Play(Economy, Setup, 27, Exact, Events);
	int Texts = 0;
	for (const FEvent& Event : Events)
	{
		if (Event.Type == EEventType::OrderTexted && Event.Customer == Lenny && Event.Package == Row.UsualOrder)
		{
			++Texts;
			EXPECT_TRUE(Event.MemoryLine.rfind("OrderStepUp_", 0) != 0, "no news about his ordinary quarter");
		}
	}
	EXPECT_TRUE(Texts > 0, "he asked for his usual");

	EXPECT_TRUE(ValidateSetup(Setup).empty(), "the tables are fine");
	for (const float Share : { 0.f, -0.5f, 1.2f, std::nanf("") })
	{
		FSetup Broken = Setup;
		Broken.PackageSizes.back().PriceShare = Share;
		EXPECT_TRUE(ValidateSetup(Broken).size() == 1, "a share of " + std::to_string(Share) + " is caught");
	}
	FSetup Broke = Setup;
	Broke.Rules.BagsAWeekCovered = 0;
	EXPECT_TRUE(ValidateSetup(Broke).size() == 1, "bigger bags nobody could pay for are caught");
}

SIM_TEST("bigger bags on real orders: the week's money covers two of the size they're on, and nobody asks for a bag they can't pay for")
{
	const FSetup Setup = Bigger();
	for (const std::uint64_t Seed : { 1ull, 2ull, 3ull, 4ull })
	{
		FEvents Events;
		FEconomy Economy = Start(Setup, Seed, Events);
		size_t Read = 0;
		Play(Economy, Setup, 70, Exact, Events, [&]
		{
			for (; Read < Events.size(); ++Read)
			{
				const FEvent& Event = Events[Read];
				if (Event.Type != EEventType::OrderTexted)
				{
					continue;
				}
				const FCustomer& Row = Setup.Customers[static_cast<size_t>(Event.Customer)];
				const FCents Costs = BiggerBagSim::BagWorth(BiggerBagSim::RulesOf(Setup.Rules), Setup.PackageSizes, { Row.UsualOrder, Row.TopOrder }, Row.PaysPerGram,
					Event.Package, 1.f, DayOf(Event.Minute));
				EXPECT_TRUE(Economy.Customers[static_cast<size_t>(Event.Customer)].BudgetLeft >= Costs, Row.Name + " can pay for the bag they ask for");
			}
		});
	}
	// Nadia's payday comes as a week's money for the size she's on.
	FEvents Events;
	FEconomy Economy = Start(Setup, 3, Events);
	Play(Economy, Setup, 60, Exact, Events);
	const size_t Nadia = static_cast<size_t>(IndexOf(Setup.Customers, "Nadia"));
	const int Friday = 61 + (static_cast<int>(Setup.Customers[Nadia].PayDay) - static_cast<int>(WeekdayOf(Setup.Rules, 61)) + 7) % 7;
	Economy.Orders.clear();
	AdvanceTo(Economy, Setup, StartOfDay(Friday) + 1, Events);
	EXPECT_TRUE(Economy.Customers[Nadia].Bigger.Package == IndexOf(Setup.PackageSizes, "Half"), "she's on halves");
	EXPECT_NEAR(static_cast<double>(Economy.Customers[Nadia].BudgetLeft), 2.0 * 9700.0, 0.5, "two halves of Good bud at $97");
}

SIM_TEST("bigger bags with regulars who remember: another size at the same price a gram is no news about the price")
{
	const FSetup Setup = Bigger(3);
	for (const FCents PerGram : { 850, 900, 875 })
	{
		FEvents Events;
		FEconomy Economy = Start(Setup, 5, Events);
		SetPricePerGram(Economy, Setup, PerGram);
		int Bags = 0;
		// Now and then a thin one, so the sizes go down as well as up.
		Play(Economy, Setup, 90, [&Bags](const FEconomy&, const FOrder&) { return ++Bags % 9 == 0 ? 0.9f : 1.f; }, Events);
		int Big = 0;
		int News = 0;
		for (const FEvent& Event : Events)
		{
			const bool bSale = Event.Type == EEventType::SaleCompleted;
			Big += bSale && Event.Package > Setup.Customers[static_cast<size_t>(Event.Customer)].UsualOrder ? 1 : 0;
			News += Event.Type == EEventType::Remembered && (Event.TrustEvent == ETrustEvent::PriceAboveUsual || Event.TrustEvent == ETrustEvent::PriceBelowUsual) ? 1 : 0;
		}
		EXPECT_TRUE(Big > 10 && News == 0, std::to_string(PerGram) + " cents a gram: " + std::to_string(Big) + " big bags, " + std::to_string(News) + " words about the price");
	}
}

SIM_TEST("bigger bags and offering less: a smaller bag goes at the big one's price a gram, and doesn't count as a fair bag toward the next size")
{
	FSetup Setup = Bigger();
	Setup.Rules.bCanOfferLess = true;
	Setup.Customers[static_cast<size_t>(IndexOf(Setup.Customers, "Lenny"))].TakesHalfChance = 1.f;
	const int Ounce = IndexOf(Setup.PackageSizes, "Ounce");
	const int Half = IndexOf(Setup.PackageSizes, "Half");
	const FMinute Noon = StartOfDay(30) + 12 * MinutesPerHour;
	FEvents Events;
	FEconomy Economy = NewEconomy(Setup, Noon, 7, Events);
	Economy.Orders.clear();
	FOrder Order;
	Order.Id = 5;
	Order.Customer = IndexOf(Setup.Customers, "Lenny");
	Order.Package = Ounce;
	Order.Status = EOrderStatus::Texted;
	Order.TextMinute = Noon - 5;
	Order.VisitMinute = Noon + 5 * MinutesPerHour;
	Economy.Orders.push_back(Order);
	Economy.NextOrderId = 6;
	FBiggerBag& Bigger = Economy.Customers[static_cast<size_t>(Order.Customer)].Bigger;
	Bigger = { Half, 1, 1.f, false };
	PhoneSim::FLog Log;
	PhoneSim::MatchOrders(Log, Economy, Setup);
	EXPECT_TRUE(AskingPriceFor(Economy, Setup, Order.Customer, Ounce) == 12600, "an ounce at $9.00 a gram on the phone is $126");
	Events.clear();
	EXPECT_TRUE(OfferLess(Economy, Setup, 5, Half, 14.f, 0, Events) && Events.front().Amount == 6300, "a half out of a $126 ounce is $63, not the $76 of a half they asked for");
	EXPECT_TRUE(Economy.Orders[0].Status == EOrderStatus::Accepted, "he takes it");
	for (const FEvent& Event : Events)
	{
		PhoneSim::Heard(Log, Event, Setup, Economy.PricePerGram);
	}
	AdvanceTo(Economy, Setup, Order.VisitMinute, Events);
	FBag Bag;
	Bag.Grams = 14.f;
	EXPECT_TRUE(OfferBag(Economy, Setup, 5, Bag, Events) == EOfferResult::Sold && Bigger.Package == Half && Bigger.FairBags == 1, "it counts neither for nor against him");
	// The phone's price for a card that ends without one: today's, at the same share.
	FEvent Evicted;
	Evicted.Type = EEventType::Evicted;
	PhoneSim::Heard(Log, Evicted, Setup, Economy.PricePerGram);
	EXPECT_TRUE(Log.Cards.size() == 1 && Log.Cards[0].Price == 6300, "and the card says $63");
}

SIM_TEST("bigger bags, the save: a run goes on the same after a load on any day, and a size that has left the tables puts them back on their usual")
{
	const FSetup Setup = Bigger(3);
	FEvents Events;
	FEconomy Economy = Start(Setup, 11, Events);
	int Steps = 0;
	Play(Economy, Setup, 45, Exact, Events, [&]
	{
		if (++Steps % 97 != 0)
		{
			return;
		}
		FEconomy Loaded;
		std::vector<std::string> Notes;
		std::string Problem;
		const FEconomySave Saved = SaveSim::WriteEconomy(Economy, Setup);
		EXPECT_TRUE(Load(Saved, Setup, Loaded, Notes, Problem) && Notes.empty(), "it loads: " + Problem);
		EXPECT_TRUE(SimTest::Difference(Economy, Loaded).empty(), "every value comes back: " + SimTest::Difference(Economy, Loaded));
		Economy = Loaded; // and the run goes on from there
	});
	const int Lenny = IndexOf(Setup.Customers, "Lenny");
	EXPECT_TRUE(Economy.Customers[static_cast<size_t>(Lenny)].Bigger.Package > Setup.Customers[static_cast<size_t>(Lenny)].UsualOrder, "Lenny is on a bigger size");
	FEvents Straight;
	FEconomy Once = Start(Setup, 11, Straight);
	Play(Once, Setup, 45, Exact, Straight);
	EXPECT_TRUE(Same(SaveSim::WriteEconomy(Once, Setup), SaveSim::WriteEconomy(Economy, Setup)), "the same run as one that never loaded");

	FEconomy Out;
	std::vector<std::string> Notes;
	std::string Problem;
	FSetup Renamed = Setup;
	for (const char* const Name : { "Half", "Ounce" })
	{
		Renamed.PackageSizes[static_cast<size_t>(IndexOf(Setup.PackageSizes, Name))].Name = std::string("Other") + Name;
	}
	Economy.Orders.clear();
	EXPECT_TRUE(Load(SaveSim::WriteEconomy(Economy, Setup), Renamed, Out, Notes, Problem) && !Notes.empty() && Out.Customers[static_cast<size_t>(Lenny)].Bigger.Package == -1,
		"it loads with a note, and he's back on his usual: " + Problem);

	// The rule switched off again in the tables: the memory is kept, and does nothing.
	FSetup Off = Setup;
	Off.Rules.BagsToStepUp = 0;
	EXPECT_TRUE(Load(SaveSim::WriteEconomy(Economy, Setup), Off, Out, Notes, Problem), "it loads: " + Problem);
	Events.clear();
	Play(Out, Off, 60, Exact, Events);
	EXPECT_TRUE(std::none_of(Events.begin(), Events.end(), [&Off](const FEvent& Event)
		{ return Event.Type == EEventType::OrderTexted && Event.Package != Off.Customers[static_cast<size_t>(Event.Customer)].UsualOrder; }), "everybody asks for their usual");

	// Damage.
	const FEconomySave Good = SaveSim::WriteEconomy(Economy, Setup);
	const std::string Wrong = SimTest::TryDamagedCopies(Good.Orders, 1500, [&](const SaveSim::FSection& Damaged) -> std::string
	{
		FEconomySave Copy = Good;
		Copy.Orders = Damaged;
		std::string Why;
		if (!Load(Copy, Setup, Out, Notes, Why))
		{
			return Why.empty() ? "it was refused without a reason" : "";
		}
		const FEconomySave Again = SaveSim::WriteEconomy(Out, Setup);
		FEconomy Back;
		return Load(Again, Setup, Back, Notes, Why) && SaveSim::WriteEconomy(Back, Setup).Orders == Again.Orders ? "" : "it loads as something that can't be saved and loaded again: " + Why;
	});
	EXPECT_TRUE(Wrong.empty(), Wrong);
}

SIM_TEST("bigger bags, the save: the run in BiggerBagVersion1 loads with the values it was made with")
{
	const std::string Fixtures = RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/";
	const std::string Folder = Fixtures + "BiggerBagVersion1/";
	FSetup Setup = SimTest::LoadEconomyData(Fixtures + "EconomyVersion1", "VersionOne").Setup; // that day's tables, so a later row moves nothing
	Setup.Rules.BiggerBagsFromDay = FromDay;
	Setup.Rules.BagsToStepUp = 2;
	Setup.Rules.BagsAWeekCovered = 2;
	SimTest::MakeFrozenSave(Folder, [&] // only with SAVE_FIXTURE=add and no file there yet
	{
		FEvents Events;
		FEconomy Economy = NewEconomy(Setup, StartOfDay(20) + 12 * MinutesPerHour, 7, Events);
		// Those tables stop at a quarter, so that is the bigger size here.
		Economy.Customers[0].Bigger = { -1, 0, 0.75f, false, true }; // Lenny has bought a bag they noticed was thin, since payday
		Economy.Customers[1].Bigger = { 2, 0, 1.25f, true, false };   // Kai goes on to quarters, and hasn't said so yet
		Economy.Customers[2].Bigger = { 2, 1, 1.5f, false, true };    // Nadia is on quarters, with one fair bag
		const FEconomySave Saved = SaveSim::WriteEconomy(Economy, Setup);
		SaveSim::FSections Sections;
		Sections[{ SaveSim::Section::Money, "" }] = Saved.Money;
		Sections[{ SaveSim::Section::Orders, "" }] = Saved.Orders;
		Sections[{ SaveSim::Section::Bills, "" }] = Saved.Bills;
		return Sections;
	});
	SimTest::FMemoryStorage Disk;
	bool bFound = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bFound);
	SaveSim::FLoadReport Report;
	const SaveSim::FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bFound && Report.bLoaded && Report.Problem.empty() && Report.Notes.empty() && Loaded.size() == 3, "it loads cleanly: " + Report.Problem);
	if (Loaded.size() != 3)
	{
		return;
	}
	FEconomySave Saved;
	Saved.Money = Loaded.at({ SaveSim::Section::Money, "" });
	Saved.Orders = Loaded.at({ SaveSim::Section::Orders, "" });
	Saved.Bills = Loaded.at({ SaveSim::Section::Bills, "" });
	FEconomy Economy;
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(Load(Saved, Setup, Economy, Notes, Problem) && Notes.empty(), "the selling side loads: " + Problem);
	EXPECT_TRUE(BiggerOf(Economy, Setup, "Lenny").Package == -1 && BiggerOf(Economy, Setup, "Kai").Package == 2 && BiggerOf(Economy, Setup, "Kai").bToSay
		&& BiggerOf(Economy, Setup, "Nadia").Package == 2 && BiggerOf(Economy, Setup, "Nadia").FairBags == 1, "Lenny on their usual, Kai and Nadia on quarters");
	const std::vector<std::string> Got = SimTest::InWords(Economy.Customers);
	SimTest::MakeFrozenValues(Folder, { { "Regulars", Got } });
	std::ifstream Frozen(Folder + "Values.txt");
	int Checked = 0;
	for (std::string Line; std::getline(Frozen, Line); ++Checked)
	{
		const std::size_t Colon = Line.find(": ");
		EXPECT_TRUE(Colon != std::string::npos && std::find(Got.begin(), Got.end(), Line.substr(Colon + 2)) != Got.end(), "it was saved with " + Line + ", and loads differently now");
	}
	EXPECT_TRUE(Checked > 25, "Values.txt still has its lines (the list is frozen with the save): " + std::to_string(Checked));
}

SIM_TEST("bigger bags on real orders: a bigger bag they ask for and don't get takes them back one size")
{
	const FSetup Setup = Bigger();
	const int Lenny = IndexOf(Setup.Customers, "Lenny");
	const int Half = IndexOf(Setup.PackageSizes, "Half");
	const int Ounce = IndexOf(Setup.PackageSizes, "Ounce");
	FEvents Events;
	FEconomy Economy = Start(Setup, 3, Events);
	Play(Economy, Setup, 60, Exact, Events);
	EXPECT_TRUE(BiggerOf(Economy, Setup, "Lenny").Package == Ounce, "Lenny is on ounces");

	// Up to the moment his next text for an ounce comes in, everybody else served.
	const auto UpToHisText = [&](FEconomy& Run, int Size, FCents Money = -1) -> int
	{
		for (int Step = 0; Step < 6 * 24 * 40; ++Step)
		{
			if (Money >= 0)
			{
				Run.Customers[static_cast<size_t>(Lenny)].BudgetLeft = Money;
			}
			AdvanceTo(Run, Setup, Run.Minute + 10, Events);
			const std::vector<FOrder> Open = Run.Orders;
			for (const FOrder& Order : Open)
			{
				if (Order.Customer == Lenny && Order.Status == EOrderStatus::Texted && Order.Package == Size)
				{
					return Order.Id; // any other order of his is served: left to run out, it would be a miss
				}
				AnswerOrder(Run, Setup, Order.Id, true, Events);
				if (Order.Status == EOrderStatus::AtDoor)
				{
					FBag Bag;
					Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
					OfferBag(Run, Setup, Order.Id, Bag, Events);
				}
			}
		}
		EXPECT_TRUE(false, "Lenny texted for that size again");
		return 0;
	};
	// $100 covers a half ($75.60 at $9 a gram) and not an ounce ($126): on ounces, he asks for a half.
	FEconomy Short = Economy;
	const int ShortText = UpToHisText(Short, Half, 100 * CentsPerDollar);
	EXPECT_TRUE(BiggerOf(Short, Setup, "Lenny").Package == Ounce, "still on ounces, asking for less");
	AnswerOrder(Short, Setup, ShortText, false, Events);
	EXPECT_TRUE(BiggerOf(Short, Setup, "Lenny").Package == IndexOf(Setup.PackageSizes, "Quarter"), "a half he didn't get: back past it, to quarters");

	const int Text = UpToHisText(Economy, Ounce);
	const auto SizeAfter = [&](const FEconomy& Run) { return BiggerOf(Run, Setup, "Lenny").Package; };
	const auto Until = [&](FEconomy& Run, int Id, EOrderStatus Status)
	{
		while (FindOrder(Run, Id) != nullptr && FindOrder(Run, Id)->Status != Status)
		{
			AdvanceTo(Run, Setup, Run.Minute + 1, Events);
		}
	};

	FEconomy Declined = Economy;
	AnswerOrder(Declined, Setup, Text, false, Events);
	EXPECT_TRUE(SizeAfter(Declined) == Half, "declined: back to halves");

	FEconomy Silent = Economy;
	while (FindOrder(Silent, Text) != nullptr)
	{
		AdvanceTo(Silent, Setup, Silent.Minute + 10, Events);
	}
	EXPECT_TRUE(SizeAfter(Silent) == Half, "never answered: back to halves");

	FEconomy Unopened = Economy;
	AnswerOrder(Unopened, Setup, Text, true, Events);
	while (FindOrder(Unopened, Text) != nullptr)
	{
		AdvanceTo(Unopened, Setup, Unopened.Minute + 10, Events);
	}
	EXPECT_TRUE(SizeAfter(Unopened) == Half, "left knocking: back to halves");

	FEconomy SentAway = Economy;
	AnswerOrder(SentAway, Setup, Text, true, Events);
	Until(SentAway, Text, EOrderStatus::AtDoor);
	EXPECT_TRUE(SendAway(SentAway, Setup, Text, Events), "the door shuts on him");
	EXPECT_TRUE(SizeAfter(SentAway) == Half && BiggerOf(SentAway, Setup, "Lenny").FairBags == 0, "sent away: back to halves");
}

SIM_TEST("bigger bags: the going rate of a big bag is what a regular pays for it at the starting price")
{
	const FSetup Setup = Bigger();
	const int Quarter = IndexOf(Setup.PackageSizes, "Quarter");
	const int Half = IndexOf(Setup.PackageSizes, "Half");
	EXPECT_TRUE(StreetShare(Setup, Quarter) == 1.f && StreetBagPrice(Setup, Quarter) == Setup.PackageSizes[static_cast<size_t>(Quarter)].StreetPrice, "a quarter keeps the street price");
	EXPECT_TRUE(StreetShare(Setup, Half) == Setup.PackageSizes[static_cast<size_t>(Half)].PriceShare, "a half has its share");
	EXPECT_TRUE(StreetBagPrice(Setup, Half) == BagPrice(static_cast<FCents>(std::llround(900.0 * 0.6)), 14.f), "14 g at 60 percent of $9");
	const FSetup& Off = Tables(1);
	for (int Package = 0; Package < static_cast<int>(Off.PackageSizes.size()); ++Package)
	{
		EXPECT_TRUE(StreetBagPrice(Off, Package) == Off.PackageSizes[static_cast<size_t>(Package)].StreetPrice, "switched off, the tables' street prices");
	}
}
