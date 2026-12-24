// Two jobs of docs/proposals/perfect-weed-simulator.md, "Hunger that comes" and "Ripeness worth
// reading", checked on the GrowersCut row of DT_PlantRules (with the values of WithFeedingAndLoupe, which the
// live row keeps off until the page can feed) and the cut's prices: a Short Notice
// under the starter lamp, its seed in at 7 a.m. on day 1, watered and fed only from 7 a.m. to 10 p.m.
// The bounds leave room for small table tuning; a target that stops being true fails.

#include "TestFramework.h"
#include "EconomyData.h" // and PlantData.h
#include "SaveCoverageLists.h"
#include "SaveTestStorage.h"

#include "Economy/EconomyModel.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstdlib>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	struct FRoom
	{
		FStrain Strain;
		FRules Rules;
		FLamp Lamp;
		std::vector<std::string> Problems;
	};

	// Short Notice, the cut's rules and the starter lamp, as the tables have them.
	const FRoom& Room()
	{
		static const FRoom Loaded = []
		{
			const SimTest::FPlantData Plants = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
			FRoom Out;
			Out.Strain = Plants.Strain("ShortNotice");
			Out.Rules = SimTest::WithFeedingAndLoupe(Plants.RulesRow("GrowersCut"));
			Out.Problems = Plants.Problems;
			const SimTest::FCsvTable Gear = SimTest::ReadCsv(RepoRoot() + "/Data/Growing/DT_Equipment.csv");
			for (const std::vector<std::string>& Row : Gear.Rows)
			{
				if (Row[0] == "Lamp_GC75")
				{
					const auto Read = [&](const char* Column, float& Value)
					{
						const int Index = SimTest::ColumnIndex(Gear, Column);
						if (Index < 0 || !SimTest::ParseNumber(Row[static_cast<size_t>(Index)], Value))
						{
							Out.Problems.push_back(std::string("DT_Equipment.csv row Lamp_GC75: no number in ") + Column);
						}
					};
					Read("LightOutput", Out.Lamp.LightOutput);
					Read("BestDistanceCm", Out.Lamp.BestDistanceCm);
					Read("BurnDistanceCm", Out.Lamp.BurnDistanceCm);
				}
			}
			if (Plants.Strains.count("ShortNotice") == 0 || Plants.Rules.count("GrowersCut") == 0 || !(Out.Lamp.LightOutput > 0.f))
			{
				Out.Problems.push_back("a row these tests use is missing: ShortNotice, GrowersCut or Lamp_GC75");
			}
			return Out;
		}();
		return Loaded;
	}

	const SimTest::FEconomyData& Prices()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "GrowersCut");
		return Loaded;
	}

	void ExpectTablesLoaded()
	{
		for (const std::string& Problem : Room().Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		for (const std::string& Problem : Prices().Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
	}

	// ---- The clock: hour 0 is 7 a.m. on day 1 ----

	constexpr int PlantedAt = 7;
	constexpr int WakesAt = 7;
	constexpr int BedAt = 22; // the last hour of the day anything is done

	// How many in-game hours after planting the clock first shows this day and hour.
	constexpr int HoursAt(int Day, int Clock)
	{
		return (Day - 1) * HoursPerDay + Clock - PlantedAt;
	}

	int ClockAfter(int Hours)
	{
		return (PlantedAt + Hours) % HoursPerDay;
	}

	// ---- The player ----

	enum class EFood
	{
		Never,
		OneCapfulWhenPale,   // one capful, the first waking hour the lower leaves look pale
		ACapfulWithEveryCan, // "to be safe", from the first can on
		AlwaysEnough         // never short and never too much: what the plant can do when fed
	};

	// Two ways to water, both when the pot is nearly dry, and before bed if it wouldn't last the night.
	enum class EPour
	{
		MostOfAPot, // 0.8 of a pot, as the week playthrough's careful player pours: some drains out and takes food with it
		ToTheRim    // stops before the soil is soaked, so nothing drains
	};

	struct FGrow
	{
		FPlant Plant;
		int Hours = 0;    // in-game hours since planting
		int PaleAt = -1;  // the first hour the lower leaves look pale
		int RipeAt = -1;  // the first hour the resin heads are all cloudy, the peak
		int BrownAt = -1; // the first hour every hair is brown
		int Capfuls = 0;
		bool bPaleAfterFood = false;
		float MostTipBurn = 0.f;
		float LeastHealth = 1.f;
	};

	FGrow PlantSeed(float Roll)
	{
		FGrow Grow;
		Grow.Plant = NewPlant(Room().Rules);
		RollRipening(Grow.Plant, Room().Rules, Roll);
		return Grow;
	}

	// The player does what there is to do, then an in-game hour passes. The lamp is always on (an
	// autoflower needs no dark) and is kept at its best distance above the plant.
	void PassHour(FGrow& Grow, EFood Food, EPour Pour)
	{
		const FRoom& R = Room();
		const int Clock = ClockAfter(Grow.Hours);
		if (Clock >= WakesAt && Clock <= BedAt)
		{
			const auto Capful = [&]
			{
				FeedCapfuls(Grow.Plant, R.Rules, 1.f);
				++Grow.Capfuls;
			};
			if (Food == EFood::OneCapfulWhenPale && Grow.Capfuls == 0 && LookOf(Grow.Plant, R.Strain, R.Rules).Yellowing > 0.f)
			{
				Capful();
			}
			if (Food == EFood::AlwaysEnough && Grow.Plant.Feed < 0.5f * (R.Rules.FeedComfortMin + R.Rules.FeedComfortMax))
			{
				Feed(Grow.Plant, 0.25f * (R.Rules.FeedComfortMax - R.Rules.FeedComfortMin));
			}
			if (Grow.Plant.Water < 0.35f || (Clock == BedAt && Grow.Plant.Water < 0.6f))
			{
				Water(Grow.Plant, R.Rules, Pour == EPour::MostOfAPot ? 0.8f : R.Rules.WaterComfortMax - Grow.Plant.Water);
				if (Food == EFood::ACapfulWithEveryCan)
				{
					Capful();
				}
			}
		}

		AdvanceGameHour(Grow.Plant, R.Strain, R.Rules, LightAtCanopy(R.Lamp, true, R.Lamp.BestDistanceCm));
		++Grow.Hours;

		const FLook Look = LookOf(Grow.Plant, R.Strain, R.Rules);
		if (Look.Yellowing > 0.f)
		{
			Grow.PaleAt = Grow.PaleAt < 0 ? Grow.Hours : Grow.PaleAt;
			Grow.bPaleAfterFood = Grow.bPaleAfterFood || Grow.Capfuls > 0;
		}
		if (Grow.RipeAt < 0 && Ripeness(Grow.Plant, R.Strain, R.Rules) >= 1.f)
		{
			Grow.RipeAt = Grow.Hours;
		}
		if (Grow.BrownAt < 0 && Look.BrownHairShare >= 1.f)
		{
			Grow.BrownAt = Grow.Hours;
		}
		Grow.MostTipBurn = Look.TipBurn > Grow.MostTipBurn ? Look.TipBurn : Grow.MostTipBurn;
		Grow.LeastHealth = Grow.Plant.Health < Grow.LeastHealth ? Grow.Plant.Health : Grow.LeastHealth;
	}

	FGrow GrowFor(float Roll, int Hours, EFood Food, EPour Pour)
	{
		FGrow Grow = PlantSeed(Roll);
		while (Grow.Hours < Hours)
		{
			PassHour(Grow, Food, Pour);
		}
		return Grow;
	}

	// Grows until the seed's own peak, or gives up after ten days.
	FGrow GrowToPeak(float Roll, EFood Food, EPour Pour)
	{
		FGrow Grow = PlantSeed(Roll);
		while (Grow.RipeAt < 0 && Grow.Hours < 10 * HoursPerDay)
		{
			PassHour(Grow, Food, Pour);
		}
		return Grow;
	}

	// ---- The cut ----

	struct FCut
	{
		float Grams = 0.f; // on the scale; 0 when there is nothing to cut, as for a dead plant
		float Worth = 0.f; // grams times what the cut's prices make of its score
		FBatch Batch;
	};

	FCut CutNow(const FPlant& Plant)
	{
		const FRoom& R = Room();
		FCut Cut;
		if (!Harvest(Plant, R.Strain, R.Rules, R.Rules.DefaultTrimQuality, Cut.Batch))
		{
			return Cut;
		}
		const FQuality Quality = GradeBatch(Cut.Batch, R.Rules);
		EconomySim::FBag Bag;
		Bag.Grams = WeightGrams(Cut.Batch);
		Bag.Grade = Quality.Grade;
		Bag.Safety = Quality.Safety;
		Bag.Score = Quality.Overall;
		Cut.Grams = Bag.Grams;
		Cut.Worth = Bag.Grams * EconomySim::QualityPriceScale(Prices().Setup, Bag);
		return Cut;
	}

	std::string Seed(float Roll, EPour Pour)
	{
		return "seed roll " + SimTest::Num(Roll) + (Pour == EPour::MostOfAPot ? ", pouring most of a pot" : ", pouring to the rim");
	}
}

// ---------------------------------------------------------------------------
// Hunger that comes
// ---------------------------------------------------------------------------

SIM_TEST("on the grower's cut, a Short Notice never fed pales about a day before it is ripe and comes out about a fifth lighter")
{
	ExpectTablesLoaded();
	for (const EPour Pour : { EPour::MostOfAPot, EPour::ToTheRim })
	{
		float LostOnAverage = 0.f; // over an early, a middle and a late seed
		for (const float Roll : { 0.f, 0.5f, 1.f })
		{
			const std::string Which = Seed(Roll, Pour);
			const FGrow Hungry = GrowToPeak(Roll, EFood::Never, Pour);
			const FGrow Fed = GrowToPeak(Roll, EFood::OneCapfulWhenPale, Pour);
			EXPECT_TRUE(Hungry.RipeAt > 0 && Hungry.PaleAt > 0, "it ripens, and its lower leaves pale on the way: " + Which);
			// About a day for a middle seed. The earliest gives half a day's warning, the latest nearly two.
			EXPECT_GE(Hungry.RipeAt - Hungry.PaleAt, 10, "hours from the first pale leaves to ripe, " + Which);
			EXPECT_LE(Hungry.RipeAt - Hungry.PaleAt, 44, "hours from the first pale leaves to ripe, " + Which);
			EXPECT_GE(LookOf(Hungry.Plant, Room().Strain, Room().Rules).Yellowing, 0.25f, "by the peak the paleness is plain, " + Which);
			// The latest seed goes hungry long enough to lose a little health.
			EXPECT_TRUE(Hungry.LeastHealth >= 0.97f && Hungry.MostTipBurn == 0.f, "it is hunger, not damage: " + Which);

			const float Lost = 1.f - CutNow(Hungry.Plant).Grams / CutNow(Fed.Plant).Grams;
			EXPECT_GE(Lost, 0.02f, "it is lighter for being hungry, " + Which);
			LostOnAverage += Lost / 3.f;
		}
		// About a fifth is what the usual pour gives. A pour to the rim washes no food out, so less is lost.
		const std::string Habit = Pour == EPour::MostOfAPot ? ", pouring most of a pot" : ", pouring to the rim";
		EXPECT_GE(LostOnAverage, Pour == EPour::MostOfAPot ? 0.14f : 0.07f, "average share of the weight lost to hunger" + Habit);
		EXPECT_LE(LostOnAverage, 0.25f, "average share of the weight lost to hunger" + Habit);
	}
}

SIM_TEST("on the grower's cut, one capful when the leaves pale puts a hungry Short Notice right")
{
	ExpectTablesLoaded();
	for (const EPour Pour : { EPour::MostOfAPot, EPour::ToTheRim })
	{
		for (const float Roll : { 0.f, 0.5f, 1.f })
		{
			const std::string Which = Seed(Roll, Pour);
			FGrow Fed = GrowToPeak(Roll, EFood::OneCapfulWhenPale, Pour);
			const FCut AtPeak = CutNow(Fed.Plant);
			const float Best = CutNow(GrowToPeak(Roll, EFood::AlwaysEnough, Pour).Plant).Grams;
			EXPECT_TRUE(Fed.Capfuls == 1, "the leaves paled, and one capful went in: " + Which);
			EXPECT_GE(AtPeak.Grams, 0.97f * Best, "it weighs what an always fed plant does, " + Which);
			EXPECT_TRUE(!Fed.bPaleAfterFood || Roll == 1.f, "only the latest seed pales again before its peak: " + Which);
			// The player who sleeps on it and cuts the next morning sees at most a faint tint.
			while (Fed.Hours < HoursAt(5, 7))
			{
				PassHour(Fed, EFood::OneCapfulWhenPale, Pour);
			}
			EXPECT_LE(LookOf(Fed.Plant, Room().Strain, Room().Rules).Yellowing, 0.25f, "still nearly green at 7 a.m., " + Which);
			EXPECT_TRUE(Fed.MostTipBurn == 0.f && Fed.LeastHealth == 1.f, "and one capful burns nothing: " + Which);
		}
	}
}

SIM_TEST("on the grower's cut, a capful with every can burns the plant")
{
	ExpectTablesLoaded();
	for (const EPour Pour : { EPour::MostOfAPot, EPour::ToTheRim })
	{
		for (const float Roll : { 0.f, 0.5f, 1.f })
		{
			const std::string Which = Seed(Roll, Pour);
			const int Cut = GrowToPeak(Roll, EFood::OneCapfulWhenPale, Pour).Hours;
			const FGrow Greedy = GrowFor(Roll, Cut, EFood::ACapfulWithEveryCan, Pour);
			EXPECT_GE(Greedy.MostTipBurn, 0.05f, "the leaf tips brown, " + Which);
			// A dead plant weighs nothing, which counts too.
			EXPECT_LE(CutNow(Greedy.Plant).Grams, 0.9f * CutNow(GrowFor(Roll, Cut, EFood::OneCapfulWhenPale, Pour).Plant).Grams,
				"and it weighs less than the plant fed once, " + Which);
		}
	}
}

// ---------------------------------------------------------------------------
// Ripeness worth reading
// ---------------------------------------------------------------------------

SIM_TEST("on the grower's cut, cutting once every hair is brown loses about a third of the weight")
{
	ExpectTablesLoaded();
	for (const EPour Pour : { EPour::MostOfAPot, EPour::ToTheRim })
	{
		float LostOnAverage = 0.f;
		float LeastLost = 1.f;
		float MostLost = 0.f;
		constexpr int Seeds = 21;
		for (int N = 0; N < Seeds; ++N)
		{
			const float Roll = static_cast<float>(N) / (Seeds - 1);
			const std::string Which = Seed(Roll, Pour);
			FGrow Grow = PlantSeed(Roll);
			// Cuts the first waking hour the plant shows no white hair.
			FLook Loupe; // what the loupe shows the hour the last hair browns
			while (Grow.Hours < 10 * HoursPerDay && !(Grow.BrownAt >= 0 && ClockAfter(Grow.Hours) >= WakesAt && ClockAfter(Grow.Hours) <= BedAt))
			{
				PassHour(Grow, EFood::OneCapfulWhenPale, Pour);
				if (Grow.BrownAt == Grow.Hours)
				{
					Loupe = LookOf(Grow.Plant, Room().Strain, Room().Rules);
				}
			}
			EXPECT_TRUE(Loupe.BrownHairShare >= 1.f, "the hairs all turn: " + Which);
			EXPECT_TRUE(Loupe.ClearShare > 0.1f && Loupe.AmberShare == 0.f, "while the loupe still shows clear heads: " + Which);

			const float Peak = CutNow(GrowToPeak(Roll, EFood::OneCapfulWhenPale, Pour).Plant).Grams;
			const float Lost = 1.f - CutNow(Grow.Plant).Grams / Peak;
			// The hairs run early or late of the resin, so what trusting them costs is the seed's luck.
			// A seed whose hairs brown in the night may not be seen until its peak, and loses nothing.
			EXPECT_LE(Lost, 0.7f, "share of the weight lost by cutting on the hairs, " + Which);
			LostOnAverage += Lost / Seeds;
			LeastLost = std::min(LeastLost, Lost);
			MostLost = std::max(MostLost, Lost);
		}
		const std::string Habit = Pour == EPour::MostOfAPot ? ", pouring most of a pot" : ", pouring to the rim";
		EXPECT_GE(LostOnAverage, 0.26f, "about a third is lost on average" + Habit);
		EXPECT_LE(LostOnAverage, 0.4f, "about a third is lost on average" + Habit);
		EXPECT_GE(MostLost - LeastLost, 0.25f, "one seed's hairs say little about another's" + Habit);
	}
}

SIM_TEST("on the grower's cut, neither cutting tonight nor in the morning wins every grow")
{
	ExpectTablesLoaded();
	const int Tonight = HoursAt(4, 22);
	const int Morning = HoursAt(5, 7);
	const int MiddleRipe = GrowToPeak(0.5f, EFood::OneCapfulWhenPale, EPour::MostOfAPot).RipeAt;
	EXPECT_NEAR(MiddleRipe, Tonight, 3, "the middle seed peaks around 10 p.m. on day 4, so that night is the one to choose on");

	constexpr int Seeds = 21;
	for (const EPour Pour : { EPour::MostOfAPot, EPour::ToTheRim })
	{
		int TonightWins = 0;
		int MorningWins = 0;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			const float Roll = static_cast<float>(Index) / static_cast<float>(Seeds - 1);
			FGrow Grow = GrowFor(Roll, Tonight, EFood::OneCapfulWhenPale, Pour);
			const float Now = CutNow(Grow.Plant).Worth;
			while (Grow.Hours < Morning)
			{
				PassHour(Grow, EFood::OneCapfulWhenPale, Pour);
			}
			const float Later = CutNow(Grow.Plant).Worth;
			TonightWins += Now > Later ? 1 : 0;
			MorningWins += Later > Now ? 1 : 0;
			EXPECT_TRUE(Index != 0 || Now > Later, "the earliest seed is better cut tonight: " + Seed(Roll, Pour));
			EXPECT_TRUE(Index != Seeds - 1 || Later > Now, "the latest one is worth sleeping on: " + Seed(Roll, Pour));
		}
		const std::string Which = Pour == EPour::MostOfAPot ? " of 21 seeds, pouring most of a pot" : " of 21 seeds, pouring to the rim";
		EXPECT_GE(TonightWins, 2, "tonight is worth more for some" + Which);
		EXPECT_GE(MorningWins, 2, "the morning is worth more for some" + Which);
	}
}

// ---------------------------------------------------------------------------
// Saving
// ---------------------------------------------------------------------------

SIM_TEST("a grower's cut plant saved mid-grow keeps its seed's own hour and grows on the same")
{
	ExpectTablesLoaded();
	const float Roll = 0.9f; // a late seed
	// Day 3 at 10 p.m.: half way through flower, by when its leaves have paled and it has had its capful.
	FGrow Grow = GrowFor(Roll, HoursAt(3, 22), EFood::OneCapfulWhenPale, EPour::MostOfAPot);
	EXPECT_TRUE(Grow.Plant.Stage == EStage::Flowering && Grow.Plant.RipenShift > 0.f, "a late seed, saved in flower");

	SaveSim::FPlantSave Pot;
	Pot.bHasPlant = true;
	Pot.StrainRow = "ShortNotice";
	Pot.RulesRow = "GrowersCut";
	Pot.Plant = Grow.Plant;
	Pot.LampLightOutput = Room().Lamp.LightOutput;
	Pot.LampBestDistanceCm = Room().Lamp.BestDistanceCm;
	Pot.LampBurnDistanceCm = Room().Lamp.BurnDistanceCm;
	Pot.LampHeightAboveSoilCm = HeightCm(Grow.Plant, Room().Strain, Room().Rules) + Room().Lamp.BestDistanceCm;
	Pot.bLampOn = true;

	// Into a save on a disk in memory, closed, opened again and read back.
	SimTest::FMemoryStorage Disk;
	{
		SaveSim::FSaveStore Store(Disk, "Run");
		Store.Load(&SaveSim::CheckVersions);
		EXPECT_TRUE(Store.Put(SaveSim::Section::Plant, "Pot1", SaveSim::WritePlant(Pot)), "the pot was saved");
	}
	const SaveSim::FSections Sections = SimTest::Reopen(Disk);
	const auto Found = Sections.find(SaveSim::FSectionId{ SaveSim::Section::Plant, "Pot1" });
	SaveSim::FPlantSave Back;
	std::string Problem;
	EXPECT_TRUE(Found != Sections.end() && SaveSim::ReadPlant(Found->second, Back, Problem), "the pot loaded back: " + Problem);
	const std::string Differs = SimTest::Difference(Pot, Back);
	EXPECT_TRUE(Differs.empty(), "everything about the pot came back: " + Differs);

	FGrow Loaded = Grow;
	Loaded.Plant = Back.Plant;
	while (Grow.Hours < HoursAt(6, 7))
	{
		PassHour(Grow, EFood::OneCapfulWhenPale, EPour::MostOfAPot);
		PassHour(Loaded, EFood::OneCapfulWhenPale, EPour::MostOfAPot);
	}
	const std::string Apart = SimTest::Difference(CutNow(Grow.Plant).Batch, CutNow(Loaded.Plant).Batch);
	EXPECT_TRUE(Apart.empty() && CutNow(Loaded.Plant).Grams > 0.f, "both harvests are the same: " + Apart);
	EXPECT_TRUE(Loaded.RipeAt == Grow.RipeAt, "and both peaked the same hour");
	EXPECT_GT(Loaded.RipeAt, GrowToPeak(0.5f, EFood::OneCapfulWhenPale, EPour::MostOfAPot).RipeAt, "which is still this late seed's own, after the middle seed's");
}
