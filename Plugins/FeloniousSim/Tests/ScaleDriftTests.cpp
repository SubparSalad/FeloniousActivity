// Scales that drift with the days they are used, and the calibration weight that sets them
// right (C19). Demo version 4. Run with: bash Tools/test-sim.sh
//
// Most checks read their numbers from the data tables, so retuning a number only fails a
// test when it breaks a promise of the design: a drifted scale makes light bags that read
// exact, a calibration brings exact bags back, the jeweler's scale stays true through a
// whole demo, and versions one to three never notice any of it.

#include "CraftData.h"
#include "EconomyData.h"
#include "GearData.h"
#include "PlantData.h"
#include "RecipeLearningData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Gear/GearModel.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <utility>
#include <vector>

using namespace GearSim;

namespace
{
	constexpr int FirstVersion = 4; // the demo version scales start to drift in
	constexpr int DemoDays = 14;    // the full demo

	const char* const Pocket = "Scale_Pocket";
	const char* const Jeweler = "Scale_Jeweler";
	const char* const TheWeight = "Weight_Calibration";

	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(DataFolder());
		return Loaded;
	}

	const SimTest::FGearData& Gears()
	{
		static const SimTest::FGearData Loaded = SimTest::LoadGearData(DataFolder());
		return Loaded;
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded;
	}

	// The regulars and bag sizes of demo version 4.
	const EconomySim::FSetup& Selling()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(DataFolder(), "FullDemo", FirstVersion);
		return Loaded.Setup;
	}

	CraftSim::FRules DemoRules()
	{
		return Crafts().RulesFor("Demo", "Demo");
	}

	float Shop(const std::string& Row, const std::string& Column)
	{
		return SimTest::FCraftData::Number(Crafts().Equipment, Row, Column);
	}

	float Step(const char* Scale)
	{
		return Shop(Scale, "EffectAmount");
	}

	float OrderGrams(const char* Size)
	{
		return SimTest::FCraftData::Number(Crafts().PackageSizes, Size, "Grams");
	}

	// A scale with round numbers: four more days of use take it to its worst, 0.4 g too much.
	FWear TestScale()
	{
		FWear Wear;
		Wear.WearsBy = EWearsBy::DaysUsed;
		Wear.Life = 4.f;
		Wear.DriftGrams = 0.4f;
		Wear.SignsFrom = 0.5f;
		Wear.RepairsTo = 1.f;
		return Wear;
	}

	// A scale that weighed something on each of this many days, from the first day it was owned.
	FGear UsedFor(const FWear& Wear, int Days)
	{
		FGear Scale;
		for (int Day = 1; Day <= Days; ++Day)
		{
			UseOn(Scale, Wear, Day);
		}
		return Scale;
	}

	FGear WornOut(const FWear& Wear)
	{
		return UsedFor(Wear, 1000);
	}

	// One bag from a careful player: handfuls, pinches, then crumbs until the scale reads the order.
	CraftSim::FBag Weigh(const char* Scale, float DriftGrams, float Target, std::uint32_t Seed)
	{
		using namespace CraftSim;
		const FRules Rules = DemoRules();
		PlantSim::FBatch Batch;
		Batch.DryGrams = 60.f;
		Batch.PotencyPercent = 18.f;
		FRandom Random = SeededRandom(Seed);
		FPan Pan;
		for (int Tap = 0; Tap < 400; ++Tap)
		{
			const float Reading = ScaleReading(Pan.TrueGrams, Step(Scale), DriftGrams);
			if (std::fabs(Reading - Target) < 0.5f * Step(Scale))
			{
				break;
			}
			if (Reading < Target - 1.5f * Rules.HandfulGrams)
			{
				AddToPan(Pan, Batch, Rules, EGrab::Handful, Random);
			}
			else if (Reading < Target - 1.5f * Rules.PinchGrams)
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
		FBag Bag;
		EXPECT_TRUE(SealBag(Pan, Batch, Plants().RulesRow("Demo"), Crafts().Recipe("Bag_Zip").Steps[0], Target, Step(Scale), 20.f, Bag, DriftGrams),
			"the bag seals");
		return Bag;
	}

	// Calibrating, through the crafting model. OnThePan is what is on the pan, in grams: the weight, and anything left beside it.
	CraftSim::FCraftResult Calibrate(const std::string& Recipe, float OnThePan)
	{
		return CraftSim::Craft(Crafts().Recipe(Recipe), DemoRules(), CraftSim::FCrafter{}, &OnThePan, 1, 0.f);
	}

	// Every scale that drifts, with the recipe that sets it right: recipe row, and the scale.
	std::vector<std::pair<std::string, std::string>> Calibrations()
	{
		std::vector<std::pair<std::string, std::string>> Out;
		for (const std::string& Name : Crafts().RecipeOrder)
		{
			const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Name);
			if (Row.Family == "Repair" && Gears().In(Row.Output, 6).DriftGrams > 0.f)
			{
				Out.push_back({ Name, Row.Output });
			}
		}
		return Out;
	}

	// A regular at the door is handed a bag for an order of this size, at a price nobody argues with.
	struct FAtTheDoor
	{
		EconomySim::EOfferResult Result = EconomySim::EOfferResult::NotAtDoor;
		EconomySim::ELine BagLine = EconomySim::ELine::None; // what they say about the weight
	};

	FAtTheDoor Hand(int Customer, int Package, const CraftSim::FBag& Bag)
	{
		EconomySim::FEvents Events;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Selling(), 7 * 60, 1, Events);
		EconomySim::SetPricePerGram(Economy, Selling(), Selling().Rules.PlayerMinPricePerGram);
		EconomySim::FOrder Order;
		Order.Id = 900;
		Order.Customer = Customer;
		Order.Package = Package;
		Order.Status = EconomySim::EOrderStatus::AtDoor;
		Order.VisitMinute = Economy.Minute;
		Order.LeaveMinute = Economy.Minute + 60;
		Economy.Orders = { Order };
		Events.clear();
		EconomySim::FBag Handed;
		Handed.Grams = Bag.TrueGrams;
		FAtTheDoor Out;
		Out.Result = EconomySim::OfferBag(Economy, Selling(), Order.Id, Handed, Events);
		for (const EconomySim::FEvent& Event : Events)
		{
			if (Event.Type == EconomySim::EEventType::SaleCompleted)
			{
				Out.BagLine = Event.BagLine;
			}
		}
		return Out;
	}

	// How many of these bags a regular says are light. Every one of them has to sell.
	int LightRemarks(int Customer, const char* Scale, float DriftGrams, int Bags)
	{
		const EconomySim::FCustomer& Row = Selling().Customers[static_cast<std::size_t>(Customer)];
		const float Target = Selling().PackageSizes[static_cast<std::size_t>(Row.UsualOrder)].Grams;
		int Remarks = 0;
		for (int Seed = 1; Seed <= Bags; ++Seed)
		{
			const FAtTheDoor Door = Hand(Customer, Row.UsualOrder, Weigh(Scale, DriftGrams, Target, static_cast<std::uint32_t>(Seed)));
			EXPECT_TRUE(Door.Result == EconomySim::EOfferResult::Sold, Row.Name + " takes a bag that is " + SimTest::Num(DriftGrams) + " g off");
			EXPECT_TRUE(Door.BagLine != EconomySim::ELine::HeavyBag, Row.Name + " never calls it heavy");
			Remarks += Door.BagLine == EconomySim::ELine::LightBag ? 1 : 0;
		}
		return Remarks;
	}

	bool SameBits(float A, float B)
	{
		return std::memcmp(&A, &B, sizeof(float)) == 0;
	}
}

// ---------------------------------------------------------------------------
// The reading

SIM_TEST("scales: one that has drifted shows the true weight plus the drift, to its own step, and an empty pan still reads zero")
{
	using CraftSim::ScaleReading;
	EXPECT_NEAR(ScaleReading(3.3f, 0.1f, 0.2f), 3.5, 1e-5, "3.3 g reads as 3.5");
	EXPECT_NEAR(ScaleReading(3.27f, 0.1f, 0.2f), 3.5, 1e-5, "and so does 3.27: 3.47, to the nearest tenth");
	EXPECT_NEAR(ScaleReading(3.3f, 0.1f, 0.07f), 3.4, 1e-5, "3.37 g is still shown in whole tenths, as 3.4");
	EXPECT_NEAR(ScaleReading(3.27f, 0.01f, 0.2f), 3.47, 1e-5, "a finer scale shows more of it");
	EXPECT_NEAR(ScaleReading(3.3f, 0.f, 0.2f), 3.5, 1e-5, "with no step it shows everything");
	EXPECT_TRUE(ScaleReading(0.f, 0.1f, 0.4f) == 0.f, "it zeroes itself, so an empty pan gives nothing away");
	EXPECT_NEAR(ScaleReading(3.5f, 0.1f, -0.2f), 3.3, 1e-5, "one that reads low would work the same way");
	EXPECT_TRUE(ScaleReading(0.1f, 0.1f, -0.4f) == 0.f, "and never shows less than nothing");
}

SIM_TEST("scales: a bag sealed on a drifted scale remembers what it read and what is really in it, and is honestly light")
{
	PlantSim::FBatch Batch;
	Batch.DryGrams = 20.f;
	CraftSim::FPan Pan;
	Pan.TrueGrams = 3.3f;
	CraftSim::FBag Bag;
	EXPECT_TRUE(CraftSim::SealBag(Pan, Batch, Plants().RulesRow("Demo"), Crafts().Recipe("Bag_Zip").Steps[0], 3.5f, 0.1f, 20.f, Bag, 0.2f), "it seals");
	EXPECT_NEAR(Bag.ShownGrams, 3.5, 1e-5, "the scale said an eighth");
	EXPECT_NEAR(Bag.TrueGrams, 3.3, 1e-5, "it isn't one");
	EXPECT_NEAR(Bag.Quality.WeightGrams, 3.3, 1e-5, "and the report card says so too");
	EXPECT_TRUE(Bag.Verdict == CraftSim::EBagVerdict::Light, "a scale can't make a light bag exact");
}

SIM_TEST("scales: one that hasn't drifted reads what it always did, to the last bit")
{
	CraftSim::FRandom Random = CraftSim::SeededRandom(19);
	for (int Try = 0; Try < 20000; ++Try)
	{
		const float Grams = 30.f * CraftSim::NextUnit(Random);
		for (const float ScaleStep : { 0.1f, 0.01f })
		{
			const float Plain = Grams > 0.f ? std::round(Grams / ScaleStep) * ScaleStep : 0.f;
			EXPECT_TRUE(SameBits(CraftSim::ScaleReading(Grams, ScaleStep), Plain) && SameBits(CraftSim::ScaleReading(Grams, ScaleStep, 0.f), Plain),
				SimTest::Num(Grams) + " g");
		}
	}
}

// ---------------------------------------------------------------------------
// Drifting

SIM_TEST("scales: one drifts a little with every day it is used, however many bags that day, and stops at its worst")
{
	const FWear Wear = TestScale();
	FGear Scale;
	for (int Bag = 0; Bag < 100; ++Bag)
	{
		UseOn(Scale, Wear, 1);
	}
	EXPECT_TRUE(ScaleDrift(Scale, Wear) == 0.f, "a hundred bags on the first day, and it still reads true");
	for (int Bag = 0; Bag < 100; ++Bag)
	{
		UseOn(Scale, Wear, 2);
	}
	EXPECT_NEAR(ScaleDrift(Scale, Wear), 0.1, 1e-6, "the second day costs one day's drift, and only once");
	UseOn(Scale, Wear, 9);
	EXPECT_NEAR(ScaleDrift(Scale, Wear), 0.2, 1e-6, "a week in the drawer costs nothing: it's the days of use that count");
	EXPECT_TRUE(Run(Scale, Wear, 1e5f) == 0 && Use(Scale, Wear, 1000) == 0, "it wears by nothing else");
	EXPECT_NEAR(ScaleDrift(Scale, Wear), 0.2, 1e-6, "not by hours, and not by uses");
	EXPECT_NEAR(ScaleDrift(WornOut(Wear), Wear), 0.4, 1e-6, "a thousand days of use, and it's as bad as it gets");
	EXPECT_TRUE(!HasFailed(WornOut(Wear), Wear) && EffectShare(WornOut(Wear), Wear) == 1.f, "it never quits, and reads as finely as ever");
}

SIM_TEST("scales: a fan or a pair of scissors doesn't wear by the days it is used, and nothing but a scale drifts")
{
	FWear Fan;
	Fan.Life = 5.f;
	Fan.WornShare = 0.5f;
	FWear Scissors = Fan;
	Scissors.WearsBy = EWearsBy::Uses;
	for (const FWear& Wear : { Fan, Scissors })
	{
		FGear Piece;
		for (int Day = 1; Day <= 20; ++Day)
		{
			EXPECT_TRUE(UseOn(Piece, Wear, Day) == 0, "nothing to report");
		}
		EXPECT_TRUE(Piece == FGear{}, "twenty days of use leave no mark");
		Piece.Condition = 0.f;
		EXPECT_TRUE(ScaleDrift(Piece, Wear) == 0.f, "and worn out, it still weighs nothing wrong");
	}
}

SIM_TEST("scales: a calibration holds for the rest of that day, and one done the evening before for all of the next")
{
	const FWear Wear = TestScale();
	CraftSim::FCraftResult Perfect;
	Perfect.Finish = 1.f;
	// Calibrated in the morning, then a day of bags.
	FGear Morning = WornOut(Wear);
	EXPECT_TRUE(Repair(Morning, Wear, Perfect), "the calibration takes");
	UseOn(Morning, Wear, 1001);
	UseOn(Morning, Wear, 1001);
	EXPECT_TRUE(ScaleDrift(Morning, Wear) == 0.f, "true all day");
	UseOn(Morning, Wear, 1002);
	EXPECT_NEAR(ScaleDrift(Morning, Wear), 0.1, 1e-6, "and a day's drift off the next");
	// A day of bags, then calibrated last thing at night.
	FGear Evening = UsedFor(Wear, 9);
	EXPECT_TRUE(Repair(Evening, Wear, Perfect), "the calibration takes");
	UseOn(Evening, Wear, 10);
	EXPECT_TRUE(ScaleDrift(Evening, Wear) == 0.f, "the next day's bags are weighed true");
	UseOn(Evening, Wear, 11);
	EXPECT_NEAR(ScaleDrift(Evening, Wear), 0.1, 1e-6, "and the day after that it starts again");
}

// ---------------------------------------------------------------------------
// The data

SIM_TEST("scales: a wear row that could never drift the way the game uses it is reported")
{
	int Problems = 0;
	const auto Count = [&Problems](const char*, const char*) { ++Problems; };
	EXPECT_TRUE(ValidateWear(TestScale(), Count) == 0, "a sound scale passes, though it does all of its job to the end");
	FWear ByHours = TestScale();
	ByHours.WearsBy = EWearsBy::Days;
	EXPECT_TRUE(ValidateWear(ByHours, Count) == 1, "a scale isn't switched on, so running days never pass for it");
	FWear Heavy = TestScale();
	Heavy.DriftGrams = 40.f;
	EXPECT_TRUE(ValidateWear(Heavy, Count) == 1, "forty grams is a typing mistake");
}

SIM_TEST("scales: a drifted pocket scale makes light bags that read exact, and calibrating it brings exact bags back")
{
	const FWear Wear = Gears().In(Pocket, FirstVersion);
	FGear Scale = WornOut(Wear);
	const float Drift = ScaleDrift(Scale, Wear);
	EXPECT_GT(Drift, 0.f, "it has drifted");
	constexpr int Bags = 100;
	const auto CountBags = [&Scale, &Wear](const char* Size, int& OutReadRight, int& OutExact, int& OutLight)
	{
		OutReadRight = OutExact = OutLight = 0;
		const float Order = OrderGrams(Size);
		for (int Seed = 1; Seed <= Bags; ++Seed)
		{
			const CraftSim::FBag Bag = Weigh(Pocket, ScaleDrift(Scale, Wear), Order, static_cast<std::uint32_t>(Seed));
			OutReadRight += std::fabs(Bag.ShownGrams - Order) < 0.01f ? 1 : 0;
			OutExact += Bag.Verdict == CraftSim::EBagVerdict::Exact ? 1 : 0;
			OutLight += Bag.Verdict == CraftSim::EBagVerdict::Light && Bag.TrueGrams < Order - 0.5f * ScaleDrift(Scale, Wear) ? 1 : 0;
		}
	};
	int ReadRight = 0, Exact = 0, Light = 0;
	for (const char* Size : { "Gram", "Eighth", "Quarter" })
	{
		CountBags(Size, ReadRight, Exact, Light);
		EXPECT_TRUE(ReadRight == Bags, std::string(Size) + ": every bag reads exact");
		EXPECT_TRUE(Light == Bags && Exact == 0, std::string(Size) + ": and every one of them is light");
	}

	const float Reading = CraftSim::ScaleReading(Crafts().Recipe("Calibrate_Scale").Steps[0].Target, Step(Pocket), Drift);
	EXPECT_NEAR(Reading - Crafts().Recipe("Calibrate_Scale").Steps[0].Target, Drift, 0.051, "the calibration weight on the pan shows how far off it is");
	EXPECT_TRUE(Repair(Scale, Wear, Calibrate("Calibrate_Scale", Crafts().Recipe("Calibrate_Scale").Steps[0].Target)), "the calibration takes");
	EXPECT_TRUE(ScaleDrift(Scale, Wear) == 0.f, "and sets the drift back to zero");
	for (const char* Size : { "Gram", "Eighth", "Quarter" })
	{
		CountBags(Size, ReadRight, Exact, Light);
		EXPECT_TRUE(ReadRight == Bags && Exact == Bags, std::string(Size) + ": every bag reads exact, and is");
	}
}

SIM_TEST("scales: every regular notices the bags of a worn-out pocket scale, nobody refuses one, and after a calibration nobody says a word")
{
	const FWear Wear = Gears().In(Pocket, FirstVersion);
	const float Worst = ScaleDrift(WornOut(Wear), Wear);
	constexpr int Bags = 40;
	int Noticing = 0;
	for (int Customer = 0; Customer < static_cast<int>(Selling().Customers.size()); ++Customer)
	{
		const EconomySim::FCustomer& Row = Selling().Customers[static_cast<std::size_t>(Customer)];
		const int Remarks = LightRemarks(Customer, Pocket, Worst, Bags);
		if (Row.LightBagToleranceGrams < 1.f) // the undercover buyer isn't there for the weight
		{
			EXPECT_GT(Remarks, Bags / 2, Row.Name + " says something about most of them");
			++Noticing;
		}
		EXPECT_TRUE(LightRemarks(Customer, Pocket, 0.f, Bags) == 0, Row.Name + " has nothing to say about a true scale");
	}
	EXPECT_GE(Noticing, 3, "the regulars of version one at least");
	for (int Package = 0; Package < static_cast<int>(Selling().PackageSizes.size()); ++Package)
	{
		for (int Seed = 1; Seed <= Bags; ++Seed)
		{
			const EconomySim::FPackageSize& Size = Selling().PackageSizes[static_cast<std::size_t>(Package)];
			EXPECT_TRUE(Hand(0, Package, Weigh(Pocket, Worst, Size.Grams, static_cast<std::uint32_t>(Seed))).Result != EconomySim::EOfferResult::BagTooLight,
				SimTest::Num(Size.Grams) + " g: a bag that read right is never turned away as the wrong size");
		}
	}
}

SIM_TEST("scales: the pocket scale gives fair warning: it shows signs before the first regular notices, and the first days are fine")
{
	const FWear Wear = Gears().In(Pocket, FirstVersion);
	constexpr int Bags = 40;
	FGear Scale;
	int SignsOn = 0;
	int NoticedOn = 0;
	for (int Day = 1; Day <= DemoDays && NoticedOn == 0; ++Day)
	{
		const std::uint32_t Happened = UseOn(Scale, Wear, Day);
		EXPECT_TRUE((Happened & Event::Failed) == 0, "a scale never quits");
		if ((Happened & Event::ShowsSigns) != 0)
		{
			EXPECT_TRUE(SignsOn == 0, "the signs start once");
			SignsOn = Day;
		}
		for (int Customer = 0; Customer < static_cast<int>(Selling().Customers.size()); ++Customer)
		{
			NoticedOn = NoticedOn == 0 && LightRemarks(Customer, Pocket, ScaleDrift(Scale, Wear), Bags) > 0 ? Day : NoticedOn;
		}
	}
	EXPECT_GT(NoticedOn, 3, "a new scale is good for a few days of use");
	EXPECT_TRUE(NoticedOn > 0, "and somebody notices before a demo of daily use is over");
	EXPECT_TRUE(SignsOn > 0 && SignsOn < NoticedOn, "looking at it gives it away before a customer does");
	std::printf("    used every day, the pocket scale shows signs on day %d and the first regular notices on day %d\n", SignsOn, NoticedOn);
}

SIM_TEST("scales: the jeweler's scale drifts less, and a bag that reads right on it stays exact through a whole demo of daily use")
{
	const FWear PocketWear = Gears().In(Pocket, FirstVersion);
	const FWear JewelerWear = Gears().In(Jeweler, FirstVersion);
	for (int Days = 2; Days <= 60; ++Days)
	{
		EXPECT_LT(ScaleDrift(UsedFor(JewelerWear, Days), JewelerWear), ScaleDrift(UsedFor(PocketWear, Days), PocketWear),
			"after " + std::to_string(Days) + " days of use");
	}
	const FGear Scale = UsedFor(JewelerWear, DemoDays);
	EXPECT_GT(ScaleDrift(Scale, JewelerWear), 0.f, "it does drift");
	for (const char* Size : { "Gram", "Eighth", "Quarter" })
	{
		for (int Seed = 1; Seed <= 100; ++Seed)
		{
			EXPECT_TRUE(Weigh(Jeweler, ScaleDrift(Scale, JewelerWear), OrderGrams(Size), static_cast<std::uint32_t>(Seed)).Verdict == CraftSim::EBagVerdict::Exact,
				std::string(Size) + ": still exact on the demo's last day");
		}
	}
	const float ExactBand = Crafts().Recipe("Bag_Zip").Steps[0].PerfectBand;
	EXPECT_GT(ScaleDrift(WornOut(JewelerWear), JewelerWear), ExactBand, "in a longer game even this one needs the weight one day");
}

SIM_TEST("scales: calibrating is one step with the weight on a clear pan, it uses nothing up, and buds left beside the weight spoil it")
{
	const auto All = Calibrations();
	EXPECT_TRUE(All.size() == 2, "the pocket scale and the jeweler's scale can both be calibrated");
	EXPECT_TRUE(Crafts().Recipes.count("Calibrate_Scale") == 1 && Crafts().Recipes.at("Calibrate_Scale").Output == Pocket, "Calibrate_Scale is the pocket scale's");
	EXPECT_LT(Shop(TheWeight, "PriceUSD"), Shop(Jeweler, "PriceUSD"), "the weight costs less than a better scale: pay in attention or in money");
	EXPECT_GT(Shop(TheWeight, "PriceUSD"), 0.f, "but it isn't free");
	for (const auto& [Name, Scale] : All)
	{
		const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Name);
		EXPECT_TRUE(Row.Inputs[0] == Scale && Row.Inputs[1] == "None", Name + ": the same scale comes back, and nothing is used up");
		EXPECT_TRUE(Row.Tool == TheWeight, Name + " takes the calibration weight");
		EXPECT_TRUE(Row.Recipe.StepCount == 1 && Row.Recipe.Steps[0].Control == CraftSim::EControl::Weight && Row.Recipe.Steps[0].HazardBeyond == 0.f,
			Name + ": one step, a measurement, and nothing can go wrong");
		EXPECT_LE(Row.Recipe.WorkMinutes, Crafts().Recipe("Bag_Zip").WorkMinutes, Name + " takes no longer than bagging an order");

		CraftSim::FCraftContext AtTheTable;
		AtTheTable.bAtStation = AtTheTable.bHasTool = true;
		AtTheTable.InputsOnHand[0] = 1.f;
		AtTheTable.bKnowsRecipe = CraftSim::Knows({}, SimTest::LoadLearningData(DataFolder()).In(FirstVersion), Name.c_str());
		EXPECT_TRUE(CraftSim::CheckCanCraft(Row.Recipe, AtTheTable) == CraftSim::ECraftCheck::Ok, Name + " needs no order and no lesson to start");
		AtTheTable.bHasTool = false;
		EXPECT_TRUE(CraftSim::CheckCanCraft(Row.Recipe, AtTheTable) == CraftSim::ECraftCheck::NoTool, Name + " can't be done without the weight");

		const FWear Wear = Gears().In(Scale, FirstVersion);
		const float Weight = Row.Recipe.Steps[0].Target;
		const float Worst = ScaleDrift(WornOut(Wear), Wear);
		FGear Spoiled = WornOut(Wear);
		EXPECT_TRUE(Repair(Spoiled, Wear, Calibrate(Name, Weight + 0.2f)), Name + ": a crumb left on the pan still helps");
		EXPECT_TRUE(ScaleDrift(Spoiled, Wear) > 0.f && ScaleDrift(Spoiled, Wear) < Worst, "but it doesn't set the scale true");
		for (const float OnThePan : { 0.f, 0.5f * Weight, Weight + 5.f })
		{
			FGear Unchanged = WornOut(Wear);
			EXPECT_TRUE(!Repair(Unchanged, Wear, Calibrate(Name, OnThePan)) && ScaleDrift(Unchanged, Wear) == Worst,
				Name + ": " + SimTest::Num(OnThePan) + " g on the pan calibrates nothing");
		}
		FGear True;
		UseOn(True, Wear, 1);
		EXPECT_TRUE(!Repair(True, Wear, Calibrate(Name, Weight)), Name + ": a scale that reads true can't be calibrated for practice");
	}
}

SIM_TEST("scales: before demo version 4 none drifts, there is no weight and no calibrating, and every bag is the same to the last bit")
{
	EXPECT_TRUE(static_cast<int>(Shop(TheWeight, "Version")) == FirstVersion, "the weight arrives in version 4");
	EXPECT_TRUE(!Calibrations().empty(), "something can be calibrated");
	for (const auto& [Name, Scale] : Calibrations())
	{
		EXPECT_TRUE(Crafts().Recipes.at(Name).Version == FirstVersion && Gears().Wear.at(Scale).Version == FirstVersion, Name + " arrives with the drift");
	}
	for (int Version = 1; Version < FirstVersion; ++Version)
	{
		const std::string Where = "version " + std::to_string(Version) + ": ";
		for (const char* Row : { Pocket, Jeweler })
		{
			const FWear Wear = Gears().In(Row, Version);
			FGear Scale;
			for (int Day = 1; Day <= 60; ++Day)
			{
				EXPECT_TRUE(UseOn(Scale, Wear, Day) == 0, Where + "nothing to report");
			}
			EXPECT_TRUE(Scale == FGear{}, Where + "sixty days of use leave no mark, so there is nothing new to save");
			// A scale worn out in a later version's save reads true here.
			FGear Later;
			Later.Condition = 0.f;
			EXPECT_TRUE(ScaleDrift(Later, Wear) == 0.f && !ShowsSigns(Later, Wear) && !CanRepair(Later, Wear), Where + "no scale can be off");
			for (std::uint32_t Seed = 1; Seed <= 40; ++Seed)
			{
				PlantSim::FBatch Batch;
				Batch.DryGrams = 20.f;
				PlantSim::FBatch SameBatch = Batch;
				CraftSim::FRandom Random = CraftSim::SeededRandom(Seed);
				CraftSim::FPan Pan, SamePan;
				Pan.TrueGrams = SamePan.TrueGrams = 8.f * CraftSim::NextUnit(Random) + 0.01f;
				CraftSim::FBag With, Without;
				const CraftSim::FStep& Aim = Crafts().Recipe("Bag_Zip").Steps[0];
				CraftSim::SealBag(Pan, Batch, Plants().RulesRow("VersionOne"), Aim, 3.5f, Step(Row), 20.f, With, ScaleDrift(Scale, Wear));
				CraftSim::SealBag(SamePan, SameBatch, Plants().RulesRow("VersionOne"), Aim, 3.5f, Step(Row), 20.f, Without);
				EXPECT_TRUE(SameBits(With.TrueGrams, Without.TrueGrams) && SameBits(With.ShownGrams, Without.ShownGrams) && With.Verdict == Without.Verdict,
					Where + "the same bag");
			}
		}
	}
}

SIM_TEST("scales: nonsense days, drifts and saved numbers can't break one or make it show a broken number")
{
	const float Nan = std::nanf("");
	const float Infinite = std::numeric_limits<float>::infinity();
	for (const float Bad : { Nan, Infinite, -Infinite })
	{
		EXPECT_NEAR(CraftSim::ScaleReading(3.5f, 0.1f, Bad), 3.5, 1e-5, "a broken drift is no drift");
		FWear Broken = TestScale();
		Broken.DriftGrams = Bad;
		EXPECT_TRUE(ScaleDrift(WornOut(Broken), Broken) == 0.f, "nor does the gear model pass one on");
	}
	EXPECT_TRUE(CraftSim::ScaleReading(Nan, 0.1f, 0.2f) == 0.f, "a broken weight is an empty pan");
	const FWear Wear = TestScale();
	for (const int Day : { 0, -3 })
	{
		FGear Scale;
		EXPECT_TRUE(UseOn(Scale, Wear, Day) == 0 && Scale == FGear{}, "there is no such day");
	}
	for (const float Bad : { Nan, Infinite, -1.f, 7.f })
	{
		FGear Saved;
		Saved.Condition = Bad;
		Saved.LifeScale = Bad;
		Saved.LastUsedDay = -40;
		const float Loaded = ScaleDrift(Saved, Wear);
		EXPECT_TRUE(Loaded >= 0.f && Loaded <= Wear.DriftGrams, "a damaged condition is a real drift before it's even used");
		UseOn(Saved, Wear, 3);
		UseOn(Saved, Wear, 4);
		const float Drift = ScaleDrift(Saved, Wear);
		EXPECT_TRUE(Saved.LastUsedDay == 4 && Drift >= 0.f && Drift <= Wear.DriftGrams, "a damaged save reads as something real");
	}
}
