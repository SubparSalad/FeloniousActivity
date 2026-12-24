// Pushes for a discount at the door, played through the selling model with bDiscountTries on,
// which no preset has yet. The rules by themselves are tested in HaggleTests.cpp, and how an
// open push is saved in HaggleSaveTests.cpp. The design is step 5 of
// docs/mechanics/16-the-price-at-the-door.md.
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
#include <map>
#include <string>
#include <vector>

using namespace EconomySim;
using HaggleSim::EOpenOffer;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	FSetup LoadSetup(bool bPush)
	{
		FSetup Setup = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne").Setup;
		Setup.Rules.bDiscountTries = bPush;
		return Setup;
	}

	const FSetup& Pushing()
	{
		static const FSetup Setup = LoadSetup(true);
		return Setup;
	}

	const FSetup& AsBuilt()
	{
		static const FSetup Setup = LoadSetup(false);
		return Setup;
	}

	size_t Row(const FSetup& Setup, const char* Name)
	{
		size_t Index = 0;
		while (Index < Setup.Customers.size() && Setup.Customers[Index].Name != Name)
		{
			++Index;
		}
		return Index;
	}

	float Ordered(const FSetup& Setup, size_t Who)
	{
		return Setup.PackageSizes[static_cast<size_t>(Setup.Customers[Who].UsualOrder)].Grams;
	}

	FCents Usual(const FSetup& Setup, size_t Who)
	{
		return BagPrice(Setup.Customers[Who].PaysPerGram, Ordered(Setup, Who));
	}

	FCents Limit(const FSetup& Setup, size_t Who)
	{
		return BagPrice(Setup.Customers[Who].HaggleLimitPerGram, Ordered(Setup, Who));
	}

	// Somebody at the door who has been here before, with the price you agreed on.
	FEconomy AtDoor(const FSetup& Setup, size_t Who, FCents Ask, std::uint64_t Dice)
	{
		FEvents Ignored;
		FEconomy Economy = NewEconomy(Setup, 3 * MinutesPerDay + 14 * MinutesPerHour, 5, Ignored);
		Economy.Orders.clear();
		Economy.Customers[Who].Visits = 5;
		Economy.Customers[Who].Urge = 0.0;
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = static_cast<int>(Who);
		Order.Package = Setup.Customers[Who].UsualOrder;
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

	// One visit up to the offer, and the run as it stands then.
	struct FVisit
	{
		FEconomy Economy;
		FEvents Events;
		EOfferResult Result = EOfferResult::NotAtDoor;
		FOrder Order; // while it is open
	};

	FVisit Offer(const FSetup& Setup, size_t Who, FCents Ask, std::uint64_t Dice, const FBag& Bag, bool bFirst = false)
	{
		FVisit Visit;
		Visit.Economy = AtDoor(Setup, Who, Ask, Dice);
		Visit.Economy.Orders[0].bFirstOrder = bFirst;
		Visit.Result = OfferBag(Visit.Economy, Setup, Visit.Economy.Orders[0].Id, Bag, Visit.Events);
		if (!Visit.Economy.Orders.empty())
		{
			Visit.Order = Visit.Economy.Orders[0];
		}
		return Visit;
	}

	// The first dice that bring an offer of this kind.
	FVisit FirstPush(const FSetup& Setup, size_t Who, FCents Ask, const FBag& Bag, EOpenOffer Kind)
	{
		for (std::uint64_t Dice = 1; Dice <= 2000; ++Dice)
		{
			FVisit Visit = Offer(Setup, Who, Ask, Dice, Bag);
			if (Visit.Result == EOfferResult::Haggling && Visit.Order.Haggle.Open == Kind)
			{
				return Visit;
			}
		}
		return FVisit();
	}
}

SIM_TEST("push at the door: a price that suits them mostly goes through, and they try for less about as often as their row says")
{
	const FSetup& Setup = Pushing();
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "the tables load with haggling on");
	const int Tries = 4000;
	for (const char* Name : { "Lenny", "Kai", "Nadia" })
	{
		const size_t Who = Row(Setup, Name);
		int Pushed = 0;
		int FirstTime = 0;
		bool bRight = true;
		for (int Dice = 1; Dice <= Tries; ++Dice)
		{
			const FCents Ask = Usual(Setup, Who);
			const FVisit Visit = Offer(Setup, Who, Ask, static_cast<std::uint64_t>(Dice), BagOf(Ordered(Setup, Who)));
			Pushed += Visit.Result == EOfferResult::Haggling ? 1 : 0;
			const FEvent* Push = Find(Visit.Events, EEventType::HaggleStarted);
			const FEvent* Sale = Find(Visit.Events, EEventType::SaleCompleted);
			if (Push != nullptr)
			{
				const HaggleSim::FReason& Reason = Setup.Haggle.Reasons[static_cast<size_t>(std::max(0, Push->Reason))];
				bRight = bRight && Push->Offer == EOpenOffer::Discount && Push->Reason >= 0 && Push->MemoryLine == "Push_" + Reason.Name
					&& Push->Asked == Ask && Push->Amount == HaggleSim::OfferFor(Reason, Ask) && Push->Amount < Ask && Visit.Economy.Cash == AsBuilt().Rules.StartingCash;
			}
			else
			{
				bRight = bRight && Sale != nullptr && Sale->Amount == Ask && Sale->Line == ELine::Thanks;
			}
			FirstTime += Offer(Setup, Who, Ask, static_cast<std::uint64_t>(Dice), BagOf(Ordered(Setup, Who)), true).Result == EOfferResult::Haggling ? 1 : 0;
		}
		EXPECT_TRUE(bRight, std::string(Name) + ": a push names its reason, your price and theirs, and moves no money; without one they pay what you agreed");
		// The door gets the pushes that don't come by text (TextShare of them do, right after your yes).
		EXPECT_NEAR(static_cast<double>(Pushed) / Tries, static_cast<double>(Setup.Haggle.People[Who].DiscountTryChance * (1.f - Setup.Haggle.Rules.TextShare)), 0.03,
			std::string(Name) + ": the share of visits with a push at the door");
		EXPECT_TRUE(FirstTime == 0, std::string(Name) + ": nobody tries it on their first visit");
	}
}

SIM_TEST("push at the door: let them have it, meet in the middle or hold, each at its own price")
{
	const FSetup& Setup = Pushing();
	const size_t Lenny = Row(Setup, "Lenny");
	const float Grams = Ordered(Setup, Lenny);
	const FCents Dear = Usual(Setup, Lenny) + 100 * ((Limit(Setup, Lenny) - Usual(Setup, Lenny)) / 200);
	struct FCase
	{
		EOpenOffer Kind;
		FCents Ask;
		FBag Bag;
	};
	const float Thin = Grams * 0.75f;
	for (const FCase& Case : { FCase{ EOpenOffer::Discount, Usual(Setup, Lenny), BagOf(Grams) }, FCase{ EOpenOffer::OverUsual, Dear, BagOf(Grams) },
		FCase{ EOpenOffer::ThinBag, Usual(Setup, Lenny), BagOf(Thin) } })
	{
		const std::string What = "offer " + std::to_string(static_cast<int>(Case.Kind)) + ": ";
		const FVisit Visit = FirstPush(Setup, Lenny, Case.Ask, Case.Bag, Case.Kind);
		EXPECT_TRUE(Visit.Result == EOfferResult::Haggling, What + "some dice bring it");
		if (Visit.Result != EOfferResult::Haggling)
		{
			continue;
		}
		const FCents Theirs = Visit.Order.OfferPrice;
		const FCents Middle = Case.Kind == EOpenOffer::ThinBag ? Theirs : ((Case.Ask + Theirs) / 2 + 50) / 100 * 100;
		const auto Answer = [&](EHaggleAnswer With, FEvents& Events, EOfferResult& Result)
		{
			FEconomy Economy = Visit.Economy;
			Result = AnswerHaggle(Economy, Setup, Visit.Order.Id, With, Events);
			return Economy.Cash - Visit.Economy.Cash;
		};
		FEvents Gave, Met, Held;
		EOfferResult GaveResult, MetResult, HeldResult;
		const FCents GavePaid = Answer(EHaggleAnswer::LetThemHaveIt, Gave, GaveResult);
		const FCents MetPaid = Answer(EHaggleAnswer::MeetInMiddle, Met, MetResult);
		const FCents HeldPaid = Answer(EHaggleAnswer::Hold, Held, HeldResult);
		EXPECT_TRUE(GaveResult == EOfferResult::Sold && GavePaid == Theirs && Find(Gave, EEventType::SaleCompleted)->Line == ELine::GotDiscount,
			What + "let them have it, and they pay what they offered");
		EXPECT_TRUE(MetResult == EOfferResult::Sold && MetPaid == Middle && Find(Met, EEventType::SaleCompleted)->Line == ELine::MetInMiddle,
			What + "the middle is half way, and a thin bag has none");
		EXPECT_TRUE(HeldResult == EOfferResult::Sold ? HeldPaid == Case.Ask && Find(Held, EEventType::SaleCompleted)->Line == ELine::HeldPays
			: HeldResult == EOfferResult::WalkedAway && HeldPaid == 0 && Find(Held, EEventType::WalkedAway)->Line == ELine::HeldLeaves,
			What + "hold, and they pay the whole price or leave with nothing");
	}
}

SIM_TEST("push at the door: hold against a bluff and they always pay; against a true reason they leave as often as the tables say")
{
	const FSetup& Setup = Pushing();
	for (const char* Name : { "Lenny", "Kai", "Nadia" })
	{
		const size_t Who = Row(Setup, Name);
		struct FCount
		{
			int Held = 0;
			int Left = 0;
		};
		std::map<int, FCount> True;
		FCount Bluff;
		for (std::uint64_t Dice = 1; Dice <= 12000; ++Dice)
		{
			FVisit Visit = Offer(Setup, Who, Usual(Setup, Who), Dice, BagOf(Ordered(Setup, Who)));
			if (Visit.Result != EOfferResult::Haggling)
			{
				continue;
			}
			const EOfferResult Result = AnswerHaggle(Visit.Economy, Setup, Visit.Order.Id, EHaggleAnswer::Hold, Visit.Events);
			FCount& Count = Visit.Order.Haggle.bReasonTrue ? True[Visit.Order.Haggle.Reason] : Bluff;
			Count.Held += 1;
			Count.Left += Result == EOfferResult::WalkedAway ? 1 : 0;
		}
		EXPECT_TRUE((Bluff.Held > 0) == (Setup.Haggle.People[Who].BluffShare > 0.f) && Bluff.Left == 0, std::string(Name) + ": bluffs if they are somebody who does, and none of them leaves");
		for (const auto& [Reason, Count] : True)
		{
			if (Count.Held < 150)
			{
				continue;
			}
			const HaggleSim::FReason& Table = Setup.Haggle.Reasons[static_cast<size_t>(Reason)];
			const double Should = std::min(static_cast<double>(Setup.Haggle.Rules.MostWalkChance),
				static_cast<double>(Setup.Customers[Who].WalkAwayChanceAtLimit) * static_cast<double>(Table.WalkPush));
			const double Slack = 4.0 * std::sqrt(0.25 / Count.Held); // four standard errors
			EXPECT_NEAR(static_cast<double>(Count.Left) / Count.Held, Should, Slack, std::string(Name) + ": leaves over " + Table.Name);
		}
		EXPECT_TRUE(!True.empty(), std::string(Name) + ": true reasons too");
	}
}

SIM_TEST("push at the door: saying nothing until they leave is holding your price, with the same end")
{
	const FSetup& Setup = Pushing();
	const size_t Nadia = Row(Setup, "Nadia");
	int Paid = 0;
	int Left = 0;
	bool bSame = true;
	for (std::uint64_t Dice = 1; Dice <= 1500; ++Dice)
	{
		// A price at her limit, so both ends come up.
		const FVisit Visit = Offer(Setup, Nadia, Limit(Setup, Nadia), Dice, BagOf(Ordered(Setup, Nadia)));
		if (Visit.Result != EOfferResult::Haggling)
		{
			continue;
		}
		FEconomy Held = Visit.Economy;
		FEconomy Silent = Visit.Economy;
		FEvents HeldEvents, SilentEvents;
		const EOfferResult Result = AnswerHaggle(Held, Setup, Visit.Order.Id, EHaggleAnswer::Hold, HeldEvents);
		AdvanceTo(Silent, Setup, Visit.Order.LeaveMinute, SilentEvents);
		const EEventType End = Result == EOfferResult::Sold ? EEventType::SaleCompleted : EEventType::WalkedAway;
		const FEvent* Asked = Find(HeldEvents, End);
		const FEvent* Waited = Find(SilentEvents, End);
		bSame = bSame && Asked != nullptr && Waited != nullptr && Asked->Line == Waited->Line && Asked->Amount == Waited->Amount
			&& Waited->Minute == Visit.Order.LeaveMinute && Find(SilentEvents, EEventType::VisitorLeft) == nullptr
			&& Held.Cash == Silent.Cash;
		(Result == EOfferResult::Sold ? Paid : Left) += 1;
	}
	EXPECT_TRUE(bSame, "the same line and the same money, when their wait runs out");
	EXPECT_TRUE(Paid > 20 && Left > 20, "both ends came up");
}

SIM_TEST("push at the door: closing the door on a push uses up what they came for, so they don't text again tomorrow")
{
	const FSetup& Setup = Pushing();
	const size_t Lenny = Row(Setup, "Lenny");
	FVisit Visit = FirstPush(Setup, Lenny, Usual(Setup, Lenny), BagOf(Ordered(Setup, Lenny)), EOpenOffer::Discount);
	EXPECT_TRUE(Visit.Result == EOfferResult::Haggling, "a push to close the door on");
	const double Before = 1.0; // they want one order
	Visit.Economy.Customers[Lenny].Urge = Before;
	EXPECT_TRUE(SendAway(Visit.Economy, Setup, Visit.Order.Id, Visit.Events), "they go");
	FEconomy Plain = AtDoor(Setup, Lenny, Usual(Setup, Lenny), 1);
	Plain.Customers[Lenny].Urge = Before;
	FEvents Ignored;
	EXPECT_TRUE(SendAway(Plain, Setup, Plain.Orders[0].Id, Ignored), "so does somebody who hadn't seen a bag");
	EXPECT_TRUE(std::fabs(Visit.Economy.Customers[Lenny].Urge - (Before - 1.0)) < 1e-9 && std::fabs(Plain.Customers[Lenny].Urge - Before) < 1e-9,
		"want " + std::to_string(Before) + " became " + std::to_string(Visit.Economy.Customers[Lenny].Urge) + ", and the other's is " + std::to_string(Plain.Customers[Lenny].Urge));
	EXPECT_TRUE(Visit.Economy.Cash == Plain.Cash, "and nobody paid");
}

SIM_TEST("push at the door: a bag that shows it's thin costs what it weighs, by your scale, and never pays better than an honest one")
{
	const FSetup& Setup = Pushing();
	const size_t Kai = Row(Setup, "Kai");
	const float Grams = Ordered(Setup, Kai);
	const FCents Fair = Usual(Setup, Kai);
	const float Thin = Grams * 0.75f;
	const FVisit Right = Offer(Setup, Kai, Fair, 1, BagOf(Thin));
	EXPECT_TRUE(Right.Result == EOfferResult::Haggling && Right.Order.Haggle.Open == EOpenOffer::ThinBag
		&& Right.Order.OfferPrice == HaggleSim::PriceByWeight(Fair, Grams, Thin) && Find(Right.Events, EEventType::HaggleStarted)->Line == ELine::ThinBag,
		"whatever the dice say, they see it, and offer what it weighs");
	const FVisit Dear = Offer(Setup, Kai, Limit(Setup, Kai), 1, BagOf(Thin));
	EXPECT_TRUE(Dear.Result == EOfferResult::Haggling && Dear.Order.OfferPrice == Right.Order.OfferPrice, "a dearer price doesn't lift that offer");
	const FVisit Off = Offer(Setup, Kai, Fair, 1, BagOf(Thin, Grams * 0.8f));
	EXPECT_TRUE(Off.Result == EOfferResult::Haggling && Off.Order.OfferPrice == HaggleSim::PriceByWeight(Fair, Grams, Grams * 0.8f), "it goes by what the label says");
	// A label that says it's full takes nothing off, so what's left is the ordinary push.
	const FVisit Full = Offer(Setup, Kai, Fair, 1, BagOf(Grams));
	const FVisit Lying = Offer(Setup, Kai, Fair, 1, BagOf(Thin, Grams));
	EXPECT_TRUE(Lying.Result == Full.Result && Lying.Order.Haggle.Open == Full.Order.Haggle.Open, "a label that says it's full is no thin bag to argue about");
	int DearPushes = 0;
	for (std::uint64_t Dice = 1; Dice <= 100; ++Dice)
	{
		DearPushes += Offer(Setup, Kai, Limit(Setup, Kai), Dice, BagOf(Thin, Grams)).Result == EOfferResult::Haggling ? 1 : 0;
	}
	EXPECT_TRUE(DearPushes == 100, "and such a label doesn't get you out of haggling over a price at their limit");
}

SIM_TEST("push at the door: an order from before haggling, and a version without it, keep the old rules and have no third answer")
{
	const FSetup& Setup = Pushing();
	const size_t Lenny = Row(Setup, "Lenny");
	const float Grams = Ordered(Setup, Lenny);
	bool bSame = true;
	for (FCents Ask = Usual(Setup, Lenny) - 500; Ask <= Limit(Setup, Lenny) + 500; Ask += 100)
	{
		const FVisit NoDice = Offer(Setup, Lenny, Ask, 0, BagOf(Grams, Grams * 0.8f));
		const FVisit Before = Offer(AsBuilt(), Lenny, Ask, 0, BagOf(Grams));
		bSame = bSame && NoDice.Result == Before.Result && NoDice.Economy.Cash == Before.Economy.Cash && NoDice.Order.OfferPrice == Before.Order.OfferPrice
			&& NoDice.Order.MiddlePrice == Before.Order.MiddlePrice && NoDice.Order.Haggle.Open == EOpenOffer::None && NoDice.Order.Bag.ShownGrams == 0.f;
	}
	EXPECT_TRUE(bSame, "an order without dice is sold, haggled over and refused as it always was");

	FVisit Old = Offer(AsBuilt(), Lenny, Usual(Setup, Lenny) + 100, 0, BagOf(Grams));
	EXPECT_TRUE(Old.Result == EOfferResult::Haggling, "a dollar over their usual is haggled over in version one");
	FEvents Events;
	EXPECT_TRUE(AnswerHaggle(Old.Economy, AsBuilt(), Old.Order.Id, EHaggleAnswer::LetThemHaveIt, Events) == EOfferResult::NotAtDoor && Events.empty()
		&& Old.Economy.Orders.size() == 1 && Old.Economy.Orders[0].Status == EOrderStatus::Haggling, "the third answer isn't there, and asking for it changes nothing");

	FEconomy Fresh;
	FEvents Texts;
	Fresh = NewEconomy(AsBuilt(), 7 * MinutesPerHour, 9, Texts);
	AdvanceTo(Fresh, AsBuilt(), 3 * MinutesPerDay, Texts);
	EXPECT_TRUE(!Fresh.Orders.empty() && std::all_of(Fresh.Orders.begin(), Fresh.Orders.end(), [](const FOrder& Order) { return Order.Haggle.Dice == 0; }),
		"no dice are drawn while haggling is off, so nothing else in the run moves");
}
