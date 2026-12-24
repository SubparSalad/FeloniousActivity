// Automated tests for pollen in one air (ClosetPollen.h). Plants grow with the
// real plant model and the real data tables, hour by hour, the way the game runs
// them: every plant gets its hour, then the pollen spreads.
// Run them with: bash Tools/test-sim.sh

#include "GeneticsData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Growing/ClosetPollen.h"
#include "Growing/PlantModel.h"
#include "Growing/StrainGenetics.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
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

	const FRules& PlantRules()
	{
		EXPECT_TRUE(Plants().Rules.count("Demo") == 1, "plant rules row missing: Demo");
		return Plants().RulesRow("Demo");
	}

	const FGeneticsRules& Rules()
	{
		EXPECT_TRUE(Genetics().Rules.count("Demo") == 1, "genetics row missing: Demo");
		return Genetics().RulesRow("Demo");
	}

	// A seed of a strain, made sure to be the sex that is asked for.
	FPlantGenes SeedOf(const char* Strain, bool bMale, int Number)
	{
		EXPECT_TRUE(Genetics().Lines.count(Strain) == 1, std::string("strain with a seed row missing: ") + Strain);
		FStrainLine Line = Genetics().Line(Strain);
		Line.FemaleChancePercent = bMale ? 0.f : 100.f;
		return SeedFromStrain(Line, Rules(), SeedIdFor(7000, Number));
	}

	// A pot, what grows in it, and which air it stands in.
	struct FTestPot
	{
		int Pot = 0;
		int Air = 0;
		bool bPlanted = true;
		FPlant Plant;
		FPlantGenes Genes;
	};

	FTestPot Sown(int Pot, int Air, bool bMale, const char* Strain = "QuietNeighbor")
	{
		FTestPot Out;
		Out.Pot = Pot;
		Out.Air = Air;
		Out.Plant = NewPlant(PlantRules());
		Out.Genes = SeedOf(Strain, bMale, Pot);
		return Out;
	}

	// A pot whose plant is already this far into flowering (0 to 1), without growing it there.
	FTestPot InFlower(int Pot, int Air, bool bMale, float Progress, const char* Strain = "QuietNeighbor")
	{
		FTestPot Out = Sown(Pot, Air, bMale, Strain);
		Out.Plant.Stage = EStage::Flowering;
		Out.Plant.FlowerProgress = Progress;
		return Out;
	}

	std::vector<FPotInAir> TheAir(std::vector<FTestPot>& Pots)
	{
		std::vector<FPotInAir> Out;
		for (FTestPot& Pot : Pots)
		{
			Out.push_back({ Pot.Pot, Pot.Air, Pot.bPlanted ? &Pot.Plant : nullptr, Pot.bPlanted ? &Pot.Genes : nullptr });
		}
		return Out;
	}

	std::vector<int> Spread(std::vector<FTestPot>& Pots)
	{
		std::vector<int> Mothers;
		for (const FPollinated& Seeded : SpreadPollen(TheAir(Pots), Rules()))
		{
			Mothers.push_back(Seeded.Pot);
		}
		return Mothers;
	}

	// One in-game hour: every plant has its hour, then the pollen spreads. Every pot is
	// watered and fed, under a full lamp on 12 and 12, so photoperiod plants flower.
	std::vector<int> GrowHour(std::vector<FTestPot>& Pots, int Hour)
	{
		const FLamp Lamp{ 1.f, 45.f, 30.f };
		for (FTestPot& Pot : Pots)
		{
			if (!Pot.bPlanted)
			{
				continue;
			}
			if (Pot.Plant.Water < 0.35f)
			{
				Water(Pot.Plant, PlantRules(), 0.8f);
			}
			if (Pot.Plant.Stage != EStage::Seed && Pot.Plant.Feed < 0.35f)
			{
				Feed(Pot.Plant, 0.3f);
			}
			AdvancePlantHour(Pot.Plant, Pot.Genes, Rules(), PlantRules(),
				LightAtCanopy(Lamp, Hour % HoursPerDay < 12, Lamp.BestDistanceCm));
		}
		return Spread(Pots);
	}

	bool AnyShedding(const std::vector<FTestPot>& Pots)
	{
		return std::any_of(Pots.begin(), Pots.end(), [](const FTestPot& Pot)
		{
			return Pot.bPlanted && ShedsPollen(Pot.Genes, Pot.Plant, Rules());
		});
	}

	constexpr int LongestGrow = 2000; // in-game hours, far more than a male needs to open

	// Grows the pots until a male opens, and gives the hour he did it in.
	int OpeningHour(std::vector<FTestPot> Pots)
	{
		for (int Hour = 0; Hour < LongestGrow; ++Hour)
		{
			GrowHour(Pots, Hour);
			if (AnyShedding(Pots))
			{
				return Hour;
			}
		}
		EXPECT_TRUE(false, "a male opens");
		return 0;
	}

	// Pot 1 is a male in air 0. Every other pot is a female, the even numbers in his
	// air and the odd ones next door.
	std::vector<FTestPot> ClosetOf(int Count)
	{
		std::vector<FTestPot> Pots;
		Pots.push_back(Sown(1, 0, true));
		for (int Pot = 2; Pot <= Count; ++Pot)
		{
			Pots.push_back(Sown(Pot, Pot % 2 == 0 ? 0 : 1, false));
		}
		return Pots;
	}

	std::vector<int> FemalesInHisAir(int Count)
	{
		std::vector<int> Out;
		for (int Pot = 2; Pot <= Count; Pot += 2)
		{
			Out.push_back(Pot);
		}
		return Out;
	}

	// Which plant a genome came from, told apart by a number no rule reads.
	void Mark(FTestPot& Pot, float Mark)
	{
		Pot.Genes.Genome.FounderStability = Mark;
	}

	// Spreads pollen with the list in every possible order, and checks that the
	// mother in pot MotherPot gets the genes marked Expected each time.
	void ExpectFatherInEveryOrder(const std::vector<FTestPot>& Pots, int MotherPot, float Expected, const std::string& What)
	{
		std::vector<size_t> Order(Pots.size());
		for (size_t Index = 0; Index < Order.size(); ++Index)
		{
			Order[Index] = Index;
		}
		int Wrong = 0;
		do
		{
			std::vector<FTestPot> Shuffled;
			for (size_t Index : Order)
			{
				Shuffled.push_back(Pots[Index]);
			}
			Spread(Shuffled);
			for (const FTestPot& Pot : Shuffled)
			{
				if (Pot.Pot == MotherPot && !(Pot.Genes.bSeeded && Pot.Genes.Father.FounderStability == Expected))
				{
					++Wrong;
				}
			}
		} while (std::next_permutation(Order.begin(), Order.end()));
		EXPECT_TRUE(Wrong == 0, What + ": wrong in " + SimTest::Num(Wrong) + " orders");
	}
}

SIM_TEST("one air: a male seeds every female in his air the hour he opens, none before and none next door")
{
	for (const int Count : { 2, 4, 40 })
	{
		const std::string What = SimTest::Num(Count) + " pots";
		std::vector<FTestPot> Pots = ClosetOf(Count);
		bool bOpened = false;
		for (int Hour = 0; Hour < LongestGrow && !bOpened; ++Hour)
		{
			const std::vector<int> Seeded = GrowHour(Pots, Hour);
			bOpened = AnyShedding(Pots);
			if (!bOpened)
			{
				EXPECT_TRUE(Seeded.empty(), What + ": nobody is seeded before he opens");
			}
			else
			{
				EXPECT_TRUE(Seeded == FemalesInHisAir(Count), What + ": all of his air is seeded the hour he opens");
			}
		}
		EXPECT_TRUE(bOpened, What + ": he opens");
		for (const FTestPot& Pot : Pots)
		{
			const bool bHisDaughter = Pot.Pot != 1 && Pot.Air == 0;
			EXPECT_TRUE(Pot.Genes.bSeeded == bHisDaughter, What + ": seeded or not, pot " + SimTest::Num(Pot.Pot));
		}
		EXPECT_TRUE(GrowHour(Pots, 0).empty(), What + ": nobody is seeded twice");
	}
}

SIM_TEST("one air: a male pulled an hour before he opens seeds nobody")
{
	const int Opens = OpeningHour(ClosetOf(4));
	std::vector<FTestPot> Pots = ClosetOf(4);
	for (int Hour = 0; Hour < Opens + 24 * 10; ++Hour)
	{
		if (Hour == Opens)
		{
			Pots[0].bPlanted = false; // pulled: the pot is empty from this hour on
		}
		EXPECT_TRUE(GrowHour(Pots, Hour).empty(), "no pollen after he is pulled");
	}
	EXPECT_TRUE(!Pots[1].Genes.bSeeded && Pots[1].Plant.FlowerProgress > 0.f, "his neighbor flowered and has no seeds");
}

SIM_TEST("one air: of two males, the one longest in flower fathers the seeds, whatever order the pots come in")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(1, 0, true, 0.4f));
	Pots.push_back(InFlower(2, 0, true, 0.6f)); // longer in flower, so the higher pot number wins
	Pots.push_back(InFlower(3, 0, false, 0.1f));
	Pots.push_back(InFlower(4, 0, false, 0.1f));
	Mark(Pots[0], 0.1f);
	Mark(Pots[1], 0.2f);
	ExpectFatherInEveryOrder(Pots, 3, 0.2f, "pot 3");
	ExpectFatherInEveryOrder(Pots, 4, 0.2f, "pot 4");
}

SIM_TEST("one air: longest in flower is counted in days, not in how far through flowering a plant is")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(1, 0, true, 0.5f, "QuietNeighbor"));
	Pots.push_back(InFlower(2, 0, true, 0.5f, "RentParty"));
	const float Days1 = 0.5f * Express(Pots[0].Genes, Rules()).FloweringDays;
	const float Days2 = 0.5f * Express(Pots[1].Genes, Rules()).FloweringDays;
	EXPECT_TRUE(Days1 != Days2, "the two strains flower for different lengths of time");
	// Give the shorter one the bigger share, so the share alone would pick the wrong male.
	const int Longer = Days1 > Days2 ? 0 : 1;
	Pots[static_cast<size_t>(1 - Longer)].Plant.FlowerProgress = 0.5f + 0.25f * std::abs(Days1 - Days2) / std::max(Days1, Days2);
	Pots.push_back(InFlower(3, 0, false, 0.1f));
	Mark(Pots[0], 0.1f);
	Mark(Pots[1], 0.2f);
	ExpectFatherInEveryOrder(Pots, 3, Longer == 0 ? 0.1f : 0.2f, "the longer in days");
}

SIM_TEST("one air: two males the same number of hours in flower are a tie, and the lowest pot number wins it")
{
	// The same hours in flower add up to numbers a hair apart in two strains with
	// different flowering times. That hair must not pick the father.
	const float FloweringDays[] = { 41.3f, 52.7f, 63.f, 70.9f };
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(5, 0, true, 0.f));
	Pots.push_back(InFlower(2, 0, true, 0.f));
	Pots.push_back(InFlower(3, 0, false, 0.1f));
	Mark(Pots[0], 0.5f);
	Mark(Pots[1], 0.2f);
	for (const float First : FloweringDays)
	{
		for (const float Second : FloweringDays)
		{
			std::vector<FTestPot> Grown = Pots;
			for (int Index = 0; Index < 2; ++Index)
			{
				FTestPot& Male = Grown[static_cast<size_t>(Index)];
				const float Days = Index == 0 ? First : Second;
				for (auto& Slot : Male.Genes.Genome.Copies[static_cast<int>(ETrait::FloweringDays)])
				{
					Slot[0] = Slot[1] = Days;
				}
				Male.Genes.Luck[static_cast<int>(ETrait::FloweringDays)] = 0.f;
				// 60 hours of 18 biological hours each, added up as the plant model adds them.
				const float Whole = Express(Male.Genes, Rules()).FloweringDays * static_cast<float>(HoursPerDay);
				for (int Step = 0; Step < 60 * 18; ++Step)
				{
					Male.Plant.FlowerProgress += 1.f / Whole;
				}
			}
			ExpectFatherInEveryOrder(Grown, 3, 0.2f, "flowering " + SimTest::Num(First) + " and " + SimTest::Num(Second) + " days");
		}
	}
}

SIM_TEST("one air: two males alike to the last number give the lowest pot number's pollen")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(9, 0, true, 0.5f));
	Pots.push_back(Pots[0]);
	Pots.push_back(Pots[0]);
	Pots[1].Pot = 4;
	Pots[2].Pot = 6;
	Mark(Pots[0], 0.9f);
	Mark(Pots[1], 0.4f);
	Mark(Pots[2], 0.6f);
	Pots.push_back(InFlower(2, 0, false, 0.1f));
	ExpectFatherInEveryOrder(Pots, 2, 0.4f, "pot 4 is the lowest");
}

SIM_TEST("one air: a male already open beats one that opens now, and seeds keep their first father")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(2, 0, true, 0.5f));
	Pots.push_back(InFlower(1, 0, true, Rules().PollenFromFlowerProgress)); // opening this hour
	Pots.push_back(InFlower(3, 0, false, 0.1f));
	Mark(Pots[0], 0.2f);
	Mark(Pots[1], 0.1f);
	ExpectFatherInEveryOrder(Pots, 3, 0.2f, "the open one");

	// The first pollen wins: an older male turning up later changes nothing.
	std::vector<FTestPot> Seeded;
	Seeded.push_back(InFlower(1, 0, true, 0.4f));
	Seeded.push_back(InFlower(2, 0, false, 0.1f));
	Mark(Seeded[0], 0.1f);
	EXPECT_TRUE(Spread(Seeded) == std::vector<int>{ 2 }, "the first male seeds her");
	const float SeededAt = Seeded[1].Genes.PollinatedAtProgress;
	Seeded.push_back(InFlower(3, 0, true, 0.9f));
	Mark(Seeded[2], 0.3f);
	Seeded[1].Plant.FlowerProgress = 0.6f;
	EXPECT_TRUE(Spread(Seeded).empty(), "she can't be seeded again");
	EXPECT_TRUE(Seeded[1].Genes.Father.FounderStability == 0.1f && Seeded[1].Genes.PollinatedAtProgress == SeededAt,
		"and keeps her first father");
}

SIM_TEST("one air: male flowers on a female spread too, and her seeds stay marked as feminized")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(1, 0, false, 0.5f));
	Pots.push_back(InFlower(2, 0, false, 0.2f));
	Pots.push_back(InFlower(3, 1, false, 0.2f));
	Pots[0].Plant.bMaleFlowers = true;
	Pots[0].Plant.MaleFlowersOpen = 1.f;
	Mark(Pots[0], 0.1f);
	std::vector<FTestPot> Backwards(Pots.rbegin(), Pots.rend());
	const std::vector<int> Seeded = Spread(Pots);
	EXPECT_TRUE(Spread(Backwards) == Seeded, "the same pots, lowest first, however the list runs");
	// She seeds herself too, if her own hour hasn't done it already.
	EXPECT_TRUE(Seeded == std::vector<int>({ 1, 2 }), "her and her neighbor, and nobody next door");
	EXPECT_TRUE(Pots[1].Genes.bSeeded && Pots[1].Genes.bFatherSexReversed, "the neighbor's seeds are feminized");
	EXPECT_TRUE(Pots[1].Genes.Father.FounderStability == 0.1f, "from her pollen");
	EXPECT_TRUE(!Pots[2].Genes.bSeeded, "another air stays clean");
}

SIM_TEST("one air: a male's pollen goes before the little a female makes, however long she has flowered")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(1, 0, false, 0.9f)); // broken nights gave her open male flowers
	Pots[0].Plant.bMaleFlowers = true;
	Pots[0].Plant.MaleFlowersOpen = 1.f;
	Pots[0].Genes.bSeeded = true; // with her own pollen, in her own hour
	Pots.push_back(InFlower(2, 0, true, 0.5f));
	Pots.push_back(InFlower(3, 0, false, 0.1f));
	Mark(Pots[0], 0.1f);
	Mark(Pots[1], 0.2f);
	ExpectFatherInEveryOrder(Pots, 3, 0.2f, "the male");
	Spread(Pots);
	EXPECT_TRUE(!Pots[2].Genes.bFatherSexReversed, "so her seeds are ordinary ones, half of them male");
}

SIM_TEST("one air: a male, a leafy plant, a ripe one and a dead one are never seeded, and a dead male gives nothing")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(1, 0, true, 0.6f));
	Pots.push_back(InFlower(2, 0, true, 0.1f));  // another male
	Pots.push_back(Sown(3, 0, false));           // a seed
	Pots.push_back(InFlower(4, 0, false, 0.f));
	Pots.push_back(InFlower(5, 0, false, 1.1f));
	Pots.push_back(InFlower(6, 0, false, 0.5f));
	Pots[3].Plant.Stage = EStage::Vegetative;
	Pots[4].Plant.Stage = EStage::Ripe;
	Pots[5].Plant.Stage = EStage::Dead;
	for (int Hour = 0; Hour < 3; ++Hour)
	{
		EXPECT_TRUE(Spread(Pots).empty(), "nobody here can take seeds");
	}
	for (const FTestPot& Pot : Pots)
	{
		EXPECT_TRUE(!Pot.Genes.bSeeded, "no seeds in pot " + SimTest::Num(Pot.Pot));
	}

	std::vector<FTestPot> Dead;
	Dead.push_back(InFlower(1, 0, true, 0.6f));
	Dead.push_back(InFlower(2, 0, false, 0.2f));
	Dead[0].Plant.Stage = EStage::Dead;
	EXPECT_TRUE(Spread(Dead).empty(), "a dead male sheds nothing");

	// Half a pot, and no pots at all, are skipped without harm.
	EXPECT_TRUE(SpreadPollen({ FPotInAir{ 1, 0, nullptr, &Dead[0].Genes }, FPotInAir{ 2, 0, &Dead[1].Plant, nullptr } }, Rules()).empty(),
		"a pot missing its plant or its genes is skipped");
	EXPECT_TRUE(SpreadPollen({}, Rules()).empty(), "no pots, no pollen");
}

SIM_TEST("one air: with genetics off nothing happens at all")
{
	std::vector<FTestPot> Pots;
	Pots.push_back(InFlower(1, 0, true, 0.6f));
	Pots.push_back(InFlower(2, 0, false, 0.2f));
	EXPECT_TRUE(SpreadPollen(TheAir(Pots), Genetics().RulesRow("VersionOne")).empty(), "the rules say off");
	EXPECT_TRUE(!Pots[1].Genes.bSeeded, "no seeds");

	// Version one's plants have no genes at all, whatever their seed row says.
	FStrainLine Males = Genetics().Line("QuietNeighbor");
	Males.FemaleChancePercent = 0.f;
	for (FTestPot& Pot : Pots)
	{
		Pot.Genes = SeedFromStrain(Males, Genetics().RulesRow("VersionOne"), SeedIdFor(1, Pot.Pot));
	}
	EXPECT_TRUE(Spread(Pots).empty() && !Pots[0].Genes.bSeeded && !Pots[1].Genes.bSeeded, "plants without genes make no pollen");
}

SIM_TEST("one air: the game hears whose pollen it was, so the seeds can be called by both parents")
{
	std::vector<FTestPot> Pots = { InFlower(4, 0, false, 0.2f), InFlower(2, 0, false, 0.3f), InFlower(3, 0, true, 0.6f), InFlower(6, 1, false, 0.3f), InFlower(5, 1, true, 0.6f) };
	const std::vector<FPollinated> Seeded = SpreadPollen(TheAir(Pots), Rules());
	EXPECT_TRUE(Seeded.size() == 3, "three females in two closets");
	EXPECT_TRUE(Seeded.size() == 3 && Seeded[0].Pot == 2 && Seeded[0].FatherPot == 3 && Seeded[1].Pot == 4 && Seeded[1].FatherPot == 3, "the male in their own air");
	EXPECT_TRUE(Seeded.size() == 3 && Seeded[2].Pot == 6 && Seeded[2].FatherPot == 5, "and the other one next door");

	std::vector<FTestPot> Alone = { InFlower(1, 0, false, 0.5f) };
	Alone[0].Plant.bMaleFlowers = true;
	Alone[0].Plant.MaleFlowersOpen = 1.f;
	const std::vector<FPollinated> Own = SpreadPollen(TheAir(Alone), Rules());
	EXPECT_TRUE(Own.size() == 1 && Own[0].Pot == 1 && Own[0].FatherPot == 1, "a female's own pollen is hers");
}
