// Automated tests for cash banded into bricks (demo version 3). Rules that hold whatever the
// tables say are checked with round numbers. The rest read the real tables, so they also check
// that the tuned numbers keep the design's promises: a brick is worth its band for cash you
// keep, and not for cash you're about to spend.
// Run them with: bash Tools/test-sim.sh

#include "CashData.h"
#include "CraftData.h"
#include "EconomyData.h"
#include "RecipeLearningData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeLearning.h"
#include "Economy/CashBricks.h"
#include "Economy/CashBricksColumns.h"
#include "Economy/EconomyModel.h"
#include "Storage/StashModel.h"
#include "Storage/StashModelColumns.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace CashSim;

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	// Bricks as demo version 3 has them.
	const FData& Version3()
	{
		static const SimTest::FCashDataLoad Loaded = SimTest::LoadCashData(DataFolder(), "FullDemo", 3);
		return Loaded.Data;
	}

	const SimTest::FCraftData& Crafting()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(DataFolder());
		return Loaded;
	}

	constexpr FCents Dollars(std::int64_t Amount)
	{
		return Amount * 100;
	}

	// Made-up rules with round numbers: $100 a brick, 1 liter per $1,000 in bricks, 10 minutes to
	// count $1,000 loose (so a minute for the cash in a brick) and a tenth of a minute per brick.
	FData RoundNumbers()
	{
		FData Data;
		Data.bEnabled = true;
		Data.Rules = { 1.f, 10.f, 0.1f };
		Data.BrickCash = Dollars(100);
		return Data;
	}

	// A finished craft that came out this neat.
	CraftSim::FCraftResult Work(float Finish)
	{
		CraftSim::FCraftResult Result;
		Result.OutputAmount = 1.f;
		Result.Finish = Finish;
		return Result;
	}

	// The Band_Cash craft, with the stack squared up this well (0 to 1).
	CraftSim::FCraftResult Hands(float Square)
	{
		return CraftSim::Craft(Crafting().Recipe("Band_Cash"), Crafting().RulesFor("Demo", "Demo"), CraftSim::FCrafter{}, &Square, 1, 0.f);
	}

	// A pile with this many bricks of $100 in it, each this neat.
	FBricks Bricks(int Count, float Finish = 1.f)
	{
		return FBricks(static_cast<std::size_t>(Count), FBrick{ Dollars(100), Finish });
	}

	// How neat the brick on top is, or -1 when there is none.
	float TopFinish(const FBricks& Banded)
	{
		return Banded.empty() ? -1.f : Banded.back().Finish;
	}
}

// ---------------------------------------------------------------------------
// The tables

SIM_TEST("the numbers for cash bricks load cleanly, and they arrive with demo version 3: versions 1 and 2 have none")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FCashDataLoad Load = SimTest::LoadCashData(DataFolder(), Preset);
		EXPECT_TRUE(Load.Problems.empty(), Load.Problems.empty() ? "" : Load.Problems.front());
		EXPECT_TRUE(Load.Data.bEnabled == (Load.DemoVersion >= 3), std::string(Preset) + " has bricks only from version 3");
	}
	for (int Version = 1; Version <= 6; ++Version)
	{
		const bool bOn = SimTest::LoadCashData(DataFolder(), "FullDemo", Version).Data.bEnabled;
		EXPECT_TRUE(bOn == (Version >= 3), "demo version " + std::to_string(Version) + (bOn ? " has" : " doesn't have") + " cash bricks");
	}
}

SIM_TEST("the check on the numbers catches an empty brick, one that's slower to count than loose cash, and typing mistakes")
{
	const auto Problems = [](const FData& Data) { return ValidateData(Data, [](const char*, const char*) {}); };
	const auto Named = [](const FData& Data)
	{
		std::string Columns;
		ValidateData(Data, [&Columns](const char* Column, const char*) { Columns += std::string(Columns.empty() ? "" : ", ") + Column; });
		return Columns;
	};
	const auto With = [](auto Change)
	{
		FData Data = RoundNumbers();
		Change(Data);
		return Data;
	};
	EXPECT_TRUE(Problems(Version3()) == 0 && Problems(RoundNumbers()) == 0, "the real numbers and the round ones are fine");
	EXPECT_TRUE(Named(With([](FData& D) { D.BrickCash = 0; })) == "Input1Amount", "a brick with nothing in it is one mistake, in the recipe");
	EXPECT_TRUE(Named(With([](FData& D) { D.Rules.CountMinutesPerBrick = 1.f; })) == "CountMinutesPerBrick", "a brick that takes as long to count as the same cash loose");
	EXPECT_TRUE(Named(With([](FData& D) { D.Rules.BrickLitersPer1000USD = 60.f; })) == "BrickLitersPer1000USD", "milliliters typed where liters go");
	EXPECT_TRUE(Problems(With([](FData& D) { D.Rules.CountMinutesPer1000USD = std::numeric_limits<float>::quiet_NaN(); })) >= 1, "minutes that aren't a number");
}

// ---------------------------------------------------------------------------
// Banding

SIM_TEST("banding puts a hundred loose dollars in a brick, and the pile still holds every cent")
{
	const FCents Jar = Dollars(260);
	FBricks Banded;
	EXPECT_TRUE(BandedCash(Banded) == 0 && LooseCash(Jar, Banded) == Jar, "at first it's all loose");
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Jar, Work(0.8f)) == EResult::Done, "one brick");
	EXPECT_TRUE(Banded.size() == 1 && TopFinish(Banded) == 0.8f, "as neat as the work was");
	EXPECT_TRUE(BandedCash(Banded) == Dollars(100) && LooseCash(Jar, Banded) == Dollars(160), "and $160 is still loose");
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Jar, Work(0.3f)) == EResult::Done && LooseCash(Jar, Banded) == Dollars(60), "a second one");
	EXPECT_TRUE(Banded.size() == 2 && TopFinish(Banded) == 0.3f, "goes on top of the first");
}

SIM_TEST("only loose cash can be banded: not what the pile doesn't have, and nothing twice")
{
	FBricks Banded;
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Dollars(100) - 1, Work(1.f)) == EResult::NotEnough && Banded.empty(), "a cent short of a brick");
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Dollars(100), Work(1.f)) == EResult::Done, "exactly a brick");
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Dollars(100), Work(1.f)) == EResult::NotEnough && Banded.size() == 1, "the same $100 can't go in another");
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Dollars(199), Work(1.f)) == EResult::NotEnough && Banded.size() == 1, "nor can the $99 next to it");
	EXPECT_TRUE(Band(Banded, RoundNumbers(), 0, Work(1.f)) == EResult::NotEnough && LooseCash(0, Banded) == 0, "and an empty pile has less than none loose");
}

SIM_TEST("a craft that made nothing bands nothing")
{
	FBricks Banded;
	EXPECT_TRUE(Band(Banded, RoundNumbers(), Dollars(500), CraftSim::FCraftResult{}) == EResult::NothingMade && Banded.empty(), "no work at all");
}

SIM_TEST("while bricks are switched off, nothing is banded and counting takes no time")
{
	FData Off = RoundNumbers();
	Off.bEnabled = false;
	FBricks Banded;
	EXPECT_TRUE(Band(Banded, Off, Dollars(500), Work(1.f)) == EResult::Off && Banded.empty(), "no bricks");
	EXPECT_TRUE(CountMinutes(Dollars(500), Banded, Off) == 0.f, "and the jar is counted at a look, as it always was");
}

// ---------------------------------------------------------------------------
// Counting and room

SIM_TEST("a brick is counted at a glance instead of note by note, and a messy one lies in between")
{
	const FData Data = RoundNumbers();
	EXPECT_NEAR(CountMinutes(Dollars(600), {}, Data), 6.f, 1e-5, "$600 loose, at 10 minutes per $1,000");
	EXPECT_NEAR(CountMinutes(Dollars(600), Bricks(6), Data), 0.6f, 1e-5, "six neat bricks are six glances");
	EXPECT_NEAR(CountMinutes(Dollars(600), Bricks(2), Data), 4.2f, 1e-5, "two bricks and $400 loose");
	EXPECT_NEAR(CountMinutes(Dollars(100), Bricks(1, 0.f), Data), 1.f, 1e-5, "the messiest brick is counted like loose cash");
	EXPECT_NEAR(CountMinutes(Dollars(100), Bricks(1, 0.5f), Data), 0.55f, 1e-5, "a half-neat one is halfway");
	EXPECT_NEAR(CountMinutes(0, {}, Data), 0.f, 0.f, "there's nothing to count in an empty jar");
}

SIM_TEST("a brick takes less room than the same cash loose, and a messy one bulges")
{
	const FData Data = RoundNumbers();
	const float Loose = 2.f; // liters per $1,000
	const auto Liters = [&Data](float Finish, float LooseLiters) { return BrickLiters({ Dollars(100), Finish }, Data, LooseLiters); };
	EXPECT_NEAR(Liters(1.f, Loose), 0.1, 1e-6, "a neat brick of $100 at 1 liter per $1,000");
	EXPECT_NEAR(Liters(0.f, Loose), 0.2, 1e-6, "the messiest takes what loose cash takes");
	EXPECT_NEAR(Liters(0.5f, Loose), 0.15, 1e-6, "and a half-neat one is halfway");
	EXPECT_NEAR(BrickLiters({ Dollars(500), 1.f }, Data, Loose), 0.5, 1e-6, "five times the cash is five times the room");
}

// ---------------------------------------------------------------------------
// Paying

SIM_TEST("paying takes the loose cash first, then opens bricks from the top, and no more than it needs")
{
	const auto Three = [] { return FBricks{ { Dollars(100), 0.1f }, { Dollars(100), 0.2f }, { Dollars(100), 0.3f } }; };
	FBricks Banded = Three(); // in a jar of $350
	EXPECT_TRUE(OpenToPay(Banded, Dollars(300)) == 0 && Banded.size() == 3, "$50 comes out of the loose cash");
	EXPECT_TRUE(OpenToPay(Banded, Dollars(300) - 1) == 1 && Banded.size() == 2, "one cent more opens a brick");
	EXPECT_TRUE(TopFinish(Banded) == 0.2f, "the one on top");
	EXPECT_TRUE(LooseCash(Dollars(300) - 1, Banded) == Dollars(100) - 1, "and what's left of it is loose");
	EXPECT_TRUE(OpenToPay(Banded, Dollars(300) - 1) == 0, "nothing else is opened for the same money");
	Banded = Three();
	EXPECT_TRUE(OpenToPay(Banded, Dollars(140)) == 2 && Banded.size() == 1 && LooseCash(Dollars(140), Banded) == Dollars(40), "$210 out of $350 opens two");
	Banded = Three();
	EXPECT_TRUE(OpenToPay(Banded, 0) == 3 && Banded.empty(), "and an empty jar has no bricks in it");
	EXPECT_TRUE(OpenToPay(Banded, 0) == 0, "however often you look");
}

SIM_TEST("whatever comes in, gets banded and goes out, the loose and the banded cash always add up to the pile")
{
	const FData Data = RoundNumbers();
	CraftSim::FRandom Random = CraftSim::SeededRandom(20);
	const auto Roll = [&Random](FCents Most) { return static_cast<FCents>(CraftSim::NextUnit(Random) * static_cast<float>(Most)); };
	FCents Jar = 0;
	FBricks Banded;
	int BricksMade = 0;
	int BricksOpened = 0;
	bool bAddsUp = true;
	bool bBandsWhatItCan = true;
	bool bOpensNoMoreThanItNeeds = true;
	for (int Step = 0; Step < 50000; ++Step)
	{
		const FCents LooseBefore = LooseCash(Jar, Banded);
		switch (Step % 3)
		{
		case 0:
			Jar += Roll(9000);
			break;
		case 1:
		{
			const bool bMade = Band(Banded, Data, Jar, Work(CraftSim::NextUnit(Random))) == EResult::Done;
			bBandsWhatItCan = bBandsWhatItCan && bMade == (LooseBefore >= Data.BrickCash);
			BricksMade += bMade ? 1 : 0;
			break;
		}
		default:
		{
			const FCents Spent = std::min(Jar, Roll(16000));
			const FBricks Before = Banded;
			Jar -= Spent;
			const int Opened = OpenToPay(Banded, Jar);
			BricksOpened += Opened;
			// Without the last brick it opened, there wasn't enough loose cash to pay.
			bOpensNoMoreThanItNeeds = bOpensNoMoreThanItNeeds && Banded.size() + static_cast<std::size_t>(Opened) == Before.size()
				&& (Opened <= 0 || BandedCash(Banded) + Before[Banded.size()].Cash > Jar);
			break;
		}
		}
		bAddsUp = bAddsUp && LooseCash(Jar, Banded) + BandedCash(Banded) == Jar && LooseCash(Jar, Banded) >= 0;
	}
	EXPECT_TRUE(bAddsUp, "to the cent, every time");
	EXPECT_TRUE(bBandsWhatItCan, "a brick is made exactly when there's $100 loose");
	EXPECT_TRUE(bOpensNoMoreThanItNeeds, "and none is opened that didn't have to be");
	EXPECT_TRUE(BricksMade > 1000 && BricksOpened > 1000 && BricksOpened <= BricksMade, "with plenty of both");
}

// ---------------------------------------------------------------------------
// The recipe

SIM_TEST("the recipe takes a hundred loose dollars and one rubber band at the table, and goes nowhere without them")
{
	const SimTest::FCraftRecipeRow& Row = Crafting().Recipes.at("Band_Cash");
	EXPECT_TRUE(Row.Version == 3 && Row.Station == "Table" && Row.Inputs[0] == "LooseCash" && Row.Inputs[1] == "RubberBand", "what it needs");
	EXPECT_TRUE(static_cast<double>(CraftSim::InputNeeded(Row.Recipe, 0, 0.f)) * 100.0 == static_cast<double>(Version3().BrickCash),
		"a brick holds the cash the recipe asks for");
	const SimTest::FLearningData Learning = SimTest::LoadLearningData(DataFolder());
	// A new player, who hasn't been taught anything.
	const auto Knows = [&Learning](int Version) { return CraftSim::Knows({}, Learning.In(Version), "Band_Cash"); };
	EXPECT_TRUE(Knows(3) && !Knows(2), "everybody knows how from version 3, and nobody before it");
	const auto Check = [&Row, &Knows](FCents Loose, int Bands, bool bAtTable)
	{
		CraftSim::FCraftContext Context;
		Context.bKnowsRecipe = Knows(3);
		Context.bAtStation = bAtTable;
		Context.bHasTool = true; // it needs none
		Context.InputsOnHand[0] = static_cast<float>(static_cast<double>(Loose) / 100.0);
		Context.InputsOnHand[1] = static_cast<float>(Bands);
		return CraftSim::CheckCanCraft(Row.Recipe, Context);
	};
	EXPECT_TRUE(Check(Dollars(100), 1, true) == CraftSim::ECraftCheck::Ok, "$100 and a band");
	EXPECT_TRUE(Check(Dollars(100) - 1, 1, true) == CraftSim::ECraftCheck::MissingInput, "a cent short");
	EXPECT_TRUE(Check(LooseCash(Dollars(350), Bricks(3)), 1, true) == CraftSim::ECraftCheck::MissingInput, "$350, but $300 of it is in bricks");
	EXPECT_TRUE(Check(Dollars(100), 0, true) == CraftSim::ECraftCheck::MissingInput, "no rubber band");
	EXPECT_TRUE(Check(Dollars(100), 1, false) == CraftSim::ECraftCheck::NotAtStation, "nowhere to stack it");
	const std::string Bag = SimTest::FCraftData::Text(Crafting().Items, "RubberBand", "BoughtAs");
	EXPECT_GT(SimTest::FCraftData::Number(Crafting().Equipment, Bag, "Uses"), 1.f, "a bag of bands holds more than one");
}

SIM_TEST("care makes a neat brick and a rush makes a messy one, but there's always a brick")
{
	const CraftSim::FCraftResult Careful = Hands(0.95f);
	const CraftSim::FCraftResult Rushed = Hands(0.6f);
	const CraftSim::FCraftResult Careless = Hands(0.f);
	EXPECT_NEAR(Careful.Finish, 1.f, 1e-5, "close to square is perfect");
	EXPECT_LT(Rushed.Finish, Careful.Finish - 0.2f, "a rush shows");
	EXPECT_LT(Careless.Finish, Rushed.Finish, "and not trying shows more");
	for (const CraftSim::FCraftResult* Result : { &Careful, &Rushed, &Careless })
	{
		FBricks Banded;
		EXPECT_TRUE(!Result->bRuined && Band(Banded, Version3(), Version3().BrickCash, *Result) == EResult::Done, "it's a brick all the same");
		EXPECT_LT(CountMinutes(Version3().BrickCash, Banded, Version3()), CountMinutes(Version3().BrickCash, {}, Version3()),
			"and even the messiest is quicker to count than loose cash");
	}
}

SIM_TEST("banding is for cash you keep: it saves over a third of the counting, and the time it takes comes back within a week of counting it every night")
{
	const FData& Data = Version3();
	const float Loose = CountMinutes(Data.BrickCash, {}, Data);
	const float Banding = CraftSim::WorkMinutesAt(Crafting().Recipe("Band_Cash"), Crafting().RulesFor("Demo", "Demo"), 0);
	const auto Counted = [&Data](float Square) { return CountMinutes(Data.BrickCash, { { Data.BrickCash, Hands(Square).Finish } }, Data); };
	const float NeatCounts = Banding / (Loose - Counted(1.f));
	const float RushedCounts = Banding / (Loose - Counted(0.6f));
	EXPECT_LT(Counted(0.6f), Loose * 2.f / 3.f, "docs/mechanics/08: a shortcut saves at least a third of its chore, even done in a rush");
	EXPECT_GT(NeatCounts, 1.f, "cash that's counted once and then spent is better left loose");
	EXPECT_LT(NeatCounts, 7.f, "cash that's counted every night for a week is better banded");
	EXPECT_GT(RushedCounts, NeatCounts, "and care is worth something");
	std::printf("    counting $300 takes %.1f in-game minutes loose and %.1f in neat bricks; banding it takes %.0f, back after %.1f counts (%.1f if rushed)\n",
		static_cast<double>(CountMinutes(Dollars(300), {}, Data)), static_cast<double>(CountMinutes(Dollars(300), Bricks(3), Data)),
		static_cast<double>(3.f * Banding), static_cast<double>(NeatCounts), static_cast<double>(RushedCounts));
}

// ---------------------------------------------------------------------------
// Under the floor

namespace
{
	// The stash as this demo version has it, bricks included.
	StashSim::FData StashIn(int Version)
	{
		return SimTest::LoadStashData(DataFolder(), "FullDemo", Version).Data;
	}

	// A made-up stash with round numbers: 2 liters, 2 liters per $1,000 loose and 1 in neat bricks.
	StashSim::FData RoundStash()
	{
		StashSim::FData Data;
		Data.bEnabled = true;
		Data.Rules = { 1.f, 2.f };
		Data.Spot = { 2.f, 30.f, 70.f };
		Data.Bricks = RoundNumbers();
		return Data;
	}

	StashSim::FStash Built(const StashSim::FData& Data)
	{
		StashSim::FStash Stash;
		EXPECT_TRUE(StashSim::Build(Stash, Data, Work(1.f), 0) == StashSim::EResult::Done, "the stash gets built");
		return Stash;
	}

	// How many lots of $100 fit under the floor in bricks this neat.
	int BricksThatFit(const StashSim::FData& Data, float Finish)
	{
		StashSim::FStash Stash = Built(Data);
		FCents Jar = Dollars(1000000);
		FBricks InTheJar = Bricks(10000, Finish);
		int Count = 0;
		while (Count < 10000 && StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done)
		{
			++Count;
		}
		return Count;
	}

	// And how many loose.
	int LooseHundredsThatFit(const StashSim::FData& Data)
	{
		StashSim::FStash Stash = Built(Data);
		FCents Jar = Dollars(1000000);
		int Count = 0;
		while (Count < 10000 && StashSim::PutCash(Stash, Data, Jar, Dollars(100)) == StashSim::EResult::Done)
		{
			++Count;
		}
		return Count;
	}
}

SIM_TEST("the check on the stash's numbers catches a brick that takes no less room than loose cash")
{
	const auto Problems = [](const StashSim::FData& Data) { return StashSim::ValidateData(Data, [](const char*, const char*) {}); };
	StashSim::FData Data = RoundStash();
	EXPECT_TRUE(Problems(Data) == 0 && Problems(StashIn(3)) == 0, "the round numbers and the real ones are fine");
	Data.Bricks.Rules.BrickLitersPer1000USD = 2.f;
	EXPECT_TRUE(Problems(Data) == 1, "banding that saves no room");
}

SIM_TEST("banding makes room under the floor: twice the cash fits in neat bricks, and something in between in messy ones")
{
	EXPECT_TRUE(LooseHundredsThatFit(RoundStash()) == 10 && BricksThatFit(RoundStash(), 1.f) == 20, "$1,000 loose, or $2,000 in neat bricks");
	EXPECT_TRUE(BricksThatFit(RoundStash(), 0.f) == 10, "bricks as messy as can be take what loose cash takes");

	const StashSim::FData Data = StashIn(3);
	const int Loose = LooseHundredsThatFit(Data);
	const int Neat = BricksThatFit(Data, Hands(1.f).Finish);
	const int Rushed = BricksThatFit(Data, Hands(0.6f).Finish);
	EXPECT_GE(static_cast<float>(Neat), 1.5f * static_cast<float>(Loose), "with the real numbers, neat bricks make a lot of room");
	EXPECT_TRUE(Rushed > Loose && Rushed < Neat, "rushed ones make some");
	std::printf("    the floorboard stash holds $%d00 loose, $%d00 in rushed bricks or $%d00 in neat ones\n", Loose, Rushed, Neat);
}

SIM_TEST("a brick goes under the floor in one piece and comes out as neat as it was, and not a cent is made or lost")
{
	const StashSim::FData Data = StashIn(3);
	StashSim::FStash Stash = Built(Data);
	FCents Jar = Dollars(250);
	FBricks InTheJar = { { Dollars(100), 0.4f }, { Dollars(100), 0.9f } };
	EXPECT_TRUE(StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done, "the top one goes in");
	EXPECT_TRUE(Jar == Dollars(150) && InTheJar.size() == 1 && TopFinish(InTheJar) == 0.4f, "and left the jar");
	EXPECT_TRUE(Stash.Cash == Dollars(100) && Stash.Bricks.size() == 1 && TopFinish(Stash.Bricks) == 0.9f, "it's under the floor, as neat as it was");
	EXPECT_TRUE(LooseCash(Jar, InTheJar) == Dollars(50), "the $50 that was loose still is");
	EXPECT_TRUE(StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done, "and out again");
	EXPECT_TRUE(Jar == Dollars(250) && InTheJar.size() == 2 && TopFinish(InTheJar) == 0.9f && Stash.Cash == 0 && Stash.Bricks.empty(), "everything is back where it was");
	EXPECT_TRUE(StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::NoBrick, "there's nothing more to take");
	InTheJar.clear();
	EXPECT_TRUE(StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::NoBrick && Jar == Dollars(250) && Stash.Cash == 0, "and a jar of loose cash has no brick to give");
}

SIM_TEST("cash comes out of the stash loose or as a whole brick, never half of one")
{
	const StashSim::FData Data = StashIn(3);
	StashSim::FStash Stash = Built(Data);
	FCents Jar = Dollars(180);
	FBricks InTheJar = Bricks(1);
	StashSim::PutBrick(Stash, Data, Jar, InTheJar);
	EXPECT_TRUE(StashSim::PutCash(Stash, Data, Jar, Dollars(60)) == StashSim::EResult::Done && Stash.Cash == Dollars(160), "a brick and $60 loose go in");
	EXPECT_TRUE(StashSim::TakeCash(Stash, Data, Jar, Dollars(61)) == StashSim::EResult::NotEnough && Stash.Cash == Dollars(160) && Jar == Dollars(20),
		"there isn't $61 loose, and nobody opens a brick with an arm in the floor");
	EXPECT_TRUE(StashSim::TakeCash(Stash, Data, Jar, Dollars(60)) == StashSim::EResult::Done && Stash.Cash == Dollars(100) && Stash.Bricks.size() == 1, "$60 there is");
	EXPECT_TRUE(StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done && Stash.Cash == 0 && Jar == Dollars(180), "then the brick");
}

SIM_TEST("a full stash turns a brick away, and it stays in the jar")
{
	const StashSim::FData Data = RoundStash(); // 2 liters: 20 neat bricks
	StashSim::FStash Stash = Built(Data);
	FCents Jar = Dollars(2100);
	FBricks InTheJar = Bricks(21);
	for (int Brick = 1; Brick <= 20; ++Brick)
	{
		EXPECT_TRUE(StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done, "brick " + std::to_string(Brick) + " of twenty fits");
	}
	EXPECT_NEAR(StashSim::UsedLiters(Stash, Data), 2.f, 1e-5, "that's all of it");
	EXPECT_TRUE(StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Full, "one more doesn't");
	EXPECT_TRUE(Jar == Dollars(100) && InTheJar.size() == 1 && Stash.Cash == Dollars(2000) && Stash.Bricks.size() == 20, "and it's still in the jar");
}

SIM_TEST("a brick the jar has already spent can't go under the floor")
{
	const StashSim::FData Data = StashIn(3);
	StashSim::FStash Stash = Built(Data);
	FCents Jar = Dollars(250) - Dollars(160); // the rent came out, and nobody has opened a brick for it yet
	FBricks InTheJar = Bricks(2);
	EXPECT_TRUE(StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::NoBrick, "both had to be opened to pay");
	EXPECT_TRUE(Jar == Dollars(90) && InTheJar.empty() && Stash.Cash == 0, "so the $90 left is loose, and it's still in the jar");
}

SIM_TEST("a brick the jar has already spent doesn't come back with one from under the floor")
{
	const StashSim::FData Data = StashIn(3);
	StashSim::FStash Stash = Built(Data);
	FCents Jar = Dollars(200);
	FBricks InTheJar = { { Dollars(100), 0.4f }, { Dollars(100), 0.9f } };
	StashSim::PutBrick(Stash, Data, Jar, InTheJar);
	Jar -= Dollars(70); // the messy one had to be opened for this, and nobody has said so yet
	EXPECT_TRUE(StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done && Jar == Dollars(130), "the neat one comes up");
	EXPECT_TRUE(InTheJar.size() == 1 && TopFinish(InTheJar) == 0.9f, "it's the only brick in the jar");
	EXPECT_TRUE(LooseCash(Jar, InTheJar) == Dollars(30) && OpenToPay(InTheJar, Jar) == 0, "next to the $30 left of the other, and nothing more has to be opened");
}

SIM_TEST("whatever goes under the floor and comes back, the cash adds up and the stash never holds more than it has room for")
{
	const StashSim::FData Data = RoundStash();
	StashSim::FStash Stash = Built(Data);
	CraftSim::FRandom Random = CraftSim::SeededRandom(116);
	const auto Roll = [&Random](int Sides) { return static_cast<int>(CraftSim::NextUnit(Random) * static_cast<float>(Sides)); };
	const FCents Total = Dollars(5000);
	FCents Jar = Total;
	FBricks InTheJar;
	int Refused = 0;
	int Moved = 0;
	bool bAddsUp = true;
	bool bFits = true;
	for (int Step = 0; Step < 50000; ++Step)
	{
		StashSim::EResult Result = StashSim::EResult::Nothing;
		switch (Roll(5))
		{
		case 0:
			Band(InTheJar, Data.Bricks, Jar, Work(CraftSim::NextUnit(Random)));
			break;
		case 1:
			Result = StashSim::PutBrick(Stash, Data, Jar, InTheJar);
			break;
		case 2:
			Result = StashSim::TakeBrick(Stash, Data, Jar, InTheJar);
			break;
		case 3:
			Result = StashSim::PutCash(Stash, Data, Jar, Roll(30000));
			OpenToPay(InTheJar, Jar); // cash left the jar, like any other payment
			break;
		default:
			Result = StashSim::TakeCash(Stash, Data, Jar, Roll(30000));
			break;
		}
		Moved += Result == StashSim::EResult::Done ? 1 : 0;
		Refused += Result == StashSim::EResult::Full ? 1 : 0;
		bAddsUp = bAddsUp && Jar + Stash.Cash == Total && Jar >= 0 && BandedCash(InTheJar) <= Jar && BandedCash(Stash.Bricks) <= Stash.Cash;
		bFits = bFits && StashSim::UsedLiters(Stash, Data) <= Data.Spot.SizeLiters + 1e-4f;
	}
	EXPECT_TRUE(bAddsUp, "every cent is in the jar or under the floor, and no brick holds cash that isn't there");
	EXPECT_TRUE(bFits, "and it all fits");
	EXPECT_TRUE(Moved > 1000 && Refused > 100, "after plenty of moves and plenty of refusals");
}

SIM_TEST("a search that finds the stash takes the bricks with the rest, and one that misses it leaves them all")
{
	const StashSim::FData Data = StashIn(3);
	int Finds = 0;
	int Misses = 0;
	for (std::uint32_t Seed = 1; Seed <= 200; ++Seed)
	{
		StashSim::FStash Stash = Built(Data);
		FCents Jar = Dollars(350);
		FBricks InTheJar = Bricks(3);
		StashSim::PutBrick(Stash, Data, Jar, InTheJar);
		StashSim::PutBrick(Stash, Data, Jar, InTheJar);
		StashSim::PutCash(Stash, Data, Jar, Dollars(50));
		CraftSim::FRandom Random = CraftSim::SeededRandom(Seed);
		const StashSim::FFound Found = StashSim::Search(Stash, Data, 30 * 24 * 60, Random);
		if (Found.bFound)
		{
			++Finds;
			EXPECT_TRUE(Found.Cash == Dollars(250) && Stash.Cash == 0 && Stash.Bricks.empty(), "all $250 is gone, bricks and all");
			EXPECT_TRUE(StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::NoBrick && Jar == Dollars(100), "and there's no brick left to reach for");
		}
		else
		{
			++Misses;
			EXPECT_TRUE(Found.Cash == 0 && Stash.Cash == Dollars(250) && Stash.Bricks.size() == 2, "it's all still there");
		}
	}
	EXPECT_TRUE(Finds > 0 && Misses > 0, "both happen");
}

SIM_TEST("no bricks go under the floor before version 3, without a stash, or before it's built")
{
	const auto RefusesBoth = [](const StashSim::FData& Data, bool bBuilt, StashSim::EResult Why, const std::string& What)
	{
		StashSim::FStash Stash;
		Stash.bBuilt = bBuilt;
		Stash.Cash = Dollars(100);
		Stash.Bricks = Bricks(1);
		FCents Jar = Dollars(100);
		FBricks InTheJar = Bricks(1);
		EXPECT_TRUE(StashSim::PutBrick(Stash, Data, Jar, InTheJar) == Why && StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == Why, What);
		EXPECT_TRUE(Jar == Dollars(100) && InTheJar.size() == 1 && Stash.Cash == Dollars(100) && Stash.Bricks.size() == 1, What + ": nothing moved");
	};
	RefusesBoth(StashIn(1), true, StashSim::EResult::Off, "version 1 has no stash");
	RefusesBoth(StashIn(2), true, StashSim::EResult::Off, "version 2 has a stash and no bricks");
	RefusesBoth(StashIn(3), false, StashSim::EResult::NotBuilt, "version 3 has both, once the stash is built");
}

// ---------------------------------------------------------------------------
// Earlier versions, and the rest of the game

namespace
{
	// Two weeks of selling to everyone who texts. Every night the cash above $180 goes under the
	// floor, and every morning it comes back. A player who bands also puts what they can in bricks
	// first, moves those, counts it all, and opens bricks whenever money has left the jar.
	struct FTwoWeeks
	{
		std::string Money; // every event, and all the cash there is after every hour
		std::string Piles; // the cash in the jar and under the floor after every hour, and the room it takes
		int Sales = 0;
		int RentsPaid = 0;
		FCents MostUnderTheFloor = 0;
		int BricksMade = 0;
		int BricksOpened = 0;
		float MinutesBanding = 0.f;
		float MinutesCounting = 0.f;
		float MinutesCountingLoose = 0.f; // what the same nights take with no bricks
		bool bAddsUp = true;
	};

	FTwoWeeks PlayTwoWeeks(const EconomySim::FSetup& Selling, const StashSim::FData& Data, bool bBands)
	{
		namespace Econ = EconomySim;
		const FCents StaysInTheJar = Dollars(180); // the rent, and change
		FTwoWeeks Out;
		Econ::FEvents Texts;
		Econ::FEconomy Economy = Econ::NewEconomy(Selling, Selling.Rules.WakeUpHour * Econ::MinutesPerHour, 20, Texts);
		StashSim::FStash Stash;
		StashSim::Build(Stash, Data, Work(1.f), Economy.Minute);
		FBricks InTheJar;
		const Econ::FMinute End = Econ::StartOfDay(15) + Selling.Rules.WakeUpHour * Econ::MinutesPerHour;
		while (Economy.Minute < End)
		{
			Econ::FEvents Events;
			Econ::AdvanceTo(Economy, Selling, Economy.Minute + Econ::MinutesPerHour, Events);
			for (std::size_t Index = 0; Index < Events.size(); ++Index)
			{
				const Econ::FEvent Event = Events[Index];
				// The end of a day comes with what's in the jar, so it belongs with the piles.
				(Event.Type == Econ::EEventType::DayEnded ? Out.Piles : Out.Money) += std::to_string(static_cast<int>(Event.Type)) + "@"
					+ std::to_string(Event.Minute) + "=" + std::to_string(Event.Amount) + ";";
				Out.Sales += Event.Type == Econ::EEventType::SaleCompleted ? 1 : 0;
				Out.RentsPaid += Event.Type == Econ::EEventType::BillPaid ? 1 : 0;
				Econ::FEvents More;
				if (Event.Type == Econ::EEventType::OrderTexted)
				{
					Econ::AnswerOrder(Economy, Selling, Event.OrderId, true, More);
				}
				else if (Event.Type == Econ::EEventType::VisitorArrived)
				{
					if (const Econ::FOrder* Order = Econ::FindOrder(Economy, Event.OrderId))
					{
						Econ::FBag Bag;
						Bag.Grams = Selling.PackageSizes[static_cast<std::size_t>(Order->Package)].Grams;
						if (Econ::OfferBag(Economy, Selling, Event.OrderId, Bag, More) == Econ::EOfferResult::Haggling)
						{
							Econ::AnswerHaggle(Economy, Selling, Event.OrderId, Econ::EHaggleAnswer::MeetInMiddle, More);
						}
					}
				}
				Events.insert(Events.end(), More.begin(), More.end());
			}

			FCents& Jar = Economy.Cash;
			const int Hour = Econ::HourOf(Economy.Minute);
			if (bBands)
			{
				Out.BricksOpened += OpenToPay(InTheJar, Jar);
			}
			if (Hour == 9) // everything comes back up
			{
				while (bBands && StashSim::TakeBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done)
				{
				}
				StashSim::TakeCash(Stash, Data, Jar, Stash.Cash);
			}
			if (Hour == 23)
			{
				if (bBands)
				{
					const CraftSim::FCraftResult Neat = Hands(0.95f);
					while (Band(InTheJar, Data.Bricks, Jar, Neat) == EResult::Done)
					{
						++Out.BricksMade;
						Out.MinutesBanding += Neat.WorkMinutes;
					}
					Out.MinutesCounting += CountMinutes(Jar, InTheJar, Data.Bricks);
					Out.MinutesCountingLoose += CountMinutes(Jar, {}, Data.Bricks);
					while (Jar >= StaysInTheJar + Data.Bricks.BrickCash && StashSim::PutBrick(Stash, Data, Jar, InTheJar) == StashSim::EResult::Done)
					{
					}
				}
				StashSim::PutCash(Stash, Data, Jar, std::min(Jar - StaysInTheJar, LooseCash(Jar, InTheJar)));
			}
			Out.MostUnderTheFloor = std::max(Out.MostUnderTheFloor, Stash.Cash);
			Out.bAddsUp = Out.bAddsUp && LooseCash(Jar, InTheJar) + BandedCash(InTheJar) == Jar
				&& LooseCash(Stash.Cash, Stash.Bricks) + BandedCash(Stash.Bricks) == Stash.Cash;
			Out.Money += "cash " + std::to_string(Jar + Stash.Cash) + "\n";
			Out.Piles += "jar " + std::to_string(Jar) + ", floor " + std::to_string(Stash.Cash) + " in " + std::to_string(StashSim::UsedLiters(Stash, Data)) + " l\n";
		}
		return Out;
	}
}

SIM_TEST("two weeks of demo versions 1 and 2, with and without the bricks wired in, are the same to the minute and the cent")
{
	for (int Version = 1; Version <= 3; ++Version)
	{
		const std::string Name = "version " + std::to_string(Version);
		const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(DataFolder(), "VersionOne", Version);
		EXPECT_TRUE(Selling.Problems.empty(), Selling.Problems.empty() ? "" : Selling.Problems.front());
		const FTwoWeeks Plain = PlayTwoWeeks(Selling.Setup, StashIn(Version), false);
		const FTwoWeeks Wired = PlayTwoWeeks(Selling.Setup, StashIn(Version), true);
		EXPECT_TRUE(Plain.Sales >= 10 && Plain.RentsPaid == 2, Name + ": two weeks of sales, and rent twice");
		EXPECT_TRUE((Plain.MostUnderTheFloor > 0) == (Version >= 2), Name + (Version >= 2 ? " has cash under the floor" : " has no stash to put it in"));
		EXPECT_TRUE(Wired.Money == Plain.Money, Name + ": the same texts, sales and rent, and the same cash after every hour");
		EXPECT_TRUE(Wired.bAddsUp && Plain.bAddsUp, Name + ": and what's loose and what's banded are always the whole pile");
		if (Version < 3)
		{
			EXPECT_TRUE(Wired.Piles == Plain.Piles, Name + ": it's in the same places, and takes the same room");
			EXPECT_TRUE(Wired.BricksMade == 0 && Wired.BricksOpened == 0 && Wired.MinutesCounting == 0.f, Name + " has no bricks, and counting takes no time");
		}
		else
		{
			// The comparison can fail: in version 3 the same player has bricks, under the floor too.
			EXPECT_TRUE(Wired.Piles != Plain.Piles, Name + ": the same money, in other places and less room");
			EXPECT_TRUE(Wired.BricksOpened > 0 && Wired.BricksOpened < Wired.BricksMade, "the rent is paid out of a banded jar like any other");
			EXPECT_LT(Wired.MinutesBanding + Wired.MinutesCounting, Wired.MinutesCountingLoose, "and banding the cash every night saves more time than it takes");
			std::printf("    counting it every night for two weeks takes %.0f in-game minutes loose, or %.0f banded and %.0f to band it: %d bricks made, %d opened again for the rent\n",
				static_cast<double>(Wired.MinutesCountingLoose), static_cast<double>(Wired.MinutesCounting), static_cast<double>(Wired.MinutesBanding),
				Wired.BricksMade, Wired.BricksOpened);
		}
	}
}

// ---------------------------------------------------------------------------
// Broken numbers

SIM_TEST("broken numbers can't make cash, room or time out of nothing")
{
	const float NaN = std::numeric_limits<float>::quiet_NaN();
	const float Infinity = std::numeric_limits<float>::infinity();
	for (const float Bad : { NaN, Infinity, -Infinity, -1.f, 0.f, 1e30f })
	{
		const std::string What = "with " + SimTest::Num(static_cast<double>(Bad));
		FData Broken = RoundNumbers();
		Broken.Rules = { Bad, Bad, Bad };
		const float Minutes = CountMinutes(Dollars(600), Bricks(3, 0.5f), Broken);
		EXPECT_TRUE(std::isfinite(Minutes) && Minutes >= 0.f, What + " in the table, counting still takes a real number of minutes");
		const double Liters = BrickLiters({ Dollars(100), 0.5f }, Broken, Bad);
		EXPECT_TRUE(std::isfinite(Liters) && Liters >= 0.0, What + " a brick still takes a real amount of room");

		const float Odd = CountMinutes(Dollars(100), Bricks(1, Bad), RoundNumbers());
		EXPECT_TRUE(Odd >= 0.1f - 1e-6f && Odd <= 1.f + 1e-6f, What + " as a brick's finish, it counts between a glance and loose cash");
		const double Room = BrickLiters({ Dollars(100), Bad }, RoundNumbers(), 2.f);
		EXPECT_TRUE(Room >= 0.1 - 1e-9 && Room <= 0.2 + 1e-9, What + " as a brick's finish, it's no smaller than a neat one and no bigger than loose cash");
	}
	for (const FCents Cash : { FCents{ 0 }, FCents{ -1 }, Dollars(-100) })
	{
		FData Empty = RoundNumbers();
		Empty.BrickCash = Cash;
		FBricks Banded;
		EXPECT_TRUE(Band(Banded, Empty, Dollars(500), Work(1.f)) != EResult::Done && Banded.empty(), "a recipe that takes no cash makes no bricks");
	}
	FBricks Banded = Bricks(2);
	EXPECT_TRUE(LooseCash(-1, {}) == 0 && CountMinutes(-1, {}, RoundNumbers()) == 0.f, "a pile below nothing is an empty one");
	EXPECT_TRUE(OpenToPay(Banded, std::numeric_limits<FCents>::min()) == 2 && Banded.empty(), "with no bricks in it");
	EXPECT_TRUE(LooseCash(std::numeric_limits<FCents>::max(), {}) == std::numeric_limits<FCents>::max(), "and all the money there could be is still counted");
}
