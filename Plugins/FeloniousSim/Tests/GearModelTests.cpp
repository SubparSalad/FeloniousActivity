// Gear that wears out, quits and gets fixed at home with parts from the pawn shop. Demo
// version 5, and the trim scissors from version 4. Run with: bash Tools/test-sim.sh
//
// Most checks read their numbers from the data tables, so retuning a number only fails a
// test when it breaks a promise of the design: a repair is cheaper than new, and it
// fails sooner.

#include "CraftData.h"
#include "GearData.h"
#include "HeatData.h"
#include "PlantData.h"
#include "RecipeLearningData.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Gear/GearModel.h"
#include "Heat/HeatModel.h"
#include "Progression/SkillHooks.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <type_traits>
#include <vector>

using namespace GearSim;

static_assert(std::is_trivially_copyable_v<FGear>, "FGear must stay plain data so saves can copy it");

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const SimTest::FGearData& Gears()
	{
		static const SimTest::FGearData Loaded = SimTest::LoadGearData(DataFolder());
		return Loaded;
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(DataFolder());
		return Loaded;
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded;
	}

	float Shop(const std::string& Row, const std::string& Column)
	{
		return SimTest::FCraftData::Number(Crafts().Equipment, Row, Column);
	}

	constexpr int FirstVersion = 5;    // the demo version gear starts to wear in
	constexpr int ScissorsVersion = 4; // the trim scissors get sticky one version sooner

	// A fan with round numbers: ten days, no luck, half its air at the end, signs in its last fifth.
	FWear TestFan()
	{
		FWear Wear;
		Wear.Fails = EFails::Stops;
		Wear.Life = 10.f;
		Wear.WornShare = 0.5f;
		Wear.SignsFrom = 0.2f;
		Wear.RepairsTo = 0.5f;
		return Wear;
	}

	FWear TestTimer()
	{
		FWear Wear = TestFan();
		Wear.Fails = EFails::Sticks;
		Wear.WornShare = 1.f;
		return Wear;
	}

	FWear TestScissors()
	{
		FWear Wear;
		Wear.WearsBy = EWearsBy::Uses;
		Wear.Life = 10.f;
		Wear.WornShare = 0.5f;
		Wear.RepairsTo = 1.f;
		return Wear;
	}

	// Hours of running until it quits, one at a time; 0 if it never does within a year.
	int HoursUntilFailure(FGear Gear, const FWear& Wear)
	{
		for (int Hour = 1; Hour <= 24 * 365; ++Hour)
		{
			if ((Run(Gear, Wear, 1.f) & Event::Failed) != 0)
			{
				return Hour;
			}
		}
		return 0;
	}

	CraftSim::FCraftResult Work(float Finish)
	{
		CraftSim::FCraftResult Result;
		Result.Finish = Finish;
		return Result;
	}

	// Every recipe that repairs a piece of gear that can fail: recipe row, and the gear.
	std::vector<std::pair<std::string, std::string>> Repairs()
	{
		std::vector<std::pair<std::string, std::string>> Out;
		for (const std::string& Name : Crafts().RecipeOrder)
		{
			const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Name);
			if (Row.Family == "Repair" && Gears().In(Row.Output, 6).Fails != EFails::None)
			{
				Out.push_back({ Name, Row.Output });
			}
		}
		return Out;
	}

	bool Same(const FGear& A, const FGear& B)
	{
		return A.Condition == B.Condition && A.LifeScale == B.LifeScale && A.bStuckOn == B.bStuckOn;
	}
}

// ---------------------------------------------------------------------------
// The data

SIM_TEST("gear: the wear table loads, and every row is gear the shop sells, no earlier than the shop does")
{
	for (const std::string& Problem : Gears().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(!Gears().Wear.empty(), "something wears out");
	for (const auto& [Name, Wear] : Gears().Wear)
	{
		EXPECT_TRUE(Crafts().Equipment.count(Name) == 1, Name + " is a row of DT_Equipment");
		EXPECT_GE(static_cast<float>(Wear.Version), Shop(Name, "Version"), Name + " doesn't wear before it exists");
	}
}

SIM_TEST("gear: a wear row that would break the design's promises is reported")
{
	int Problems = 0;
	const auto Count = [&Problems](const char*, const char*) { ++Problems; };
	EXPECT_TRUE(ValidateWear(TestFan(), Count) == 0, "a sound row passes");
	FWear Tireless = TestFan();
	Tireless.LifeVariation = 0.4f;
	EXPECT_TRUE(ValidateWear(Tireless, Count) == 1, "a lucky repair may not outlast an unlucky new fan");
	FWear Sudden = TestFan();
	Sudden.SignsFrom = 0.f;
	EXPECT_TRUE(ValidateWear(Sudden, Count) == 1, "nothing quits without a sign");
	FWear Pointless = TestScissors();
	Pointless.WornShare = 1.f;
	EXPECT_TRUE(ValidateWear(Pointless, Count) == 1, "wear that changes nothing isn't wear");
	EXPECT_TRUE(ValidateWear(TestScissors(), Count) == 0, "a full clean is fine on gear that never quits");
}

// ---------------------------------------------------------------------------
// Wearing out

SIM_TEST("gear: a fan does a little less every day, shows signs before the end, then stops")
{
	const FWear Wear = TestFan();
	FGear Fan;
	EXPECT_NEAR(EffectShare(Fan, Wear), 1.0, 1e-6, "as new");
	EXPECT_TRUE(Run(Fan, Wear, 5.f * 24.f) == 0, "nothing to notice halfway");
	EXPECT_NEAR(Fan.Condition, 0.5, 1e-5, "half worn after half its life");
	EXPECT_NEAR(EffectShare(Fan, Wear), 0.75, 1e-5, "halfway to its worn share");
	EXPECT_TRUE(!ShowsSigns(Fan, Wear) && !CanRepair(Fan, Wear), "nothing to fix yet");
	EXPECT_TRUE(Run(Fan, Wear, 3.5f * 24.f) == Event::ShowsSigns, "the signs start");
	EXPECT_TRUE(ShowsSigns(Fan, Wear) && !HasFailed(Fan, Wear) && CanRepair(Fan, Wear), "it can be fixed before it quits");
	EXPECT_TRUE(Run(Fan, Wear, 24.f) == 0, "the signs start once");
	EXPECT_TRUE(Run(Fan, Wear, 24.f) == Event::Failed, "it quits");
	EXPECT_TRUE(HasFailed(Fan, Wear) && ShowsSigns(Fan, Wear), "and stays quit");
	EXPECT_TRUE(EffectShare(Fan, Wear) == 0.f, "a dead fan moves no air");
	EXPECT_TRUE(Run(Fan, Wear, 24.f) == 0 && Fan.Condition == 0.f, "it quits once");
}

SIM_TEST("gear: an hour at a time or a night at once, the wear is the same")
{
	FGear Hourly, Nightly;
	for (int Hour = 0; Hour < 7 * 24; ++Hour)
	{
		Run(Hourly, TestFan(), 1.f);
	}
	Run(Nightly, TestFan(), 7.f * 24.f);
	EXPECT_NEAR(Hourly.Condition, Nightly.Condition, 1e-4, "seven days are seven days");
}

SIM_TEST("gear: a timer follows its schedule until it sticks, and then leaves the lamp the way it was")
{
	const FWear Wear = TestTimer();
	for (const bool bLampWasOn : { true, false })
	{
		FGear Timer;
		EXPECT_TRUE(OutletOn(Timer, Wear, true) && !OutletOn(Timer, Wear, false), "a good timer follows its schedule");
		Run(Timer, Wear, 9.9f * 24.f, !bLampWasOn);
		EXPECT_TRUE(EffectShare(Timer, Wear) == 1.f, "a worn timer still switches on time");
		EXPECT_TRUE((Run(Timer, Wear, 24.f, bLampWasOn) & Event::Failed) != 0, "it sticks");
		EXPECT_TRUE(OutletOn(Timer, Wear, true) == bLampWasOn && OutletOn(Timer, Wear, false) == bLampWasOn, "whatever the schedule says");
		Run(Timer, Wear, 1.f, !bLampWasOn);
		EXPECT_TRUE(OutletOn(Timer, Wear, !bLampWasOn) == bLampWasOn, "and it doesn't change its mind");
		EXPECT_TRUE(Repair(Timer, Wear, Work(1.f)), "a repair takes");
		EXPECT_TRUE(OutletOn(Timer, Wear, true) && !OutletOn(Timer, Wear, false), "and it switches again");
	}
}

SIM_TEST("gear: tools wear by use and not by the hour, and one that never quits only gets worse")
{
	const FWear Wear = TestScissors();
	FGear Scissors;
	Run(Scissors, Wear, 1000.f);
	EXPECT_TRUE(Scissors.Condition == 1.f, "lying in a drawer costs nothing");
	Use(Scissors, Wear, 5);
	EXPECT_NEAR(EffectShare(Scissors, Wear), 0.75, 1e-5, "five uses of ten");
	EXPECT_TRUE((Use(Scissors, Wear, 50) & Event::Failed) == 0 && !HasFailed(Scissors, Wear), "it never quits");
	EXPECT_NEAR(EffectShare(Scissors, Wear), 0.5, 1e-6, "it stops at its worst");
	EXPECT_TRUE(Repair(Scissors, Wear, Work(1.f)) && Scissors.Condition == 1.f, "a good clean makes it as new");
	FGear Fan;
	Use(Fan, TestFan(), 50);
	EXPECT_TRUE(Fan.Condition == 1.f, "a fan doesn't wear by use");
}

SIM_TEST("gear: each piece has its own luck, inside the row's variation, and the same seed buys the same fan")
{
	const FWear Wear = Gears().In("Fan_Clip", FirstVersion);
	CraftSim::FRandom Random = CraftSim::SeededRandom(7);
	CraftSim::FRandom Again = CraftSim::SeededRandom(7);
	float Shortest = 1e9f, Longest = 0.f, Sum = 0.f;
	constexpr int Bought = 2000;
	for (int Index = 0; Index < Bought; ++Index)
	{
		const FGear Fan = NewGear(Wear, Random);
		EXPECT_TRUE(Same(Fan, NewGear(Wear, Again)), "the same seed gives the same fan");
		const float Days = static_cast<float>(HoursUntilFailure(Fan, Wear)) / 24.f;
		Shortest = std::min(Shortest, Days);
		Longest = std::max(Longest, Days);
		Sum += Days;
	}
	EXPECT_NEAR(Sum / Bought, Wear.Life, 0.1, "an average fan lives the row's Life");
	EXPECT_GE(Shortest, Wear.Life * (1.f - Wear.LifeVariation) - 0.1f, "none dies too soon");
	EXPECT_LE(Longest, Wear.Life * (1.f + Wear.LifeVariation) + 0.1f, "none lasts too long");
	EXPECT_GT(Longest - Shortest, Wear.Life * Wear.LifeVariation * 1.8f, "and they do differ");
}

// ---------------------------------------------------------------------------
// Repairs

SIM_TEST("gear: a repair brings it back to RepairsTo times the finish, never worse than it was, and only when it needs one")
{
	const FWear Wear = TestFan();
	FGear Fan;
	Fan.LifeScale = 0.8f;
	const FGear Fresh = Fan;
	EXPECT_TRUE(!Repair(Fan, Wear, Work(1.f)) && Same(Fan, Fresh), "a good fan needs no fixing");
	Run(Fan, Wear, 1000.f);
	const FGear Dead = Fan;
	CraftSim::FCraftResult Botched = Work(0.f);
	Botched.bRuined = true;
	EXPECT_TRUE(!Repair(Fan, Wear, Botched) && Same(Fan, Dead), "a ruined job fixes nothing");
	EXPECT_TRUE(!Repair(Fan, Wear, Work(0.f)) && Same(Fan, Dead), "neither does a job with no finish at all");
	EXPECT_TRUE(Repair(Fan, Wear, Work(0.8f)), "a decent job does");
	EXPECT_NEAR(Fan.Condition, 0.4, 1e-6, "0.8 of half a life");
	EXPECT_TRUE(Fan.LifeScale == 0.8f, "a lemon stays a lemon");
	EXPECT_TRUE(EffectShare(Fan, Wear) > 0.f, "it turns again");
	Fan.Condition = 0.19f;
	EXPECT_TRUE(!Repair(Fan, Wear, Work(0.2f)) && Fan.Condition == 0.19f, "a poor job never makes it worse");
}

SIM_TEST("gear: a dead fan and a stuck timer can be repaired for less than new, whole boxes of parts included")
{
	const auto All = Repairs();
	for (const char* Wanted : { "Fan_Clip", "Timer_Outlet", "Exhaust_FilterKit" })
	{
		EXPECT_TRUE(std::any_of(All.begin(), All.end(), [&](const auto& Pair) { return Pair.second == Wanted; }), std::string(Wanted) + " has a repair");
	}
	for (const auto& [Name, Gear] : All)
	{
		const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Name);
		EXPECT_TRUE(Row.Inputs[0] == Gear && Row.Recipe.Input1Amount == 1.f, Name + " starts from the broken one");
		const std::string Box = SimTest::FCraftData::Text(Crafts().Items, Row.Inputs[1], "BoughtAs");
		EXPECT_TRUE(SimTest::FCraftData::Text(Crafts().Equipment, Box, "SoldBy") == "PawnShop", Name + " uses pawn-shop parts");
		EXPECT_GT(Shop(Box, "Uses"), 0.f, "a box has parts in it");
		const float Boxes = std::ceil(Row.Recipe.Input2Amount / Shop(Box, "Uses"));
		EXPECT_LT(Boxes * Shop(Box, "PriceUSD"), Shop(Gear, "PriceUSD"), Name + " costs less than a new one");
	}
}

SIM_TEST("gear: a home repair always fails sooner than new gear, whatever the luck of either")
{
	for (const auto& [Name, Gear] : Repairs())
	{
		const FWear Wear = Gears().In(Gear, FirstVersion);
		FGear Unlucky, Fixed;
		Unlucky.LifeScale = 1.f - Wear.LifeVariation;
		Fixed.LifeScale = 1.f + Wear.LifeVariation;
		Run(Fixed, Wear, 1e5f);
		EXPECT_TRUE(Repair(Fixed, Wear, Work(1.f)), Name + " works");
		const int New = HoursUntilFailure(Unlucky, Wear);
		const int Home = HoursUntilFailure(Fixed, Wear);
		EXPECT_TRUE(Home > 24, Name + " buys more than a day");
		EXPECT_LT(Home, New, Name + ": the luckiest perfect repair against the unluckiest new one");
	}
}

SIM_TEST("gear: a repair goes through the crafting model, and a better hand makes one that lasts longer")
{
	const CraftSim::FRules Rules = Crafts().RulesFor("Demo", "Demo");
	for (const auto& [Name, Gear] : Repairs())
	{
		const CraftSim::FRecipe& Recipe = Crafts().Recipe(Name);
		CraftSim::FCraftContext Bench;
		Bench.bKnowsRecipe = CraftSim::Knows({}, SimTest::LoadLearningData(DataFolder()).In(FirstVersion), Name.c_str());
		Bench.bAtStation = Bench.bHasTool = true;
		Bench.InputsOnHand[0] = 1.f;
		Bench.InputsOnHand[1] = Recipe.Input2Amount;
		EXPECT_TRUE(CraftSim::CheckCanCraft(Recipe, Bench) == CraftSim::ECraftCheck::Ok, Name + " can start");
		Bench.InputsOnHand[1] -= 1.f;
		EXPECT_TRUE(CraftSim::CheckCanCraft(Recipe, Bench) == CraftSim::ECraftCheck::MissingInput, Name + " needs every part");

		const FWear Wear = Gears().In(Gear, FirstVersion);
		// The same slightly clumsy hands at three skill levels, and hands that get everything wrong.
		float Values[CraftSim::MaxSteps], Wrong[CraftSim::MaxSteps] = {};
		for (int Step = 0; Step < Recipe.StepCount; ++Step)
		{
			Values[Step] = Recipe.Steps[Step].Target - 0.5f * (Recipe.Steps[Step].PerfectBand + Recipe.Steps[Step].Window);
		}
		float Last = 0.f;
		for (const int Level : { 0, 3, 6 })
		{
			CraftSim::FCrafter Crafter;
			Crafter.SkillXp[static_cast<int>(CraftSim::ESkill::Engineering)] = CraftSim::XpForLevel(Rules, Level);
			FGear Piece;
			Run(Piece, Wear, 1e5f);
			EXPECT_TRUE(Repair(Piece, Wear, CraftSim::Craft(Recipe, Rules, Crafter, Values, Recipe.StepCount, 0.f)), Name + " works");
			EXPECT_GT(Piece.Condition, Last, Name + " at Engineering " + std::to_string(Level));
			Last = Piece.Condition;
		}
		FGear Worst;
		Run(Worst, Wear, 1e5f);
		EXPECT_TRUE(Repair(Worst, Wear, CraftSim::Craft(Recipe, Rules, CraftSim::FCrafter{}, Wrong, Recipe.StepCount, 0.f)), Name + " done badly still runs");
		EXPECT_TRUE(ShowsSigns(Worst, Wear) && !HasFailed(Worst, Wear), "and shows it at once");
	}
}

SIM_TEST("gear: a repair is Engineering practice once, through the Gear.Repaired event and not the recipe as well")
{
	SkillSim::FContent Content;
	Content.DemoVersion = FirstVersion;
	const SkillSim::FData Skills = SimTest::LoadSkillData(DataFolder(), "Demo", Content).Data;
	const CraftSim::FRules Rules = Crafts().RulesFor("Demo", "Demo");
	for (const auto& [Name, Gear] : Repairs())
	{
		const CraftSim::FRecipe& Recipe = Crafts().Recipe(Name);
		EXPECT_TRUE(Recipe.Skill == CraftSim::ESkill::Engineering, Name + " is Engineering work");
		const float Values[] = { 1.f, 1.f };
		SkillSim::FSkills Player;
		SkillSim::FPractices Out;
		SkillSim::PracticeCraft(Player, Skills, Name.c_str(), CraftSim::Craft(Recipe, Rules, {}, Values, 2, 0.f), 600, Out);
		EXPECT_TRUE(Out.empty(), Name + " itself gives none");
		SkillSim::PracticeEvent(Player, Skills, SkillSim::GameEvent::GearRepaired, 600, Out);
		EXPECT_TRUE(Out.size() == 1 && Out[0].Skill == SkillSim::ESkill::Engineering, "the event does");
	}
}

// ---------------------------------------------------------------------------
// Sticky scissors (C9, demo version 4)

namespace
{
	constexpr const char* Scissors = "TrimKit";

	CraftSim::FRules DemoRules()
	{
		return Crafts().RulesFor("Demo", "Demo");
	}

	// One plant trimmed the way the game does it: the craft feels the scissors, then the plant leaves its resin.
	// Hands is the share of clean cuts.
	CraftSim::FCraftResult TrimPlant(FGear& Kit, const FWear& Wear, float Hands)
	{
		const CraftSim::FCraftResult Result =
			CraftSim::Craft(Crafts().Recipe("Trim_Hand"), DemoRules(), CraftSim::FCrafter{}, &Hands, 1, 0.f, EffectShare(Kit, Wear));
		Use(Kit, Wear);
		return Result;
	}

	// Cleaning is a craft of its own. Wiped is how much of the resin comes off.
	CraftSim::FCraftResult Clean(float Wiped)
	{
		return CraftSim::Craft(Crafts().Recipe("Clean_TrimKit"), DemoRules(), CraftSim::FCrafter{}, &Wiped, 1, 0.f);
	}

	// The report card of the same buds, trimmed to a finish.
	PlantSim::FQuality CardFor(float TrimFinish)
	{
		PlantSim::FBatch Batch;
		Batch.DryGrams = 20.f;
		Batch.PotencyPercent = 18.f;
		Batch.Care = 0.8f;
		Batch.TrimQuality = TrimFinish;
		return PlantSim::GradeBatch(Batch, Plants().RulesRow("Demo"));
	}
}

SIM_TEST("scissors: ten plants without a clean make the same hands trim worse and worse, and a good clean brings it all back")
{
	const FWear Wear = Gears().In(Scissors, ScissorsVersion);
	constexpr float Hands = 0.8f;
	FGear Kit;
	const float First = TrimPlant(Kit, Wear, Hands).Finish;
	EXPECT_TRUE(ShowsSigns(Kit, Wear), "one plant is enough to see it, because the demo only has a few");
	float Last = First;
	for (int Plant = 2; Plant <= 10; ++Plant)
	{
		const float Finish = TrimPlant(Kit, Wear, Hands).Finish;
		EXPECT_LE(Finish, Last, "plant " + std::to_string(Plant) + " comes out no better than the one before");
		Last = Finish;
	}
	EXPECT_LT(Last, First - 0.2f, "the tenth trim is clearly worse than the first");
	EXPECT_LT(CardFor(Last).Look, CardFor(First).Look - 5.f, "and the buds show it");
	EXPECT_TRUE(CardFor(Last).WeightGrams == CardFor(First).WeightGrams && CardFor(Last).Potency == CardFor(First).Potency,
		"sticky scissors cost looks, never weight or strength");

	EXPECT_TRUE(Repair(Kit, Wear, Clean(1.f)), "the clean takes");
	EXPECT_TRUE(!ShowsSigns(Kit, Wear) && !CanRepair(Kit, Wear), "nothing is left to wipe off");
	EXPECT_TRUE(TrimPlant(Kit, Wear, Hands).Finish == First, "the next trim is as good as the very first");
}

SIM_TEST("scissors: hands still matter more than the tool: careful cuts on the worst scissors beat casual ones on clean scissors")
{
	const FWear Wear = Gears().In(Scissors, ScissorsVersion);
	FGear Sticky, Fresh;
	Use(Sticky, Wear, 1000);
	EXPECT_TRUE(!HasFailed(Sticky, Wear), "scissors never quit");
	EXPECT_GT(TrimPlant(Sticky, Wear, 0.95f).Finish, TrimPlant(Fresh, Wear, 0.75f).Finish, "careful against casual");
}

SIM_TEST("scissors: cleaning is one quick wipe that needs only the scissors, and a lazy one helps less but never hurts")
{
	const FWear Wear = Gears().In(Scissors, ScissorsVersion);
	const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at("Clean_TrimKit");
	EXPECT_TRUE(Row.Inputs[0] == Scissors && Row.Output == Scissors, "the same pair comes back");
	EXPECT_TRUE(Row.Recipe.StepCount == 1 && Row.Recipe.Steps[0].HazardBeyond == 0.f, "one step, and nothing can go wrong");
	EXPECT_LT(Row.Recipe.WorkMinutes, 0.5f * Crafts().Recipe("Trim_Hand").WorkMinutes, "far quicker than a trim");
	CraftSim::FCraftContext AtTheTable;
	AtTheTable.bKnowsRecipe = CraftSim::Knows({}, SimTest::LoadLearningData(DataFolder()).In(ScissorsVersion), "Clean_TrimKit");
	AtTheTable.bAtStation = AtTheTable.bHasTool = true;
	AtTheTable.InputsOnHand[0] = 1.f;
	EXPECT_TRUE(CraftSim::CheckCanCraft(Row.Recipe, AtTheTable) == CraftSim::ECraftCheck::Ok, "nothing to buy");

	float Last = 0.f;
	for (const float Wiped : { 0.f, 0.6f, 1.f })
	{
		FGear Kit;
		Use(Kit, Wear, 1000);
		EXPECT_TRUE(Repair(Kit, Wear, Clean(Wiped)), "even a lazy wipe takes something off");
		EXPECT_GT(Kit.Condition, Last, "wiping off " + SimTest::Num(Wiped));
		Last = Kit.Condition;
	}
	FGear Used;
	Used.Condition = 0.9f;
	EXPECT_TRUE(!Repair(Used, Wear, Clean(0.f)) && Used.Condition == 0.9f, "a lazy wipe of nearly clean scissors changes nothing");
	FGear Fresh;
	EXPECT_TRUE(!Repair(Fresh, Wear, Clean(1.f)), "and clean ones can't be wiped for practice");
}

SIM_TEST("scissors: before demo version 4 they never get sticky, there is no cleaning, and every trim is the same to the last bit")
{
	EXPECT_TRUE(Gears().Wear.at(Scissors).Version == ScissorsVersion && Crafts().Recipes.at("Clean_TrimKit").Version == ScissorsVersion,
		"the wear and the clean arrive together");
	const CraftSim::FRecipe& Trim = Crafts().Recipe("Trim_Hand");
	for (int Version = 1; Version < ScissorsVersion; ++Version)
	{
		const FWear Wear = Gears().In(Scissors, Version);
		FGear Kit;
		for (int Plant = 0; Plant <= 40; ++Plant)
		{
			const float Hands = static_cast<float>(Plant) / 40.f;
			const CraftSim::FCraftResult With = TrimPlant(Kit, Wear, Hands);
			const CraftSim::FCraftResult Without = CraftSim::Craft(Trim, DemoRules(), CraftSim::FCrafter{}, &Hands, 1, 0.f);
			EXPECT_TRUE(With.Finish == Without.Finish && With.XpGained == Without.XpGained && With.WorkMinutes == Without.WorkMinutes,
				"version " + std::to_string(Version) + ", hands " + SimTest::Num(Hands));
		}
		EXPECT_TRUE(Same(Kit, FGear{}), "forty plants leave no mark in version " + std::to_string(Version));
	}
}

// ---------------------------------------------------------------------------
// What broken gear does to the grow

namespace
{
	// Two weeks of a photoperiod plant in the closet with the exhaust and the timer running, played
	// through the plant and heat models. DemoVersion 0 plays it without any gear code, and
	// bTimerWears false gives it a timer that never sticks.
	struct FGrowRun
	{
		PlantSim::FPlant Plant;
		HeatSim::FHeat Heat;
		float SmellTotal = 0.f;
		int LampHours = 0;
	};

	FGrowRun PlayGrow(int DemoVersion, bool bTimerWears = true)
	{
		static const SimTest::FHeatDataLoad HeatRows = SimTest::LoadHeatData(DataFolder(), "FullDemo");
		const PlantSim::FStrain& Strain = Plants().Strain("RentParty");
		const PlantSim::FRules& Rules = Plants().RulesRow("Demo");
		const PlantSim::FLamp Lamp{ Shop("Lamp_SP100", "LightOutput"), Shop("Lamp_SP100", "BestDistanceCm"), Shop("Lamp_SP100", "BurnDistanceCm") };
		const FWear FilterWear = Gears().In("Exhaust_FilterKit", DemoVersion);
		const FWear TimerWear = bTimerWears ? Gears().In("Timer_Outlet", DemoVersion) : FWear{};
		CraftSim::FRandom Random = CraftSim::SeededRandom(11);
		FGear Filter = NewGear(FilterWear, Random);
		FGear Timer = NewGear(TimerWear, Random);

		FGrowRun Out;
		Out.Plant = PlantSim::NewPlant(Rules);
		Out.Heat = HeatSim::NewHeat(HeatRows.Data, 3);
		for (int Hour = 7; Hour < 14 * 24; ++Hour)
		{
			if (Out.Plant.Water < 0.35f)
			{
				PlantSim::Water(Out.Plant, Rules, 0.8f);
			}
			if (Out.Plant.Stage != PlantSim::EStage::Seed && Out.Plant.Feed < 0.35f)
			{
				PlantSim::Feed(Out.Plant, 0.3f);
			}
			const bool bShortDays = Out.Plant.Stage == PlantSim::EStage::Vegetative
				? Out.Plant.StageHours >= Strain.VegDays * 24.f : Out.Plant.Stage > PlantSim::EStage::Vegetative;
			const bool bScheduled = (Hour + 18) % 24 < (bShortDays ? 12 : 18);
			bool bLampOn = bScheduled;
			float FilterPercent = Shop("Exhaust_FilterKit", "SmellReductionPercent");
			if (DemoVersion > 0)
			{
				Run(Timer, TimerWear, 1.f, bScheduled);
				Run(Filter, FilterWear, 1.f);
				bLampOn = OutletOn(Timer, TimerWear, bScheduled);
				FilterPercent *= EffectShare(Filter, FilterWear);
			}
			PlantSim::AdvanceGameHour(Out.Plant, Strain, Rules, PlantSim::LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
			const float Barriers[] = { Shop("ClosetSpot", "SmellReductionPercent"), FilterPercent };
			HeatSim::FHourConditions Air;
			Air.SmellInHallway = HeatSim::SmellReachingHallway(PlantSim::SmellOf(Out.Plant, Strain, Rules), Barriers, 2);
			HeatSim::AdvanceGameHour(Out.Heat, HeatRows.Data, Air);
			Out.SmellTotal += Air.SmellInHallway;
			Out.LampHours += bLampOn ? 1 : 0;
		}
		return Out;
	}

	bool SameRun(const FGrowRun& A, const FGrowRun& B)
	{
		return A.Plant.Health == B.Plant.Health && A.Plant.Water == B.Plant.Water && A.Plant.StageHours == B.Plant.StageHours
			&& A.Plant.Stage == B.Plant.Stage && A.Plant.Stress == B.Plant.Stress && A.SmellTotal == B.SmellTotal && A.LampHours == B.LampHours
			&& A.Heat.Minute == B.Heat.Minute && std::equal(std::begin(A.Heat.LifetimeAdded), std::end(A.Heat.LifetimeAdded), std::begin(B.Heat.LifetimeAdded));
	}
}

SIM_TEST("gear: a worn filter lets the smell back into the hallway bit by bit, a dead one all of it, and a repair takes most of it out again")
{
	const FWear Wear = Gears().In("Exhaust_FilterKit", FirstVersion);
	const auto Hallway = [&Wear](const FGear& Kit)
	{
		const float Barriers[] = { Shop("Exhaust_FilterKit", "SmellReductionPercent") * EffectShare(Kit, Wear) };
		return HeatSim::SmellReachingHallway(5.f, Barriers, 1);
	};
	FGear Kit;
	const float New = Hallway(Kit);
	Run(Kit, Wear, 0.8f * Wear.Life * 24.f);
	const float Worn = Hallway(Kit);
	Run(Kit, Wear, 1e5f);
	const float Dead = Hallway(Kit);
	EXPECT_LT(New, Worn, "worn is worse than new");
	EXPECT_LT(Worn, Dead, "dead is worse than worn");
	EXPECT_NEAR(Dead, 5.0, 1e-5, "a dead one stops nothing");
	Repair(Kit, Wear, Work(1.f));
	EXPECT_LT(Hallway(Kit), 0.5f * Dead, "fixed, it works");
	EXPECT_GT(Hallway(Kit), New, "but not like new");
}

SIM_TEST("gear: nothing wears out before its row's version, and before demo version 5 two weeks of growing and heat play exactly the same as without it")
{
	const FGrowRun Before = PlayGrow(0);
	for (int Version = 1; Version < FirstVersion; ++Version)
	{
		const std::string Where = "version " + std::to_string(Version) + ": ";
		EXPECT_TRUE(SameRun(PlayGrow(Version), Before), Where + "the same plant, lamp and heat, to the last bit");
		for (const auto& [Name, Row] : Gears().Wear)
		{
			if (Version >= Row.Version)
			{
				continue; // the scissors, in version 4
			}
			const FWear Wear = WearInVersion(Row, Version);
			CraftSim::FRandom Random = CraftSim::SeededRandom(5);
			const std::uint32_t Untouched = Random.State;
			FGear Piece = NewGear(Wear, Random);
			EXPECT_TRUE(Random.State == Untouched, Where + Name + " rolls nothing");
			EXPECT_TRUE(Run(Piece, Wear, 1e5f) == 0 && Use(Piece, Wear, 10000) == 0 && Same(Piece, FGear{}), Where + Name + " stays as new");
			// Gear worn out in a later version's save still works here.
			FGear Broken;
			Broken.Condition = 0.f;
			EXPECT_TRUE(EffectShare(Broken, Wear) == 1.f && !HasFailed(Broken, Wear) && !ShowsSigns(Broken, Wear) && !CanRepair(Broken, Wear)
				&& OutletOn(Broken, Wear, true) && !OutletOn(Broken, Wear, false), Where + Name + " can't be broken");
		}
	}
	const FGrowRun Worn = PlayGrow(FirstVersion, false);
	EXPECT_GT(Worn.SmellTotal, Before.SmellTotal, "in version 5 the same plant's smell gets past a worn filter");
	EXPECT_TRUE(PlayGrow(FirstVersion).LampHours != Before.LampHours, "and a timer sticks before the two weeks are up");
}

SIM_TEST("gear: nothing about parts, repairs or the pawn shop reaches a build before demo version 5")
{
	for (const auto& [Name, Cells] : Crafts().Equipment)
	{
		if (Cells.at("SoldBy") == "PawnShop")
		{
			EXPECT_GE(Shop(Name, "Version"), static_cast<float>(FirstVersion), Name);
		}
	}
	for (const auto& [Name, Gear] : Repairs())
	{
		EXPECT_TRUE(Crafts().Recipes.at(Name).Version >= FirstVersion && Gears().Wear.at(Gear).Version >= FirstVersion, Name);
	}
}

SIM_TEST("gear: nonsense hours, uses and saved numbers can't break it or make broken numbers")
{
	const float Nan = std::nanf("");
	const float Infinite = std::numeric_limits<float>::infinity();
	for (const float Bad : { Nan, -Infinite, -5.f, 0.f })
	{
		FGear Fan;
		EXPECT_TRUE(Run(Fan, TestFan(), Bad) == 0 && Fan.Condition == 1.f, "no time passes");
	}
	FGear Fan;
	EXPECT_TRUE((Run(Fan, TestFan(), Infinite) & Event::Failed) != 0 && Fan.Condition == 0.f, "forever wears anything out");
	FGear Scissors;
	EXPECT_TRUE(Use(Scissors, TestScissors(), -3) == 0 && Scissors.Condition == 1.f, "nor can uses be taken back");
	for (const float Bad : { Nan, Infinite, -Infinite, -1.f, 0.f, 7.f })
	{
		FGear Saved;
		Saved.Condition = Bad;
		Saved.LifeScale = Bad;
		Run(Saved, TestFan(), 1.f);
		const float Share = EffectShare(Saved, TestFan());
		EXPECT_TRUE(Saved.Condition >= 0.f && Saved.Condition <= 1.f && Share >= 0.f && Share <= 1.f, "a damaged save reads as something real");
		Repair(Saved, TestFan(), Work(Bad));
		EXPECT_TRUE(Saved.Condition >= 0.f && Saved.Condition <= 1.f, "and so does a repair of it");
	}
}
