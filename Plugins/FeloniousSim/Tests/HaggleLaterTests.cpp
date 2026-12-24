// Steps 7 to 9 of the price at the door (docs/mechanics/16-the-price-at-the-door.md): you pick the
// price of a bag that's off, they remember what you did, and some pushes come by text right after
// your yes. Played through the selling model with bDiscountTries on. The pushes at the door are in
// HagglePushTests.cpp.
//
// Run the tests with: bash Tools/test-sim.sh

#include "EconomyData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Economy/Haggle.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>

using namespace EconomySim;
using HaggleSim::EOpenOffer;
using HaggleSim::ETextPush;

namespace
{
	FSetup LoadSetup()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		FSetup Setup = SimTest::LoadEconomyData(std::string(Root ? Root : ".") + "/Data", "VersionOne").Setup;
		Setup.Rules.bDiscountTries = true;
		return Setup;
	}

	const FSetup& Tables()
	{
		static const FSetup Setup = LoadSetup();
		return Setup;
	}

	size_t Who(const char* Name)
	{
		size_t Index = 0;
		while (Index < Tables().Customers.size() && Tables().Customers[Index].Name != Name)
		{
			++Index;
		}
		return Index;
	}

	float Size(size_t Customer)
	{
		return Tables().PackageSizes[static_cast<size_t>(Tables().Customers[Customer].UsualOrder)].Grams;
	}

	FCents Usual(size_t Customer)
	{
		return BagPrice(Tables().Customers[Customer].PaysPerGram, Size(Customer));
	}

	// Somebody at the door who has been here before, with the price you agreed on.
	FEconomy AtDoor(const FSetup& Setup, size_t Customer, FCents Ask, std::uint64_t Dice)
	{
		FEvents Ignored;
		FEconomy Economy = NewEconomy(Setup, 3 * MinutesPerDay + 14 * MinutesPerHour, 5, Ignored);
		Economy.Orders.clear();
		Economy.Customers[Customer].Visits = 5;
		Economy.Customers[Customer].Urge = 1.0;
		Economy.Customers[Customer].BudgetLeft = 100000;
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = static_cast<int>(Customer);
		Order.Package = Setup.Customers[Customer].UsualOrder;
		Order.Status = EOrderStatus::AtDoor;
		Order.TextMinute = Economy.Minute - 120;
		Order.VisitMinute = Economy.Minute;
		Order.KnockMinute = Economy.Minute;
		Order.LeaveMinute = Economy.Minute + Setup.Rules.DoorWaitMinutes;
		Order.AskPrice = Ask;
		Order.Haggle.Dice = Dice;
		Economy.Orders.push_back(Order);
		return Economy;
	}

	// The same, still waiting for your yes.
	FEconomy Texted(const FSetup& Setup, size_t Customer, std::uint64_t Dice, FCents PricePerGram = 0)
	{
		FEconomy Economy = AtDoor(Setup, Customer, 0, Dice);
		FOrder& Order = Economy.Orders[0];
		Order.Status = EOrderStatus::Texted;
		Order.VisitMinute = Economy.Minute + 4 * MinutesPerHour;
		Order.KnockMinute = 0;
		Order.LeaveMinute = 0;
		SetPricePerGram(Economy, Setup, PricePerGram > 0 ? PricePerGram : Setup.Customers[Customer].PaysPerGram);
		return Economy;
	}

	FBag BagOf(float Grams, float Shown = 0.f)
	{
		FBag Bag;
		Bag.Grams = Grams;
		Bag.ShownGrams = Shown;
		return Bag;
	}

	const FEvent* Find(const FEvents& Events, EEventType Type)
	{
		const auto Found = std::find_if(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; });
		return Found == Events.end() ? nullptr : &*Found;
	}

	EOfferResult Offer(FEconomy& Economy, const FSetup& Setup, const FBag& Bag, FEvents& Events, EBagPrice Price = EBagPrice::Agreed)
	{
		return OfferBag(Economy, Setup, Economy.Orders[0].Id, Bag, Events, FCharm(), Price);
	}

	// The first dice that satisfy a rule about the order's rolls.
	template <typename FRule>
	std::uint64_t DiceWhere(FRule&& Rule)
	{
		std::uint64_t Dice = 1;
		while (Dice < 100000 && !Rule(HaggleSim::DiceFor(Dice)))
		{
			++Dice;
		}
		return Dice;
	}

	// Never pushes, at the door or by text, takes extra and weighs what they're given: the rolls all low but the push.
	std::uint64_t Quiet()
	{
		return DiceWhere([](const HaggleSim::FDice& Dice) { return Dice.Push > 0.99 && Dice.Extra < 0.1 && Dice.Notice < 0.1; });
	}
}

SIM_TEST("your price for a thin bag: charged by weight they pay for what's in it, and nothing is held against you")
{
	const size_t Lenny = Who("Lenny");
	const FCents Ask = Usual(Lenny);
	const float Thin = Size(Lenny) - 0.3f;
	FEconomy Economy = AtDoor(Tables(), Lenny, Ask, Quiet());
	const FCents Cash = Economy.Cash;
	FEvents Events;
	EXPECT_TRUE(Offer(Economy, Tables(), BagOf(Thin), Events, EBagPrice::ByWeight) == EOfferResult::Sold, "an honest discount is a sale");
	const FCents Price = HaggleSim::PriceByWeight(Ask, Size(Lenny), Thin);
	EXPECT_TRUE(Price < Ask && Economy.Cash - Cash == Price, "the jar gets the price for the weight");
	const FEvent* Sale = Find(Events, EEventType::SaleCompleted);
	EXPECT_TRUE(Sale != nullptr && Sale->Amount == Price && Sale->BagLine == ELine::None, "and there's no word about a light bag");
	EXPECT_TRUE(!Economy.Customers[Lenny].Haggle.bRemembersThinBag, "nobody is cheated, so nothing is remembered");

	FEconomy Full = AtDoor(Tables(), Lenny, Ask, Quiet());
	FEvents Ignored;
	EXPECT_TRUE(Offer(Full, Tables(), BagOf(Size(Lenny)), Ignored, EBagPrice::ByWeight) == EOfferResult::Sold, "a full bag");
	EXPECT_TRUE(Full.Cash - Cash == Ask, "a fair bag goes at the price you agreed, however you ask");
}

SIM_TEST("your price for a fat bag: they pay for the extra, or say no and wait, and then it's no present")
{
	const size_t Lenny = Who("Lenny");
	const FCents Ask = Usual(Lenny);
	const float Fat = Size(Lenny) * 1.2f;
	const FCents More = HaggleSim::PriceByWeight(Ask, Size(Lenny), Fat);
	const std::uint64_t Yes = Quiet();
	const std::uint64_t No = DiceWhere([](const HaggleSim::FDice& Dice) { return Dice.Push > 0.99 && Dice.Extra > 0.9; });

	FEconomy Economy = AtDoor(Tables(), Lenny, Ask, Yes);
	const FCents Cash = Economy.Cash;
	FEvents Events;
	EXPECT_TRUE(Offer(Economy, Tables(), BagOf(Fat), Events, EBagPrice::ByWeight) == EOfferResult::Sold && Economy.Cash - Cash == More, "they pay for the extra");
	EXPECT_NEAR(Economy.Customers[Lenny].Urge, -0.2, 1e-5, "and what they paid for fills them up: a fifth more than their usual bag");
	EXPECT_TRUE(Find(Events, EEventType::SaleCompleted)->BagLine == ELine::None, "extra they paid for is no present");

	FEconomy Refused = AtDoor(Tables(), Lenny, Ask, No);
	const FMinute Leaves = Refused.Orders[0].LeaveMinute;
	Refused.Minute += 5;
	FEvents Said;
	EXPECT_TRUE(Offer(Refused, Tables(), BagOf(Fat), Said, EBagPrice::ByWeight) == EOfferResult::TurnedDownExtra, "they'd rather not");
	const FEvent* NoThanks = Find(Said, EEventType::ExtraTurnedDown);
	EXPECT_TRUE(NoThanks != nullptr && NoThanks->Line == ELine::NoExtra && NoThanks->Amount == More && Refused.Cash == Cash, "no money moves");
	EXPECT_TRUE(Refused.Orders[0].Status == EOrderStatus::AtDoor && Refused.Orders[0].LeaveMinute == Leaves + 5, "they're still there, and wait while you fill another");
	Refused.Minute += 5;
	Said.clear();
	EXPECT_TRUE(Offer(Refused, Tables(), BagOf(Size(Lenny) * 1.1f), Said, EBagPrice::ByWeight) == EOfferResult::TurnedDownExtra, "asked once, the answer stays no");
	EXPECT_TRUE(Refused.Orders[0].LeaveMinute == Leaves + 5, "and asking again doesn't keep them any longer");
	Said.clear();
	EXPECT_TRUE(Offer(Refused, Tables(), BagOf(Fat), Said) == EOfferResult::Sold && Refused.Cash - Cash == Ask, "handed over anyway, at the price you agreed");
	EXPECT_TRUE(Find(Said, EEventType::SaleCompleted)->BagLine == ELine::None, "you asked money for it first, so no thanks");
	EXPECT_NEAR(Refused.Customers[Lenny].Urge, 0.0, 1e-9, "and they come no sooner");

	FEconomy Broke = AtDoor(Tables(), Lenny, Ask, Yes);
	Broke.Customers[Lenny].BudgetLeft = More - 100;
	FEvents Ignored;
	EXPECT_TRUE(Offer(Broke, Tables(), BagOf(Fat), Ignored, EBagPrice::ByWeight) == EOfferResult::TurnedDownExtra, "only when their money covers all of it");
}

SIM_TEST("they remember: a gift brings them back sooner, a thin bag later, but only one they found out about")
{
	const size_t Lenny = Who("Lenny");
	const FCents Ask = Usual(Lenny);
	const float Usual = Size(Lenny);
	FEvents Events;

	FEconomy Gift = AtDoor(Tables(), Lenny, Ask, Quiet());
	Offer(Gift, Tables(), BagOf(Usual * 1.3f), Events);
	EXPECT_NEAR(Gift.Customers[Lenny].Urge, static_cast<double>(Tables().Haggle.Rules.FatBagUrge), 1e-6, "a quarter of an order sooner");
	EXPECT_TRUE(Find(Events, EEventType::SaleCompleted)->BagLine == ELine::HeavyBag, "with thanks");

	// Short by more than their tolerance, too little to see, and they weigh it at home.
	const float Thin = Usual - Tables().Customers[Lenny].LightBagToleranceGrams - 0.1f;
	FEconomy Found = AtDoor(Tables(), Lenny, Ask, Quiet());
	Events.clear();
	Offer(Found, Tables(), BagOf(Thin, Usual), Events);
	const FEvent* Sale = Find(Events, EEventType::SaleCompleted);
	EXPECT_TRUE(Sale != nullptr && Sale->Amount == Ask && Sale->bFoundAtHome && Sale->BagLine == ELine::LightBag, "they weigh it at home, and say so");
	EXPECT_NEAR(Found.Customers[Lenny].Urge, static_cast<double>(Tables().Haggle.Rules.ThinBagUrge), 1e-6, "half an order later");
	EXPECT_TRUE(Found.Customers[Lenny].Haggle.bRemembersThinBag, "and they remember it");

	// Kai mostly doesn't find out.
	const size_t Kai = Who("Kai");
	const std::uint64_t Misses = DiceWhere([](const HaggleSim::FDice& Dice) { return Dice.Push > 0.99 && Dice.Notice > 0.9; });
	FEconomy Unseen = AtDoor(Tables(), Kai, ::Usual(Kai), Misses);
	Events.clear();
	Offer(Unseen, Tables(), BagOf(Size(Kai) - Tables().Customers[Kai].LightBagToleranceGrams - 0.1f, Size(Kai)), Events);
	Sale = Find(Events, EEventType::SaleCompleted);
	EXPECT_TRUE(Sale != nullptr && Sale->BagLine == ELine::None && !Sale->bFoundAtHome, "no word about a bag they never weighed");
	EXPECT_NEAR(Unseen.Customers[Kai].Urge, 0.0, 1e-9, "and nothing changes");
	EXPECT_TRUE(!Unseen.Customers[Kai].Haggle.bRemembersThinBag, "nothing to remember");

	// A bag that shows it, and you let them pay for what's in it: no grudge over money, but they saw.
	FEconomy Seen = AtDoor(Tables(), Lenny, Ask, Quiet());
	Events.clear();
	EXPECT_TRUE(Offer(Seen, Tables(), BagOf(Usual * 0.75f), Events) == EOfferResult::Haggling, "they hold it up");
	AnswerHaggle(Seen, Tables(), Seen.Orders[0].Id, EHaggleAnswer::LetThemHaveIt, Events);
	EXPECT_NEAR(Seen.Customers[Lenny].Urge, 0.0, 1e-9, "paid by weight, they come as usual");
	EXPECT_TRUE(Seen.Customers[Lenny].Haggle.bRemembersThinBag, "but they had to say it");

	// Walking away from one is remembered too.
	const std::uint64_t Goes = DiceWhere([](const HaggleSim::FDice& Dice) { return Dice.Push > 0.99 && Dice.Hold < 0.01; });
	FEconomy Gone = AtDoor(Tables(), Lenny, Ask, Goes);
	Events.clear();
	Offer(Gone, Tables(), BagOf(Usual * 0.75f), Events);
	EXPECT_TRUE(AnswerHaggle(Gone, Tables(), Gone.Orders[0].Id, EHaggleAnswer::Hold, Events) == EOfferResult::WalkedAway, "they leave");
	EXPECT_TRUE(Gone.Customers[Lenny].Haggle.bRemembersThinBag, "and remember why");

	// A fair bag afterwards, at the agreed price, makes up for it.
	FEconomy Again = AtDoor(Tables(), Lenny, Ask, Quiet());
	Again.Customers[Lenny].Haggle.bRemembersThinBag = true;
	Events.clear();
	Offer(Again, Tables(), BagOf(Usual), Events);
	EXPECT_TRUE(!Again.Customers[Lenny].Haggle.bRemembersThinBag, "forgiven");

	// With trust on, trust does the thanking and the grudge, and nothing is counted twice.
	FSetup Trusting = Tables();
	Trusting.Trust.bEnabled = true;
	Trusting.Trust.Rules.MaxMemories = 0;
	FEconomy Trusted = AtDoor(Trusting, Lenny, Ask, Quiet());
	Events.clear();
	Offer(Trusted, Trusting, BagOf(Thin, Usual), Events);
	EXPECT_NEAR(Trusted.Customers[Lenny].Urge, 0.0, 1e-9, "no change to how soon they text");
	EXPECT_TRUE(Trusted.Customers[Lenny].Haggle.bRemembersThinBag, "but the bag is remembered for the next push");
}

SIM_TEST("push by text: it comes right after your yes, and your answer sets the price they come at")
{
	const size_t Kai = Who("Kai");
	// Somebody whose yes brings a push by text.
	std::uint64_t Dice = 1;
	for (; Dice < 2000; ++Dice)
	{
		FEconomy Try = Texted(Tables(), Kai, Dice);
		FEvents Events;
		AnswerOrder(Try, Tables(), Try.Orders[0].Id, true, Events);
		if (Try.Orders[0].Status == EOrderStatus::PushedByText)
		{
			break;
		}
	}
	const auto Start = [&](FEvents& Events)
	{
		FEconomy Economy = Texted(Tables(), Kai, Dice);
		AnswerOrder(Economy, Tables(), Economy.Orders[0].Id, true, Events);
		return Economy;
	};
	FEvents Events;
	FEconomy Economy = Start(Events);
	const FOrder Order = Economy.Orders[0];
	const FEvent* Push = Find(Events, EEventType::HaggleStarted);
	EXPECT_TRUE(Order.Status == EOrderStatus::PushedByText && Order.Haggle.Text == ETextPush::Waiting && Order.OfferPrice < Order.AskPrice, "a push waits for your answer");
	EXPECT_TRUE(Push != nullptr && Push->bByText && Push->Reason >= 0
		&& Push->MemoryLine == "Push_" + Tables().Haggle.Reasons[static_cast<size_t>(Push->Reason)].Name + "Text", "with a reason and the line for it on the phone");

	for (const EHaggleAnswer Answer : { EHaggleAnswer::LetThemHaveIt, EHaggleAnswer::MeetInMiddle })
	{
		FEvents Said;
		FEconomy Answered = Start(Said);
		Said.clear();
		EXPECT_TRUE(AnswerHaggle(Answered, Tables(), Answered.Orders[0].Id, Answer, Said) == EOfferResult::Agreed, "agreed");
		const FOrder& Now = Answered.Orders[0];
		const FCents Price = Answer == EHaggleAnswer::LetThemHaveIt ? Order.OfferPrice : Order.MiddlePrice;
		const FEvent* Settled = Find(Said, EEventType::PushSettled);
		EXPECT_TRUE(Now.Status == EOrderStatus::Accepted && Now.Haggle.Text == ETextPush::Settled && Now.AskPrice == Price, "the deal is at the new price");
		EXPECT_TRUE(Settled != nullptr && Settled->bByText && Settled->Amount == Price && Answered.Cash == Economy.Cash, "and no money moves yet");
		// They knock, and don't try it again.
		AdvanceTo(Answered, Tables(), Now.VisitMinute, Said);
		Said.clear();
		const FCents Cash = Answered.Cash;
		EXPECT_TRUE(Offer(Answered, Tables(), BagOf(Size(Kai)), Said) == EOfferResult::Sold && Answered.Cash - Cash == Price, "one push for an order at most");
	}

	FEvents Held;
	FEconomy Holding = Start(Held);
	const EOfferResult Result = AnswerHaggle(Holding, Tables(), Holding.Orders[0].Id, EHaggleAnswer::Hold, Held);
	EXPECT_TRUE(Result == EOfferResult::Agreed ? Holding.Orders[0].AskPrice == Order.AskPrice : Result == EOfferResult::WalkedAway && Holding.Orders.empty(),
		"holding, they come at your price or call it off");

	// Saying nothing until they'd come is holding.
	FEvents Silent;
	FEconomy Waiting = Start(Silent);
	AdvanceTo(Waiting, Tables(), Order.VisitMinute, Silent);
	const FEvent* Settled = Find(Silent, EEventType::PushSettled);
	const FEvent* Left = Find(Silent, EEventType::WalkedAway);
	EXPECT_TRUE(Result == EOfferResult::Agreed ? Settled != nullptr && Settled->Amount == Order.AskPrice : Left != nullptr && Left->bByText,
		"the same end as pressing Hold");
}

SIM_TEST("push by text: never over a dear price or on the first order, and not with haggling off")
{
	const size_t Kai = Who("Kai");
	FSetup Off = Tables();
	Off.Rules.bDiscountTries = false;
	int ByText = 0;
	for (std::uint64_t Dice = 1; Dice <= 400; ++Dice)
	{
		FEvents Events;
		FEconomy Dear = Texted(Tables(), Kai, Dice, Tables().Customers[Kai].PaysPerGram + 200);
		AnswerOrder(Dear, Tables(), Dear.Orders[0].Id, true, Events);
		EXPECT_TRUE(Dear.Orders[0].Status == EOrderStatus::Accepted, "a dear price is argued at the door, with the bud in their hand");

		FEconomy First = Texted(Tables(), Kai, Dice);
		First.Orders[0].bFirstOrder = true;
		AnswerOrder(First, Tables(), First.Orders[0].Id, true, Events);
		EXPECT_TRUE(First.Orders[0].Status == EOrderStatus::Accepted, "nobody tries it on their first order");

		FEconomy Plain = Texted(Off, Kai, Dice);
		AnswerOrder(Plain, Off, Plain.Orders[0].Id, true, Events);
		EXPECT_TRUE(Plain.Orders[0].Status == EOrderStatus::Accepted, "switched off, a yes is a yes");

		FEconomy Fair = Texted(Tables(), Kai, Dice);
		AnswerOrder(Fair, Tables(), Fair.Orders[0].Id, true, Events);
		ByText += Fair.Orders[0].Status == EOrderStatus::PushedByText ? 1 : 0;
	}
	const double Expected = static_cast<double>(Tables().Haggle.People[Kai].DiscountTryChance * Tables().Haggle.Rules.TextShare);
	EXPECT_NEAR(ByText / 400.0, Expected, 0.04, "about a third of Kai's pushes come by text");
}

SIM_TEST("push by the debug room: the reason asked for is used, whatever the dice say, and only for that customer")
{
	const size_t Kai = Who("Kai");
	FSetup Setup = Tables();
	int ShortOnCash = -1;
	for (size_t Index = 0; Index < Setup.Haggle.Reasons.size(); ++Index)
	{
		ShortOnCash = Setup.Haggle.Reasons[Index].Name == "ShortOnCash" ? static_cast<int>(Index) : ShortOnCash;
	}
	EXPECT_TRUE(ShortOnCash >= 0, "the table has the reason");
	const std::uint64_t Dice = Quiet();
	const FCents Ask = Usual(Kai);
	FEvents Events;
	FEconomy Plain = AtDoor(Setup, Kai, Ask, Dice);
	Offer(Plain, Setup, BagOf(Size(Kai)), Events);
	EXPECT_TRUE(Find(Events, EEventType::HaggleStarted) == nullptr, "these dice bring no push by themselves");

	Setup.Haggle.ForcedCustomer = static_cast<int>(Kai);
	Setup.Haggle.ForcedReason = ShortOnCash;
	Events.clear();
	FEconomy Forced = AtDoor(Setup, Kai, Ask, Dice);
	EXPECT_TRUE(Offer(Forced, Setup, BagOf(Size(Kai)), Events) == EOfferResult::Haggling, "asked for, they push");
	const FEvent* Push = Find(Events, EEventType::HaggleStarted);
	EXPECT_TRUE(Push != nullptr && Push->Reason == ShortOnCash && Push->Amount < Ask, "with that reason, for less");

	const size_t Lenny = Who("Lenny");
	Events.clear();
	FEconomy Other = AtDoor(Setup, Lenny, Usual(Lenny), Dice);
	Offer(Other, Setup, BagOf(Size(Lenny)), Events);
	EXPECT_TRUE(Find(Events, EEventType::HaggleStarted) == nullptr, "nobody else is told to");
}

SIM_TEST("a last offer saved with pushes on can still be ended with the haggling tables gone")
{
	const size_t Kai = Who("Kai");
	FSetup Bare = Tables();
	Bare.Rules.bDiscountTries = false;
	Bare.Haggle = HaggleSim::FData();
	for (const bool bHold : { true, false })
	{
		FEconomy Economy = AtDoor(Bare, Kai, Usual(Kai) + 500, 1);
		FOrder& Order = Economy.Orders[0];
		Order.Status = EOrderStatus::Haggling;
		Order.Haggle.Open = EOpenOffer::Final;
		Order.OfferPrice = Usual(Kai);
		Order.MiddlePrice = Usual(Kai);
		Order.Bag = BagOf(Size(Kai) - 1.f);
		const int Id = Order.Id;
		FEvents Events;
		if (bHold)
		{
			EXPECT_TRUE(AnswerHaggle(Economy, Bare, Id, EHaggleAnswer::Hold, Events) == EOfferResult::WalkedAway, "holding loses them");
		}
		else
		{
			EXPECT_TRUE(SendAway(Economy, Bare, Id, Events), "the door closes");
		}
		EXPECT_TRUE(Economy.Orders.empty() && !Economy.Customers[Kai].Haggle.bRemembersThinBag, "the order is over, and nothing is read from a table that isn't there");
	}
}
