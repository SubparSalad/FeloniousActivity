// Automated tests for haggling at the door (docs/mechanics/16-the-price-at-the-door.md): who
// pushes for a discount, with which reason and for how much, and what a thin or a fat bag
// does. Rules that hold whatever the tables say are checked with round numbers. The rest read
// the real tables, so they also check that the tuned numbers keep the design's promises.
// Run them with: bash Tools/test-sim.sh

#include "HaggleData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Economy/Haggle.h"
#include "Economy/HaggleColumns.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>
#include <vector>

using namespace HaggleSim;

namespace
{
	const SimTest::FHaggleDataLoad& Real()
	{
		static const SimTest::FHaggleDataLoad Loaded = []
		{
			const char* Root = std::getenv("SIM_REPO_ROOT");
			return SimTest::LoadHaggleData(std::string(Root ? Root : ".") + "/Data", 1);
		}();
		return Loaded;
	}

	constexpr FCents Dollars(int Amount)
	{
		return static_cast<FCents>(Amount) * EconomySim::CentsPerDollar;
	}

	// Round numbers, so a test can be followed in the head. Nothing here is a tuned number.
	FRules RoundRules()
	{
		FRules Rules;
		Rules.TextShare = 0.5f;
		Rules.AfterThinBag = 0.25f;
		Rules.BluffWalkShare = 0.5f;
		Rules.CaughtWalkPush = 3.f;
		Rules.MostWalkChance = 0.9f;
		Rules.FairBagGrams = 0.1f;
		Rules.EyeNoticeShare = 0.2f;
		Rules.MostExtraShare = 0.25f;
		Rules.FullGiftShare = 0.1f;
		Rules.ThinBagUrge = -0.5f;
		Rules.FatBagUrge = 0.25f;
		Rules.KindUrge = 0.25f;
		return Rules;
	}

	FReason MakeReason(const std::string& Name, ETrueWhen TrueWhen, float Amount, bool bCanBluff)
	{
		FReason Reason;
		Reason.Name = Name;
		Reason.TrueWhen = TrueWhen;
		Reason.Amount = Amount;
		Reason.bCanBluff = bCanBluff;
		Reason.OfferOff = 0.2f;
		Reason.WalkPush = 1.f;
		Reason.Weight = 1.f;
		return Reason;
	}

	// Two reasons: short on cash, which can be a bluff, and a regular's, which can't.
	FData RoundData()
	{
		FData Data;
		Data.Rules = RoundRules();
		Data.Reasons = { MakeReason("ShortOnCash", ETrueWhen::PaydayNear, 2.f, true), MakeReason("Regular", ETrueWhen::VisitsAtLeast, 3.f, false) };
		return Data;
	}

	FPerson RoundPerson()
	{
		FPerson Person;
		Person.Name = "Somebody";
		Person.DiscountTryChance = 0.5f;
		Person.BluffShare = 0.5f;
		Person.TakesExtraChance = 0.5f;
		Person.NoticesAtHomeChance = 0.5f;
		return Person;
	}

	// $50 for something they usually pay $50 for, and would go to $60 for. At the door, second visit, payday far off.
	FMoment FairMoment()
	{
		FMoment Now;
		Now.Ask = Dollars(50);
		Now.Usual = Dollars(50);
		Now.Limit = Dollars(60);
		Now.DaysToPayday = 5;
		Now.Visits = 2;
		return Now;
	}

	// Every roll comes up 0, except that it's a push for the door and not a bluff.
	FDice TruePushAtDoor()
	{
		FDice Dice;
		Dice.Where = 0.99;
		Dice.Bluff = 0.99;
		return Dice;
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("The haggling tables load without problems, with every reason and customer of the first demo")
{
	for (const std::string& Problem : Real().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Real().Data.Reasons.size() >= 6, "there are at least six reasons");
	EXPECT_TRUE(Real().Data.People.size() >= 2, "there are at least two customers");
}

SIM_TEST("Checking the haggling numbers catches the mistakes that would break it")
{
	const auto Count = [](const FData& Data) { return ValidateData(Data, [](const char*, const char*) {}); };
	FData Good = RoundData();
	Good.People = { RoundPerson() };
	EXPECT_TRUE(Count(Good) == 0, "the round numbers are fine");

	FData Bad = Good;
	Bad.Reasons[0].OfferOff = 0.f;
	EXPECT_TRUE(Count(Bad) > 0, "a push for nothing off");
	Bad = Good;
	Bad.Reasons = { MakeReason("LooksSmall", ETrueWhen::BagLooksThin, 0.f, true) };
	Bad.Reasons[0].Where = EWhere::Door;
	EXPECT_TRUE(Count(Bad) > 0, "nothing that can be true");
	Bad = Good;
	Bad.People[0].bNeverHaggles = true;
	EXPECT_TRUE(Count(Bad) > 0, "somebody who never haggles, with a chance to");
	Bad = Good;
	Bad.Rules.ThinBagUrge = 0.5f;
	EXPECT_TRUE(Count(Bad) > 0, "a thin bag that makes them want more");
	Bad = Good;
	Bad.People[0].BluffShare = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(Count(Bad) > 0, "a number that isn't one");
}

// ---------------------------------------------------------------------------
// The dice

SIM_TEST("One order number always gives the same rolls, and another number gives other ones")
{
	const FDice Once = DiceFor(42);
	const FDice Again = DiceFor(42);
	const FDice Other = DiceFor(43);
	EXPECT_TRUE(Once.Push == Again.Push && Once.Where == Again.Where && Once.Bluff == Again.Bluff && Once.Reason == Again.Reason
			&& Once.Hold == Again.Hold && Once.Extra == Again.Extra && Once.Notice == Again.Notice,
		"the same number, the same rolls");
	EXPECT_TRUE(Once.Push != Other.Push && Once.Notice != Other.Notice, "a neighbor's number, other rolls");
}

SIM_TEST("The rolls of an order never change: every saved game keeps them as one number")
{
	// Worked out apart from the game, in Python. If this fails, don't change the numbers here:
	// every customer in every saved game would roll again.
	const FDice Dice = DiceFor(42);
	EXPECT_NEAR(Dice.Push, 0.7415648787718233, 1e-15, "first, do they try");
	EXPECT_NEAR(Dice.Where, 0.1599103928769201, 1e-15, "second, by text or at the door");
	EXPECT_NEAR(Dice.Bluff, 0.27860113025513866, 1e-15, "third, true or a bluff");
	EXPECT_NEAR(Dice.Reason, 0.34419071652363753, 1e-15, "fourth, which reason");
	EXPECT_NEAR(Dice.Hold, 0.03803016854024621, 1e-15, "fifth, do they leave");
	EXPECT_NEAR(Dice.Extra, 0.8682280765465323, 1e-15, "sixth, do they pay for the extra");
	EXPECT_NEAR(Dice.Notice, 0.21840519371218436, 1e-15, "seventh, do they find out");
}

SIM_TEST("The rolls are fair: each averages a half, stays between 0 and 1, and says nothing about the next")
{
	constexpr int Orders = 40000;
	double Sum[7] = {};
	double Together[6] = {};
	bool bInside = true;
	for (int Order = 0; Order < Orders; ++Order)
	{
		const FDice Dice = DiceFor(static_cast<std::uint64_t>(Order));
		const double Rolls[7] = { Dice.Push, Dice.Where, Dice.Bluff, Dice.Reason, Dice.Hold, Dice.Extra, Dice.Notice };
		for (int Index = 0; Index < 7; ++Index)
		{
			Sum[Index] += Rolls[Index];
			bInside = bInside && Rolls[Index] >= 0.0 && Rolls[Index] < 1.0;
			if (Index < 6)
			{
				Together[Index] += Rolls[Index] * Rolls[Index + 1];
			}
		}
	}
	EXPECT_TRUE(bInside, "every roll is from 0 up to 1");
	for (int Index = 0; Index < 7; ++Index)
	{
		EXPECT_NEAR(Sum[Index] / Orders, 0.5, 0.01, "average of roll " + std::to_string(Index));
	}
	for (int Index = 0; Index < 6; ++Index)
	{
		EXPECT_NEAR(Together[Index] / Orders, 0.25, 0.01, "roll " + std::to_string(Index) + " times the next");
	}
}

// ---------------------------------------------------------------------------
// Pushing for a discount

SIM_TEST("Nobody asks for a discount on credit, when they pay by weight, twice for an order, or when they never haggle")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	Now.Visits = 3;
	const FDice Dice = TruePushAtDoor();
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).bPushes, "a regular pushes");

	FMoment Stopped = Now;
	Stopped.bOnCredit = true;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Stopped, Dice).bPushes, "on credit");
	Stopped = Now;
	Stopped.bByWeight = true;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Stopped, Dice).bPushes, "by weight");
	Stopped = Now;
	Stopped.bAlreadyPushed = true;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Stopped, Dice).bPushes, "already pushed by text");
	FPerson Quiet = RoundPerson();
	Quiet.bNeverHaggles = true;
	Stopped = Now;
	Stopped.Ask = Dollars(60);
	EXPECT_TRUE(!PushNow(Data, Quiet, Stopped, Dice).bPushes, "never haggles, even at their limit");
}

SIM_TEST("A first order at a price that suits them is never pushed, and a remembered thin bag makes a push likelier")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	EXPECT_NEAR(PushChance(Data, RoundPerson(), Now), 0.5, 1e-9, "an ordinary visit");
	Now.bRemembersThinBag = true;
	EXPECT_NEAR(PushChance(Data, RoundPerson(), Now), 0.75, 1e-9, "after a thin bag");
	Now.bRemembersThinBag = false;
	Now.bFirstOrder = true;
	EXPECT_NEAR(PushChance(Data, RoundPerson(), Now), 0.0, 1e-9, "the first order");
	Now.Ask = Dollars(55);
	EXPECT_NEAR(PushChance(Data, RoundPerson(), Now), 0.5, 1e-9, "the first order, halfway to their limit");
	Now.Ask = Dollars(500);
	Now.bRemembersThinBag = true;
	EXPECT_NEAR(PushChance(Data, RoundPerson(), Now), 1.0, 1e-9, "never more than certain");
}

SIM_TEST("Above their usual price they push for the usual one at the door, the likelier and harder the dearer it is")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	Now.bFirstOrder = true;
	Now.Ask = Dollars(55);
	FDice Dice; // a roll that says "by text" doesn't matter here
	const FPush Halfway = PushNow(Data, RoundPerson(), Now, Dice);
	EXPECT_TRUE(Halfway.bPushes && !Halfway.bTrue && Halfway.Reason == -1, "they say it's more than they usually pay");
	EXPECT_TRUE(Halfway.Offer == Dollars(50), "they offer their usual price");
	EXPECT_NEAR(Halfway.WalkPush, 0.5, 1e-9, "halfway to the limit, half the push");
	Dice.Push = 0.6;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "at $55 the chance is a half");
	Now.Ask = Dollars(60);
	EXPECT_NEAR(PushNow(Data, RoundPerson(), Now, Dice).WalkPush, 1.0, 1e-9, "at the limit, all of it");
	Now.bByText = true;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "by text they wait to see the bud");
	Now.bByText = false;
	Now.bByWeight = true;
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).bPushes, "charging by weight is no way around it");
	Now.Usual = 0;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "bud worth nothing to them isn't given away");
}

SIM_TEST("A push comes by text or at the door, never both")
{
	const FData Data = RoundData();
	FMoment Door = FairMoment();
	Door.Visits = 3;
	FMoment Text = Door;
	Text.bByText = true;
	int ByText = 0;
	int AtDoor = 0;
	for (std::uint64_t Order = 0; Order < 4000; ++Order)
	{
		FDice Dice = DiceFor(Order);
		Dice.Bluff = 0.99;
		const bool bText = PushNow(Data, RoundPerson(), Text, Dice).bPushes;
		const bool bDoor = PushNow(Data, RoundPerson(), Door, Dice).bPushes;
		EXPECT_TRUE(!(bText && bDoor), "not both for one order");
		ByText += bText ? 1 : 0;
		AtDoor += bDoor ? 1 : 0;
	}
	EXPECT_NEAR(ByText / 4000.0, 0.25, 0.03, "half the pushes, at half the visits, come by text");
	EXPECT_NEAR(AtDoor / 4000.0, 0.25, 0.03, "and the other half at the door");
}

SIM_TEST("A reason for the door is never texted, and one for the phone is never said at the door")
{
	FData Data = RoundData();
	Data.Reasons = { MakeReason("OnlyDoor", ETrueWhen::VisitsAtLeast, 1.f, false), MakeReason("OnlyText", ETrueWhen::VisitsAtLeast, 1.f, false) };
	Data.Reasons[0].Where = EWhere::Door;
	Data.Reasons[1].Where = EWhere::Text;
	FMoment Now = FairMoment();
	for (int Roll = 0; Roll < 10; ++Roll)
	{
		FDice Dice = TruePushAtDoor();
		Dice.Reason = Roll / 10.0;
		Now.bByText = false;
		EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).Reason == 0, "at the door, the door's reason");
		Now.bByText = true;
		Dice.Where = 0.0;
		EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).Reason == 1, "by text, the phone's reason");
	}
}

SIM_TEST("When no text could bring the push, it comes at the door instead of getting lost")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	Now.Visits = 3;
	FDice Dice = TruePushAtDoor();
	Dice.Where = 0.0; // one for the phone
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "it was for the phone");
	Now.bCouldPushByText = false;
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).bPushes, "but there was no phone");
}

SIM_TEST("A push comes back the same from its reason and whether it was true")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	FDice Dice = TruePushAtDoor();
	Dice.Bluff = 0.0;
	const FPush Bluff = PushNow(Data, RoundPerson(), Now, Dice);
	const FPush Again = PushWith(Data, Bluff.Reason, Bluff.bTrue, Now.Ask);
	EXPECT_TRUE(Again.bPushes && Again.Reason == Bluff.Reason && Again.bTrue == Bluff.bTrue && Again.Offer == Bluff.Offer && Again.WalkPush == Bluff.WalkPush,
		"the same push");
	EXPECT_TRUE(!PushWith(Data, -1, true, Now.Ask).bPushes && !PushWith(Data, 2, true, Now.Ask).bPushes, "and none for a reason that isn't there");
}

SIM_TEST("Somebody honest only gives reasons that are true, and lets the price be when none is")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	const FDice Dice = TruePushAtDoor();
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "nothing is true, so nothing is said");
	Now.Visits = 3;
	const FPush Regular = PushNow(Data, RoundPerson(), Now, Dice);
	EXPECT_TRUE(Regular.bPushes && Regular.Reason == 1 && Regular.bTrue, "their third visit makes them a regular");
	EXPECT_TRUE(Regular.Offer == Dollars(40), "and a fifth off $50 is $40");
	Now.Visits = 1;
	Now.DaysToPayday = 1;
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).Reason == 0, "the day before payday they're short");
}

SIM_TEST("A bluff is a reason that isn't true, only where it can be one, and there's less behind it")
{
	const FData Data = RoundData();
	FMoment Now = FairMoment();
	Now.Visits = 3; // true, so a bluff can't use it
	FDice Dice = TruePushAtDoor();
	Dice.Bluff = 0.0;
	const FPush Bluff = PushNow(Data, RoundPerson(), Now, Dice);
	EXPECT_TRUE(Bluff.bPushes && Bluff.Reason == 0 && !Bluff.bTrue, "they say they're short, and they aren't");
	EXPECT_NEAR(Bluff.WalkPush, 0.5, 1e-9, "half as likely to leave over it");
	Now.DaysToPayday = 1;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "when it is true there's nothing left to bluff with");
	FPerson Honest = RoundPerson();
	Honest.BluffShare = 0.f;
	EXPECT_TRUE(PushNow(Data, Honest, Now, Dice).bTrue, "somebody who never bluffs doesn't");
}

SIM_TEST("Nobody calls a fat bag small, or bud worse than a last time that never was")
{
	FData Data;
	Data.Rules = RoundRules();
	Data.Reasons = { MakeReason("LooksSmall", ETrueWhen::BagLooksThin, 0.f, true) };
	FMoment Now = FairMoment();
	FDice Dice = TruePushAtDoor();
	Dice.Bluff = 0.0;
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).bPushes, "a fair bag can be called small");
	Now.bFairBag = false;
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "a fat one can't");

	Data.Reasons = { MakeReason("NotAsGood", ETrueWhen::WorseBud, 10.f, true) };
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, Dice).bPushes, "no bud before this one");
	Now.LastGrade = 2;
	Now.Grade = 2;
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, Dice).bPushes, "with a last time to compare with, they can");
}

SIM_TEST("Each reason is true exactly when the table says")
{
	FMoment Now = FairMoment();
	const FReason Payday = MakeReason("", ETrueWhen::PaydayNear, 2.f, true);
	const auto On = [&Payday, &Now](int Days) { Now.DaysToPayday = Days; return IsTrue(Payday, Now); };
	EXPECT_TRUE(!On(0) && On(1) && On(2) && !On(3), "one or two days before payday, and not on the day");
	Now.bBoughtSincePayday = true;
	EXPECT_TRUE(On(6), "or once they've bought since the last one");

	const FReason Thin = MakeReason("", ETrueWhen::LastBagThin, 0.f, false);
	EXPECT_TRUE(!IsTrue(Thin, Now), "no thin bag to remember");
	Now.bRemembersThinBag = true;
	EXPECT_TRUE(IsTrue(Thin, Now), "a thin bag to remember");

	const FReason Worse = MakeReason("", ETrueWhen::WorseBud, 10.f, true);
	Now.Grade = 2;
	Now.LastGrade = 2;
	EXPECT_TRUE(!IsTrue(Worse, Now), "the same grade");
	Now.Grade = 1;
	EXPECT_TRUE(IsTrue(Worse, Now), "a grade under");
	Now.Score = 70.f;
	Now.LastScore = 79.f;
	EXPECT_TRUE(!IsTrue(Worse, Now), "with scores, nine points isn't enough, whatever the grade");
	Now.LastScore = 80.f;
	EXPECT_TRUE(IsTrue(Worse, Now), "ten is");

	const FReason Round = MakeReason("", ETrueWhen::OverRoundTen, 3.f, false);
	const auto At = [&Round, &Now](int Price) { Now.Ask = Dollars(Price); return IsTrue(Round, Now); };
	EXPECT_TRUE(!At(62) && At(63) && At(69) && !At(70), "$3 or more over a round ten");
	EXPECT_TRUE(!At(9) && !At(10), "a price under $10 has no round ten to go down to");
}

SIM_TEST("An offer is whole dollars, above nothing and never above the price")
{
	FReason Share = MakeReason("", ETrueWhen::PaydayNear, 2.f, true);
	Share.OfferOff = 0.15f;
	EXPECT_TRUE(OfferFor(Share, Dollars(70)) == Dollars(60), "15% off $70 is $59.50, and that rounds to $60");
	EXPECT_TRUE(OfferFor(Share, Dollars(63)) == Dollars(54), "15% off $63 is $53.55, so $54");
	FReason Round = Share;
	Round.Offer = EOffer::RoundTen;
	EXPECT_TRUE(OfferFor(Round, Dollars(63)) == Dollars(60), "the round ten under $63");
	EXPECT_TRUE(OfferFor(Round, Dollars(60)) == Dollars(60) && OfferFor(Round, Dollars(7)) == Dollars(7), "nothing to take off");
	bool bFine = true;
	for (int Price = 1; Price <= 400; ++Price)
	{
		for (const FReason& Reason : Real().Data.Reasons)
		{
			const FCents Offer = OfferFor(Reason, Dollars(Price));
			bFine = bFine && Offer > 0 && Offer <= Dollars(Price) && Offer % EconomySim::CentsPerDollar == 0;
		}
	}
	EXPECT_TRUE(bFine, "for every reason and every price up to $400");
	FData Data = RoundData();
	Data.Reasons = { Share };
	FMoment Now = FairMoment();
	Now.DaysToPayday = 1;
	Now.Ask = Dollars(2);
	Now.Usual = Dollars(2);
	Now.Limit = Dollars(3);
	EXPECT_TRUE(!PushNow(Data, RoundPerson(), Now, TruePushAtDoor()).bPushes, "15% off $2 is still $2, so they don't bother");
}

SIM_TEST("A reason with twice the weight is given twice as often")
{
	FData Data = RoundData();
	Data.Reasons[1].Weight = 2.f;
	FMoment Now = FairMoment();
	Now.Visits = 3;
	Now.DaysToPayday = 1; // both are true
	int Given[2] = {};
	for (std::uint64_t Order = 0; Order < 30000; ++Order)
	{
		FDice Dice = TruePushAtDoor();
		Dice.Reason = DiceFor(Order).Reason;
		const FPush Push = PushNow(Data, RoundPerson(), Now, Dice);
		EXPECT_TRUE(Push.bPushes, "one of the two always fits");
		Given[Push.Reason == 1 ? 1 : 0] += 1;
	}
	EXPECT_NEAR(Given[1] / 30000.0, 2.0 / 3.0, 0.01, "the heavier one");
	Data.Reasons[1].Weight = 0.f;
	EXPECT_TRUE(PushNow(Data, RoundPerson(), Now, TruePushAtDoor()).Reason == 0, "a reason with no weight is never given");
}

SIM_TEST("Holding your price can lose the sale, never for certain")
{
	const FRules Rules = RoundRules();
	EXPECT_NEAR(WalkChance(Rules, 0.25, 1.0), 0.25, 1e-9, "their own chance at the limit");
	EXPECT_NEAR(WalkChance(Rules, 0.25, 0.0), 0.0, 1e-9, "nothing behind it");
	EXPECT_NEAR(WalkChance(Rules, 0.5, 4.0), 0.9, 1e-6, "never above the most");
}

// ---------------------------------------------------------------------------
// Thin and fat bags

SIM_TEST("The label calls a bag fair, thin or fat by what the scale says")
{
	const FRules Rules = RoundRules();
	EXPECT_TRUE(BagLooks(Rules, 3.5f, 3.4f) == EBag::Fair && BagLooks(Rules, 3.5f, 3.6f) == EBag::Fair, "a tenth of a gram is fair");
	EXPECT_TRUE(BagLooks(Rules, 3.5f, 3.3f) == EBag::Thin, "two tenths under is thin");
	EXPECT_TRUE(BagLooks(Rules, 3.5f, 3.7f) == EBag::Fat, "two tenths over is fat");
}

SIM_TEST("Charging by weight is the agreed price for the share that's in the bag")
{
	EXPECT_TRUE(PriceByWeight(Dollars(70), 7.f, 6.f) == Dollars(60), "6 of 7 g for $70 is $60");
	EXPECT_TRUE(PriceByWeight(Dollars(70), 7.f, 8.f) == Dollars(80), "8 g is $80");
	EXPECT_TRUE(PriceByWeight(Dollars(35), 3.5f, 3.1f) == Dollars(31), "3.1 of 3.5 g for $35 is $31");
	EXPECT_TRUE(PriceByWeight(Dollars(35), 3.5f, 3.5f) == Dollars(35), "a full bag is the price you agreed");
	// 0.7 g of 1.4 for $5 is exactly $2.50. Half a dollar always rounds up, whatever a float makes of 0.7 and 1.4.
	EXPECT_TRUE(PriceByWeight(Dollars(5), 1.4f, 0.7f) == Dollars(3), "half a dollar rounds up");
	bool bHonest = true;
	for (int Limit = 40; Limit <= 60; ++Limit)
	{
		for (int Hundredths = 281; Hundredths <= 420; ++Hundredths)
		{
			const float Shown = static_cast<float>(Hundredths) / 100.f;
			bHonest = bHonest && PriceByWeight(Dollars(Limit), 3.5f, Shown) <= PriceByWeight(Dollars(Limit), 3.5f, Shown + 0.01f)
				&& PriceByWeight(Dollars(Limit - 1), 3.5f, Shown) <= PriceByWeight(Dollars(Limit), 3.5f, Shown);
		}
	}
	EXPECT_TRUE(bHonest, "a price under their limit stays under it by weight, and more bud never costs less");
}

SIM_TEST("A bag a fifth short shows at the door, and they offer what's in it")
{
	const FRules Rules = RoundRules();
	FPerson Person = RoundPerson();
	EXPECT_TRUE(ShowsThin(Rules, Person, 5.f, 4.f), "1 g short of 5 shows");
	EXPECT_TRUE(!ShowsThin(Rules, Person, 5.f, 4.1f), "0.9 g doesn't");
	EXPECT_TRUE(!ShowsThin(Rules, Person, 5.f, 6.f), "a fat bag isn't thin");
	const FPush Word = ThinBagWord(Rules, Dollars(50), 5.f, 4.f);
	EXPECT_TRUE(Word.bPushes && Word.Offer == Dollars(40), "$50 for 5 g is $40 for 4");
	EXPECT_TRUE(Word.Reason == -1 && !Word.bTrue, "it's no reason from the table, so giving in to it is no kindness");
	EXPECT_NEAR(Word.WalkPush, 3.0, 1e-6, "and holding is a bad idea");
	EXPECT_TRUE(!ThinBagWord(Rules, Dollars(50), 5.f, 5.2f).bPushes, "a scale that reads too much leaves nothing to take off");
	Person.bNeverHaggles = true;
	EXPECT_TRUE(!ShowsThin(Rules, Person, 5.f, 3.f), "somebody who never checks a bag says nothing");
}

SIM_TEST("They pay for the extra only if there is some, not too much, and the money for it")
{
	const FRules Rules = RoundRules();
	const FPerson Person = RoundPerson();
	FDice Dice;
	const auto Takes = [&](float Shown, FCents Price, FCents Left, bool bCredit) { return TakesExtra(Rules, Person, 4.f, Shown, Price, Left, bCredit, Dice); };
	EXPECT_TRUE(Takes(5.f, Dollars(50), Dollars(50), false), "a quarter extra, with exactly the money");
	EXPECT_TRUE(!Takes(5.f, Dollars(50), Dollars(49), false), "a dollar short");
	EXPECT_TRUE(!Takes(5.2f, Dollars(52), Dollars(90), false), "more extra than anybody pays for");
	EXPECT_TRUE(!Takes(4.1f, Dollars(41), Dollars(90), false), "a fair bag has no extra");
	EXPECT_TRUE(!Takes(5.f, Dollars(50), Dollars(90), true), "on credit you can't charge for more");
	Dice.Extra = 0.5;
	EXPECT_TRUE(!Takes(5.f, Dollars(50), Dollars(90), false), "and it's still up to them");
}

// ---------------------------------------------------------------------------
// What happens afterwards

SIM_TEST("A thin bag at the full price costs you when they find out, and paying for the weight doesn't")
{
	const FRules Rules = RoundRules();
	const FPerson Person = RoundPerson();
	FHandover Sale;
	Sale.OrderedGrams = 5.f;
	Sale.ChargedGrams = 5.f;
	Sale.TrueGrams = 4.5f;
	Sale.ToleranceGrams = 0.2f;
	FDice Finds;
	FAftermath After = AfterSale(Rules, Person, Sale, Finds);
	EXPECT_TRUE(After.bFoundOutAtHome && After.ThinBag == EThinBag::Remembered, "they weigh it at home");
	EXPECT_NEAR(After.Urge, -0.5, 1e-6, "and come back later");

	FDice Misses;
	Misses.Notice = 0.5;
	After = AfterSale(Rules, Person, Sale, Misses);
	EXPECT_TRUE(!After.bFoundOutAtHome && After.Urge == 0.f, "they never notice");
	EXPECT_TRUE(After.ThinBag == EThinBag::Unchanged, "but it doesn't make up for an earlier one");

	Sale.TrueGrams = 4.8f;
	EXPECT_TRUE(!AfterSale(Rules, Person, Sale, Finds).bFoundOutAtHome, "within their tolerance");
	Sale.TrueGrams = 4.f;
	Sale.ChargedGrams = 4.f;
	After = AfterSale(Rules, Person, Sale, Finds);
	EXPECT_TRUE(!After.bFoundOutAtHome && After.Urge == 0.f && After.ThinBag == EThinBag::Forgiven, "you charged for what it weighs");
	Sale.ChargedGrams = 4.4f;
	EXPECT_TRUE(AfterSale(Rules, Person, Sale, Finds).bFoundOutAtHome, "but a scale that reads too much makes a cheat of you");

	Sale.ChargedGrams = 5.f;
	Sale.bSawItWasThin = true;
	After = AfterSale(Rules, Person, Sale, Finds);
	EXPECT_TRUE(After.Urge < 0.f && After.ThinBag == EThinBag::Remembered && !After.bFoundOutAtHome, "they saw it and paid anyway");
	Sale.bPaidWhatItWeighs = true;
	After = AfterSale(Rules, Person, Sale, Finds);
	EXPECT_TRUE(After.Urge == 0.f && After.ThinBag == EThinBag::Remembered, "they had to say it, so they remember");
}

SIM_TEST("A gift and a kindness bring them back sooner and make up for a thin bag")
{
	const FRules Rules = RoundRules();
	const FPerson Person = RoundPerson();
	const FDice Dice;
	FHandover Sale;
	Sale.OrderedGrams = 5.f;
	Sale.ChargedGrams = 5.f;
	Sale.ToleranceGrams = 0.1f;
	Sale.TrueGrams = 5.f;
	FAftermath After = AfterSale(Rules, Person, Sale, Dice);
	EXPECT_TRUE(After.Urge == 0.f && After.ThinBag == EThinBag::Forgiven, "a fair bag makes up for a thin one, and that's all");
	Sale.TrueGrams = 5.08f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.0, 1e-9, "extra they can't tell from a fair bag earns nothing");
	Sale.TrueGrams = 5.25f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.125, 1e-5, "half the full gift, half the thanks");
	Sale.TrueGrams = 5.5f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.25, 1e-5, "a tenth extra is the full gift");
	Sale.TrueGrams = 9.f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.25, 1e-5, "and more buys nothing more");
	Sale.TrueGrams = 6.f;
	Sale.ChargedGrams = 6.f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.0, 1e-9, "extra they paid for is no gift");
	Sale.ChargedGrams = 5.f;
	Sale.TrueGrams = 5.f;
	Sale.bLetThemHaveIt = true;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.0, 1e-9, "giving in to a bluff earns nothing");
	Sale.bReasonWasTrue = true;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, Dice).Urge, 0.25, 1e-6, "a kindness when they needed it does");
	FPerson Quiet = Person;
	Quiet.bNeverHaggles = true;
	Sale.TrueGrams = 2.f;
	After = AfterSale(Rules, Quiet, Sale, Dice);
	EXPECT_TRUE(!After.bFoundOutAtHome && After.Urge == 0.f, "somebody who never checks never complains");
}

SIM_TEST("Extra they pay for uses up their wanting, and extra they turned down first is no surprise")
{
	const FRules Rules = RoundRules();
	const FPerson Person = RoundPerson();
	FHandover Sale;
	Sale.OrderedGrams = 4.f;
	Sale.UsualGrams = 8.f;
	Sale.ChargedGrams = 4.f;
	Sale.TrueGrams = 4.f;
	Sale.ToleranceGrams = 0.1f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, FDice{}).ExtraWantUsed, 0.0, 1e-9, "a fair bag uses up its own order and nothing more");
	Sale.ChargedGrams = 5.f;
	Sale.TrueGrams = 5.f;
	FAftermath After = AfterSale(Rules, Person, Sale, FDice{});
	EXPECT_NEAR(After.ExtraWantUsed, 0.125, 1e-6, "a gram more, of the eight they usually buy");
	EXPECT_NEAR(After.Urge, 0.0, 1e-9, "and nothing to thank you for");
	FPerson Quiet = Person;
	Quiet.bNeverHaggles = true;
	EXPECT_NEAR(AfterSale(Rules, Quiet, Sale, FDice{}).ExtraWantUsed, 0.125, 1e-6, "somebody who never argues fills up just the same");

	Sale.ChargedGrams = 4.f;
	EXPECT_NEAR(AfterSale(Rules, Person, Sale, FDice{}).Urge, 0.25, 1e-6, "a surprise gram brings them back sooner");
	Sale.bTurnedDownExtra = true;
	After = AfterSale(Rules, Person, Sale, FDice{});
	EXPECT_TRUE(After.Urge == 0.f && After.ExtraWantUsed == 0.f && After.ThinBag == EThinBag::Forgiven,
		"one you tried to charge for doesn't, though it still makes up for a thin bag");
}

SIM_TEST("Nobody wants more after buying than before, however small the bag or big the gift")
{
	const FData& Data = Real().Data;
	bool bFine = true;
	for (const char* Name : { "Lenny", "Kai", "Nadia" })
	{
		for (const float Usual : { 3.5f, 7.f, 14.f, 28.f })
		{
			for (const float Ordered : { 1.f, 3.5f, 7.f })
			{
				for (float Extra = 0.f; Extra <= 4.f; Extra += 0.1f)
				{
					FHandover Sale;
					Sale.OrderedGrams = Ordered;
					Sale.UsualGrams = Usual;
					Sale.ChargedGrams = Ordered;
					Sale.TrueGrams = Ordered + Extra;
					Sale.ToleranceGrams = 0.2f;
					Sale.bLetThemHaveIt = true;
					Sale.bReasonWasTrue = true;
					bFine = bFine && AfterSale(Data.Rules, Real().Person(Name), Sale, FDice{}).Urge <= Ordered / Usual;
				}
			}
		}
	}
	EXPECT_TRUE(bFine, "the thanks are never more than the order they just had filled");
}

SIM_TEST("Broken numbers never crash the haggling or give a price that isn't one")
{
	const float Bad[] = { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity(), -1.f, 0.f, 1e30f };
	const FCents Prices[] = { -Dollars(5), 0, 1, Dollars(50), std::numeric_limits<FCents>::max() };
	bool bFine = true;
	for (const float A : Bad)
	{
		for (const float B : Bad)
		{
			FData Data = RoundData();
			Data.Rules.TextShare = A;
			Data.Rules.BluffWalkShare = B;
			Data.Rules.MostWalkChance = A;
			Data.Reasons[0].Amount = B;
			Data.Reasons[0].OfferOff = A;
			Data.Reasons[0].Weight = B;
			Data.Reasons[1].WalkPush = A;
			FPerson Person = RoundPerson();
			Person.DiscountTryChance = A;
			Person.BluffShare = B;
			for (const FCents Price : Prices)
			{
				FMoment Now = FairMoment();
				Now.Ask = Price;
				Now.Score = A;
				Now.LastScore = B;
				Now.Visits = 9;
				const FPush Push = PushNow(Data, Person, Now, FDice{});
				bFine = bFine && (!Push.bPushes || (Push.Offer >= 0 && Push.Offer < Price && std::isfinite(Push.WalkPush)));
				const FCents ByWeight = PriceByWeight(Price, A, B);
				bFine = bFine && (Price <= 0 || ByWeight >= 0);
				const double Leaves = WalkChance(Data.Rules, static_cast<double>(A), static_cast<double>(B));
				bFine = bFine && Leaves >= 0.0 && Leaves <= 1.0;
				bFine = bFine && !TakesExtra(Data.Rules, Person, A, B, ByWeight, -1, false, FDice{});
			}
			FHandover Sale;
			Sale.OrderedGrams = A;
			Sale.TrueGrams = B;
			Sale.ChargedGrams = A;
			for (const float Usual : Bad)
			{
				Sale.UsualGrams = Usual;
				const FAftermath After = AfterSale(RoundRules(), Person, Sale, FDice{});
				bFine = bFine && std::isfinite(After.Urge) && std::isfinite(After.ExtraWantUsed) && After.ExtraWantUsed >= 0.f;
			}
		}
	}
	EXPECT_TRUE(bFine, "offers stay under the price, and chances stay chances");
}

// ---------------------------------------------------------------------------
// The design's promises, with the real tables

SIM_TEST("At a price that suits them, Lenny and Kai push now and again, and most of the time it's true")
{
	const FData& Data = Real().Data;
	for (const char* Name : { "Lenny", "Kai" })
	{
		const FPerson Person = Real().Person(Name);
		int Pushes = 0;
		int True = 0;
		constexpr int Orders = 20000;
		for (int Order = 0; Order < Orders; ++Order)
		{
			const FDice Dice = DiceFor(static_cast<std::uint64_t>(Order));
			FMoment Now = FairMoment();
			Now.Ask = Dollars(63);
			Now.Usual = Dollars(63);
			Now.Limit = Dollars(77);
			Now.Visits = 4;
			Now.DaysToPayday = 1 + Order % 7;
			Now.bByText = true;
			FPush Push = PushNow(Data, Person, Now, Dice);
			if (!Push.bPushes)
			{
				Now.bByText = false;
				Push = PushNow(Data, Person, Now, Dice);
			}
			Pushes += Push.bPushes ? 1 : 0;
			True += Push.bPushes && Push.bTrue ? 1 : 0;
		}
		const double Often = static_cast<double>(Pushes) / Orders;
		EXPECT_GT(Often, 0.1, std::string(Name) + " pushes sometimes");
		EXPECT_LT(Often, 0.4, std::string(Name) + " doesn't push every time");
		EXPECT_GT(True, Pushes / 2, std::string(Name) + " mostly tells the truth");
	}
}

SIM_TEST("In the real tables a bluff has less behind it than the truth, and a thin bag that shows has the most")
{
	const FRules& Rules = Real().Data.Rules;
	EXPECT_LT(Rules.BluffWalkShare, 1.f, "a bluff is safer to hold against");
	for (const FReason& Reason : Real().Data.Reasons)
	{
		EXPECT_LT(Reason.WalkPush, Rules.CaughtWalkPush, "caught cheating is worse than " + Reason.Name);
	}
	const FReason* Thin = Real().Reason("LastWasLight");
	EXPECT_TRUE(Thin != nullptr && !Thin->bCanBluff, "nobody makes up a thin bag");
}

SIM_TEST("In the real tables Lenny always finds a thin bag at home, and Kai now and then")
{
	EXPECT_NEAR(Real().Person("Lenny").NoticesAtHomeChance, 1.0, 1e-6, "Lenny weighs every bag");
	const float Kai = Real().Person("Kai").NoticesAtHomeChance;
	EXPECT_TRUE(Kai > 0.f && Kai < 1.f, "Kai only sometimes gets the kitchen scale out");
}
