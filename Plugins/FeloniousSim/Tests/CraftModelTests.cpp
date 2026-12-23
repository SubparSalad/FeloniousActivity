// Automated tests for the crafting model. They read the real data tables in
// Data/Crafting (and the gear, bag sizes and customers they lean on), so they also
// check that the tuned numbers still make version one's trimming and bagging work.
// Run them with: bash Tools/test-sim.sh

#include "CraftData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/CraftModelColumns.h"
#include "Growing/PlantModel.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace CraftSim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FCraftData& Data()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(RepoRoot() + "/Data");
		return Loaded;
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const FRecipe& RecipeRow(const char* Name)
	{
		EXPECT_TRUE(Data().Recipes.count(Name) == 1, std::string("recipe row missing: ") + Name);
		return Data().Recipe(Name);
	}

	// A preset's crafting rules with its skill curve. DT_CraftRules and DT_SkillRules
	// name their rows alike (VersionOne, Demo, Standard), so one name picks both.
	FRules RulesRow(const char* Name)
	{
		EXPECT_TRUE(Data().Rules.count(Name) == 1, std::string("craft rules row missing: ") + Name);
		EXPECT_TRUE(Data().SkillCurves.count(Name) == 1, std::string("skill rules row missing: ") + Name);
		return Data().RulesFor(Name, Name);
	}

	float Gear(const char* Row, const char* Column)
	{
		EXPECT_TRUE(Data().Equipment.count(Row) == 1, std::string("equipment row missing: ") + Row);
		return SimTest::FCraftData::Number(Data().Equipment, Row, Column);
	}

	float OrderGrams(const char* Size)
	{
		EXPECT_TRUE(Data().PackageSizes.count(Size) == 1, std::string("package size missing: ") + Size);
		return SimTest::FCraftData::Number(Data().PackageSizes, Size, "Grams");
	}

	bool Finite(float Value)
	{
		return std::isfinite(Value);
	}

	// A step to test the scoring rule with, independent of the tables.
	FStep TestStep()
	{
		FStep Step;
		Step.Control = EControl::Finish;
		Step.Target = 1.f;
		Step.PerfectBand = 0.1f;
		Step.Window = 0.5f;
		Step.HazardBeyond = 0.3f;
		Step.QualityWeight = 1.f;
		return Step;
	}

	// Grows one plant to ripe with good care, the way the plant tests' good grower does,
	// and cuts it with the given trim quality.
	PlantSim::FBatch GrowAndCut(const char* StrainName, const char* RulesName, float TrimQuality)
	{
		const PlantSim::FStrain& Strain = Plants().Strain(StrainName);
		const PlantSim::FRules& Rules = Plants().RulesRow(RulesName);
		const PlantSim::FLamp Lamp{ 0.35f, 40.f, 25.f }; // the starter lamp, Lamp_GC75
		PlantSim::FPlant Plant = PlantSim::NewPlant(Rules);
		for (int Hour = 0; Hour < 24 * 60 && Plant.Stage != PlantSim::EStage::Ripe; ++Hour)
		{
			if (Plant.Water < 0.35f)
			{
				PlantSim::Water(Plant, Rules, 0.8f);
			}
			const bool bLampOn = Hour % PlantSim::HoursPerDay < 18;
			PlantSim::AdvanceGameHour(Plant, Strain, Rules, PlantSim::LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
		}
		EXPECT_TRUE(Plant.Stage == PlantSim::EStage::Ripe, "the test plant ripens");
		PlantSim::FBatch Batch;
		EXPECT_TRUE(PlantSim::Harvest(Plant, Strain, Rules, TrimQuality, Batch), "the ripe plant can be cut");
		return Batch;
	}

	// A harvest dried until it can be sold and cut down to a weight: the last buds of a jar.
	PlantSim::FBatch LastOfTheJar(const char* RulesName, float Grams)
	{
		const PlantSim::FRules& Plant = Plants().RulesRow(RulesName);
		PlantSim::FBatch Batch = GrowAndCut("ShortNotice", RulesName, 0.8f);
		for (int Hours = 0; Hours < 60 * PlantSim::HoursPerDay && !PlantSim::GradeBatch(Batch, Plant).bReadyToSell; ++Hours)
		{
			PlantSim::AdvanceBatchGameHour(Batch, Plant, 1.f);
		}
		EXPECT_TRUE(PlantSim::GradeBatch(Batch, Plant).bReadyToSell, "the test buds dry enough to sell");
		EXPECT_GT(PlantSim::WeightGrams(Batch), Grams, "and the harvest is bigger than the jar's last buds");
		PlantSim::TakeGrams(Batch, PlantSim::WeightGrams(Batch) - Grams);
		return Batch;
	}

	// How a careful player weighs: handfuls while far off, pinches when nearer, then
	// crumbs until the scale shows the target. Returns the taps it took, or -1 if it gave up.
	int WeighOut(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, float Target, float ScaleStep, FRandom& Random)
	{
		const float Far = Target - 1.5f * Rules.HandfulGrams;
		const float Near = Target - 1.5f * Rules.PinchGrams;
		for (int Taps = 1; Taps <= 200; ++Taps)
		{
			const float Reading = ScaleReading(Pan.TrueGrams, ScaleStep);
			if (std::fabs(Reading - Target) < 0.5f * ScaleStep)
			{
				return Taps - 1;
			}
			if (Reading < Far)
			{
				AddToPan(Pan, Batch, Rules, EGrab::Handful, Random);
			}
			else if (Reading < Near)
			{
				AddToPan(Pan, Batch, Rules, EGrab::Pinch, Random);
			}
			else if (Reading < Target)
			{
				AddToPan(Pan, Batch, Rules, EGrab::Crumb, Random);
			}
			else
			{
				TakeFromPan(Pan, Batch, Rules, EGrab::Crumb, Random);
			}
		}
		return -1;
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the crafting data tables load with every column present, spelled right and in range")
{
	for (const std::string& Problem : Data().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(!Data().Recipes.empty(), "DT_Recipes has rows");
	EXPECT_TRUE(Data().Rules.count("VersionOne") == 1, "DT_CraftRules has a VersionOne row");
	EXPECT_TRUE(Data().Rules.count("Demo") == 1, "DT_CraftRules has a Demo row");
	EXPECT_TRUE(Data().SkillCurves.count("VersionOne") == 1, "DT_SkillRules has a VersionOne row");
	EXPECT_TRUE(Data().SkillCurves.count("Demo") == 1, "DT_SkillRules has a Demo row");
}

SIM_TEST("every game rules preset names a crafting rules row, and version one has its two recipes")
{
	for (const auto& [Preset, Cells] : Data().GameRules)
	{
		const auto Found = Cells.find("CraftRules");
		EXPECT_TRUE(Found != Cells.end() && Data().Rules.count(Found->second) == 1,
			"DT_GameRules row " + Preset + " names a row of DT_CraftRules");
		const auto Curve = Cells.find("SkillRules");
		EXPECT_TRUE(Curve != Cells.end() && Data().SkillCurves.count(Curve->second) == 1,
			"DT_GameRules row " + Preset + " names a row of DT_SkillRules");
	}
	for (const char* Name : { "Trim_Hand", "Bag_Zip" })
	{
		EXPECT_TRUE(Data().Recipes.count(Name) == 1 && Data().Recipes.at(Name).Version == 1,
			std::string(Name) + " is a version one recipe");
	}
	EXPECT_TRUE(RecipeRow("Bag_Zip").WeighedInput == 0, "Bag_Zip weighs its buds (Input1) out to the order");
	EXPECT_TRUE(RecipeRow("Trim_Hand").WeighedInput == -1, "Trim_Hand weighs nothing");
}

// ---------------------------------------------------------------------------
// Steps and windows

SIM_TEST("a step scores 1 inside its perfect band, 0 at its window's edge and a straight line between")
{
	const FStep Step = TestStep();
	EXPECT_NEAR(ScoreStep(Step, 1.f, 1.f, 1.f).Score, 1.f, 1e-6, "dead on");
	EXPECT_NEAR(ScoreStep(Step, 0.92f, 1.f, 1.f).Score, 1.f, 1e-6, "inside the perfect band, short");
	EXPECT_TRUE(ScoreStep(Step, 0.92f, 1.f, 1.f).bPerfect, "inside the perfect band counts as perfect");
	EXPECT_NEAR(ScoreStep(Step, 0.7f, 1.f, 1.f).Score, 0.5f, 1e-5, "halfway between the band and the edge");
	EXPECT_NEAR(ScoreStep(Step, 0.5f, 1.f, 1.f).Score, 0.f, 1e-6, "at the window's edge");
	EXPECT_NEAR(ScoreStep(Step, 0.1f, 1.f, 1.f).Score, 0.f, 1e-6, "past the edge");
	EXPECT_NEAR(ScoreStep(Step, 1.2f, 1.f, 1.f).Score, ScoreStep(Step, 0.8f, 1.f, 1.f).Score, 1e-5,
		"over and short by the same amount score the same");
	EXPECT_NEAR(ScoreStep(Step, 0.7f, 1.f, 1.f).Miss, -0.3f, 1e-5, "Miss is signed: short is negative");
	EXPECT_GT(ScoreStep(Step, 0.7f, 1.f, 2.f).Score, ScoreStep(Step, 0.7f, 1.f, 1.f).Score,
		"a wider window forgives the same miss more");
}

SIM_TEST("a finish is its steps' scores averaged by weight, a step nobody did scores as 0, and the result says what each step was")
{
	FRecipe Recipe;
	Recipe.StepCount = 3;
	Recipe.QualityFloor = 0.2f;
	const float Weights[] = { 1.f, 3.f, 0.f };
	for (int Index = 0; Index < 3; ++Index)
	{
		Recipe.Steps[Index] = TestStep();
		Recipe.Steps[Index].QualityWeight = Weights[Index];
	}
	FRules Rules;
	Rules.WindowScale = 1.f;
	const float Values[] = { 0.7f, 1.f, 0.f }; // scores 0.5, 1 and 0
	const FCraftResult Result = Craft(Recipe, Rules, FCrafter{}, Values, 3, 0.f);
	EXPECT_NEAR(Result.ProcessScore, (0.5 + 3.0) / 4.0, 1e-5, "the second step counts three times, the practice step not at all");
	EXPECT_NEAR(Result.Finish, 0.2 + 0.8 * 0.875, 1e-5, "on top of the floor");
	EXPECT_TRUE(Result.StepCount == 3, "three steps");
	EXPECT_NEAR(Result.Steps[0].Value, 0.7, 1e-6, "what the hands did");
	EXPECT_NEAR(Result.Steps[0].Target, 1.0, 1e-6, "and what they aimed for");
	const FCraftResult Stopped = Craft(Recipe, Rules, FCrafter{}, Values, 1, 0.f);
	EXPECT_NEAR(Stopped.ProcessScore, 0.5 / 4.0, 1e-5, "only the values handed over count, not what comes after them");
}

SIM_TEST("a broken reading scores nothing; only one off the top of the gauge is overdoing it, and only where there is a hazard")
{
	const FStep Step = TestStep();
	FStep Safe = Step;
	Safe.HazardBeyond = 0.f;
	const FStepResult Over = ScoreStep(Step, INFINITY, 1.f, 1.f);
	EXPECT_TRUE(Over.bHazard && Over.Score == 0.f && !Over.bPerfect, "off the top");
	EXPECT_TRUE(!ScoreStep(Step, -INFINITY, 1.f, 1.f).bHazard, "off the bottom");
	EXPECT_TRUE(!ScoreStep(Step, std::nanf(""), 1.f, 1.f).bHazard, "no reading at all");
	EXPECT_TRUE(!ScoreStep(Safe, INFINITY, 1.f, 1.f).bHazard, "a step with no hazard");
}

SIM_TEST("hazards come only from overdoing a step, never from falling short")
{
	const FStep Step = TestStep();
	EXPECT_TRUE(!ScoreStep(Step, 1.25f, 1.f, 1.f).bHazard, "a little over is safe");
	EXPECT_TRUE(ScoreStep(Step, 1.35f, 1.f, 1.f).bHazard, "just past HazardBeyond over the target sets it off");
	EXPECT_TRUE(!ScoreStep(Step, 0.f, 1.f, 1.f).bHazard, "far short scores 0 but is no hazard");
	EXPECT_TRUE(!ScoreStep(Step, 1.35f, 1.f, 1.5f).bHazard, "skill pushes the hazard further out too");
	FStep Safe = Step;
	Safe.HazardBeyond = 0.f;
	EXPECT_TRUE(!ScoreStep(Safe, 50.f, 1.f, 1.f).bHazard, "a step with no hazard never sets one off");
}

SIM_TEST("a perfect step never sets off its own hazard, however shaky the hands: noodles off the heat on time never burn")
{
	const FRecipe& Noodles = RecipeRow("Cook_Noodles");
	const float OnTime[] = { Noodles.Steps[0].Target };
	const float Late[] = { Noodles.Steps[0].Target + Noodles.Steps[0].HazardBeyond + 1.f };
	for (const float Steadiness : { 1.f, 0.5f, 0.f, -1.f, std::nanf("") })
	{
		FCrafter Shaky;
		Shaky.Steadiness = Steadiness;
		const FCraftResult Eaten = Craft(Noodles, RulesRow("Demo"), Shaky, OnTime, 1, 0.f);
		const std::string Hands = "steadiness " + SimTest::Num(Steadiness);
		EXPECT_TRUE(Eaten.Steps[0].bPerfect && !Eaten.bHazard && !Eaten.bRuined && Eaten.OutputAmount > 0.f, Hands + ": exactly on time is a meal");
		EXPECT_TRUE(Craft(Noodles, RulesRow("Demo"), Shaky, Late, 1, 0.f).bRuined, Hands + ": far too late still burns it");
	}
}

SIM_TEST("weighing is a measurement: skill, realism and shaky hands never stretch it, but they do stretch performed steps")
{
	FRules Rules = RulesRow("Demo");
	EXPECT_NEAR(WindowMultiplier(Rules, EControl::Weight, 7, 1.f), 1.f, 1e-6, "skill doesn't stretch weighing");
	EXPECT_NEAR(WindowMultiplier(Rules, EControl::Weight, 0, 0.3f), 1.f, 1e-6, "shaky hands don't change what a bag weighs");
	Rules.WindowScale = 2.f;
	EXPECT_NEAR(WindowMultiplier(Rules, EControl::Weight, 0, 1.f), 1.f, 1e-6, "a forgiving realism preset doesn't either");
	EXPECT_NEAR(WindowMultiplier(Rules, EControl::Trim, 0, 1.f), 2.f, 1e-6, "realism stretches trimming");

	const FRules& Demo = RulesRow("Demo");
	EXPECT_GT(WindowMultiplier(Demo, EControl::Trim, 3, 1.f), WindowMultiplier(Demo, EControl::Trim, 0, 1.f),
		"skill widens the trim window");
	EXPECT_LT(WindowMultiplier(Demo, EControl::Trim, 0, 0.6f), WindowMultiplier(Demo, EControl::Trim, 0, 1.f),
		"shaky hands narrow it (C13)");
	EXPECT_NEAR(WindowMultiplier(Demo, EControl::Trim, 0, 3.f), WindowMultiplier(Demo, EControl::Trim, 0, 1.f), 1e-6,
		"nothing makes hands steadier than steady (content rule 3)");
}

SIM_TEST("a worn tool narrows the steps you perform with it, the way shaky hands do, and never what a bag weighs (C9)")
{
	const FRules& Demo = RulesRow("Demo");
	const float New = WindowMultiplier(Demo, EControl::Trim, 0, 1.f);
	EXPECT_TRUE(WindowMultiplier(Demo, EControl::Trim, 0, 1.f, 1.f) == New, "a tool that does all of its job changes nothing");
	EXPECT_NEAR(WindowMultiplier(Demo, EControl::Trim, 0, 1.f, 0.5f), 0.5f * New, 1e-6, "one that does half of it halves the window");
	EXPECT_NEAR(WindowMultiplier(Demo, EControl::Trim, 0, 0.5f, 0.5f), 0.25f * New, 1e-6, "shaky hands make it worse");
	EXPECT_NEAR(WindowMultiplier(Demo, EControl::Weight, 0, 1.f, 0.5f), 1.f, 1e-6, "weighing is a measurement");
	EXPECT_NEAR(WindowMultiplier(Demo, EControl::Trim, 0, 1.f, 3.f), New, 1e-6, "no tool is better than new");

	const float Order[] = { 3.55f };
	const FRecipe& Bag = RecipeRow("Bag_Zip");
	EXPECT_TRUE(Craft(Bag, Demo, FCrafter{}, Order, 1, 3.5f, 0.1f).Finish == Craft(Bag, Demo, FCrafter{}, Order, 1, 3.5f).Finish, "nor does a whole bagging job change");
}

// ---------------------------------------------------------------------------
// Skill and practice

SIM_TEST("skill levels cost more each time, stop at the top level, and version one grows no skill")
{
	const FRules& Demo = RulesRow("Demo");
	float LastCost = 0.f;
	for (int Level = 1; Level <= static_cast<int>(Demo.MaxSkillLevel); ++Level)
	{
		const float Cost = XpForLevel(Demo, Level) - XpForLevel(Demo, Level - 1);
		EXPECT_GT(Cost, LastCost, "level " + std::to_string(Level) + " costs more than the one before");
		EXPECT_TRUE(SkillLevel(Demo, XpForLevel(Demo, Level)) == Level, "exactly enough practice reaches level " + std::to_string(Level));
		EXPECT_TRUE(SkillLevel(Demo, XpForLevel(Demo, Level) - 0.5f) == Level - 1, "a little less stays below level " + std::to_string(Level));
		LastCost = Cost;
	}
	EXPECT_TRUE(SkillLevel(Demo, 1e9f) == static_cast<int>(Demo.MaxSkillLevel), "practice stops counting at the top level");

	const FRules& VersionOne = RulesRow("VersionOne");
	FCrafter Crafter;
	const FRecipe& Trim = RecipeRow("Trim_Hand");
	const float Clean[] = { 1.f };
	for (int Harvest = 0; Harvest < 50; ++Harvest)
	{
		AddPractice(Crafter, Trim, VersionOne, Craft(Trim, VersionOne, Crafter, Clean, 1, 0.f));
	}
	EXPECT_TRUE(SkillLevelOf(Crafter, VersionOne, ESkill::PostHarvest) == 0,
		"version one: fifty perfect trims still leave you at level 0, so the fun check measures the game");
}

SIM_TEST("practice: a perfect craft gives full XP and a botched one half; a careful demo player reaches Post-harvest level 2")
{
	const FRules& Demo = RulesRow("Demo");
	const FRecipe& Trim = RecipeRow("Trim_Hand");
	const FCrafter Fresh;
	const float Clean[] = { 1.f };
	const float Botched[] = { 0.f };
	EXPECT_NEAR(Craft(Trim, Demo, Fresh, Clean, 1, 0.f).XpGained, Trim.Xp * Demo.SkillXpScale, 1e-4, "a perfect trim gives full XP");
	EXPECT_NEAR(Craft(Trim, Demo, Fresh, Botched, 1, 0.f).XpGained, 0.5f * Trim.Xp * Demo.SkillXpScale, 1e-4, "a botched one still gives half");

	// The tuning target in the design doc: about three harvests trimmed and 25 bags sealed in the 14-day demo.
	FCrafter Careful;
	const float GoodTrim[] = { 0.85f };
	for (int Harvest = 0; Harvest < 3; ++Harvest)
	{
		AddPractice(Careful, Trim, Demo, Craft(Trim, Demo, Careful, GoodTrim, 1, 0.f));
	}
	const FRecipe& Bag = RecipeRow("Bag_Zip");
	const float Exact[] = { 3.5f };
	for (int Count = 0; Count < 25; ++Count)
	{
		AddPractice(Careful, Bag, Demo, Craft(Bag, Demo, Careful, Exact, 1, 3.5f));
	}
	const int Level = SkillLevelOf(Careful, Demo, ESkill::PostHarvest);
	EXPECT_TRUE(Level == 2, "a careful demo player ends at Post-harvest level 2, not " + std::to_string(Level));
}

SIM_TEST("readouts reveal the window's edges, then the perfect band, as skill grows")
{
	const FRules& Demo = RulesRow("Demo");
	EXPECT_TRUE(!RevealFor(Demo, 0).bShowsEdges && !RevealFor(Demo, 0).bShowsPerfect, "a beginner sees no window");
	const int Edges = static_cast<int>(Demo.RevealEdgesLevel);
	const int Perfect = static_cast<int>(Demo.RevealPerfectLevel);
	EXPECT_TRUE(RevealFor(Demo, Edges).bShowsEdges && !RevealFor(Demo, Edges).bShowsPerfect, "the edges show first");
	EXPECT_TRUE(RevealFor(Demo, Perfect).bShowsEdges && RevealFor(Demo, Perfect).bShowsPerfect, "then the perfect band");
}

SIM_TEST("skill speeds the work up, and the speed never turns negative")
{
	const FRules& Demo = RulesRow("Demo");
	const FRecipe& Trim = RecipeRow("Trim_Hand");
	EXPECT_NEAR(WorkMinutesAt(Trim, Demo, 0), Trim.WorkMinutes, 1e-4, "level 0 takes the recipe's time");
	EXPECT_LT(WorkMinutesAt(Trim, Demo, 5), WorkMinutesAt(Trim, Demo, 0), "level 5 is faster");
	EXPECT_GT(WorkMinutesAt(Trim, Demo, 100), 0.f, "even a master takes some time");
}

// ---------------------------------------------------------------------------
// Version one: trimming (feature 8)

SIM_TEST("version one trim: a clean trim gives a better Look than a sloppy one from the same plant, at the same weight")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FRecipe& Trim = RecipeRow("Trim_Hand");
	const FCrafter Player;

	const float CleanCuts[] = { 0.95f };
	const float SloppyCuts[] = { 0.45f };
	const float TwoInThree[] = { 2.f / 3.f };
	const FCraftResult Clean = Craft(Trim, Rules, Player, CleanCuts, 1, 0.f);
	const FCraftResult Sloppy = Craft(Trim, Rules, Player, SloppyCuts, 1, 0.f);
	EXPECT_NEAR(Clean.Finish, 1.f, 1e-6, "nine clean cuts in ten or better is a perfect trim");
	EXPECT_LT(Sloppy.Finish, 0.6f, "a sloppy trim");
	EXPECT_GE(Sloppy.Finish, Trim.QualityFloor, "even the sloppiest finished trim keeps the floor");
	EXPECT_NEAR(Craft(Trim, Rules, Player, TwoInThree, 1, 0.f).Finish, Plant.DefaultTrimQuality, 0.05,
		"about two clean cuts in three matches the plant sim's old default trim quality");
	EXPECT_TRUE(Clean.ByproductAmount > 0.f, "trimming leaves trim behind, for the trash can in version 2");

	const PlantSim::FBatch CleanBatch = GrowAndCut("ShortNotice", "VersionOne", Clean.Finish);
	const PlantSim::FBatch SloppyBatch = GrowAndCut("ShortNotice", "VersionOne", Sloppy.Finish);
	const PlantSim::FQuality CleanCard = PlantSim::GradeBatch(CleanBatch, Plant);
	const PlantSim::FQuality SloppyCard = PlantSim::GradeBatch(SloppyBatch, Plant);
	EXPECT_GT(CleanCard.Look, SloppyCard.Look + 10.f, "a clean trim looks clearly better");
	EXPECT_NEAR(CleanCard.WeightGrams, SloppyCard.WeightGrams, 1e-3, "trimming doesn't change the harvest's weight");
	EXPECT_NEAR(CleanCard.Potency, SloppyCard.Potency, 1e-3, "or its potency: crafting never raises a grade by itself");
}

// ---------------------------------------------------------------------------
// Version one: the scale and the bags (features 9 and 10)

SIM_TEST("the scale shows the nearest step: the pocket scale reads 3.46 g as 3.5, the jeweler's scale as 3.46")
{
	const float Pocket = Gear("Scale_Pocket", "EffectAmount");
	const float Jeweler = Gear("Scale_Jeweler", "EffectAmount");
	EXPECT_NEAR(Pocket, 0.1f, 1e-6, "the starter scale reads to a tenth of a gram");
	EXPECT_NEAR(ScaleReading(3.46f, Pocket), 3.5f, 1e-4, "pocket scale");
	EXPECT_NEAR(ScaleReading(3.44f, Pocket), 3.4f, 1e-4, "pocket scale, rounding down");
	EXPECT_NEAR(ScaleReading(3.46f, Jeweler), 3.46f, 1e-4, "jeweler's scale");
	EXPECT_NEAR(ScaleReading(0.f, Pocket), 0.f, 1e-6, "an empty pan reads 0");
}

SIM_TEST("version one: a careful player weighs an exact gram, eighth and quarter on the pocket scale in under 20 taps")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const float Pocket = Gear("Scale_Pocket", "EffectAmount");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const PlantSim::FBatch Harvest = GrowAndCut("ShortNotice", "VersionOne", 0.8f);

	for (const char* Size : { "Gram", "Eighth", "Quarter" })
	{
		const float Target = OrderGrams(Size);
		int MostTaps = 0;
		int TotalTaps = 0;
		int Exact = 0;
		const int Tries = 500;
		for (int Seed = 1; Seed <= Tries; ++Seed)
		{
			PlantSim::FBatch Batch = Harvest;
			FRandom Random = SeededRandom(static_cast<std::uint32_t>(Seed));
			FPan Pan;
			const int Taps = WeighOut(Pan, Batch, Rules, Target, Pocket, Random);
			EXPECT_TRUE(Taps >= 0, std::string(Size) + ": the scale can always be brought to the target");
			MostTaps = Taps > MostTaps ? Taps : MostTaps;
			TotalTaps += Taps;
			FBag Bag;
			EXPECT_TRUE(SealBag(Pan, Batch, Plant, Weigh, Target, Pocket, 20.f, Bag), "the bag seals");
			Exact += Bag.Verdict == EBagVerdict::Exact ? 1 : 0;
		}
		std::printf("    %s: %.1f taps on average, %d at most\n", Size, static_cast<double>(TotalTaps) / Tries, MostTaps);
		EXPECT_TRUE(Exact == Tries, std::string(Size) + ": a bag that reads right on the pocket scale is always exact");
		EXPECT_LE(static_cast<float>(TotalTaps) / static_cast<float>(Tries), 18.f, std::string(Size) + ": average taps");
		EXPECT_LE(static_cast<float>(MostTaps), 30.f, std::string(Size) + ": the unluckiest weighing");
	}
}

SIM_TEST("a free sample costs half a gram of the jar and one baggie, weighs out right by hand, and is too small to sell")
{
	const FRules& Rules = RulesRow("Demo");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const float Pocket = Gear("Scale_Pocket", "EffectAmount");
	const FRecipe& Recipe = RecipeRow("Bag_Sample");
	EXPECT_TRUE(Data().Recipes.at("Bag_Sample").Version == 3, "samples arrive in version 3");
	const float Target = TargetFor(Recipe.Steps[0], 0.f);
	EXPECT_NEAR(InputNeeded(Recipe, 0, 0.f), Target, 1e-6, "it needs the grams it weighs out, with no order to go by");
	EXPECT_NEAR(InputNeeded(Recipe, 1, 0.f), 1.f, 1e-6, "and one baggie");
	EXPECT_TRUE(Recipe.Xp == 0.f, "and teaches nothing, so nobody bags the same half gram all night for practice");
	EXPECT_LE(2.f * Target, OrderGrams("Gram"), "a sample is at most half of the smallest bag anybody orders");

	FCraftContext Context;
	Context.bKnowsRecipe = Context.bAtStation = Context.bHasTool = true;
	Context.InputsOnHand[0] = Target;
	Context.InputsOnHand[1] = 1.f;
	EXPECT_TRUE(CheckCanCraft(Recipe, Context) == ECraftCheck::Ok, "half a gram and a baggie are enough");
	Context.InputsOnHand[0] = Target - 0.1f;
	EXPECT_TRUE(CheckCanCraft(Recipe, Context) == ECraftCheck::MissingInput, "less than that isn't");

	const PlantSim::FBatch Harvest = GrowAndCut("ShortNotice", "VersionOne", 0.8f);
	for (int Seed = 1; Seed <= 200; ++Seed)
	{
		PlantSim::FBatch Batch = Harvest;
		FRandom Random = SeededRandom(static_cast<std::uint32_t>(Seed));
		FPan Pan;
		EXPECT_TRUE(WeighOut(Pan, Batch, Rules, Target, Pocket, Random) >= 0, "the scale can be brought to half a gram");
		FBag Bag;
		EXPECT_TRUE(SealBag(Pan, Batch, Plant, Recipe.Steps[0], Target, Pocket, 20.f, Bag) && Bag.Verdict == EBagVerdict::Exact, "the sample seals, exact");
		EXPECT_NEAR(PlantSim::WeightGrams(Harvest) - PlantSim::WeightGrams(Batch), Bag.TrueGrams, 1e-3, "what's in it came out of the jar");
		EXPECT_TRUE(Bag.Quality.Grade == PlantSim::GradeBatch(Harvest, Plant).Grade, "and it's as good as the rest of the batch");
	}
}

SIM_TEST("feature 9's check: one exact, one light and one heavy bag, each remembering its true weight")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const float Pocket = Gear("Scale_Pocket", "EffectAmount");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	PlantSim::FBatch Batch = GrowAndCut("ShortNotice", "VersionOne", 0.8f);
	const PlantSim::FQuality Card = PlantSim::GradeBatch(Batch, Plant);
	const float Before = PlantSim::WeightGrams(Batch);

	struct FCase
	{
		float Grams;
		EBagVerdict Verdict;
		const char* What;
	};
	const FCase Cases[] = {
		{ 3.52f, EBagVerdict::Exact, "exact" },
		{ 3.2f, EBagVerdict::Light, "light" },
		{ 3.9f, EBagVerdict::Heavy, "heavy" },
	};
	float Sealed = 0.f;
	for (const FCase& Case : Cases)
	{
		FPan Pan;
		Pan.TrueGrams = Case.Grams;
		FBag Bag;
		EXPECT_TRUE(SealBag(Pan, Batch, Plant, Weigh, Eighth, Pocket, 20.f, Bag), std::string(Case.What) + " bag seals");
		EXPECT_TRUE(Bag.Verdict == Case.Verdict, std::string(Case.What) + " bag gets the right verdict");
		EXPECT_NEAR(Bag.TrueGrams, Case.Grams, 1e-4, std::string(Case.What) + " bag remembers its true weight");
		EXPECT_NEAR(Bag.ShownGrams, ScaleReading(Case.Grams, Pocket), 1e-4, std::string(Case.What) + " bag remembers what the scale said");
		EXPECT_TRUE(Bag.TargetGrams == Eighth && Bag.SmellReductionPercent == 20.f, std::string(Case.What) + " bag remembers its order and its packaging");
		EXPECT_TRUE(Bag.Quality.Grade == Card.Grade, std::string(Case.What) + " bag keeps the batch's grade");
		EXPECT_NEAR(Bag.Quality.WeightGrams, Case.Grams, 1e-4, std::string(Case.What) + " bag's report card weighs the bag");
		EXPECT_NEAR(Pan.TrueGrams, 0.f, 1e-6, "sealing empties the pan");
		Sealed += Case.Grams;

		const float Values[] = { Case.Grams };
		const FCraftResult Practice = Craft(RecipeRow("Bag_Zip"), Rules, FCrafter{}, Values, 1, Eighth);
		EXPECT_TRUE(Practice.Steps[0].bPerfect == (Case.Verdict == EBagVerdict::Exact),
			std::string(Case.What) + ": the craft's weigh step agrees with the bag's verdict");
		EXPECT_NEAR(Practice.Finish, Practice.ProcessScore, 1e-6, "a bag's finish is only practice: its floor is 0");
	}
	EXPECT_NEAR(Before - PlantSim::WeightGrams(Batch), Sealed, 1e-3, "the batch lost exactly what went into the bags");
}

SIM_TEST("every bag sealed from a jar carries what its harvest remembers, for the customer to talk about")
{
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const float Pocket = Gear("Scale_Pocket", "EffectAmount");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	PlantSim::FBatch Batch = GrowAndCut("ShortNotice", "VersionOne", 0.8f);
	EXPECT_TRUE(Batch.WorstTrouble == PlantSim::ETrouble::None && Batch.CutRipeness >= 1.f, "a well-kept plant, cut ripe");
	// As if it had been cut early, after a thirsty grow.
	Batch.CutRipeness = 0.8f;
	Batch.WorstTrouble = PlantSim::ETrouble::Dry;
	Batch.WorstTroubleStress = 0.25f;
	const auto Remembers = [](const PlantSim::FQuality& Card)
	{
		return Card.CutRipeness == 0.8f && Card.WorstTrouble == PlantSim::ETrouble::Dry && Card.WorstTroubleStress == 0.25f;
	};

	for (const char* Which : { "the first bag", "the second bag" })
	{
		FPan Pan;
		Pan.TrueGrams = Eighth;
		FBag Bag;
		EXPECT_TRUE(SealBag(Pan, Batch, Plant, Weigh, Eighth, Pocket, 20.f, Bag), std::string(Which) + " seals");
		EXPECT_TRUE(Remembers(Bag.Quality), std::string(Which) + " remembers");
	}
	EXPECT_TRUE(Remembers(PlantSim::GradeBatch(Batch, Plant)), "and so does what is left in the jar");
}

SIM_TEST("an exact bag never bothers a customer: every customer's light-bag tolerance is wider than the exact band")
{
	const float ExactBand = RecipeRow("Bag_Zip").Steps[0].PerfectBand;
	EXPECT_TRUE(!Data().Customers.empty(), "DT_Customers has rows");
	for (const auto& [Name, Cells] : Data().Customers)
	{
		const float Tolerance = SimTest::FCraftData::Number(Data().Customers, Name, "LightBagToleranceGrams");
		EXPECT_GT(Tolerance, ExactBand, Name + "'s LightBagToleranceGrams");
	}
	EXPECT_NEAR(RecipeRow("Bag_Mylar").Steps[0].PerfectBand, ExactBand, 1e-6, "every bag recipe calls the same weight exact");
}

SIM_TEST("the pan can't hold more than the batch has, and sealing an empty pan makes nothing")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	PlantSim::FBatch Batch = GrowAndCut("ShortNotice", "VersionOne", 0.8f);
	const float Have = PlantSim::WeightGrams(Batch);
	FRandom Random = SeededRandom(7);
	FPan Pan;
	for (int Tap = 0; Tap < 1000; ++Tap)
	{
		AddToPan(Pan, Batch, Rules, EGrab::Handful, Random);
	}
	EXPECT_NEAR(Pan.TrueGrams, Have, 1e-3, "the pan holds the whole batch and no more");
	EXPECT_NEAR(GramsLeftOffPan(Batch, Pan), 0.f, 1e-3, "nothing is left off the pan");
	EXPECT_NEAR(AddToPan(Pan, Batch, Rules, EGrab::Pinch, Random), 0.f, 1e-6, "an empty jar gives no more pinches");

	FPan Empty;
	FBag Bag;
	const float Before = PlantSim::WeightGrams(Batch);
	EXPECT_TRUE(!SealBag(Empty, Batch, Plant, Weigh, 3.5f, 0.1f, 20.f, Bag), "an empty pan seals nothing");
	EXPECT_NEAR(PlantSim::WeightGrams(Batch), Before, 1e-6, "and takes nothing from the batch");
	EXPECT_NEAR(TakeFromPan(Empty, Batch, Rules, EGrab::Pinch, Random), 0.f, 1e-6, "nothing comes off an empty pan");
}

SIM_TEST("two players, one jar: when the other player's hands shrink the jar under the pan, the scale drops to what is there and nothing seals at the old reading")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	const float Step = 0.1f;
	PlantSim::FBatch Jar = LastOfTheJar("VersionOne", 5.f);
	FRandom Random = SeededRandom(11);
	FPan Pan;
	EXPECT_TRUE(WeighOut(Pan, Jar, Rules, Eighth, Step, Random) >= 0, "the first player weighs an eighth");
	EXPECT_NEAR(ScaleReading(Pan.TrueGrams, Step), Eighth, 1e-4, "and the scale reads 3.5");

	// The second player takes 3 g out of the same jar. 2 g are left, so 3.5 g can't be on the pan.
	EXPECT_NEAR(PlantSim::TakeGrams(Jar, 3.f), 3.f, 1e-4, "the second player takes 3 g out of the jar");
	FBag Bag;
	EXPECT_TRUE(!SealBag(Pan, Jar, Plant, Weigh, Eighth, Step, 20.f, Bag), "no bag seals at a reading the scale can't show any more");
	EXPECT_NEAR(Bag.TrueGrams, 0.f, 1e-6, "no bag was made");
	EXPECT_NEAR(PlantSim::WeightGrams(Jar), 2.f, 1e-3, "and nothing left the jar");
	EXPECT_NEAR(Pan.TrueGrams, 2.f, 1e-3, "the pan holds what the jar still has");
	EXPECT_NEAR(ScaleReading(Pan.TrueGrams, Step), 2.f, 1e-4, "and the scale says so");

	// Now the player can see it, and seals a light bag knowing it is one.
	EXPECT_TRUE(SealBag(Pan, Jar, Plant, Weigh, Eighth, Step, 20.f, Bag), "what the scale shows now can be sealed");
	EXPECT_NEAR(Bag.TrueGrams, 2.f, 1e-3, "the bag holds what the scale showed");
	EXPECT_NEAR(Bag.ShownGrams, 2.f, 1e-4, "and its label says the same");
	EXPECT_TRUE(Bag.Verdict == EBagVerdict::Light, "it is a light bag, and the player could see that");
	EXPECT_NEAR(Pan.TrueGrams, 0.f, 1e-6, "the pan is empty");
	EXPECT_NEAR(PlantSim::WeightGrams(Jar), 0.f, 1e-4, "and so is the jar");
}

SIM_TEST("an emptied jar clears the scale when the pan settles or seal is pressed, and then none of it can be sealed out of the next harvest")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	for (const bool bPressesSeal : { false, true })
	{
		const std::string How = bPressesSeal ? "seal pressed" : "pan settled";
		PlantSim::FBatch Jar = LastOfTheJar("VersionOne", 5.f);
		FRandom Random = SeededRandom(12);
		FPan Pan;
		EXPECT_TRUE(WeighOut(Pan, Jar, Rules, Eighth, 0.1f, Random) >= 0, How + ": an eighth is on the pan");
		const float OnThePan = Pan.TrueGrams;

		PlantSim::TakeGrams(Jar, 100.f); // the other player takes everything
		EXPECT_NEAR(PlantSim::WeightGrams(Jar), 0.f, 1e-6, How + ": the jar is empty");
		FBag Bag;
		if (bPressesSeal)
		{
			EXPECT_TRUE(!SealBag(Pan, Jar, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), How + ": nothing seals out of an empty jar");
		}
		else
		{
			EXPECT_NEAR(SettlePan(Pan, Jar), OnThePan, 1e-6, How + ": everything comes off the pan");
		}
		EXPECT_TRUE(Pan.TrueGrams == 0.f, How + ": the scale is empty too, no buds stay on it that are nowhere");

		// The next harvest goes into the same jar. Nobody has weighed any of it.
		Jar = LastOfTheJar("VersionOne", 12.f);
		EXPECT_TRUE(!SealBag(Pan, Jar, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), How + ": buds nobody weighed don't turn into a bag");
		EXPECT_NEAR(PlantSim::WeightGrams(Jar), 12.f, 1e-3, How + ": the new harvest is untouched");
		EXPECT_NEAR(Bag.TrueGrams, 0.f, 1e-6, How + ": and no bag was made");
	}
}

SIM_TEST("buds left on the pan while a burp or a day on the line dries the jar: the scale follows the water that left")
{
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	for (const bool bBurped : { false, true })
	{
		const std::string How = bBurped ? "the jar burped" : "a day on the line";
		PlantSim::FBatch Jar = LastOfTheJar("VersionOne", Eighth);
		if (bBurped)
		{
			// A day with the lid on first: a burp only lets out water the buds have had time to give up.
			PlantSim::MoveToJar(Jar, Plant);
			for (int Hour = 0; Hour < PlantSim::HoursPerDay; ++Hour)
			{
				PlantSim::AdvanceBatchGameHour(Jar, Plant, 1.f);
			}
		}
		FPan Pan;
		Pan.TrueGrams = PlantSim::WeightGrams(Jar); // the last eighth, all of it on the pan
		EXPECT_NEAR(ScaleReading(Pan.TrueGrams, 0.1f), Eighth, 1e-4, How + ": the scale reads 3.5");
		if (bBurped)
		{
			// The other player lifts the lid, as often as it takes for the scale to notice.
			for (int Burp = 0; Burp < 50 && PlantSim::WeightGrams(Jar) >= Eighth - 0.05f; ++Burp)
			{
				PlantSim::Burp(Jar, Plant);
			}
		}
		else
		{
			for (int Hour = 0; Hour < PlantSim::HoursPerDay; ++Hour)
			{
				PlantSim::AdvanceBatchGameHour(Jar, Plant, 1.f);
			}
		}
		const float Left = PlantSim::WeightGrams(Jar);
		EXPECT_LT(Left, Eighth - 0.05f, How + ": water left the buds, so they weigh less than the scale read");

		FPan Settled = Pan;
		EXPECT_NEAR(SettlePan(Settled, Jar), Eighth - Left, 1e-3, How + ": settling the pan takes off the weight of the water that left");
		EXPECT_NEAR(Settled.TrueGrams, Left, 1e-4, How + ": and leaves what the buds weigh now");

		FBag Bag;
		EXPECT_TRUE(!SealBag(Pan, Jar, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), How + ": a pan nobody settled doesn't seal at the old 3.5");
		EXPECT_NEAR(Pan.TrueGrams, Left, 1e-4, How + ": the refused seal settles it");
		EXPECT_TRUE(SealBag(Pan, Jar, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), How + ": the new reading can be sealed");
		EXPECT_NEAR(Bag.ShownGrams, ScaleReading(Left, 0.1f), 1e-4, How + ": at what the scale showed");
	}
}

SIM_TEST("settling the pan takes off only what the jar can't cover, and a pan that isn't a real number settles to empty")
{
	PlantSim::FBatch Jar = LastOfTheJar("VersionOne", 5.f);
	FPan Pan;
	Pan.TrueGrams = 3.5f;
	EXPECT_NEAR(SettlePan(Pan, Jar), 0.f, 1e-6, "a jar that covers the pan takes nothing off it");
	EXPECT_TRUE(Pan.TrueGrams == 3.5f, "and the pan is exactly as it was");
	const PlantSim::FBatch Before = Jar;
	PlantSim::TakeGrams(Jar, 3.f);
	EXPECT_NEAR(SettlePan(Pan, Jar), 1.5f, 1e-3, "with 2 g left in the jar, 1.5 g come off the pan");
	EXPECT_NEAR(Pan.TrueGrams, 2.f, 1e-3, "and 2 g stay on it");
	EXPECT_NEAR(GramsLeftOffPan(Jar, Pan), 0.f, 1e-4, "which is the whole jar");
	EXPECT_NEAR(PlantSim::WeightGrams(Jar), 2.f, 1e-3, "settling never changes the jar");
	EXPECT_NEAR(SettlePan(Pan, Jar), 0.f, 1e-6, "settling twice is settling once");

	PlantSim::TakeGrams(Jar, 100.f);
	EXPECT_NEAR(SettlePan(Pan, Jar), 2.f, 1e-3, "an empty jar clears the pan");
	EXPECT_TRUE(Pan.TrueGrams == 0.f, "to exactly nothing");

	for (const float Broken : { std::nanf(""), -1.f, -INFINITY, INFINITY })
	{
		FPan Odd;
		Odd.TrueGrams = Broken;
		const float CameOff = SettlePan(Odd, Before);
		EXPECT_TRUE(Odd.TrueGrams == 0.f, "a pan that is below zero, not a number or without end settles to empty");
		EXPECT_TRUE(CameOff == 0.f, "and nothing real came off it");
	}
}

SIM_TEST("a jar that shrinks by less than the scale can show still seals in one press, and so does a pan holding the whole jar")
{
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");

	// 3.52 g on the pan read 3.5. The jar shrinks to 3.48 g, which reads 3.5 as well.
	PlantSim::FBatch Jar = LastOfTheJar("VersionOne", 5.f);
	FPan Pan;
	Pan.TrueGrams = 3.52f;
	PlantSim::TakeGrams(Jar, PlantSim::WeightGrams(Jar) - 3.48f);
	FBag Bag;
	EXPECT_TRUE(SealBag(Pan, Jar, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), "the reading didn't change, so the bag seals");
	EXPECT_NEAR(Bag.TrueGrams, 3.48f, 1e-3, "with what is really there");
	EXPECT_NEAR(Bag.ShownGrams, Eighth, 1e-4, "labelled with what the scale read all along");
	EXPECT_TRUE(Bag.Verdict == EBagVerdict::Exact, "and exact, as the scale said");

	// Every bud of a jar on the pan: the jar covers the pan exactly, so nothing has to settle.
	for (const float ScaleStep : { 0.1f, 0.01f, 0.f })
	{
		PlantSim::FBatch Whole = LastOfTheJar("VersionOne", 12.f);
		FRandom Random = SeededRandom(13);
		FPan All;
		for (int Tap = 0; Tap < 1000; ++Tap)
		{
			AddToPan(All, Whole, Rules, EGrab::Handful, Random);
		}
		FBag Last;
		EXPECT_TRUE(SealBag(All, Whole, Plant, Weigh, 12.f, ScaleStep, 20.f, Last), "the whole jar seals in one press on a scale with step " + std::to_string(ScaleStep));
		EXPECT_NEAR(Last.TrueGrams, 12.f, 1e-3, "all 12 g of it");
		EXPECT_NEAR(PlantSim::WeightGrams(Whole), 0.f, 1e-4, "and the jar is empty");
	}
}

SIM_TEST("when the other player takes all that is off the pan, the pan still seals in one press, on a scale that shows every hair")
{
	// Taking grams out of a jar rounds, so the jar can end up a few millionths of a gram short
	// of the pan. That is no reason to refuse a seal, even on a scale that doesn't round at all.
	const FRules& Rules = RulesRow("VersionOne");
	const PlantSim::FRules& Plant = Plants().RulesRow("VersionOne");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	int Short = 0;
	int Tries = 0;
	for (const float JarGrams : { 5.f, 6.3f, 7.7f, 9.1f, 12.f })
	{
		const PlantSim::FBatch Full = LastOfTheJar("VersionOne", JarGrams);
		for (int Seed = 1; Seed <= 60; ++Seed)
		{
			PlantSim::FBatch Jar = Full;
			FRandom Random = SeededRandom(static_cast<std::uint32_t>(Seed));
			FPan Pan;
			if (WeighOut(Pan, Jar, Rules, Eighth, 0.1f, Random) < 0)
			{
				continue;
			}
			PlantSim::TakeGrams(Jar, GramsLeftOffPan(Jar, Pan)); // all the second player is allowed
			const float OnThePan = Pan.TrueGrams;
			const float InTheJar = PlantSim::WeightGrams(Jar);
			++Tries;
			Short += InTheJar < OnThePan ? 1 : 0;
			if (std::fabs(InTheJar - OnThePan) > 1e-4f)
			{
				EXPECT_NEAR(InTheJar, OnThePan, 1e-4, "the jar holds what is on the pan and nothing else");
				continue;
			}
			FBag Bag;
			const bool bSealed = SealBag(Pan, Jar, Plant, Weigh, Eighth, 0.f, 20.f, Bag);
			if (!bSealed || std::fabs(Bag.TrueGrams - OnThePan) > 1e-4f)
			{
				EXPECT_TRUE(bSealed, "the pan seals in one press: " + std::to_string(JarGrams) + " g jar, seed " + std::to_string(Seed) + ", pan "
					+ std::to_string(OnThePan) + " g, jar left " + std::to_string(InTheJar) + " g");
				EXPECT_NEAR(Bag.TrueGrams, OnThePan, 1e-4, "with everything that was on it");
			}
		}
	}
	EXPECT_GT(Tries, 200, "enough pans were weighed");
	EXPECT_GT(Short, 0, "and at least one jar was left a hair short of its pan, or this test checks nothing");
}

SIM_TEST("buds still wet from the harvest can't be bagged: they weigh four times as much, and the water isn't for sale")
{
	const PlantSim::FRules& Plant = Plants().RulesRow("Demo");
	const FStep& Weigh = RecipeRow("Bag_Zip").Steps[0];
	const float Eighth = OrderGrams("Eighth");
	PlantSim::FBatch Batch = GrowAndCut("ShortNotice", "Demo", 0.8f);
	const float Fresh = PlantSim::WeightGrams(Batch);

	int Hours = 0;
	for (; Hours < 60 * PlantSim::HoursPerDay && !PlantSim::GradeBatch(Batch, Plant).bReadyToSell; ++Hours)
	{
		const float Before = PlantSim::WeightGrams(Batch);
		FPan Pan;
		Pan.TrueGrams = Eighth;
		FBag Bag;
		EXPECT_TRUE(!SealBag(Pan, Batch, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), "too wet to bag after " + std::to_string(Hours) + " hours");
		EXPECT_TRUE(PlantSim::WeightGrams(Batch) == Before && Pan.TrueGrams == Eighth && Bag.TrueGrams == 0.f, "and nothing moved");
		PlantSim::AdvanceBatchGameHour(Batch, Plant, 1.f);
	}
	EXPECT_GT(Hours, 0, "the full demo's buds come off the plant wet");
	EXPECT_LT(PlantSim::WeightGrams(Batch), 0.35f * Fresh, "most of what was cut was water");

	FPan Pan;
	Pan.TrueGrams = Eighth;
	FBag Bag;
	EXPECT_TRUE(SealBag(Pan, Batch, Plant, Weigh, Eighth, 0.1f, 20.f, Bag), "dry enough to sell is dry enough to bag");
	EXPECT_NEAR(Bag.TrueGrams, Eighth, 1e-3, "a full bag");
}

SIM_TEST("taking buds off the pan makes it lighter by exactly what came off, down to an empty pan")
{
	const FRules& Rules = RulesRow("VersionOne");
	FRandom Random = SeededRandom(3);
	const PlantSim::FBatch Jar = LastOfTheJar("VersionOne", 5.f);
	FPan Pan;
	Pan.TrueGrams = 3.5f;
	for (const EGrab Grab : { EGrab::Crumb, EGrab::Pinch, EGrab::Handful })
	{
		const float Before = Pan.TrueGrams;
		const float Taken = TakeFromPan(Pan, Jar, Rules, Grab, Random);
		EXPECT_GT(Taken, 0.f, "something comes off");
		EXPECT_NEAR(Pan.TrueGrams, Before - Taken, 1e-5, "and the pan loses it");
	}
	const float Left = Pan.TrueGrams;
	float Off = 0.f;
	for (int Tap = 0; Tap < 20; ++Tap)
	{
		Off += TakeFromPan(Pan, Jar, Rules, EGrab::Handful, Random);
	}
	EXPECT_TRUE(Pan.TrueGrams == 0.f, "the pan ends empty");
	EXPECT_NEAR(Off, Left, 1e-5, "and gives back no more than it held");
}

SIM_TEST("the same seed gives the same grabs, each grab stays inside its variation, and the sizes never overlap")
{
	const FRules& Rules = RulesRow("VersionOne");
	const auto Smallest = [&Rules](float Average) { return Average * (1.f - Rules.GrabVariation); };
	const auto Largest = [&Rules](float Average) { return Average * (1.f + Rules.GrabVariation); };
	EXPECT_LT(Largest(Rules.CrumbGrams), Smallest(Rules.PinchGrams), "the biggest crumb is smaller than the smallest pinch");
	EXPECT_LT(Largest(Rules.PinchGrams), Smallest(Rules.HandfulGrams), "the biggest pinch is smaller than the smallest handful");
	const float Pocket = Gear("Scale_Pocket", "EffectAmount");
	EXPECT_LT(Largest(Rules.CrumbGrams), Pocket, "a crumb can't jump past the pocket scale's exact reading");

	FRandom First = SeededRandom(42);
	FRandom Second = SeededRandom(42);
	FRandom Other = SeededRandom(43);
	bool bDiffers = false;
	for (int Tap = 0; Tap < 1000; ++Tap)
	{
		for (const EGrab Grab : { EGrab::Handful, EGrab::Pinch, EGrab::Crumb })
		{
			const float Average = Grab == EGrab::Handful ? Rules.HandfulGrams
				: Grab == EGrab::Pinch                   ? Rules.PinchGrams
														 : Rules.CrumbGrams;
			const float Size = GrabSize(Rules, Grab, First);
			EXPECT_TRUE(Size == GrabSize(Rules, Grab, Second), "same seed, same grab");
			bDiffers = bDiffers || Size != GrabSize(Rules, Grab, Other);
			EXPECT_GE(Size, Smallest(Average) - 1e-6f, "a grab is never smaller than its variation allows");
			EXPECT_LE(Size, Largest(Average) + 1e-6f, "or bigger");
		}
	}
	EXPECT_TRUE(bDiffers, "another seed gives other grabs");
}

SIM_TEST("the smell-proof bag holds in more smell than the zip bag")
{
	const auto PackSmell = [](const char* Item)
	{
		const std::string Pack = SimTest::FCraftData::Text(Data().Items, Item, "BoughtAs");
		return SimTest::FCraftData::Number(Data().Equipment, Pack, "SmellReductionPercent");
	};
	EXPECT_GT(PackSmell("Baggie"), 0.f, "a zip baggie holds in a little");
	EXPECT_GT(PackSmell("MylarBag"), PackSmell("Baggie") + 30.f, "a smell-proof bag holds in a lot more");
}

// ---------------------------------------------------------------------------
// Later versions: the floorboard stash and the hot plate

SIM_TEST("version 2: a careful floorboard stash conceals better than a rushed one; levering too hard cracks the board but still builds it")
{
	const FRules& Rules = RulesRow("Demo");
	const FRecipe& Stash = RecipeRow("Build_FloorStash");
	const FCrafter Player;
	const float Careful[] = { 1.f, 0.98f };
	const float Rushed[] = { 1.05f, 0.7f };
	const float Forced[] = { 1.6f, 0.98f };
	const FCraftResult Good = Craft(Stash, Rules, Player, Careful, 2, 0.f);
	const FCraftResult Quick = Craft(Stash, Rules, Player, Rushed, 2, 0.f);
	const FCraftResult Cracked = Craft(Stash, Rules, Player, Forced, 2, 0.f);
	EXPECT_GT(Good.Finish, Quick.Finish + 0.2f, "care shows in the finish");
	EXPECT_TRUE(!Good.bHazard && !Quick.bHazard, "neither cracks the board");
	EXPECT_TRUE(Cracked.bHazard && !Cracked.bRuined, "levering too hard cracks the board, loudly, but the stash is built");
	EXPECT_TRUE(Data().Recipes.at("Build_FloorStash").Hazards[0] == "LoudWork", "the crack is a LoudWork heat event");
	EXPECT_LT(Cracked.Finish, Good.Finish, "and the crack costs finish");
	EXPECT_GT(Cracked.OutputAmount, 0.f, "a cracked board still makes a stash");

	const float BestConcealment = Gear("Stash_Floorboard", "EffectAmount");
	EXPECT_GT(BestConcealment, 0.f, "the stash row has a best concealment");
	EXPECT_LT(BestConcealment, 100.f, "but a floorboard is never invisible");
	EXPECT_GT(Gear("Stash_Floorboard", "SizeLiters"), 0.f, "the stash holds something");
}

SIM_TEST("version 5: a meal taken off the heat in time is eaten; a burnt one is lost and sets off the smoke alarm")
{
	const FRules& Rules = RulesRow("Demo");
	const FRecipe& Noodles = RecipeRow("Cook_Noodles");
	const FCrafter Player;
	const float OnTime[] = { Noodles.Steps[0].Target };
	const float Undercooked[] = { Noodles.Steps[0].Target - Noodles.Steps[0].Window };
	const float Burnt[] = { Noodles.Steps[0].Target + Noodles.Steps[0].HazardBeyond + 1.f };
	const FCraftResult Eaten = Craft(Noodles, Rules, Player, OnTime, 1, 0.f);
	const FCraftResult Raw = Craft(Noodles, Rules, Player, Undercooked, 1, 0.f);
	const FCraftResult Smoke = Craft(Noodles, Rules, Player, Burnt, 1, 0.f);
	EXPECT_TRUE(Eaten.OutputAmount > 0.f && !Eaten.bHazard, "on time: a meal");
	EXPECT_TRUE(!Raw.bHazard && Raw.OutputAmount > 0.f, "too early is a poor meal, never a fire");
	EXPECT_TRUE(Smoke.bHazard && Smoke.bRuined, "too long: burnt");
	EXPECT_NEAR(Smoke.OutputAmount, 0.f, 1e-6, "a burnt meal is lost");
	EXPECT_NEAR(Smoke.Finish, 0.f, 1e-6, "and has no finish");
	EXPECT_TRUE(Data().Recipes.at("Cook_Noodles").Hazards[0] == "SmokeAlarm", "the smoke is a SmokeAlarm heat event");
	EXPECT_TRUE(Noodles.Skill == ESkill::None && Eaten.XpGained == 0.f, "meals train no skill");
}

// ---------------------------------------------------------------------------
// Every recipe, and broken input

SIM_TEST("a craft can't start without knowing the recipe, away from the station, without the tool, without enough inputs or without an order to weigh to")
{
	const FRecipe& Bag = RecipeRow("Bag_Zip");
	FCraftContext Ready;
	Ready.bKnowsRecipe = true;
	Ready.bAtStation = true;
	Ready.bHasTool = true;
	Ready.InputsOnHand[0] = 20.f; // grams of buds
	Ready.InputsOnHand[1] = 100.f; // baggies
	Ready.OrderGrams = 3.5f;
	EXPECT_TRUE(CheckCanCraft(Bag, Ready) == ECraftCheck::Ok, "everything to hand");

	FCraftContext Check;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::NotLearned, "a recipe nobody taught them, before anything else that is missing");
	Check = Ready;
	Check.bAtStation = false;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::NotAtStation, "away from the table");
	Check = Ready;
	Check.bHasTool = false;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::NoTool, "no scale");
	Check = Ready;
	Check.InputsOnHand[1] = 0.f;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::MissingInput, "no baggies left");
	Check = Ready;
	Check.InputsOnHand[0] = 3.5f;
	Check.InputsOnHand[1] = 1.f;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::Ok, "exactly enough buds and the last baggie will do");
	Check = Ready;
	Check.InputsOnHand[0] = 3.f;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::MissingInput, "too few buds for the order");
	Check = Ready;
	Check.OrderGrams = 0.f;
	EXPECT_TRUE(CheckCanCraft(Bag, Check) == ECraftCheck::NoOrder, "no order to weigh to");
	EXPECT_TRUE(CheckCanCraft(RecipeRow("Trim_Hand"), Check) == ECraftCheck::Ok, "trimming weighs nothing, so it needs no order");
	EXPECT_TRUE(CheckCanCraft(FRecipe{}, Ready) == ECraftCheck::NoSteps, "a recipe with no steps");
	EXPECT_NEAR(InputNeeded(Bag, 0, 7.f), 7.f, 1e-6, "the weighed input needs the order's grams");
	EXPECT_NEAR(InputNeeded(Bag, 1, 7.f), 1.f, 1e-6, "one baggie per bag");
}

SIM_TEST("every recipe in the tables can be made perfectly: perfect hands give finish 1, no hazard and an output")
{
	const FRules& Rules = RulesRow("Demo");
	for (const std::string& Name : Data().RecipeOrder)
	{
		const FRecipe& Recipe = Data().Recipe(Name);
		const float Order = WeighsToOrder(Recipe) ? 3.5f : 0.f;
		float Values[MaxSteps] = {};
		for (int Index = 0; Index < Recipe.StepCount; ++Index)
		{
			Values[Index] = TargetFor(Recipe.Steps[Index], Order);
		}
		const FCraftResult Result = Craft(Recipe, Rules, FCrafter{}, Values, Recipe.StepCount, Order);
		EXPECT_NEAR(Result.Finish, 1.f, 1e-6, Name + ": perfect finish");
		EXPECT_TRUE(!Result.bHazard, Name + ": no hazard");
		const bool bOutputFromElsewhere = Recipe.OutputAmount == 0.f;
		EXPECT_TRUE(bOutputFromElsewhere || Result.OutputAmount > 0.f, Name + ": makes its output");
		EXPECT_TRUE(Result.WorkMinutes > 0.f, Name + ": takes some time");
	}
}

SIM_TEST("nonsense values can't crash the crafting model or produce broken numbers")
{
	const float Nan = std::nanf("");
	const float Inf = INFINITY;
	const float Weird[] = { Nan, Inf, -Inf, -5.f, 1e30f, 0.f };
	const FRules Empty{};
	const FRules& Demo = RulesRow("Demo");
	FCrafter Broken;
	Broken.Steadiness = Nan;
	Broken.SkillXp[1] = Nan;
	for (const std::string& Name : Data().RecipeOrder)
	{
		const FRecipe& Recipe = Data().Recipe(Name);
		for (float Value : Weird)
		{
			const float Values[MaxSteps] = { Value, Value, Value, Value };
			for (const FRules* Rules : { &Empty, &Demo })
			{
				for (const FCrafter& Crafter : { Broken, FCrafter{} })
				{
					// The odd value is also how much of its job the tool still does.
					const FCraftResult Result = Craft(Recipe, *Rules, Crafter, Values, MaxSteps, Value, Value);
					const float Numbers[] = { Result.ProcessScore, Result.Finish, Result.OutputAmount, Result.WorkMinutes, Result.XpGained };
					for (float Number : Numbers)
					{
						EXPECT_TRUE(Finite(Number), Name + ": a finite result");
					}
					EXPECT_TRUE(Result.Finish >= 0.f && Result.Finish <= 1.f, Name + ": finish stays from 0 to 1");
				}
			}
		}
	}
	FRandom Random = SeededRandom(0);
	FPan Pan;
	PlantSim::FBatch Batch;
	Batch.DryGrams = Nan;
	EXPECT_TRUE(AddToPan(Pan, Batch, Empty, EGrab::Handful, Random) == 0.f, "nothing comes from a broken batch or rules");
	EXPECT_TRUE(Finite(ScaleReading(Nan, 0.1f)) && Finite(ScaleReading(3.5f, Nan)), "the scale never shows a broken number");
	EXPECT_TRUE(SkillLevel(Empty, Nan) == 0, "broken practice is level 0");
	EXPECT_TRUE(Finite(NextUnit(Random)), "the random numbers stay finite");
}

SIM_TEST("a grab on or off the pan, or a reading, settles the pan first when the jar has dried under it")
{
	const FRules& Rules = RulesRow("VersionOne");
	PlantSim::FBatch Jar = LastOfTheJar("VersionOne", 3.f); // the pan was weighed when it held more
	FRandom Random = SeededRandom(5);
	const float Have = PlantSim::WeightGrams(Jar);

	FPan Adding;
	Adding.TrueGrams = Have + 1.f;
	EXPECT_NEAR(AddToPan(Adding, Jar, Rules, EGrab::Pinch, Random), 0.f, 1e-6, "nothing left to add");
	EXPECT_NEAR(Adding.TrueGrams, Have, 1e-5, "adding: the pan holds no more than the jar");

	FPan Taking;
	Taking.TrueGrams = Have + 1.f;
	const float Taken = TakeFromPan(Taking, Jar, Rules, EGrab::Crumb, Random);
	EXPECT_NEAR(Taking.TrueGrams, Have - Taken, 1e-5, "taking: off what is really there");

	FPan Reading;
	Reading.TrueGrams = Have + 1.f;
	EXPECT_NEAR(ReadPan(Reading, Jar, 0.1f), ScaleReading(Have, 0.1f), 1e-6, "reading: what is really there");
	EXPECT_NEAR(Reading.TrueGrams, Have, 1e-5, "and the pan is settled");
}
