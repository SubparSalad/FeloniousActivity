// Automated tests for the floorboard stash. They read the real data tables (the stash's
// row in DT_Equipment, its recipe and DT_StashRules), so they also check that the tuned
// numbers play the way the design wants: care hides better than a rush, a full stash turns
// things away without losing any, and less smell gets out of it.
// Run them with: bash Tools/test-sim.sh

#include "CaseData.h"
#include "CraftData.h"
#include "EconomyData.h"
#include "HeatData.h"
#include "LaunderingData.h"
#include "PlantData.h"
#include "SkillData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"
#include "Heat/HeatModel.h"
#include "Laundering/LaunderingModel.h"
#include "Progression/Carryover.h"
#include "Storage/StashModel.h"
#include "Storage/StashModelColumns.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace StashSim;

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	// The stash as demo version 2 has it.
	const FData& Version2()
	{
		static const SimTest::FStashDataLoad Loaded = SimTest::LoadStashData(Root() + "/Data", "FullDemo", 2);
		return Loaded.Data;
	}

	// A made-up spot with round numbers, for rules that hold whatever the tables say:
	// 2 liters, half the smell, a best concealment of 80, 1 liter per 100 g and 0.1 per $1,000.
	FData RoundNumbers()
	{
		FData Data;
		Data.bEnabled = true;
		Data.Rules = { 1.f, 0.1f };
		Data.Spot = { 2.f, 50.f, 80.f };
		return Data;
	}

	const SimTest::FCraftData& Crafting()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(Root() + "/Data");
		return Loaded;
	}

	// The Build_FloorStash craft with these hands: how hard they lever, then how flush the board sits.
	CraftSim::FCraftResult Hands(float Lever, float Flush)
	{
		const float Values[] = { Lever, Flush };
		return CraftSim::Craft(Crafting().Recipe("Build_FloorStash"), Crafting().RulesFor("Demo", "Demo"), CraftSim::FCrafter{},
			Values, 2, 0.f);
	}
	CraftSim::FCraftResult CarefulHands()
	{
		return Hands(1.f, 0.98f);
	}
	CraftSim::FCraftResult RushedHands()
	{
		return Hands(1.05f, 0.7f);
	}

	FStash Built(const FData& Data, const CraftSim::FCraftResult& Work, FMinute Minute = 0)
	{
		FStash Stash;
		EXPECT_TRUE(Build(Stash, Data, Work, Minute) == EResult::Done && Stash.bBuilt, "the stash gets built");
		return Stash;
	}

	// A sealed bag that weighs what its label says.
	CraftSim::FBag BagOf(float Grams)
	{
		CraftSim::FBag Bag;
		Bag.TrueGrams = Grams;
		Bag.ShownGrams = Grams;
		Bag.TargetGrams = Grams;
		return Bag;
	}

	EResult Put(FStash& Stash, const FData& Data, float Grams)
	{
		int Id = 0;
		return PutBag(Stash, Data, BagOf(Grams), Id);
	}

	// The id of the bag that has been in there longest, or 0 when there is none.
	int OldestBag(const FStash& Stash)
	{
		return Stash.Bags.empty() ? 0 : Stash.Bags.front().Id;
	}

	float GramsIn(const FStash& Stash)
	{
		float Grams = 0.f;
		for (const FStoredBag& Stored : Stash.Bags)
		{
			Grams += Stored.Bag.TrueGrams;
		}
		return Grams;
	}

	constexpr FCents Dollars(std::int64_t Amount)
	{
		return Amount * 100;
	}

	// Everything a stash holds, as text, so "nothing changed" is one comparison.
	std::string Describe(const FStash& Stash)
	{
		std::string Text = (Stash.bBuilt ? "built " : "not built ") + std::to_string(Stash.Finish) + " at " + std::to_string(Stash.BuiltAtMinute)
			+ ", next bag " + std::to_string(Stash.NextBagId) + ", cash " + std::to_string(Stash.Cash);
		for (const FStoredBag& Stored : Stash.Bags)
		{
			Text += ", bag " + std::to_string(Stored.Id) + " " + std::to_string(Stored.Bag.TrueGrams) + " g";
		}
		return Text;
	}

	// How many of these searches walk past a stash like this one.
	int SearchesThatMiss(const FStash& Stash, const FData& Data, int Searches)
	{
		CraftSim::FRandom Random = CraftSim::SeededRandom(116);
		int Missed = 0;
		for (int Index = 0; Index < Searches; ++Index)
		{
			FStash Copy = Stash;
			Missed += Search(Copy, Data, Random).bFound ? 0 : 1;
		}
		return Missed;
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("the stash's tables load cleanly, and it arrives with demo version 2: version one has none")
{
	const SimTest::FStashDataLoad VersionOne = SimTest::LoadStashData(Root() + "/Data", "VersionOne");
	const SimTest::FStashDataLoad FullDemo = SimTest::LoadStashData(Root() + "/Data", "FullDemo");
	for (const SimTest::FStashDataLoad* Load : { &VersionOne, &FullDemo })
	{
		EXPECT_TRUE(Load->Problems.empty(), Load->Problems.empty() ? "" : Load->Problems.front());
	}
	EXPECT_TRUE(!VersionOne.Data.bEnabled, "the VersionOne preset has no stash");
	EXPECT_TRUE(FullDemo.Data.bEnabled, "the FullDemo preset has one");
	for (int Version = 1; Version <= 6; ++Version)
	{
		const bool bOn = SimTest::LoadStashData(Root() + "/Data", "FullDemo", Version).Data.bEnabled;
		EXPECT_TRUE(bOn == (Version >= 2), "demo version " + std::to_string(Version) + (bOn ? " has" : " doesn't have") + " a stash");
	}
}

SIM_TEST("the check on the stash's numbers catches a spot that holds nothing, one nobody could ever find, and rules that take no room")
{
	const auto Problems = [](const FData& Data) { return ValidateData(Data, [](const char*, const char*) {}); };
	EXPECT_TRUE(Problems(Version2()) == 0 && Problems(RoundNumbers()) == 0, "the real numbers and the round ones are fine");
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const auto With = [](auto Change)
	{
		FData Data = RoundNumbers();
		Change(Data);
		return Data;
	};
	EXPECT_TRUE(Problems(With([](FData& D) { D.Spot.SizeLiters = 0.f; })) == 1, "a stash that holds nothing");
	EXPECT_TRUE(Problems(With([](FData& D) { D.Spot.BestConcealment = 100.f; })) == 1, "a stash nobody could ever find: nothing is safe forever");
	EXPECT_TRUE(Problems(With([](FData& D) { D.Spot.BestConcealment = 0.f; })) == 1, "a hiding spot that hides nothing");
	EXPECT_TRUE(Problems(With([](FData& D) { D.Spot.SmellReductionPercent = 101.f; })) == 1, "more than all of the smell");
	EXPECT_TRUE(Problems(With([](FData& D) { D.Rules.LitersPer100Grams = 0.f; })) == 1, "product that takes no room");
	EXPECT_TRUE(Problems(With([](FData& D) { D.Rules.LitersPer1000USD = 60.f; })) == 1, "milliliters typed where liters go");
	EXPECT_TRUE(Problems(With([NaN](FData& D) { D.Spot.SizeLiters = NaN; })) >= 1, "a size that isn't a number");
}

// ---------------------------------------------------------------------------
// Building it

SIM_TEST("there's no stash until it's built: it holds nothing, hides nothing and keeps no smell in")
{
	const FData Data = RoundNumbers();
	FStash Stash;
	const std::string Before = Describe(Stash);
	const FSpot Spot = SpotOf(Stash, Data);
	EXPECT_TRUE(Spot.SizeLiters == 0.f && Spot.SmellReductionPercent == 0.f && Spot.Concealment == 0.f, "nothing to read yet");
	FCents Jar = Dollars(50);
	CraftSim::FBag Bag;
	EXPECT_TRUE(Put(Stash, Data, 3.5f) == EResult::NotBuilt && TakeBag(Stash, Data, 1, Bag) == EResult::NotBuilt, "no bags in or out");
	EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(20)) == EResult::NotBuilt && TakeCash(Stash, Data, Jar, Dollars(20)) == EResult::NotBuilt,
		"no cash in or out");
	CraftSim::FRandom Random = CraftSim::SeededRandom(1);
	EXPECT_TRUE(!Search(Stash, Data, Random).bFound, "and a search finds nothing");
	EXPECT_TRUE(Jar == Dollars(50) && Describe(Stash) == Before, "nothing changed");
}

SIM_TEST("a stash is built once: a second build is refused and the first one's finish stands")
{
	FStash Stash = Built(Version2(), CarefulHands(), 5000);
	EXPECT_TRUE(Stash.Finish == CarefulHands().Finish && Stash.BuiltAtMinute == 5000, "it keeps its finish and when it was built");
	const std::string Before = Describe(Stash);
	EXPECT_TRUE(Build(Stash, Version2(), RushedHands(), 9000) == EResult::AlreadyBuilt, "there's only one loose board");
	EXPECT_TRUE(Describe(Stash) == Before, "the first stash is as it was");
}

SIM_TEST("a craft that made nothing builds nothing, and a cracked board still makes a stash")
{
	FStash Stash;
	CraftSim::FCraftResult Ruined = CarefulHands();
	Ruined.bRuined = true;
	Ruined.OutputAmount = 0.f;
	EXPECT_TRUE(Build(Stash, Version2(), Ruined, 0) == EResult::BuildFailed && !Stash.bBuilt, "ruined work leaves a floor");
	EXPECT_TRUE(Build(Stash, Version2(), CraftSim::FCraftResult{}, 0) == EResult::BuildFailed && !Stash.bBuilt, "so does no work at all");
	const CraftSim::FCraftResult Cracked = Hands(1.6f, 0.98f);
	EXPECT_TRUE(Cracked.bHazard, "levering that hard cracks the board");
	EXPECT_TRUE(Build(Stash, Version2(), Cracked, 0) == EResult::Done, "but there's a hole under it all the same");
	EXPECT_LT(SpotOf(Stash, Version2()).Concealment, SpotOf(Built(Version2(), CarefulHands()), Version2()).Concealment, "a cracked board shows");
}

// ---------------------------------------------------------------------------
// Hiding

SIM_TEST("concealment is the spot's best times the build's finish")
{
	CraftSim::FCraftResult Work;
	Work.OutputAmount = 1.f;
	for (const float Finish : { 0.f, 0.25f, 0.5f, 1.f })
	{
		Work.Finish = Finish;
		EXPECT_NEAR(SpotOf(Built(RoundNumbers(), Work), RoundNumbers()).Concealment, 80.f * Finish, 1e-4, "a best of 80 at finish " + SimTest::Num(Finish));
	}
	const float Perfect = SpotOf(Built(Version2(), Hands(1.f, 1.f)), Version2()).Concealment;
	EXPECT_NEAR(Perfect, SimTest::FCraftData::Number(Crafting().Equipment, "Stash_Floorboard", "EffectAmount"), 1e-4,
		"perfect hands reach the number in DT_Equipment");
}

SIM_TEST("a careful build hides better than a rushed one: more searches walk right past it")
{
	const FStash Careful = Built(Version2(), CarefulHands());
	const FStash Rushed = Built(Version2(), RushedHands());
	const float CarefulHides = SpotOf(Careful, Version2()).Concealment;
	const float RushedHides = SpotOf(Rushed, Version2()).Concealment;
	EXPECT_GT(CarefulHides, RushedHides + 10.f, "care is worth more than ten searches in a hundred");
	EXPECT_LT(CarefulHides, 100.f, "but nothing is hidden for certain");
	EXPECT_GT(RushedHides, 0.f, "and a rushed one still beats the table");

	const int Searches = 20000;
	const float CarefulMissed = 100.f * static_cast<float>(SearchesThatMiss(Careful, Version2(), Searches)) / static_cast<float>(Searches);
	const float RushedMissed = 100.f * static_cast<float>(SearchesThatMiss(Rushed, Version2(), Searches)) / static_cast<float>(Searches);
	EXPECT_NEAR(CarefulMissed, CarefulHides, 1.5, "concealment is the percent of searches that miss a careful one");
	EXPECT_NEAR(RushedMissed, RushedHides, 1.5, "and a rushed one");
	std::printf("    a careful stash is missed by %.0f searches in 100, a rushed one by %.0f\n",
		static_cast<double>(CarefulMissed), static_cast<double>(RushedMissed));
}

// ---------------------------------------------------------------------------
// Room

SIM_TEST("a full stash refuses the next bag, which stays in your hands, and takes it once there's room")
{
	FStash Stash = Built(Version2(), CarefulHands());
	const float Ounce = SimTest::FCraftData::Number(Crafting().PackageSizes, "Ounce", "Grams");
	int Bags = 0;
	while (Bags < 1000 && Put(Stash, Version2(), Ounce) == EResult::Done)
	{
		++Bags;
	}
	EXPECT_TRUE(Bags >= 3 && Bags < 1000, "it holds a few ounces and then it's full, not " + std::to_string(Bags));
	EXPECT_LE(UsedLiters(Stash, Version2()), SpotOf(Stash, Version2()).SizeLiters + 1e-4f, "never more than it holds");
	const std::string Full = Describe(Stash);
	int Id = 99;
	EXPECT_TRUE(PutBag(Stash, Version2(), BagOf(Ounce), Id) == EResult::Full && Id == 0, "one more doesn't go in");
	EXPECT_TRUE(Describe(Stash) == Full, "and nothing inside moved");
	CraftSim::FBag Out;
	EXPECT_TRUE(TakeBag(Stash, Version2(), OldestBag(Stash), Out) == EResult::Done && Out.TrueGrams == Ounce, "take one out");
	EXPECT_TRUE(Put(Stash, Version2(), Ounce) == EResult::Done, "and there's room for it");
	std::printf("    it holds %d ounces, or $%.0f in twenties\n", Bags,
		static_cast<double>(Version2().Spot.SizeLiters / Version2().Rules.LitersPer1000USD * 1000.f));
}

SIM_TEST("a full stash refuses more cash, and every dollar stays in the jar")
{
	const FData Data = RoundNumbers(); // 2 liters at 0.1 per $1,000 is $20,000
	FStash Stash = Built(Data, CarefulHands());
	FCents Jar = Dollars(25000);
	EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(25000)) == EResult::Full && Jar == Dollars(25000) && Stash.Cash == 0, "the whole jar doesn't fit");
	EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(20000)) == EResult::Done, "$20,000 does");
	EXPECT_TRUE(Jar == Dollars(5000) && Stash.Cash == Dollars(20000), "and it left the jar");
	EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(20)) == EResult::Full && Jar == Dollars(5000) && Stash.Cash == Dollars(20000), "then not one twenty more");
	EXPECT_TRUE(TakeCash(Stash, Data, Jar, Dollars(20)) == EResult::Done && PutCash(Stash, Data, Jar, Dollars(20)) == EResult::Done, "take one out and it fits");
	EXPECT_TRUE(Jar + Stash.Cash == Dollars(25000), "not a cent was made or lost");
}

SIM_TEST("bags and cash share the same room")
{
	const FData Data = RoundNumbers();
	FStash Stash = Built(Data, CarefulHands());
	FCents Jar = Dollars(15000);
	EXPECT_TRUE(Put(Stash, Data, 100.f) == EResult::Done, "a liter of product");
	EXPECT_NEAR(UsedLiters(Stash, Data), 1.f, 1e-5, "is half the stash");
	EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(15000)) == EResult::Full, "a liter and a half of cash doesn't fit beside it");
	EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(10000)) == EResult::Done, "a liter does");
	EXPECT_NEAR(UsedLiters(Stash, Data), 2.f, 1e-5, "and that's all of it");
	EXPECT_TRUE(Put(Stash, Data, 1.f) == EResult::Full, "not even a gram more");
}

SIM_TEST("room goes by what's really in the bag, not by its label")
{
	const FData Data = RoundNumbers();
	FStash Stash = Built(Data, CarefulHands());
	CraftSim::FBag Heavy = BagOf(100.f);
	Heavy.TrueGrams = 150.f;
	int Id = 0;
	EXPECT_TRUE(PutBag(Stash, Data, Heavy, Id) == EResult::Done, "a heavy bag");
	EXPECT_NEAR(UsedLiters(Stash, Data), 1.5f, 1e-5, "takes up what it weighs");
	CraftSim::FBag Second = BagOf(40.f); // 50 g of room left
	Second.TrueGrams = 60.f;
	EXPECT_TRUE(PutBag(Stash, Data, Second, Id) == EResult::Full, "and a label that would fit doesn't help a bag that won't");
}

SIM_TEST("rounding never turns away the last bag that fits")
{
	FData Data = RoundNumbers();
	Data.Spot.SizeLiters = 0.7f; // seven bags of 10 g, and 0.7 is a hair more than a float can say
	FStash Stash = Built(Data, CarefulHands());
	for (int Bag = 1; Bag <= 7; ++Bag)
	{
		EXPECT_TRUE(Put(Stash, Data, 10.f) == EResult::Done, "bag " + std::to_string(Bag) + " of seven fits");
	}
	EXPECT_TRUE(Put(Stash, Data, 0.1f) == EResult::Full, "and then it's full");
}

SIM_TEST("the bags and the cash of the thirty-second hide fit: three ounces and a thousand dollars")
{
	FStash Stash = Built(Version2(), CarefulHands());
	const float Ounce = SimTest::FCraftData::Number(Crafting().PackageSizes, "Ounce", "Grams");
	FCents Jar = Dollars(1000);
	EXPECT_TRUE(Put(Stash, Version2(), Ounce) == EResult::Done && Put(Stash, Version2(), Ounce) == EResult::Done
		&& Put(Stash, Version2(), Ounce) == EResult::Done, "three bags on the table");
	EXPECT_TRUE(PutCash(Stash, Version2(), Jar, Dollars(1000)) == EResult::Done, "and the cash");
	FStash CashOnly = Built(Version2(), CarefulHands());
	Jar = Dollars(20000);
	EXPECT_TRUE(PutCash(CashOnly, Version2(), Jar, Dollars(20000)) == EResult::Done, "later, $20,000 fits too");
	EXPECT_GT(UsedLiters(CashOnly, Version2()), 1.f, "and takes over a liter, as docs/mechanics/04 says");
}

// ---------------------------------------------------------------------------
// In and out

SIM_TEST("what goes in comes out the same: every bag and every cent")
{
	FStash Stash = Built(Version2(), CarefulHands());
	CraftSim::FBag Light = BagOf(3.5f);
	Light.TrueGrams = 3.31f;
	Light.ShownGrams = 3.3f;
	Light.Verdict = CraftSim::EBagVerdict::Light;
	Light.SmellReductionPercent = 20.f;
	Light.Quality.Aroma = 71.f;
	int LightId = 0;
	int GramId = 0;
	EXPECT_TRUE(PutBag(Stash, Version2(), Light, LightId) == EResult::Done && PutBag(Stash, Version2(), BagOf(1.f), GramId) == EResult::Done, "two bags in");
	EXPECT_TRUE(LightId > 0 && GramId > 0 && LightId != GramId, "each has its own id");
	FCents Jar = 12345;
	EXPECT_TRUE(PutCash(Stash, Version2(), Jar, 2345) == EResult::Done && Jar == 10000 && Stash.Cash == 2345, "some of the jar in");
	CraftSim::FBag Out;
	EXPECT_TRUE(TakeBag(Stash, Version2(), LightId, Out) == EResult::Done, "the light bag out");
	EXPECT_TRUE(Out.TrueGrams == 3.31f && Out.ShownGrams == 3.3f && Out.TargetGrams == 3.5f && Out.Verdict == CraftSim::EBagVerdict::Light
		&& Out.SmellReductionPercent == 20.f && Out.Quality.Aroma == 71.f, "exactly as it went in");
	EXPECT_TRUE(TakeCash(Stash, Version2(), Jar, 2345) == EResult::Done && Jar == 12345 && Stash.Cash == 0, "and all the cash back");
	EXPECT_TRUE(TakeBag(Stash, Version2(), GramId, Out) == EResult::Done && Out.TrueGrams == 1.f && Stash.Bags.empty(), "then the gram");
	EXPECT_NEAR(UsedLiters(Stash, Version2()), 0.f, 0.f, "it's empty again");
}

SIM_TEST("two players reaching in at once each get the bag they asked for, and nobody gets one twice")
{
	FStash Stash = Built(Version2(), CarefulHands());
	int First = 0;
	int Second = 0;
	int Third = 0;
	PutBag(Stash, Version2(), BagOf(1.f), First);
	PutBag(Stash, Version2(), BagOf(2.f), Second);
	PutBag(Stash, Version2(), BagOf(3.f), Third);
	CraftSim::FBag Mine;
	CraftSim::FBag Theirs;
	EXPECT_TRUE(TakeBag(Stash, Version2(), First, Mine) == EResult::Done && Mine.TrueGrams == 1.f, "one player takes the first bag");
	EXPECT_TRUE(TakeBag(Stash, Version2(), Third, Theirs) == EResult::Done && Theirs.TrueGrams == 3.f, "the other still gets the third");
	EXPECT_TRUE(TakeBag(Stash, Version2(), First, Theirs) == EResult::NoSuchBag && Theirs.TrueGrams == 3.f, "a bag that's gone is gone");
	int Fourth = 0;
	PutBag(Stash, Version2(), BagOf(4.f), Fourth);
	EXPECT_TRUE(Fourth != First && Fourth != Second && Fourth != Third, "and its id is never handed out again");
	EXPECT_NEAR(GramsIn(Stash), 6.f, 1e-5, "the second and the fourth are in there");
}

SIM_TEST("the stash refuses what isn't there: too much cash, no cash, an empty bag, a bag it never had")
{
	FStash Stash = Built(Version2(), CarefulHands());
	FCents Jar = Dollars(100);
	EXPECT_TRUE(PutCash(Stash, Version2(), Jar, Dollars(40)) == EResult::Done, "$40 in");
	const std::string Before = Describe(Stash);
	EXPECT_TRUE(PutCash(Stash, Version2(), Jar, Dollars(61)) == EResult::NotEnough, "more than the jar has left");
	EXPECT_TRUE(TakeCash(Stash, Version2(), Jar, Dollars(41)) == EResult::NotEnough, "more than the stash holds");
	for (const FCents Amount : { FCents{ 0 }, FCents{ -1 }, Dollars(-40), std::numeric_limits<FCents>::min() })
	{
		EXPECT_TRUE(PutCash(Stash, Version2(), Jar, Amount) == EResult::Nothing && TakeCash(Stash, Version2(), Jar, Amount) == EResult::Nothing,
			"no money, or less than none, is not a way to take some");
	}
	for (const float Grams : { 0.f, -3.5f, std::numeric_limits<float>::quiet_NaN() })
	{
		EXPECT_TRUE(Put(Stash, Version2(), Grams) == EResult::Nothing, "an empty bag");
	}
	CraftSim::FBag Bag = BagOf(7.f);
	for (const int Id : { 0, -1, 1, 99 })
	{
		EXPECT_TRUE(TakeBag(Stash, Version2(), Id, Bag) == EResult::NoSuchBag && Bag.TrueGrams == 7.f, "a bag it never had");
	}
	EXPECT_TRUE(Jar == Dollars(60) && Describe(Stash) == Before, "and nothing changed");
}

// ---------------------------------------------------------------------------
// Smell

SIM_TEST("less smell gets out of the stash: 30% less from a bag in it than from the same bag on the table")
{
	// Drying buds of the demo's smelliest strain, in a leaky zip baggie.
	const SimTest::FPlantData Plants = SimTest::LoadPlantData(Root() + "/Data/Growing");
	PlantSim::FBatch Batch;
	Batch.DryGrams = 28.f;
	Batch.AromaPotential = Plants.Strain("RentParty").AromaPotential;
	Batch.AromaKeep = 1.f;
	const float Smell = PlantSim::SmellOf(Batch, Plants.RulesRow("Demo"));
	const float Baggie = SimTest::FCraftData::Number(Crafting().Equipment, "Baggies_100", "SmellReductionPercent");
	const FSpot Spot = SpotOf(Built(Version2(), RushedHands()), Version2());

	const float OnTheTable[] = { Baggie };
	const float InTheStash[] = { Baggie, Spot.SmellReductionPercent };
	const float Out = HeatSim::SmellReachingHallway(Smell, OnTheTable, 1);
	const float Under = HeatSim::SmellReachingHallway(Smell, InTheStash, 2);
	EXPECT_GT(Out, 0.f, "a leaky bag smells");
	EXPECT_LT(Under, Out, "less of it from under the floor");
	EXPECT_GT(Under, 0.f, "but some still does");
	EXPECT_NEAR(1.f - Under / Out, SimTest::FCraftData::Number(Crafting().Equipment, "Stash_Floorboard", "SmellReductionPercent") / 100.f, 1e-4,
		"by the share in DT_Equipment, and a rushed build seals as well as a careful one");
}

// ---------------------------------------------------------------------------
// What a search does

namespace
{
	constexpr CaseSim::FLink Me{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };

	const CaseSim::FData& Police()
	{
		static const SimTest::FCaseDataLoad Loaded = SimTest::LoadCaseData(Root() + "/Data", "Stage2");
		return Loaded.Data;
	}

	// A stash with two ounces and $400 in it, and a stream whose first search does or doesn't find it.
	FStash Stocked()
	{
		FStash Stash = Built(Version2(), CarefulHands());
		FCents Jar = Dollars(400);
		EXPECT_TRUE(Put(Stash, Version2(), 28.f) == EResult::Done && Put(Stash, Version2(), 28.f) == EResult::Done
			&& PutCash(Stash, Version2(), Jar, Dollars(400)) == EResult::Done, "two ounces and $400 go in");
		return Stash;
	}

	CraftSim::FRandom StreamThat(bool bFinds)
	{
		for (std::uint32_t Seed = 1; Seed < 1000; ++Seed)
		{
			FStash Stash = Stocked();
			CraftSim::FRandom Random = CraftSim::SeededRandom(Seed);
			if (Search(Stash, Version2(), Random).bFound == bFinds)
			{
				return CraftSim::SeededRandom(Seed);
			}
		}
		EXPECT_TRUE(false, bFinds ? "no search ever finds the stash" : "every search finds the stash");
		return CraftSim::FRandom{};
	}
}

SIM_TEST("a search that finds the stash takes everything in it, and the case file gets the grams and the cash")
{
	FStash Stash = Stocked();
	CraftSim::FRandom Random = StreamThat(true);
	const FFound Found = Search(Stash, Version2(), Random);
	EXPECT_TRUE(Found.bFound && Found.Bags.size() == 2 && Found.Cash == Dollars(400), "they have both bags and the cash");
	EXPECT_NEAR(Found.ProductGrams, 56.f, 1e-4, "two ounces");
	EXPECT_TRUE(Stash.Bags.empty() && Stash.Cash == 0, "and the stash is empty");
	EXPECT_TRUE(Stash.bBuilt, "the hole under the board is still there");

	CaseSim::FCase Case = CaseSim::NewCase(Police(), 5, Me, Home, 0);
	CaseSim::FSearch InTheRoom;
	InTheRoom.Basis = CaseSim::EBasis::Consent;
	InTheRoom.Place = Home;
	InTheRoom.ProductGrams = Found.ProductGrams;
	InTheRoom.CashCents = Found.Cash;
	const CaseSim::FSearchResult Result = CaseSim::ResolveSearch(Case, Police(), InTheRoom);
	float Grams = 0.f;
	FCents Cash = 0;
	for (int Index = 0; Index < Result.FoundCount; ++Index)
	{
		const CaseSim::FItem* Item = CaseSim::FindItem(Case, Result.Found[Index]);
		Grams += Item != nullptr ? Item->Grams : 0.f;
		Cash += Item != nullptr ? Item->Cents : 0;
	}
	EXPECT_TRUE(!Result.bEmpty, "it's evidence now");
	EXPECT_NEAR(Grams, 56.f, 1e-4, "the product they seized");
	EXPECT_TRUE(Cash == Dollars(400), "and the cash");
}

SIM_TEST("a search that misses the stash leaves everything in it, and an empty-handed search hurts the case")
{
	FStash Stash = Stocked();
	const std::string Before = Describe(Stash);
	CraftSim::FRandom Random = StreamThat(false);
	const FFound Missed = Search(Stash, Version2(), Random);
	EXPECT_TRUE(!Missed.bFound && Missed.Bags.empty() && Missed.ProductGrams == 0.f && Missed.Cash == 0, "they have nothing");
	EXPECT_TRUE(Describe(Stash) == Before, "and everything is where you left it");

	CaseSim::FCase Case = CaseSim::NewCase(Police(), 5, Me, Home, 0);
	CaseSim::FSearch InTheRoom;
	InTheRoom.Basis = CaseSim::EBasis::Consent;
	InTheRoom.Place = Home;
	InTheRoom.ProductGrams = Missed.ProductGrams;
	InTheRoom.CashCents = Missed.Cash;
	EXPECT_TRUE(CaseSim::ResolveSearch(Case, Police(), InTheRoom).bEmpty, "the case file has an empty search");

	// Getting caught: a raid takes the cash it finds and leaves the secure stash alone. What the
	// searchers missed is that stash.
	std::vector<std::string> Problems;
	const SkillSim::FCarryover Carryover = SimTest::LoadCarryover(Root() + "/Data", Problems);
	EXPECT_TRUE(Problems.empty(), "DT_CaughtCarryover loads");
	EXPECT_TRUE(SkillSim::Keep(Carryover, SkillSim::EHolding::SecureStash, SkillSim::EOutcome::Raid, Stash.Cash) == Dollars(400),
		"so a raid leaves you the $400");
}

SIM_TEST("the same search gives the same answer every time, and each one is a fresh roll")
{
	CraftSim::FRandom Once = CraftSim::SeededRandom(7);
	CraftSim::FRandom Again = CraftSim::SeededRandom(7);
	int Finds = 0;
	for (int Index = 0; Index < 200; ++Index)
	{
		FStash A = Stocked();
		FStash B = Stocked();
		const bool bFirst = Search(A, Version2(), Once).bFound;
		EXPECT_TRUE(bFirst == Search(B, Version2(), Again).bFound, "search " + std::to_string(Index) + " replays the same");
		Finds += bFirst ? 1 : 0;
	}
	EXPECT_TRUE(Finds > 0 && Finds < 200, "some of them find it and some don't");
}

// ---------------------------------------------------------------------------
// Cash that has been under the floor

SIM_TEST("cash from the stash goes to the bank like any other, and the books don't know it was under the floor")
{
	const LaunderingSim::FSetup Bank = SimTest::LoadMoneyRules(Root() + "/Data", "Standard").Setup;
	LaunderingSim::FMoney Straight = LaunderingSim::NewMoney(Bank, 0);
	LaunderingSim::FMoney Hidden = LaunderingSim::NewMoney(Bank, 0);
	LaunderingSim::FSignals StraightSignals;
	LaunderingSim::FSignals HiddenSignals;
	EXPECT_TRUE(LaunderingSim::DepositCash(Straight, Bank, Dollars(500), StraightSignals) == LaunderingSim::EResult::Done, "$500 straight from the jar");

	FStash Stash = Built(Version2(), CarefulHands());
	FCents Jar = Dollars(500);
	EXPECT_TRUE(PutCash(Stash, Version2(), Jar, Dollars(500)) == EResult::Done && Jar == 0, "$500 under the floor");
	EXPECT_TRUE(Hidden.Bank == LaunderingSim::NewMoney(Bank, 0).Bank && Hidden.Deposits.empty(), "isn't in the bank, and no record says it exists");
	EXPECT_TRUE(TakeCash(Stash, Version2(), Jar, Dollars(500)) == EResult::Done && Jar == Dollars(500), "then back in your hands");
	EXPECT_TRUE(LaunderingSim::DepositCash(Hidden, Bank, Jar, HiddenSignals) == LaunderingSim::EResult::Done, "and in the bank");
	EXPECT_TRUE(Hidden.Bank == Straight.Bank && HiddenSignals.size() == StraightSignals.size(), "the same money, and the same signals");
}

// ---------------------------------------------------------------------------
// Switched off before demo version 2

SIM_TEST("switched off, every stash call says so and changes nothing, even with something already in it")
{
	FData Tables = Version2();
	Tables.bEnabled = false;
	for (const FData& Data : { FData{}, Tables })
	{
		for (const FStash& Start : { FStash{}, Stocked() })
		{
			FStash Stash = Start;
			FCents Jar = Dollars(100);
			int Id = 5;
			CraftSim::FBag Bag = BagOf(7.f);
			EXPECT_TRUE(Build(Stash, Data, CarefulHands(), 100) == EResult::Off, "no building");
			EXPECT_TRUE(PutBag(Stash, Data, BagOf(1.f), Id) == EResult::Off && Id == 0, "nothing in");
			EXPECT_TRUE(TakeBag(Stash, Data, 1, Bag) == EResult::Off && Bag.TrueGrams == 7.f, "nothing out");
			EXPECT_TRUE(PutCash(Stash, Data, Jar, Dollars(20)) == EResult::Off && TakeCash(Stash, Data, Jar, Dollars(20)) == EResult::Off
				&& Jar == Dollars(100), "no cash either way");
			const FSpot Spot = SpotOf(Stash, Data);
			EXPECT_TRUE(Spot.SizeLiters == 0.f && Spot.SmellReductionPercent == 0.f && Spot.Concealment == 0.f && UsedLiters(Stash, Data) == 0.f,
				"nothing to read");
			CraftSim::FRandom Random = CraftSim::SeededRandom(3);
			EXPECT_TRUE(!Search(Stash, Data, Random).bFound && Random.State == CraftSim::SeededRandom(3).State, "nothing to find, and the dice don't move");
			EXPECT_TRUE(Describe(Stash) == Describe(Start), "and it is as it was: " + Describe(Stash));
		}
	}
}

namespace
{
	// Two weeks of the one-room demo, as text: every order, sale and rent day, and all the
	// heat and police business, hour by hour, with an ounce bag at home that smells. With a
	// stash's data, everything a stash can do is tried too: it's built on day 2, takes the bag
	// and most of the jar every night and gives the cash back every morning, and police search
	// it on day 10.
	std::string PlayDemo(const EconomySim::FSetup& Selling, const HeatSim::FData& Heat, const CaseSim::FData& CaseData, const FData* StashData)
	{
		namespace Econ = EconomySim;
		std::string Text;
		Econ::FEvents Texts;
		Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, 7, Texts);
		HeatSim::FHeat Room = HeatSim::NewHeat(Heat, 21);
		CaseSim::FCase Case = CaseSim::NewCase(CaseData, 5, Me, Home, Economy.Minute);
		FStash Stash;
		const FData NoStash;
		const FData& Data = StashData != nullptr ? *StashData : NoStash;
		CraftSim::FRandom Dice = CraftSim::SeededRandom(116);
		const float RawSmell = 6.f;
		bool bBagAtHome = true;
		int StashedBag = 0;

		const Econ::FMinute End = Econ::StartOfDay(15) + Selling.Rules.WakeUpHour * Econ::MinutesPerHour;
		while (Economy.Minute < End)
		{
			Econ::FEvents Events;
			Econ::AdvanceTo(Economy, Selling, Economy.Minute + Econ::MinutesPerHour, Events);
			// A player who takes every order and hands over the right bag.
			for (size_t Index = 0; Index < Events.size(); ++Index)
			{
				const Econ::FEvent Event = Events[Index];
				Text += std::to_string(static_cast<int>(Event.Type)) + "@" + std::to_string(Event.Minute) + "=" + std::to_string(Event.Amount) + ";";
				Econ::FEvents More;
				if (Event.Type == Econ::EEventType::OrderTexted)
				{
					Econ::AnswerOrder(Economy, Selling, Event.OrderId, true, More);
				}
				else if (Event.Type == Econ::EEventType::VisitorArrived)
				{
					HeatSim::RecordVisitor(Room, Heat, false);
					if (const Econ::FOrder* Order = Econ::FindOrder(Economy, Event.OrderId))
					{
						Econ::FBag Bag;
						Bag.Grams = Selling.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
						if (Econ::OfferBag(Economy, Selling, Event.OrderId, Bag, More) == Econ::EOfferResult::Haggling)
						{
							Econ::AnswerHaggle(Economy, Selling, Event.OrderId, Econ::EHaggleAnswer::MeetInMiddle, More);
						}
						HeatSim::RecordSale(Room, Heat, false);
					}
				}
				Events.insert(Events.end(), More.begin(), More.end());
			}

			const int Day = HeatSim::DayOf(Economy.Minute);
			const int Hour = HeatSim::HourOfDay(Economy.Minute);
			CaseSim::FSearch Found;
			Found.Basis = CaseSim::EBasis::Consent;
			Found.Place = Home;
			if (StashData != nullptr)
			{
				CraftSim::FBag Bag = BagOf(28.f);
				if (Day >= 2 && Hour == 9)
				{
					Build(Stash, Data, CarefulHands(), Economy.Minute);
					TakeCash(Stash, Data, Economy.Cash, Stash.Cash);
				}
				if (bBagAtHome && StashedBag == 0 && Hour == 20)
				{
					PutBag(Stash, Data, Bag, StashedBag);
				}
				if (Hour == 23)
				{
					PutCash(Stash, Data, Economy.Cash, Economy.Cash - Dollars(20));
				}
				if (Day == 10 && Hour == 4)
				{
					const FFound Taken = Search(Stash, Data, Dice);
					bBagAtHome = bBagAtHome && Taken.Bags.empty();
					Found.ProductGrams = Taken.ProductGrams;
					Found.CashCents = Taken.Cash;
				}
			}
			// The bag's own packaging, then whatever it's in.
			const float Barriers[] = { 20.f, StashedBag != 0 ? SpotOf(Stash, Data).SmellReductionPercent : 0.f };
			HeatSim::FHourConditions Smelly;
			Smelly.SmellInHallway = bBagAtHome ? HeatSim::SmellReachingHallway(RawSmell, Barriers, 2) : 0.f;
			const HeatSim::FHourReport Now = HeatSim::AdvanceGameHour(Room, Heat, Smelly);
			CaseSim::SyncHeat(Case, CaseData, Room.LifetimeAdded, Home);
			if (Found.ProductGrams > 0.f || Found.CashCents > 0)
			{
				CaseSim::ResolveSearch(Case, CaseData, Found);
			}
			const CaseSim::FHourReport File = CaseSim::AdvanceGameHour(Case, CaseData);
			char Line[200];
			std::snprintf(Line, sizeof Line, "heat %.9g level %d case %.9g items %d jar %lld;", static_cast<double>(Now.Heat), Now.Level,
				static_cast<double>(File.Strength), Case.ItemCount, static_cast<long long>(Economy.Cash));
			Text += Line;
		}
		return Text;
	}
}

SIM_TEST("demo version one plays exactly the same with the stash wired in: every order, sale, rent day, dollar and point of heat")
{
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
	EXPECT_TRUE(Selling.Problems.empty(), "the selling tables load cleanly");
	const SimTest::FStashDataLoad Stashes[] = { SimTest::LoadStashData(Root() + "/Data", "VersionOne"), SimTest::LoadStashData(Root() + "/Data", "FullDemo", 1) };
	const char* Presets[] = { "VersionOne", "FullDemo" };
	for (int Index = 0; Index < 2; ++Index)
	{
		// The case file is stage 2's, on purpose: then there is police business that could change.
		const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", Presets[Index]);
		const std::string Plain = PlayDemo(Selling.Setup, Heat.Data, Police(), nullptr);
		const std::string Wired = PlayDemo(Selling.Setup, Heat.Data, Police(), &Stashes[Index].Data);
		EXPECT_TRUE(Plain.size() > 10000, "the scripted fortnight sells something and makes heat");
		EXPECT_TRUE(Wired == Plain, std::string(Presets[Index]) + "'s heat, played as version 1: nothing at all is different");
	}
	// The comparison can fail: in version 2 the same wiring keeps smell in, moves the cash and gets searched.
	const SimTest::FHeatDataLoad Heat = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
	EXPECT_TRUE(PlayDemo(Selling.Setup, Heat.Data, Police(), &Version2()) != PlayDemo(Selling.Setup, Heat.Data, Police(), nullptr),
		"in version 2 it changes the heat, the jar and the case");
}

// ---------------------------------------------------------------------------
// Broken numbers

SIM_TEST("broken numbers never lose anything, never make room and never hide a stash for certain")
{
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	for (const float Bad : { NaN, Infinity, -Infinity, -1.f, 0.f })
	{
		const std::string What = "with " + SimTest::Num(Bad);
		// A rule that says a thing takes no room, or less than none, lets nothing in.
		FData NoRoom = RoundNumbers();
		NoRoom.Rules = { Bad, Bad };
		FStash Stash = Built(NoRoom, CarefulHands());
		FCents Jar = Dollars(100);
		EXPECT_TRUE(Put(Stash, NoRoom, 1.f) == EResult::Full && PutCash(Stash, NoRoom, Jar, Dollars(1)) == EResult::Full && Jar == Dollars(100),
			What + " as the room things take, nothing goes in");
		// Something put in before the table broke still comes out.
		FStash Before = Stocked();
		CraftSim::FBag Bag;
		EXPECT_TRUE(TakeBag(Before, NoRoom, OldestBag(Before), Bag) == EResult::Done && TakeCash(Before, NoRoom, Jar, Dollars(400)) == EResult::Done
			&& Jar == Dollars(500), What + " what's inside can still be taken out");
		EXPECT_TRUE(std::isfinite(UsedLiters(Before, NoRoom)) && UsedLiters(Before, NoRoom) >= 0.f, What + " the room taken up is still a number");

		FData NoSpot = RoundNumbers();
		NoSpot.Spot = { Bad, Bad, Bad };
		FStash Odd = Built(NoSpot, CarefulHands());
		const FSpot Spot = SpotOf(Odd, NoSpot);
		EXPECT_TRUE(Spot.SizeLiters >= 0.f && std::isfinite(Spot.SizeLiters) && Spot.SmellReductionPercent >= 0.f && Spot.SmellReductionPercent <= 100.f
			&& Spot.Concealment >= 0.f && Spot.Concealment <= 100.f, What + " as the spot's row, what the game reads is still in range");
		EXPECT_TRUE(Put(Odd, NoSpot, 1.f) == EResult::Full, What + " as its size, nothing fits");

		CraftSim::FCraftResult Work = CarefulHands();
		Work.Finish = Bad;
		const float Concealment = SpotOf(Built(RoundNumbers(), Work), RoundNumbers()).Concealment;
		EXPECT_TRUE(Concealment >= 0.f && Concealment <= 80.f, What + " as the finish, it hides no better than its best");
	}
	FStash Stash = Built(RoundNumbers(), CarefulHands());
	EXPECT_TRUE(Put(Stash, RoundNumbers(), Infinity) == EResult::Full && Stash.Bags.empty(), "an endless bag doesn't fit");
	FCents Jar = std::numeric_limits<FCents>::max();
	EXPECT_TRUE(PutCash(Stash, RoundNumbers(), Jar, std::numeric_limits<FCents>::max()) == EResult::Full && Jar == std::numeric_limits<FCents>::max(),
		"nor does all the money there could be");
}
