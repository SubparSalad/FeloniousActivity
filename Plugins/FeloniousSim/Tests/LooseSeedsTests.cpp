// Automated tests for loose and regular seeds on the grower's cut (step R2 of
// docs/proposals/your-own-cross.md): packets that come true to type next to seeds that
// take their chances, and what the seeds of a cross grow into. Plants grow under the
// starter lamp in careful hands on 12 and 12, and are cut, hung and jarred as in play.
// Run them with: bash Tools/test-sim.sh

#include "GeneticsData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <set>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	std::string DataFolder()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		return std::string(Root ? Root : ".") + "/Data";
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(DataFolder() + "/Growing");
		return Loaded;
	}

	const SimTest::FGeneticsData& Genetics()
	{
		static const SimTest::FGeneticsData Loaded = SimTest::LoadGeneticsData(DataFolder(), Plants());
		return Loaded;
	}

	// The cut's row with its hunger and ripeness, which the live row keeps off until the page has the bottle and the loupe.
	const FRules& Cut()
	{
		static const FRules Rules = SimTest::WithFeedingAndLoupe(Plants().RulesRow("GrowersCut"));
		return Rules;
	}

	const FGeneticsRules& Genes()
	{
		return Genetics().RulesRow("GrowersCut");
	}

	// The starter lamp's light (Lamp_GC75) at its best distance.
	float StarterLight()
	{
		static const float Light = []
		{
			const SimTest::FCsvTable Gear = SimTest::ReadCsv(DataFolder() + "/Growing/DT_Equipment.csv");
			const int Column = SimTest::ColumnIndex(Gear, "LightOutput");
			float Value = 0.f;
			for (const std::vector<std::string>& Row : Gear.Rows)
			{
				if (Row[0] == "Lamp_GC75" && Column >= 0)
				{
					SimTest::ParseNumber(Row[static_cast<std::size_t>(Column)], Value);
				}
			}
			return Value;
		}();
		return Light;
	}

	FPlantGenes SeedOf(const char* SeedRow, int Number)
	{
		return SeedFromStrain(Genetics().Line(SeedRow), Genes(), SeedIdFor(31, Number));
	}

	using FSeedMaker = std::function<FPlantGenes(int)>;

	// The first seed of the sex asked for, in a row of seeds that starts at From.
	FPlantGenes FirstOf(bool bMale, const FSeedMaker& Make, int From = 0)
	{
		for (int Number = From; Number < From + 200; ++Number)
		{
			const FPlantGenes Seed = Make(Number);
			if (IsMale(Seed) == bMale)
			{
				return Seed;
			}
		}
		EXPECT_TRUE(false, bMale ? "200 seeds and not one male" : "200 seeds and not one female");
		return Make(From);
	}

	struct FGrown
	{
		FPlant Plant;
		int Hours = 0;
		int ShowsAt = -1; // the hour its first flowers show what it is
		int OpensAt = -1; // the hour a male's pollen is out
		bool bRipe = false;
	};

	// Planted at 7 in the morning, lamp from 8 to 8 unless it never goes off, watered and fed like
	// a careful player does. A female grows to her peak, a male until he opens.
	FGrown Grow(const FPlantGenes& Seed, bool bAlwaysLit = false)
	{
		FGrown Out;
		FPlantGenes Own = Seed;
		FPlant& Plant = Out.Plant;
		Plant = NewPlant(Cut());
		RollRipening(Plant, Cut(), 0.5f);
		const FStrain Strain = Express(Own, Genes());
		for (int Hour = 0; Hour < 16 * HoursPerDay && Plant.Stage != EStage::Dead && !Out.bRipe && Out.OpensAt < 0; ++Hour)
		{
			const int Clock = (7 + Hour) % HoursPerDay;
			if (Clock >= 7 && Clock <= 22)
			{
				if (Plant.Water < 0.35f || (Clock == 22 && Plant.Water < 0.6f))
				{
					Water(Plant, Cut(), Cut().WaterComfortMax - Plant.Water);
				}
				if (Plant.Feed < 0.4f)
				{
					Feed(Plant, 0.1f);
				}
			}
			const bool bLit = bAlwaysLit || (Clock >= 8 && Clock < 20);
			AdvancePlantHour(Plant, Own, Genes(), Cut(), FLight{ bLit ? StarterLight() : 0.f, 0.f });
			Out.Hours = Hour + 1;
			if (Out.ShowsAt < 0 && Plant.Stage == EStage::Flowering)
			{
				Out.ShowsAt = Hour + 1;
			}
			if (ShedsPollen(Own, Plant, Genes()))
			{
				Out.OpensAt = Hour + 1;
			}
			Out.bRipe = Ripeness(Plant, Strain, Cut()) >= 1.f;
		}
		return Out;
	}

	struct FMany
	{
		std::vector<double> Values;
		void Add(float Value) { Values.push_back(static_cast<double>(Value)); }
		double Mean() const
		{
			double Sum = 0.0;
			for (const double Value : Values)
			{
				Sum += Value;
			}
			return Values.empty() ? 0.0 : Sum / static_cast<double>(Values.size());
		}
		double Spread() const // one standard deviation
		{
			double Sum = 0.0;
			for (const double Value : Values)
			{
				Sum += (Value - Mean()) * (Value - Mean());
			}
			return Values.empty() ? 0.0 : std::sqrt(Sum / static_cast<double>(Values.size()));
		}
	};

	// What the females of a lot of seeds come to: cut at the peak, hung until a stem snaps, a day in the jar.
	struct FLot
	{
		int Seeds = 0;
		int Males = 0;
		FMany Grams;
		FMany Percent;
		FMany Score;
	};

	FLot GrowLot(int Seeds, const FSeedMaker& Make)
	{
		FLot Lot;
		for (int Number = 0; Number < Seeds; ++Number)
		{
			const FPlantGenes Seed = Make(Number);
			++Lot.Seeds;
			if (IsMale(Seed))
			{
				++Lot.Males;
				continue;
			}
			const FGrown Grown = Grow(Seed);
			FBatch Buds;
			const bool bCut = Grown.bRipe && Harvest(Grown.Plant, Express(Seed, Genes()), Cut(), 1.f, Buds);
			EXPECT_TRUE(bCut, "seed " + std::to_string(Number) + " ripens and is cut");
			if (!bCut)
			{
				continue;
			}
			while (StemSign(Buds, Cut()) == EStemSign::Bends)
			{
				AdvanceBatchGameHour(Buds, Cut(), 1.f);
			}
			MoveToJar(Buds, Cut());
			for (int Hour = 0; Hour < HoursPerDay; ++Hour)
			{
				AdvanceBatchGameHour(Buds, Cut(), 1.f);
			}
			const FQuality Quality = GradeBatch(Buds, Cut());
			Lot.Grams.Add(WeightGrams(Buds)); // as it is sold: a cured bud is about an eighth water
			Lot.Percent.Add(Quality.PotencyPercent);
			Lot.Score.Add(Quality.Overall);
		}
		return Lot;
	}

	void ExpectLot(const std::string& What, const FLot& Lot, double Grams, double Percent, double Score)
	{
		std::printf("  %-28s %4d seeds, %2d%% male: %.1f +- %.1f g, %.1f%%, score %.1f\n", What.c_str(), Lot.Seeds, 100 * Lot.Males / Lot.Seeds,
			Lot.Grams.Mean(), Lot.Grams.Spread(), Lot.Percent.Mean(), Lot.Score.Mean());
		EXPECT_NEAR(Lot.Grams.Mean(), Grams, Grams * 0.02, What + ": grams");
		EXPECT_NEAR(Lot.Percent.Mean(), Percent, Percent * 0.02, What + ": strength");
		EXPECT_NEAR(Lot.Score.Mean(), Score, Score * 0.02, What + ": score");
	}

	constexpr int Families = 200;

	// A first cross: a bought Maui Wowie seeded by one regular Afghan Kush male, another one for each family.
	FPlantGenes FirstCross(int Family, int Number)
	{
		const FPlantGenes Father = FirstOf(true, [](int Seed) { return SeedOf("QuietNeighborRegular", Seed); }, 1000 + Family * 200);
		return SeedFromCross(SeedOf("RentParty", 1), Father.Genome, false, Genes(), SeedIdFor(static_cast<std::uint64_t>(5000 + Family), Number));
	}

	FPlantGenes Son(int Family)
	{
		return FirstOf(true, [Family](int Seed) { return FirstCross(Family, Seed); }, 1000);
	}
}

SIM_TEST("loose seeds: half of bag seed and regular seed is male, and no packet ever holds one")
{
	for (const char* Row : { "Bagseed", "QuietNeighborRegular", "ShortNotice", "RentParty", "QuietNeighbor" })
	{
		int Males = 0;
		for (int Number = 0; Number < 2000; ++Number)
		{
			Males += IsMale(SeedOf(Row, Number)) ? 1 : 0;
		}
		const double Share = 100.0 * Males / 2000.0;
		if (Genetics().Line(Row).bMixed)
		{
			EXPECT_TRUE(Share >= 47.0 && Share <= 53.0, std::string(Row) + ": " + SimTest::Num(Share) + "% male");
		}
		else
		{
			EXPECT_TRUE(Males == 0, std::string(Row) + ": a packet's seeds are all female");
		}
	}
}

SIM_TEST("loose seeds: no two are quite alike, and every seed from a packet is the same plant")
{
	// Everything a grower could tell two plants apart by.
	using FKind = std::array<float, 6>;
	const auto KindOf = [](const char* Row, int Number)
	{
		const FStrain Own = Express(SeedOf(Row, Number), Genes());
		return FKind{ Own.MaxDryYieldGrams, Own.PotencyPercent, Own.AromaPotential, Own.HeightAtFullFrameCm, Own.FloweringDays, Own.FrameGrowthPerDay };
	};
	const auto Kinds = [&KindOf](const char* Row)
	{
		std::set<FKind> Found;
		for (int Number = 0; Number < 200; ++Number)
		{
			Found.insert(KindOf(Row, Number));
		}
		return static_cast<int>(Found.size());
	};
	for (const char* Row : { "Bagseed", "QuietNeighborRegular" })
	{
		const int Found = Kinds(Row);
		EXPECT_TRUE(Found == 200, std::string(Row) + ": " + std::to_string(Found) + " kinds among 200 seeds");
	}
	EXPECT_TRUE(Kinds("RentParty") == 1, "a packet holds one kind");
	EXPECT_TRUE(Genetics().Line("QuietNeighborRegular").LineId == Genetics().Line("QuietNeighbor").LineId, "regular and feminized Afghan Kush are one strain");
	EXPECT_TRUE(KindOf("Bagseed", 7) == KindOf("Bagseed", 7), "seed 7 is always the same plant");
}

SIM_TEST("loose seeds: nobody knows what bag seed will smell of, and a packet smells as it says")
{
	const auto Scents = [](const FSeedMaker& Make)
	{
		std::set<EScent> Found;
		for (int Number = 0; Number < 200; ++Number)
		{
			Found.insert(Make(Number).Scent);
		}
		return static_cast<int>(Found.size());
	};
	EXPECT_GE(Scents([](int Number) { return SeedOf("Bagseed", Number); }), 2, "bag seed holds surprises");
	EXPECT_TRUE(Scents([](int Number) { return SeedOf("RentParty", Number); }) == 1, "every seed of a packet smells the same");
}

SIM_TEST("loose seeds: the cut's plants differ as much as the full demo's, except in height, which has to fit under the starter lamp")
{
	const FGeneticsRules& Demo = Genetics().RulesRow("Demo");
	for (const auto Spread : { &FGeneticsRules::FloweringDaysSpread, &FGeneticsRules::FrameGrowthPerDaySpread, &FGeneticsRules::MaxDryYieldGramsSpread,
		&FGeneticsRules::PotencyPercentSpread, &FGeneticsRules::AromaPotentialSpread, &FGeneticsRules::HardinessSpread, &FGeneticsRules::InbreedingVigorLoss })
	{
		EXPECT_TRUE(Genes().*Spread == Demo.*Spread && Genes().*Spread > 0.f, "the cut and the demo go by the same number, " + SimTest::Num(static_cast<double>(Demo.*Spread)));
	}
	EXPECT_LT(Genes().HeightAtFullFrameCmSpread, Demo.HeightAtFullFrameCmSpread, "height differs less");
}

SIM_TEST("loose seeds: seeds ripen by the mother's own days, not her strain's")
{
	// A quick and a slow bag seed female, both seeded a third of the way through flowering.
	FPlantGenes Quick = SeedOf("Bagseed", 0);
	FPlantGenes Slow = Quick;
	for (int Number = 1; Number < 200; ++Number)
	{
		const FPlantGenes Seed = FirstOf(false, [](int Each) { return SeedOf("Bagseed", Each); }, Number);
		const float Days = Express(Seed, Genes()).FloweringDays;
		Quick = Days < Express(Quick, Genes()).FloweringDays || IsMale(Quick) ? Seed : Quick;
		Slow = Days > Express(Slow, Genes()).FloweringDays || IsMale(Slow) ? Seed : Slow;
	}
	const auto RipeAt = [](FPlantGenes Mother)
	{
		Mother.bSeeded = true;
		Mother.PollinatedAtProgress = 0.3f;
		FPlant Plant = NewPlant(Cut());
		Plant.Stage = EStage::Flowering;
		Plant.FlowerProgress = 0.3f + Genes().SeedRipeDays / Express(Mother, Genes()).FloweringDays;
		return static_cast<double>(SeedRipeness(Mother, Plant, Genes()));
	};
	EXPECT_GT(Express(Slow, Genes()).FloweringDays, Express(Quick, Genes()).FloweringDays * 1.1f, "one takes a good deal longer than the other");
	EXPECT_NEAR(RipeAt(Quick), 1.0, 0.001, "28 of the quick one's days");
	EXPECT_NEAR(RipeAt(Slow), 1.0, 0.001, "and 28 of the slow one's, a smaller share of her flowering");
}

SIM_TEST("loose seeds: a male opens a whole day or more after he shows, so one look every morning is always in time")
{
	for (const char* Row : { "QuietNeighborRegular", "Bagseed" })
	{
		int Males = 0;
		int Shortest = 1000;
		int Longest = 0;
		for (int Number = 0; Number < 2000; ++Number)
		{
			const FPlantGenes Seed = SeedOf(Row, Number);
			if (!IsMale(Seed))
			{
				continue;
			}
			++Males;
			const FGrown Grown = Grow(Seed);
			EXPECT_TRUE(Grown.ShowsAt > 0 && Grown.OpensAt > Grown.ShowsAt, std::string(Row) + ": he shows, then he opens");
			Shortest = std::min(Shortest, Grown.OpensAt - Grown.ShowsAt);
			Longest = std::max(Longest, Grown.OpensAt - Grown.ShowsAt);
		}
		std::printf("  %s: %d males open %d to %d hours after they show\n", Row, Males, Shortest, Longest);
		EXPECT_GE(Shortest, HoursPerDay, std::string(Row) + ": the quickest of them");
		EXPECT_LE(Longest, 2 * HoursPerDay, std::string(Row) + ": and the slowest");
	}
}

SIM_TEST("loose seeds: what each kind of seed is worth is what the plan says, within 2%")
{
	ExpectLot("a bought Maui Wowie", GrowLot(3, [](int Number) { return SeedOf("RentParty", Number); }), 34.5, 15.9, 72.4);
	ExpectLot("regular Afghan Kush", GrowLot(600, [](int Number) { return SeedOf("QuietNeighborRegular", Number); }), 26.8, 13.6, 64.8);
	ExpectLot("bag seed", GrowLot(1200, [](int Number) { return SeedOf("Bagseed", Number); }), 16.3, 10.5, 57.7);
	const FLot First = GrowLot(600, [](int Number) { return FirstCross(Number % Families, Number); });
	ExpectLot("first cross", First, 32.2, 14.9, 70.5);
	const FLot Second = GrowLot(1200, [](int Number)
	{
		const int Family = Number % Families;
		const FPlantGenes Daughter = FirstOf(false, [Family](int Seed) { return FirstCross(Family, Seed); }, 1000);
		return SeedFromCross(Daughter, Son(Family).Genome, false, Genes(), SeedIdFor(static_cast<std::uint64_t>(6000 + Family), Number));
	});
	ExpectLot("its own seeds, the F2", Second, 31.4, 14.9, 68.2);
	const FLot Back = GrowLot(1200, [](int Number)
	{
		const int Family = Number % Families;
		return SeedFromCross(SeedOf("RentParty", 1), Son(Family).Genome, false, Genes(), SeedIdFor(static_cast<std::uint64_t>(7000 + Family), Number));
	});
	ExpectLot("a son on a new Maui Wowie", Back, 33.4, 15.4, 71.7);
	EXPECT_GT(Second.Grams.Spread(), First.Grams.Spread() * 1.7, "the F2 is about twice as mixed as the first cross");
}

namespace
{
	bool FlowersByAge(const FPlantGenes& Seed)
	{
		return Express(Seed, Genes()).FloweringType == EFloweringType::Autoflower;
	}

	// Grams for each day a plant stands in its pot, with the lamp set the way it likes best.
	double GramsAPotDay(const FPlantGenes& Seed)
	{
		const FGrown Grown = Grow(Seed, FlowersByAge(Seed));
		return Grown.bRipe ? static_cast<double>(Grown.Plant.BudGrams) * HoursPerDay / Grown.Hours : 0.0;
	}

	// A line bred on and on: ten seeds a generation, twenty when they hold no pair to go on with. The
	// grower keeps the female that gives the most for her time, and the father is whichever brother
	// flowers fastest, because nobody can weigh a male. Returns the best female of every generation.
	std::vector<double> BreedOn(const char* Mother, bool bKeepAutoflowers, int Generations, int Runs)
	{
		std::vector<double> Best(static_cast<std::size_t>(Generations) + 1, 0.0);
		for (int Run = 0; Run < Runs; ++Run)
		{
			FPlantGenes Mum = SeedOf(Mother, 1);
			FPlantGenes Dad = FirstOf(true, [](int Seed) { return SeedOf("QuietNeighborRegular", Seed); }, 90000 + Run * 200);
			for (int Generation = 1; Generation <= Generations; ++Generation)
			{
				const std::uint64_t Lot = static_cast<std::uint64_t>(20000 + Run * 100 + Generation);
				const bool bOnlyAutoflowers = bKeepAutoflowers && Generation >= 2;
				double Top = -1.0;
				float Fastest = 1000.f;
				FPlantGenes NextMum;
				FPlantGenes NextDad;
				for (int Number = 0; Number < 200 && (Number % 10 != 0 || Number == 0 || Top < 0.0 || Fastest >= 1000.f); ++Number)
				{
					const FPlantGenes Seed = SeedFromCross(Mum, Dad.Genome, false, Genes(), SeedIdFor(Lot, Number));
					if (bOnlyAutoflowers && !FlowersByAge(Seed))
					{
						continue;
					}
					if (IsMale(Seed))
					{
						const float Days = Express(Seed, Genes()).FloweringDays;
						NextDad = Days < Fastest ? Seed : NextDad;
						Fastest = std::min(Fastest, Days);
						continue;
					}
					const double Rate = GramsAPotDay(Seed);
					NextMum = Rate > Top ? Seed : NextMum;
					Top = std::max(Top, Rate);
				}
				EXPECT_TRUE(Top > 0.0 && Fastest < 1000.f, "generation " + std::to_string(Generation) + " has a pair to go on with");
				Best[static_cast<std::size_t>(Generation)] += Top / Runs;
				Mum = NextMum;
				Dad = NextDad;
			}
		}
		return Best;
	}
}

SIM_TEST("breeding on: a line of autoflowers bred at home stays small, and gives less for each day in the pot than the big packet")
{
	const double Packet = GramsAPotDay(SeedOf("ShortNotice", 1));
	const double Big = GramsAPotDay(SeedOf("RentParty", 1));
	const std::vector<double> Line = BreedOn("ShortNotice", true, 8, 20);
	std::printf("  grams a pot-day: Northern Lights Auto %.1f, Maui Wowie %.1f; the home line's best %.1f, %.1f, %.1f and %.1f in generations 2, 4, 6 and 8\n",
		Packet, Big, Line[2], Line[4], Line[6], Line[8]);
	EXPECT_GT(Line[8], Packet * 1.05, "eight generations of care beat the packet they came from");
	for (std::size_t Generation = 2; Generation < Line.size(); ++Generation)
	{
		EXPECT_LT(Line[Generation], Big, "generation " + std::to_string(Generation) + " against a bought Maui Wowie, which needs its nights dark");
	}
}

SIM_TEST("breeding on: a line on the timer gets better by a little each time, and by less and less")
{
	const double Big = GramsAPotDay(SeedOf("RentParty", 1));
	const std::vector<double> Line = BreedOn("RentParty", false, 12, 20);
	std::printf("  grams a pot-day: Maui Wowie %.1f; the home line's best %.1f, %.1f, %.1f and %.1f in generations 1, 4, 8 and 12\n", Big, Line[1], Line[4], Line[8], Line[12]);
	EXPECT_GT(Line[4], Line[1], "it does get better");
	EXPECT_LT(Line[8] - Line[4], Line[4] - Line[1], "the next four gain less than the first");
	EXPECT_LT(Line[12] - Line[8], Line[8] - Line[4], "and the four after that less again");
	EXPECT_LT(Line[12], Big * 1.4, "twelve generations, seven weeks in the game, are worth no more than this");
}

SIM_TEST("loose seeds: a male makes no buds, a female does")
{
	for (const bool bMale : { true, false })
	{
		const FPlantGenes Seed = FirstOf(bMale, [](int Number) { return SeedOf("QuietNeighborRegular", Number); });
		const FGrown Grown = Grow(Seed);
		EXPECT_TRUE(Grown.ShowsAt > 0, "it flowers");
		EXPECT_TRUE((Grown.Plant.BudGrams > 0.f) != bMale, bMale ? "no buds on him" : "buds on her");
	}
}
