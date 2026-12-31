// A whole first week of demo version one, played end to end by simulated
// players of different skill, through every simulation at once: the plant
// model grows the plant, the crafting model trims the harvest and weighs the
// bags, the selling model sends the texts and the knocks and takes the rent,
// the save code writes the pot and the trays as they change and reloads them,
// and the heat model checks that version one really has no heat. The players can
// keep the same session log the game will, and the replay (SessionReplay.h) then
// has to play the very same week from the log alone.
//
// The other test files check each model on its own. This one checks that they
// fit together (no gram or cent goes missing between them, a reload changes
// nothing, they agree on the clock), and prints what the week looks like for
// each kind of player: when the first sale lands in real minutes, whether the
// rent gets paid, and how much of the waking day has nothing to do in it.
//
// The printed numbers are for tuning, which is the designer's call: only the
// checks that the systems fit together can fail. Run with: bash Tools/test-sim.sh

#include "CraftData.h"
#include "EconomyData.h"
#include "GearData.h"
#include "GeneticsData.h"
#include "HeatData.h"
#include "NerveData.h"
#include "PlantData.h"
#include "RecipeLearningData.h"
#include "RunEndData.h"
#include "SessionReplay.h"
#include "SkillData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeNotebook.h"
#include "Day/DayModel.h"
#include "Economy/EconomyModel.h"
#include "Gear/GearModel.h"
#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"
#include "Heat/HeatModel.h"
#include "Nerve/NerveModel.h"
#include "Playtest/SessionLog.h"
#include "Progression/Carryover.h"
#include "Progression/RunEnd.h"
#include "Progression/SkillHooks.h"
#include "Progression/SkillModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace
{
	using EconomySim::FCents;
	using EconomySim::FMinute;

	constexpr FMinute MinutesPerHour = EconomySim::MinutesPerHour;
	constexpr FMinute StepMinutes = 10; // how often a waking player looks up from what they're doing

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(Root() + "/Data/Growing");
		return Loaded;
	}

	const SimTest::FEconomyData& Selling()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
		return Loaded;
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(Root() + "/Data");
		return Loaded;
	}

	// How recipes are learned in version one: both are known from the start.
	const CraftSim::FLessons& VersionOneLessons()
	{
		static const CraftSim::FLessons Loaded = SimTest::LoadLearningData(Root() + "/Data").In(1);
		return Loaded;
	}

	const SimTest::FHeatDataLoad& HeatVersionOne()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(Root() + "/Data", "VersionOne");
		return Loaded;
	}

	const SimTest::FHeatDataLoad& HeatFullDemo()
	{
		static const SimTest::FHeatDataLoad Loaded = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
		return Loaded;
	}

	const EconomySim::FSetup& Setup()
	{
		return Selling().Setup;
	}

	// A cell of the VersionOne row of DT_GameRules.
	std::string Rule(const char* Column)
	{
		return SimTest::FCraftData::Text(Crafts().GameRules, "VersionOne", Column);
	}

	FMinute At(int Day, int Hour, int Minute = 0)
	{
		return EconomySim::StartOfDay(Day) + Hour * MinutesPerHour + Minute;
	}

	std::string Money(FCents Cents)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "$%.0f", static_cast<double>(Cents) / 100.0);
		return Buffer;
	}

	std::string Clock(FMinute Minute)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "day %d %02d:%02d", EconomySim::DayOf(Minute), EconomySim::HourOf(Minute),
			static_cast<int>(Minute % MinutesPerHour));
		return Buffer;
	}

	// Everything the week reads from the tables, in one place.
	struct FWorld
	{
		std::string Preset; // the row of DT_GameRules it plays
		std::string StrainRow;
		std::string PlantRulesRow;
		const PlantSim::FStrain* Strain = nullptr;
		const PlantSim::FRules* PlantRules = nullptr;
		CraftSim::FRules CraftRules;  // DT_CraftRules with DT_SkillRules' curve
		const CraftSim::FRecipe* Trim = nullptr;
		const CraftSim::FRecipe* Bag = nullptr;
		PlantSim::FLamp Lamp;
		float ScaleStepGrams = 0.f;
		float BaggieSmellCut = 0.f;
		float ClosetSmellCut = 0.f;
		int Seeds = 0;
		int Baggies = 0;
		double RealSecondsPerGameMinute = 0.0;
		const EconomySim::FSetup* Selling = nullptr; // the VersionOne regulars, sizes, rent and rules

		// Ready-to-sell buds already in the room on day 1: DT_GameRules' FrontedProductGrams,
		// a stash jar of Plumber's Choice on the closet shelf (not the cash jar by the door). VersionOne has none; docs/proposals/opening-days.md
		// weighs giving it some.
		float StashGramsAtStart = 0.f;

		// Ideas for the opening days that have no column yet. Off unless a variant turns them on.
		int HeadStartGameHours = 0;       // the first seed goes in this many in-game hours along, as a sprout
		bool bEveryoneSleepsWhenIdle = false;
		// The grower's cut's later slices. The second seed packet of the preset (DT_GameRules' SecondStrain
		// and the columns after it) and the window's hours, which decide the light in the closet. A preset
		// without a packet has no SecondStrain, which is how version one plays.
		DaySim::FSecondPacket SecondPacket;
		const PlantSim::FStrain* SecondStrain = nullptr;
		DaySim::FWindow Window;
		// Seeds in the bud: the genetics rules and the two strains' lines, where a sweep gives the world
		// them (GiveGenetics below). Null grows every plant on its strain's row alone.
		const PlantSim::FGeneticsRules* Genetics = nullptr;
		const PlantSim::FStrainLine* StarterLine = nullptr;
		const PlantSim::FStrainLine* SecondLine = nullptr;

		// A variant's own copies of the tables it changes, kept alive with the world.
		std::shared_ptr<const PlantSim::FRules> OwnedPlantRules;
		std::shared_ptr<const EconomySim::FSetup> OwnedSelling;

		double RealMinutesOf(FMinute GameMinutes) const
		{
			return static_cast<double>(GameMinutes) * RealSecondsPerGameMinute / 60.0;
		}
	};

	// The world of one preset, from tables already loaded. Version one's is World() below; the grower's
	// cut sweep (Tools/cut-sweep.sh) makes the cut's from a copy of Data/. The tables must outlive it.
	FWorld WorldOf(const std::string& Preset, const SimTest::FPlantData& PlantData, const SimTest::FCraftData& CraftData,
		const EconomySim::FSetup& SellingSetup)
	{
		const auto RuleOf = [&](const char* Column) { return SimTest::FCraftData::Text(CraftData.GameRules, Preset, Column); };
		const auto GearOf = [&](const char* Row, const char* Column) { return SimTest::FCraftData::Number(CraftData.Equipment, Row, Column); };
		FWorld Out;
		Out.Preset = Preset;
		Out.Selling = &SellingSetup;
		Out.StrainRow = RuleOf("StarterStrain");
		Out.PlantRulesRow = RuleOf("PlantRules");
		Out.Strain = &PlantData.Strain(Out.StrainRow);
		Out.PlantRules = &PlantData.RulesRow(Out.PlantRulesRow);
		Out.CraftRules = CraftData.RulesFor(RuleOf("CraftRules"), RuleOf("SkillRules"));
		Out.Trim = &CraftData.Recipe("Trim_Hand");
		Out.Bag = &CraftData.Recipe("Bag_Zip");
		Out.Lamp = { GearOf("Lamp_GC75", "LightOutput"), GearOf("Lamp_GC75", "BestDistanceCm"), GearOf("Lamp_GC75", "BurnDistanceCm") };
		Out.ScaleStepGrams = GearOf("Scale_Pocket", "EffectAmount");
		Out.BaggieSmellCut = GearOf("Baggies_100", "SmellReductionPercent");
		Out.ClosetSmellCut = GearOf("ClosetSpot", "SmellReductionPercent");
		Out.Seeds = std::atoi(RuleOf("StarterSeedCount").c_str());
		Out.Baggies = static_cast<int>(GearOf("Baggies_100", "Uses"));
		Out.RealSecondsPerGameMinute = std::atof(RuleOf("RealMinutesPerGameDay").c_str()) * 60.0 / static_cast<double>(EconomySim::MinutesPerDay);
		Out.StashGramsAtStart = static_cast<float>(std::atof(RuleOf("FrontedProductGrams").c_str()));
		Out.Window = { std::atoi(RuleOf("SunriseHour").c_str()), std::atoi(RuleOf("SunsetHour").c_str()) };
		const std::string Second = RuleOf("SecondStrain");
		if (PlantData.Strains.count(Second) == 1)
		{
			Out.SecondPacket = { Second, std::atoi(RuleOf("SecondSeedCount").c_str()), std::atoi(RuleOf("SecondSeedsDay").c_str()),
				std::atoi(RuleOf("SecondSeedsHour").c_str()), RuleOf("SecondSeedsGear") };
			Out.SecondStrain = &PlantData.Strain(Second);
		}
		return Out;
	}

	// Gives a world its plants' genes, so that male flowers left to open put seeds in the bud
	// (PlantSim::AdvancePlantHour). The rules are the DT_GeneticsRules row named as the world's plant
	// rules are; a world whose row has genetics off is left as it was. The tables must outlive the world.
	[[maybe_unused]] void GiveGenetics(FWorld& World, const SimTest::FGeneticsData& Genetics)
	{
		if (Genetics.Rules.count(World.PlantRulesRow) == 0 || !Genetics.RulesRow(World.PlantRulesRow).bStrainGenetics
			|| Genetics.Lines.count(World.StrainRow) == 0)
		{
			return;
		}
		World.Genetics = &Genetics.RulesRow(World.PlantRulesRow);
		World.StarterLine = &Genetics.Line(World.StrainRow);
		World.SecondLine = World.SecondStrain != nullptr && Genetics.Lines.count(World.SecondPacket.Strain) == 1
			? &Genetics.Line(World.SecondPacket.Strain) : nullptr;
	}

	const FWorld& World()
	{
		static const FWorld Loaded = WorldOf("VersionOne", Plants(), Crafts(), Setup());
		return Loaded;
	}

	double RealMinutes(FMinute GameMinutes)
	{
		return World().RealMinutesOf(GameMinutes);
	}

	// A change to version one's opening days, played without touching the tables: the
	// opening-days test below plays each one and prints what it does to the week.
	// docs/proposals/opening-days.md explains each one. 0 or false keeps the tables' value.
	struct FVariant
	{
		const char* Name = "as the tables are";
		float BiologySpeed = 0.f;           // DT_PlantRules' BiologySpeed
		int FirstDay = 0;                   // every regular's first text comes on this day (DT_Customers' FirstDay)
		double RealMinutesPerGameDay = 0.0; // DT_GameRules'
		float StashGrams = 0.f;             // DT_GameRules' FrontedProductGrams: a stash jar of ready-to-sell buds in the closet on day 1 (below 0 for none)
		int HeadStartGameHours = 0;         // the starter pot comes with a sprout this many in-game hours old (not a column yet)
		bool bSleepsWhenIdle = false;       // every kind of player goes to bed once nothing is left to do today
		double RentUSD = 0.0;               // DT_Bills' Rent
		float StartWater = 0.f;             // DT_PlantRules' StartWater: how wet the pot is when the seed goes in
	};

	FWorld WorldFor(const FVariant& Variant)
	{
		FWorld Out = World();
		if (Variant.BiologySpeed > 0.f || Variant.StartWater > 0.f)
		{
			auto Rules = std::make_shared<PlantSim::FRules>(*Out.PlantRules);
			Rules->BiologySpeed = Variant.BiologySpeed > 0.f ? Variant.BiologySpeed : Rules->BiologySpeed;
			Rules->StartWater = Variant.StartWater > 0.f ? Variant.StartWater : Rules->StartWater;
			Out.OwnedPlantRules = Rules;
			Out.PlantRules = Rules.get();
		}
		if (Variant.FirstDay > 0 || Variant.RentUSD > 0.0)
		{
			auto Selling = std::make_shared<EconomySim::FSetup>(*Out.Selling);
			for (EconomySim::FCustomer& Customer : Selling->Customers)
			{
				Customer.FirstDay = Variant.FirstDay > 0 ? Variant.FirstDay : Customer.FirstDay;
			}
			if (Variant.RentUSD > 0.0 && !Selling->Bills.empty())
			{
				Selling->Bills[0].Amount = static_cast<FCents>(std::llround(Variant.RentUSD * 100.0));
			}
			Out.OwnedSelling = Selling;
			Out.Selling = Selling.get();
		}
		if (Variant.RealMinutesPerGameDay > 0.0)
		{
			Out.RealSecondsPerGameMinute = Variant.RealMinutesPerGameDay * 60.0 / static_cast<double>(EconomySim::MinutesPerDay);
		}
		Out.StashGramsAtStart = Variant.StashGrams != 0.f ? std::max(0.f, Variant.StashGrams) : Out.StashGramsAtStart;
		Out.HeadStartGameHours = Variant.HeadStartGameHours;
		Out.bEveryoneSleepsWhenIdle = Variant.bSleepsWhenIdle;
		return Out;
	}

	// Whether buds come off the plant too wet to sell, so they have to dry first (the grower's cut
	// with its wet weight on; version one's come off dry).
	bool CutsWet(const PlantSim::FRules& Rules)
	{
		return Rules.WetMoisture > Rules.SellableMaxMoisture;
	}

	// A capful of plant food when the soil runs low, the way the careful players feed. Only rules
	// that have feeding on let it run low.
	bool FeedIfLow(PlantSim::FPlant& Plant, const PlantSim::FRules& Rules)
	{
		if (Rules.FeedUseMultiplier <= 0.f || Plant.Stage == PlantSim::EStage::Seed || Plant.Feed >= Rules.FeedComfortMin + 0.05f)
		{
			return false;
		}
		PlantSim::Feed(Plant, 0.3f);
		return true;
	}

	// One hour of a careful grower's care when nobody is watching: water when it's getting
	// dry, the lamp at its best distance, food where the rules ask for it. Used for the sprout's
	// head start and the stash.
	void TendCarefully(PlantSim::FPlant& Plant, const FWorld& W)
	{
		if (Plant.Water < W.PlantRules->WaterComfortMin + 0.05f)
		{
			PlantSim::Water(Plant, *W.PlantRules, 0.8f);
		}
		FeedIfLow(Plant, *W.PlantRules);
		PlantSim::AdvanceGameHour(Plant, *W.Strain, *W.PlantRules, PlantSim::LightAtCanopy(W.Lamp, true, W.Lamp.BestDistanceCm));
	}

	// Buds as a careful grower would have cut them, scaled to the grams asked for: what a
	// stash already in the room would hold. Same strain, same rules, so it sells the same.
	PlantSim::FBatch StashBatch(const FWorld& W, float Grams)
	{
		PlantSim::FPlant Plant = PlantSim::NewPlant(*W.PlantRules);
		for (int Hour = 0; Hour < 24 * 60 && Plant.Stage != PlantSim::EStage::Ripe; ++Hour)
		{
			TendCarefully(Plant, W);
		}
		PlantSim::FBatch Batch;
		if (PlantSim::Harvest(Plant, *W.Strain, *W.PlantRules, W.PlantRules->DefaultTrimQuality, Batch))
		{
			if (CutsWet(*W.PlantRules))
			{
				Batch.Moisture = W.PlantRules->DryMoisture; // what's in the closet on day 1 is long since dry
				Batch.DryProgress = 1.f;
			}
			const float Weight = PlantSim::WeightGrams(Batch);
			Batch.DryGrams *= Weight > 0.f ? Grams / Weight : 0.f;
		}
		return Batch;
	}

	// -----------------------------------------------------------------------
	// The simulated players

	enum class ELampHabit
	{
		FollowsPlant,   // keeps the lamp at its best distance above the plant at every check
		FixesWhenWrong, // moves it only when it's clearly too close or too far
		LeavesIt        // hangs it once and forgets it
	};

	enum class EWeighHabit
	{
		Exact,       // handfuls, pinches, then crumbs until the scale shows the order's weight
		CloseEnough, // stops once the scale is within 0.2 g
		Rushed       // handfuls and pinches only, and stops 0.3 g short at worst
	};

	// What a player does with jars, in the grower's cut (Tools/cut-sweep.sh).
	// How a grower's cut player decides the buds are ready (slice 5, the loupe).
	enum class ECutBy
	{
		Resin,      // at the first look once the resin heads are all cloudy, which is what version one's players do
		BrownHairs, // at the first look once every hair is brown, which is early
		NextMorning // once ripe, at the first look before noon
	};

	// When a player who has the timer turns the lamp's dial to the flowering hours (slice 7).
	enum class EDial
	{
		Never,
		AtPlanting,  // the day a seed that needs the dark goes in
		AtWhiteHairs // at the first look that shows the plant is old enough and only waits for a night
	};

	enum class EJarring
	{
		Never,          // no jars
		AirsWhenDamp,   // jars the buds once dry, and opens a jar only when it's damp enough to mold
		AirsEveryVisit  // jars the buds once dry, and opens every jar at every visit
	};

	struct FStyle
	{
		const char* Name;
		int CheckEveryHours;           // looks at the plant this often while awake
		float WaterBelow;              // waters at a check if the pot is drier than this
		float PourShare;               // how much of a pot they pour
		ELampHabit Lamp;
		float LampStartCm;             // where FixesWhenWrong and LeavesIt hang the lamp, above the soil
		float CutAtFlowerProgress;     // cuts once the buds are this far along; 1 waits for ripe
		float TrimClean;               // share of clean cuts in the trim mini-game...
		float TrimSpread;              // ...give or take this much
		EWeighHabit Weigh;
		double PricePerGramUSD;        // 0 keeps the phone's starting price
		EconomySim::EHaggleAnswer Haggle;
		bool bSleepsWhenIdle;          // goes to bed as soon as there's nothing left to do today
		float ChoreTime = 1.f;         // how many times longer every chore takes them: 1 is a practised hand
		float MissesKnockChance = 0.f; // share of knocks they don't get to while awake; the customer waits, then leaves

		// Habits for the grower's cut (Tools/cut-sweep.sh). All off for version one's players, whose
		// weeks stay what they were. The session log has no lines for jars or plant food yet.
		float DryingSpeed = 0.f;            // how fast cut buds dry: 1 on the line, 2.5 by the lamp, 0 not at all
		bool bTakesDownWhenDry = false;     // takes buds off the line once dry, so they stop changing
		EJarring Jarring = EJarring::Never;
		bool bSellsFromJarOnly = false;     // doesn't offer buds that aren't in a jar
		bool bFeeds = false;                // a capful of plant food when the soil runs low
		bool bReplantsAtOnce = false;       // the next seed goes in on the same visit as the cut
		bool bPricesByBud = false;          // asks the phone's price times what the bud is worth

		// Habits for the cut's later slices: the loupe, capfuls, the second packet and the dial. Left as
		// they are, a player cuts by the resin, feeds as bFeeds says, and grows only the starter's seeds
		// under a lamp that is always on.
		ECutBy CutBy = ECutBy::Resin;
		int FirstCutByDay = 0;              // cuts the first plant at the last look before bed on this day, ripe or nearly, as the first days' lessons ask; 0 doesn't
		bool bFeedsByCapful = false;        // with bFeeds: a capful of the preset's size once the leaves pale with hunger
		float CapfulsAtOnce = 1.f;          // with bFeedsByCapful: how many go in when the leaves pale; 2 is "one for luck"
		bool bCapfulWithEveryCan = false;   // with bFeedsByCapful: one in every watering can as well, "to be safe"
		float CapfulsOnSeedling = 0.f;      // with bFeedsByCapful: this many at the first look after the seed is up, "to give it a start"
		int CountHoursAfterBrown = -1;      // with CutBy BrownHairs: no loupe, cut this many hours after first seeing every hair brown
		int CountHoursAfterBrownSecond = -1; // the same for the second packet's strain; under 0 uses the number above
		int CutAtCloudyPercent = -1;        // 0 or more: the loupe, cut once this much of the resin is cloudy
		int CountHoursAfterFlower = -1;     // 0 or more: no loupe and no hairs, cut this many hours after first seeing flower
		int SecondSeeds = 0;                // plants this many of the second packet's seeds, as soon as it has come and the pot is free
		EDial Dial = EDial::Never;
		int DialOnHour = 6;                 // the flowering hours they turn the dial to
		int DialOffHour = 18;
		bool bKeepsNights = true;           // leaves the closet shut while the dial has the lamp off
		bool bWatersBeforeDark = false;     // at the last look before the lamp goes off, fills a pot that wouldn't last the dark
		bool bPicksMaleFlowers = false;     // picks them off at the look that shows them
		bool bSellsBestFirst = false;       // fills an order from the best bud that is ready, not the oldest

		// Habits for haggling at the door (docs/mechanics/16-the-price-at-the-door.md), where pushes are on.
		float BagShare = 1.f;               // the share of the ordered grams they weigh out: 0.89 is a bag 11% short, on purpose
		bool bAsksTheirLimit = false;       // sets each customer's own limit as the price, just before the yes
	};

	using EconomySim::EHaggleAnswer;
	const FStyle Careful{ "careful", 1, 0.35f, 0.8f, ELampHabit::FollowsPlant, 0.f, 1.f, 0.95f, 0.04f,
		EWeighHabit::Exact, 0.0, EHaggleAnswer::MeetInMiddle, false };
	const FStyle Casual{ "casual", 3, 0.25f, 0.8f, ELampHabit::FixesWhenWrong, 70.f, 1.f, 0.75f, 0.1f,
		EWeighHabit::CloseEnough, 0.0, EHaggleAnswer::MeetInMiddle, false };
	const FStyle Careless{ "careless", 8, 0.15f, 0.8f, ELampHabit::LeavesIt, 70.f, 1.f, 0.5f, 0.15f,
		EWeighHabit::Rushed, 0.0, EHaggleAnswer::MeetInMiddle, false };
	const FStyle Impatient{ "impatient", 2, 0.3f, 0.8f, ELampHabit::FollowsPlant, 0.f, 0.8f, 0.8f, 0.1f,
		EWeighHabit::Exact, 0.0, EHaggleAnswer::MeetInMiddle, true };
	const FStyle Pushy{ "pushy", 1, 0.35f, 0.8f, ELampHabit::FollowsPlant, 0.f, 1.f, 0.95f, 0.04f,
		EWeighHabit::Exact, 11.0, EHaggleAnswer::Hold, false };

	const FStyle* const AllStyles[] = { &Careful, &Casual, &Careless, &Impatient, &Pushy };

	// Three more kinds of player for the balance sweep (Tools/balance-sweep.sh). The tests below
	// play the five above; these only answer "is the week fair to them too?".
	// Slow: does everything right, but every chore takes three times as long.
	const FStyle Slow{ "slow", 1, 0.35f, 0.8f, ELampHabit::FollowsPlant, 0.f, 1.f, 0.95f, 0.04f,
		EWeighHabit::Exact, 0.0, EHaggleAnswer::MeetInMiddle, false, 3.f, 0.f };
	// Misses the door: plays like the casual player, but doesn't get to half the knocks.
	const FStyle MissesDoor{ "misses-door", 3, 0.25f, 0.8f, ELampHabit::FixesWhenWrong, 70.f, 1.f, 0.75f, 0.1f,
		EWeighHabit::CloseEnough, 0.0, EHaggleAnswer::MeetInMiddle, false, 1.f, 0.5f };
	// Expert: the careful player's hands, the pushy player's price, and no time wasted awake.
	const FStyle Expert{ "expert", 1, 0.35f, 0.8f, ELampHabit::FollowsPlant, 0.f, 1.f, 0.95f, 0.04f,
		EWeighHabit::Exact, 11.0, EHaggleAnswer::Hold, true, 1.f, 0.f };

	[[maybe_unused]] const FStyle* const SweepStyles[] = { &Careful, &Casual, &Careless, &Impatient, &Pushy, &Slow, &MissesDoor, &Expert };

	// Version one's players with the grower's cut's habits on top, for its sweep (Tools/cut-sweep.sh)
	// and its test below. Careful, casual and slow dry on the line and jar. Careless dries by the lamp,
	// sells off the line, gives no food and asks the phone's price. The shortcut player is careful with
	// the plant and skips the finishing: the lamp, and straight off the line. Every one of them plants
	// the next seed on the visit they cut.
	FStyle CutHabits(const char* Name, FStyle Style)
	{
		Style.Name = Name;
		Style.DryingSpeed = 1.f; // on the line
		Style.Jarring = EJarring::AirsWhenDamp;
		Style.bSellsFromJarOnly = true;
		Style.bFeeds = true;
		Style.bReplantsAtOnce = true;
		Style.bPricesByBud = true;
		return Style;
	}

	FStyle SkipsFinishing(FStyle Style)
	{
		Style.DryingSpeed = 2.5f; // by the lamp
		Style.Jarring = EJarring::Never;
		Style.bSellsFromJarOnly = false;
		return Style;
	}

	std::vector<FStyle> CutPlayers()
	{
		FStyle CasualCut = CutHabits("casual", Casual);
		CasualCut.Jarring = EJarring::AirsEveryVisit;
		CasualCut.bSellsFromJarOnly = false;
		FStyle CarelessCut = SkipsFinishing(CutHabits("careless", Careless));
		CarelessCut.bFeeds = false;
		CarelessCut.bPricesByBud = false;
		return { CutHabits("careful", Careful), CasualCut, CarelessCut, CutHabits("slow", Slow), SkipsFinishing(CutHabits("shortcut", Careful)) };
	}

	// -----------------------------------------------------------------------
	// An in-memory disk for the save store

	class FMemoryDisk : public SaveSim::IStorage
	{
	public:
		std::map<std::string, SaveSim::FBytes> Files;

		bool Exists(const std::string& Name) override { return Files.count(Name) == 1; }
		bool Read(const std::string& Name, SaveSim::FBytes& Out) override
		{
			const auto Found = Files.find(Name);
			if (Found == Files.end())
			{
				return false;
			}
			Out = Found->second;
			return true;
		}
		bool Write(const std::string& Name, const SaveSim::FBytes& Bytes) override
		{
			Files[Name] = Bytes;
			return true;
		}
		bool Append(const std::string& Name, const SaveSim::FBytes& Bytes) override
		{
			SaveSim::FBytes& File = Files[Name];
			File.insert(File.end(), Bytes.begin(), Bytes.end());
			return true;
		}
		bool Rename(const std::string& From, const std::string& To) override
		{
			const auto Found = Files.find(From);
			if (Found == Files.end())
			{
				return false;
			}
			Files[To] = Found->second;
			Files.erase(From);
			return true;
		}
		bool Remove(const std::string& Name) override
		{
			Files.erase(Name);
			return true;
		}
	};

	// -----------------------------------------------------------------------
	// One week

	// The build a simulated player's session log says it came from.
	constexpr const char* SimulatedBuild = "week playthrough";

	struct FRunOptions
	{
		bool bSaveAndReload = false; // save as the game will, quit and reload every night and once mid-afternoon on day 4
		// With bSaveAndReload, the awkward moments as well. Each is a quit with no tidy-up, as a crash is.
		bool bReloadEveryStep = false;     // every ten waking minutes: half way through a job, on rent day, at any hour
		bool bReloadBetweenEvents = false; // before the player answers each text, knock and counter-offer: with somebody at the door
		bool bTickTrays = false;     // harvested buds tick every hour, as UProductBatchComponent does when the clock drives it
		// For the grower's cut's players (FStyle::DryingSpeed): buds that came off dry change on the line
		// too, as buds cut wet do. Off, a dry cut just sits there until it is jarred or sold.
		bool bDryBudsKeepDrying = false;
		bool bDiary = false;         // keep a line for everything that happens
		int LogFromDay = 0;          // keep the session log the game will keep, from this day's morning on; 0 keeps none

		// Comes back after a real day away before every game morning but the first, which is as often
		// as the browser game counts it (Tools/prototype/core/Away.cpp). Off: never away.
		bool bComesBack = false;

		// Runs the skills beside every action, as the server will: practice for what the player does,
		// and their levels into the crafting and the haggling. Null plays the week without that code.
		const SkillSim::FData* Skills = nullptr;
		SkillSim::FSkills StartingSkills;

		// Runs the player's Nerve beside every action, as the server will: a close call shortly before
		// each harvest, their hands into the crafting, and sleep. Null plays the week without that code.
		const NerveSim::FData* Nerve = nullptr;
		NerveSim::FNerve StartingNerve;
		// Keeps the recipe notebook as this demo version plays it, and works from it as soon as a
		// recipe is mastered. 0 plays the week without that code.
		int NotebookVersion = 0;
		CraftSim::FNotebook StartingNotebook;

		// The pocket scale's DT_GearWear row, as this demo version plays it: the scale drifts with
		// the days it is used, and nobody calibrates it. Null plays the week without that code.
		const GearSim::FWear* ScaleWear = nullptr;

		// Plays through this day instead of stopping after the first rent day. 0 stops there.
		// The day-by-day time numbers still cover only the first week.
		int LastDay = 0;
	};

	struct FDayLog
	{
		FMinute Awake = 0;
		FMinute Busy = 0;       // doing a chore: watering, the lamp, trimming, bagging, the door
		FMinute Neglected = 0;  // something needed doing and the player wasn't doing it
		FMinute Waiting = 0;    // nothing to do but wait for a knock that's coming tonight
		FMinute Idle = 0;       // nothing at all to do
		FMinute LongestIdle = 0;
		int BedHour = 0;
	};

	struct FWeekResult
	{
		// The grow
		FMinute FloweringMinute = -1; // the first plant's stage changes
		FMinute RipeMinute = -1;
		FMinute HarvestMinute = -1;
		float HarvestGrams = 0.f;
		float TrimFinish = 0.f;
		PlantSim::EGrade Grade = PlantSim::EGrade::Shake;
		bool bCutEarly = false;
		bool bCutOverripe = false;
		bool bPlantDied = false;
		int Harvests = 0;
		std::vector<PlantSim::FQuality> Cuts; // the report card of every plant cut, in order

		// Selling
		FMinute FirstSaleMinute = -1;
		double FirstSaleRealMinutes = -1.0;
		FMinute FirstOwnSaleMinute = -1;       // the first bag from a plant grown in the room
		double FirstOwnSaleRealMinutes = -1.0;
		int StashSales = 0;                    // bags sold from a stash that was in the room on day 1
		int Sales = 0;
		float GramsSold = 0.f;
		FCents MoneyIn = 0;
		FCents RentPaid = 0;
		int TextsTurnedAwayBeforeHarvest = 0;
		int TextsTurnedAway = 0;
		int TextsMissedAsleep = 0;
		int KnocksMissedAsleep = 0;
		int KnocksMissedAwake = 0;             // heard too late or not at all (FStyle::MissesKnockChance)
		int WalkedAway = 0;
		int Haggles = 0;       // times a regular came back at the price, at the door or by text
		int ExactBags = 0;
		int LightBags = 0;
		int HeavyBags = 0;
		int LightRemarks = 0;
		int HeavyRemarks = 0;
		int Refused = 0;
		int Grabs = 0;         // handfuls, pinches and crumbs on and off the scale
		int BagsFromNotes = 0; // sealed from the notebook, with no weighing by hand
		int ShortTrays = 0; // accepted orders the tray couldn't fill because an earlier bag from it came out heavy
		bool bPaidRent = false;
		FCents CashAfterRent = 0;
		float GramsLeft = 0.f;  // in trays and unsold bags the morning after rent
		float GramsLostDrying = 0.f; // only when trays tick

		// Over the grower's cut's two weeks (FRunOptions::Days), and only read by its sweep
		FCents Takings[2] = {};       // from sales up to rent day, and after it
		bool bPaidFirstRent = false;
		FCents CashAfterFirstRent = 0;
		float OwnDryGrams = 0.f;      // every cut of the room's own plants, at its dry weight
		std::vector<float> OwnScores; // the score of each bag sold from them
		FCents OwnTakings = 0;        // what those bags sold for...
		float OwnGramsSold = 0.f;     // ...and what they weighed
		float OwnUnsoldGrams = 0.f;   // of them, still in trays, jars and bags at the end

		// Time
		FDayLog Days[9];
		FMinute AwakeTotal = 0;
		EconomySim::FEconomy FinalEconomy; // the money side as the run leaves it

		CraftSim::FNotebook Notebook; // as the week leaves it

		// Checks
		std::vector<std::string> Problems; // anything two systems disagree on
		std::vector<std::string> Diary;
		std::string SessionLog; // the file's text, if the options asked for one
		EconomySim::FEvents Events;
		std::vector<SaveSim::FBytes> FinalState;
		int Reloads = 0;
		// What was going on when the save was loaded, so a test can check the awkward moments were really tried.
		int ReloadsAtDoor = 0;   // somebody was knocking, or standing in the door with a counter-offer
		int ReloadsHaggling = 0; // of those: the counter-offer was made and not answered
		int ReloadsTextOpen = 0; // an order text was waiting for a yes or no
		int ReloadsBagOwed = 0;    // an order was accepted and its bag not weighed yet
		int ReloadsBagWaiting = 0; // a sealed bag was set aside for a buyer who hadn't come for it yet
		int ReloadsHandsBusy = 0;  // in the minutes a bag takes: it was sealed and saved, and the work not yet done
		int ReloadsRentDay = 0;  // on the day rent is due, or the night it is taken
		int ReloadsRentDue = 0;  // the day before, when the phone reminds you
		float HeatVersionOneMax = 0.f;
		int HeatVersionOneResponses = 0;
		float HeatPreviewPeak = 0.f;
		HeatSim::EHeatEvent HeatPreviewTopCause = HeatSim::EHeatEvent::SaleAtDoor;
		int HeatPreviewLevel = -1;

		// Skills, when the run attaches them
		SkillSim::FSkills Skills;
		SkillSim::FPractices Practice;

		// The player's Nerve, when the run attaches it
		NerveSim::FNerve Nerve;
		float ShakiestHands = 1.f;
		// The grower's cut's later slices
		static constexpr int MostDays = 32;
		FCents CashAtBed[MostDays] = {};    // in the jar going to bed, by day
		FCents TakingsByDay[MostDays] = {}; // money from sales, by day
		std::vector<float> CutDryGrams;     // every cut in order, at its dry weight
		std::vector<int> CutSecond;         // 1 where that cut was the second packet's strain
		FMinute SecondPlantedMinute = -1;
		FMinute SecondFloweringMinute = -1;
		FMinute SecondHarvestMinute = -1;
		FMinute FirstSecondSaleMinute = -1; // the first bag of the second packet's bud sold
		FCents SecondTakings = 0;
		float SecondGramsSold = 0.f;
		int Capfuls = 0;
		int BrokenNights = 0;
		int PlantsWithMaleFlowers = 0;
		int SeededPlants = 0;
		int MoldyRefused = 0;               // bags turned down at the door for mold
	};

	class FWeek
	{
	public:
		FWeek(const FStyle& InStyle, std::uint64_t InSeed, FRunOptions InOptions, const FWorld& InWorld)
			: Style(InStyle), Seed(InSeed), Options(InOptions), W(InWorld)
		{
			Style.bSleepsWhenIdle = Style.bSleepsWhenIdle || W.bEveryoneSleepsWhenIdle;
		}

		FWeekResult Play();

	private:
		struct FTray
		{
			PlantSim::FBatch Batch;
			float Promised = 0.f; // grams set aside for accepted orders not yet bagged
			bool bTakenDown = false; // off the line, dry: nothing changes it any more (FStyle::bTakesDownWhenDry)
			bool bSecond = false;    // cut from a plant of the second packet
			bool bRefused = false;   // a bag from it was turned down for mold: the player stops offering it
		};
		struct FHeldBag
		{
			CraftSim::FBag Bag;
			int OrderId = -1;    // the order it is set aside for, -1 for none
			bool bStash = false; // weighed from the stash that was in the room on day 1, not grown here
			bool bSecond = false; // weighed from the second packet's bud
			int Tray = -1;       // the tray it was weighed from
			bool bMoldy = false; // turned down at the door for mold: never offered again
			int Number = 0;      // its place among the bags of the session log, from 1
		};
		struct FJob
		{
			int OrderId = 0;
			float Grams = 0.f;
			int Tray = 0;
		};

		FStyle Style;
		std::uint64_t Seed;
		FRunOptions Options;
		const FWorld& W;
		int StashTray = -1; // the tray holding the stash, if the world has one

		// The world's regulars, sizes and rent (a variant may have its own copy).
		const EconomySim::FSetup& Setup() const
		{
			return *W.Selling;
		}

		EconomySim::FEconomy Economy;
		PlantSim::FPlant Plant;
		bool bHasPlant = false;
		float LampCm = 0.f;
		int SeedsLeft = 0;
		// The grower's cut's later slices: the second packet's seeds, which strain is in the pot and her
		// genes where the world has them, the closet's door and dial, and when the last capful went in.
		int SecondSeedsLeft = 0;
		int SecondSeedsPlanted = 0;
		std::map<std::string, std::int32_t> PacketSeeds;
		std::map<std::string, std::int32_t> PacketItems;
		bool bPotIsSecond = false;
		bool bPotHasGenes = false;
		bool bPotCountedMaleFlowers = false;
		PlantSim::FPlantGenes PotGenes;
		PlantSim::FStrain PotOwnStrain;
		DaySim::FCloset Closet;
		FMinute LastCapful = -1000000;
		FMinute AllBrownSince = -1; // the first look at the plant in the pot that found every hair brown
		FMinute FlowerSince = -1;   // the first look that found it in flower
		bool bSeedlingFed = false;
		FMinute LookingAt = 0;
		CraftSim::FRandom SeedRolls;
		std::uint64_t SeedsPlanted = 0;
		int BaggiesLeft = 0;
		std::string ProductName; // typed the first time the player bags a harvest (feature 10)
		std::vector<FTray> Trays;
		std::vector<FHeldBag> Bags;
		std::vector<FJob> Jobs;
		CraftSim::FCrafter Crafter;
		CraftSim::FRandom Hands;
		CraftSim::FRandom TrimHands;
		CraftSim::FRandom DoorEars; // which knocks a player with MissesKnockChance doesn't get to
		GearSim::FGear PocketScale;
		FMinute HourClock = 0;
		FMinute BusyUntil = 0;
		FMinute NextCheck = 0;
		FMinute IdleRun = 0;
		FMinute AwakeBeforeToday = 0;
		FMinute WokeAt = 0;
		bool bAsleep = false;
		int Today = 1;
		HeatSim::FHeat HeatOff;
		HeatSim::FHeat HeatPreview;
		FMemoryDisk Disk;
		std::optional<SaveSim::FSaveStore> Store;
		SkillSim::FSkills SavedSkills; // the player's skills as the save holds them: untouched until first saved
		float HarvestedGrams = 0.f;
		float SealedGrams = 0.f;
		float SoldBagGrams = 0.f;
		float HarvestedDryGrams = 0.f; // the same without the water, which drying and airing take
		float SealedDryGrams = 0.f;
		bool bLogging = false;       // the session log has begun
		FMinute AwakeAtLogStart = 0; // the log counts real time from its own first line
		int BagsNumbered = 0;
		FWeekResult R;

		void Note(FMinute Minute, const std::string& Text)
		{
			if (Options.bDiary)
			{
				R.Diary.push_back("      " + Clock(Minute) + "  " + Text);
			}
		}

		// ---- The session log, kept as the game will keep it

		void Log(SessionSim::FLine Line, FMinute Minute, int Player = 1)
		{
			if (!bLogging)
			{
				return;
			}
			const FMinute AwakeSoFar = AwakeBeforeToday + (bAsleep ? 0 : Minute - WokeAt);
			Line.RealMs = std::llround(W.RealMinutesOf(AwakeSoFar - AwakeAtLogStart) * 60000.0);
			Line.GameMinute = Minute;
			Line.Player = Player;
			R.SessionLog += SessionSim::Format(Line);
		}

		void Log(const SessionSim::FLine& Line)
		{
			Log(Line, Economy.Minute);
		}

		void LogLamp()
		{
			Log(SessionSim::LampSet(PotKey, W.Lamp, LampCm, true));
		}

		void LogGrab(CraftSim::EGrab Grab, bool bAdded, float Grams, int Tray)
		{
			Log(SessionSim::Grabbed(ScaleKey, TrayKey(static_cast<size_t>(Tray)), Grab, bAdded, Grams));
		}

		// The first lines: what the save would hold at this moment, so the replay can start from it.
		void StartLog()
		{
			bLogging = true;
			AwakeAtLogStart = AwakeBeforeToday + (Economy.Minute - WokeAt);
			Log(SessionSim::Started(SimulatedBuild, W.Preset, Style.Name), Economy.Minute, 0);
			SaveSim::FClockSave Now;
			Now.GameMinutes = Economy.Minute;
			std::vector<SaveSim::FChange> State = MoneyAndShelfChanges();
			State.push_back({ { SaveSim::Section::Clock, "" }, false, SaveSim::WriteClock(Now) });
			State.push_back({ { SaveSim::Section::Plant, PotKey }, false, PotSection() });
			State.push_back({ { SaveSim::Section::Supplies, "" }, false, SuppliesSection() });
			State.push_back({ { SaveSim::Section::Scale, ScaleKey }, false, ScaleSection() });
			for (size_t Index = 0; Index < Trays.size(); ++Index)
			{
				State.push_back({ { SaveSim::Section::Batch, TrayKey(Index) }, false, TraySection(Index) });
			}
			for (const SaveSim::FChange& Change : State)
			{
				Log(SessionSim::State(Change.Id, Change.Section), Economy.Minute, 0);
			}
			BagsNumbered = 0;
			for (FHeldBag& Held : Bags)
			{
				Held.Number = ++BagsNumbered;
			}
		}

		void Problem(const std::string& Text)
		{
			R.Problems.push_back(std::string(Style.Name) + " seed " + std::to_string(Seed) + ", " + Clock(Economy.Minute) + ": " + Text);
		}

		// ---- Skills, beside the other models

		void Did(const char* Event, FMinute Minute)
		{
			if (Options.Skills != nullptr)
			{
				SkillSim::PracticeEvent(R.Skills, *Options.Skills, Event, Minute, R.Practice);
			}
		}

		CraftSim::FCrafter CrafterNow() const
		{
			CraftSim::FCrafter Now = Options.Skills != nullptr ? SkillSim::CrafterFor(R.Skills, *Options.Skills) : Crafter;
			if (Options.Nerve != nullptr)
			{
				Now.Steadiness = NerveSim::SteadinessAt(R.Nerve, *Options.Nerve, Economy.Minute);
			}
			return Now;
		}

		void Crafted(const char* RecipeRow, const CraftSim::FRecipe& Recipe, const CraftSim::FCraftResult& Result, FMinute Minute)
		{
			if (Options.Skills != nullptr)
			{
				SkillSim::PracticeCraft(R.Skills, *Options.Skills, RecipeRow, Result, Minute, R.Practice);
			}
			else
			{
				CraftSim::AddPractice(Crafter, Recipe, W.CraftRules, Result);
			}
		}

		// ---- The recipe notebook, beside the crafting

		CraftSim::FRules NotebookRules() const
		{
			return CraftSim::NotebookInVersion(W.CraftRules, Options.NotebookVersion);
		}

		void Noted(const char* RecipeRow, const CraftSim::FCraftResult& AsTheySawIt)
		{
			if (Options.NotebookVersion > 0)
			{
				CraftSim::WriteDown(R.Notebook, NotebookRules(), RecipeRow, AsTheySawIt);
			}
		}

		// Whether the player makes this one from their notes. They do as soon as they can.
		bool WorksFromNotes(const char* RecipeRow, const CraftSim::FRecipe& Recipe, const CraftSim::FCraftContext& Context) const
		{
			return Options.NotebookVersion > 0
				&& CraftSim::CheckCanRepeat(R.Notebook, NotebookRules(), RecipeRow, Recipe, Context) == CraftSim::ECraftCheck::Ok;
		}

		// The numbers of the plant in the pot: its strain's row, or its own where the world gives plants genes.
		const PlantSim::FStrain& StrainNow() const
		{
			return bPotHasGenes ? PotOwnStrain : bPotIsSecond ? *W.SecondStrain : *W.Strain;
		}

		const std::string& StrainRowNow() const
		{
			return bPotIsSecond ? W.SecondPacket.Strain : W.StrainRow;
		}

		// Whether this player's closet has a dial: the timer comes with the second packet.
		bool UsesCloset() const
		{
			return W.SecondStrain != nullptr && Style.SecondSeeds > 0;
		}

		// Seeds this player would plant now: the starter's, and the second packet's while they still mean to plant one.
		int SeedsInHand() const
		{
			return SeedsLeft + (SecondSeedsPlanted < Style.SecondSeeds ? SecondSeedsLeft : 0);
		}

		float PlantHeight() const
		{
			return bHasPlant ? PlantSim::HeightCm(Plant, StrainNow(), *W.PlantRules) : 0.f;
		}

		PlantSim::FLight LightNow() const
		{
			return PlantSim::LightAtCanopy(W.Lamp, true, LampCm - PlantHeight());
		}

		float TrayGrams(const FTray& Tray) const
		{
			return PlantSim::WeightGrams(Tray.Batch);
		}

		// Whether these buds can go to a buyer now: dry enough, and in a jar for a player who waits
		// for that. The stash is ready from the start.
		bool Sellable(size_t Index) const
		{
			if (static_cast<int>(Index) == StashTray)
			{
				return true;
			}
			const PlantSim::FBatch& Batch = Trays[Index].Batch;
			if (Trays[Index].bRefused || (Style.bSellsFromJarOnly && Batch.Stage != PlantSim::EBatchStage::Curing))
			{
				return false;
			}
			return Batch.Moisture <= W.PlantRules->SellableMaxMoisture;
		}

		int RentDay() const
		{
			return Setup().Bills.empty() ? 7 : Setup().Bills[0].FirstDueDay;
		}

		// ---- Saving, as the game will: each thing writes its own section when it changes.

		SaveSim::FSection PotSection() const
		{
			SaveSim::FPlantSave Pot;
			Pot.bHasPlant = bHasPlant;
			Pot.StrainRow = StrainRowNow();
			Pot.RulesRow = W.PlantRulesRow;
			Pot.Plant = Plant;
			Pot.LampLightOutput = W.Lamp.LightOutput;
			Pot.LampBestDistanceCm = W.Lamp.BestDistanceCm;
			Pot.LampBurnDistanceCm = W.Lamp.BurnDistanceCm;
			Pot.LampHeightAboveSoilCm = LampCm;
			Pot.bLampOn = true;
			return SaveSim::WritePlant(Pot);
		}

		SaveSim::FSection TraySection(size_t Index) const
		{
			SaveSim::FBatchSave Tray;
			Tray.bHasBatch = true;
			Tray.RulesRow = W.PlantRulesRow;
			Tray.Batch = Trays[Index].Batch;
			return SaveSim::WriteBatch(Tray);
		}

		static std::string TrayKey(size_t Index)
		{
			return "Tray" + std::to_string(Index + 1);
		}

		static constexpr const char* PotKey = "Pot1";
		static constexpr const char* ShelfKey = "Shelf";
		static constexpr const char* ScaleKey = "Scale";
		static constexpr const char* BaggieRow = "Baggies_100";

		SaveSim::FSection ShelfSection() const
		{
			SaveSim::FBagsSave Shelf;
			for (const FHeldBag& Held : Bags)
			{
				Shelf.Bags.push_back(SaveSim::FBagSave{ SaveSim::FirstProductSaveKey, BaggieRow, Held.Bag });
			}
			return SaveSim::WriteBags(Shelf);
		}

		SaveSim::FSection SuppliesSection() const
		{
			SaveSim::FSuppliesSave Supplies;
			Supplies.Seeds[W.StrainRow] = SeedsLeft;
			Supplies.Items[BaggieRow] = BaggiesLeft;
			return SaveSim::WriteSupplies(Supplies);
		}

		SaveSim::FSection ScaleSection() const
		{
			SaveSim::FScaleSave Scale;
			Scale.Random = Hands; // the pan is empty between bags
			Scale.Gear = PocketScale;
			return SaveSim::WriteScale(Scale);
		}

		SaveSim::FSection ProductSection() const
		{
			SaveSim::FProductSave Product;
			Product.Name = ProductName;
			Product.StrainRow = W.StrainRow;
			return SaveSim::WriteProduct(Product);
		}

		// The cash jar, the regulars and their orders, and the rent, with the shelf of bags:
		// a sale changes both, so they are always saved as one action.
		std::vector<SaveSim::FChange> MoneyAndShelfChanges() const
		{
			std::vector<SaveSim::FChange> Changes = SaveSim::EconomyChanges(SaveSim::WriteEconomy(Economy, Setup()));
			Changes.push_back({ { SaveSim::Section::Bags, ShelfKey }, false, ShelfSection() });
			return Changes;
		}

		void SaveAction(std::vector<SaveSim::FChange> Changes)
		{
			if (Store)
			{
				// Practice comes from the work saved here, so the player's skills go in the same action.
				if (Options.Skills != nullptr && std::memcmp(&R.Skills, &SavedSkills, sizeof(SavedSkills)) != 0)
				{
					SaveSim::FPlayerSave Player;
					Player.Skills = R.Skills;
					Changes.push_back({ { SaveSim::Section::Player, SaveSim::SoloPlayerSaveKey }, false, SaveSim::WritePlayer(Player, *Options.Skills) });
					SavedSkills = R.Skills;
				}
				Store->Apply(std::move(Changes));
			}
		}

		// The pot writes itself every in-game hour, with the clock. Planting also uses a seed.
		void SavePot(bool bUsedSeed = false)
		{
			SaveSim::FClockSave Now;
			Now.GameMinutes = Economy.Minute;
			std::vector<SaveSim::FChange> Changes = { { { SaveSim::Section::Clock, "" }, false, SaveSim::WriteClock(Now) },
				{ { SaveSim::Section::Plant, "Pot1" }, false, PotSection() } };
			if (bUsedSeed)
			{
				Changes.push_back({ { SaveSim::Section::Supplies, "" }, false, SuppliesSection() });
			}
			SaveAction(std::move(Changes));
		}

		void SaveTray(size_t Index)
		{
			SaveAction({ { { SaveSim::Section::Batch, TrayKey(Index) }, false, TraySection(Index) } });
		}

		// With bReloadBetweenEvents, the game closes right here and is started again. The game wrote
		// the money side when the clock moved and after each choice, so that is what is on disk.
		void QuitHere(const char* When)
		{
			if (Options.bSaveAndReload && Options.bReloadBetweenEvents && Store)
			{
				SaveAction(MoneyAndShelfChanges());
				Reload(When);
			}
		}

		// What the player was in the middle of when the game closed.
		void CountMoment()
		{
			bool bAtDoor = false;
			bool bHaggling = false;
			bool bTextOpen = false;
			for (const EconomySim::FOrder& Order : Economy.Orders)
			{
				bAtDoor = bAtDoor || Order.Status == EconomySim::EOrderStatus::AtDoor || Order.Status == EconomySim::EOrderStatus::Haggling;
				bHaggling = bHaggling || Order.Status == EconomySim::EOrderStatus::Haggling;
				bTextOpen = bTextOpen || Order.Status == EconomySim::EOrderStatus::Texted;
			}
			const int Day = EconomySim::DayOf(Economy.Minute);
			bool bRentDay = false;
			bool bRentDue = false;
			for (const EconomySim::FBillState& Bill : Economy.Bills)
			{
				bRentDay = bRentDay || Bill.NextDueDay == Day;
				bRentDue = bRentDue || Bill.NextDueDay == Day + 1;
			}
			R.ReloadsAtDoor += bAtDoor ? 1 : 0;
			R.ReloadsHaggling += bHaggling ? 1 : 0;
			R.ReloadsTextOpen += bTextOpen ? 1 : 0;
			// A bag is saved in one piece the moment it is sealed, so no save holds half a bag. What a
			// save can hold of a job half done is its two ends: the order taken with the bag still to
			// weigh, and the bag sealed with its buyer still to come.
			bool bBagWaiting = false;
			for (const FHeldBag& Held : Bags)
			{
				bBagWaiting = bBagWaiting || Held.OrderId >= 0;
			}
			R.ReloadsBagOwed += Jobs.empty() ? 0 : 1;
			R.ReloadsBagWaiting += bBagWaiting ? 1 : 0;
			R.ReloadsHandsBusy += !bAsleep && Economy.Minute < BusyUntil ? 1 : 0;
			R.ReloadsRentDay += bRentDay ? 1 : 0;
			R.ReloadsRentDue += bRentDue ? 1 : 0;
		}

		// Loads the save into a fresh copy of the game, as if the player had quit and started it again.
		// Everything the game keeps comes back from the save: the clock, the pot, the trays, the cash
		// jar, the regulars and their orders, the rent, the shelf of bags, the seeds and baggies left,
		// the product's name, the scale and, when the run has them, the player's skills. Only the
		// simulated player's own plans are carried across by hand: which bag is for whom, and what is
		// still to bag.
		void Reload(const char* When)
		{
			Store.emplace(Disk, "Run");
			const SaveSim::FLoadReport Report = Store->Load(&SaveSim::CheckVersions);
			R.Reloads += 1;
			CountMoment();
			if (!Report.bLoaded || !Report.bCanWrite)
			{
				Problem(std::string("the save didn't load ") + When + ": " + Report.Problem);
				return;
			}
			std::string Why;
			SaveSim::FClockSave SavedClock;
			const SaveSim::FSection* ClockSection = Store->Find(SaveSim::Section::Clock, "");
			const SaveSim::FSection* PotFound = Store->Find(SaveSim::Section::Plant, "Pot1");
			// Closed in the run's first hour, before the pot's first write: a save without a clock or
			// a pot is a run at its first minute with a pot nobody has touched, which is where it was.
			const bool bNothingYet = ClockSection == nullptr && PotFound == nullptr && !bHasPlant && HourClock == At(1, Setup().Rules.WakeUpHour);
			if (bNothingYet)
			{
				Plant = PlantSim::FPlant();
				LampCm = 0.f;
			}
			else if (ClockSection == nullptr || !SaveSim::ReadClock(*ClockSection, SavedClock, Why))
			{
				Problem(std::string("no clock in the save ") + When + " " + Why);
			}
			else if (SavedClock.GameMinutes > Economy.Minute || SavedClock.GameMinutes < HourClock - MinutesPerHour)
			{
				Problem("the saved clock (" + Clock(SavedClock.GameMinutes) + ") and the game clock disagree");
			}

			SaveSim::FPlantSave Pot;
			if (!bNothingYet)
			{
				if (PotFound == nullptr || !SaveSim::ReadPlant(*PotFound, Pot, Why))
				{
					Problem(std::string("the pot didn't come back ") + When + " " + Why);
					return;
				}
				if (Pot.StrainRow != W.StrainRow || Pot.RulesRow != W.PlantRulesRow)
				{
					Problem("the pot came back with the wrong rows: " + Pot.StrainRow + ", " + Pot.RulesRow);
				}
				bHasPlant = Pot.bHasPlant;
				Plant = bHasPlant ? Pot.Plant : PlantSim::FPlant();
				LampCm = Pot.LampHeightAboveSoilCm;
			}

			for (size_t Index = 0; Index < Trays.size(); ++Index)
			{
				SaveSim::FBatchSave Tray;
				const SaveSim::FSection* TrayFound = Store->Find(SaveSim::Section::Batch, TrayKey(Index));
				if (TrayFound == nullptr || !SaveSim::ReadBatch(*TrayFound, Tray, Why) || !Tray.bHasBatch)
				{
					Problem("tray " + std::to_string(Index + 1) + " didn't come back " + When + " " + Why);
					continue;
				}
				Trays[Index].Batch = Tray.Batch;
			}
			if (Store->Find(SaveSim::Section::Batch, TrayKey(Trays.size())) != nullptr)
			{
				Problem(std::string("the save holds a tray the game doesn't have ") + When);
			}

			// The money side loads into a fresh economy; the saved random stream replaces its seed.
			EconomySim::FEvents Ignored;
			EconomySim::FEconomy Fresh = EconomySim::NewEconomy(Setup(), At(1, Setup().Rules.WakeUpHour), Seed + 1000, Ignored);
			std::vector<std::string> Notes;
			if (!SaveSim::ReadEconomy(Store->Find(SaveSim::Section::Money, ""), Store->Find(SaveSim::Section::Orders, ""),
					Store->Find(SaveSim::Section::Bills, ""), Setup(), Fresh, Notes, Why))
			{
				Problem(std::string("the cash jar and orders didn't come back ") + When + " " + Why);
			}
			else
			{
				Economy = Fresh;
			}
			for (const std::string& Line : Notes)
			{
				Problem(std::string("the money side left something out ") + When + ": " + Line);
			}

			SaveSim::FBagsSave Shelf;
			const SaveSim::FSection* ShelfFound = Store->Find(SaveSim::Section::Bags, ShelfKey);
			if (!Bags.empty() && (ShelfFound == nullptr || !SaveSim::ReadBags(*ShelfFound, Shelf, Why)))
			{
				Problem(std::string("the shelf of bags didn't come back ") + When + " " + Why);
			}
			else if (Shelf.Bags.size() != Bags.size())
			{
				Problem(std::string("the shelf came back with a different number of bags ") + When);
			}
			else
			{
				for (size_t Index = 0; Index < Bags.size(); ++Index)
				{
					Bags[Index].Bag = Shelf.Bags[Index].Bag; // the player still remembers which bag is for whom (and the test, which came from the stash)
				}
			}

			SaveSim::FSuppliesSave Supplies;
			const SaveSim::FSection* SuppliesFound = Store->Find(SaveSim::Section::Supplies, "");
			if (SuppliesFound == nullptr || !SaveSim::ReadSupplies(*SuppliesFound, Supplies, Why)
				|| Supplies.Seeds.count(W.StrainRow) == 0 || Supplies.Items.count(BaggieRow) == 0)
			{
				Problem(std::string("the seeds and baggies didn't come back ") + When + " " + Why);
			}
			else
			{
				SeedsLeft = Supplies.Seeds[W.StrainRow];
				BaggiesLeft = Supplies.Items[BaggieRow];
			}

			SaveSim::FScaleSave Scale;
			const SaveSim::FSection* ScaleFound = Store->Find(SaveSim::Section::Scale, ScaleKey);
			if (ScaleFound == nullptr || !SaveSim::ReadScale(*ScaleFound, Scale, Why))
			{
				Problem(std::string("the scale didn't come back ") + When + " " + Why);
			}
			else
			{
				Hands = Scale.Random;
				PocketScale = Scale.Gear;
			}

			SaveSim::FProductSave Product;
			const SaveSim::FSection* ProductFound = Store->Find(SaveSim::Section::Product, SaveSim::FirstProductSaveKey);
			if (!ProductName.empty() && (ProductFound == nullptr || !SaveSim::ReadProduct(*ProductFound, Product, Why)))
			{
				Problem(std::string("the product's name didn't come back ") + When + " " + Why);
			}
			else
			{
				ProductName = Product.Name;
			}

			if (Options.Skills != nullptr)
			{
				// A save without the section holds a player whose skills nothing has touched.
				SaveSim::FPlayerSave Player;
				const SaveSim::FSection* PlayerFound = Store->Find(SaveSim::Section::Player, SaveSim::SoloPlayerSaveKey);
				if (PlayerFound != nullptr && !SaveSim::ReadPlayer(*PlayerFound, *Options.Skills, Player, Why))
				{
					Problem(std::string("the player's skills didn't come back ") + When + " " + Why);
				}
				else
				{
					R.Skills = Player.Skills;
					SavedSkills = Player.Skills;
				}
			}
		}

		// ---- The clock: every in-game hour, asleep or awake.

		void TendTo(FMinute Now)
		{
			while (HourClock + MinutesPerHour <= Now)
			{
				const FMinute Then = HourClock + MinutesPerHour;
				PlantSim::FLight Light = LightNow();
				PlantSim::FSurroundings Around;
				if (UsesCloset())
				{
					// The dial and the door decide the light (DaySim::TakeHour, before the plant's hour).
					const DaySim::FClosetHour Hour = DaySim::TakeHour(Closet, Then, W.Window);
					Light = PlantSim::LightAtCanopy(W.Lamp, Hour.bLampOn, LampCm - PlantHeight());
					Around.bRoomLight = Hour.bRoomLight;
				}
				float Smell = 0.f;
				if (bHasPlant)
				{
					const PlantSim::FPlant Before = Plant;
					std::uint32_t Happened = 0;
					if (bPotHasGenes)
					{
						Happened = PlantSim::AdvancePlantHour(Plant, PotGenes, *W.Genetics, *W.PlantRules, Light, Around);
						if ((Happened & PlantSim::Event::SeededItself) != 0)
						{
							PotOwnStrain = PlantSim::Express(PotGenes, *W.Genetics);
							R.SeededPlants += 1;
							Note(Then, "her own pollen reached the buds: seeds");
						}
					}
					else
					{
						Happened = PlantSim::AdvanceGameHour(Plant, StrainNow(), *W.PlantRules, Light, Around);
					}
					R.BrokenNights += (Happened & PlantSim::Event::NightBroken) != 0 ? 1 : 0;
					if ((Happened & PlantSim::Event::GrewMaleFlowers) != 0 && !bPotCountedMaleFlowers)
					{
						bPotCountedMaleFlowers = true;
						R.PlantsWithMaleFlowers += 1;
						Note(Then, "male flowers among the buds");
					}
					if (bPotIsSecond && (Happened & PlantSim::Event::StageChanged) != 0 && Plant.Stage == PlantSim::EStage::Flowering
						&& R.SecondFloweringMinute < 0)
					{
						R.SecondFloweringMinute = Then;
					}
					Log(SessionSim::PlantHours(PotKey, 1), Then, 0);
					if ((Happened & PlantSim::Event::StageChanged) != 0)
					{
						Log(SessionSim::StageChanged(PotKey, Plant.Stage), Then, 0);
					}
					if (Options.Skills != nullptr)
					{
						SkillSim::PracticePlantHour(R.Skills, *Options.Skills, Before, Plant, Happened, *W.PlantRules, Then, R.Practice);
					}
					if ((Happened & PlantSim::Event::Died) != 0)
					{
						R.bPlantDied = true;
						Note(Then, "the plant died");
					}
					if ((Happened & PlantSim::Event::StageChanged) != 0 && R.HarvestMinute < 0)
					{
						if (Plant.Stage == PlantSim::EStage::Flowering && R.FloweringMinute < 0)
						{
							R.FloweringMinute = Then;
							Note(Then, "the plant started flowering");
						}
						if (Plant.Stage == PlantSim::EStage::Ripe && R.RipeMinute < 0)
						{
							R.RipeMinute = Then;
							Note(Then, std::string("the plant is ripe") + (bAsleep ? " (the player is asleep)" : ""));
						}
					}
					const float ClosetCut[] = { W.ClosetSmellCut };
					Smell += HeatSim::SmellReachingHallway(PlantSim::SmellOf(Plant, StrainNow(), *W.PlantRules), ClosetCut, 1);
				}
				for (size_t Index = 0; Index < Trays.size(); ++Index)
				{
					if (Options.bTickTrays)
					{
						const float Before = TrayGrams(Trays[Index]);
						PlantSim::AdvanceBatchGameHour(Trays[Index].Batch, *W.PlantRules, 1.f);
						Log(SessionSim::TrayHours(TrayKey(Index), 1, 1.f), HourClock + MinutesPerHour, 0);
						R.GramsLostDrying += Before - TrayGrams(Trays[Index]);
						SaveTray(Index);
					}
					else if (static_cast<int>(Index) != StashTray && !Trays[Index].bTakenDown)
					{
						// The grower's cut: buds that came off wet dry where they hang, and a jar cures.
						PlantSim::FBatch& Batch = Trays[Index].Batch;
						if (Batch.Stage == PlantSim::EBatchStage::Curing
							|| (Style.DryingSpeed > 0.f && (CutsWet(*W.PlantRules) || Options.bDryBudsKeepDrying)))
						{
							PlantSim::AdvanceBatchGameHour(Batch, *W.PlantRules, Style.DryingSpeed);
							Log(SessionSim::TrayHours(TrayKey(Index), 1, Style.DryingSpeed), HourClock + MinutesPerHour, 0);
							SaveTray(Index);
						}
					}
					Smell += PlantSim::SmellOf(Trays[Index].Batch, *W.PlantRules); // on the table, in the open
				}
				HourClock += MinutesPerHour;
				if (Options.Skills != nullptr)
				{
					SkillSim::AdvanceTo(R.Skills, *Options.Skills, HourClock);
				}

				HeatSim::FHourConditions Conditions;
				Conditions.SmellInHallway = std::min(10.f, Smell);
				const HeatSim::FHourReport Off = HeatSim::AdvanceGameHour(HeatOff, HeatVersionOne().Data, Conditions);
				R.HeatVersionOneMax = std::max(R.HeatVersionOneMax, Off.Heat);
				R.HeatVersionOneResponses += Off.Response != HeatSim::EResponse::None ? 1 : 0;
				const HeatSim::FHourReport Preview = HeatSim::AdvanceGameHour(HeatPreview, HeatFullDemo().Data, Conditions);
				if (Preview.Heat > R.HeatPreviewPeak)
				{
					R.HeatPreviewPeak = Preview.Heat;
					R.HeatPreviewLevel = Preview.Level;
					HeatSim::EHeatEvent Top[1];
					if (HeatSim::TopCauses(HeatSim::Breakdown(HeatPreview, HeatFullDemo().Data), Top, 1) == 1)
					{
						R.HeatPreviewTopCause = Top[0];
					}
				}
				SavePot(); // the pot writes itself every in-game hour
			}
		}

		// ---- The plant

		bool PlantNeedsSomething() const
		{
			if (!bHasPlant)
			{
				return SeedsInHand() > 0;
			}
			if (Plant.Stage == PlantSim::EStage::Dead)
			{
				return true;
			}
			return Plant.Water < W.PlantRules->WaterComfortMin || LightNow().Burn > 0.f
				|| (PlantSim::CanHarvest(Plant) && Plant.Stage >= PlantSim::EStage::Ripe);
		}

		bool WantsToCut() const
		{
			if (!bHasPlant || !PlantSim::CanHarvest(Plant))
			{
				return false;
			}
			const bool bRipe = Plant.Stage == PlantSim::EStage::Ripe || Plant.Stage == PlantSim::EStage::Overripe;
			// The lesson of the first harvest: cut tonight, so the buds dry overnight and the pot is free.
			if (Style.FirstCutByDay > 0 && R.Harvests == 0 && Plant.Stage == PlantSim::EStage::Flowering
				&& EconomySim::DayOf(LookingAt) >= Style.FirstCutByDay
				&& LookingAt + Style.CheckEveryHours * MinutesPerHour >= At(EconomySim::DayOf(LookingAt), Setup().Rules.NightStartHour))
			{
				return true;
			}
			if (Style.CutAtCloudyPercent >= 0)
			{
				return PlantSim::Ripeness(Plant, StrainNow(), *W.PlantRules) * 100.f >= static_cast<float>(Style.CutAtCloudyPercent);
			}
			if (Style.CountHoursAfterFlower >= 0)
			{
				return FlowerSince >= 0 && LookingAt >= FlowerSince + Style.CountHoursAfterFlower * MinutesPerHour;
			}
			if (Style.CutBy == ECutBy::BrownHairs && W.PlantRules->HairsBrownRipeness > 0.f)
			{
				const int Count = bPotIsSecond && Style.CountHoursAfterBrownSecond >= 0 ? Style.CountHoursAfterBrownSecond : Style.CountHoursAfterBrown;
				if (Count >= 0)
				{
					// "Brown, then count": this player never looks at the resin.
					return AllBrownSince >= 0 && LookingAt >= AllBrownSince + Count * MinutesPerHour;
				}
				return bRipe || (Plant.Stage == PlantSim::EStage::Flowering
					&& PlantSim::LookOf(Plant, StrainNow(), *W.PlantRules).BrownHairShare >= 1.f);
			}
			if (Style.CutBy == ECutBy::NextMorning)
			{
				return bRipe && EconomySim::HourOf(LookingAt) < 12;
			}
			if (bRipe)
			{
				return true;
			}
			// By the seed's own ripeness, which is the flowering progress where seeds have no hour of their own.
			return Plant.Stage == PlantSim::EStage::Flowering
				&& PlantSim::Ripeness(Plant, StrainNow(), *W.PlantRules) >= Style.CutAtFlowerProgress;
		}

		FMinute HarvestAndTrim(FMinute Now)
		{
			const float Clean = std::clamp(Style.TrimClean + Style.TrimSpread * (2.f * CraftSim::NextUnit(TrimHands) - 1.f), 0.f, 1.f);
			if (Options.Nerve != nullptr)
			{
				NerveSim::Feel(R.Nerve, *Options.Nerve, "Heat.Knock.Police", Now - 10);
				R.ShakiestHands = std::min(R.ShakiestHands, CrafterNow().Steadiness);
			}
			CraftSim::FCraftContext Context;
			Context.bKnowsRecipe = CraftSim::Knows({}, VersionOneLessons(), "Trim_Hand");
			Context.bAtStation = true; // the table
			Context.bHasTool = true;   // the scissors
			Context.InputsOnHand[0] = 1.f; // the plant they're cutting
			const CraftSim::FCraftResult Trim = WorksFromNotes("Trim_Hand", *W.Trim, Context)
				? CraftSim::CraftFromNotes(R.Notebook, NotebookRules(), "Trim_Hand", *W.Trim, CrafterNow(), Context)
				: CraftSim::Craft(*W.Trim, W.CraftRules, CrafterNow(), &Clean, 1, 0.f);
			Crafted("Trim_Hand", *W.Trim, Trim, Now);
			Noted("Trim_Hand", Trim);
			FTray Tray;
			if (!PlantSim::Harvest(Plant, StrainNow(), *W.PlantRules, Trim.Finish, Tray.Batch))
			{
				Problem("the plant model wouldn't cut a plant it said could be harvested");
				return 0;
			}
			Tray.bSecond = bPotIsSecond;
			R.CutDryGrams.push_back(Tray.Batch.DryGrams / (1.f - W.PlantRules->DryMoisture));
			R.CutSecond.push_back(bPotIsSecond ? 1 : 0);
			if (bPotIsSecond && R.SecondHarvestMinute < 0)
			{
				R.SecondHarvestMinute = Now;
			}
			const PlantSim::FQuality Quality = PlantSim::GradeBatch(Tray.Batch, *W.PlantRules);
			if (!Quality.bReadyToSell && !CutsWet(*W.PlantRules))
			{
				Problem("version one's harvest isn't ready to sell straight off the plant");
			}
			HarvestedDryGrams += Tray.Batch.DryGrams;
			R.OwnDryGrams += Tray.Batch.DryGrams / (1.f - W.PlantRules->DryMoisture);
			R.Harvests += 1;
			R.Cuts.push_back(Quality);
			Did(SkillSim::GameEvent::PlantHarvested, Now);
			if (R.HarvestMinute < 0)
			{
				R.HarvestMinute = Now;
				R.HarvestGrams = Quality.WeightGrams;
				R.TrimFinish = Trim.Finish;
				R.Grade = Quality.Grade;
				R.bCutEarly = Plant.Stage == PlantSim::EStage::Flowering;
				R.bCutOverripe = Plant.Stage == PlantSim::EStage::Overripe;
			}
			Note(Now, "cut and trimmed the plant: " + SimTest::Num(Quality.WeightGrams) + " g, trim " + SimTest::Num(Trim.Finish)
				+ (Plant.Stage == PlantSim::EStage::Overripe ? " (overripe)" : Plant.Stage == PlantSim::EStage::Flowering ? " (early)" : ""));
			HarvestedGrams += Quality.WeightGrams;
			Trays.push_back(Tray);
			Log(SessionSim::Harvested(PotKey, TrayKey(Trays.size() - 1), Clean, Trim.Finish, Quality.WeightGrams));
			bHasPlant = false;
			Plant = PlantSim::FPlant();
			bPotIsSecond = false;
			bPotHasGenes = false;
			if (Store)
			{
				// A harvest changes two things at once: the pot empties and a tray fills.
				Store->Apply({ { { SaveSim::Section::Plant, "Pot1" }, false, PotSection() },
					{ { SaveSim::Section::Batch, TrayKey(Trays.size() - 1) }, false, TraySection(Trays.size() - 1) } });
			}
			return static_cast<FMinute>(std::lround(Trim.WorkMinutes));
		}

		// What the grower's cut's players do with cut buds at each visit: take down or jar what's dry,
		// and air the jars. Version one's players do none of it. Returns the minutes it took.
		FMinute JarChores()
		{
			FMinute Work = 0;
			for (size_t Index = 0; Index < Trays.size(); ++Index)
			{
				FTray& Tray = Trays[Index];
				if (static_cast<int>(Index) == StashTray || !(Tray.Batch.DryGrams > 0.01f))
				{
					continue;
				}
				const bool bDry = !CutsWet(*W.PlantRules) || Tray.Batch.DryProgress >= 1.f;
				if (Tray.Batch.Stage == PlantSim::EBatchStage::Drying && bDry)
				{
					if (Style.Jarring != EJarring::Never)
					{
						PlantSim::MoveToJar(Tray.Batch, *W.PlantRules);
						SaveTray(Index);
						Work += 5;
					}
					else if (Style.bTakesDownWhenDry)
					{
						Tray.bTakenDown = true;
					}
				}
				if (Tray.Batch.Stage == PlantSim::EBatchStage::Curing && (Style.Jarring == EJarring::AirsEveryVisit
						|| PlantSim::JarWaterActivity(Tray.Batch, *W.PlantRules) > W.PlantRules->JarMoldActivity))
				{
					PlantSim::Burp(Tray.Batch, *W.PlantRules);
					SaveTray(Index);
					Work += 2;
				}
			}
			return Work;
		}

		FMinute PlantSeed(FMinute Now)
		{
			bPotIsSecond = SecondSeedsLeft > 0 && SecondSeedsPlanted < Style.SecondSeeds;
			bPotCountedMaleFlowers = false;
			Plant = PlantSim::NewPlant(*W.PlantRules);
			// Each seed ripens a little early or late where the rules have a spread; without one this does nothing.
			PlantSim::RollRipening(Plant, *W.PlantRules, CraftSim::NextUnit(SeedRolls));
			const PlantSim::FStrainLine* const Line = bPotIsSecond ? W.SecondLine : W.StarterLine;
			bPotHasGenes = W.Genetics != nullptr && Line != nullptr;
			if (bPotHasGenes)
			{
				PotGenes = PlantSim::SeedFromStrain(*Line, *W.Genetics, Seed * 1000u + ++SeedsPlanted);
				PotOwnStrain = PlantSim::Express(PotGenes, *W.Genetics);
			}
			for (int Hour = 0; !bPotIsSecond && SeedsLeft == W.Seeds && Hour < W.HeadStartGameHours; ++Hour)
			{
				TendCarefully(Plant, W); // the starter kit's sprout, grown before the player arrived
			}
			bHasPlant = true;
			AllBrownSince = -1;
			FlowerSince = -1;
			bSeedlingFed = false;
			(bPotIsSecond ? SecondSeedsLeft : SeedsLeft) -= 1;
			SecondSeedsPlanted += bPotIsSecond ? 1 : 0;
			LampCm = Style.Lamp == ELampHabit::FollowsPlant ? PlantHeight() + W.Lamp.BestDistanceCm : Style.LampStartCm;
			Note(Now, std::string("planted a seed") + (bPotIsSecond ? " of the second packet" : "") + " (" + std::to_string(SeedsLeft) + " of the starter's left)");
			Log(SessionSim::SeedPlanted(PotKey, StrainRowNow(), W.PlantRulesRow, Plant.RipenShift));
			LogLamp();
			if (UsesCloset())
			{
				// The dial: flowering hours for a seed that needs the dark, if that is this player's habit, and
				// back to always on for one that doesn't.
				const bool bNeedsDark = StrainNow().FloweringType == PlantSim::EFloweringType::Photoperiod;
				if (bNeedsDark && Style.Dial == EDial::AtPlanting)
				{
					DaySim::TurnDial(Closet, Style.DialOnHour, Style.DialOffHour, Now);
				}
				else if (!bNeedsDark && Closet.LampOnHour != Closet.LampOffHour)
				{
					DaySim::TurnDial(Closet, 0, 0, Now);
				}
				if (bPotIsSecond && R.SecondPlantedMinute < 0)
				{
					R.SecondPlantedMinute = Now;
				}
				// A seed planted as the lamp goes off sits in the dark until morning, with the door shut. A
				// player who thinks ahead waters it in first, as they would fill any pot before the dark.
				const bool bDarkComes = Closet.LampOnHour != Closet.LampOffHour
					&& !DaySim::DialHasLampOn(Closet, EconomySim::HourOf(Now + Style.CheckEveryHours * MinutesPerHour));
				if (Style.bWatersBeforeDark && Style.bKeepsNights && bDarkComes && Plant.Water < 0.6f)
				{
					const float Pour = W.PlantRules->WaterComfortMax - Plant.Water;
					PlantSim::Water(Plant, *W.PlantRules, Pour);
					Log(SessionSim::Watered(PotKey, Pour));
					Did(SkillSim::GameEvent::PlantWatered, Now);
				}
			}
			SavePot(true);
			return 10;
		}

		FMinute CheckPlant(FMinute Now)
		{
			LookingAt = Now;
			if (bHasPlant && FlowerSince < 0 && Plant.Stage == PlantSim::EStage::Flowering)
			{
				FlowerSince = Now;
			}
			if (bHasPlant && AllBrownSince < 0 && Plant.Stage == PlantSim::EStage::Flowering
				&& PlantSim::LookOf(Plant, StrainNow(), *W.PlantRules).BrownHairShare >= 1.f)
			{
				AllBrownSince = Now;
			}
			FMinute Work = JarChores();
			if (UsesCloset() && DaySim::TakeSecondPacket(W.SecondPacket, Now, PacketSeeds, PacketItems))
			{
				SecondSeedsLeft = PacketSeeds[W.SecondPacket.Strain];
				Note(Now, "took the second seed packet in");
			}
			// A player who keeps the nights leaves the closet shut while the dial has the lamp off.
			if (UsesCloset() && bHasPlant && Style.bKeepsNights && !DaySim::DialHasLampOn(Closet, EconomySim::HourOf(Now)))
			{
				return Work;
			}
			if (UsesCloset())
			{
				DaySim::SetClosetDoor(Closet, true, Now, W.Window);
			}
			Work = TendPot(Now, Work);
			if (UsesCloset())
			{
				DaySim::SetClosetDoor(Closet, false, Now, W.Window);
			}
			return Work;
		}

		// What the player does at the pot with the closet open. Returns the minutes of the whole look,
		// which already took Work minutes at the jars.
		FMinute TendPot(FMinute Now, FMinute Work)
		{
			if (bHasPlant)
			{
				Log(SessionSim::PlantChecked(PotKey));
			}
			if (bHasPlant && Plant.Stage == PlantSim::EStage::Dead)
			{
				Log(SessionSim::PotCleared(PotKey));
				bHasPlant = false;
				Plant = PlantSim::FPlant();
				bPotIsSecond = false;
				bPotHasGenes = false;
				Work += 5;
			}
			if (!bHasPlant && SeedsInHand() > 0)
			{
				return Work + PlantSeed(Now);
			}
			if (!bHasPlant)
			{
				return Work;
			}
			Did(SkillSim::GameEvent::PlantChecked, Now);
			if (WantsToCut())
			{
				Work += HarvestAndTrim(Now);
				if (Style.bReplantsAtOnce && !bHasPlant && SeedsInHand() > 0)
				{
					Work += PlantSeed(Now);
				}
				return Work;
			}
			if (UsesCloset())
			{
				const PlantSim::FLook Look = PlantSim::LookOf(Plant, StrainNow(), *W.PlantRules);
				if (Style.Dial == EDial::AtWhiteHairs && Look.bWaitingForNight && Closet.LampOnHour == Closet.LampOffHour)
				{
					DaySim::TurnDial(Closet, Style.DialOnHour, Style.DialOffHour, Now);
					Work += 1;
				}
				if (Style.bPicksMaleFlowers && Look.bMaleFlowers && PlantSim::PickMaleFlowers(Plant))
				{
					Work += 5;
				}
			}
			if (Style.bFeeds && Style.bFeedsByCapful)
			{
				// The bottle: a capful into the can once the leaves pale with hunger, which is soil food under the
				// comfortable level, and no sooner than half a day after the last. Leaves pale from poor health
				// too, and a player who feeds for that burns the plant; this one reads the day's summary.
				if (W.PlantRules->FeedUseMultiplier > 0.f && Now - LastCapful >= 12 * MinutesPerHour
					&& Plant.Stage != PlantSim::EStage::Seed && Plant.Feed < W.PlantRules->FeedComfortMin)
				{
					PlantSim::FeedCapfuls(Plant, *W.PlantRules, Style.CapfulsAtOnce);
					LastCapful = Now;
					R.Capfuls += static_cast<int>(Style.CapfulsAtOnce);
					Work += 2;
				}
				if (W.PlantRules->FeedUseMultiplier > 0.f && Style.CapfulsOnSeedling > 0.f && !bSeedlingFed && Plant.Stage != PlantSim::EStage::Seed)
				{
					PlantSim::FeedCapfuls(Plant, *W.PlantRules, Style.CapfulsOnSeedling);
					bSeedlingFed = true;
					R.Capfuls += static_cast<int>(Style.CapfulsOnSeedling);
					Work += 2;
				}
				if (W.PlantRules->FeedUseMultiplier > 0.f && Style.bCapfulWithEveryCan && Plant.Water < Style.WaterBelow)
				{
					// The can is about to be poured (below), and this one goes in it.
					PlantSim::FeedCapfuls(Plant, *W.PlantRules, 1.f);
					R.Capfuls += 1;
					Work += 2;
				}
			}
			// The pot has to last the dark: at the last look before the lamp goes off, a player who keeps
			// the nights and thinks ahead fills a pot that is under half way, to the top of the comfortable level.
			const FMinute NextLook = Now + Style.CheckEveryHours * MinutesPerHour;
			const bool bLastLitLook = UsesCloset() && Style.bWatersBeforeDark && Style.bKeepsNights
				&& Closet.LampOnHour != Closet.LampOffHour && !DaySim::DialHasLampOn(Closet, EconomySim::HourOf(NextLook));
			if (bLastLitLook && Plant.Water >= Style.WaterBelow && Plant.Water < 0.6f)
			{
				const float Pour = W.PlantRules->WaterComfortMax - Plant.Water;
				PlantSim::Water(Plant, *W.PlantRules, Pour);
				Log(SessionSim::Watered(PotKey, Pour));
				Did(SkillSim::GameEvent::PlantWatered, Now);
				Work += 5;
			}
			if (Plant.Water < Style.WaterBelow)
			{
				PlantSim::Water(Plant, *W.PlantRules, Style.PourShare);
				Log(SessionSim::Watered(PotKey, Style.PourShare));
				Did(SkillSim::GameEvent::PlantWatered, Now);
				Work += 5;
			}
			if (Style.bFeeds && !Style.bFeedsByCapful && FeedIfLow(Plant, *W.PlantRules))
			{
				R.Capfuls += 1;
				Work += 2;
			}
			const float Distance = LampCm - PlantHeight();
			bool bMoveLamp = false;
			switch (Style.Lamp)
			{
			case ELampHabit::FollowsPlant:
				bMoveLamp = std::fabs(Distance - W.Lamp.BestDistanceCm) > 1.f;
				break;
			case ELampHabit::FixesWhenWrong:
				bMoveLamp = Distance < W.Lamp.BurnDistanceCm + 5.f || Distance > 2.f * W.Lamp.BestDistanceCm;
				break;
			case ELampHabit::LeavesIt:
				break;
			}
			if (bMoveLamp)
			{
				LampCm = PlantHeight() + W.Lamp.BestDistanceCm;
				LogLamp();
				Work += 2;
			}
			if (Work > 0)
			{
				SavePot();
			}
			return Work;
		}

		// ---- Weighing and bagging

		float ScaleDrift() const
		{
			return Options.ScaleWear != nullptr ? GearSim::ScaleDrift(PocketScale, *Options.ScaleWear) : 0.f;
		}

		int WeighOut(CraftSim::FPan& Pan, int Tray, float Target)
		{
			Target *= Style.BagShare;
			const PlantSim::FBatch& Batch = Trays[static_cast<size_t>(Tray)].Batch;
			const CraftSim::FRules& Rules = W.CraftRules;
			const auto Add = [&](CraftSim::EGrab Grab) { ++R.Grabs; LogGrab(Grab, true, CraftSim::AddToPan(Pan, Batch, Rules, Grab, Hands), Tray); };
			const auto Take = [&](CraftSim::EGrab Grab) { ++R.Grabs; LogGrab(Grab, false, CraftSim::TakeFromPan(Pan, Batch, Rules, Grab, Hands), Tray); };
			const float Step = W.ScaleStepGrams;
			for (int Taps = 1; Taps <= 200; ++Taps)
			{
				const float Reading = CraftSim::ScaleReading(Pan.TrueGrams, Step, ScaleDrift());
				if (Style.Weigh == EWeighHabit::Exact && std::fabs(Reading - Target) < 0.5f * Step)
				{
					return Taps - 1;
				}
				if (Style.Weigh == EWeighHabit::CloseEnough && std::fabs(Reading - Target) <= 0.2f + 0.5f * Step)
				{
					return Taps - 1;
				}
				if (Style.Weigh == EWeighHabit::Rushed && Reading >= Target - 0.3f && Reading <= Target + 0.3f)
				{
					return Taps - 1;
				}
				if (Reading < Target - 1.5f * Rules.HandfulGrams)
				{
					Add(CraftSim::EGrab::Handful);
				}
				else if (Style.Weigh == EWeighHabit::Rushed || Reading < Target - 1.5f * Rules.PinchGrams)
				{
					if (Reading < Target)
					{
						Add(CraftSim::EGrab::Pinch);
					}
					else
					{
						Take(CraftSim::EGrab::Pinch);
					}
				}
				else if (Reading < Target)
				{
					Add(CraftSim::EGrab::Crumb);
				}
				else
				{
					Take(CraftSim::EGrab::Crumb);
				}
			}
			return -1;
		}

		FMinute DoJob(const FJob& Job, FMinute Now)
		{
			FTray& Tray = Trays[static_cast<size_t>(Job.Tray)];
			CraftSim::FCraftContext Context;
			Context.bKnowsRecipe = CraftSim::Knows({}, VersionOneLessons(), "Bag_Zip"); // nobody has taught them anything
			Context.bAtStation = true; // the table
			Context.bHasTool = true;   // the pocket scale
			Context.InputsOnHand[0] = TrayGrams(Tray);
			Context.InputsOnHand[1] = static_cast<float>(BaggiesLeft);
			Context.OrderGrams = Job.Grams * Style.BagShare;
			if (Context.InputsOnHand[0] < Job.Grams * Style.BagShare)
			{
				// The player promised this tray's last grams, and an earlier bag from it came out a
				// crumb heavy. The crafting model rightly won't start a bag it can't fill, so this
				// order goes unbagged and the regular is sent away at the door.
				Tray.Promised = std::max(0.f, Tray.Promised - Job.Grams * Style.BagShare);
				R.ShortTrays += 1;
				Note(Now, "only " + SimTest::Num(Context.InputsOnHand[0]) + " g left in the tray for a " + SimTest::Num(Job.Grams)
					+ " g order: no bag");
				return 0;
			}
			if (CraftSim::CheckCanCraft(*W.Bag, Context) != CraftSim::ECraftCheck::Ok)
			{
				Problem("the crafting model won't bag an accepted order the tray has the grams for");
				return 0;
			}
			if (Options.ScaleWear != nullptr)
			{
				GearSim::UseOn(PocketScale, *Options.ScaleWear, EconomySim::DayOf(Now));
			}
			CraftSim::FPan Pan;
			const bool bFromNotes = WorksFromNotes("Bag_Zip", *W.Bag, Context);
			CraftSim::FCraftResult Practice;
			if (bFromNotes)
			{
				Practice = CraftSim::CraftFromNotes(R.Notebook, NotebookRules(), "Bag_Zip", *W.Bag, CrafterNow(), Context, 1.f, ScaleDrift());
				Pan.TrueGrams = Practice.Steps[0].Value;
				R.BagsFromNotes += 1;
			}
			else if (WeighOut(Pan, Job.Tray, Job.Grams) < 0)
			{
				Problem("the scale could never be brought to " + SimTest::Num(Job.Grams) + " g");
			}
			const float OnPan = Pan.TrueGrams;
			FHeldBag Held;
			const float DryBefore = Tray.Batch.DryGrams;
			if (!CraftSim::SealBag(Pan, Tray.Batch, *W.PlantRules, W.Bag->Steps[0], Job.Grams, W.ScaleStepGrams, W.BaggieSmellCut, Held.Bag, ScaleDrift()))
			{
				Problem("sealing a bag failed");
				return 0;
			}
			SealedDryGrams += DryBefore - Tray.Batch.DryGrams;
			if (!bFromNotes)
			{
				Practice = CraftSim::Craft(*W.Bag, W.CraftRules, CrafterNow(), &OnPan, 1, Job.Grams);
			}
			Crafted("Bag_Zip", *W.Bag, Practice, Now);
			Noted("Bag_Zip", bFromNotes ? Practice : CraftSim::Craft(*W.Bag, W.CraftRules, CrafterNow(), &Held.Bag.ShownGrams, 1, Job.Grams));
			BaggiesLeft -= 1;
			Tray.Promised = std::max(0.f, Tray.Promised - Job.Grams * Style.BagShare);
			Held.OrderId = Job.OrderId;
			Held.bStash = Job.Tray == StashTray;
			Held.bSecond = Tray.bSecond;
			Held.Tray = Job.Tray;
			Held.Number = ++BagsNumbered;
			Log(SessionSim::BagSealed(ScaleKey, TrayKey(static_cast<size_t>(Job.Tray)), Held.Number, Held.Bag));
			SealedGrams += Held.Bag.TrueGrams;
			R.ExactBags += Held.Bag.Verdict == CraftSim::EBagVerdict::Exact ? 1 : 0;
			R.LightBags += Held.Bag.Verdict == CraftSim::EBagVerdict::Light ? 1 : 0;
			R.HeavyBags += Held.Bag.Verdict == CraftSim::EBagVerdict::Heavy ? 1 : 0;
			Note(Now, "bagged " + SimTest::Num(Held.Bag.TrueGrams) + " g for a " + SimTest::Num(Job.Grams) + " g order (scale shows "
				+ SimTest::Num(Held.Bag.ShownGrams) + ")");
			Bags.push_back(Held);
			// Sealing changes four things at once: the tray loses the grams, the shelf gains a bag,
			// a baggie is used and the scale's random stream moves on (and, once scales drift, the scale
			// with it). The first bag also names the product.
			std::vector<SaveSim::FChange> Seal = { { { SaveSim::Section::Batch, TrayKey(static_cast<size_t>(Job.Tray)) }, false, TraySection(static_cast<size_t>(Job.Tray)) },
				{ { SaveSim::Section::Bags, ShelfKey }, false, ShelfSection() },
				{ { SaveSim::Section::Supplies, "" }, false, SuppliesSection() },
				{ { SaveSim::Section::Scale, ScaleKey }, false, ScaleSection() } };
			if (ProductName.empty())
			{
				ProductName = "Closet Classic";
				Note(Now, "named the product " + ProductName);
				Seal.push_back({ { SaveSim::Section::Product, SaveSim::FirstProductSaveKey }, false, ProductSection() });
			}
			SaveAction(std::move(Seal));
			return static_cast<FMinute>(std::lround(CraftSim::WorkMinutesAt(*W.Bag, W.CraftRules,
				CraftSim::SkillLevelOf(CrafterNow(), W.CraftRules, W.Bag->Skill))));
		}

		// Runs the queued bagging job for this order now, if there is one. Returns the work minutes.
		FMinute DoJobFor(int OrderId, FMinute Now)
		{
			for (size_t Index = 0; Index < Jobs.size(); ++Index)
			{
				if (Jobs[Index].OrderId == OrderId)
				{
					const FJob Job = Jobs[Index];
					Jobs.erase(Jobs.begin() + static_cast<std::ptrdiff_t>(Index));
					return DoJob(Job, Now);
				}
			}
			return 0;
		}

		void CancelJob(int OrderId)
		{
			for (size_t Index = 0; Index < Jobs.size(); ++Index)
			{
				if (Jobs[Index].OrderId == OrderId)
				{
					FTray& Tray = Trays[static_cast<size_t>(Jobs[Index].Tray)];
					Tray.Promised = std::max(0.f, Tray.Promised - Jobs[Index].Grams * Style.BagShare);
					Jobs.erase(Jobs.begin() + static_cast<std::ptrdiff_t>(Index));
					return;
				}
			}
		}

		FHeldBag* BagFor(int OrderId)
		{
			for (FHeldBag& Held : Bags)
			{
				if (Held.OrderId == OrderId)
				{
					return &Held;
				}
			}
			return nullptr;
		}

		bool HasSomethingToSell() const
		{
			// The smallest bag a regular actually orders: a gram left in the tray sells to nobody.
			float Smallest = 1e9f;
			for (const EconomySim::FCustomer& Customer : Setup().Customers)
			{
				if (Customer.UsualOrder >= 0 && Customer.UsualOrder < static_cast<int>(Setup().PackageSizes.size()))
				{
					Smallest = std::min(Smallest, Setup().PackageSizes[static_cast<size_t>(Customer.UsualOrder)].Grams);
				}
			}
			for (const FHeldBag& Held : Bags)
			{
				if (Held.OrderId < 0 && !Held.bMoldy)
				{
					return true;
				}
			}
			for (size_t Index = 0; Index < Trays.size(); ++Index)
			{
				if (Sellable(Index) && TrayGrams(Trays[Index]) - Trays[Index].Promised >= Smallest)
				{
					return true;
				}
			}
			return false;
		}

		// ---- Answering the phone and the door

		void Handle(const EconomySim::FEvents& Events)
		{
			const auto LogEvents = [this](const EconomySim::FEvents& Happened, size_t From)
			{
				for (size_t Index = From; Index < Happened.size(); ++Index)
				{
					Log(SessionSim::Happened(Happened[Index], Setup()), Happened[Index].Minute, 0);
				}
			};
			LogEvents(Events, 0);
			EconomySim::FEvents Queue = Events;
			for (size_t Next = 0; Next < Queue.size(); ++Next)
			{
				const EconomySim::FEvent Event = Queue[Next];
				QuitHere("before the player could answer"); // the phone has buzzed, or the knock has come and the door is still shut
				R.Events.push_back(Event);
				EconomySim::FEvents More;
				size_t MoreLogged = 0;
				const auto LogMore = [&]
				{
					LogEvents(More, MoreLogged);
					MoreLogged = More.size();
				};
				const std::string Who = Event.Customer >= 0 ? Setup().Customers[static_cast<size_t>(Event.Customer)].Name : "";
				switch (Event.Type)
				{
				case EconomySim::EEventType::OrderTexted:
				{
					if (bAsleep)
					{
						break; // it expires at the visit time
					}
					const float Grams = Setup().PackageSizes[static_cast<size_t>(Event.Package)].Grams;
					bool bAccept = false;
					EconomySim::FBag Bud; // what they'd get
					for (FHeldBag& Held : Bags)
					{
						if (!bAccept && Held.OrderId < 0 && !Held.bMoldy && std::fabs(Held.Bag.TargetGrams - Grams) < 0.001f)
						{
							Held.OrderId = Event.OrderId;
							bAccept = true;
							Bud = EconomySim::BagForSale(Held.Bag);
						}
					}
					// From the oldest buds that are ready, or from the best of them for a player who sells those first.
					int From = -1;
					float BestScore = -1.f;
					for (size_t Index = 0; !bAccept && Index < Trays.size() && (From < 0 || Style.bSellsBestFirst); ++Index)
					{
						if (Sellable(Index) && TrayGrams(Trays[Index]) - Trays[Index].Promised >= Grams * Style.BagShare && BaggiesLeft > static_cast<int>(Jobs.size()))
						{
							const float Score = Style.bSellsBestFirst ? PlantSim::GradeBatch(Trays[Index].Batch, *W.PlantRules).Overall : 0.f;
							if (From < 0 || Score > BestScore)
							{
								From = static_cast<int>(Index);
								BestScore = Score;
							}
						}
					}
					if (From >= 0)
					{
						Trays[static_cast<size_t>(From)].Promised += Grams * Style.BagShare;
						Jobs.push_back({ Event.OrderId, Grams, From });
						bAccept = true;
						const PlantSim::FQuality Quality = PlantSim::GradeBatch(Trays[static_cast<size_t>(From)].Batch, *W.PlantRules);
						Bud.Grade = Quality.Grade;
						Bud.Score = Quality.Overall;
					}
					if (!bAccept)
					{
						R.TextsTurnedAway += 1;
						R.TextsTurnedAwayBeforeHarvest += R.HarvestMinute < 0 ? 1 : 0;
					}
					Note(Economy.Minute, Who + " texted for " + SimTest::Num(Grams) + " g around " + Clock(Event.VisitMinute).substr(6)
						+ (bAccept ? ": accepted" : ": nothing to sell, turned down"));
					if (bAccept && Style.bAsksTheirLimit)
					{
						// The yes fixes the price, so it's set for this one customer just before it.
						PriceTheYes(Bud, static_cast<double>(Setup().Customers[static_cast<size_t>(Event.Customer)].HaggleLimitPerGram));
					}
					else if (bAccept && Style.bPricesByBud)
					{
						PriceTheYes(Bud);
					}
					Log(SessionSim::OrderAnswered(Event.OrderId, bAccept));
					if (!EconomySim::AnswerOrder(Economy, Setup(), Event.OrderId, bAccept, More))
					{
						Problem("the selling model refused an answer to a text that had just arrived");
					}
					// A push can come back by text right after the yes: they answer it as they would at the door.
					const EconomySim::FOrder* Yes = EconomySim::FindOrder(Economy, Event.OrderId);
					if (Yes != nullptr && Yes->Status == EconomySim::EOrderStatus::PushedByText)
					{
						QuitHere("with a push waiting on the phone");
						const EconomySim::FCharm Charm = Options.Skills != nullptr ? SkillSim::CharmFor(R.Skills, *Options.Skills) : EconomySim::FCharm();
						Log(SessionSim::HaggleAnswered(Event.OrderId, Style.Haggle));
						EconomySim::AnswerHaggle(Economy, Setup(), Event.OrderId, Style.Haggle, More, Charm);
						LogMore();
					}
					break;
				}
				case EconomySim::EEventType::OrderExpired:
					R.TextsMissedAsleep += 1;
					break;
				case EconomySim::EEventType::VisitorArrived:
				{
					HeatSim::RecordVisitor(HeatOff, HeatVersionOne().Data, Event.bFirstVisit);
					HeatSim::RecordVisitor(HeatPreview, HeatFullDemo().Data, Event.bFirstVisit);
					if (bAsleep)
					{
						R.KnocksMissedAsleep += 1;
						break;
					}
					if (Style.MissesKnockChance > 0.f && CraftSim::NextUnit(DoorEars) < Style.MissesKnockChance)
					{
						R.KnocksMissedAwake += 1; // nobody opens: the model sends them home after DoorWaitMinutes
						break;
					}
					Log(SessionSim::DoorAnswered(Event.OrderId));
					if (!EconomySim::AnswerDoor(Economy, Setup(), Event.OrderId, More))
					{
						Problem("the selling model has nobody at the door for a knock that was just heard");
					}
					LogMore();
					QuitHere("with the door open on the chain");
					if (BagFor(Event.OrderId) == nullptr)
					{
						// Still to bag: the customer waits at the chain while it's weighed.
						BusyUntil = std::max(BusyUntil, Economy.Minute) + Takes(DoJobFor(Event.OrderId, Economy.Minute));
					}
					FHeldBag* Held = BagFor(Event.OrderId);
					if (Held == nullptr)
					{
						Log(SessionSim::SentAway(Event.OrderId));
						EconomySim::SendAway(Economy, Setup(), Event.OrderId, More);
						break;
					}
					EconomySim::FBag Offer;
					Offer.Grams = Held->Bag.TrueGrams;
					Offer.Grade = Held->Bag.Quality.Grade;
					if (Setup().Rules.bPriceFollowsScore)
					{
						Offer = EconomySim::BagForSale(Held->Bag); // with its score, which the price follows
					}
					const EconomySim::FCharm Charm = Options.Skills != nullptr ? SkillSim::CharmFor(R.Skills, *Options.Skills) : EconomySim::FCharm();
					Log(SessionSim::BagOffered(Event.OrderId, Held->Number));
					EconomySim::EOfferResult Result = EconomySim::OfferBag(Economy, Setup(), Event.OrderId, Offer, More, Charm);
					LogMore();
					if (Result == EconomySim::EOfferResult::Haggling)
					{
						QuitHere("with a counter-offer waiting for an answer");
						Log(SessionSim::HaggleAnswered(Event.OrderId, Style.Haggle));
						Result = EconomySim::AnswerHaggle(Economy, Setup(), Event.OrderId, Style.Haggle, More, Charm);
					}
					if (Result == EconomySim::EOfferResult::BagTooLight)
					{
						R.Refused += 1;
						Held->OrderId = -1;
						Log(SessionSim::SentAway(Event.OrderId));
						EconomySim::SendAway(Economy, Setup(), Event.OrderId, More);
					}
					if (Result == EconomySim::EOfferResult::BagMoldy)
					{
						// Turned down for mold: the bag stays theirs, and they offer nothing more of those buds.
						R.MoldyRefused += 1;
						Held->OrderId = -1;
						Held->bMoldy = true;
						if (Held->Tray >= 0 && Held->Tray < static_cast<int>(Trays.size()))
						{
							Trays[static_cast<size_t>(Held->Tray)].bRefused = true;
						}
						Log(SessionSim::SentAway(Event.OrderId));
						EconomySim::SendAway(Economy, Setup(), Event.OrderId, More);
					}
					if (Result == EconomySim::EOfferResult::NotAtDoor)
					{
						Problem("the selling model says nobody is at the door right after the knock");
					}
					if (Options.Skills != nullptr)
					{
						SkillSim::PracticeSelling(R.Skills, *Options.Skills, More, R.Practice);
					}
					BusyUntil = std::max(BusyUntil, Economy.Minute) + 5;
					break;
				}
				case EconomySim::EEventType::SaleCompleted:
				{
					HeatSim::RecordSale(HeatOff, HeatVersionOne().Data, false);
					HeatSim::RecordSale(HeatPreview, HeatFullDemo().Data, false);
					const auto Found = std::find_if(Bags.begin(), Bags.end(), [&Event](const FHeldBag& Held) { return Held.OrderId == Event.OrderId; });
					if (Found == Bags.end())
					{
						Problem("a sale went through without a bag");
						break;
					}
					if (std::fabs(Found->Bag.TrueGrams - Event.Grams) > 1e-6f)
					{
						Problem("the selling model and the bag disagree on the bag's weight");
					}
					if (Found->Bag.Verdict == CraftSim::EBagVerdict::Exact && Event.BagLine != EconomySim::ELine::None)
					{
						Problem("a bag the scale called exact got a remark about its weight from " + Who);
					}
					R.LightRemarks += Event.BagLine == EconomySim::ELine::LightBag ? 1 : 0;
					R.HeavyRemarks += Event.BagLine == EconomySim::ELine::HeavyBag ? 1 : 0;
					SoldBagGrams += Found->Bag.TrueGrams;
					const bool bFromStash = Found->bStash;
					R.Takings[EconomySim::DayOf(Event.Minute) <= RentDay() ? 0 : 1] += Event.Amount;
					if (EconomySim::DayOf(Event.Minute) < FWeekResult::MostDays)
					{
						R.TakingsByDay[EconomySim::DayOf(Event.Minute)] += Event.Amount;
					}
					if (Found->bSecond)
					{
						R.SecondTakings += Event.Amount;
						R.SecondGramsSold += Event.Grams;
						R.FirstSecondSaleMinute = R.FirstSecondSaleMinute < 0 ? Event.Minute : R.FirstSecondSaleMinute;
					}
					if (!bFromStash)
					{
						R.OwnScores.push_back(Found->Bag.Quality.Overall);
						R.OwnTakings += Event.Amount;
						R.OwnGramsSold += Event.Grams;
					}
					Bags.erase(Found);
					R.Sales += 1;
					R.GramsSold += Event.Grams;
					R.MoneyIn += Event.Amount;
					const double RealMinutesIn = W.RealMinutesOf(AwakeBeforeToday + (Event.Minute - WokeAt));
					if (R.FirstSaleMinute < 0)
					{
						R.FirstSaleMinute = Event.Minute;
						R.FirstSaleRealMinutes = RealMinutesIn;
					}
					if (bFromStash)
					{
						R.StashSales += 1;
					}
					else if (R.FirstOwnSaleMinute < 0)
					{
						R.FirstOwnSaleMinute = Event.Minute;
						R.FirstOwnSaleRealMinutes = RealMinutesIn;
					}
					Note(Event.Minute, "sold " + Who + " " + SimTest::Num(Event.Grams) + " g for " + Money(Event.Amount)
						+ (Event.BagLine == EconomySim::ELine::LightBag ? " (grumbled: light)" : Event.BagLine == EconomySim::ELine::HeavyBag ? " (noticed: heavy)" : ""));
					break;
				}
				case EconomySim::EEventType::HaggleStarted:
					R.Haggles += 1;
					break;
				case EconomySim::EEventType::WalkedAway:
				case EconomySim::EEventType::VisitorLeft:
				{
					R.WalkedAway += Event.Type == EconomySim::EEventType::WalkedAway ? 1 : 0;
					if (FHeldBag* Held = BagFor(Event.OrderId))
					{
						Held->OrderId = -1; // back on the shelf for the next order of that size
					}
					CancelJob(Event.OrderId);
					if (Event.Type == EconomySim::EEventType::WalkedAway)
					{
						Note(Event.Minute, Who + " walked away at " + Money(Event.Amount));
					}
					break;
				}
				case EconomySim::EEventType::BillPaid:
					R.RentPaid += Event.Amount;
					Note(Event.Minute, "rent paid: " + Money(Event.Amount) + ", " + Money(Economy.Cash) + " left in the jar");
					break;
				case EconomySim::EEventType::Evicted:
					Note(Event.Minute, "evicted");
					break;
				case EconomySim::EEventType::DayEnded:
				{
					const EconomySim::FDayLedger& Day = Economy.Yesterday;
					if (Day.CashAtEnd != Event.Amount)
					{
						Problem("the day's summary and the jar disagree on the cash");
					}
					break;
				}
				default:
					break;
				}
				LogMore();
				Queue.insert(Queue.end(), More.begin(), More.end());
			}
			// The texts, knocks, sales and rent just handled, saved as one action with the shelf.
			SaveAction(MoneyAndShelfChanges());
		}

		// Back after a real day away, as the browser game's FGame::CameBack: today's next planned order
		// text is sent now. Its hello when nobody was going to order changes nothing, so it's left out.
		void ComeBack()
		{
			Log(SessionSim::CameBack(), Economy.Minute, 0); // before what it causes, so a replay sends the same text
			EconomySim::FEvents Events;
			EconomySim::TextAhead(Economy, Setup(), Events);
			Handle(Events);
		}

		// ---- How a waking ten minutes went, for the idle numbers.

		// A player who prices by the bud sets the phone's price just before a yes, because the yes fixes it:
		// the phone's usual price, times what the bud they'll hand over is worth to a regular next to the usual.
		void PriceTheYes(const EconomySim::FBag& Bud, double UsualCents = 0.0)
		{
			const double Usual = UsualCents > 0.0 ? UsualCents
				: Style.PricePerGramUSD > 0.0 ? Style.PricePerGramUSD * 100.0
				: static_cast<double>(Setup().Rules.StartingPricePerGram);
			const FCents Before = Economy.PricePerGram;
			const FCents Price = EconomySim::SetPricePerGram(Economy, Setup(), static_cast<FCents>(std::llround(
				Usual * static_cast<double>(EconomySim::QualityPriceScale(Setup(), Bud)))));
			if (Price != Before)
			{
				Log(SessionSim::PriceSet(Price));
			}
		}

		bool KnockComingToday() const
		{
			for (const EconomySim::FOrder& Order : Economy.Orders)
			{
				const bool bOpen = Order.Status == EconomySim::EOrderStatus::Accepted || Order.Status == EconomySim::EOrderStatus::AtDoor
					|| Order.Status == EconomySim::EOrderStatus::Haggling;
				if (bOpen && EconomySim::DayOf(Order.VisitMinute) == Today)
				{
					return true;
				}
			}
			return false;
		}

		bool TextWaiting() const
		{
			for (const EconomySim::FOrder& Order : Economy.Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::Texted)
				{
					return true;
				}
			}
			return false;
		}

		// How long a chore takes this player.
		FMinute Takes(FMinute Minutes) const
		{
			return static_cast<FMinute>(std::llround(static_cast<double>(Minutes) * static_cast<double>(Style.ChoreTime)));
		}

		void Account(FMinute Now, FMinute Until)
		{
			if (Today >= static_cast<int>(std::size(R.Days)))
			{
				return;
			}
			FDayLog& Day = R.Days[Today];
			const FMinute Length = Until - Now;
			Day.Awake += Length;
			const FMinute Busy = std::clamp<FMinute>(BusyUntil - Now, 0, Length);
			Day.Busy += Busy;
			const FMinute Rest = Length - Busy;
			if (Rest <= 0)
			{
				IdleRun = 0;
				return;
			}
			if (PlantNeedsSomething() || !Jobs.empty() || TextWaiting())
			{
				Day.Neglected += Rest;
				IdleRun = 0;
			}
			else if (KnockComingToday())
			{
				Day.Waiting += Rest;
				IdleRun = 0;
			}
			else
			{
				Day.Idle += Rest;
				IdleRun = (Busy > 0 ? 0 : IdleRun) + Rest;
				Day.LongestIdle = std::max(Day.LongestIdle, IdleRun);
			}
		}

		bool WantsBedNow(FMinute Now) const
		{
			if (!Style.bSleepsWhenIdle || Now < BusyUntil || !Jobs.empty() || PlantNeedsSomething() || KnockComingToday() || TextWaiting())
			{
				return false;
			}
			// Texts come until the knocks start; with something to sell, it's worth staying up for them.
			return EconomySim::HourOf(Now) >= Setup().Rules.VisitFirstHour || !HasSomethingToSell();
		}

		void CheckTheBooks()
		{
			// Grams: everything cut is in a tray or a bag, and every bag sold is counted by the selling model.
			float InTrays = 0.f;
			float DryInTrays = 0.f;
			for (const FTray& Tray : Trays)
			{
				InTrays += TrayGrams(Tray);
				DryInTrays += Tray.Batch.DryGrams;
			}
			float InBags = 0.f;
			for (const FHeldBag& Held : Bags)
			{
				InBags += Held.Bag.TrueGrams;
			}
			// Weight stays put unless the buds are drying or curing, which takes water out of them.
			const bool bLineDries = Style.DryingSpeed > 0.f && (CutsWet(*W.PlantRules) || Options.bDryBudsKeepDrying);
			const bool bWeightHolds = !Options.bTickTrays && Style.Jarring == EJarring::Never && !bLineDries;
			if (bWeightHolds && std::fabs(HarvestedGrams - (InTrays + SealedGrams)) > 0.01f)
			{
				Problem("grams went missing between the harvest and the bags: " + SimTest::Num(HarvestedGrams) + " g cut, "
					+ SimTest::Num(InTrays + SealedGrams) + " g in trays and bags");
			}
			// What's left without the water only goes into bags.
			if (std::fabs(HarvestedDryGrams - (DryInTrays + SealedDryGrams)) > 0.01f)
			{
				Problem("dry matter went missing between the harvest and the bags: " + SimTest::Num(HarvestedDryGrams) + " g cut, "
					+ SimTest::Num(DryInTrays + SealedDryGrams) + " g in trays and bags");
			}
			for (size_t Index = 0; Index < Trays.size(); ++Index)
			{
				if (static_cast<int>(Index) != StashTray)
				{
					R.OwnUnsoldGrams += Trays[Index].Batch.DryGrams / (1.f - W.PlantRules->DryMoisture);
				}
			}
			for (const FHeldBag& Held : Bags)
			{
				R.OwnUnsoldGrams += Held.bStash ? 0.f : Held.Bag.TrueGrams;
			}
			if (std::fabs(SealedGrams - (SoldBagGrams + InBags)) > 0.01f)
			{
				Problem("grams went missing between the bags and the sales");
			}
			if (std::fabs(SoldBagGrams - R.GramsSold) > 0.01f)
			{
				Problem("the selling model counted different grams sold from the bags handed over");
			}
			// Cash: the jar is the start, plus every sale, minus the rent.
			const FCents Expected = Setup().Rules.StartingCash + R.MoneyIn - R.RentPaid;
			if (!Economy.bEvicted && Economy.Cash != Expected)
			{
				Problem("the jar holds " + Money(Economy.Cash) + " but sales and rent add up to " + Money(Expected));
			}
			if (Economy.Cash < 0)
			{
				Problem("the jar went below zero");
			}
			R.GramsLeft = InTrays + InBags;
		}
	};

	FWeekResult FWeek::Play()
	{
		const EconomySim::FRules& Rules = Setup().Rules;
		SeedsLeft = W.Seeds;
		BaggiesLeft = W.Baggies;
		R.Skills = Options.StartingSkills;
		R.Nerve = Options.StartingNerve;
		R.Notebook = Options.StartingNotebook;
		Hands = CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed * 2654435761u));
		TrimHands = CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed * 40503u + 17u));
		DoorEars = CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed * 69069u + 5u));
		SeedRolls = CraftSim::SeededRandom(static_cast<std::uint32_t>(Seed * 22695477u + 9u));
		if (Options.bSaveAndReload && UsesCloset())
		{
			Problem("the second packet, the dial and the door aren't saved by this player yet: play them without saving");
		}
		EconomySim::FEvents Start;
		Economy = EconomySim::NewEconomy(Setup(), At(1, Rules.WakeUpHour), Seed, Start);
		if (Style.PricePerGramUSD > 0.0)
		{
			EconomySim::SetPricePerGram(Economy, Setup(), static_cast<FCents>(std::llround(Style.PricePerGramUSD * 100.0)));
		}
		HeatOff = HeatSim::NewHeat(HeatVersionOne().Data, Seed);
		HeatPreview = HeatSim::NewHeat(HeatFullDemo().Data, Seed);
		HourClock = Economy.Minute;
		if (Options.bSaveAndReload)
		{
			Store.emplace(Disk, "Run");
			Store->Load(&SaveSim::CheckVersions);
			SaveSim::FRunInfoSave Info;
			Info.GameRulesRow = W.Preset;
			Info.SavedByBuild = "week playthrough test";
			Store->Put(SaveSim::Section::RunInfo, "", SaveSim::WriteRunInfo(Info));
			// The starter kit and the scale, before anything is used.
			SaveAction({ { { SaveSim::Section::Supplies, "" }, false, SuppliesSection() },
				{ { SaveSim::Section::Scale, ScaleKey }, false, ScaleSection() } });
		}
		if (W.StashGramsAtStart > 0.f)
		{
			FTray Stash;
			Stash.Batch = StashBatch(W, W.StashGramsAtStart);
			Trays.push_back(Stash);
			StashTray = 0;
			HarvestedGrams += TrayGrams(Trays.back()); // counted in, so the books still balance
			HarvestedDryGrams += Trays.back().Batch.DryGrams;
			SaveTray(0);
		}
		WokeAt = Economy.Minute;
		if (Options.LogFromDay == 1)
		{
			StartLog();
			Log(SessionSim::PriceSet(Economy.PricePerGram)); // the price the player settles on before opening for business
		}
		Handle(Start);

		// The week stops after rent day. A longer run (the run card and the grower's cut play two weeks) goes on.
		const int LastDay = Options.LastDay > 0 ? Options.LastDay : RentDay();
		for (Today = 1; Today <= LastDay && !Economy.bEvicted; ++Today)
		{
			bAsleep = false;
			WokeAt = Economy.Minute;
			if (Options.LogFromDay == Today && !bLogging)
			{
				StartLog();
			}
			NextCheck = Economy.Minute;
			IdleRun = 0;
			bool bBackToAnswer = Options.bComesBack && Today > 1;
			const FMinute Bedtime = At(Today, Rules.NightStartHour);
			while (Economy.Minute < Bedtime && !Economy.bEvicted)
			{
				const FMinute Now = Economy.Minute;
				TendTo(Now);
				if (Options.bSaveAndReload && (Now == At(4, 13) || Options.bReloadEveryStep))
				{
					Reload(Now == At(4, 13) ? "mid-afternoon on day 4" : "in the middle of a day"); // a quit or a crash after the hourly write, with no tidy-up
				}
				if (Now >= BusyUntil)
				{
					if (!Jobs.empty())
					{
						const FJob Job = Jobs.front();
						Jobs.erase(Jobs.begin());
						BusyUntil = Now + Takes(DoJob(Job, Now));
					}
					else if (Now >= NextCheck)
					{
						BusyUntil = Now + Takes(CheckPlant(Now));
						NextCheck = Now + Style.CheckEveryHours * MinutesPerHour;
						if (bBackToAnswer)
						{
							bBackToAnswer = false;
							ComeBack(); // after a look at the plant, as a person would before answering
						}
					}
				}
				if (WantsBedNow(Now))
				{
					break;
				}
				const FMinute Until = std::min(Bedtime, Now + StepMinutes);
				Account(Now, Until);
				EconomySim::FEvents Events;
				EconomySim::AdvanceTo(Economy, Setup(), Until, Events);
				Handle(Events);
			}
			Log(SessionSim::SleepStarted());
			if (Today < static_cast<int>(std::size(R.Days)))
			{
				R.Days[Today].BedHour = EconomySim::HourOf(Economy.Minute);
			}
			AwakeBeforeToday += Economy.Minute - WokeAt;
			Note(Economy.Minute, "went to bed with " + Money(Economy.Cash) + " in the jar");
			if (Today < FWeekResult::MostDays)
			{
				R.CashAtBed[Today] = Economy.Cash;
			}
			for (size_t Index = 0; Options.bDiary && Index < Trays.size(); ++Index)
			{
				const PlantSim::FBatch& Batch = Trays[Index].Batch;
				if (static_cast<int>(Index) != StashTray && Batch.DryGrams > 0.01f)
				{
					Note(Economy.Minute, "buds " + std::to_string(Index) + " at bedtime: " + SimTest::Num(TrayGrams(Trays[Index])) + " g, "
						+ (Batch.Stage == PlantSim::EBatchStage::Curing ? "in a jar" : "on the line") + ", moisture " + SimTest::Num(Batch.Moisture)
						+ ", dried " + SimTest::Num(Batch.DryProgress) + ", score " + SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Overall)
						+ " (strength " + SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Potency) + ", smell "
						+ SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Aroma) + ", look " + SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Look)
						+ ", smooth " + SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Smoothness) + ", safe "
						+ SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Safety) + ", even " + SimTest::Num(PlantSim::GradeBatch(Batch, *W.PlantRules).Consistency)
						+ ")" + (Sellable(Index) ? ", ready" : ", not ready"));
				}
			}
			if (Options.bDiary && bHasPlant)
			{
				Note(Economy.Minute, "the plant at bedtime: " + SimTest::Num(PlantHeight()) + " cm, buds " + SimTest::Num(Plant.BudGrams) + " g, health "
					+ SimTest::Num(Plant.Health) + ", stress " + SimTest::Num(Plant.Stress) + ", water " + SimTest::Num(Plant.Water) + ", food "
					+ SimTest::Num(Plant.Feed) + ", frame " + SimTest::Num(Plant.Frame) + ", flower " + SimTest::Num(Plant.FlowerProgress));
			}

			// Sleep: the game saves, and the player may quit here and come back later.
			bAsleep = true;
			if (Store)
			{
				SavePot();
				for (size_t Index = 0; Index < Trays.size(); ++Index)
				{
					SaveTray(Index);
				}
				Store->Compact();
				Reload("the next morning");
			}
			if (Options.Nerve != nullptr)
			{
				NerveSim::Sleep(R.Nerve, *Options.Nerve, Economy.Minute, At(Today + 1, Rules.WakeUpHour));
			}
			EconomySim::FEvents Night;
			EconomySim::AdvanceTo(Economy, Setup(), At(Today + 1, Rules.WakeUpHour), Night);
			Handle(Night);
			TendTo(Economy.Minute);
			Log(SessionSim::Woke());
			if (Today == RentDay())
			{
				R.bPaidFirstRent = !Economy.bEvicted; // rent is taken at midnight, which has just passed
				R.CashAfterFirstRent = Economy.Cash;
			}
		}

		R.bPaidRent = !Economy.bEvicted;
		R.CashAfterRent = Economy.Cash;
		R.FinalEconomy = Economy;
		R.AwakeTotal = AwakeBeforeToday;
		CheckTheBooks();
		R.FinalState.push_back(PotSection().Payload);
		for (size_t Index = 0; Index < Trays.size(); ++Index)
		{
			R.FinalState.push_back(TraySection(Index).Payload);
		}
		for (const SaveSim::FChange& Change : MoneyAndShelfChanges())
		{
			R.FinalState.push_back(Change.Section.Payload);
		}
		R.FinalState.push_back(SuppliesSection().Payload);
		R.FinalState.push_back(ScaleSection().Payload);
		R.FinalState.push_back(ProductSection().Payload);
		return R;
	}

	FWeekResult PlayWeek(const FStyle& Style, std::uint64_t Seed, FRunOptions Options = FRunOptions(), const FWorld& InWorld = World())
	{
		FWeek Week(Style, Seed, Options, InWorld);
		return Week.Play();
	}

	bool SameWeek(const FWeekResult& A, const FWeekResult& B, std::string& OutWhy)
	{
		if (A.Events.size() != B.Events.size())
		{
			OutWhy = "a different number of things happened (" + std::to_string(A.Events.size()) + " against " + std::to_string(B.Events.size()) + ")";
			return false;
		}
		for (size_t Index = 0; Index < A.Events.size(); ++Index)
		{
			const EconomySim::FEvent& X = A.Events[Index];
			const EconomySim::FEvent& Y = B.Events[Index];
			if (X.Type != Y.Type || X.Minute != Y.Minute || X.OrderId != Y.OrderId || X.Amount != Y.Amount || X.Grams != Y.Grams
				|| X.BagLine != Y.BagLine)
			{
				OutWhy = "the selling events part ways at " + Clock(X.Minute);
				return false;
			}
		}
		if (A.FinalState != B.FinalState)
		{
			OutWhy = "the pot, a tray, the money, the bags, the supplies, the scale or the product's name ended the week different";
			return false;
		}
		if (A.CashAfterRent != B.CashAfterRent || A.HarvestGrams != B.HarvestGrams)
		{
			OutWhy = "the cash or the harvest ended different";
			return false;
		}
		if (A.Diary != B.Diary)
		{
			OutWhy = "the player did something at a different time";
			return false;
		}
		return true;
	}

	SkillSim::FSkills MasterOfEverything()
	{
		SkillSim::FSkills Skills;
		for (SkillSim::FSkillState& Skill : Skills.Skills)
		{
			Skill.Xp = 1e6f; // past level 10 on any curve
			Skill.Lessons = 3;
			Skill.LastPracticeDay = 1;
		}
		return Skills;
	}

	bool SameSkills(const SkillSim::FSkills& A, const SkillSim::FSkills& B)
	{
		return std::memcmp(&A, &B, sizeof(A)) == 0;
	}

	// A notebook in which everything is mastered and usually comes out rough, so using it would show.
	CraftSim::FNotebook FullNotebook()
	{
		CraftSim::FNotebook Book;
		for (const char* Recipe : { "Trim_Hand", "Bag_Zip" })
		{
			CraftSim::FNote Note;
			Note.Recipe = Recipe;
			Note.ByHand = Note.Good = 1000;
			Note.Best = 1.f;
			Note.Usual = 0.6f;
			Book.push_back(Note);
		}
		return Book;
	}

	bool SameNotebook(const CraftSim::FNotebook& A, const CraftSim::FNotebook& B)
	{
		return A == B;
	}

	// The same players, but asking a dollar over and meeting in the middle: every price goes through a haggle.
	FStyle Haggler()
	{
		FStyle Style = Careful;
		Style.Name = "haggler";
		Style.PricePerGramUSD = 11.0;
		return Style;
	}

	// The world with a DT_SkillRules row where practice counts. Everything else is version one's.
	FWorld GrowingWorld(const char* SkillRulesRow)
	{
		FWorld Out = World();
		Out.CraftRules = Crafts().RulesFor(Rule("CraftRules"), SkillRulesRow);
		return Out;
	}

	template <typename T>
	T Median(std::vector<T> Values)
	{
		if (Values.empty())
		{
			return T();
		}
		std::sort(Values.begin(), Values.end());
		return Values[Values.size() / 2];
	}

	constexpr int Runs = 100;
}

// ---------------------------------------------------------------------------

SIM_TEST("week playthrough: every table the week reads loads, and the systems agree on the clock and on version one")
{
	for (const std::string& Problem : Plants().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	for (const std::string& Problem : Selling().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	for (const std::string& Problem : Crafts().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Plants().Strains.count(World().StrainRow) == 1, "DT_GameRules' StarterStrain is a row of DT_PlantStrains");
	EXPECT_TRUE(Plants().Rules.count(World().PlantRulesRow) == 1, "DT_GameRules' PlantRules is a row of DT_PlantRules");
	EXPECT_TRUE(Crafts().Rules.count(Rule("CraftRules")) == 1, "DT_GameRules' CraftRules is a row of DT_CraftRules");
	EXPECT_TRUE(Crafts().SkillCurves.count(Rule("SkillRules")) == 1, "DT_GameRules' SkillRules is a row of DT_SkillRules");
	EXPECT_TRUE(World().Trim->StepCount > 0 && World().Bag->StepCount > 0, "version one has its trim and bag recipes");
	EXPECT_TRUE(World().Bag->Steps[0].Control == CraftSim::EControl::Weight, "bagging starts by weighing");
	EXPECT_GT(World().Seeds, 0, "the starter kit has seeds");
	EXPECT_GT(World().Baggies, 0, "the starter kit has baggies");
	EXPECT_GT(World().ScaleStepGrams, 0.f, "the pocket scale has a step");
	EXPECT_GT(World().RealSecondsPerGameMinute, 0.0, "a game day lasts some real minutes");
	EXPECT_TRUE(!Setup().Bills.empty(), "version one has rent");

	// One clock for everything: minute 0 is midnight before day 1.
	EXPECT_TRUE(EconomySim::MinutesPerDay == HeatSim::MinutesPerDay && EconomySim::MinutesPerDay == SaveSim::MinutesPerDay,
		"the selling, heat and save code count the same minutes in a day");
	EXPECT_TRUE(EconomySim::DayOf(At(3, 5)) == HeatSim::DayOf(At(3, 5)), "selling and heat agree on the day");
	SaveSim::FClockSave Saved;
	Saved.GameMinutes = At(3, 5, 30);
	EXPECT_TRUE(Saved.Day() == EconomySim::DayOf(Saved.GameMinutes) && Saved.HourOfDay() == EconomySim::HourOf(Saved.GameMinutes),
		"the save's clock and the selling model's clock agree");
	const HeatSim::FRules& Heat = HeatVersionOne().Data.Rules;
	EXPECT_TRUE(Heat.WakeUpHour == Setup().Rules.WakeUpHour && Heat.NightStartHour == Setup().Rules.NightStartHour,
		"heat and selling read the same wake-up and night hours");

	// Version one's harvest comes off the plant ready for the scale, so the tray needs no drying.
	EXPECT_TRUE(World().PlantRules->WetMoisture <= World().PlantRules->SellableMaxMoisture, "version one's buds can be sold straight off the plant");
	// A bag the scale calls exact never gets a remark at the door.
	for (const EconomySim::FCustomer& Customer : Setup().Customers)
	{
		EXPECT_GT(Customer.LightBagToleranceGrams, World().Bag->Steps[0].PerfectBand, Customer.Name + "'s light-bag tolerance against the scale's exact band");
	}
}

SIM_TEST("week playthrough: five kinds of player play seed to rent through every system, and no gram or cent goes missing")
{
	const auto Started = std::chrono::steady_clock::now();
	for (const FStyle* Style : AllStyles)
	{
		std::vector<FWeekResult> Weeks;
		int Problems = 0;
		for (int Run = 1; Run <= Runs; ++Run)
		{
			Weeks.push_back(PlayWeek(*Style, static_cast<std::uint64_t>(Run)));
			for (const std::string& Problem : Weeks.back().Problems)
			{
				if (++Problems <= 5)
				{
					EXPECT_TRUE(false, Problem);
				}
			}
		}
		EXPECT_TRUE(Problems == 0, std::string(Style->Name) + ": " + std::to_string(Problems) + " disagreements between the systems");

		std::vector<float> Harvest, Sold, Idle, Longest, Neglect, Awake;
		std::vector<double> FirstSale;
		std::vector<FCents> Cash;
		std::vector<int> Sales, TurnedAway, Remarks;
		int Paid = 0;
		std::map<int, int> FirstSaleDays;
		std::vector<FMinute> Ripe;
		int Early = 0, Overripe = 0;
		for (const FWeekResult& Week : Weeks)
		{
			Harvest.push_back(Week.HarvestGrams);
			Sold.push_back(Week.GramsSold);
			Sales.push_back(Week.Sales);
			TurnedAway.push_back(Week.TextsTurnedAwayBeforeHarvest);
			Remarks.push_back(Week.LightRemarks + Week.HeavyRemarks);
			Paid += Week.bPaidRent ? 1 : 0;
			Early += Week.bCutEarly ? 1 : 0;
			Overripe += Week.bCutOverripe ? 1 : 0;
			if (Week.bPaidRent)
			{
				Cash.push_back(Week.CashAfterRent);
			}
			if (Week.FirstSaleMinute >= 0)
			{
				FirstSale.push_back(Week.FirstSaleRealMinutes);
			}
			FirstSaleDays[Week.FirstSaleMinute >= 0 ? EconomySim::DayOf(Week.FirstSaleMinute) : 0] += 1;
			if (Week.RipeMinute >= 0)
			{
				Ripe.push_back(Week.RipeMinute);
			}
			FMinute AwakeMinutes = 0, IdleMinutes = 0, LongestIdle = 0, NeglectMinutes = 0;
			for (const FDayLog& Day : Week.Days)
			{
				AwakeMinutes += Day.Awake;
				IdleMinutes += Day.Idle;
				NeglectMinutes += Day.Neglected;
				LongestIdle = std::max(LongestIdle, Day.LongestIdle);
			}
			Awake.push_back(static_cast<float>(RealMinutes(AwakeMinutes)));
			Idle.push_back(AwakeMinutes > 0 ? static_cast<float>(IdleMinutes) / static_cast<float>(AwakeMinutes) : 0.f);
			Neglect.push_back(AwakeMinutes > 0 ? static_cast<float>(NeglectMinutes) / static_cast<float>(AwakeMinutes) : 0.f);
			Longest.push_back(static_cast<float>(RealMinutes(LongestIdle)));
		}
		std::string SaleDays;
		for (const auto& [Day, Count] : FirstSaleDays)
		{
			SaleDays += (SaleDays.empty() ? "" : ", ") + (Day == 0 ? std::string("none") : "day " + std::to_string(Day)) + " x" + std::to_string(Count);
		}
		const FWeekResult& First = Weeks.front();
		std::printf("    %-9s  ripe %s, cut %s: %4.1f g%s; first sale after %s real min (%s)\n", Style->Name,
			Ripe.empty() ? "never" : Clock(Median(Ripe)).c_str(), First.HarvestMinute >= 0 ? Clock(First.HarvestMinute).c_str() : "never",
			static_cast<double>(Median(Harvest)), Early > 0 ? " (early)" : Overripe > 0 ? " (overripe)" : "",
			FirstSale.empty() ? "-" : SimTest::Num(Median(FirstSale)).c_str(), SaleDays.c_str());
		std::printf("    %-9s  rent paid %3d of %d, %s left; %d sales (%4.1f g); %d texts turned down before the harvest; %d weight remarks\n", "",
			Paid, Runs, Money(Median(Cash)).c_str(), Median(Sales), static_cast<double>(Median(Sold)), Median(TurnedAway), Median(Remarks));
		std::printf("    %-9s  awake %3.0f real min: idle %2.0f%%, chores left undone %2.0f%%, longest idle stretch %3.1f real min\n", "",
			static_cast<double>(Median(Awake)), 100.0 * static_cast<double>(Median(Idle)), 100.0 * static_cast<double>(Median(Neglect)),
			static_cast<double>(Median(Longest)));
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Started).count();
	std::printf("    %d weeks in %.2f s\n", Runs * static_cast<int>(std::size(AllStyles)), Seconds);
	EXPECT_SECONDS(Seconds, 20.0, "500 whole weeks play in seconds");
}

SIM_TEST("week playthrough: a careful player's week, day by day, sells before rent day")
{
	FRunOptions Options;
	Options.bDiary = true;
	const FWeekResult Week = PlayWeek(Careful, 1, Options);
	for (const std::string& Problem : Week.Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Week.FirstSaleMinute >= 0 && EconomySim::DayOf(Week.FirstSaleMinute) < Setup().Bills[0].FirstDueDay,
		"the first sale comes before rent day");
	std::printf("    day  awake  chores  waiting  idle  longest idle  (real minutes)\n");
	for (int Day = 1; Day <= 7; ++Day)
	{
		const FDayLog& Log = Week.Days[Day];
		std::printf("    %3d  %5.1f  %6.1f  %7.1f  %4.1f  %12.1f\n", Day, RealMinutes(Log.Awake), RealMinutes(Log.Busy + Log.Neglected),
			RealMinutes(Log.Waiting), RealMinutes(Log.Idle), RealMinutes(Log.LongestIdle));
	}
	for (const std::string& Line : Week.Diary)
	{
		const bool bWorthPrinting = Line.find("texted") != std::string::npos || Line.find("sold") != std::string::npos
			|| Line.find("cut") != std::string::npos || Line.find("planted") != std::string::npos || Line.find("rent") != std::string::npos
			|| Line.find("walked") != std::string::npos || Line.find("evicted") != std::string::npos || Line.find("ripe") != std::string::npos
			|| Line.find("flowering") != std::string::npos;
		if (bWorthPrinting)
		{
			std::printf("%s\n", Line.c_str());
		}
	}
}

SIM_TEST("week playthrough: saving as the game will and reloading every night (and once mid-afternoon) plays the very same week")
{
	FRunOptions Saving;
	Saving.bSaveAndReload = true;
	for (const FStyle* Style : AllStyles)
	{
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			const FWeekResult Straight = PlayWeek(*Style, Seed);
			const FWeekResult Reloaded = PlayWeek(*Style, Seed, Saving);
			for (const std::string& Problem : Reloaded.Problems)
			{
				EXPECT_TRUE(false, Problem);
			}
			std::string Why;
			EXPECT_TRUE(SameWeek(Straight, Reloaded, Why), std::string(Style->Name) + " seed " + std::to_string(Seed) + ": " + Why);
			EXPECT_GE(Reloaded.Reloads, 7, "the save was loaded every morning");
		}
	}
	std::printf("    reloaded: the clock, the pot with its plant and lamp, every tray of buds, the cash jar and price,\n");
	std::printf("      the regulars and open orders, the rent, the shelf of bags, the seeds and baggies left,\n");
	std::printf("      the product's name and the scale's random stream\n");
	std::printf("    carried across by hand, as the player's own memory: which bag is for whom, and what is still to bag\n");
}

SIM_TEST("week playthrough: quitting with somebody at the door, a text unanswered, an order taken and its bag still to weigh, a bag waiting for its buyer, or on rent day plays the very same week")
{
	FRunOptions Awkward;
	Awkward.bSaveAndReload = true;
	Awkward.bReloadEveryStep = true;
	Awkward.bReloadBetweenEvents = true;
	FWeekResult Sum;
	int Weeks = 0;
	for (const FStyle* Style : AllStyles)
	{
		for (std::uint64_t Seed = 1; Seed <= 3; ++Seed)
		{
			const FWeekResult Straight = PlayWeek(*Style, Seed);
			const FWeekResult Reloaded = PlayWeek(*Style, Seed, Awkward);
			for (const std::string& Problem : Reloaded.Problems)
			{
				EXPECT_TRUE(false, std::string(Style->Name) + " seed " + std::to_string(Seed) + ": " + Problem);
			}
			std::string Why;
			EXPECT_TRUE(SameWeek(Straight, Reloaded, Why), std::string(Style->Name) + " seed " + std::to_string(Seed) + ": " + Why);
			Sum.Reloads += Reloaded.Reloads;
			Sum.ReloadsAtDoor += Reloaded.ReloadsAtDoor;
			Sum.ReloadsHaggling += Reloaded.ReloadsHaggling;
			Sum.ReloadsTextOpen += Reloaded.ReloadsTextOpen;
			Sum.ReloadsBagOwed += Reloaded.ReloadsBagOwed;
			Sum.ReloadsBagWaiting += Reloaded.ReloadsBagWaiting;
			Sum.ReloadsHandsBusy += Reloaded.ReloadsHandsBusy;
			Sum.ReloadsRentDay += Reloaded.ReloadsRentDay;
			Sum.ReloadsRentDue += Reloaded.ReloadsRentDue;
			++Weeks;
		}
	}
	// So the test can't quietly stop reaching the moments it is for.
	EXPECT_GT(Sum.ReloadsAtDoor, 2 * Weeks, "the game was closed with somebody at the door, a few times every week");
	EXPECT_GT(Sum.ReloadsHaggling, 0, "and with a counter-offer waiting for an answer");
	EXPECT_GT(Sum.ReloadsTextOpen, 5 * Weeks, "the game was closed with an order text unanswered");
	EXPECT_GT(Sum.ReloadsBagOwed, 1 * Weeks, "the game was closed with an order taken and its bag still to weigh");
	EXPECT_GT(Sum.ReloadsBagWaiting, 1 * Weeks, "and with a sealed bag waiting for its buyer");
	EXPECT_GT(Sum.ReloadsHandsBusy, 10 * Weeks, "and in the minutes a bag takes, after it was sealed");
	EXPECT_GT(Sum.ReloadsRentDay, 50 * Weeks, "the game was closed all through rent day");
	EXPECT_GT(Sum.ReloadsRentDue, 50 * Weeks, "and all through the day before, when the reminder comes");
	std::printf("    %d weeks, the save loaded %d times: %d with somebody at the door (%d of them haggling), %d with a text unanswered,\n", Weeks,
		Sum.Reloads, Sum.ReloadsAtDoor, Sum.ReloadsHaggling, Sum.ReloadsTextOpen);
	std::printf("      %d with an order taken and its bag still to weigh, %d with a sealed bag waiting for its buyer,\n", Sum.ReloadsBagOwed, Sum.ReloadsBagWaiting);
	std::printf("      %d in the minutes a bag takes (it is saved whole when it is sealed), %d on rent day\n", Sum.ReloadsHandsBusy, Sum.ReloadsRentDay);
}

SIM_TEST("week playthrough: the same seed plays the same week, and other seeds move the orders around")
{
	for (const FStyle* Style : AllStyles)
	{
		std::string Why;
		EXPECT_TRUE(SameWeek(PlayWeek(*Style, 7), PlayWeek(*Style, 7), Why), std::string(Style->Name) + ": " + Why);
	}
	std::string Why;
	EXPECT_TRUE(!SameWeek(PlayWeek(Careful, 7), PlayWeek(Careful, 8), Why), "seed 8 plays a different week from seed 7");
}

SIM_TEST("week playthrough: with skills switched off, demo versions 1, 2 and 3 play the very same week as a game without skills")
{
	const FStyle Haggling = Haggler();
	std::vector<const FStyle*> Styles(std::begin(AllStyles), std::end(AllStyles));
	Styles.push_back(&Haggling);
	const auto Started = std::chrono::steady_clock::now();
	int Weeks = 0;
	for (int Version = 1; Version <= 3; ++Version)
	{
		SkillSim::FContent Content;
		Content.DemoVersion = Version;
		const SimTest::FSkillDataLoad Off = SimTest::LoadSkillData(Root() + "/Data", Rule("SkillRules"), Content);
		EXPECT_TRUE(!SkillSim::IsOn(Off.Data), "version one's DT_SkillRules row switches skills off");
		for (const FStyle* Style : Styles)
		{
			for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
			{
				FRunOptions Without;
				Without.bDiary = true;
				const FWeekResult Plain = PlayWeek(*Style, Seed, Without);
				// A new player, and one whose save somehow holds a master's skills.
				for (const SkillSim::FSkills& Start : { SkillSim::FSkills(), MasterOfEverything() })
				{
					FRunOptions With = Without;
					With.Skills = &Off.Data;
					With.StartingSkills = Start;
					const FWeekResult Week = PlayWeek(*Style, Seed, With);
					std::string Why;
					EXPECT_TRUE(SameWeek(Plain, Week, Why), "demo version " + std::to_string(Version) + ", " + Style->Name + " seed "
						+ std::to_string(Seed) + ": " + Why);
					EXPECT_TRUE(SameSkills(Week.Skills, Start) && Week.Practice.empty(), "a whole week changes no skill, not by a bit");
					++Weeks;
				}
			}
		}
	}
	std::printf("    %d weeks with the skills code attached and switched off, each the same as without it, in %.1f s\n", Weeks,
		std::chrono::duration<double>(std::chrono::steady_clock::now() - Started).count());
}

SIM_TEST("week playthrough: with Nerve switched off, version one plays the very same week as a game without it, and version two doesn't")
{
	const SimTest::FNerveDataLoad Off = SimTest::LoadNerveData(Root() + "/Data", "VersionOne");
	const SimTest::FNerveDataLoad On = SimTest::LoadNerveData(Root() + "/Data", "FullDemo", 2);
	EXPECT_TRUE(!Off.Data.bEnabled && On.Data.bEnabled, "version one has no Nerve, version two does");
	const NerveSim::FNerve Terrified{ 100.f, 100.f, 0 };
	int Weeks = 0;
	int Shaken = 0;
	for (const FStyle* Style : AllStyles)
	{
		for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
		{
			FRunOptions Without;
			Without.bDiary = true;
			const FWeekResult Plain = PlayWeek(*Style, Seed, Without);
			const std::string Where = std::string(Style->Name) + " seed " + std::to_string(Seed);
			std::string Why;
			// A new player, and one whose save somehow holds the worst scare there is.
			for (const NerveSim::FNerve& Start : { NerveSim::FNerve{}, Terrified })
			{
				FRunOptions With = Without;
				With.Nerve = &Off.Data;
				With.StartingNerve = Start;
				const FWeekResult Week = PlayWeek(*Style, Seed, With);
				EXPECT_TRUE(SameWeek(Plain, Week, Why), Where + ": " + Why);
				EXPECT_TRUE(Week.Nerve.Lasting == Start.Lasting && Week.Nerve.Jolt == Start.Jolt && Week.Nerve.JoltMinute == Start.JoltMinute,
					Where + ": a whole week with a knock before the harvest leaves Nerve as it was");
				++Weeks;
			}

			// The check above isn't blind: switched on, that knock shows in the trim.
			FRunOptions Rattled = Without;
			Rattled.Nerve = &On.Data;
			const FWeekResult Shaky = PlayWeek(*Style, Seed, Rattled);
			EXPECT_TRUE(Shaky.Harvests == 0 || Shaky.ShakiestHands < 1.f, Where + ": the hands that trimmed were shaking");
			EXPECT_LE(Shaky.TrimFinish, Plain.TrimFinish, Where + ": a scare never makes a better trim");
			EXPECT_TRUE(NerveSim::SteadinessAt(Shaky.Nerve, On.Data, At(8, 12)) == 1.f, Where + ": and by the next noon they're steady");
			Shaken += SameWeek(Plain, Shaky, Why) ? 0 : 1;
		}
	}
	EXPECT_GT(Shaken, 0, "some weeks with a knock before the harvest come out different");
	std::printf("    %d weeks with Nerve attached and switched off, each the same as without it; switched on, %d of %d change\n", Weeks, Shaken, Weeks / 2);
}

SIM_TEST("week playthrough: with skills switched on, the same weeks grow them, and a master's week does come out different")
{
	SkillSim::FContent StageThree;
	StageThree.Release = SkillSim::ERelease::Stage3;
	const SimTest::FSkillDataLoad On = SimTest::LoadSkillData(Root() + "/Data", "Standard", StageThree);
	const FWorld Growing = GrowingWorld("Standard");
	const FStyle Haggling = Haggler();
	for (const FStyle* Style : { &Careful, &Casual, &Careless, &Impatient, &Pushy, &Haggling })
	{
		FRunOptions Options;
		Options.Skills = &On.Data;
		const FWeekResult Week = PlayWeek(*Style, 1, Options, Growing);
		for (const std::string& Problem : Week.Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		const auto Level = [&](SkillSim::ESkill Skill) { return SkillSim::LevelOf(Week.Skills, On.Data, Skill); };
		const auto Xp = [&](SkillSim::ESkill Skill) { return Week.Skills.Skills[static_cast<int>(Skill)].Xp; };
		EXPECT_GT(Xp(SkillSim::ESkill::Horticulture), 0.f, std::string(Style->Name) + " grew something, so Horticulture grew");
		if (Week.Sales > 0)
		{
			EXPECT_GT(Xp(SkillSim::ESkill::PostHarvest), 0.f, std::string(Style->Name) + " trimmed and bagged, so Post-harvest grew");
			EXPECT_GT(Xp(SkillSim::ESkill::Charm), 0.f, std::string(Style->Name) + " sold, so Charm grew");
		}
		EXPECT_TRUE(Xp(SkillSim::ESkill::Engineering) == 0.f, "nobody built anything, so Engineering didn't");
		// A raid that night takes the jar and the buds, and not one point of skill.
		std::vector<std::string> TableProblems;
		static const SkillSim::FCarryover Carryover = SimTest::LoadCarryover(Root() + "/Data", TableProblems);
		SkillSim::EOutcome Raid = SkillSim::EOutcome::Count;
		EXPECT_TRUE(SkillSim::FindOutcome("Raid", Raid), "a raid is a column of DT_CaughtCarryover");
		SkillSim::FSkills After = Week.Skills;
		SkillSim::ApplyOutcome(After, Carryover, Raid);
		EXPECT_TRUE(SameSkills(After, Week.Skills), std::string(Style->Name) + " keeps every skill after a raid");
		EXPECT_TRUE(Week.CashAfterRent > 0 && SkillSim::Keep(Carryover, SkillSim::EHolding::DirtyCash, Raid, Week.CashAfterRent) == 0
			&& SkillSim::Keep(Carryover, SkillSim::EHolding::Product, Raid, std::lround(Week.GramsLeft)) == 0, "and loses the cash and the product");
		std::printf("    %-9s  after the week: Horticulture %d (%.0f), Post-harvest %d (%.0f), Charm %d (%.0f)\n", Style->Name,
			Level(SkillSim::ESkill::Horticulture), static_cast<double>(Xp(SkillSim::ESkill::Horticulture)),
			Level(SkillSim::ESkill::PostHarvest), static_cast<double>(Xp(SkillSim::ESkill::PostHarvest)),
			Level(SkillSim::ESkill::Charm), static_cast<double>(Xp(SkillSim::ESkill::Charm)));
	}

	// The check above isn't blind: switched on, a master's week earns more from the same haggles.
	FRunOptions New;
	New.Skills = &On.Data;
	FRunOptions Master = New;
	Master.StartingSkills = MasterOfEverything();
	int Different = 0;
	FCents NewIn = 0;
	FCents MasterIn = 0;
	for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
	{
		const FWeekResult Beginner = PlayWeek(Haggling, Seed, New, Growing);
		const FWeekResult Expert = PlayWeek(Haggling, Seed, Master, Growing);
		std::string Why;
		Different += SameWeek(Beginner, Expert, Why) ? 0 : 1;
		NewIn += Beginner.MoneyIn;
		MasterIn += Expert.MoneyIn;
	}
	EXPECT_GT(Different, 0, "a master's week is not a beginner's");
	EXPECT_GT(MasterIn, NewIn, "a master haggler takes in more");
	std::printf("    haggling over 20 weeks: a beginner takes in %s, a master of everything %s\n", Money(NewIn).c_str(), Money(MasterIn).c_str());
}

SIM_TEST("week playthrough: saving and reloading every night changes no skill, not by a bit, with skills switched on or off")
{
	SkillSim::FContent StageThree;
	StageThree.Release = SkillSim::ERelease::Stage3;
	const SimTest::FSkillDataLoad On = SimTest::LoadSkillData(Root() + "/Data", "Standard", StageThree);
	SkillSim::FContent VersionOneContent;
	VersionOneContent.DemoVersion = 1;
	const SimTest::FSkillDataLoad Off = SimTest::LoadSkillData(Root() + "/Data", Rule("SkillRules"), VersionOneContent);
	const FWorld Growing = GrowingWorld("Standard");
	const FStyle Haggling = Haggler();
	const auto SamePractice = [](const SkillSim::FPractices& A, const SkillSim::FPractices& B)
	{
		bool bSame = A.size() == B.size();
		for (size_t Index = 0; bSame && Index < A.size(); ++Index)
		{
			bSame = A[Index].Skill == B[Index].Skill && std::memcmp(&A[Index].Xp, &B[Index].Xp, sizeof(float)) == 0
				&& A[Index].LevelBefore == B[Index].LevelBefore && A[Index].LevelAfter == B[Index].LevelAfter;
		}
		return bSame;
	};
	int Weeks = 0;
	size_t Practiced = 0;
	for (const FStyle* Style : { &Careful, &Casual, &Careless, &Impatient, &Pushy, &Haggling })
	{
		for (std::uint64_t Seed = 1; Seed <= 3; ++Seed)
		{
			// Skills switched on for a new player, and switched off for a player whose save holds a master's skills.
			for (const bool bOn : { true, false })
			{
				FRunOptions Straight;
				Straight.Skills = bOn ? &On.Data : &Off.Data;
				Straight.StartingSkills = bOn ? SkillSim::FSkills() : MasterOfEverything();
				FRunOptions Saving = Straight;
				Saving.bSaveAndReload = true;
				const FWorld& Where = bOn ? Growing : World();
				const FWeekResult Plain = PlayWeek(*Style, Seed, Straight, Where);
				const FWeekResult Reloaded = PlayWeek(*Style, Seed, Saving, Where);
				for (const std::string& Problem : Reloaded.Problems)
				{
					EXPECT_TRUE(false, Problem);
				}
				const std::string Name = std::string(Style->Name) + " seed " + std::to_string(Seed) + (bOn ? ", skills on" : ", skills off");
				std::string Why;
				EXPECT_TRUE(SameWeek(Plain, Reloaded, Why), Name + ": " + Why);
				EXPECT_TRUE(SameSkills(Plain.Skills, Reloaded.Skills), Name + ": every skill ends the week the same, bit for bit");
				EXPECT_TRUE(SamePractice(Plain.Practice, Reloaded.Practice), Name + ": every piece of practice was worth the same");
				EXPECT_GE(Reloaded.Reloads, 7, Name + ": the save was loaded every morning");
				if (bOn)
				{
					EXPECT_TRUE(!Plain.Practice.empty(), Name + ": the week gave practice");
					Practiced += Plain.Practice.size();
				}
				else
				{
					EXPECT_TRUE(SameSkills(Reloaded.Skills, MasterOfEverything()), Name + ": a master's skills are kept as they are");
				}
				++Weeks;
			}
		}
	}
	std::printf("    %d weeks reloaded every morning, %zu pieces of practice, every skill the same as never reloaded\n", Weeks, Practiced);
}

SIM_TEST("week playthrough: with the scale's drift attached, demo versions 1, 2 and 3 play the very same week as a game without it")
{
	const SimTest::FGearData Gear = SimTest::LoadGearData(Root() + "/Data");
	EXPECT_TRUE(Gear.Problems.empty(), "the gear table loads");
	for (int Version = 1; Version <= 3; ++Version)
	{
		const GearSim::FWear Wear = Gear.In("Scale_Pocket", Version);
		for (const FStyle* Style : AllStyles)
		{
			for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
			{
				FRunOptions Options;
				Options.bDiary = true;
				const FWeekResult Plain = PlayWeek(*Style, Seed, Options);
				Options.ScaleWear = &Wear;
				std::string Why;
				EXPECT_TRUE(SameWeek(Plain, PlayWeek(*Style, Seed, Options), Why), "demo version " + std::to_string(Version) + ", " + Style->Name + " seed "
					+ std::to_string(Seed) + ": " + Why);
			}
		}
	}
}

SIM_TEST("week playthrough: from demo version 4 a careful player's first week has light bags that read exact, no regular minds yet, and a reload changes nothing")
{
	const SimTest::FGearData Gear = SimTest::LoadGearData(Root() + "/Data");
	const GearSim::FWear Wear = Gear.In("Scale_Pocket", 4);
	FRunOptions Drifting;
	Drifting.ScaleWear = &Wear;
	FRunOptions Reloading = Drifting;
	Reloading.bSaveAndReload = true;
	int Bags = 0, Light = 0, LightWhenTrue = 0;
	for (const FStyle* Style : AllStyles)
	{
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			const std::string Who = std::string(Style->Name) + " seed " + std::to_string(Seed);
			const FWeekResult Week = PlayWeek(*Style, Seed, Drifting);
			const FWeekResult Reloaded = PlayWeek(*Style, Seed, Reloading);
			for (const FWeekResult* Each : { &Week, &Reloaded })
			{
				for (const std::string& Problem : Each->Problems)
				{
					EXPECT_TRUE(false, Problem);
				}
			}
			std::string Why;
			EXPECT_TRUE(SameWeek(Week, Reloaded, Why), Who + ": a reload every night neither undoes the drift nor adds to it: " + Why);
			if (Style == &Careful)
			{
				Bags += Week.ExactBags + Week.LightBags + Week.HeavyBags;
				Light += Week.LightBags;
				LightWhenTrue += PlayWeek(*Style, Seed).LightBags;
				EXPECT_TRUE(Week.LightRemarks == 0, Who + ": in the first week nobody says a word about it");
			}
		}
	}
	EXPECT_TRUE(LightWhenTrue == 0, "on a true scale a careful player never seals a light bag");
	EXPECT_GT(Light, 0, "on a drifting one some are, though every one read exact");
	std::printf("    in a careful player's first week %d of %d bags are light, and nobody has said so yet\n", Light, Bags);
}

SIM_TEST("week playthrough: with the notebook attached, demo versions 1, 2 and 3 play the very same week as a game without it")
{
	for (int Version = 1; Version <= 3; ++Version)
	{
		for (const FStyle* Style : AllStyles)
		{
			for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
			{
				FRunOptions Without;
				Without.bDiary = true;
				const FWeekResult Plain = PlayWeek(*Style, Seed, Without);
				// A new player, and one whose save somehow holds a book with everything mastered.
				for (const CraftSim::FNotebook& Start : { CraftSim::FNotebook(), FullNotebook() })
				{
					FRunOptions With = Without;
					With.NotebookVersion = Version;
					With.StartingNotebook = Start;
					const FWeekResult Week = PlayWeek(*Style, Seed, With);
					const std::string Who = "demo version " + std::to_string(Version) + ", " + Style->Name + " seed " + std::to_string(Seed);
					std::string Why;
					EXPECT_TRUE(SameWeek(Plain, Week, Why), Who + ": " + Why);
					EXPECT_TRUE(SameNotebook(Week.Notebook, Start), Who + ": a whole week writes nothing down");
				}
			}
		}
	}
}

SIM_TEST("week playthrough: in demo version 4 the second week is mostly bagged from the first week's notes: less weighing, a crumb more a bag, and no customer minds")
{
	int Bags = 0;
	int FromNotes = 0;
	int GrabsByHand = 0;
	int GrabsWithNotes = 0;
	double GramsByHand = 0.0;
	double GramsWithNotes = 0.0;
	int Weeks = 0;
	for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
	{
		const std::string Who = "careful seed " + std::to_string(Seed);
		FRunOptions Options;
		Options.bDiary = true;
		const FWeekResult ByHand = PlayWeek(Careful, Seed, Options);
		Options.NotebookVersion = 4;
		const FWeekResult First = PlayWeek(Careful, Seed, Options);
		std::string Why;
		EXPECT_TRUE(First.BagsFromNotes > 0 || SameWeek(ByHand, First, Why), Who + ": until something is mastered, taking notes changes nothing: " + Why);

		Options.StartingNotebook = First.Notebook;
		const FWeekResult Second = PlayWeek(Careful, Seed, Options);
		for (const std::string& Problem : Second.Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		const CraftSim::FNote* Page = CraftSim::FindNote(Second.Notebook, "Bag_Zip");
		const int Sealed = Second.ExactBags + Second.LightBags + Second.HeavyBags;
		EXPECT_TRUE(Page != nullptr && Page->FromNotes == First.BagsFromNotes + Second.BagsFromNotes, Who + ": every one of them is on the page");
		EXPECT_GE(Second.BagsFromNotes, Sealed - 2, Who + ": at most two more by hand");
		EXPECT_TRUE(Second.LightRemarks == 0 && Second.HeavyRemarks == 0 && Second.Refused == 0, Who + ": nobody says a word");
		EXPECT_TRUE(Second.Sales == ByHand.Sales, Who + ": and nobody goes without");
		Bags += Sealed;
		FromNotes += Second.BagsFromNotes;
		GrabsByHand += ByHand.Grabs;
		GrabsWithNotes += Second.Grabs;
		GramsByHand += static_cast<double>(ByHand.GramsSold) / ByHand.Sales;
		GramsWithNotes += static_cast<double>(Second.GramsSold) / Second.Sales;
		++Weeks;
	}
	EXPECT_LT(GrabsWithNotes, GrabsByHand / 2, "less than half the weighing");
	EXPECT_GT(GramsWithNotes, GramsByHand, "for a crumb more in each bag");
	std::printf("    %d of %d bags from the notes; %d grabs at the scale instead of %d; %.2f g a sale instead of %.2f\n",
		FromNotes, Bags, GrabsWithNotes, GrabsByHand, GramsWithNotes / Weeks, GramsByHand / Weeks);
}

SIM_TEST("week playthrough: in demo version 4 a scale that drifts fools the notebook too: every bag read exact, so that's what the page says")
{
	const SimTest::FGearData Gear = SimTest::LoadGearData(Root() + "/Data");
	const GearSim::FWear Wear = Gear.In("Scale_Pocket", 4);
	int Light = 0;
	int FromNotes = 0;
	for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
	{
		const std::string Who = "careful seed " + std::to_string(Seed);
		FRunOptions Options;
		Options.NotebookVersion = 4;
		Options.ScaleWear = &Wear;
		const FWeekResult First = PlayWeek(Careful, Seed, Options);
		const CraftSim::FNote* Page = CraftSim::FindNote(First.Notebook, "Bag_Zip");
		EXPECT_TRUE(Page != nullptr && Page->Good == Page->ByHand && Page->Usual == 1.f, Who + ": every bag by hand looked perfect, so each one counts toward mastery");
		Light += First.LightBags;

		Options.StartingNotebook = First.Notebook;
		const FWeekResult Second = PlayWeek(Careful, Seed, Options);
		for (const std::string& Problem : Second.Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		FromNotes += Second.BagsFromNotes;
	}
	EXPECT_GT(Light, 0, "though some of them were light");
	EXPECT_GT(FromNotes, 0, "and the second week is bagged from those notes");
}

SIM_TEST("week playthrough: version one stays free of heat all week; a preview of what version 2's heat rows would make of it")
{
	for (const FStyle* Style : AllStyles)
	{
		const FWeekResult Week = PlayWeek(*Style, 1);
		EXPECT_NEAR(Week.HeatVersionOneMax, 0.f, 0.f, std::string(Style->Name) + ": heat in version one");
		EXPECT_TRUE(Week.HeatVersionOneResponses == 0, std::string(Style->Name) + ": nothing in version one sets off a heat response");
		std::printf("    %-9s  with FullDemo's heat rows: peak %4.1f (level %d), mostly from %s\n", Style->Name,
			static_cast<double>(Week.HeatPreviewPeak), Week.HeatPreviewLevel, HeatSim::EventNames[static_cast<int>(Week.HeatPreviewTopCause)]);
	}
}

SIM_TEST("week playthrough: version one's buds keep their weight on the tray, unless the tray's batch is left ticking")
{
	FRunOptions Ticking;
	Ticking.bTickTrays = true;
	std::vector<float> Lost;
	int PaidStill = 0;
	int PaidTicking = 0;
	std::vector<FCents> CashStill, CashTicking;
	for (int Run = 1; Run <= Runs; ++Run)
	{
		const FWeekResult Still = PlayWeek(Careful, static_cast<std::uint64_t>(Run));
		const FWeekResult Ticked = PlayWeek(Careful, static_cast<std::uint64_t>(Run), Ticking);
		EXPECT_NEAR(Still.GramsLostDrying, 0.f, 0.f, "buds on a tray nobody ticks keep their weight");
		Lost.push_back(Ticked.GramsLostDrying);
		PaidStill += Still.bPaidRent ? 1 : 0;
		PaidTicking += Ticked.bPaidRent ? 1 : 0;
		CashStill.push_back(Still.CashAfterRent);
		CashTicking.push_back(Ticked.CashAfterRent);
	}
	std::printf("    careful player, tray left alone: rent paid %d of %d, %s left\n", PaidStill, Runs, Money(Median(CashStill)).c_str());
	std::printf("    careful player, tray ticking   : %.1f g dried off the buds, rent paid %d of %d, %s left\n",
		static_cast<double>(Median(Lost)), PaidTicking, Runs, Money(Median(CashTicking)).c_str());
}

SIM_TEST("week playthrough: what the hour of the cut does to version one's harvest, which sells by weight alone")
{
	// The careful player's care, hour by hour, with a trial cut every hour from late flowering
	// until well past ripe. Harvest doesn't change the plant, so each trial leaves it growing.
	const FWorld& W = World();
	PlantSim::FPlant Plant = PlantSim::NewPlant(*W.PlantRules);
	float LampCm = PlantSim::HeightCm(Plant, *W.Strain, *W.PlantRules) + W.Lamp.BestDistanceCm;
	struct FTrial
	{
		const char* When;
		int Hour = -1;
		float Grams = 0.f;
		float Potency = 0.f;
	};
	FTrial Trials[] = { { "80% of the way through flowering" }, { "the first ripe hour" }, { "the last ripe hour" }, { "12 hours overripe" } };
	int OverripeHours = 0;
	for (int Hour = 0; Hour < 24 * 14 && OverripeHours <= 12; ++Hour)
	{
		if (Plant.Water < Careful.WaterBelow && EconomySim::HourOf(At(1, 7) + Hour * MinutesPerHour) < Setup().Rules.NightStartHour)
		{
			PlantSim::Water(Plant, *W.PlantRules, Careful.PourShare);
		}
		LampCm = PlantSim::HeightCm(Plant, *W.Strain, *W.PlantRules) + W.Lamp.BestDistanceCm;
		const PlantSim::FLight Light = PlantSim::LightAtCanopy(W.Lamp, true, LampCm - PlantSim::HeightCm(Plant, *W.Strain, *W.PlantRules));
		const PlantSim::EStage Before = Plant.Stage;
		PlantSim::AdvanceGameHour(Plant, *W.Strain, *W.PlantRules, Light);
		PlantSim::FBatch Cut;
		if (!PlantSim::Harvest(Plant, *W.Strain, *W.PlantRules, W.PlantRules->DefaultTrimQuality, Cut))
		{
			continue;
		}
		const PlantSim::FQuality Quality = PlantSim::GradeBatch(Cut, *W.PlantRules);
		FTrial* Trial = nullptr;
		if (Plant.Stage == PlantSim::EStage::Flowering && Plant.FlowerProgress >= 0.8f && Trials[0].Hour < 0)
		{
			Trial = &Trials[0];
		}
		else if (Plant.Stage == PlantSim::EStage::Ripe && Before != PlantSim::EStage::Ripe)
		{
			Trial = &Trials[1];
		}
		else if (Plant.Stage == PlantSim::EStage::Overripe && Before == PlantSim::EStage::Ripe)
		{
			Trials[2].Hour = Hour - 1; // the hour before turned out to be the last ripe one
		}
		if (Plant.Stage == PlantSim::EStage::Ripe)
		{
			Trials[2].Grams = Quality.WeightGrams;
			Trials[2].Potency = Quality.PotencyPercent;
		}
		if (Plant.Stage == PlantSim::EStage::Overripe && ++OverripeHours == 12)
		{
			Trial = &Trials[3];
		}
		if (Trial != nullptr)
		{
			Trial->Hour = Hour;
			Trial->Grams = Quality.WeightGrams;
			Trial->Potency = Quality.PotencyPercent;
		}
	}
	for (const FTrial& Trial : Trials)
	{
		EXPECT_TRUE(Trial.Hour >= 0, std::string("the trial cut at ") + Trial.When + " happened");
		std::printf("    cut at %-33s (%s): %4.1f g at %4.1f%% potency\n", Trial.When,
			Clock(At(1, 7) + (Trial.Hour + 1) * MinutesPerHour).c_str(), static_cast<double>(Trial.Grams), static_cast<double>(Trial.Potency));
	}
	EXPECT_LT(Trials[0].Grams, Trials[1].Grams, "cutting early gives less");
}

// ---------------------------------------------------------------------------
// The quiet opening days. The week above finds the first harvest ripening at 10 p.m. on
// day 4, the first sale on day 5, and days 1 to 4 almost empty. These are the changes
// docs/proposals/opening-days.md weighs, each played as 100 weeks per kind of player
// without touching the tables. Like the balance numbers above, the printout is for the
// designer to read; only the checks that the systems still fit together can fail.

namespace
{
	// Version one now has the 8 g stash jar and StartWater 0.4 (docs/proposals/opening-days.md), so
	// every row is the tables plus the change it names, and the "before" row puts both back.
	// The jar sizes leave a little over a bag's weight, so a careful hand can weigh an exact
	// bag from it: 4 g is an eighth, 8 g is a quarter, 11 g is a quarter and an eighth.
	const FVariant OpeningDayVariants[] = {
		{ .Name = "as the tables are" },
		{ .Name = "before: no stash jar, StartWater 0.8", .StashGrams = -1.f, .StartWater = 0.8f },
		{ .Name = "tune: BiologySpeed 24, FirstDay 4", .BiologySpeed = 24.f, .FirstDay = 4 },
		{ .Name = "texts wait for the harvest (FirstDay 5)", .FirstDay = 5 },
		{ .Name = "shorter days (12 real min a day)", .RealMinutesPerGameDay = 12.0 },
		{ .Name = "kit pot holds a 1-day sprout", .HeadStartGameHours = 24 },
		{ .Name = "sleep when there's nothing to do", .bSleepsWhenIdle = true },
		{ .Name = "tune, and sleep when idle", .BiologySpeed = 24.f, .FirstDay = 4, .bSleepsWhenIdle = true },
		{ .Name = "no stash jar", .StashGrams = -1.f },
		{ .Name = "a stash jar of 4 g instead of 8", .StashGrams = 4.f },
		{ .Name = "a stash jar of 11 g instead of 8", .StashGrams = 11.f },
		{ .Name = "rent $200", .RentUSD = 200.0 },
		{ .Name = "pot starts soggy again (StartWater 0.8)", .StartWater = 0.8f },
	};

	struct FVariantSummary
	{
		int FirstSaleDay = 0;           // the most common day of the careful player's first sale
		double FirstSaleRealMinutes = 0.0;
		int OwnSaleDay = 0;
		double OwnSaleRealMinutes = 0.0;
		FCents CarefulCash = 0;         // after rent, among the weeks that paid it
		int CarefulPaid = 0;
		int CasualPaid = 0;
		FCents CasualCash = 0;
		int CarelessPaid = 0;
		FCents CarelessCash = 0;
		int TurnedDown = 0;             // texts turned down before the first harvest
		int StashSales = 0;
		double QuietDays1To4 = 0.0;     // real minutes awake with nothing at all to do, days 1 to 4
		double LongestQuiet = 0.0;      // the longest such stretch in days 1 to 4
		double AwakeWeek = 0.0;         // real minutes awake from day 1 to rent day
		int Problems = 0;
		std::string FirstProblem;
	};

	int MostCommonDay(const std::vector<FMinute>& Minutes)
	{
		std::map<int, int> Count;
		for (FMinute Minute : Minutes)
		{
			Count[Minute >= 0 ? EconomySim::DayOf(Minute) : 0] += 1;
		}
		int Best = 0, Most = -1;
		for (const auto& [Day, N] : Count)
		{
			if (N > Most)
			{
				Best = Day;
				Most = N;
			}
		}
		return Best;
	}

	FVariantSummary PlayVariant(const FVariant& Variant)
	{
		const FWorld World = WorldFor(Variant);
		FVariantSummary Out;
		std::vector<FMinute> SaleMinutes, OwnMinutes;
		std::vector<double> SaleReal, OwnReal, Quiet, Longest, Awake;
		std::vector<FCents> CarefulCash, CasualCash, CarelessCash;
		std::vector<int> TurnedDown, StashSales;
		const FStyle* Styles[] = { &Careful, &Casual, &Careless };
		for (const FStyle* Style : Styles)
		{
			for (int Run = 1; Run <= Runs; ++Run)
			{
				const FWeekResult Week = PlayWeek(*Style, static_cast<std::uint64_t>(Run), FRunOptions(), World);
				for (const std::string& Problem : Week.Problems)
				{
					Out.FirstProblem = Out.Problems++ == 0 ? Problem : Out.FirstProblem;
				}
				if (Style == &Casual)
				{
					Out.CasualPaid += Week.bPaidRent ? 1 : 0;
					if (Week.bPaidRent)
					{
						CasualCash.push_back(Week.CashAfterRent);
					}
					continue;
				}
				if (Style == &Careless)
				{
					Out.CarelessPaid += Week.bPaidRent ? 1 : 0;
					if (Week.bPaidRent)
					{
						CarelessCash.push_back(Week.CashAfterRent);
					}
					continue;
				}
				Out.CarefulPaid += Week.bPaidRent ? 1 : 0;
				if (Week.bPaidRent)
				{
					CarefulCash.push_back(Week.CashAfterRent);
				}
				SaleMinutes.push_back(Week.FirstSaleMinute);
				OwnMinutes.push_back(Week.FirstOwnSaleMinute);
				if (Week.FirstSaleMinute >= 0)
				{
					SaleReal.push_back(Week.FirstSaleRealMinutes);
				}
				if (Week.FirstOwnSaleMinute >= 0)
				{
					OwnReal.push_back(Week.FirstOwnSaleRealMinutes);
				}
				TurnedDown.push_back(Week.TextsTurnedAwayBeforeHarvest);
				StashSales.push_back(Week.StashSales);
				FMinute QuietMinutes = 0, LongestMinutes = 0;
				for (int Day = 1; Day <= 4; ++Day)
				{
					QuietMinutes += Week.Days[Day].Idle;
					LongestMinutes = std::max(LongestMinutes, Week.Days[Day].LongestIdle);
				}
				Quiet.push_back(World.RealMinutesOf(QuietMinutes));
				Longest.push_back(World.RealMinutesOf(LongestMinutes));
				Awake.push_back(World.RealMinutesOf(Week.AwakeTotal));
			}
		}
		Out.FirstSaleDay = MostCommonDay(SaleMinutes);
		Out.FirstSaleRealMinutes = Median(SaleReal);
		Out.OwnSaleDay = MostCommonDay(OwnMinutes);
		Out.OwnSaleRealMinutes = Median(OwnReal);
		Out.CarefulCash = Median(CarefulCash);
		Out.CasualCash = Median(CasualCash);
		Out.CarelessCash = Median(CarelessCash);
		Out.TurnedDown = Median(TurnedDown);
		Out.StashSales = Median(StashSales);
		Out.QuietDays1To4 = Median(Quiet);
		Out.LongestQuiet = Median(Longest);
		Out.AwakeWeek = Median(Awake);
		return Out;
	}
}

SIM_TEST("week playthrough: ways to fill the quiet opening days, each played 100 times by careful, casual and careless players")
{
	const auto Started = std::chrono::steady_clock::now();
	std::printf("    %-50s %-13s %-11s %-12s %-12s %-12s %-6s %-5s %-6s %-7s %-5s\n", "", "first sale", "own first", "careful",
		"casual", "careless", "texts", "stash", "quiet", "longest", "awake");
	std::printf("    %-50s %-13s %-11s %-12s %-12s %-12s %-6s %-5s %-6s %-7s %-5s\n", "change (careful player unless named)", "day, real min",
		"sale", "rent, left", "rent, left", "rent, left", "no'd", "sales", "d1-4", "quiet", "week");
	for (const FVariant& Variant : OpeningDayVariants)
	{
		const FVariantSummary S = PlayVariant(Variant);
		EXPECT_TRUE(S.Problems == 0, std::string(Variant.Name) + ": " + std::to_string(S.Problems) + " disagreements between the systems, first: "
			+ S.FirstProblem);
		char First[32], Own[32], CarefulRent[32], CasualRent[32], CarelessRent[32];
		std::snprintf(First, sizeof(First), "d%d %4.1f", S.FirstSaleDay, S.FirstSaleRealMinutes);
		std::snprintf(Own, sizeof(Own), "d%d %4.1f", S.OwnSaleDay, S.OwnSaleRealMinutes);
		std::snprintf(CarefulRent, sizeof(CarefulRent), "%3d %s", S.CarefulPaid, S.CarefulPaid > 0 ? Money(S.CarefulCash).c_str() : "-");
		std::snprintf(CasualRent, sizeof(CasualRent), "%3d %s", S.CasualPaid, S.CasualPaid > 0 ? Money(S.CasualCash).c_str() : "-");
		std::snprintf(CarelessRent, sizeof(CarelessRent), "%3d %s", S.CarelessPaid, S.CarelessPaid > 0 ? Money(S.CarelessCash).c_str() : "-");
		std::printf("    %-50s %-13s %-11s %-12s %-12s %-12s %-6d %-5d %-6.1f %-7.1f %-5.0f\n", Variant.Name, First, Own, CarefulRent, CasualRent,
			CarelessRent, S.TurnedDown, S.StashSales, S.QuietDays1To4, S.LongestQuiet, S.AwakeWeek);
	}
	std::printf("    rent: weeks of 100 that paid it, and the cash left in a typical one. quiet: real minutes awake with nothing to do.\n");
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Started).count();
	std::printf("    %d weeks in %.2f s\n", Runs * 3 * static_cast<int>(std::size(OpeningDayVariants)), Seconds);
}

SIM_TEST("week playthrough: on day one the phone buzzes within the first few real minutes, as the first ten minutes are planned")
{
	// docs/demo/first-ten-minutes.md plans Lenny's first text at about 2:40. It teaches the scale and the door that
	// evening, so a slow one leaves a new player with nothing to do: before FirstTextBeforeHour it took 6:29 in
	// one run of ten. Measured from waking up, for a player who stays up all day.
	std::vector<double> Minutes;
	for (int Run = 1; Run <= Runs; ++Run)
	{
		const FWeekResult Week = PlayWeek(Careful, static_cast<std::uint64_t>(Run));
		const auto First = std::find_if(Week.Events.begin(), Week.Events.end(),
			[](const EconomySim::FEvent& Event) { return Event.Type == EconomySim::EEventType::OrderTexted; });
		EXPECT_TRUE(First != Week.Events.end() && EconomySim::DayOf(First->Minute) == 1, "the first text comes on day 1");
		if (First != Week.Events.end())
		{
			Minutes.push_back(World().RealMinutesOf(First->Minute - At(1, Setup().Rules.WakeUpHour)));
		}
	}
	std::sort(Minutes.begin(), Minutes.end());
	if (!Minutes.empty())
	{
		EXPECT_LT(Minutes.back(), 4.0, "real minutes from waking up to the first text, in the slowest of 100 runs");
		std::printf("    real minutes from waking up to the first text: fastest %.1f, typical %.1f, slowest %.1f\n", Minutes.front(), Median(Minutes),
			Minutes.back());
	}
}

SIM_TEST("week playthrough: a careful player's week with a stash jar of 8 g in the closet, day by day")
{
	FVariant Stash;
	Stash.Name = "a stash jar of 8 g in the closet";
	Stash.StashGrams = 8.f;
	const FWorld World = WorldFor(Stash);
	FRunOptions Options;
	Options.bDiary = true;
	const FWeekResult Week = PlayWeek(Careful, 1, Options, World);
	for (const std::string& Problem : Week.Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Week.FirstSaleMinute >= 0 && EconomySim::DayOf(Week.FirstSaleMinute) == 1, "with a quarter's worth in the stash jar, the first sale is on day 1");
	EXPECT_TRUE(Week.StashSales >= 1 && Week.FirstOwnSaleMinute > Week.FirstSaleMinute, "the stash jar sells first, the plant's buds later");
	std::printf("    day  awake  chores  waiting  idle  longest idle  (real minutes)\n");
	for (int Day = 1; Day <= 7; ++Day)
	{
		const FDayLog& Log = Week.Days[Day];
		std::printf("    %3d  %5.1f  %6.1f  %7.1f  %4.1f  %12.1f\n", Day, World.RealMinutesOf(Log.Awake), World.RealMinutesOf(Log.Busy + Log.Neglected),
			World.RealMinutesOf(Log.Waiting), World.RealMinutesOf(Log.Idle), World.RealMinutesOf(Log.LongestIdle));
	}
	for (const std::string& Line : Week.Diary)
	{
		const bool bWorthPrinting = Line.find("texted") != std::string::npos || Line.find("sold") != std::string::npos
			|| Line.find("cut") != std::string::npos || Line.find("planted") != std::string::npos || Line.find("rent") != std::string::npos
			|| Line.find("bagged") != std::string::npos || Line.find("ripe") != std::string::npos || Line.find("flowering") != std::string::npos;
		if (bWorthPrinting)
		{
			std::printf("%s\n", Line.c_str());
		}
	}
}

// ---------------------------------------------------------------------------
// The session log. The simulated players write the log the game will write, and
// Tests/SessionReplay.h plays it again from the text alone. If the two ever part
// ways, a log from a real playtest couldn't be trusted either.

namespace
{
	const SessionReplay::FTables& ReplayTables()
	{
		static const SessionReplay::FTables Loaded = SessionReplay::LoadTables(Root(), "VersionOne");
		return Loaded;
	}

	SessionReplay::FReplay Replay(const std::string& Text, const SessionReplay::FTables& Tables = ReplayTables())
	{
		return SessionReplay::Play(SessionSim::ParseLog(Text), Tables);
	}

	// Whether the replay ended where the week did: the pot, every tray, the jar with the day's
	// money, the rent and the shelf of bags, byte for byte.
	bool EndsTheSame(const FWeekResult& Week, const SessionReplay::FReplay& Replayed, std::string& OutWhy)
	{
		std::vector<SaveSim::FBytes> Ends;
		const auto Pot = Replayed.Pots.find("Pot1");
		if (Pot == Replayed.Pots.end())
		{
			OutWhy = "the replay has no pot";
			return false;
		}
		Ends.push_back(SaveSim::WritePlant(Pot->second).Payload);
		for (const auto& [Key, Tray] : Replayed.Trays)
		{
			Ends.push_back(SaveSim::WriteBatch(Tray).Payload);
		}
		const SaveSim::FEconomySave Selling = SaveSim::WriteEconomy(Replayed.Economy, ReplayTables().Selling.Setup);
		Ends.push_back(Selling.Money.Payload);
		const size_t Orders = Ends.size();
		Ends.push_back(Selling.Orders.Payload);
		Ends.push_back(Selling.Bills.Payload);
		SaveSim::FBagsSave Shelf;
		for (const SessionReplay::FSealedBag& Bag : Replayed.Bags)
		{
			if (!Bag.bSold)
			{
				Shelf.Bags.push_back(SaveSim::FBagSave{ SaveSim::FirstProductSaveKey, "Baggies_100", Bag.Bag });
			}
		}
		Ends.push_back(SaveSim::WriteBags(Shelf).Payload);
		for (size_t Index = 0; Index < Ends.size(); ++Index)
		{
			// How much each regular wants to buy is a running sum, and the replay adds it up in bigger
			// steps, so its last digit may differ. The orders it leads to are compared one by one instead.
			if (Index != Orders && (Index >= Week.FinalState.size() || Ends[Index] != Week.FinalState[Index]))
			{
				OutWhy = "part " + std::to_string(Index + 1) + " of " + std::to_string(Ends.size()) + " ended different";
				return false;
			}
		}
		return true;
	}

	// The log without the nth line of a kind (from 0), as if the game had forgotten to write it.
	std::string Without(const std::string& Text, const char* Kind, int Nth)
	{
		std::size_t Start = 0;
		for (std::size_t End = Text.find('\n'); End != std::string::npos; Start = End + 1, End = Text.find('\n', Start))
		{
			const std::string Line = Text.substr(Start, End - Start);
			if (Line.find(std::string(" ") + Kind + " ") != std::string::npos && Nth-- == 0)
			{
				return Text.substr(0, Start) + Text.substr(End + 1);
			}
		}
		return Text;
	}

	std::string JoinFirst(const std::vector<std::string>& Lines, size_t Count)
	{
		std::string Out;
		for (size_t Index = 0; Index < Lines.size() && Index < Count; ++Index)
		{
			Out += (Index > 0 ? "; " : "") + Lines[Index];
		}
		return Out;
	}
}

SIM_TEST("session replay: a logged week plays again from its text alone, to the last gram and cent, for every kind of player")
{
	FVariant Stash;
	Stash.StashGrams = 8.f;
	const FWorld StashWorld = WorldFor(Stash);
	int Logs = 0;
	std::size_t Longest = 0;
	for (const FStyle* Style : AllStyles)
	{
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			// A fresh run, a run with a stash jar already in the closet, one whose log starts
			// on day 5 of a game carried on from a save, one whose trays dry by the hour, and
			// one back after a real day away before every morning.
			struct FCase
			{
				const char* Name;
				const FWorld* World;
				int LogFromDay;
				bool bTickTrays;
				bool bComesBack;
			};
			for (const FCase& Case : { FCase{ "fresh", &World(), 1, false, false }, FCase{ "stash jar", &StashWorld, 1, false, false },
					FCase{ "carried on", &StashWorld, 6, false, false }, FCase{ "drying trays", &World(), 1, true, false },
					FCase{ "comes back", &World(), 1, false, true } })
			{
				const std::string Where = std::string(Style->Name) + " seed " + std::to_string(Seed) + ", " + Case.Name;
				FRunOptions Options;
				Options.bTickTrays = Case.bTickTrays;
				Options.bComesBack = Case.bComesBack;
				const FWeekResult Quiet = PlayWeek(*Style, Seed, Options, *Case.World);
				Options.LogFromDay = Case.LogFromDay;
				const FWeekResult Week = PlayWeek(*Style, Seed, Options, *Case.World);
				std::string Why;
				EXPECT_TRUE(SameWeek(Quiet, Week, Why), Where + ": keeping a log changed the week: " + Why);
				const SessionReplay::FReplay Again = Replay(Week.SessionLog);
				EXPECT_TRUE(Again.bPlayed, Where + ": " + JoinFirst(Again.Problems, 2));
				EXPECT_TRUE(Again.Differences.empty(), Where + ": " + JoinFirst(Again.Differences, 2));
				EXPECT_TRUE(EndsTheSame(Week, Again, Why), Where + ": " + Why);
				Longest = std::max(Longest, Week.SessionLog.size());
				++Logs;
			}
		}
	}
	std::printf("    %d weeks replayed; the longest log is %.0f KB\n", Logs, static_cast<double>(Longest) / 1000.0);
}

SIM_TEST("session replay: a call the game forgot to log, or a table changed since, is noticed and named")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const std::string Text = PlayWeek(Casual, 1, Logging).SessionLog;
	for (const char* Forgotten : { SessionSim::Kind::SeedPlanted, SessionSim::Kind::Watered, SessionSim::Kind::LampSet, SessionSim::Kind::PlantHours,
			SessionSim::Kind::Harvested, SessionSim::Kind::GrabAdded, SessionSim::Kind::BagSealed, SessionSim::Kind::OrderAnswered,
			SessionSim::Kind::BagOffered, "Order.Requested", "Sale.Completed" })
	{
		const std::string Damaged = Without(Text, Forgotten, 0);
		EXPECT_TRUE(Damaged != Text, std::string("the week has a ") + Forgotten);
		const SessionReplay::FReplay Again = Replay(Damaged);
		EXPECT_TRUE(Again.bPlayed && !Again.Differences.empty(), std::string("a missing ") + Forgotten + " is noticed");
		EXPECT_TRUE(!Again.Differences.empty() && Again.Differences[0].find("line ") != std::string::npos,
			std::string("a missing ") + Forgotten + " is noticed at a line of the log");
	}

	SessionReplay::FTables HigherRent = ReplayTables();
	HigherRent.Selling.Setup.Bills[0].Amount += 100;
	const SessionReplay::FReplay Rent = Replay(Text, HigherRent);
	EXPECT_TRUE(!Rent.Differences.empty() && Rent.Differences[0].find("Rent.") != std::string::npos, "a rent changed since is noticed at the rent");
	SessionReplay::FTables Faster = ReplayTables();
	Faster.Plants.Rules["VersionOne"].BiologySpeed *= 1.1f;
	const SessionReplay::FReplay Grown = Replay(Text, Faster);
	EXPECT_TRUE(!Grown.Differences.empty() && Grown.Differences[0].find("Grow.") != std::string::npos, "a faster plant is noticed at the plant");
}

SIM_TEST("session replay: a tray and a bag of another strain than the starter's are a product of their own, as the game saves them")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const std::string Text = PlayWeek(Careful, 1, Logging).SessionLog;
	SessionReplay::FTables OtherStarter = ReplayTables();
	EXPECT_TRUE(OtherStarter.StarterStrain == "ShortNotice", "the starter strain comes from the preset");
	OtherStarter.StarterStrain = "RentParty"; // so the week's own plants are the other strain
	const SessionReplay::FReplay Starter = Replay(Text);
	const SessionReplay::FReplay Other = Replay(Text, OtherStarter);
	int Trays = 0;
	for (const auto& [Key, Tray] : Starter.Trays)
	{
		EXPECT_TRUE(Tray.ProductKey.empty(), Key + " is the run's own product");
		Trays += Other.Trays.at(Key).ProductKey == "ShortNotice" ? 1 : 0;
	}
	EXPECT_TRUE(Trays > 0 && Trays == static_cast<int>(Starter.Facts.Harvests.size()), "every harvest's tray names its strain");
	int Bags = 0;
	for (size_t Index = 0; Index < Starter.Bags.size(); ++Index)
	{
		EXPECT_TRUE(Starter.Bags[Index].ProductKey == SaveSim::FirstProductSaveKey, "a starter's bag is the run's own product");
		Bags += Other.Bags.at(Index).ProductKey == "ShortNotice" ? 1 : 0;
		EXPECT_TRUE((Other.Bags.at(Index).ProductKey == "ShortNotice") == Starter.Bags[Index].bOwnHarvest, "a bag is of what its tray was");
	}
	EXPECT_TRUE(Bags > 0, "and so do its bags");
}

SIM_TEST("session replay: a door opened to a customer who still leaves with nothing isn't counted as nobody answering")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const SessionSim::FLog Week = SessionSim::ParseLog(PlayWeek(Careful, 1, Logging).SessionLog);
	const auto Knock = std::find_if(Week.Lines.begin(), Week.Lines.end(),
		[](const SessionSim::FLine& Line) { return Line.Is(SessionSim::OutcomeName(EconomySim::EEventType::VisitorArrived)); });
	EXPECT_TRUE(Knock != Week.Lines.end(), "somebody knocks in the week");
	if (Knock == Week.Lines.end())
	{
		return;
	}
	// The week up to that knock, and then nothing but what the player did about the door.
	std::string UpToTheKnock;
	for (auto Line = Week.Lines.begin(); Line <= Knock; ++Line)
	{
		UpToTheKnock += SessionSim::Format(*Line);
	}
	std::int64_t Order = 0;
	Knock->GetWhole("order", Order);
	const auto Opened = [&Knock](std::int64_t OrderId)
	{
		SessionSim::FLine Line = SessionSim::DoorAnswered(static_cast<int>(OrderId));
		Line.RealMs = Knock->RealMs;
		Line.GameMinute = Knock->GameMinute;
		Line.Player = 1;
		return SessionSim::Format(Line);
	};
	SessionSim::FLine Left = *Knock; // the same order, customer, bag and visit
	Left.Kind = SessionSim::OutcomeName(EconomySim::EEventType::VisitorLeft);
	Left.GameMinute += Setup().Rules.DoorWaitMinutes;

	const SessionReplay::FReplay Ignored = Replay(UpToTheKnock + SessionSim::Format(Left));
	EXPECT_TRUE(Ignored.bPlayed && Ignored.Differences.empty(), "nobody opened: " + JoinFirst(Ignored.Differences, 2));
	EXPECT_TRUE(Ignored.Facts.GaveUp == 1 && Ignored.Facts.SentAway == 0, "that customer found nobody in");

	const SessionReplay::FReplay Standing = Replay(UpToTheKnock + Opened(Order) + SessionSim::Format(Left));
	EXPECT_TRUE(Standing.bPlayed && Standing.Differences.empty(), "the door opened: " + JoinFirst(Standing.Differences, 2));
	EXPECT_TRUE(Standing.Facts.GaveUp == 0 && Standing.Facts.SentAway == 1, "that one saw you and left with nothing");

	// A sitting that starts from a save made with them standing in the open door.
	const auto FromSave = [&Knock](const EconomySim::FEconomy& Economy)
	{
		std::string Saved;
		std::vector<SessionSim::FLine> Start = { SessionSim::Started(SimulatedBuild, "VersionOne", "Careful") };
		for (const SaveSim::FChange& Change : SaveSim::EconomyChanges(SaveSim::WriteEconomy(Economy, Setup())))
		{
			Start.push_back(SessionSim::State(Change.Id, Change.Section));
		}
		for (SessionSim::FLine& Line : Start)
		{
			Line.GameMinute = Knock->GameMinute;
			Saved += SessionSim::Format(Line);
		}
		return Saved;
	};
	EconomySim::FEconomy AtTheDoor = Replay(UpToTheKnock + Opened(Order)).Economy;
	const SessionReplay::FReplay Later = Replay(FromSave(AtTheDoor) + SessionSim::Format(Left));
	EXPECT_TRUE(Later.bPlayed && Later.Differences.empty(), "from the save: " + JoinFirst(Later.Differences, 2) + JoinFirst(Later.Problems, 2));
	EXPECT_TRUE(Later.Facts.GaveUp == 0 && Later.Facts.SentAway == 1, "the save remembers that they saw you");

	// The same with a haggle going on, saved by a game from before the door was written down. Nobody haggles through a shut door.
	const auto Haggler = std::find_if(AtTheDoor.Orders.begin(), AtTheDoor.Orders.end(), [Order](const EconomySim::FOrder& Open) { return Open.Id == Order; });
	EXPECT_TRUE(Haggler != AtTheDoor.Orders.end(), "their order is open");
	if (Haggler != AtTheDoor.Orders.end())
	{
		Haggler->Status = EconomySim::EOrderStatus::Haggling;
		Haggler->LeaveMinute = Left.GameMinute;
		Haggler->bDoorAnswered = false;
		const SessionReplay::FReplay Older = Replay(FromSave(AtTheDoor) + SessionSim::Format(Left));
		EXPECT_TRUE(Older.bPlayed && Older.Differences.empty(), "from the older save: " + JoinFirst(Older.Differences, 2) + JoinFirst(Older.Problems, 2));
		EXPECT_TRUE(Older.Facts.GaveUp == 0 && Older.Facts.SentAway == 1, "somebody who was haggling had seen you, whatever the save says");
	}

	const SessionReplay::FReplay Nobody = Replay(UpToTheKnock + Opened(Order + 100));
	EXPECT_TRUE(Nobody.Differences.size() == 1 && Nobody.Differences[0].find("Visitor.Answered") != std::string::npos,
		"a door opened to somebody who never knocked is noticed and named");
}

SIM_TEST("session replay: a hair's difference in weight, as another compiler may give, isn't called a difference")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	SessionSim::FLog Log = SessionSim::ParseLog(PlayWeek(Careful, 1, Logging).SessionLog);
	const auto Nudge = [&Log](float By)
	{
		SessionSim::FLog Out = Log;
		for (SessionSim::FLine& Line : Out.Lines)
		{
			for (auto& [Key, Value] : Line.Details)
			{
				float Grams = 0.f;
				if (Key == "grams" && SessionSim::TextToReal(Value, Grams))
				{
					Value = SessionSim::RealToText(Grams + By);
				}
			}
		}
		return Out;
	};
	EXPECT_TRUE(SessionReplay::Play(Nudge(0.0001f), ReplayTables()).Differences.empty(), "a ten-thousandth of a gram is let through");
	EXPECT_TRUE(!SessionReplay::Play(Nudge(0.05f), ReplayTables()).Differences.empty(), "a twentieth of a gram isn't");
}

SIM_TEST("session replay: a log from a newer game, a cut-off log and lines nobody knows are all handled")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const std::string Text = PlayWeek(Careful, 1, Logging).SessionLog;
	EXPECT_TRUE(!Replay("").bPlayed && !Replay("").Problems.empty(), "an empty file isn't played, and says why");
	const std::size_t Half = Text.size() / 2;
	const SessionReplay::FReplay Cut = Replay(Text.substr(0, Half));
	EXPECT_TRUE(Cut.bPlayed && Cut.Differences.empty(), "a game that crashed half way replays up to there: " + JoinFirst(Cut.Differences, 1));
	const std::size_t Middle = Text.find('\n', Half) + 1;
	const SessionReplay::FReplay Extra = Replay(Text.substr(0, Middle) + "999 9999 1 Room.Lava.Lamp.Switched on=yes\n" + Text.substr(Middle));
	EXPECT_TRUE(Extra.bPlayed && Extra.Differences.empty(), "a line nobody knows changes nothing: " + JoinFirst(Extra.Differences, 1));
	// Without the copies of the save sections there's nothing to start from.
	std::string Headless = Text;
	for (std::string Before; Before != Headless;)
	{
		Before = Headless;
		Headless = Without(Headless, SessionSim::Kind::State, 0);
	}
	EXPECT_TRUE(!Replay(Headless).bPlayed, "a log without its starting state isn't guessed at");
}

SIM_TEST("session replay: a log whose start is damaged is refused with the reason, not played from the wrong place")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const SessionSim::FLog Week = SessionSim::ParseLog(PlayWeek(Careful, 1, Logging).SessionLog);

	// The supplies can't be read, as when a character in them was lost.
	std::string NoSupplies;
	int Damaged = 0;
	for (const SessionSim::FLine& Line : Week.Lines)
	{
		SaveSim::FSectionId Id;
		SaveSim::FSection Section;
		SessionSim::FLine Written = Line;
		if (SessionSim::ReadState(Line, Id, Section) && Id.Type == SaveSim::Section::Supplies)
		{
			Section.Payload.pop_back();
			Written = SessionSim::State(Id, Section);
			Written.GameMinute = Line.GameMinute;
			++Damaged;
		}
		NoSupplies += SessionSim::Format(Written);
	}
	const SessionReplay::FReplay Supplies = Replay(NoSupplies);
	EXPECT_TRUE(Damaged == 1, "the log's start holds the supplies once");
	EXPECT_TRUE(!Supplies.bPlayed && !Supplies.Problems.empty(), "a log whose supplies can't be read isn't played without them");

	// The log's own clock is years past the jar it starts with: playing up to it would take millions of days.
	std::string YearsLater;
	for (SessionSim::FLine Line : Week.Lines)
	{
		Line.GameMinute += 10000 * EconomySim::MinutesPerDay;
		YearsLater += SessionSim::Format(Line);
	}
	const SessionReplay::FReplay Later = Replay(YearsLater);
	EXPECT_TRUE(!Later.bPlayed && Later.Problems.size() == 1 && Later.Problems[0].find("clock") != std::string::npos,
		"a jar from ten thousand days before the log isn't played: " + JoinFirst(Later.Problems, 2));
}

SIM_TEST("session replay: a build with a plant but no phone or jar yet replays its plant, and a log that sells without a jar says so")
{
	// Checkpoint A, build week 9: the game grows a plant and nothing else.
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const std::string Week = PlayWeek(Casual, 1, Logging).SessionLog;
	const std::string Whole = Week.substr(0, Week.find('\n', Week.find(SessionSim::Kind::Harvested)) + 1);
	std::string Early;
	for (const SessionSim::FLine& Line : SessionSim::ParseLog(Whole).Lines)
	{
		SaveSim::FSectionId Id;
		SaveSim::FSection Section;
		const bool bState = SessionSim::ReadState(Line, Id, Section);
		if (Line.Is(SessionSim::Kind::Started) || (bState && Id.Type == SaveSim::Section::Plant) || (!bState && Line.Kind.find("Grow.") == 0))
		{
			Early += SessionSim::Format(Line);
		}
	}
	const SessionReplay::FReplay All = Replay(Whole);
	const SessionReplay::FReplay Again = Replay(Early);
	EXPECT_TRUE(Again.bPlayed && !Again.bSelling, "it plays without anything to sell: " + JoinFirst(Again.Problems, 2));
	EXPECT_TRUE(All.bSelling, "and a whole log does have something to sell");
	EXPECT_TRUE(Again.Differences.empty() && Again.Problems.empty(), JoinFirst(Again.Differences, 2) + JoinFirst(Again.Problems, 2));
	EXPECT_TRUE(Again.Facts.Pours.size() == All.Facts.Pours.size() && !Again.Facts.Pours.empty(), "the waterings are all there");
	EXPECT_TRUE(Again.Facts.ThirstyHours == All.Facts.ThirstyHours && Again.Facts.GrowingHours == All.Facts.GrowingHours, "the plant's hours are the same");
	EXPECT_TRUE(Again.Facts.Harvests.size() == 1 && Again.Facts.Sales.empty() && Again.Facts.Days.at(1).Texts == 0, "one harvest, no sales, no texts");

	const std::string Selling = Early + Week.substr(Whole.size());
	const SessionReplay::FReplay NoJar = Replay(Selling);
	EXPECT_TRUE(NoJar.bPlayed && NoJar.Problems.size() == 1 && NoJar.Problems[0].find("cash jar") != std::string::npos,
		"a log that sells but never saved the jar says so once: " + JoinFirst(NoJar.Problems, 3));
}

SIM_TEST("session replay: the facts for the report agree with what the week itself counted")
{
	for (const FStyle* Style : AllStyles)
	{
		FRunOptions Logging;
		Logging.LogFromDay = 1;
		const FWeekResult Week = PlayWeek(*Style, 3, Logging);
		const SessionReplay::FReplay Again = Replay(Week.SessionLog);
		const SessionReplay::FFacts& Facts = Again.Facts;
		const std::string Who = Style->Name;
		const auto RealMinutesOf = [](std::int64_t Ms) { return static_cast<double>(Ms) / 60000.0; };
		EXPECT_NEAR(RealMinutesOf(Facts.FirstSaleMs), Week.FirstSaleRealMinutes, 0.01, Who + ": real minutes to the first sale");
		EXPECT_NEAR(RealMinutesOf(Facts.FirstOwnSaleMs), Week.FirstOwnSaleRealMinutes, 0.01, Who + ": real minutes to the first sale of their own harvest");
		EXPECT_TRUE(static_cast<int>(Facts.Sales.size()) == Week.Sales, Who + ": sales");
		EXPECT_TRUE(Facts.RentPaid == Week.bPaidRent, Who + ": rent paid");
		EXPECT_TRUE(Facts.Harvests.size() == static_cast<size_t>(Week.Harvests), Who + ": harvests");
		EXPECT_TRUE(!Facts.Harvests.empty() && (Facts.Harvests[0].Stage == PlantSim::EStage::Flowering) == Week.bCutEarly, Who + ": cut early or not");
		EXPECT_TRUE(Facts.SeedsPlanted >= 2 && Facts.SecondSeedMs > Facts.FirstSeedMs, Who + ": the second grow");
		EXPECT_TRUE(Facts.FirstSleepMs > 0, Who + ": the first sleep");
		EXPECT_TRUE(static_cast<int>(Facts.Bags.size()) == Week.ExactBags + Week.LightBags + Week.HeavyBags, Who + ": bags");
		for (const SessionReplay::FPour& Pour : Facts.Pours)
		{
			EXPECT_TRUE(Pour.Before < Style->WaterBelow && Pour.After > Pour.Before, Who + ": only waters a pot as dry as they let it get");
		}
		EXPECT_TRUE(!Facts.Pours.empty(), Who + ": waters at least once");
		for (int Day = 1; Day <= 7; ++Day)
		{
			const FDayLog& Log = Week.Days[Day];
			const auto Found = Facts.Days.find(Day);
			if (Found == Facts.Days.end())
			{
				EXPECT_TRUE(false, Who + ": day " + std::to_string(Day) + " is missing");
				continue;
			}
			EXPECT_NEAR(RealMinutesOf(Found->second.AwakeMs), RealMinutes(Log.Awake), 0.05, Who + ": awake on day " + std::to_string(Day));
			// The report sees what the player did, not how long the chore took: it counts a fixed while
			// after each thing as busy. So busy and quiet are compared together, and only roughly.
			EXPECT_NEAR(RealMinutesOf(Found->second.QuietMs + Found->second.HandsOnMs), RealMinutes(Log.Idle + Log.Busy), 1.0,
				Who + ": busy or quiet on day " + std::to_string(Day));
			EXPECT_NEAR(RealMinutesOf(Found->second.NeededMs), RealMinutes(Log.Neglected), 1.0, Who + ": left undone on day " + std::to_string(Day));
			EXPECT_NEAR(RealMinutesOf(Found->second.WaitingMs), RealMinutes(Log.Waiting), 1.0, Who + ": waiting on day " + std::to_string(Day));
		}
	}
}

namespace
{
	// Keeps what a watcher is told, for the test below.
	class FWitness final : public SessionReplay::FWatcher
	{
	public:
		std::map<int, SessionReplay::FDayFacts> Days; // added up from what went by
		std::vector<std::string> Problems;
		std::set<SessionReplay::ENeed> Seen;
		int Lines = 0;

		void Played(const SessionSim::FLine& Line, const SessionReplay::FReplay& SoFar) override
		{
			++Lines;
			Minute = Line.GameMinute;
			Room = &SoFar;
		}

		void Passed(std::int64_t StartMs, std::int64_t EndMs, std::int64_t BusyMs, SessionReplay::EWaking Rest, const std::vector<SessionReplay::FNeed>& Needs) override
		{
			const std::int64_t Quiet = EndMs - StartMs - BusyMs;
			if (StartMs < LastMs || BusyMs < 0 || Quiet < 0)
			{
				Problems.push_back("time went backwards at " + std::to_string(StartMs));
			}
			LastMs = EndMs;
			if ((Rest == SessionReplay::EWaking::Needed) == Needs.empty())
			{
				Problems.push_back("time counts as needed exactly when something is, but not at " + std::to_string(StartMs));
			}
			Check(Needs, "from " + std::to_string(StartMs) + " on");
			SessionReplay::FDayFacts& Day = Days[EconomySim::DayOf(Minute)];
			Day.AwakeMs += EndMs - StartMs;
			Day.HandsOnMs += BusyMs;
			(Rest == SessionReplay::EWaking::Needed ? Day.NeededMs : Rest == SessionReplay::EWaking::Waiting ? Day.WaitingMs : Day.QuietMs) += Quiet;
		}

	private:
		EconomySim::FMinute Minute = 0;
		std::int64_t LastMs = 0;
		const SessionReplay::FReplay* Room = nullptr;

		// Each need has to be true of the room it was said about.
		void Check(const std::vector<SessionReplay::FNeed>& Needs, const std::string& When)
		{
			const PlantSim::FRules& Rules = ReplayTables().Plants.Rules.at("VersionOne");
			for (const SessionReplay::FNeed& Need : Needs)
			{
				Seen.insert(Need.What);
				const auto Found = Room->Pots.find(Need.Pot);
				const bool bPlant = Found != Room->Pots.end() && Found->second.bHasPlant;
				const PlantSim::FPlant Plant = bPlant ? Found->second.Plant : PlantSim::FPlant();
				const EconomySim::FOrder* Order = nullptr;
				for (const EconomySim::FOrder& Open : Room->Economy.Orders)
				{
					Order = Open.Id == Need.Order ? &Open : Order;
				}
				bool bTrue = false;
				switch (Need.What)
				{
				case SessionReplay::ENeed::EmptyPot: bTrue = Found != Room->Pots.end() && !bPlant; break;
				case SessionReplay::ENeed::DeadPlant: bTrue = bPlant && Plant.Stage == PlantSim::EStage::Dead; break;
				case SessionReplay::ENeed::RipePlant: bTrue = bPlant && (Plant.Stage == PlantSim::EStage::Ripe || Plant.Stage == PlantSim::EStage::Overripe); break;
				case SessionReplay::ENeed::DryPot: bTrue = bPlant && Plant.Water < Rules.WaterComfortMin; break;
				case SessionReplay::ENeed::LampTooClose: bTrue = bPlant; break;
				case SessionReplay::ENeed::Door:
					bTrue = Order != nullptr && (Order->Status == EconomySim::EOrderStatus::AtDoor || Order->Status == EconomySim::EOrderStatus::Haggling);
					break;
				case SessionReplay::ENeed::Text: bTrue = Order != nullptr && Order->Status == EconomySim::EOrderStatus::Texted; break;
				case SessionReplay::ENeed::Bag: bTrue = Order != nullptr && Order->Status == EconomySim::EOrderStatus::Accepted; break;
				}
				if (!bTrue)
				{
					Problems.push_back("need " + std::to_string(static_cast<int>(Need.What)) + " isn't so " + When);
				}
			}
		}
	};
}

SIM_TEST("session replay: somebody watching it is told where every waking second went and what was needed, and changes nothing")
{
	std::set<SessionReplay::ENeed> Seen;
	for (const FStyle* Style : AllStyles)
	{
		FRunOptions Logging;
		Logging.LogFromDay = 1;
		const SessionSim::FLog Log = SessionSim::ParseLog(PlayWeek(*Style, 2, Logging).SessionLog);
		const std::string Who = Style->Name;
		FWitness Witness;
		const SessionReplay::FReplay Watched = SessionReplay::Play(Log, ReplayTables(), &Witness);
		const SessionReplay::FReplay Alone = SessionReplay::Play(Log, ReplayTables());
		EXPECT_TRUE(Watched.Differences.empty() && Watched.LinesPlayed == Alone.LinesPlayed, Who + ": the same replay with somebody watching");
		EXPECT_TRUE(Watched.Economy.Cash == Alone.Economy.Cash && Watched.Bags.size() == Alone.Bags.size(), Who + ": the same cash and bags");
		EXPECT_TRUE(Witness.Problems.empty(), Who + ": " + JoinFirst(Witness.Problems, 3));
		EXPECT_TRUE(Witness.Lines > 100 && Witness.Days.size() >= 7, Who + ": hears the lines of all seven days");
		for (const auto& [Number, Told] : Witness.Days)
		{
			const SessionReplay::FDayFacts& Day = Watched.Facts.Days.at(Number);
			EXPECT_TRUE(Told.AwakeMs == Day.AwakeMs && Told.HandsOnMs == Day.HandsOnMs && Told.NeededMs == Day.NeededMs
				&& Told.WaitingMs == Day.WaitingMs && Told.QuietMs == Day.QuietMs, Who + ": the report's own times on day " + std::to_string(Number));
		}
		Seen.insert(Witness.Seen.begin(), Witness.Seen.end());
	}
	EXPECT_TRUE(Seen.size() >= 4, "between them they leave at least four kinds of thing waiting, and here it is " + std::to_string(Seen.size()));
}

SIM_TEST("session replay: a plant line in the day summary counts as a nudge for the next morning, and only that one")
{
	FRunOptions Logging;
	Logging.LogFromDay = 1;
	const std::string Text = PlayWeek(Careful, 1, Logging).SessionLog;
	const SessionReplay::FReplay Alone = Replay(Text);
	EXPECT_TRUE(Alone.Facts.Days.at(2).bVisitedUnprompted && Alone.Facts.Days.at(3).bVisitedUnprompted, "a careful player looks at the plant by themselves");

	// The summary comes up while the player sleeps, before the night's hours have passed.
	const std::size_t Asleep = Text.find('\n', Text.find(SessionSim::Kind::SleepStarted)) + 1;
	SessionSim::FLine Told = SessionSim::Nudged("Summary_Thirsty");
	for (const SessionSim::FLine& Line : SessionSim::ParseLog(Text.substr(0, Asleep)).Lines)
	{
		Told.RealMs = Line.RealMs;
		Told.GameMinute = Line.GameMinute;
	}
	const SessionReplay::FReplay Nudged = Replay(Text.substr(0, Asleep) + SessionSim::Format(Told) + Text.substr(Asleep));
	EXPECT_TRUE(Nudged.bPlayed && Nudged.Differences.empty(), "the line changes nothing in the game: " + JoinFirst(Nudged.Differences, 1));
	EXPECT_TRUE(Nudged.Facts.Days.at(2).PlantVisits > 0 && !Nudged.Facts.Days.at(2).bVisitedUnprompted, "the summary sent them on day 2");
	EXPECT_TRUE(Nudged.Facts.Days.at(3).bVisitedUnprompted, "and on day 3 they went by themselves again");
}

SIM_TEST("session replay: a simulated player's log is recognised as that kind of player")
{
	for (const FStyle* Style : AllStyles)
	{
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			FRunOptions Logging;
			Logging.LogFromDay = 1;
			const SessionReplay::FReplay Again = Replay(PlayWeek(*Style, Seed, Logging).SessionLog);
			const std::string Closest = SessionReplay::ClosestPlayer(Again.Facts, ReplayTables());
			EXPECT_TRUE(Closest == Style->Name, std::string(Style->Name) + " seed " + std::to_string(Seed) + " was taken for " + Closest);
		}
	}
}

SIM_TEST("run card: over 14 days a careful run gets three stars, a casual one at least two and a careless one at most one")
{
	constexpr int LastDay = 14;
	const RunEndSim::FRunCardRules Card = SimTest::LoadRunCardRules(Root() + "/Data");
	FRunOptions Options;
	Options.LastDay = LastDay;
	struct FSpread
	{
		std::vector<float> Score;
		std::vector<double> Earned;
		int Stars[4] = {};
		int Ends[3] = {};
		int KeptRoom = 0;
	};
	const auto Measure = [&](const FStyle& Style)
	{
		FSpread Out;
		for (std::uint64_t Seed = 1; Seed <= Runs; ++Seed)
		{
			const FWeekResult Week = PlayWeek(Style, Seed, Options);
			for (const std::string& Problem : Week.Problems)
			{
				EXPECT_TRUE(false, Problem);
			}
			RunEndSim::FRunTally Tally;
			RunEndSim::CountEvents(Tally, Week.Events, LastDay);
			for (const PlantSim::FQuality& Cut : Week.Cuts)
			{
				RunEndSim::CountHarvest(Tally, Cut);
			}
			const RunEndSim::FRunCard Result = RunEndSim::MakeRunCard(Tally, Week.FinalEconomy, Setup(), Card, LastDay, Week.GramsLeft);
			EXPECT_TRUE(Result.Ending != RunEndSim::EEnding::Running || Result.LateNights > 0,
				std::string(Style.Name) + " seed " + std::to_string(Seed) + ": a run with no late rent is over after day 14");
			Out.Score.push_back(Result.BestScore);
			Out.Earned.push_back(Result.EarnedUSD);
			Out.Stars[Result.Stars] += 1;
			Out.Ends[static_cast<int>(Result.Ending)] += 1;
			Out.KeptRoom += Result.bKeptRoom ? 1 : 0;
		}
		std::sort(Out.Score.begin(), Out.Score.end());
		std::sort(Out.Earned.begin(), Out.Earned.end());
		const auto At5 = static_cast<std::size_t>(Runs / 20);
		std::printf("    %-9s best score %.1f / %.1f / %.1f / %.1f / %.1f, earned $%.0f / %.0f / %.0f / %.0f / %.0f (lowest, 5%%, middle, 95%%, highest)\n",
			Style.Name, static_cast<double>(Out.Score.front()), static_cast<double>(Out.Score[At5]), static_cast<double>(Out.Score[Runs / 2]),
			static_cast<double>(Out.Score[Runs - 1 - At5]), static_cast<double>(Out.Score.back()), Out.Earned.front(), Out.Earned[At5],
			Out.Earned[Runs / 2], Out.Earned[Runs - 1 - At5], Out.Earned.back());
		std::printf("    %-9s stars 0/1/2/3: %d/%d/%d/%d, finished %d, evicted %d, never late %d of %d\n", Style.Name, Out.Stars[0],
			Out.Stars[1], Out.Stars[2], Out.Stars[3], Out.Ends[1], Out.Ends[2], Out.KeptRoom, Runs);
		return Out;
	};
	const FSpread Good = Measure(Careful);
	const FSpread Middle = Measure(Casual);
	const FSpread Bad = Measure(Careless);
	EXPECT_GE(Good.Stars[3], Runs * 95 / 100, "careful runs with three stars");
	EXPECT_GE(Middle.Stars[2] + Middle.Stars[3], Runs * 95 / 100, "casual runs with at least two stars");
	EXPECT_GE(Bad.Stars[0] + Bad.Stars[1], Runs * 95 / 100, "careless runs with at most one star");
}

// The design's two money targets (docs/proposals/perfect-weed-simulator.md, "The price follows the bud"),
// kept here so a changed number can't quietly make care pay less than cutting corners again.
SIM_TEST("week playthrough: on the grower's cut, careful growing earns clearly more than cutting corners, and careless still pays the first rent")
{
	const SimTest::FEconomyData Cut = SimTest::LoadEconomyData(Root() + "/Data", "GrowersCut");
	EXPECT_TRUE(Cut.Problems.empty(), "the GrowersCut preset's selling tables load: " + (Cut.Problems.empty() ? std::string() : Cut.Problems[0]));
	const FWorld Preset = WorldOf("GrowersCut", Plants(), Crafts(), Cut.Setup);

	FRunOptions Options;
	Options.LastDay = 14;
	Options.bDryBudsKeepDrying = true;

	constexpr int Runs = 20;
	std::map<std::string, FCents> Taken;
	int CarelessPaid = 0;
	for (const FStyle& Style : CutPlayers())
	{
		for (std::uint64_t Seed = 1; Seed <= Runs; ++Seed)
		{
			const FWeekResult Week = PlayWeek(Style, Seed, Options, Preset);
			Taken[Style.Name] += Week.MoneyIn;
			CarelessPaid += std::string(Style.Name) == "careless" && Week.bPaidFirstRent ? 1 : 0;
		}
	}
	for (const char* Corners : { "careless", "shortcut" })
	{
		EXPECT_TRUE(Taken["careful"] * 4 >= Taken[Corners] * 5, std::string("the careful player takes at least 25% more than the ") + Corners + " one");
	}
	EXPECT_TRUE(CarelessPaid >= Runs * 19 / 20, "nineteen careless first weeks in twenty still pay the rent");
}

SIM_TEST("week playthrough: the grower's cut's players keep the books straight over two weeks, cut dry or wet")
{
	// The preset's rows with buds cut dry, and the preset as it stands (cut wet) with food running low too
	// (two of the things Tools/cut-sweep.sh's "all eight on" switches on). The sweep measures what players
	// earn; this only checks that nothing goes missing and that quitting and loading changes nothing.
	const SimTest::FEconomyData Cut = SimTest::LoadEconomyData(Root() + "/Data", "GrowersCut");
	EXPECT_TRUE(Cut.Problems.empty(), "the GrowersCut preset's selling tables load: " + (Cut.Problems.empty() ? std::string() : Cut.Problems[0]));
	const FWorld Preset = WorldOf("GrowersCut", Plants(), Crafts(), Cut.Setup);
	EXPECT_GT(Preset.PlantRules->WetMoisture, Preset.PlantRules->SellableMaxMoisture, "the grower's cut cuts wet");
	FWorld Dry = Preset;
	auto DryRules = std::make_shared<PlantSim::FRules>(*Preset.PlantRules);
	DryRules->WetMoisture = DryRules->DryMoisture;
	Dry.OwnedPlantRules = DryRules;
	Dry.PlantRules = DryRules.get();
	FWorld Wet = Preset;
	auto Rules = std::make_shared<PlantSim::FRules>(*Preset.PlantRules);
	Rules->FeedUseMultiplier = 1.8f;
	Wet.OwnedPlantRules = Rules;
	Wet.PlantRules = Rules.get();

	FRunOptions Options;
	Options.LastDay = 14;
	Options.bDryBudsKeepDrying = true;
	FRunOptions Reloading = Options;
	Reloading.bSaveAndReload = true;
	const FWorld* const Scenarios[] = { &Dry, &Wet };
	for (const FWorld* Scenario : Scenarios)
	{
		for (const FStyle& Style : CutPlayers())
		{
			const std::string Who = std::string(Style.Name) + (Scenario == &Wet ? ", cut wet" : ", cut dry");
			for (std::uint64_t Seed = 1; Seed <= 3; ++Seed)
			{
				const FWeekResult Week = PlayWeek(Style, Seed, Options, *Scenario);
				EXPECT_TRUE(Week.Problems.empty(), Who + ": " + (Week.Problems.empty() ? std::string() : Week.Problems[0]));
				EXPECT_TRUE(Week.Harvests >= 2 && Week.Takings[0] > 0, Who + " harvests more than once and sells in the first week");
			}
			std::string Why;
			EXPECT_TRUE(SameWeek(PlayWeek(Style, 4, Options, *Scenario), PlayWeek(Style, 4, Reloading, *Scenario), Why), Who + ": " + Why);
		}
	}
}
