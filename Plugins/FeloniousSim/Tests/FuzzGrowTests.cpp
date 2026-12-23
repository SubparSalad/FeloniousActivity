// Random play for the growing-to-bag half of the one-room demo: plant a seed, water,
// feed and light it any legal way, cut it at any allowed moment, dry, jar and burp it,
// weigh it on the pan and seal bags. Each seed is one made-up player with their own
// habits (a drowner, a forgetter, a lamp hung too low). After every step the test checks
// rules that must hold however anyone plays:
//
//   - no number is ever "not a number" or infinity
//   - every 0 to 1 and 0 to 100 value stays in its range
//   - a plant's stage never goes backward, and a dead plant stays dead and can't be cut
//   - buds only lose weight: nothing a player does makes grams appear from nowhere
//   - a batch's grade is the grade for its overall score
//   - a sealed bag carries its true weight, and the bag offered for sale is that bag
//   - the same seed played twice ends in exactly the same numbers, bit for bit
//
// It reads the real tables in Data/, every strain and every rules row, and half the plays
// run on version one's rules. One play in five makes up its own strain and rules row from
// numbers the table checks would accept, because tuning changes those rows. A fixed set of
// seeds runs here, in well under a tenth of a second. To search much wider, build this file
// with -DFUZZ_GROW_SEEDS=20000 (it then prints what the plays walked through).
//
// One thing the search found is still counted here (see StalePans below): hours and burps
// that leave the pan showing more than its batch weighs. A grab settles the pan, but hours
// and burps after the last grab don't, so those pans reach SealBag, which has to lower them
// and refuse a reading that has gone.
// Run them with: bash Tools/test-sim.sh

#include "CraftData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"
#include "Growing/PlantModelColumns.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

#ifndef FUZZ_GROW_SEEDS
#define FUZZ_GROW_SEEDS 200
#endif

namespace
{
	using namespace PlantSim;

	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const SimTest::FCraftData& Tables()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(RepoRoot() + "/Data");
		return Loaded;
	}

	// The test's own dice, apart from the model's, so a change to the model's dice
	// doesn't change what these players do.
	struct FDice
	{
		std::uint64_t State;

		std::uint32_t Next()
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return static_cast<std::uint32_t>((Mixed ^ (Mixed >> 31)) >> 32);
		}
		// 0 to just under 1
		float Unit() { return static_cast<float>(Next() >> 8) * (1.f / 16777216.f); }
		float Between(float Low, float High) { return Low + (High - Low) * Unit(); }
		int Below(int Count) { return static_cast<int>(Next() % static_cast<std::uint32_t>(Count)); }
		bool Chance(float Share) { return Unit() < Share; }
	};

	// What the random plays did, so the test can tell it still walks every path.
	struct FCounts
	{
		int Plays = 0;
		int Harvests = 0;
		int EarlyCuts = 0;
		int Deaths = 0;
		int Jarred = 0;
		int Burps = 0;
		int BagsSealed = 0;
		int SealsRefused = 0;
		int JarsEmptied = 0;
		int EmptyHarvests = 0;
		int MadeUpRows = 0;
		int ExactBags = 0;
		int StalePans = 0; // hours and burps that left the pan showing more than the batch weighs
		int OldReadings = 0; // seals refused because the scale showed less once the pan had settled
		long long Steps = 0;
	};

	// One play. The first broken rule is kept, with where it broke, and ends the play.
	struct FPlay
	{
		std::uint32_t Seed = 0;
		int Step = 0;
		bool bBroken = false;
		std::string Broken;
		std::uint64_t Fingerprint = 1469598103934665603ull;

		void Break(const std::string& What, double Value)
		{
			if (!bBroken)
			{
				bBroken = true;
				Broken = What + " (value " + SimTest::Num(Value) + ") [seed " + std::to_string(Seed) + ", step " + std::to_string(Step) + "]";
			}
		}
		void Fold(float Value)
		{
			Fingerprint = (Fingerprint ^ std::bit_cast<std::uint32_t>(Value)) * 1099511628211ull;
		}
		void Fold(int Value)
		{
			Fingerprint = (Fingerprint ^ static_cast<std::uint32_t>(Value)) * 1099511628211ull;
		}
	};

	// The rule checks. Each names the number that broke the rule.
	void Real(FPlay& Play, float Value, const char* What)
	{
		if (!std::isfinite(Value))
		{
			Play.Break(std::string(What) + " is not a real number", static_cast<double>(Value));
		}
	}

	void Within(FPlay& Play, float Value, float Low, float High, const char* What)
	{
		if (!(Value >= Low && Value <= High))
		{
			Play.Break(std::string(What) + " left its range", static_cast<double>(Value));
		}
	}

	void Holds(FPlay& Play, bool bCondition, const char* What, double Value = 0.0)
	{
		if (!bCondition)
		{
			Play.Break(What, Value);
		}
	}

	// Every number of a plant, in order, for the fingerprint and for "nothing changed".
	template <typename TVisit>
	void EachNumber(const FPlant& Plant, bool bWithWater, TVisit Visit)
	{
		Visit(Plant.AgeHours);
		Visit(Plant.StageHours);
		Visit(Plant.Frame);
		Visit(Plant.BudGrams);
		Visit(Plant.FlowerProgress);
		if (bWithWater)
		{
			Visit(Plant.Water);
		}
		Visit(Plant.RootWetness);
		Visit(Plant.Feed);
		Visit(Plant.Health);
		Visit(Plant.Stress);
		Visit(Plant.TipBurn);
		Visit(Plant.Legginess);
		Visit(Plant.GrowthHours);
		for (float Light : Plant.LightHistory)
		{
			Visit(Light);
		}
		Visit(Plant.LastWaterScore);
		Visit(Plant.LastFeedScore);
		Visit(Plant.LastDailyLight);
		Visit(Plant.FlowerStatHours);
		Visit(Plant.FlowerCareSum);
		Visit(Plant.FlowerStressSum);
		Visit(Plant.FlowerLightSum);
	}

	template <typename TVisit>
	void EachNumber(const FBatch& Batch, TVisit Visit)
	{
		Visit(Batch.DryGrams);
		Visit(Batch.Moisture);
		Visit(Batch.PotencyPercent);
		Visit(Batch.Care);
		Visit(Batch.AromaPotential);
		Visit(Batch.Consistency);
		Visit(Batch.TrimQuality);
		Visit(Batch.DryingHours);
		Visit(Batch.DryProgress);
		Visit(Batch.DaysToDry);
		Visit(Batch.DrySmoothnessScore);
		Visit(Batch.AromaKeep);
		Visit(Batch.MoldDays);
		Visit(Batch.CureHours);
		Visit(Batch.Taint);
	}

	template <typename TVisit>
	void EachNumber(const FQuality& Quality, TVisit Visit)
	{
		Visit(Quality.PotencyPercent);
		Visit(Quality.Potency);
		Visit(Quality.Aroma);
		Visit(Quality.Look);
		Visit(Quality.Smoothness);
		Visit(Quality.Safety);
		Visit(Quality.Consistency);
		Visit(Quality.Overall);
		Visit(Quality.WeightGrams);
	}

	// A plant's numbers as one number, with or without the pot water.
	std::uint64_t Folded(const FPlant& Plant, bool bWithWater)
	{
		FPlay Scratch;
		EachNumber(Plant, bWithWater, [&Scratch](float Value) { Scratch.Fold(Value); });
		Scratch.Fold(static_cast<int>(Plant.Stage));
		Scratch.Fold(Plant.LightHistoryNext);
		Scratch.Fold(Plant.LightHoursRecorded);
		return Scratch.Fingerprint;
	}

	std::uint64_t Folded(const FBatch& Batch)
	{
		FPlay Scratch;
		EachNumber(Batch, [&Scratch](float Value) { Scratch.Fold(Value); });
		Scratch.Fold(static_cast<int>(Batch.Stage));
		return Scratch.Fingerprint;
	}

	// The rules a living or dead plant must keep after any hour.
	void CheckPlant(FPlay& Play, const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
	{
		EachNumber(Plant, true, [&Play](float Value) { Real(Play, Value, "a number of the plant"); });
		Within(Play, Plant.Frame, 0.f, 1.f, "Frame");
		Within(Play, Plant.Water, 0.f, 1.f, "Water");
		Within(Play, Plant.RootWetness, 0.f, 1.f, "RootWetness");
		Within(Play, Plant.Health, 0.f, 1.f, "Health");
		Within(Play, Plant.Stress, 0.f, 1.f, "Stress");
		Within(Play, Plant.TipBurn, 0.f, 1.f, "TipBurn");
		Within(Play, Plant.Legginess, 0.f, 1.f, "Legginess");
		Within(Play, Plant.LastWaterScore, 0.f, 1.f, "LastWaterScore");
		Within(Play, Plant.LastFeedScore, 0.f, 1.f, "LastFeedScore");
		Within(Play, Plant.LastDailyLight, 0.f, 1.f, "LastDailyLight");
		Holds(Play, Plant.Feed >= 0.f, "soil food went below nothing", static_cast<double>(Plant.Feed));
		Holds(Play, Plant.FlowerProgress >= 0.f, "FlowerProgress went below 0", static_cast<double>(Plant.FlowerProgress));
		Holds(Play, Plant.LightHistoryNext >= 0 && Plant.LightHistoryNext < HoursPerDay, "the light history lost its place", Plant.LightHistoryNext);
		Holds(Play, Plant.LightHoursRecorded >= 0 && Plant.LightHoursRecorded <= HoursPerDay, "the light history holds more than a day", Plant.LightHoursRecorded);
		for (float Light : Plant.LightHistory)
		{
			Holds(Play, Light >= 0.f, "an hour of light below nothing", static_cast<double>(Light));
		}
		// The most buds a plant can carry: its best yield, kept growing through the ripe window,
		// and for the one last hour of biology in which it turns overripe.
		const float Window = Strain.RipeWindowDays / Strain.FloweringDays + 1.f / (Strain.FloweringDays * static_cast<float>(HoursPerDay));
		Within(Play, Plant.BudGrams, 0.f, Strain.MaxDryYieldGrams * (1.f + Window) * 1.001f, "BudGrams");
		Holds(Play, (Plant.Health > 0.f) == (Plant.Stage != EStage::Dead), "a plant is dead exactly when its health is 0", static_cast<double>(Plant.Health));

		const FLook Look = LookOf(Plant, Strain, Rules);
		Holds(Play, Look.Stage == Plant.Stage, "the look shows another stage");
		Within(Play, Look.Size, 0.f, 1.f, "Look.Size");
		Within(Play, Look.HeightCm, 0.f, Strain.HeightAtFullFrameCm * (1.f + Rules.LowLightStretch) * 1.001f, "Look.HeightCm");
		Within(Play, Look.BudFill, 0.f, (1.f + Window) * 1.001f, "Look.BudFill");
		Within(Play, Look.Droop, 0.f, 1.f, "Look.Droop");
		Within(Play, Look.Yellowing, 0.f, 1.f, "Look.Yellowing");
		Within(Play, Look.TipBurn, 0.f, 1.f, "Look.TipBurn");
		Within(Play, Look.Legginess, 0.f, 1.f, "Look.Legginess");
		Within(Play, Look.WaterLevel, 0.f, 1.f, "Look.WaterLevel");
		Within(Play, Look.ClearShare, 0.f, 1.f, "Look.ClearShare");
		Within(Play, Look.CloudyShare, 0.f, 1.f, "Look.CloudyShare");
		Within(Play, Look.AmberShare, 0.f, 1.f, "Look.AmberShare");
		Within(Play, Look.ClearShare + Look.CloudyShare + Look.AmberShare, 0.9999f, 1.0001f, "the three trichome shares together");
		Within(Play, SmellOf(Plant, Strain, Rules), 0.f, 10.f, "the plant's smell");
		Holds(Play, Plant.Stage != EStage::Dead || SmellOf(Plant, Strain, Rules) == 0.f, "a dead plant smells");
	}

	// The rules a batch and its report card must keep. Returns the card.
	FQuality CheckBatch(FPlay& Play, const FBatch& Batch, const FStrain& Strain, const FRules& Rules)
	{
		EachNumber(Batch, [&Play](float Value) { Real(Play, Value, "a number of the batch"); });
		Holds(Play, Batch.DryGrams >= 0.f, "a batch weighs less than nothing", static_cast<double>(Batch.DryGrams));
		Within(Play, Batch.Moisture, Rules.MinMoisture, Rules.WetMoisture, "Moisture");
		Within(Play, Batch.PotencyPercent, 0.f, Strain.PotencyPercent, "the batch's PotencyPercent");
		Within(Play, Batch.Care, 0.f, 1.f, "Care");
		Within(Play, Batch.TrimQuality, 0.f, 1.f, "TrimQuality");
		Within(Play, Batch.AromaKeep, 0.f, 1.f, "AromaKeep");
		Within(Play, Batch.AromaPotential, 0.f, 100.f, "AromaPotential");
		Within(Play, Batch.Consistency, 0.f, 100.f, "the batch's Consistency");
		Holds(Play, Batch.MoldDays >= 0.f && Batch.DryingHours >= 0.f && Batch.CureHours >= 0.f && Batch.DryProgress >= 0.f,
			"a batch's clock ran backward");
		Within(Play, JarWaterActivity(Batch, Rules), 0.f, 1.f, "JarWaterActivity");
		Within(Play, SmellOf(Batch, Rules), 0.f, 10.f, "the batch's smell");

		const FQuality Card = GradeBatch(Batch, Rules);
		EachNumber(Card, [&Play](float Value) { Real(Play, Value, "a number of the report card"); });
		Within(Play, Card.PotencyPercent, 0.f, Strain.PotencyPercent, "the card's PotencyPercent");
		Within(Play, Card.Potency, 0.f, 100.f, "Potency");
		Within(Play, Card.Aroma, 0.f, 100.f, "Aroma");
		Within(Play, Card.Look, 0.f, 100.f, "Look");
		Within(Play, Card.Smoothness, 0.f, 100.f, "Smoothness");
		Within(Play, Card.Safety, 0.f, 100.f, "Safety");
		Within(Play, Card.Consistency, 0.f, 100.f, "Consistency");
		Within(Play, Card.Overall, 0.f, 100.f, "Overall");
		// Worked out here from the table's own lines, not by asking the model again.
		const EGrade Earned = Card.Overall >= Rules.GradeExoticMin ? EGrade::Exotic
			: Card.Overall >= Rules.GradeLoudMin ? EGrade::Loud
			: Card.Overall >= Rules.GradeGoodMin ? EGrade::Good
			: Card.Overall >= Rules.GradeMidsMin ? EGrade::Mids : EGrade::Shake;
		Holds(Play, Card.Grade == Earned, "the grade isn't the grade for the overall score", static_cast<double>(Card.Overall));
		Holds(Play, Card.WeightGrams == WeightGrams(Batch), "the card's weight isn't the batch's weight", static_cast<double>(Card.WeightGrams));
		Holds(Play, Card.WeightGrams >= Batch.DryGrams, "a batch weighs less than its dry matter", static_cast<double>(Card.WeightGrams));
		Holds(Play, Card.bReadyToSell == (Batch.DryGrams > 0.f && Batch.Moisture <= Rules.SellableMaxMoisture),
			"ready to sell means there are buds and they are dry enough");
		return Card;
	}

	// How one made-up player grows.
	struct FGrower
	{
		int WaterHabit = 0;      // 0 waters when the pot is light, 1 pours at random, 2 forgets, 3 drowns it
		float WaterWhenBelow = 0.f;
		float PourSize = 0.f;
		bool bFeedsWhenHungry = false; // tops the soil up when it runs low
		float FeedChance = 0.f;  // otherwise: chance each hour of a random scoop
		int LitHours = 18;       // lamp hours a day, until FlipDay
		int FlipDay = 0;         // the in-game day the timer goes to FlipHours
		int FlipHours = 12;
		int LampHabit = 0;       // 0 keeps the best distance, 1 hangs it somewhere and leaves it, 2 moves it all the time
		float LampDistanceCm = 0.f;
		float CutChance = 0.f;   // chance each hour of reaching for the scissors
		FLamp Lamp;
	};

	FLamp LampRow(const char* Gear)
	{
		const auto Number = [Gear](const char* Column) { return SimTest::FCraftData::Number(Tables().Equipment, Gear, Column); };
		return { Number("LightOutput"), Number("BestDistanceCm"), Number("BurnDistanceCm") };
	}

	FGrower MakeGrower(FDice& Dice)
	{
		FGrower Grower;
		// Most players water sensibly, so that enough plants live to be cut.
		const bool bSensible = Dice.Chance(0.7f);
		Grower.WaterHabit = bSensible ? 0 : Dice.Below(4);
		Grower.WaterWhenBelow = bSensible ? Dice.Between(0.3f, 0.45f) : Dice.Between(0.05f, 0.7f);
		Grower.PourSize = bSensible ? Dice.Between(0.2f, 0.35f) : Dice.Between(0.05f, 1.5f);
		Grower.bFeedsWhenHungry = Dice.Chance(0.6f);
		Grower.FeedChance = Dice.Chance(0.5f) ? 0.f : Dice.Between(0.f, 0.05f);
		static const int Timers[] = { 18, 18, 18, 18, 18, 24, 20, 12, 12, 14, 6, 0 };
		Grower.LitHours = Timers[Dice.Below(12)];
		Grower.FlipDay = Dice.Below(40);
		Grower.FlipHours = Dice.Chance(0.8f) ? 12 : Dice.Below(25);
		Grower.LampHabit = Dice.Chance(0.5f) ? 0 : 1 + Dice.Below(2);
		Grower.LampDistanceCm = Dice.Between(0.f, 120.f);
		static const float Scissors[] = { 0.f, 0.f, 0.002f, 0.02f, 0.3f };
		Grower.CutChance = Scissors[Dice.Below(5)];
		static const char* Lamps[] = { "Lamp_GC75", "Lamp_GC75", "Lamp_SP100", "Lamp_SP200" };
		Grower.Lamp = LampRow(Lamps[Dice.Below(4)]);
		if (Dice.Chance(0.2f))
		{
			// Any lamp a table could hold: bright or dim, with any burn distance.
			Grower.Lamp = { Dice.Between(0.05f, 1.5f), Dice.Between(5.f, 80.f), Dice.Between(0.f, 60.f) };
		}
		return Grower;
	}

	// A strain and a rules row nobody wrote: every number anywhere in the range its column
	// allows, put in the order the table checks ask for. The model must hold for any row
	// those checks let in, because tuning is done by changing rows.
	template <typename TRow, int N>
	void FillInRange(TRow& Row, const TNumberColumn<TRow> (&Columns)[N], FDice& Dice)
	{
		for (const TNumberColumn<TRow>& Column : Columns)
		{
			// One number in five sits right on an end of its range.
			const int Pick = Dice.Below(10);
			Row.*(Column.Member) = Pick == 0 ? Column.Min : Pick == 1 ? Column.Max : Dice.Between(Column.Min, Column.Max);
		}
	}

	void InOrder(std::initializer_list<float*> Numbers)
	{
		std::vector<float> Sorted;
		for (float* Number : Numbers)
		{
			Sorted.push_back(*Number);
		}
		std::sort(Sorted.begin(), Sorted.end());
		std::size_t Index = 0;
		for (float* Number : Numbers)
		{
			*Number = Sorted[Index++];
		}
	}

	bool MadeUpRows(FDice& Dice, FStrain& Strain, FRules& Rules)
	{
		FillInRange(Strain, StrainNumberColumns, Dice);
		Strain.FloweringType = Dice.Chance(0.5f) ? EFloweringType::Autoflower : EFloweringType::Photoperiod;
		FillInRange(Rules, RulesNumberColumns, Dice);
		InOrder({ &Rules.DamageThreshold, &Rules.StressThreshold });
		InOrder({ &Rules.WaterWiltPoint, &Rules.WaterComfortMin, &Rules.WaterComfortMax });
		InOrder({ &Rules.FeedComfortMin, &Rules.FeedComfortMax, &Rules.FeedBurnMax });
		InOrder({ &Rules.MinMoisture, &Rules.DryMoisture, &Rules.WetMoisture });
		Rules.SellableMaxMoisture = Rules.SellableMaxMoisture < Rules.DryMoisture ? Rules.DryMoisture : Rules.SellableMaxMoisture;
		Rules.RoomMoisture = Rules.RoomMoisture < Rules.DryMoisture ? Rules.RoomMoisture : 0.5f * Rules.DryMoisture;
		InOrder({ &Rules.HarshDryDays, &Rules.MoldDryDays });
		InOrder({ &Rules.JarDryActivity, &Rules.JarMoldActivity });
		InOrder({ &Rules.GradeMidsMin, &Rules.GradeGoodMin, &Rules.GradeLoudMin, &Rules.GradeExoticMin });
		// Slow rows would take all day to grow; the demo's rows run at 3.5 to 20.
		Rules.BiologySpeed = Rules.BiologySpeed < 2.f ? 2.f : Rules.BiologySpeed;
		const auto Ignore = [](const char*, const char*) {};
		return ValidateStrain(Strain, Ignore) == 0 && ValidateRules(Rules, Ignore) == 0;
	}

	// The scale and bags half: the rules that go with them, picked once.
	struct FBench
	{
		CraftSim::FRules Rules;
		CraftSim::FStep Weigh;
		std::vector<float> Orders; // grams of each bag size
	};

	const FBench& Bench()
	{
		static const FBench Made = []
		{
			FBench Out;
			Out.Rules = Tables().RulesFor("VersionOne", "VersionOne");
			Out.Weigh = Tables().Recipe("Bag_Zip").Steps[0];
			for (const char* Size : { "Gram", "Eighth", "Quarter", "Half", "Ounce" })
			{
				Out.Orders.push_back(SimTest::FCraftData::Number(Tables().PackageSizes, Size, "Grams"));
			}
			return Out;
		}();
		return Made;
	}

	// Grows one plant. Returns true with the batch if the player cut it.
	bool PlayGrow(FPlay& Play, FDice& Dice, const FStrain& Strain, const FRules& Rules, FCounts& Counts, FBatch& OutBatch)
	{
		const FGrower Grower = MakeGrower(Dice);
		FPlant Plant = NewPlant(Rules);
		CheckPlant(Play, Plant, Strain, Rules);

		// Long enough to go overripe at an easy pace, and sometimes much shorter.
		const float LifeDays = Strain.GerminationDays + Strain.SeedlingDays + Strain.VegDays + Strain.FloweringDays + Strain.RipeWindowDays;
		const int LifeHours = static_cast<int>(LifeDays * 24.f / Rules.BiologySpeed * 1.4f);
		const int FullHours = LifeHours < 1500 ? LifeHours : 1500;
		const int Hours = Dice.Chance(0.2f) ? 1 + Dice.Below(FullHours) : FullHours;

		bool bDead = false;
		for (int Hour = 0; Hour < Hours && !Play.bBroken; ++Hour)
		{
			Play.Step = Hour;
			++Counts.Steps;

			// Watering.
			const bool bPour = Grower.WaterHabit == 0 ? Plant.Water < Grower.WaterWhenBelow
				: Grower.WaterHabit == 1 ? Dice.Chance(0.1f)
				: Grower.WaterHabit == 2 ? Dice.Chance(0.004f)
				: Dice.Chance(0.5f);
			if (bPour)
			{
				const float FeedBefore = Plant.Feed;
				const float WaterBefore = Plant.Water;
				Water(Plant, Rules, Grower.WaterHabit == 1 ? Dice.Between(0.f, 1.5f) : Grower.PourSize);
				Holds(Play, Plant.Water >= WaterBefore, "pouring water dried the pot", static_cast<double>(Plant.Water));
				Holds(Play, Plant.Feed <= FeedBefore, "pouring water added food", static_cast<double>(Plant.Feed));
			}
			if (Grower.bFeedsWhenHungry ? Plant.Feed < Rules.FeedComfortMin : Dice.Chance(Grower.FeedChance))
			{
				const float FeedBefore = Plant.Feed;
				Feed(Plant, Grower.bFeedsWhenHungry ? 0.5f * (Rules.FeedComfortMax - Rules.FeedComfortMin) : Dice.Between(0.f, 0.6f));
				Holds(Play, Plant.Feed >= FeedBefore, "feeding took food away", static_cast<double>(Plant.Feed));
			}

			// The lamp: a timer, and a distance from the top of the plant.
			const int Day = Hour / HoursPerDay;
			const int LitHours = Day >= Grower.FlipDay ? Grower.FlipHours : Grower.LitHours;
			const bool bLampOn = Hour % HoursPerDay < LitHours;
			const float Distance = Grower.LampHabit == 0 ? Grower.Lamp.BestDistanceCm
				: Grower.LampHabit == 1 ? Grower.LampDistanceCm - HeightCm(Plant, Strain, Rules)
				: Dice.Between(0.f, 150.f);
			const FLight Light = LightAtCanopy(Grower.Lamp, bLampOn, Distance);
			Real(Play, Light.Intensity, "light");
			Within(Play, Light.Intensity, 0.f, Grower.Lamp.LightOutput, "light at the canopy");
			Within(Play, Light.Burn, 0.f, 1.f, "lamp burn");
			Holds(Play, bLampOn || (Light.Intensity == 0.f && Light.Burn == 0.f), "a lamp that is off gives light");

			const FPlant Before = Plant;
			const std::uint32_t Events = AdvanceGameHour(Plant, Strain, Rules, Light);
			CheckPlant(Play, Plant, Strain, Rules);
			Holds(Play, Plant.Stage >= Before.Stage, "the stage went backward", static_cast<double>(Plant.Stage));
			Holds(Play, ((Events & Event::StageChanged) != 0) == (Plant.Stage != Before.Stage), "StageChanged doesn't match the stage");
			Holds(Play, ((Events & Event::Died) != 0) == (Plant.Stage == EStage::Dead && Before.Stage != EStage::Dead), "Died doesn't match the stage");
			Holds(Play, Plant.BudGrams >= Before.BudGrams, "buds lost weight on the plant", static_cast<double>(Plant.BudGrams));
			Holds(Play, Plant.AgeHours >= Before.AgeHours, "the plant got younger", static_cast<double>(Plant.AgeHours));
			Holds(Play, Plant.Water <= Before.Water, "an hour without a pour added water", static_cast<double>(Plant.Water));

			if (Plant.Stage == EStage::Dead)
			{
				// Dead stays dead: only the pot keeps drying, and there is nothing to cut.
				if (!bDead)
				{
					bDead = true;
					++Counts.Deaths;
				}
				else
				{
					Holds(Play, Folded(Plant, false) == Folded(Before, false), "an hour changed a dead plant");
				}
				Holds(Play, !CanHarvest(Plant), "a dead plant can be harvested");
				FBatch Untouched;
				Untouched.DryGrams = -7.f;
				Holds(Play, !Harvest(Plant, Strain, Rules, 0.5f, Untouched) && Untouched.DryGrams == -7.f, "a dead plant gave a harvest");
				if (Dice.Chance(0.05f))
				{
					break; // the player gives up on it
				}
				continue;
			}

			// The scissors, at any moment. Before there is anything to cut they do nothing.
			const bool bLastHour = Hour + 1 == Hours;
			if (Dice.Chance(Grower.CutChance) || bLastHour)
			{
				const float Trim = Dice.Chance(0.2f) ? static_cast<float>(Dice.Below(2)) : Dice.Unit();
				const std::uint64_t PlantBefore = Folded(Plant, true);
				FBatch Batch;
				Batch.DryGrams = -7.f;
				const bool bCut = Harvest(Plant, Strain, Rules, Trim, Batch);
				Holds(Play, bCut == CanHarvest(Plant), "Harvest and CanHarvest disagree");
				Holds(Play, Folded(Plant, true) == PlantBefore, "cutting changed the plant's numbers");
				if (!bCut)
				{
					Holds(Play, Batch.DryGrams == -7.f, "a refused harvest wrote a batch");
					continue;
				}
				Holds(Play, Batch.DryGrams == Plant.BudGrams, "the harvest isn't the plant's buds", static_cast<double>(Batch.DryGrams));
				Holds(Play, Batch.Stage == EBatchStage::Drying && Batch.Moisture == Rules.WetMoisture, "a fresh harvest isn't fresh");
				Holds(Play, Batch.TrimQuality == Trim, "the trim isn't the trim given", static_cast<double>(Batch.TrimQuality));
				// A ripe plant that never got light has no buds, and there is nothing to cut.
				Holds(Play, Batch.DryGrams > 0.f, "a harvest came out empty");
				Counts.EmptyHarvests += Batch.DryGrams > 0.f ? 0 : 1;
				++Counts.Harvests;
				Counts.EarlyCuts += Plant.Stage == EStage::Flowering ? 1 : 0;
				EachNumber(Plant, true, [&Play](float Value) { Play.Fold(Value); });
				OutBatch = Batch;
				return true;
			}
		}
		EachNumber(Plant, true, [&Play](float Value) { Play.Fold(Value); });
		return false;
	}

	// Dries, jars, burps, weighs and bags one harvest.
	void PlayBatch(FPlay& Play, FDice& Dice, const FStrain& Strain, const FRules& Rules, FCounts& Counts, FBatch Batch)
	{
		const FBench& Table = Bench();
		CraftSim::FRandom Grabs = CraftSim::SeededRandom(Dice.Next());
		CraftSim::FPan Pan;

		const int DrySpot = Dice.Below(4);          // 0 ideal, 1 damp, 2 hot, 3 changes by the hour
		const float JarChance = Dice.Chance(0.3f) ? 0.2f : Dice.Between(0.f, 0.03f);
		const float BenchChance = Dice.Between(0.1f, 0.9f); // how much of the time is spent at the scale
		const float ScaleStep = Dice.Chance(0.5f) ? 0.1f : 0.01f;

		// Dry matter is what can't appear from nowhere: water leaves, buds don't arrive.
		const double HarvestDry = static_cast<double>(Batch.DryGrams);
		const double HarvestWeight = static_cast<double>(WeightGrams(Batch));
		double DryOut = 0.0;    // dry matter that left in bags and by the gram
		double WeightOut = 0.0; // the same, as weighed when it left

		const auto DryShare = [](const FBatch& Of) { return 1.0 - static_cast<double>(Of.Moisture); };
		const auto CheckTotals = [&]()
		{
			const double Dry = DryOut + static_cast<double>(Batch.DryGrams);
			Holds(Play, Dry <= HarvestDry * 1.0001 + 1e-6, "dry grams appeared from nowhere", Dry - HarvestDry);
			Holds(Play, Dry >= HarvestDry * 0.9999 - 1e-6, "dry grams vanished", Dry - HarvestDry);
			const double Weight = WeightOut + static_cast<double>(WeightGrams(Batch));
			Holds(Play, Weight <= HarvestWeight * 1.0001 + 1e-6, "bags and jar together outweigh the harvest", Weight - HarvestWeight);
		};

		CheckBatch(Play, Batch, Strain, Rules);
		const int Steps = 40 + Dice.Below(360);
		for (int Step = 0; Step < Steps && !Play.bBroken; ++Step)
		{
			Play.Step = 100000 + Step;
			++Counts.Steps;
			const FBatch Before = Batch;
			const float PanBefore = Pan.TrueGrams;

			if (!Dice.Chance(BenchChance))
			{
				// An hour passes, on the line or in the jar.
				const float Speed = DrySpot == 0 ? 1.f : DrySpot == 1 ? Dice.Between(0.f, 0.5f) : DrySpot == 2 ? Dice.Between(1.5f, 4.f) : Dice.Between(0.f, 4.f);
				AdvanceBatchGameHour(Batch, Rules, Speed);
				Holds(Play, Batch.DryGrams == Before.DryGrams, "an hour changed the dry matter", static_cast<double>(Batch.DryGrams));
				Holds(Play, Batch.Stage == Before.Stage, "an hour moved the batch in or out of the jar");
				Holds(Play, Before.Stage == EBatchStage::Drying || Batch.Moisture == Before.Moisture, "a closed jar changed its moisture", static_cast<double>(Batch.Moisture));
				if (Batch.Stage == EBatchStage::Drying && Dice.Chance(JarChance))
				{
					const std::uint64_t Numbers = Folded(Batch);
					MoveToJar(Batch, Rules);
					++Counts.Jarred;
					Holds(Play, Batch.Stage == EBatchStage::Curing, "the jar didn't take the batch");
					Batch.Stage = EBatchStage::Drying;
					Holds(Play, Folded(Batch) == Numbers, "jarring changed the buds");
					Batch.Stage = EBatchStage::Curing;
				}
			}
			else
			{
				switch (Dice.Below(8))
				{
				case 0:
				{
					Burp(Batch, Rules);
					Counts.Burps += Batch.Moisture < Before.Moisture ? 1 : 0;
					Holds(Play, Before.Stage == EBatchStage::Curing || Folded(Batch) == Folded(Before), "burping changed buds that aren't in a jar");
					Holds(Play, Batch.Moisture >= (Before.Moisture < Rules.RoomMoisture ? Before.Moisture : Rules.RoomMoisture) - 1e-6f, "a burp dried buds past room air", static_cast<double>(Batch.Moisture));
					break;
				}
				case 1:
				case 2:
				case 3:
				{
					const CraftSim::EGrab Grab = static_cast<CraftSim::EGrab>(Dice.Below(3));
					const float Left = CraftSim::GramsLeftOffPan(Batch, Pan);
					const float Added = CraftSim::AddToPan(Pan, Batch, Table.Rules, Grab, Grabs);
					const float Settled = PanBefore < WeightGrams(Batch) ? PanBefore : WeightGrams(Batch);
					Within(Play, Added, 0.f, Left, "a grab onto the pan");
					// Buds that dried or were burped with some on the pan come off it before the grab lands.
					Holds(Play, Pan.TrueGrams <= WeightGrams(Batch) * 1.00001f, "a grab left more on the pan than the batch holds", static_cast<double>(Pan.TrueGrams - WeightGrams(Batch)));
					Holds(Play, Pan.TrueGrams >= Settled, "adding to the pan lightened it", static_cast<double>(Pan.TrueGrams));
					break;
				}
				case 4:
				{
					const CraftSim::EGrab Grab = static_cast<CraftSim::EGrab>(Dice.Below(3));
					const float Taken = CraftSim::TakeFromPan(Pan, Batch, Table.Rules, Grab, Grabs);
					const float Settled = PanBefore < WeightGrams(Batch) ? PanBefore : WeightGrams(Batch);
					Within(Play, Taken, 0.f, Settled, "a grab off the pan");
					Within(Play, Pan.TrueGrams, 0.f, Settled, "the pan after a grab came off");
					break;
				}
				case 5:
				case 6:
				{
					// Sealing, at any moment: empty pan, wet buds, far off the order, anything.
					const float Target = Dice.Chance(0.8f) ? Table.Orders[static_cast<std::size_t>(Dice.Below(static_cast<int>(Table.Orders.size())))] : Dice.Between(0.1f, 30.f);
					const float SmellCut = Dice.Between(0.f, 100.f);
					const float Drift = Dice.Chance(0.3f) ? Dice.Between(-0.4f, 0.4f) : 0.f;
					if (Dice.Chance(0.5f))
					{
						// A careful player first: handfuls, pinches and crumbs until the scale shows the order.
						for (int Tap = 0; Tap < 60; ++Tap)
						{
							const float Miss = CraftSim::ScaleReading(Pan.TrueGrams, ScaleStep) - Target;
							if (std::fabs(Miss) < 0.5f * ScaleStep)
							{
								break;
							}
							const float Off = std::fabs(Miss);
							const CraftSim::EGrab Grab = Off > 1.5f * Table.Rules.HandfulGrams ? CraftSim::EGrab::Handful
								: Off > 1.5f * Table.Rules.PinchGrams ? CraftSim::EGrab::Pinch : CraftSim::EGrab::Crumb;
							if (Miss < 0.f)
							{
								CraftSim::AddToPan(Pan, Batch, Table.Rules, Grab, Grabs);
							}
							else
							{
								CraftSim::TakeFromPan(Pan, Batch, Table.Rules, Grab, Grabs);
							}
						}
					}
					const float OnPan = Pan.TrueGrams;
					const FQuality Card = GradeBatch(Batch, Rules);
					const float Have = WeightGrams(Batch);
					// Hours and burps may have shrunk the batch under the pan (StalePans). SealBag lowers
					// the pan to what is left first, and seals nothing if the scale shows less for it.
					const float Settled = OnPan < Have ? OnPan : Have;
					const bool bSellable = Settled > 0.f && Card.bReadyToSell;
					const bool bShowsLess = CraftSim::ScaleReading(Settled, ScaleStep, Drift) < CraftSim::ScaleReading(OnPan, ScaleStep, Drift);
					CraftSim::FBag Bag;
					Bag.TrueGrams = -7.f;
					const bool bSealed = CraftSim::SealBag(Pan, Batch, Rules, Table.Weigh, Target, ScaleStep, SmellCut, Bag, Drift);
					if (!bShowsLess)
					{
						Holds(Play, bSealed == bSellable, "a bag seals exactly when there are sellable buds on the pan");
					}
					else
					{
						// Less than a milligram off the pan is the rounding of a weight, and may still seal.
						Holds(Play, !bSealed || (bSellable && OnPan - Settled < 0.001f), "a bag sealed at a reading the scale no longer shows",
							static_cast<double>(OnPan - Settled));
						Counts.OldReadings += !bSealed && bSellable ? 1 : 0;
					}
					if (!bSealed)
					{
						++Counts.SealsRefused;
						Holds(Play, Bag.TrueGrams == -7.f && Folded(Batch) == Folded(Before), "a refused seal changed the batch or made a bag");
						Holds(Play, Pan.TrueGrams == Settled, "a refused seal left the pan at something other than what the batch covers",
							static_cast<double>(Pan.TrueGrams - Settled));
						break;
					}
					++Counts.BagsSealed;
					Counts.ExactBags += Bag.Verdict == CraftSim::EBagVerdict::Exact ? 1 : 0;
					Counts.JarsEmptied += Batch.DryGrams == 0.f ? 1 : 0;
					Holds(Play, Pan.TrueGrams == 0.f, "sealing left buds on the pan", static_cast<double>(Pan.TrueGrams));
					Holds(Play, Bag.TrueGrams > 0.f && Bag.TrueGrams <= OnPan && Bag.TrueGrams <= Have, "a bag holds more than was on the pan or in the batch", static_cast<double>(Bag.TrueGrams));
					Holds(Play, Bag.Quality.WeightGrams == Bag.TrueGrams, "a bag's card doesn't carry its true weight", static_cast<double>(Bag.Quality.WeightGrams));
					Holds(Play, Bag.TargetGrams == Target, "a bag forgot its order");
					Holds(Play, Bag.Verdict == CraftSim::VerdictFor(Bag.TrueGrams, Target, Table.Weigh.PerfectBand), "a bag's verdict isn't the verdict for its true weight");
					Holds(Play, Bag.ShownGrams == CraftSim::ScaleReading(Bag.TrueGrams, ScaleStep, Drift), "a bag's label isn't what the scale read");
					Holds(Play, Bag.ShownGrams == 0.f || (Bag.ShownGrams > 0.f && std::fabs(Bag.ShownGrams - (Bag.TrueGrams + Drift)) <= 0.5f * ScaleStep + 1e-4f),
						"the scale read more than half a step off", static_cast<double>(Bag.ShownGrams - Bag.TrueGrams));
					Holds(Play, Bag.SmellReductionPercent == SmellCut, "a bag forgot its packaging");
					Holds(Play, Bag.Quality.Grade == Card.Grade && Bag.Quality.Overall == Card.Overall && Bag.Quality.Safety == Card.Safety
						&& Bag.Quality.Potency == Card.Potency && Bag.Quality.bReadyToSell, "a bag doesn't carry the batch's report card");
					const EconomySim::FBag ForSale = EconomySim::BagForSale(Bag);
					Holds(Play, ForSale.Grams == Bag.TrueGrams && ForSale.Grade == Bag.Quality.Grade && ForSale.Safety == Bag.Quality.Safety,
						"the bag offered for sale isn't the sealed bag", static_cast<double>(ForSale.Grams));
					Holds(Play, Batch.Moisture == Before.Moisture, "sealing changed the moisture of what is left");
					DryOut += static_cast<double>(Bag.TrueGrams) * DryShare(Before);
					WeightOut += static_cast<double>(Bag.TrueGrams);
					Play.Fold(Bag.TrueGrams);
					Play.Fold(Bag.ShownGrams);
					Play.Fold(static_cast<int>(Bag.Verdict));
					break;
				}
				default:
				{
					// Taking buds straight out of the batch, but never the ones on the pan.
					const float Left = CraftSim::GramsLeftOffPan(Batch, Pan);
					const float Asked = Dice.Chance(0.1f) ? Left + 1.f : Dice.Between(0.f, 4.f);
					const float Wanted = Asked < Left ? Asked : Left;
					const float Taken = TakeGrams(Batch, Wanted);
					Within(Play, Taken, 0.f, Wanted, "grams taken from the batch");
					Holds(Play, Taken == Wanted || !(Wanted > 0.f), "the batch gave fewer grams than it had", static_cast<double>(Taken - Wanted));
					Holds(Play, Batch.Moisture == Before.Moisture, "taking grams changed the moisture of what is left");
					DryOut += static_cast<double>(Taken) * DryShare(Before);
					WeightOut += static_cast<double>(Taken);
					break;
				}
				}
			}

			Counts.StalePans += Pan.TrueGrams > WeightGrams(Batch) * 1.00001f && Pan.TrueGrams == PanBefore && WeightGrams(Batch) < WeightGrams(Before) ? 1 : 0;
			CheckBatch(Play, Batch, Strain, Rules);
			CheckTotals();
			Holds(Play, Batch.Moisture <= Before.Moisture, "buds got wetter", static_cast<double>(Batch.Moisture - Before.Moisture));
			Holds(Play, Batch.DryGrams <= Before.DryGrams, "the batch gained dry matter", static_cast<double>(Batch.DryGrams - Before.DryGrams));
			Holds(Play, WeightGrams(Batch) <= WeightGrams(Before), "the batch got heavier", static_cast<double>(WeightGrams(Batch) - WeightGrams(Before)));
			Holds(Play, Batch.AromaKeep <= Before.AromaKeep, "lost aroma came back", static_cast<double>(Batch.AromaKeep));
			Holds(Play, Batch.MoldDays >= Before.MoldDays, "mold went away", static_cast<double>(Batch.MoldDays));
			Holds(Play, GradeBatch(Batch, Rules).Safety <= GradeBatch(Before, Rules).Safety, "safety came back", static_cast<double>(Batch.MoldDays));
			Holds(Play, Batch.PotencyPercent == Before.PotencyPercent && Batch.TrimQuality == Before.TrimQuality && Batch.Care == Before.Care,
				"what was fixed at harvest changed");
			Real(Play, Pan.TrueGrams, "the pan");
			Holds(Play, Pan.TrueGrams >= 0.f, "the pan weighs less than nothing", static_cast<double>(Pan.TrueGrams));
			const float Reading = CraftSim::ScaleReading(Pan.TrueGrams, ScaleStep);
			Holds(Play, Reading >= 0.f && std::fabs(Reading - Pan.TrueGrams) <= 0.5f * ScaleStep + 1e-4f, "the scale is more than half a step off the pan", static_cast<double>(Reading - Pan.TrueGrams));
		}
		// Last, the rest of it in one bag: handfuls until nothing is left off the pan, then seal.
		// The jar must be empty to the last crumb, not left with dust nobody can weigh.
		Play.Step = 200000;
		CraftSim::SettlePan(Pan, Batch); // the scale is read after it has settled, as the game shows it
		for (int Tap = 0; Tap < 300 && CraftSim::GramsLeftOffPan(Batch, Pan) > 0.f; ++Tap)
		{
			CraftSim::AddToPan(Pan, Batch, Table.Rules, CraftSim::EGrab::Handful, Grabs);
		}
		if (!Play.bBroken && Pan.TrueGrams > 0.f && CraftSim::GramsLeftOffPan(Batch, Pan) == 0.f && GradeBatch(Batch, Rules).bReadyToSell)
		{
			const float Have = WeightGrams(Batch);
			const double DryLeft = static_cast<double>(Batch.DryGrams);
			CraftSim::FBag Last;
			Holds(Play, CraftSim::SealBag(Pan, Batch, Rules, Table.Weigh, 3.5f, ScaleStep, 0.f, Last), "the last of the batch wouldn't seal");
			Holds(Play, Last.TrueGrams == Have && Last.Quality.WeightGrams == Have, "the last bag isn't all that was left", static_cast<double>(Last.TrueGrams - Have));
			Holds(Play, Batch.DryGrams == 0.f && WeightGrams(Batch) == 0.f, "dust stayed behind after everything was bagged", static_cast<double>(Batch.DryGrams));
			Holds(Play, !GradeBatch(Batch, Rules).bReadyToSell && SmellOf(Batch, Rules) == 0.f, "an empty batch still sells or smells");
			Holds(Play, CraftSim::AddToPan(Pan, Batch, Table.Rules, CraftSim::EGrab::Crumb, Grabs) == 0.f && Pan.TrueGrams == 0.f, "an empty batch gave a crumb");
			Holds(Play, TakeGrams(Batch, 1.f) == 0.f, "an empty batch gave a gram");
			DryOut += DryLeft;
			CheckTotals();
			++Counts.JarsEmptied;
		}
		EachNumber(Batch, [&Play](float Value) { Play.Fold(Value); });
		Play.Fold(Pan.TrueGrams);
	}

	// One whole play for a seed: a strain, a rules row and a player, all from the seed.
	FPlay PlayOnce(std::uint32_t Seed, FCounts& Counts)
	{
		FPlay Play;
		Play.Seed = Seed;
		FDice Dice{ 0x5EEDull * 1000003ull + Seed };

		const SimTest::FPlantData& Data = Plants();
		FStrain Strain = Data.Strain(Data.StrainOrder[static_cast<std::size_t>(Dice.Below(static_cast<int>(Data.StrainOrder.size())))]);
		// Version one's rules get half the plays: they are what the one-room demo runs on.
		const std::string RulesName = Dice.Chance(0.5f) ? std::string("VersionOne")
			: Data.RulesOrder[static_cast<std::size_t>(Dice.Below(static_cast<int>(Data.RulesOrder.size())))];
		FRules Rules = Data.RulesRow(RulesName);
		// One play in five swaps in rows nobody wrote.
		if (Dice.Chance(0.2f))
		{
			FStrain MadeUpStrain;
			FRules MadeUpRules;
			// A made-up row can break a table check (two numbers that must differ landing on the
			// same end of their range). Those are thrown away, as the game would refuse them.
			for (int Try = 0; Try < 4; ++Try)
			{
				if (MadeUpRows(Dice, MadeUpStrain, MadeUpRules))
				{
					Strain = MadeUpStrain;
					Rules = MadeUpRules;
					++Counts.MadeUpRows;
					break;
				}
			}
		}

		++Counts.Plays;
		FBatch Batch;
		if (PlayGrow(Play, Dice, Strain, Rules, Counts, Batch) && !Play.bBroken)
		{
			PlayBatch(Play, Dice, Strain, Rules, Counts, Batch);
		}
		return Play;
	}
}

SIM_TEST("random play, seed to sealed bag: no bad numbers, nothing out of range, no grams from nowhere, and the same seed plays the same twice")
{
	EXPECT_TRUE(Plants().Problems.empty() && !Plants().StrainOrder.empty() && !Plants().RulesOrder.empty(), "the plant tables load");
	EXPECT_TRUE(Tables().Problems.empty() && Tables().Recipes.count("Bag_Zip") == 1, "the crafting tables load");
	EXPECT_TRUE(Plants().Rules.count("VersionOne") == 1, "version one's plant rules are there");

	FCounts Counts;
	FCounts Again;
	std::uint64_t All = 0;      // every play's last numbers, folded into one
	std::uint64_t AllAgain = 0;
	for (std::uint32_t Seed = 1; Seed <= FUZZ_GROW_SEEDS; ++Seed)
	{
		const FPlay First = PlayOnce(Seed, Counts);
		EXPECT_TRUE(!First.bBroken, First.Broken);
		All = All * 31u + First.Fingerprint;
		const FPlay Second = PlayOnce(Seed, Again);
		EXPECT_TRUE(First.Fingerprint == Second.Fingerprint, "seed " + std::to_string(Seed) + " played differently the second time");
		AllAgain = AllAgain * 31u + Second.Fingerprint;
	}
	EXPECT_TRUE(All == AllAgain && Counts.Steps == Again.Steps && Counts.BagsSealed == Again.BagsSealed, "both passes did the same things");

	// The seeds must keep walking every path, or the test proves nothing.
	EXPECT_GT(Counts.Harvests, 0, "plays that reach a harvest");
	EXPECT_GT(Counts.EarlyCuts, 0, "plays that cut before ripe");
	EXPECT_GT(Counts.Deaths, 0, "plays that kill the plant");
	EXPECT_GT(Counts.Jarred, 0, "plays that jar the buds");
	EXPECT_GT(Counts.Burps, 0, "burps that let damp air out");
	EXPECT_GT(Counts.BagsSealed, 0, "bags sealed");
	EXPECT_GT(Counts.SealsRefused, 0, "seals refused");
	EXPECT_GT(Counts.JarsEmptied, 0, "jars bagged to the last crumb");
	EXPECT_GT(Counts.ExactBags, 0, "bags weighed exactly");
	EXPECT_GT(Counts.MadeUpRows, 0, "plays on made-up table rows");
#if FUZZ_GROW_SEEDS > 1000
	// The wide search says what it walked. The fixed seeds print nothing.
	std::printf("    fingerprint %llx\n", static_cast<unsigned long long>(All));
	std::printf("    %d plays, %lld steps: %d harvests (%d early), %d deaths, %d jarred, %d burps, %d bags, %d seals refused (%d over a reading that had gone), %d jars emptied, %d stale pans, %d exact bags, %d made-up rows, %d empty harvests\n",
		Counts.Plays, Counts.Steps, Counts.Harvests, Counts.EarlyCuts, Counts.Deaths, Counts.Jarred, Counts.Burps, Counts.BagsSealed,
		Counts.SealsRefused, Counts.OldReadings, Counts.JarsEmptied, Counts.StalePans, Counts.ExactBags, Counts.MadeUpRows, Counts.EmptyHarvests);
#endif
}

// Found by the random play above, then pinned down by trying every weight near each bag size.
// The pocket scale reads to a tenth of a gram, and a bag is exact within 0.05 g, so the two
// meet at 0.95 g for a gram bag: the scale tips to 1.0 right where the band starts. The
// computer can't hold 0.95 exactly. On the nearest weight below it the scale still showed a
// clean 1.0, and the sealed bag came out light.
SIM_TEST("a bag the pocket scale reads as the order is exact, on the very last weight before the scale tips")
{
	const float Pocket = SimTest::FCraftData::Number(Tables().Equipment, "Scale_Pocket", "EffectAmount");
	const float Band = Bench().Weigh.PerfectBand;
	EXPECT_NEAR(Pocket, 0.1f, 1e-6, "the pocket scale reads to a tenth of a gram");
	EXPECT_NEAR(Band, 0.05f, 1e-6, "a bag is exact within a twentieth of a gram");

	int ReadRight = 0;
	for (float Target : Bench().Orders)
	{
		// The few thousand weights on either side of both edges of the band: every one the computer can hold.
		for (float Edge : { Target - Band, Target + Band })
		{
			float Grams = Edge;
			for (int Step = 0; Step < 2000; ++Step)
			{
				Grams = std::nextafter(Grams, 0.f);
			}
			for (int Step = 0; Step < 4000; ++Step, Grams = std::nextafter(Grams, 1000.f))
			{
				const bool bReadsRight = std::fabs(CraftSim::ScaleReading(Grams, Pocket) - Target) < 0.5f * Pocket;
				const CraftSim::EBagVerdict Verdict = CraftSim::VerdictFor(Grams, Target, Band);
				ReadRight += bReadsRight ? 1 : 0;
				EXPECT_TRUE(!bReadsRight || Verdict == CraftSim::EBagVerdict::Exact,
					"a " + SimTest::Num(Target) + " g order: the scale reads it right at " + SimTest::Num(Grams) + " g, so the bag is exact");
				// The hair that is let through is far too small to weigh: a bag a thousandth of a gram out is still out.
				EXPECT_TRUE(std::fabs(Grams - Target) <= Band + 0.001f || Verdict != CraftSim::EBagVerdict::Exact, "nothing clearly outside the band is exact");
			}
		}
		EXPECT_TRUE(CraftSim::VerdictFor(Target - Band - 0.001f, Target, Band) == CraftSim::EBagVerdict::Light, "a thousandth under the band is light");
		EXPECT_TRUE(CraftSim::VerdictFor(Target + Band + 0.001f, Target, Band) == CraftSim::EBagVerdict::Heavy, "a thousandth over the band is heavy");
	}
	EXPECT_GT(ReadRight, 0, "weights that read right were tried");

	// The three weights that used to seal light, through a real seal.
	for (float Grams : { 0.949999988f, 6.94999981f, 13.9499998f })
	{
		const float Target = std::round(Grams);
		FBatch Jar;
		Jar.DryGrams = 20.f;
		Jar.Moisture = Plants().RulesRow("VersionOne").DryMoisture;
		CraftSim::FPan Pan;
		Pan.TrueGrams = Grams;
		CraftSim::FBag Bag;
		EXPECT_TRUE(CraftSim::SealBag(Pan, Jar, Plants().RulesRow("VersionOne"), Bench().Weigh, Target, Pocket, 20.f, Bag), "the bag seals");
		EXPECT_NEAR(Bag.ShownGrams, Target, 1e-4, "the label shows the order's weight");
		EXPECT_TRUE(Bag.Verdict == CraftSim::EBagVerdict::Exact, "a bag labelled " + SimTest::Num(Target) + " g for a " + SimTest::Num(Target) + " g order is exact");
	}

	// A broken weight is still never exact.
	EXPECT_TRUE(CraftSim::VerdictFor(INFINITY, 3.5f, Band) != CraftSim::EBagVerdict::Exact, "infinity isn't exact");
	EXPECT_TRUE(CraftSim::VerdictFor(std::nanf(""), 3.5f, Band) != CraftSim::EBagVerdict::Exact, "not-a-number isn't exact");
}

// Random play found this one on made-up tables: a plant too tough to die in the dark still
// ripens, with no buds on it, and it could be cut for a batch that weighed nothing.
SIM_TEST("a ripe plant with no buds can't be cut, and a refused cut writes no batch")
{
	PlantSim::FStrain Tough = Plants().Strain("ShortNotice");
	Tough.Hardiness = 100.f; // nothing hurts it, so the dark doesn't kill it first
	const PlantSim::FRules& Rules = Plants().RulesRow("VersionOne");
	PlantSim::FPlant Plant = PlantSim::NewPlant(Rules);
	for (int Hour = 0; Hour < 2000 && Plant.Stage != PlantSim::EStage::Ripe && Plant.Stage != PlantSim::EStage::Dead; ++Hour)
	{
		if (Plant.Water < 0.35f)
		{
			PlantSim::Water(Plant, Rules, 0.3f);
		}
		PlantSim::AdvanceGameHour(Plant, Tough, Rules, PlantSim::FLight{}); // the lamp is never on
	}
	EXPECT_TRUE(Plant.Stage == PlantSim::EStage::Ripe && Plant.BudGrams == 0.f, "it ripened in the dark with no buds");
	EXPECT_TRUE(!PlantSim::CanHarvest(Plant), "there is nothing to cut");
	PlantSim::FBatch Batch;
	Batch.DryGrams = -7.f;
	EXPECT_TRUE(!PlantSim::Harvest(Plant, Tough, Rules, 0.5f, Batch) && Batch.DryGrams == -7.f, "a refused cut writes no batch");
}
