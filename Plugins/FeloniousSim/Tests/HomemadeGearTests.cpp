// Gear the player builds: foil over the window and a homemade fan box (C24). Demo version 5.
// Run with: bash Tools/test-sim.sh
//
// Most checks read their numbers from the data tables, so retuning a number only fails a
// test when it breaks a promise of the design: homemade is cheaper than the shop's, it
// beats having nothing, and it never beats the shop's.

#include "CraftData.h"
#include "GearData.h"
#include "HeatData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Gear/GearModel.h"
#include "Heat/HeatModel.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace GearSim;

namespace
{
	constexpr int FirstVersion = 5; // the demo version homemade gear arrives in
	constexpr int Days = 14;        // the full demo

	const char* const FanBox = "Exhaust_FanBox";
	const char* const StoreKit = "Exhaust_FilterKit";
	const char* const Foil = "Window_Foil";
	const char* const Curtains = "Curtains_Blackout";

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

	const HeatSim::FData& HeatIn(int DemoVersion)
	{
		static const std::vector<HeatSim::FData> ByVersion = []
		{
			std::vector<HeatSim::FData> Out;
			for (int Version = 0; Version <= 6; ++Version)
			{
				Out.push_back(SimTest::LoadHeatData(DataFolder(), "FullDemo", "Demo", Version).Data);
			}
			return Out;
		}();
		return ByVersion[static_cast<std::size_t>(DemoVersion)];
	}

	float Shop(const std::string& Row, const std::string& Column)
	{
		return SimTest::FCraftData::Number(Crafts().Equipment, Row, Column);
	}

	CraftSim::FCraftResult Work(float Finish)
	{
		CraftSim::FCraftResult Result;
		Result.Finish = Finish;
		Result.OutputAmount = 1.f;
		return Result;
	}

	// A fan box with round numbers: its pad lasts ten days, and a clogged one does a fifth of the job.
	FWear TestPad()
	{
		FWear Wear;
		Wear.Life = 10.f;
		Wear.WornShare = 0.2f;
		Wear.SignsFrom = 0.3f;
		Wear.RepairsTo = 1.f;
		return Wear;
	}

	// A recipe carried out by hands that miss every target by the same part of its window: 0 is
	// perfect, 1 gets nothing right. Level is their Engineering.
	CraftSim::FCraftResult Make(const std::string& Recipe, float Clumsy, int Level = 0)
	{
		const CraftSim::FRules Rules = Crafts().RulesFor("Demo", "Demo");
		const CraftSim::FRecipe& Row = Crafts().Recipe(Recipe);
		CraftSim::FCrafter Crafter;
		Crafter.SkillXp[static_cast<int>(CraftSim::ESkill::Engineering)] = CraftSim::XpForLevel(Rules, Level);
		float Values[CraftSim::MaxSteps] = {};
		for (int Step = 0; Step < Row.StepCount; ++Step)
		{
			const CraftSim::FStep& Aim = Row.Steps[Step];
			Values[Step] = Aim.Target - Clumsy * (Aim.PerfectBand + Aim.Window);
		}
		return CraftSim::Craft(Row, Rules, Crafter, Values, Row.StepCount, 0.f);
	}

	// A piece as it comes off the table, with average luck.
	FGear Built(const std::string& Recipe, float Clumsy, int Level = 0)
	{
		CraftSim::FRandom Random = CraftSim::SeededRandom(3);
		FGear Piece;
		const std::string& Row = Crafts().Recipes.count(Recipe) ? Crafts().Recipes.at(Recipe).Output : Recipe;
		EXPECT_TRUE(Build(Piece, Gears().In(Row, FirstVersion), Make(Recipe, Clumsy, Level), Random), Recipe + " makes something");
		Piece.LifeScale = 1.f;
		return Piece;
	}

	// How much smell gets past a piece of exhaust gear, for a grow of strength 5.
	float SmellPast(const std::string& Row, const FGear& Piece)
	{
		const float Barrier = Shop(Row, "SmellReductionPercent") * EffectShare(Piece, Gears().In(Row, FirstVersion));
		return HeatSim::SmellReachingHallway(5.f, &Barrier, 1);
	}

	// The cheapest way to have what a recipe needs: whole packs, starting with nothing.
	float CostOf(const std::string& Recipe)
	{
		const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Recipe);
		const float Amounts[] = { Row.Recipe.Input1Amount, Row.Recipe.Input2Amount };
		float Cost = 0.f;
		for (int Input = 0; Input < CraftSim::MaxInputs; ++Input)
		{
			if (Row.Inputs[Input] == "None")
			{
				continue;
			}
			const std::string Pack = SimTest::FCraftData::Text(Crafts().Items, Row.Inputs[Input], "BoughtAs");
			EXPECT_TRUE(Crafts().Equipment.count(Pack) == 1 && SimTest::FCraftData::Text(Crafts().Equipment, Pack, "SoldBy") != "None",
				Recipe + ": " + Row.Inputs[Input] + " can be bought somewhere");
			EXPECT_GT(Shop(Pack, "Uses"), 0.f, Pack + " has something in it");
			Cost += std::ceil(Amounts[Input] / std::max(Shop(Pack, "Uses"), 1.f)) * Shop(Pack, "PriceUSD");
		}
		return Cost;
	}

	// How strongly a Rent Party smells in every hour of two weeks in the closet, before any barrier.
	const std::vector<float>& TwoWeeksOfSmell()
	{
		static const std::vector<float> Hours = []
		{
			const PlantSim::FStrain& Strain = Plants().Strain("RentParty");
			const PlantSim::FRules& Rules = Plants().RulesRow("Demo");
			const PlantSim::FLamp Lamp{ Shop("Lamp_SP100", "LightOutput"), Shop("Lamp_SP100", "BestDistanceCm"), Shop("Lamp_SP100", "BurnDistanceCm") };
			PlantSim::FPlant Plant = PlantSim::NewPlant(Rules);
			std::vector<float> Out;
			for (int Hour = 7; Hour < Days * 24; ++Hour)
			{
				if (Plant.Water < 0.35f)
				{
					PlantSim::Water(Plant, Rules, 0.8f);
				}
				if (Plant.Stage != PlantSim::EStage::Seed && Plant.Feed < 0.35f)
				{
					PlantSim::Feed(Plant, 0.3f);
				}
				const bool bShortDays = Plant.Stage == PlantSim::EStage::Vegetative
					? Plant.StageHours >= Strain.VegDays * 24.f : Plant.Stage > PlantSim::EStage::Vegetative;
				const bool bLampOn = (Hour + 18) % 24 < (bShortDays ? 12 : 18);
				PlantSim::AdvanceGameHour(Plant, Strain, Rules, PlantSim::LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
				Out.push_back(PlantSim::SmellOf(Plant, Strain, Rules));
			}
			return Out;
		}();
		return Hours;
	}

	float LifetimeHeat(const HeatSim::FHeat& Heat)
	{
		float Total = 0.f;
		for (const float Added : Heat.LifetimeAdded)
		{
			Total += Added;
		}
		return Total;
	}

	float LifetimeFrom(const HeatSim::FHeat& Heat, HeatSim::EHeatEvent Event)
	{
		return Heat.LifetimeAdded[static_cast<int>(Event)];
	}

	// What the hallway makes of that grow with a piece of exhaust gear running day and night next to
	// the clip fan. An empty Row is no exhaust at all. Looked after, the box gets a new pad each time
	// it shows signs, and the store kit is bought again.
	HeatSim::FHeat PlayExhaust(const std::string& Row, FGear Piece = {}, bool bLookedAfter = false)
	{
		const HeatSim::FData& Data = HeatIn(FirstVersion);
		const FWear Wear = Gears().In(Row, FirstVersion);
		HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 3);
		for (const float Smell : TwoWeeksOfSmell())
		{
			Run(Piece, Wear, 1.f);
			if (bLookedAfter && ShowsSigns(Piece, Wear))
			{
				if (Row == FanBox)
				{
					EXPECT_TRUE(Repair(Piece, Wear, Make("Repair_FanBox", 0.f)), "a new pad goes in");
				}
				else
				{
					Piece = FGear{};
				}
			}
			const float Barriers[] = { Shop("ClosetSpot", "SmellReductionPercent"), Shop(Row, "SmellReductionPercent") * EffectShare(Piece, Wear) };
			const float Machines[] = { Shop("Fan_Clip", "NoiseDb"), Shop(Row, "NoiseDb") };
			HeatSim::FHourConditions Hour;
			Hour.SmellInHallway = HeatSim::SmellReachingHallway(Smell, Barriers, 2);
			Hour.NoiseDb = HeatSim::CombinedNoiseDb(Machines, 2);
			HeatSim::AdvanceGameHour(Heat, Data, Hour);
		}
		return Heat;
	}

	// Two weeks of a lamp in view of the window, on for OnHours from StartHour every day.
	HeatSim::FHeat PlayWindow(float BlockedPercent, bool bFoil, int StartHour, int OnHours, int DemoVersion = FirstVersion)
	{
		const HeatSim::FData& Data = HeatIn(DemoVersion);
		HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 3);
		for (int Hour = 7; Hour < Days * 24; ++Hour)
		{
			HeatSim::FHourConditions Seen;
			Seen.LightLeak = HeatSim::LightLeak((Hour + 24 - StartHour) % 24 < OnHours, true, BlockedPercent);
			Seen.bFoilInWindow = bFoil;
			HeatSim::AdvanceGameHour(Heat, Data, Seen);
		}
		return Heat;
	}

	bool SameHeat(const HeatSim::FHeat& A, const HeatSim::FHeat& B)
	{
		bool bSame = A.Minute == B.Minute && A.MarkCount == B.MarkCount && A.RandomState == B.RandomState && A.OnceFired == B.OnceFired
			&& A.HighestLevel == B.HighestLevel && A.LastLevel == B.LastLevel && A.InspectionAtMinute == B.InspectionAtMinute
			&& std::equal(std::begin(A.LifetimeAdded), std::end(A.LifetimeAdded), std::begin(B.LifetimeAdded))
			&& std::equal(std::begin(A.Today.Added), std::end(A.Today.Added), std::begin(B.Today.Added));
		for (int Index = 0; bSame && Index < A.MarkCount; ++Index)
		{
			bSame = A.Marks[Index].Event == B.Marks[Index].Event && A.Marks[Index].Heat == B.Marks[Index].Heat
				&& A.Marks[Index].AddedAtMinute == B.Marks[Index].AddedAtMinute;
		}
		return bSame;
	}
}

// ---------------------------------------------------------------------------
// Building it

SIM_TEST("homemade: how well a thing was built is how much of its job it does, for good, and gear from a shop does all of it")
{
	CraftSim::FRandom Random = CraftSim::SeededRandom(1);
	FGear Cover;
	EXPECT_TRUE(Build(Cover, FWear{}, Work(0.6f), Random), "it gets built");
	EXPECT_NEAR(EffectShare(Cover, FWear{}), 0.6, 1e-6, "a thing that never wears does its finish");

	const FWear Wear = TestPad();
	FGear Box;
	EXPECT_TRUE(Build(Box, Wear, Work(0.6f), Random), "so does one that wears");
	EXPECT_TRUE(Box.LifeScale == 1.f && Box.Condition == 1.f, "it starts as new, and this row has no luck to roll");
	Run(Box, Wear, 5.f * 24.f);
	EXPECT_NEAR(EffectShare(Box, Wear), 0.36, 1e-5, "0.6 of what a half-clogged pad still does, which is 0.6");
	EXPECT_TRUE(Repair(Box, Wear, Work(1.f)), "a new pad goes in");
	EXPECT_NEAR(EffectShare(Box, Wear), 0.6, 1e-6, "and it's as good as it was built, not as good as a shop's");

	EXPECT_NEAR(EffectShare(NewGear(Wear, Random), Wear), 1.0, 0.0, "a shop's does all of it");
}

SIM_TEST("homemade: a craft that makes nothing builds nothing")
{
	CraftSim::FRandom Random = CraftSim::SeededRandom(1);
	const std::uint32_t Untouched = Random.State;
	FGear Table;
	Table.Condition = 0.25f;
	CraftSim::FCraftResult Ruined = Work(0.f);
	Ruined.bRuined = true;
	Ruined.OutputAmount = 0.f;
	FWear Lucky = TestPad();
	Lucky.LifeVariation = 0.2f;
	EXPECT_TRUE(!Build(Table, Lucky, Ruined, Random), "nothing came out");
	EXPECT_TRUE(Table.Condition == 0.25f && Table.Finish == 1.f && Random.State == Untouched, "so nothing changed and nothing was rolled");
}

SIM_TEST("homemade: both go through the crafting model, and the more skilled the hands, the better the thing")
{
	for (const auto& [Recipe, Row] : { std::pair{ "Build_FanBox", FanBox }, std::pair{ "Build_WindowFoil", Foil } })
	{
		EXPECT_TRUE(Crafts().Recipes.count(Recipe) == 1 && Crafts().Recipes.at(Recipe).Output == Row, std::string(Recipe) + " makes " + Row);
		const CraftSim::FRecipe& Steps = Crafts().Recipe(Recipe);
		EXPECT_TRUE(Steps.Skill == CraftSim::ESkill::Engineering, std::string(Recipe) + " is Engineering work");
		float Last = 0.f;
		for (const int Level : { 0, 3, 6 })
		{
			const float Share = EffectShare(Built(Recipe, 0.5f, Level), Gears().In(Row, FirstVersion));
			EXPECT_GT(Share, Last, std::string(Recipe) + " at Engineering " + std::to_string(Level));
			Last = Share;
		}
		EXPECT_LT(Last, 1.f, std::string(Recipe) + ": slightly clumsy hands never match a shop");
		const float Worst = EffectShare(Built(Recipe, 1.f), Gears().In(Row, FirstVersion));
		EXPECT_TRUE(Worst > 0.f && Worst < 0.6f, std::string(Recipe) + " done as badly as can be still does something, and not much");
	}
}

SIM_TEST("homemade: each costs a fraction of the shop's, whole packs included, and pads cost less than the filters they stand in for")
{
	EXPECT_LT(CostOf("Build_WindowFoil"), 0.25f * Shop(Curtains, "PriceUSD"), "foil against blackout curtains");
	EXPECT_LT(CostOf("Build_FanBox"), 0.25f * Shop(StoreKit, "PriceUSD"), "the fan box against the fan and carbon filter");

	const SimTest::FCraftRecipeRow& NewPad = Crafts().Recipes.at("Repair_FanBox");
	EXPECT_TRUE(NewPad.Inputs[0] == FanBox && NewPad.Output == FanBox && NewPad.Recipe.Input1Amount == 1.f, "the same box goes back together");
	const std::string Pack = SimTest::FCraftData::Text(Crafts().Items, NewPad.Inputs[1], "BoughtAs");
	const float PadsPerDay = 1.f / Gears().In(FanBox, FirstVersion).Life;
	const float KitsPerDay = 1.f / Gears().In(StoreKit, FirstVersion).Life;
	EXPECT_LT(PadsPerDay * Shop(Pack, "PriceUSD") / std::max(Shop(Pack, "Uses"), 1.f), KitsPerDay * Shop(StoreKit, "PriceUSD"),
		"a day of pads against a day of a store kit's life");
}

// ---------------------------------------------------------------------------
// The fan box

SIM_TEST("homemade: the fan box beats nothing for smell, a sloppy one by less, and the store kit beats the best of them")
{
	const float Nothing = 5.f;
	const float Best = SmellPast(FanBox, Built("Build_FanBox", 0.f));
	const float Sloppy = SmellPast(FanBox, Built("Build_FanBox", 1.f));
	const float Kit = SmellPast(StoreKit, FGear{});
	EXPECT_LT(Best, 0.6f * Nothing, "a well-built box keeps a good part of the smell in");
	EXPECT_LT(Sloppy, Nothing, "even a bad one is better than nothing");
	EXPECT_LT(Best, Sloppy, "leaks are what a bad build costs");
	EXPECT_LT(Kit, 0.6f * Best, "the store kit leaks far less than the best box");
}

SIM_TEST("homemade: the neighbor hears the fan box at night and never the store kit, and it costs more power too")
{
	const auto NoiseAt = [](int Hour, const char* Row)
	{
		const HeatSim::FData& Data = HeatIn(FirstVersion);
		HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 1);
		while (HeatSim::HourOfDay(Heat.Minute) != Hour)
		{
			HeatSim::AdvanceGameHour(Heat, Data, {});
		}
		const float Machines[] = { Shop("Fan_Clip", "NoiseDb"), Shop(Row, "NoiseDb") };
		HeatSim::FHourConditions Running;
		Running.NoiseDb = HeatSim::CombinedNoiseDb(Machines, 2);
		HeatSim::AdvanceGameHour(Heat, Data, Running);
		return LifetimeFrom(Heat, HeatSim::EHeatEvent::NoiseHour);
	};
	EXPECT_GT(NoiseAt(23, FanBox), 0.f, "the box through the wall at eleven at night");
	EXPECT_NEAR(NoiseAt(15, FanBox), 0.0, 0.0, "nobody minds it in the afternoon");
	EXPECT_NEAR(NoiseAt(23, StoreKit), 0.0, 0.0, "the kit is quiet enough for anybody");
	EXPECT_GT(Shop(FanBox, "PowerWatts"), Shop(StoreKit, "PowerWatts"), "an old motor draws more");
}

SIM_TEST("homemade: the box's pad clogs long before the store's filter, you can see it coming, and a new pad puts it right")
{
	const FWear Pad = Gears().In(FanBox, FirstVersion);
	const FWear Filter = Gears().In(StoreKit, FirstVersion);
	EXPECT_TRUE(WearsOut(Pad), "the pad wears out");
	EXPECT_LT(Pad.Life * (1.f + Pad.LifeVariation), Filter.Life * (1.f - Filter.LifeVariation), "the luckiest pad against the unluckiest filter");

	FGear Box = Built("Build_FanBox", 0.f);
	const float New = SmellPast(FanBox, Box);
	int HoursToSigns = 0;
	while (HoursToSigns < 24 * 30 && !ShowsSigns(Box, Pad))
	{
		Run(Box, Pad, 1.f);
		++HoursToSigns;
	}
	const float AtSigns = SmellPast(FanBox, Box);
	Run(Box, Pad, 30.f * 24.f);
	const float Clogged = SmellPast(FanBox, Box);
	EXPECT_TRUE(HoursToSigns > 24 && static_cast<float>(HoursToSigns) < 24.f * Pad.Life, "the signs start before the end, and not on the first day");
	EXPECT_TRUE(New < AtSigns && AtSigns < Clogged && Clogged < 5.f, "the smell comes back bit by bit, and never all of it");
	EXPECT_TRUE(!HasFailed(Box, Pad), "the fan itself goes on turning");
	EXPECT_TRUE(Repair(Box, Pad, Make("Repair_FanBox", 0.f)), "a new pad goes in");
	EXPECT_NEAR(SmellPast(FanBox, Box), New, 1e-5, "and it's as good as the day it was built");
	Run(Box, Pad, 30.f * 24.f);
	EXPECT_TRUE(Repair(Box, Pad, Make("Repair_FanBox", 1.f)), "even a badly fitted one");
	EXPECT_TRUE(SmellPast(FanBox, Box) > New && SmellPast(FanBox, Box) < Clogged, "helps, and less");
}

SIM_TEST("homemade: over two weeks of a smelly grow the fan box beats nothing, and the store kit beats it, noise and clogging included")
{
	const FGear Decent = Built("Build_FanBox", 0.3f);
	const float Nothing = LifetimeHeat(PlayExhaust(""));
	const float KeptUp = LifetimeHeat(PlayExhaust(FanBox, Decent, true));
	const float Forgotten = LifetimeHeat(PlayExhaust(FanBox, Decent));
	const float Kit = LifetimeHeat(PlayExhaust(StoreKit, {}, true));
	EXPECT_LT(KeptUp, 0.9f * Nothing, "a decent box with fresh pads against nothing at all");
	EXPECT_GT(Forgotten, KeptUp, "a box nobody looks after against one with fresh pads");
	EXPECT_LT(Kit, 0.5f * KeptUp, "the store kit, looked after as well, against that box");
}

// ---------------------------------------------------------------------------
// The foil

SIM_TEST("homemade: foil keeps most of the light in, and only curtains keep in all of it")
{
	const float Best = HeatSim::LightLeak(true, true, Shop(Foil, "EffectAmount") * EffectShare(Built("Build_WindowFoil", 0.f), FWear{}));
	const float Sloppy = HeatSim::LightLeak(true, true, Shop(Foil, "EffectAmount") * EffectShare(Built("Build_WindowFoil", 1.f), FWear{}));
	EXPECT_TRUE(SimTest::FCraftData::Text(Crafts().Equipment, Foil, "Effect") == "BlocksLightLeak", "it does what curtains do");
	EXPECT_TRUE(Best > 0.f && Best < 0.25f, "a neat job lets a line of light out at the edges");
	EXPECT_TRUE(Sloppy > Best && Sloppy < 0.75f, "a sloppy one lets out more, and still covers the window");
	EXPECT_NEAR(HeatSim::LightLeak(true, true, Shop(Curtains, "EffectAmount")), 0.0, 1e-6, "curtains let out nothing");
}

SIM_TEST("homemade: the neighbor notices foil in the window every hour of daylight, nobody at night, and taking it down ends it")
{
	const HeatSim::FData& Data = HeatIn(FirstVersion);
	const int Tell = static_cast<int>(HeatSim::EHeatEvent::FoilWindowHour);
	HeatSim::FHeat Heat = HeatSim::NewHeat(Data, 1); // seven in the morning
	HeatSim::FHourConditions Foiled;
	Foiled.bFoilInWindow = true;
	HeatSim::AdvanceGameHour(Heat, Data, Foiled);
	const float OneHour = Heat.LifetimeAdded[Tell];
	EXPECT_GT(OneHour, 0.f, "she sees it within the hour");
	EXPECT_NEAR(LifetimeHeat(Heat), OneHour, 0.0, "and nobody notices anything else");
	EXPECT_TRUE((HeatSim::NoticedMask(Heat) & (1u << Tell)) != 0, "so the game can say so the first time");
	EXPECT_NEAR(HeatSim::Breakdown(Heat, Data).ByWitness[static_cast<int>(HeatSim::EWitness::Neighbor)], OneHour, 1e-3, "it's the neighbor who notices");

	while (HeatSim::HourOfDay(Heat.Minute) != 22)
	{
		HeatSim::AdvanceGameHour(Heat, Data, Foiled);
	}
	EXPECT_NEAR(Heat.LifetimeAdded[Tell], 15.f * OneHour, 1e-4, "every hour from seven to ten at night");
	while (HeatSim::HourOfDay(Heat.Minute) != 6)
	{
		HeatSim::AdvanceGameHour(Heat, Data, Foiled);
	}
	EXPECT_NEAR(Heat.LifetimeAdded[Tell], 15.f * OneHour, 1e-4, "foil on a dark window looks like a dark window");

	const float WhenItCameDown = Heat.LifetimeAdded[Tell];
	for (int Hour = 0; Hour < 7 * 24; ++Hour)
	{
		HeatSim::AdvanceGameHour(Heat, Data, {});
	}
	EXPECT_NEAR(Heat.LifetimeAdded[Tell], WhenItCameDown, 0.0, "a bare window is no tell");
	EXPECT_NEAR(HeatSim::HeatNow(Heat, Data), 0.0, 1e-6, "and a week later it's forgotten");
}

SIM_TEST("homemade: foil pays if the lamp burns all night, curtains always beat it, and by a window that is dark at night it only draws eyes")
{
	const float Blocks = Shop(Foil, "EffectAmount") * EffectShare(Built("Build_WindowFoil", 0.3f), FWear{});
	const HeatSim::FHeat Bare = PlayWindow(0.f, false, 18, 12);
	const HeatSim::FHeat Foiled = PlayWindow(Blocks, true, 18, 12);
	const HeatSim::FHeat Curtained = PlayWindow(Shop(Curtains, "EffectAmount"), false, 18, 12);
	EXPECT_LT(LifetimeHeat(Foiled), 0.67f * LifetimeHeat(Bare), "a lamp from six in the evening to six in the morning");
	EXPECT_LT(LifetimeHeat(Curtained), LifetimeHeat(Foiled), "curtains give nobody anything to look at");
	EXPECT_LT(LifetimeFrom(Foiled, HeatSim::EHeatEvent::LightLeakHour), 0.5f * LifetimeFrom(Bare, HeatSim::EHeatEvent::LightLeakHour),
		"what a patrol sees of it");
	EXPECT_GT(LifetimeFrom(Foiled, HeatSim::EHeatEvent::FoilWindowHour), 0.f, "what the neighbor sees instead");

	EXPECT_NEAR(LifetimeHeat(PlayWindow(0.f, false, 6, 12)), 0.0, 0.0, "a lamp that sleeps when the street does gives nothing away");
	EXPECT_GT(LifetimeHeat(PlayWindow(Blocks, true, 6, 12)), 0.f, "until there is foil in the window");
}

// ---------------------------------------------------------------------------
// Switched off until demo version 5

SIM_TEST("homemade: before demo version 5 none of it is in the game, and two weeks play exactly as they did without it")
{
	const auto VersionOf = [](const SimTest::FTextRows& Table, const std::string& Row) { return SimTest::FCraftData::Number(Table, Row, "Version"); };
	for (const char* Recipe : { "Build_WindowFoil", "Build_FanBox", "Repair_FanBox" })
	{
		const SimTest::FCraftRecipeRow& Row = Crafts().Recipes.at(Recipe);
		EXPECT_TRUE(Row.Version == FirstVersion, std::string(Recipe) + " arrives in version 5");
		EXPECT_NEAR(VersionOf(Crafts().Equipment, Row.Output), FirstVersion, 0.0, Row.Output + " arrives with it");
	}
	EXPECT_TRUE(Gears().Wear.count(FanBox) == 1 && Gears().Wear.at(FanBox).Version == FirstVersion, "and so does its pad's wear");

	for (int Version = 1; Version < FirstVersion; ++Version)
	{
		const std::string Where = "version " + std::to_string(Version);
		EXPECT_TRUE(!WearsOut(Gears().In(FanBox, Version)), Where + " knows no pad that wears out");
		// Foil in the window of a later version's save, with the light let through the same.
		const HeatSim::FHeat Without = PlayWindow(0.f, false, 18, 12, Version);
		const HeatSim::FHeat With = PlayWindow(0.f, true, 18, 12, Version);
		EXPECT_TRUE(SameHeat(With, Without), Where + " plays the same to the last bit, foil or no foil");
	}
	EXPECT_TRUE(!SameHeat(PlayWindow(0.f, true, 18, 12), PlayWindow(0.f, false, 18, 12)), "version 5 doesn't");
}

// ---------------------------------------------------------------------------
// Damaged saves

SIM_TEST("homemade: a finish that makes no sense can't break it or make broken numbers")
{
	const float Nan = std::nanf("");
	const float Infinite = std::numeric_limits<float>::infinity();
	for (const float Bad : { Nan, Infinite, -Infinite, -1.f, 7.f })
	{
		CraftSim::FRandom Random = CraftSim::SeededRandom(1);
		FGear Box;
		EXPECT_TRUE(Build(Box, TestPad(), Work(Bad), Random) && Box.Finish >= 0.f && Box.Finish <= 1.f, "it builds something real");
		Box.Finish = Bad;
		const float Share = EffectShare(Box, TestPad());
		EXPECT_TRUE(Share >= 0.f && Share <= 1.f, "and a damaged save reads as something real");
	}
}
