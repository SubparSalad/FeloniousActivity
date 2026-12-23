// Automated tests for strains and genetics (StrainGenetics.h). They read the real
// data tables in Data/Growing and Data/Economy, and grow plants with the real plant
// model, so they also check that the genes reach growth, yield, smell and quality.
// Run them with: bash Tools/test-sim.sh
//
// Genetics are random by nature, so most tests breed hundreds or thousands of
// seeds and compare averages and spreads, with room for chance. Every seed has a
// fixed id, so a test gives the same result on every run.

#include "GeneticsData.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Growing/PlantModelColumns.h"
#include "Growing/StrainGenetics.h"
#include "Growing/StrainGeneticsColumns.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <regex>
#include <sstream>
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

	std::string ReadWholeFile(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}

	const SimTest::FPlantData& Plants()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const SimTest::FGeneticsData& Genetics()
	{
		static const SimTest::FGeneticsData Loaded = SimTest::LoadGeneticsData(RepoRoot() + "/Data", Plants());
		return Loaded;
	}

	const FGeneticsRules& GeneticsRow(const char* Name)
	{
		EXPECT_TRUE(Genetics().Rules.count(Name) == 1, std::string("genetics row missing: ") + Name);
		return Genetics().RulesRow(Name);
	}

	const FRules& PlantRules(const char* Name)
	{
		EXPECT_TRUE(Plants().Rules.count(Name) == 1, std::string("plant rules row missing: ") + Name);
		return Plants().RulesRow(Name);
	}

	const FStrainLine& Line(const char* Name)
	{
		EXPECT_TRUE(Genetics().Lines.count(Name) == 1, std::string("strain with a seed row missing: ") + Name);
		return Genetics().Line(Name);
	}

	// A strain as if from a regular pack with only males in it, for the father of a cross.
	FStrainLine MalesOf(const char* Name)
	{
		FStrainLine Males = Line(Name);
		Males.FemaleChancePercent = 0.f;
		return Males;
	}

	// The numbers a male would have if it were female: males grow no buds, so their
	// yield genes only show in their daughters.
	FStrain GeneticValue(FPlantGenes Genes, const FGeneticsRules& Rules)
	{
		Genes.Genome.bMale = false;
		return Express(Genes, Rules);
	}

	// The first seed of a lot that is female (or male).
	FPlantGenes FirstSeed(const FStrainLine& Strain, const FGeneticsRules& Rules, std::uint64_t Lot, bool bWantMale)
	{
		for (int Index = 0; Index < 1000; ++Index)
		{
			FPlantGenes Genes = SeedFromStrain(Strain, Rules, SeedIdFor(Lot, Index));
			if (IsMale(Genes) == bWantMale)
			{
				return Genes;
			}
		}
		EXPECT_TRUE(false, "found a seed of the wanted sex");
		return SeedFromStrain(Strain, Rules, Lot);
	}

	FPlantGenes FirstCross(const FPlantGenes& Mother, const FGenome& Father, bool bReversed,
		const FGeneticsRules& Rules, std::uint64_t Lot, bool bWantMale)
	{
		for (int Index = 0; Index < 1000; ++Index)
		{
			FPlantGenes Genes = SeedFromCross(Mother, Father, bReversed, Rules, SeedIdFor(Lot, Index));
			if (IsMale(Genes) == bWantMale)
			{
				return Genes;
			}
		}
		EXPECT_TRUE(false, "found a cross of the wanted sex");
		return SeedFromCross(Mother, Father, bReversed, Rules, Lot);
	}

	struct FStats
	{
		double Sum = 0.0;
		double SumSquares = 0.0;
		double Lowest = 1e30;
		double Highest = -1e30;
		int Count = 0;

		void Add(double Value)
		{
			Sum += Value;
			SumSquares += Value * Value;
			Lowest = std::min(Lowest, Value);
			Highest = std::max(Highest, Value);
			++Count;
		}
		double Mean() const { return Count > 0 ? Sum / Count : 0.0; }
		double Deviation() const
		{
			const double Average = Mean();
			return Count > 1 ? std::sqrt(std::max(0.0, SumSquares / Count - Average * Average)) : 0.0;
		}
	};

	double Correlation(const std::vector<double>& A, const std::vector<double>& B)
	{
		FStats StatsA;
		FStats StatsB;
		double Cross = 0.0;
		for (size_t Index = 0; Index < A.size(); ++Index)
		{
			StatsA.Add(A[Index]);
			StatsB.Add(B[Index]);
			Cross += A[Index] * B[Index];
		}
		const double Covariance = Cross / static_cast<double>(A.size()) - StatsA.Mean() * StatsB.Mean();
		const double Scale = StatsA.Deviation() * StatsB.Deviation();
		return Scale > 0.0 ? Covariance / Scale : 0.0;
	}

	bool SameStrain(const FStrain& A, const FStrain& B)
	{
		if (A.FloweringType != B.FloweringType)
		{
			return false;
		}
		for (const auto& Column : StrainNumberColumns)
		{
			if (!(A.*(Column.Member) == B.*(Column.Member)))
			{
				return false;
			}
		}
		return true;
	}

	bool SamePlant(const FPlant& A, const FPlant& B)
	{
		bool bSame = A.Stage == B.Stage && A.AgeHours == B.AgeHours && A.StageHours == B.StageHours
			&& A.Frame == B.Frame && A.BudGrams == B.BudGrams && A.FlowerProgress == B.FlowerProgress
			&& A.Water == B.Water && A.RootWetness == B.RootWetness && A.Feed == B.Feed && A.Health == B.Health
			&& A.Stress == B.Stress && A.TipBurn == B.TipBurn && A.Legginess == B.Legginess
			&& A.GrowthHours == B.GrowthHours && A.LightHistoryNext == B.LightHistoryNext
			&& A.LightHoursRecorded == B.LightHoursRecorded && A.LastWaterScore == B.LastWaterScore
			&& A.LastFeedScore == B.LastFeedScore && A.LastDailyLight == B.LastDailyLight
			&& A.FlowerStatHours == B.FlowerStatHours && A.FlowerCareSum == B.FlowerCareSum
			&& A.FlowerStressSum == B.FlowerStressSum && A.FlowerLightSum == B.FlowerLightSum;
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			bSame = bSame && A.LightHistory[Hour] == B.LightHistory[Hour];
		}
		return bSame;
	}

	bool SameBatch(const FBatch& A, const FBatch& B)
	{
		return A.Stage == B.Stage && A.DryGrams == B.DryGrams && A.Moisture == B.Moisture
			&& A.PotencyPercent == B.PotencyPercent && A.Care == B.Care && A.AromaPotential == B.AromaPotential
			&& A.Consistency == B.Consistency && A.TrimQuality == B.TrimQuality && A.DryingHours == B.DryingHours
			&& A.DryProgress == B.DryProgress && A.DaysToDry == B.DaysToDry
			&& A.DrySmoothnessScore == B.DrySmoothnessScore && A.AromaKeep == B.AromaKeep
			&& A.MoldDays == B.MoldDays && A.CureHours == B.CureHours;
	}

	bool AnyBroken(const FStrain& Strain)
	{
		for (const auto& Column : StrainNumberColumns)
		{
			if (!std::isfinite(Strain.*(Column.Member)))
			{
				return true;
			}
		}
		return false;
	}

	// ---------------------------------------------------------------------------
	// Growing plants with genes

	const FLamp FullLamp{ 1.0f, 45.f, 30.f };

	// A pot with a plant and its genes, looked after the same way as every other pot:
	// watered when the pot gets dry, fed when the soil runs low, the lamp kept at its
	// best distance, 18 hours of light and 12 once a photoperiod plant can flower.
	struct FPot
	{
		FPlantGenes Genes;
		FPlant Plant;
		int LightHours = 18;
		int Hour = 0;
		bool bKeepInVeg = false; // a mother: the lamp stays on long days, so she never flowers
	};

	FPot Plant(const FPlantGenes& Genes, const FRules& Rules)
	{
		FPot Pot;
		Pot.Genes = Genes;
		Pot.Plant = NewPlant(Rules);
		return Pot;
	}

	// The light a plant gets this hour from the standard care, given the strain it grows as.
	FLight TendHour(FPlant& Plant, const FStrain& Strain, const FRules& Rules, int& LightHours, int Hour, bool bKeepInVeg = false)
	{
		if (Plant.Water < 0.35f)
		{
			Water(Plant, Rules, 0.8f);
		}
		if (Plant.Stage != EStage::Seed && Plant.Feed < 0.35f)
		{
			Feed(Plant, 0.3f);
		}
		if (!bKeepInVeg && Strain.FloweringType == EFloweringType::Photoperiod && Plant.Stage == EStage::Vegetative
			&& Plant.StageHours >= Strain.VegDays * HoursPerDay)
		{
			LightHours = 12;
		}
		return LightAtCanopy(FullLamp, Hour % HoursPerDay < LightHours, FullLamp.BestDistanceCm);
	}

	// One in-game hour for a pot, with the plant's own strain made from its genes, as the game will run it.
	void Tend(FPot& Pot, const FGeneticsRules& Genes, const FRules& Rules)
	{
		const FStrain Strain = Express(Pot.Genes, Genes);
		const FLight Light = TendHour(Pot.Plant, Strain, Rules, Pot.LightHours, Pot.Hour, Pot.bKeepInVeg);
		AdvanceGameHour(Pot.Plant, Strain, Rules, Light);
		RestMother(Pot.Genes, Genes, Rules.BiologySpeed);
		++Pot.Hour;
	}

	int CropHours(const FStrain& Strain, const FRules& Rules)
	{
		const float Days = Strain.GerminationDays + Strain.SeedlingDays + Strain.VegDays + Strain.FloweringDays;
		return static_cast<int>((Days / Rules.BiologySpeed * 1.5f + 3.f) * HoursPerDay);
	}

	void GrowUntil(FPot& Pot, const FGeneticsRules& Genes, const FRules& Rules, const std::function<bool(const FPot&)>& Done)
	{
		const int Limit = CropHours(Express(Pot.Genes, Genes), Rules) * 2;
		for (int Hour = 0; Hour < Limit && !Done(Pot) && Pot.Plant.Stage != EStage::Dead; ++Hour)
		{
			Tend(Pot, Genes, Rules);
		}
	}

	bool IsRipe(const FPot& Pot)
	{
		return Pot.Plant.Stage == EStage::Ripe;
	}

	struct FHarvestResult
	{
		bool bHarvested = false;
		float Grams = 0.f;
		float PotencyPercent = 0.f;
		float Smell = 0.f;
		FQuality Quality;
	};

	FHarvestResult HarvestPot(const FPot& Pot, const FGeneticsRules& Genes, const FRules& Rules)
	{
		FHarvestResult Result;
		const FStrain Strain = Express(Pot.Genes, Genes);
		FBatch Batch;
		Result.bHarvested = Harvest(Pot.Plant, Strain, Rules, Rules.DefaultTrimQuality, Batch);
		Result.Grams = Batch.DryGrams;
		Result.PotencyPercent = Batch.PotencyPercent;
		Result.Smell = SmellOf(Pot.Plant, Strain, Rules);
		Result.Quality = GradeBatch(Batch, Rules);
		return Result;
	}

	FHarvestResult GrowAndHarvest(const FPlantGenes& Genes, const FGeneticsRules& GeneticsRules, const FRules& Rules)
	{
		FPot Pot = Plant(Genes, Rules);
		GrowUntil(Pot, GeneticsRules, Rules, IsRipe);
		EXPECT_TRUE(Pot.Plant.Stage == EStage::Ripe, "the plant reached ripe with good care");
		return HarvestPot(Pot, GeneticsRules, Rules);
	}
}

// ---------------------------------------------------------------------------
// The data table

SIM_TEST("genetics: the rules table loads with every column present, spelled right and in range")
{
	for (const std::string& Problem : Genetics().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Genetics().Rules.size() == Plants().Rules.size(), "DT_GeneticsRules has one row per DT_PlantRules row");
	for (const std::string& Name : Plants().RulesOrder)
	{
		EXPECT_TRUE(Genetics().Rules.count(Name) == 1, "DT_GeneticsRules has a row named like the DT_PlantRules row " + Name);
	}
	for (const std::string& Name : Plants().StrainOrder)
	{
		EXPECT_TRUE(Genetics().Lines.count(Name) == 1, "the strain " + Name + " has a DT_Seeds row with its scent and female chance");
	}
}

SIM_TEST("genetics: the Unreal row struct lists exactly the columns the model reads")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Header = ReadWholeFile(Folder + "/Public/Growing/StrainGeneticsRows.h");
	const std::string Source = ReadWholeFile(Folder + "/Private/Growing/StrainGeneticsRows.cpp");
	EXPECT_TRUE(!Header.empty(), "StrainGeneticsRows.h can be read");
	EXPECT_TRUE(!Source.empty(), "StrainGeneticsRows.cpp can be read");

	const size_t Start = Header.find("struct FELONIOUSSIM_API FPlantGeneticsRulesRow");
	const std::string Body = Start == std::string::npos ? std::string() : Header.substr(Start, Header.find("};", Start) - Start);
	EXPECT_TRUE(!Body.empty(), "FPlantGeneticsRulesRow is in StrainGeneticsRows.h");

	const auto Check = [&Body, &Source](const char* Type, const std::string& Column)
	{
		const std::regex Property(std::string(R"(UPROPERTY\([^)]*\)\s*)") + Type + R"(\s+)" + Column + R"(\s*=)");
		EXPECT_TRUE(std::regex_search(Body, Property), std::string("FPlantGeneticsRulesRow has no ") + Type + " property " + Column);
		const std::string Copy = "Out." + Column + " = " + Column + ";";
		EXPECT_TRUE(Source.find(Copy) != std::string::npos, "StrainGeneticsRows.cpp doesn't copy " + Column + " (expected: " + Copy + ")");
	};
	Check("int32", GeneticsVersionColumn);
	for (const char* Column : GeneticsSwitchColumns)
	{
		Check("bool", Column);
	}
	int Floats = 0;
	for (const auto& Column : GeneticsNumberColumns)
	{
		Check("float", Column.Name);
		++Floats;
	}
	const std::regex AnyFloat(R"(UPROPERTY\([^)]*\)\s*float\s+\w+)");
	const int Found = static_cast<int>(std::distance(std::sregex_iterator(Body.begin(), Body.end(), AnyFloat), std::sregex_iterator()));
	EXPECT_TRUE(Found == Floats, "FPlantGeneticsRulesRow has a float the model doesn't list (add it to StrainGeneticsColumns.h)");
}

SIM_TEST("genetics: every strain number except Stability is inherited, each as exactly one trait")
{
	for (const auto& Column : StrainNumberColumns)
	{
		int Uses = 0;
		for (const FTraitColumns& Trait : TraitColumns)
		{
			Uses += Trait.Strain == Column.Member ? 1 : 0;
		}
		const bool bStability = Column.Member == &FStrain::Stability;
		EXPECT_TRUE(Uses == (bStability ? 0 : 1), std::string(Column.Name) + (bStability
			? " comes from the genes, so it isn't a trait" : " is one trait in TraitColumns"));
	}
}

// ---------------------------------------------------------------------------
// The switch: version one is unchanged

SIM_TEST("genetics: version one's row is off, and no row but the grower's cut can switch genetics on before demo version 4")
{
	EXPECT_TRUE(!GeneticsRow("VersionOne").bStrainGenetics, "VersionOne has genetics off");
	EXPECT_TRUE(!GeneticsRow("VersionOne").bPlayerBreeding, "VersionOne has breeding off");
	for (const std::string& Name : Genetics().RulesOrder)
	{
		if (Name == "GrowersCut")
		{
			continue; // a preset of its own, with genes from the start: BrokenNightsTests.cpp
		}
		const FGeneticsRules& Rules = Genetics().RulesRow(Name);
		for (int Version = 1; Version <= 3; ++Version)
		{
			EXPECT_TRUE(!StrainGeneticsOn(Rules, Version), Name + " keeps genetics off in demo version " + std::to_string(Version));
		}
	}
	for (int Version = 4; Version <= 6; ++Version)
	{
		EXPECT_TRUE(StrainGeneticsOn(GeneticsRow("Demo"), Version), "the demo has genetics from version 4: " + std::to_string(Version));
	}
	EXPECT_TRUE(!StrainGeneticsOn(FGeneticsRules{}, 6), "a build that finds no genetics row has genetics off");
	EXPECT_TRUE(!GeneticsRow("Demo").bPlayerBreeding, "breeding on purpose waits for Update 1, not the demo");
	EXPECT_TRUE(GeneticsRow("Standard").bPlayerBreeding, "the full game has breeding on purpose");
}

SIM_TEST("genetics: with genetics off, a seed is exactly its strain row, female, and grows hour for hour the same plant")
{
	const FGeneticsRules& Off = GeneticsRow("VersionOne");
	const FRules& Rules = PlantRules("VersionOne");
	for (const std::string& Name : Plants().StrainOrder)
	{
		const FStrainLine& Strain = Line(Name.c_str());
		for (int Index = 0; Index < 200; ++Index)
		{
			const FPlantGenes Genes = SeedFromStrain(Strain, Off, SeedIdFor(1, Index));
			if (Genes.bHasGenome || IsMale(Genes) || !SameStrain(Express(Genes, Off), Strain.Strain))
			{
				EXPECT_TRUE(false, Name + ": a seed with genetics off has no genes, is female and is exactly the row");
				break;
			}
		}

		// The plant model with the row, and with the seed's genes, side by side.
		const FPlantGenes Genes = SeedFromStrain(Strain, Off, SeedIdFor(2, 0));
		FPlant ByRow = NewPlant(Rules);
		FPlant ByGenes = NewPlant(Rules);
		int RowLight = 18;
		int GenesLight = 18;
		bool bSame = true;
		for (int Hour = 0; Hour < CropHours(Strain.Strain, Rules) && bSame; ++Hour)
		{
			AdvanceGameHour(ByRow, Strain.Strain, Rules, TendHour(ByRow, Strain.Strain, Rules, RowLight, Hour));
			const FStrain Expressed = Express(Genes, Off);
			AdvanceGameHour(ByGenes, Expressed, Rules, TendHour(ByGenes, Expressed, Rules, GenesLight, Hour));
			bSame = SamePlant(ByRow, ByGenes);
		}
		EXPECT_TRUE(bSame, Name + ": the plant is the same, number for number, every hour");
		FBatch RowBatch;
		FBatch GenesBatch;
		const bool bRowCut = Harvest(ByRow, Strain.Strain, Rules, Rules.DefaultTrimQuality, RowBatch);
		const bool bGenesCut = Harvest(ByGenes, Express(Genes, Off), Rules, Rules.DefaultTrimQuality, GenesBatch);
		EXPECT_TRUE(bRowCut && bGenesCut && SameBatch(RowBatch, GenesBatch), Name + ": the harvest is the same");
		EXPECT_TRUE(GradeBatch(RowBatch, Rules).Overall == GradeBatch(GenesBatch, Rules).Overall, Name + ": the grade is the same");
	}

	// Nothing genetic can happen with genetics off.
	FPlantGenes Genes = SeedFromStrain(Line("QuietNeighbor"), Off, 7);
	FPlant Veg = NewPlant(Rules);
	Veg.Stage = EStage::Vegetative;
	FPlant Flowering = NewPlant(Rules);
	Flowering.Stage = EStage::Flowering;
	Flowering.FlowerProgress = 0.5f;
	EXPECT_TRUE(!CanTakeClone(Genes, Veg, Off), "no clones");
	EXPECT_TRUE(!ReverseSex(Genes, Veg, Off), "no sex reversal");
	EXPECT_TRUE(!ShowsPollenSacs(Genes, Flowering) && !ShedsPollen(Genes, Flowering, Off), "no pollen");
	EXPECT_TRUE(!Pollinate(Genes, Flowering, Genes, Flowering, Off), "no seeded buds");
	EXPECT_TRUE(SeedCount(Genes, Flowering, Off) == 0, "no seeds at harvest");
	EXPECT_TRUE(SameStrain(Express(SeedFromCross(Genes, Genes.Genome, false, Off, 1), Off), Line("QuietNeighbor").Strain),
		"a cross with genetics off is just the mother's strain");
}

// ---------------------------------------------------------------------------
// Seeds of one strain

SIM_TEST("genetics: seeds of a strain average to its row, so the strain table keeps its meaning")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	for (const std::string& Name : Plants().StrainOrder)
	{
		const FStrainLine& Strain = Line(Name.c_str());
		FStats Traits[TraitCount];
		FStats Matching;
		for (int Index = 0; Index < 3000; ++Index)
		{
			const FPlantGenes Seed = SeedFromStrain(Strain, Rules, SeedIdFor(10, Index));
			const FStrain Expressed = GeneticValue(Seed, Rules);
			for (int Trait = 0; Trait < TraitCount; ++Trait)
			{
				Traits[Trait].Add(Expressed.*(TraitColumns[Trait].Strain));
			}
			Matching.Add(100.0 * MatchingShare(Seed.Genome, Rules));
			if (Expressed.FloweringType != Strain.Strain.FloweringType)
			{
				EXPECT_TRUE(false, Name + ": every seed flowers like its strain (photoperiod or autoflower)");
				break;
			}
		}
		for (int Trait = 0; Trait < TraitCount; ++Trait)
		{
			const double Row = Strain.Strain.*(TraitColumns[Trait].Strain);
			if (Rules.*(TraitColumns[Trait].Spread) > 0.f)
			{
				// Within 1.5% of the row, which is well beyond chance for 3000 seeds.
				EXPECT_NEAR(Traits[Trait].Mean(), Row, std::fabs(Row) * 0.015, Name + ": average of trait " + std::to_string(Trait));
			}
			else
			{
				EXPECT_NEAR(Traits[Trait].Lowest, Row, std::fabs(Row) * 1e-5, Name + ": a trait that doesn't spread stays at the row, low end " + std::to_string(Trait));
				EXPECT_NEAR(Traits[Trait].Highest, Row, std::fabs(Row) * 1e-5, Name + ": a trait that doesn't spread stays at the row, high end " + std::to_string(Trait));
			}
		}
		EXPECT_NEAR(Matching.Mean(), Strain.Strain.Stability, 1.0, Name + ": the share of matching slots averages the row's Stability");
	}
}

SIM_TEST("genetics: a strain's Stability sets how alike its seeds are, so Bagseed plants differ far more than Quiet Neighbor's")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	double Spread[2] = {};
	const char* Names[2] = { "Bagseed", "QuietNeighbor" };
	for (const std::string& Name : Plants().StrainOrder)
	{
		const FStrainLine& Strain = Line(Name.c_str());
		FStats Yield;
		for (int Index = 0; Index < 3000; ++Index)
		{
			Yield.Add(GeneticValue(SeedFromStrain(Strain, Rules, SeedIdFor(11, Index)), Rules).MaxDryYieldGrams);
		}
		// The rules say: spread x square root of (1 - Stability), plus each seed's own luck.
		const double Genes = Rules.MaxDryYieldGramsSpread * std::sqrt(1.0 - Strain.Strain.Stability / 100.0);
		const double Expected = std::sqrt(Genes * Genes + Rules.PhenotypeNoise * Rules.PhenotypeNoise);
		const double Measured = Yield.Deviation() / Yield.Mean();
		EXPECT_NEAR(Measured, Expected, Expected * 0.12, Name + ": yield spreads as Stability says");
		for (int Which = 0; Which < 2; ++Which)
		{
			if (Name == Names[Which])
			{
				Spread[Which] = Measured;
			}
		}
	}
	EXPECT_GT(Spread[0], Spread[1] * 1.5, "Bagseed's yield spreads far more than Quiet Neighbor's");
}

SIM_TEST("genetics: seed packs come out the sex the shop promises: feminized packs are almost all female, Bagseed about half male")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	for (const std::string& Name : Plants().StrainOrder)
	{
		const FStrainLine& Strain = Line(Name.c_str());
		int Females = 0;
		const int Seeds = 4000;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			Females += IsMale(SeedFromStrain(Strain, Rules, SeedIdFor(12, Index))) ? 0 : 1;
		}
		EXPECT_NEAR(100.0 * Females / Seeds, Strain.FemaleChancePercent, 2.5, Name + ": share of female seeds");
	}
}

SIM_TEST("genetics: the same seed id always gives the same plant, and different seeds differ")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FStrainLine& Strain = Line("Bagseed");
	EXPECT_TRUE(LineIdFor("RentParty") == LineIdFor("RentParty") && LineIdFor("RentParty") != LineIdFor("Bagseed"),
		"each strain name has its own fingerprint");
	EXPECT_TRUE(SeedIdFor(5, 0) != SeedIdFor(5, 1) && SeedIdFor(5, 0) != SeedIdFor(6, 0), "seed ids differ by lot and index");
	const FStrain A = GeneticValue(SeedFromStrain(Strain, Rules, 77), Rules);
	const FStrain B = GeneticValue(SeedFromStrain(Strain, Rules, 77), Rules);
	const FStrain C = GeneticValue(SeedFromStrain(Strain, Rules, 78), Rules);
	EXPECT_TRUE(SameStrain(A, B), "the same seed id gives the same numbers");
	EXPECT_TRUE(!SameStrain(A, C), "another seed id gives other numbers");
}

SIM_TEST("genetics: genes reach the plant: more yield, aroma and potency in the genes give more grams, smell and potency at harvest")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	std::vector<double> GeneYield;
	std::vector<double> Grams;
	std::vector<double> GeneAroma;
	std::vector<double> Smell;
	std::vector<double> GenePotency;
	std::vector<double> Potency;
	std::vector<double> GeneFlowering;
	std::vector<double> DaysToRipe;
	for (int Index = 0; Index < 12; ++Index)
	{
		const FPlantGenes Genes = FirstSeed(Line("Bagseed"), Rules, 20 + static_cast<std::uint64_t>(Index), false);
		const FStrain Expressed = Express(Genes, Rules);
		FPot Pot = ::Plant(Genes, Plant);
		GrowUntil(Pot, Rules, Plant, IsRipe);
		const FHarvestResult Result = HarvestPot(Pot, Rules, Plant);
		EXPECT_TRUE(Result.bHarvested, "every Bagseed female ripens and can be cut");
		GeneYield.push_back(Expressed.MaxDryYieldGrams);
		Grams.push_back(Result.Grams);
		GeneAroma.push_back(Expressed.AromaPotential);
		Smell.push_back(Result.Smell);
		GenePotency.push_back(Expressed.PotencyPercent);
		Potency.push_back(Result.PotencyPercent);
		GeneFlowering.push_back(Expressed.FloweringDays);
		DaysToRipe.push_back(Pot.Hour);
	}
	EXPECT_GT(Correlation(GeneYield, Grams), 0.8, "yield genes and harvested grams go together");
	EXPECT_GT(Correlation(GeneAroma, Smell), 0.95, "aroma genes and smell at ripe go together");
	EXPECT_GT(Correlation(GenePotency, Potency), 0.8, "potency genes and potency at harvest go together");
	EXPECT_GT(Correlation(GeneFlowering, DaysToRipe), 0.8, "longer flowering genes ripen later");

	// The phenotype hunt: the best plant of the pack is worth far more than the worst.
	const double Best = *std::max_element(Grams.begin(), Grams.end());
	const double Worst = *std::min_element(Grams.begin(), Grams.end());
	std::printf("    12 Bagseed females, same care: %.0f g to %.0f g dry\n", Worst, Best);
	EXPECT_GT(Best, Worst * 1.5, "the best Bagseed plant yields at least half as much again as the worst");
}

SIM_TEST("genetics: scent follows the strain, a recessive fruity-herbal scent is rare in Bagseed, and Bagseed's can be anything")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	for (const std::string& Name : Plants().StrainOrder)
	{
		const FStrainLine& Strain = Line(Name.c_str());
		int Counts[ScentCount] = {};
		const int Seeds = 3000;
		for (int Index = 0; Index < Seeds; ++Index)
		{
			++Counts[static_cast<int>(SeedFromStrain(Strain, Rules, SeedIdFor(13, Index)).Scent)];
		}
		EXPECT_GE(100.0 * Counts[static_cast<int>(Strain.Scent)] / Seeds, Strain.Strain.Stability - 3.0,
			Name + ": at least the stable share of seeds smell like the strain");
		for (int Scent = 0; Scent < ScentCount && !Strain.bHidesAnyScent; ++Scent)
		{
			const EScent Family = static_cast<EScent>(Scent);
			EXPECT_TRUE(Counts[Scent] == 0 || Family == Strain.Scent || Family == Strain.HiddenScent,
				Name + ": no seed smells of a family that neither of its sides has: " + ScentNames[Scent]);
		}
		if (!Strain.bHidesAnyScent && Strain.HiddenScent != Strain.Scent)
		{
			// An unsettled seed tosses a coin for each of its two copies. A scent that hides needs
			// both (one in four); one as strong as the strain's own also shows in half of the mixed ones.
			const double Unsettled = 1.0 - Strain.Strain.Stability / 100.0;
			const bool bAsStrong = Strain.HiddenScent != EScent::FruityHerbal && Rules.DominancePepperyCitrus == Rules.DominanceEarthyPine;
			const double Expected = Seeds * Unsettled * (bAsStrong ? 0.5 : 0.25);
			EXPECT_NEAR(Counts[static_cast<int>(Strain.HiddenScent)], Expected, 0.2 * Expected, Name + ": the other side shows as often as two coin tosses say");
		}
		if (Name == "Bagseed")
		{
			for (int Scent = 0; Scent < ScentCount; ++Scent)
			{
				EXPECT_GT(Counts[Scent], 0, "Bagseed turns up every scent family: " + std::to_string(Scent));
			}
			EXPECT_LT(Counts[static_cast<int>(EScent::FruityHerbal)], Seeds / 8, "fruity-herbal Bagseed is a rare find");
		}
		if (Name == "RentParty")
		{
			// Fruity-herbal only shows with two copies, so a line picked for it has nothing else to pass on.
			EXPECT_TRUE(Counts[static_cast<int>(EScent::FruityHerbal)] == Seeds, "every Rent Party smells fruity-herbal");
		}
	}
}

// ---------------------------------------------------------------------------
// Clones

SIM_TEST("genetics: a clone is an exact copy of its mother, and a clone of a clone is the same again")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	FPot Mother = ::Plant(FirstSeed(Line("Bagseed"), Rules, 30, false), Plant);
	GrowUntil(Mother, Rules, Plant, [](const FPot& Pot) { return Pot.Plant.Stage == EStage::Vegetative; });
	EXPECT_TRUE(CanTakeClone(Mother.Genes, Mother.Plant, Rules), "a Bagseed plant in veg can give a cutting");

	const FPlantGenes First = TakeClone(Mother.Genes, Rules);
	EXPECT_TRUE(First.bClone && !IsMale(First), "the cutting is a female clone");

	FStrain Mom = Express(Mother.Genes, Rules);
	FStrain Clone = Express(First, Rules);
	EXPECT_TRUE(First.Scent == Mother.Genes.Scent, "same scent family");
	EXPECT_NEAR(Clone.GerminationDays, Rules.CloneRootDays, 1e-6, "a cutting roots instead of sprouting");
	EXPECT_NEAR(Clone.SeedlingDays, Mom.SeedlingDays * Rules.CloneSeedlingShare, 1e-5, "and skips most of the seedling stage");
	Clone.GerminationDays = Mom.GerminationDays;
	Clone.SeedlingDays = Mom.SeedlingDays;
	EXPECT_TRUE(SameStrain(Mom, Clone), "every other number is the mother's exactly (the mother was fresh, so vigor too)");

	// Grow the first clone to veg and take a clone of it.
	FPot ClonePot = ::Plant(First, Plant);
	GrowUntil(ClonePot, Rules, Plant, [](const FPot& Pot) { return Pot.Plant.Stage == EStage::Vegetative; });
	const FPlantGenes Second = TakeClone(ClonePot.Genes, Rules);
	EXPECT_TRUE(SameStrain(Express(First, Rules), Express(Second, Rules)), "a clone of a clone is the same as the first clone");

	const FHarvestResult A = GrowAndHarvest(First, Rules, Plant);
	const FHarvestResult B = GrowAndHarvest(Second, Rules, Plant);
	EXPECT_TRUE(A.Grams == B.Grams && A.PotencyPercent == B.PotencyPercent && A.Quality.Overall == B.Quality.Overall,
		"two clones with the same care give the same harvest, gram for gram");
}

SIM_TEST("genetics: cutting a mother too hard gives weaker clones, and she recovers with rest")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	FPot Mother = ::Plant(FirstSeed(Line("QuietNeighbor"), Rules, 31, false), Plant);
	Mother.bKeepInVeg = true;
	GrowUntil(Mother, Rules, Plant, [](const FPot& Pot) { return Pot.Plant.Stage == EStage::Vegetative; });

	std::vector<FPlantGenes> Cuttings;
	for (int Cut = 0; Cut < 6; ++Cut)
	{
		Cuttings.push_back(TakeClone(Mother.Genes, Rules));
	}
	EXPECT_NEAR(Cuttings.front().CloneVigor, 1.0, 1e-6, "the first cutting from a rested mother is at full strength");
	for (size_t Cut = 1; Cut < Cuttings.size(); ++Cut)
	{
		EXPECT_LT(Cuttings[Cut].CloneVigor, Cuttings[Cut - 1].CloneVigor + 1e-6f, "each cutting in a row is no stronger than the last");
	}
	const double Tired = std::min(1.0, 5.0 * Rules.CloneFatiguePerCut);
	EXPECT_NEAR(Cuttings.back().CloneVigor, 1.0 - Rules.TiredMotherVigorLoss * Tired, 1e-5, "the sixth cutting in a row is as weak as the rules say");
	EXPECT_LT(Cuttings.back().CloneVigor, 0.9, "and that is clearly weaker");

	const FHarvestResult Fresh = GrowAndHarvest(Cuttings.front(), Rules, Plant);
	const FHarvestResult Weak = GrowAndHarvest(Cuttings.back(), Rules, Plant);
	EXPECT_LT(Weak.Grams, Fresh.Grams * 0.97, "a weak cutting grows a smaller harvest than a fresh one, with the same care");

	// Rest: the mother keeps growing in veg, and her cuttings get their strength back.
	const double RestBioDays = Mother.Genes.MotherFatigue / Rules.MotherRecoveryPerDay;
	const int RestHours = static_cast<int>(std::ceil(RestBioDays / Plant.BiologySpeed * HoursPerDay)) + 1;
	for (int Hour = 0; Hour < RestHours / 2; ++Hour)
	{
		Tend(Mother, Rules, Plant);
	}
	EXPECT_LT(TakeClone(Mother.Genes, Rules).CloneVigor, 1.0, "half rested, her cuttings are still a little weak");
	for (int Hour = 0; Hour < RestHours + HoursPerDay; ++Hour)
	{
		Tend(Mother, Rules, Plant);
	}
	EXPECT_TRUE(Mother.Plant.Stage == EStage::Vegetative, "a mother under long days stays in veg");
	EXPECT_NEAR(TakeClone(Mother.Genes, Rules).CloneVigor, 1.0, 1e-6, "fully rested, she gives full-strength cuttings again");
}

SIM_TEST("genetics: only a living photoperiod plant in veg gives cuttings: no autoflowers, seedlings, flowering or dead plants")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	const FPlantGenes Auto = FirstSeed(Line("ShortNotice"), Rules, 32, false);
	const FPlantGenes Photo = FirstSeed(Line("QuietNeighbor"), Rules, 33, false);
	FPlant State = NewPlant(Plant);
	const EStage Stages[] = { EStage::Seed, EStage::Seedling, EStage::Vegetative, EStage::Flowering, EStage::Ripe, EStage::Overripe, EStage::Dead };
	for (EStage Stage : Stages)
	{
		State.Stage = Stage;
		EXPECT_TRUE(!CanTakeClone(Auto, State, Rules), "an autoflower is never a mother: stage " + std::to_string(static_cast<int>(Stage)));
		EXPECT_TRUE(CanTakeClone(Photo, State, Rules) == (Stage == EStage::Vegetative),
			"a photoperiod plant gives cuttings only in veg: stage " + std::to_string(static_cast<int>(Stage)));
	}
}

// ---------------------------------------------------------------------------
// Males and seeded buds (#292)

SIM_TEST("genetics: a male grows no buds, shows its sex when flowering starts, and sheds pollen a game day or more later")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	FPot Male = ::Plant(FirstSeed(Line("Bagseed"), Rules, 40, true), Plant);
	int ShowsAt = -1;
	int ShedsAt = -1;
	bool bShowedEarly = false;
	GrowUntil(Male, Rules, Plant, [&](const FPot& Pot)
	{
		const bool bFlowering = Pot.Plant.Stage == EStage::Flowering || Pot.Plant.Stage == EStage::Ripe;
		bShowedEarly = bShowedEarly || (!bFlowering && ShowsPollenSacs(Pot.Genes, Pot.Plant));
		if (ShowsAt < 0 && ShowsPollenSacs(Pot.Genes, Pot.Plant))
		{
			ShowsAt = Pot.Hour;
		}
		if (ShedsAt < 0 && ShedsPollen(Pot.Genes, Pot.Plant, Rules))
		{
			ShedsAt = Pot.Hour;
		}
		return Pot.Plant.Stage == EStage::Ripe;
	});
	EXPECT_TRUE(!bShowedEarly, "a male looks like any plant until it flowers");
	EXPECT_TRUE(ShowsAt >= 0 && ShedsAt > ShowsAt, "it shows pollen sacs first and sheds pollen later");
	EXPECT_GE(ShedsAt - ShowsAt, HoursPerDay, "the player has at least an in-game day to spot and remove it");
	EXPECT_TRUE(Male.Plant.BudGrams == 0.f, "a male grows no buds");
	EXPECT_TRUE(Express(Male.Genes, Rules).MaxDryYieldGrams == 0.f, "a male's strain numbers have no yield");
}

SIM_TEST("genetics: a male left in the room seeds a flowering female: lighter buds, lower potency and seeds, worse the earlier it happens")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	const FPlantGenes Female = FirstSeed(Line("RentParty"), Rules, 41, false);
	const FPlantGenes MaleGenes = FirstSeed(MalesOf("QuietNeighbor"), Rules, 42, true);

	// A male that is already shedding pollen, kept that way for the test.
	FPlant Shedding = NewPlant(Plant);
	Shedding.Stage = EStage::Flowering;
	Shedding.FlowerProgress = 0.5f;
	EXPECT_TRUE(ShedsPollen(MaleGenes, Shedding, Rules), "the test male sheds pollen");

	const auto GrowWithMaleFrom = [&](float FromProgress, float& OutSeeds)
	{
		FPot Pot = ::Plant(Female, Plant);
		if (FromProgress < 1.f)
		{
			GrowUntil(Pot, Rules, Plant, [&](const FPot& Now)
			{
				return Now.Plant.Stage == EStage::Flowering && Now.Plant.FlowerProgress >= FromProgress;
			});
			EXPECT_TRUE(Pollinate(Pot.Genes, Pot.Plant, MaleGenes, Shedding, Rules), "pollen reaches a flowering female");
			EXPECT_TRUE(!Pollinate(Pot.Genes, Pot.Plant, MaleGenes, Shedding, Rules), "a seeded plant can't be seeded again");
		}
		GrowUntil(Pot, Rules, Plant, IsRipe);
		OutSeeds = static_cast<float>(SeedCount(Pot.Genes, Pot.Plant, Rules));
		return HarvestPot(Pot, Rules, Plant);
	};
	float NoSeeds = 0.f;
	float EarlySeeds = 0.f;
	float LateSeeds = 0.f;
	const FHarvestResult Clean = GrowWithMaleFrom(1.f, NoSeeds); // never near the male
	const FHarvestResult Early = GrowWithMaleFrom(0.1f, EarlySeeds);
	const FHarvestResult Late = GrowWithMaleFrom(0.7f, LateSeeds);

	EXPECT_TRUE(NoSeeds == 0.f, "a female never near a male has no seeds");
	EXPECT_LT(Early.Grams, Clean.Grams * 0.8, "seeded early: clearly fewer grams of buds");
	EXPECT_LT(Early.PotencyPercent, Clean.PotencyPercent * 0.8, "seeded early: clearly lower potency");
	EXPECT_LT(Early.Quality.Overall, Clean.Quality.Overall, "seeded early: a worse grade score");
	EXPECT_GT(Late.Grams, Early.Grams, "seeded late costs fewer grams than seeded early");
	EXPECT_GT(Late.PotencyPercent, Early.PotencyPercent, "and less potency");
	EXPECT_GT(EarlySeeds, LateSeeds, "seeded early gives more seeds");
	EXPECT_GT(LateSeeds, 0.f, "seeded late still gives a few");
}

SIM_TEST("genetics: the hour the pollen arrives, the buds look the same as the hour before, and they never outgrow a clean plant's")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	const FPlantGenes MaleGenes = FirstSeed(MalesOf("QuietNeighbor"), Rules, 42, true);
	FPlant Shedding = NewPlant(Plant);
	Shedding.Stage = EStage::Flowering;
	Shedding.FlowerProgress = 0.5f;

	FPot Pot = ::Plant(FirstSeed(Line("RentParty"), Rules, 41, false), Plant);
	GrowUntil(Pot, Rules, Plant, [](const FPot& Now) { return Now.Plant.Stage == EStage::Flowering && Now.Plant.FlowerProgress >= 0.7f; });
	FPot Clean = Pot;
	const FLook Before = LookOf(Pot.Plant, Express(Pot.Genes, Rules), Plant);
	EXPECT_GT(Before.BudFill, 0.2f, "there are buds to look at");
	EXPECT_TRUE(Pollinate(Pot.Genes, Pot.Plant, MaleGenes, Shedding, Rules), "pollen reaches a flowering female");
	EXPECT_NEAR(LookOf(Pot.Plant, Express(Pot.Genes, Rules), Plant).BudFill, Before.BudFill, 0.001, "pollen doesn't swell the buds on the spot");

	GrowUntil(Pot, Rules, Plant, IsRipe);
	GrowUntil(Clean, Rules, Plant, IsRipe);
	const FLook Seeded = LookOf(Pot.Plant, Express(Pot.Genes, Rules), Plant);
	EXPECT_GT(Seeded.BudFill, Before.BudFill, "they do keep growing");
	EXPECT_LT(Seeded.BudFill, LookOf(Clean.Plant, Express(Clean.Genes, Rules), Plant).BudFill, "but stay smaller than on a plant with no seeds");
}

SIM_TEST("genetics: pollen only works on a flowering female that isn't ripe, from a plant that is shedding")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	const FPlantGenes Female = FirstSeed(Line("RentParty"), Rules, 43, false);
	const FPlantGenes Male = FirstSeed(MalesOf("RentParty"), Rules, 44, true);

	FPlant Shedding = NewPlant(Plant);
	Shedding.Stage = EStage::Flowering;
	Shedding.FlowerProgress = Rules.PollenFromFlowerProgress;
	FPlant NotYet = Shedding;
	NotYet.FlowerProgress = Rules.PollenFromFlowerProgress * 0.5f;
	FPlant InVeg = NewPlant(Plant);
	InVeg.Stage = EStage::Vegetative;

	FPlantGenes Mother = Female;
	EXPECT_TRUE(!Pollinate(Mother, InVeg, Male, Shedding, Rules), "a female in veg can't be seeded");
	FPlant Ripe = Shedding;
	Ripe.Stage = EStage::Ripe;
	Ripe.FlowerProgress = 1.f;
	EXPECT_TRUE(!Pollinate(Mother, Ripe, Male, Shedding, Rules), "a ripe female is past seeding");
	EXPECT_TRUE(!Pollinate(Mother, Shedding, Male, NotYet, Rules), "a male that isn't shedding yet can't seed her");
	EXPECT_TRUE(!Pollinate(Mother, Shedding, Female, Shedding, Rules), "a female doesn't make pollen");
	FPlantGenes MaleAsMother = Male;
	EXPECT_TRUE(!Pollinate(MaleAsMother, Shedding, Male, Shedding, Rules), "a male can't be seeded");
	EXPECT_TRUE(Pollinate(Mother, Shedding, Male, Shedding, Rules), "a flowering female near a shedding male is seeded");
	EXPECT_NEAR(Mother.PollinatedAtProgress, Shedding.FlowerProgress, 1e-6, "it remembers when the pollen came");
}

SIM_TEST("genetics: seeds from a seeded harvest are crosses of the two plants, about half of them male")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	FPlantGenes Mother = FirstSeed(Line("RentParty"), Rules, 45, false);
	const FPlantGenes Father = FirstSeed(MalesOf("QuietNeighbor"), Rules, 46, true);
	FPlant Shedding = NewPlant(Plant);
	Shedding.Stage = EStage::Flowering;
	Shedding.FlowerProgress = 0.5f;
	EXPECT_TRUE(Pollinate(Mother, Shedding, Father, Shedding, Rules), "the mother is seeded");

	int Males = 0;
	bool bFromParents = true;
	const int Seeds = 2000;
	for (int Index = 0; Index < Seeds; ++Index)
	{
		const FPlantGenes Child = SeedFromSeededPlant(Mother, Rules, SeedIdFor(47, Index));
		Males += IsMale(Child) ? 1 : 0;
		for (int Trait = 0; Trait < TraitCount && bFromParents; ++Trait)
		{
			for (int Slot = 0; Slot < GeneSlots; ++Slot)
			{
				const float FromMother = Child.Genome.Copies[Trait][Slot][0];
				const float FromFather = Child.Genome.Copies[Trait][Slot][1];
				bFromParents = bFromParents
					&& (FromMother == Mother.Genome.Copies[Trait][Slot][0] || FromMother == Mother.Genome.Copies[Trait][Slot][1])
					&& (FromFather == Father.Genome.Copies[Trait][Slot][0] || FromFather == Father.Genome.Copies[Trait][Slot][1]);
			}
		}
	}
	EXPECT_TRUE(bFromParents, "every gene copy of every seed comes from the mother or the father");
	EXPECT_NEAR(100.0 * (Seeds - Males) / Seeds, Rules.RegularFemaleChancePercent, 3.0, "a male's pollen gives the regular share of females");
}

// ---------------------------------------------------------------------------
// Crossing

SIM_TEST("genetics: crossing two stable strains gives alike seeds; crossing those again scatters them, and a few beat both parents")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	// Fully stabilized lines of two strains, as a breeder would have after inbreeding them.
	FStrainLine Big = Line("RentParty");
	FStrainLine Steady = MalesOf("QuietNeighbor");
	Big.Strain.Stability = 100.f;
	Steady.Strain.Stability = 100.f;
	const FPlantGenes Mother = FirstSeed(Big, Rules, 50, false);
	const FPlantGenes Father = FirstSeed(Steady, Rules, 51, true);
	const double Low = Steady.Strain.MaxDryYieldGrams;
	const double High = Big.Strain.MaxDryYieldGrams;

	FStats First;
	for (int Index = 0; Index < 1000; ++Index)
	{
		First.Add(GeneticValue(SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(52, Index)), Rules).MaxDryYieldGrams);
	}
	const FPlantGenes Daughter = FirstCross(Mother, Father.Genome, false, Rules, 53, false);
	const FPlantGenes Son = FirstCross(Mother, Father.Genome, false, Rules, 54, true);
	FStats Second;
	for (int Index = 0; Index < 1000; ++Index)
	{
		Second.Add(GeneticValue(SeedFromCross(Daughter, Son.Genome, false, Rules, SeedIdFor(55, Index)), Rules).MaxDryYieldGrams);
	}

	EXPECT_NEAR(First.Mean(), 0.5 * (Low + High), 0.5 * (Low + High) * 0.03, "the first cross lands halfway between the parents");
	EXPECT_LT(First.Deviation() / First.Mean(), Rules.PhenotypeNoise * 1.3, "its plants differ only by their own luck");
	EXPECT_GT(Second.Deviation(), First.Deviation() * 4.0, "the second cross scatters far more widely");
	EXPECT_GT(Second.Highest, High * 1.1, "some plants of the second cross beat both grandparents clearly");
	EXPECT_LT(Second.Lowest, Low * 0.9, "and some fall below both");

	// Bought seeds aren't fully stable, so a cross of them varies more, but still less than the next one.
	const FPlantGenes BoughtMother = FirstSeed(Line("RentParty"), Rules, 56, false);
	const FPlantGenes BoughtFather = FirstSeed(MalesOf("QuietNeighbor"), Rules, 57, true);
	FStats BoughtFirst;
	for (int Index = 0; Index < 1000; ++Index)
	{
		BoughtFirst.Add(GeneticValue(SeedFromCross(BoughtMother, BoughtFather.Genome, false, Rules, SeedIdFor(58, Index)), Rules).MaxDryYieldGrams);
	}
	EXPECT_GT(BoughtFirst.Deviation(), First.Deviation(), "a cross of bought seeds varies more than a cross of stable lines");
}

SIM_TEST("genetics: a plant's Consistency says how alike its lot is, so a first cross of stable strains scores high and the next one low")
{
	const FGeneticsRules& Rules = GeneticsRow("Standard");
	FStrainLine Big = Line("RentParty");
	FStrainLine Steady = MalesOf("QuietNeighbor");
	Big.Strain.Stability = 100.f;
	Steady.Strain.Stability = 100.f;
	const auto Score = [&Rules](const FPlantGenes& Genes) { return static_cast<double>(Express(Genes, Rules).Stability); };

	const FPlantGenes Mother = FirstSeed(Big, Rules, 400, false);
	const FPlantGenes Father = FirstSeed(Steady, Rules, 401, true);
	const FPlantGenes Daughter = FirstCross(Mother, Father.Genome, false, Rules, 402, false);
	const FPlantGenes Son = FirstCross(Mother, Father.Genome, false, Rules, 403, true);
	EXPECT_NEAR(Score(Daughter), 100.0, 1e-3, "every seed of a cross of two fully stable strains is alike");
	EXPECT_LT(MatchingShare(Daughter.Genome, Rules), 0.1, "though hardly any of her own copies match");
	EXPECT_LT(Score(SeedFromCross(Daughter, Son.Genome, false, Rules, 404)), 0.5 * Score(Daughter), "and so her own seeds are a mixed lot");

	// Bought seeds: a first cross is at least as even as its parents' packets, never worse than Bagseed.
	FStats Bought;
	for (int Index = 0; Index < 200; ++Index)
	{
		const FPlantGenes Rent = FirstSeed(Line("RentParty"), Rules, 1000 + static_cast<std::uint64_t>(Index), false);
		const FPlantGenes Quiet = FirstSeed(MalesOf("QuietNeighbor"), Rules, 2000 + static_cast<std::uint64_t>(Index), true);
		Bought.Add(Score(SeedFromCross(Rent, Quiet.Genome, false, Rules, 3000 + static_cast<std::uint64_t>(Index))));
	}
	const double Between = 0.5 * static_cast<double>(Line("RentParty").Strain.Stability + Line("QuietNeighbor").Strain.Stability);
	EXPECT_GT(Bought.Mean(), Between, "a cross of two bought seeds is more even than their packets, on average");
	EXPECT_GT(Bought.Lowest, static_cast<double>(Line("Bagseed").Strain.Stability), "and always more even than Bagseed");

	// The same number says how soon broken nights bring male flowers: a first cross holds out like its parents.
	const FRules& Plant = Plants().RulesRow("Standard");
	EXPECT_LT(BrokenNightGain(Express(Daughter, Rules), Plant), 0.5f, "one broken night is less than half of what a stable cross can take");
	EXPECT_TRUE(Score(TakeClone(const_cast<FPlantGenes&>(Daughter), Rules)) == Score(Daughter), "a cutting keeps her score");
}

SIM_TEST("genetics: a plant's Consistency matches how far its brothers and sisters really spread")
{
	// The scale is a packet's: at Stability S, a trait spreads by its number in
	// DT_GeneticsRules times the square root of 1 - S / 100. So measure lots of seeds and turn that around.
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	struct FCross
	{
		const char* Mother;
		const char* Father;
		bool bSecond; // the first cross's own seeds instead of the first cross
	};
	for (const FCross& Cross : { FCross{ "RentParty", "QuietNeighbor", false }, FCross{ "Bagseed", "Bagseed", false },
			 FCross{ "Bagseed", "Bagseed", true }, FCross{ "QuietNeighbor", "QuietNeighbor", true } })
	{
		const std::string Name = std::string(Cross.Mother) + " x " + Cross.Father + (Cross.bSecond ? ", second cross" : ", first cross");
		FStats Score;
		FStats Real;
		for (int Lot = 0; Lot < 60; ++Lot)
		{
			FPlantGenes Mother = SeedFromStrain(Line(Cross.Mother), Rules, SeedIdFor(70, 2 * Lot));
			FPlantGenes Father = SeedFromStrain(Line(Cross.Father), Rules, SeedIdFor(70, 2 * Lot + 1));
			if (Cross.bSecond)
			{
				const FPlantGenes Daughter = SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(71, 2 * Lot));
				Father = SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(71, 2 * Lot + 1));
				Mother = Daughter;
			}
			FStats Traits[TraitCount];
			for (int Index = 0; Index < 200; ++Index)
			{
				const FPlantGenes Seed = SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(72, 200 * Lot + Index));
				for (int Trait = 0; Trait < TraitCount; ++Trait)
				{
					double Sum = 0.0;
					for (int Slot = 0; Slot < GeneSlots; ++Slot)
					{
						Sum += static_cast<double>(Seed.Genome.Copies[Trait][Slot][0]) + Seed.Genome.Copies[Trait][Slot][1];
					}
					Traits[Trait].Add(Sum / (2 * GeneSlots));
				}
				if (Index == 0)
				{
					Score.Add(100.0 * Seed.Evenness);
				}
			}
			FStats Even;
			for (int Trait = 0; Trait < TraitCount; ++Trait)
			{
				const double Loose = std::fabs(Traits[Trait].Mean()) * (Rules.*(TraitColumns[Trait].Spread));
				if (Loose > 0.0)
				{
					Even.Add(1.0 - std::pow(Traits[Trait].Deviation() / Loose, 2.0));
				}
			}
			Real.Add(100.0 * Even.Mean());
		}
		EXPECT_NEAR(Score.Mean(), Real.Mean(), 2.0, Name + ": the score is the evenness its seeds really have");
	}
}

SIM_TEST("genetics: autoflowering is recessive: Short Notice x Quiet Neighbor gives no autoflowers, crossing those gives about a quarter")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FPlantGenes Mother = FirstSeed(Line("QuietNeighbor"), Rules, 60, false);
	const FPlantGenes Father = FirstSeed(MalesOf("ShortNotice"), Rules, 61, true);
	int FirstAutos = 0;
	for (int Index = 0; Index < 1000; ++Index)
	{
		FirstAutos += Express(SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(62, Index)), Rules).FloweringType == EFloweringType::Autoflower ? 1 : 0;
	}
	const FPlantGenes Daughter = FirstCross(Mother, Father.Genome, false, Rules, 63, false);
	const FPlantGenes Son = FirstCross(Mother, Father.Genome, false, Rules, 64, true);
	int SecondAutos = 0;
	const int Seeds = 4000;
	for (int Index = 0; Index < Seeds; ++Index)
	{
		SecondAutos += Express(SeedFromCross(Daughter, Son.Genome, false, Rules, SeedIdFor(65, Index)), Rules).FloweringType == EFloweringType::Autoflower ? 1 : 0;
	}
	EXPECT_TRUE(FirstAutos == 0, "no autoflowers in the first cross");
	EXPECT_NEAR(100.0 * SecondAutos / Seeds, 25.0, 2.5, "about a quarter of the second cross autoflowers");
}

SIM_TEST("genetics: the more dominant scent shows in a first cross, the hidden one returns in a quarter of the next, and equals mix")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	EXPECT_GT(Rules.DominanceEarthyPine, Rules.DominanceFruityHerbal, "the test assumes earthy-pine is more dominant than fruity-herbal");
	EXPECT_TRUE(Rules.DominancePepperyCitrus == Rules.DominanceEarthyPine, "the test assumes peppery-citrus and earthy-pine are equal");

	// A seed whose two scent copies are both its strain's family.
	const auto TrueToScent = [&Rules](const FStrainLine& Strain, std::uint64_t Lot, bool bWantMale)
	{
		for (int Index = 0; Index < 1000; ++Index)
		{
			const FPlantGenes Genes = SeedFromStrain(Strain, Rules, SeedIdFor(Lot, Index));
			if (IsMale(Genes) == bWantMale && Genes.Genome.ScentCopies[0] == Strain.Scent && Genes.Genome.ScentCopies[1] == Strain.Scent)
			{
				return Genes;
			}
		}
		EXPECT_TRUE(false, "found a seed true to its strain's scent");
		return SeedFromStrain(Strain, Rules, Lot);
	};

	const FPlantGenes Mother = TrueToScent(Line("QuietNeighbor"), 70, false);
	const FPlantGenes Father = TrueToScent(MalesOf("RentParty"), 71, true);
	EXPECT_TRUE(Mother.Scent == EScent::EarthyPine && Father.Scent == EScent::FruityHerbal, "the parents smell like their strains");
	bool bAllEarthy = true;
	for (int Index = 0; Index < 500; ++Index)
	{
		bAllEarthy = bAllEarthy && SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(72, Index)).Scent == EScent::EarthyPine;
	}
	EXPECT_TRUE(bAllEarthy, "every plant of the first cross smells earthy-pine");

	const FPlantGenes Daughter = FirstCross(Mother, Father.Genome, false, Rules, 73, false);
	const FPlantGenes Son = FirstCross(Mother, Father.Genome, false, Rules, 74, true);
	int Fruity = 0;
	const int Seeds = 4000;
	for (int Index = 0; Index < Seeds; ++Index)
	{
		Fruity += SeedFromCross(Daughter, Son.Genome, false, Rules, SeedIdFor(75, Index)).Scent == EScent::FruityHerbal ? 1 : 0;
	}
	EXPECT_NEAR(100.0 * Fruity / Seeds, 25.0, 2.5, "fruity-herbal comes back in about a quarter of the second cross");

	// Peppery-citrus and earthy-pine are equally dominant: the first cross shows both.
	// No strain on sale is peppery-citrus through and through, so take one and change its scent.
	FStrainLine PepperyLine = Line("RentParty");
	PepperyLine.Scent = PepperyLine.HiddenScent = EScent::PepperyCitrus;
	const FPlantGenes Peppery = TrueToScent(PepperyLine, 76, false);
	const FPlantGenes Earthy = TrueToScent(MalesOf("QuietNeighbor"), 77, true);
	int Counts[ScentCount] = {};
	for (int Index = 0; Index < 2000; ++Index)
	{
		++Counts[static_cast<int>(SeedFromCross(Peppery, Earthy.Genome, false, Rules, SeedIdFor(78, Index)).Scent)];
	}
	EXPECT_NEAR(Counts[static_cast<int>(EScent::PepperyCitrus)], 1000, 100, "about half peppery-citrus");
	EXPECT_NEAR(Counts[static_cast<int>(EScent::EarthyPine)], 1000, 100, "about half earthy-pine");
}

SIM_TEST("genetics: inbreeding locks traits in but costs vigor, and a cross of two strains has hybrid vigor")
{
	const FGeneticsRules& Rules = GeneticsRow("Standard");
	const FPlantGenes Mother = FirstSeed(Line("RentParty"), Rules, 80, false);
	const FPlantGenes Father = FirstSeed(MalesOf("QuietNeighbor"), Rules, 81, true);
	const double ParentVigor = 0.5 * (Express(Mother, Rules).FrameGrowthPerDay + GeneticValue(Father, Rules).FrameGrowthPerDay);

	FStats HybridVigor;
	for (int Index = 0; Index < 400; ++Index)
	{
		HybridVigor.Add(GeneticValue(SeedFromCross(Mother, Father.Genome, false, Rules, SeedIdFor(82, Index)), Rules).FrameGrowthPerDay);
	}
	EXPECT_GT(HybridVigor.Mean(), ParentVigor * 1.08, "the first cross grows clearly faster than its parents");
	const FPlantGenes Hybrid = FirstCross(Mother, Father.Genome, false, Rules, 83, false);
	EXPECT_LT(MatchingShare(Hybrid.Genome, Rules), 0.1, "a first cross of two strains has almost no matching pairs");

	// Six generations of selfing a sex-reversed plant, keeping the best-yielding daughter each time.
	FPlantGenes Current = Hybrid;
	double Stability[7] = { MatchingShare(Hybrid.Genome, Rules) };
	FStats FirstSelfed;
	FStats LastSelfed;
	for (int Generation = 1; Generation <= 6; ++Generation)
	{
		const FPlantGenes Selfer = Current;
		FStats Matching;
		FStats Yield;
		double BestYield = -1.0;
		for (int Index = 0; Index < 60; ++Index)
		{
			const FPlantGenes Child = SeedFromCross(Selfer, Selfer.Genome, true, Rules, SeedIdFor(84 + static_cast<std::uint64_t>(Generation), Index));
			if (IsMale(Child))
			{
				continue;
			}
			const FStrain Expressed = Express(Child, Rules);
			Matching.Add(MatchingShare(Child.Genome, Rules));
			Yield.Add(Expressed.MaxDryYieldGrams);
			if (Expressed.MaxDryYieldGrams > BestYield)
			{
				BestYield = Expressed.MaxDryYieldGrams;
				Current = Child;
			}
		}
		Stability[Generation] = Matching.Mean();
		if (Generation == 1)
		{
			FirstSelfed = Yield;
		}
		LastSelfed = Yield;
	}
	EXPECT_NEAR(Stability[1], 0.5, 0.06, "one round of selfing matches about half the pairs");
	EXPECT_NEAR(Stability[2], 0.75, 0.08, "two rounds about three quarters");
	EXPECT_GT(Stability[6], 0.9, "six rounds lock in more than nine pairs in ten");
	for (int Generation = 1; Generation <= 6; ++Generation)
	{
		EXPECT_GT(Stability[Generation], Stability[Generation - 1] - 0.03, "stability climbs generation by generation: " + std::to_string(Generation));
	}
	EXPECT_LT(LastSelfed.Deviation(), FirstSelfed.Deviation() * 0.5, "the inbred line's plants are far more alike than the first selfed ones");
	EXPECT_GT(LastSelfed.Mean(), FirstSelfed.Mean(), "picking the best each generation pays off");

	// Vigor, averaged over many lines selfed without picking, so chance drift evens out.
	FStats InbredVigor;
	for (int Lineage = 0; Lineage < 40; ++Lineage)
	{
		FPlantGenes Plant = FirstCross(Mother, Father.Genome, false, Rules, 300 + static_cast<std::uint64_t>(Lineage), false);
		for (int Generation = 1; Generation <= 6; ++Generation)
		{
			Plant = FirstCross(Plant, Plant.Genome, true, Rules, 1000 + static_cast<std::uint64_t>(Lineage * 10 + Generation), false);
		}
		InbredVigor.Add(Express(Plant, Rules).FrameGrowthPerDay);
	}
	EXPECT_LT(InbredVigor.Mean(), HybridVigor.Mean() * 0.9, "inbred lines have lost the hybrid's vigor");
}

SIM_TEST("genetics: feminized seeds need breeding on purpose: a sex-reversed female's pollen gives almost only females")
{
	const FGeneticsRules& Demo = GeneticsRow("Demo");
	const FGeneticsRules& Full = GeneticsRow("Standard");
	const FRules& Plant = PlantRules("Standard");
	FPlantGenes Female = FirstSeed(Line("RentParty"), Full, 90, false);
	FPlant State = NewPlant(Plant);
	State.Stage = EStage::Vegetative;
	FPlantGenes DemoFemale = Female;
	EXPECT_TRUE(!ReverseSex(DemoFemale, State, Demo), "the demo has no sex reversal");
	FPlantGenes Male = FirstSeed(MalesOf("RentParty"), Full, 91, true);
	EXPECT_TRUE(!ReverseSex(Male, State, Full), "a male can't be reversed");
	FPlant Flowering = State;
	Flowering.Stage = EStage::Flowering;
	FPlantGenes Late = Female;
	EXPECT_TRUE(!ReverseSex(Late, Flowering, Full), "it has to be done before flowering");
	EXPECT_TRUE(ReverseSex(Female, State, Full), "a female in veg can be reversed with breeding on");
	EXPECT_TRUE(!ShowsPollenSacs(Female, State), "no pollen sacs until she flowers");

	Flowering.FlowerProgress = Full.PollenFromFlowerProgress;
	EXPECT_TRUE(ShowsPollenSacs(Female, Flowering) && ShedsPollen(Female, Flowering, Full), "a reversed female sheds pollen in flower");
	EXPECT_TRUE(Pollinate(Female, Flowering, Female, Flowering, Full), "she can seed herself");
	int Females = 0;
	const int Seeds = 2000;
	for (int Index = 0; Index < Seeds; ++Index)
	{
		Females += IsMale(SeedFromSeededPlant(Female, Full, SeedIdFor(92, Index))) ? 0 : 1;
	}
	EXPECT_NEAR(100.0 * Females / Seeds, Full.FeminizedFemaleChancePercent, 1.5, "her seeds are feminized");
}

// ---------------------------------------------------------------------------
// Safety

SIM_TEST("genetics: every female plant's numbers pass the strain checks, under every genetics row, for thousands of seeds and crosses")
{
	for (const std::string& RulesName : Genetics().RulesOrder)
	{
		const FGeneticsRules& Rules = Genetics().RulesRow(RulesName);
		int Problems = 0;
		int Checked = 0;
		const auto Count = [&Problems](const char*, const char*) { ++Problems; };
		std::vector<FPlantGenes> Parents;
		for (const std::string& Name : Plants().StrainOrder)
		{
			FStrainLine Strain = Line(Name.c_str());
			Strain.FemaleChancePercent = 50.f;
			for (int Index = 0; Index < 500; ++Index)
			{
				const FPlantGenes Genes = SeedFromStrain(Strain, Rules, SeedIdFor(100, Index));
				ValidateStrain(GeneticValue(Genes, Rules), Count);
				++Checked;
				if (Index < 4)
				{
					Parents.push_back(Genes);
				}
			}
		}
		for (size_t Mother = 0; Mother < Parents.size(); ++Mother)
		{
			for (size_t Father = 0; Father < Parents.size(); ++Father)
			{
				for (int Index = 0; Index < 8; ++Index)
				{
					FPlantGenes Child = SeedFromCross(Parents[Mother], Parents[Father].Genome, false, Rules, SeedIdFor(Mother * 100 + Father, Index));
					ValidateStrain(GeneticValue(Child, Rules), Count);
					Child.bSeeded = true;
					Child.PollinatedAtProgress = 0.f;
					ValidateStrain(GeneticValue(Child, Rules), Count);
					Checked += 2;
				}
			}
		}
		EXPECT_TRUE(Problems == 0, RulesName + ": " + std::to_string(Problems) + " problems in " + std::to_string(Checked) + " plants");
	}
}

SIM_TEST("genetics: empty or extreme rules can't crash the model or produce broken numbers")
{
	FGeneticsRules Zero;
	Zero.bStrainGenetics = true;
	FGeneticsRules Wild = GeneticsRow("Standard");
	for (const FTraitColumns& Trait : TraitColumns)
	{
		Wild.*(Trait.Spread) = 1.f;
	}
	Wild.PhenotypeNoise = 0.5f;
	Wild.InbreedingVigorLoss = 1.f;
	const FGeneticsRules* Cases[] = { &Zero, &Wild };
	for (const FGeneticsRules* Rules : Cases)
	{
		for (const std::string& Name : Plants().StrainOrder)
		{
			FPlantGenes Genes = SeedFromStrain(Line(Name.c_str()), *Rules, 5);
			FPlantGenes Child = SeedFromCross(Genes, Genes.Genome, true, *Rules, 6);
			FPlantGenes Clone = TakeClone(Child, *Rules);
			RestMother(Child, *Rules, 1e6f);
			Clone.bSeeded = true;
			Clone.PollinatedAtProgress = 5.f;
			EXPECT_TRUE(!AnyBroken(Express(Genes, *Rules)) && !AnyBroken(Express(Child, *Rules)) && !AnyBroken(Express(Clone, *Rules)),
				Name + ": finite numbers with odd rules");
			const float Stable = MatchingShare(Child.Genome, *Rules);
			EXPECT_TRUE(Stable >= 0.f && Stable <= 1.f, Name + ": stability stays between 0 and 1");
		}
	}
	FPlantGenes Empty;
	Empty.bHasGenome = true;
	EXPECT_TRUE(!AnyBroken(Express(Empty, GeneticsRow("Demo"))), "an all-zero genome gives finite numbers");
	FPlant Nothing;
	EXPECT_TRUE(SeedCount(Empty, Nothing, GeneticsRow("Demo")) == 0, "an empty plant gives no seeds");

	int Problems = 0;
	FGeneticsRules Broken = GeneticsRow("Demo");
	Broken.bStrainGenetics = false;
	Broken.bPlayerBreeding = true;
	Broken.MaxDryYieldGramsSpread = 3.f;
	ValidateGeneticsRules(Broken, [&Problems](const char*, const char*) { ++Problems; });
	EXPECT_TRUE(Problems == 2, "the rules check catches breeding without genetics and a spread typed too big");
}

SIM_TEST("genetics: breeding 20,000 seeds and crosses takes well under a second")
{
	const FGeneticsRules& Rules = GeneticsRow("Standard");
	const auto Start = std::chrono::steady_clock::now();
	FPlantGenes Mother = SeedFromStrain(Line("RentParty"), Rules, 1);
	float Total = 0.f;
	for (int Index = 0; Index < 10000; ++Index)
	{
		const FPlantGenes Seed = SeedFromStrain(Line("Bagseed"), Rules, SeedIdFor(200, Index));
		const FPlantGenes Child = SeedFromCross(Mother, Seed.Genome, false, Rules, SeedIdFor(201, Index));
		Total += Express(Seed, Rules).PotencyPercent + Express(Child, Rules).PotencyPercent;
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	EXPECT_TRUE(std::isfinite(Total), "the numbers stay finite");
	EXPECT_SECONDS(Seconds, 0.5, "20,000 seeds and crosses, in seconds");
}

// ---------------------------------------------------------------------------
// Broken nights (docs/proposals/broken-nights.md)
// ---------------------------------------------------------------------------

namespace
{
	struct FNightCrop
	{
		FPot Pot;
		FHarvestResult Harvest;
		int Seeds = 0;
		int GrewAtFlowerHour = -1;
		int OpenedAtFlowerHour = -1;
		int LastCheckFlowerHour = -1; // the flowering hour of the last lamp check
		int BrokenNights = 0;         // how many broken nights the plant signalled
		float SeededAtProgress = -1.f;
	};

	// Grows a seed to ripe with the standard care, except that on the first BrokenNights nights
	// of flowering the lamp is switched on for one hour in the middle of the dark. With bPick,
	// the grower picks male flowers off the hour they show.
	FNightCrop GrowWithLampChecks(const FPlantGenes& Genes, const FGeneticsRules& GeneticsRules, const FRules& Rules, int BrokenNights, bool bPick = false)
	{
		FNightCrop Crop;
		Crop.Pot = Plant(Genes, Rules);
		FPot& Pot = Crop.Pot;
		const int Limit = CropHours(Express(Genes, GeneticsRules), Rules) * 2;
		int FlowerHour = 0;
		for (int Hour = 0; Hour < Limit && Pot.Plant.Stage != EStage::Ripe && Pot.Plant.Stage != EStage::Dead; ++Hour)
		{
			const FStrain Strain = Express(Pot.Genes, GeneticsRules);
			FLight Light = TendHour(Pot.Plant, Strain, Rules, Pot.LightHours, Pot.Hour);
			const bool bFlowering = Pot.Plant.Stage == EStage::Flowering;
			if (bFlowering && FlowerHour / HoursPerDay < BrokenNights && Pot.Hour % HoursPerDay == 18)
			{
				Light = LightAtCanopy(FullLamp, true, FullLamp.BestDistanceCm);
				Crop.LastCheckFlowerHour = FlowerHour + 1;
			}
			const std::uint32_t Events = AdvanceGameHour(Pot.Plant, Strain, Rules, Light);
			Crop.BrokenNights += Events & Event::NightBroken ? 1 : 0;
			if (Events & Event::GrewMaleFlowers)
			{
				Crop.GrewAtFlowerHour = Crop.GrewAtFlowerHour < 0 ? FlowerHour + 1 : Crop.GrewAtFlowerHour;
				if (bPick)
				{
					PickMaleFlowers(Pot.Plant);
				}
			}
			if (Events & Event::MaleFlowersOpened)
			{
				Crop.OpenedAtFlowerHour = FlowerHour + 1;
			}
			if (SelfSeed(Pot.Genes, Pot.Plant, GeneticsRules))
			{
				Crop.SeededAtProgress = Pot.Genes.PollinatedAtProgress;
			}
			FlowerHour += bFlowering ? 1 : 0;
			++Pot.Hour;
		}
		Crop.Harvest = HarvestPot(Pot, GeneticsRules, Rules);
		Crop.Seeds = SeedCount(Pot.Genes, Pot.Plant, GeneticsRules);
		return Crop;
	}
}

SIM_TEST("genetics: a female whose male flowers have opened seeds herself, and her seeds are feminized")
{
	const FGeneticsRules& Rules = GeneticsRow("Demo");
	const FRules& Plant = PlantRules("Demo");
	const FPlantGenes Female = FirstSeed(Line("RentParty"), Rules, 43, false);

	FPlant Closed = NewPlant(Plant);
	Closed.Stage = EStage::Flowering;
	Closed.FlowerProgress = 0.4f;
	Closed.bMaleFlowers = true;
	Closed.MaleFlowersOpen = 0.5f;
	FPlant Open = Closed;
	Open.MaleFlowersOpen = 1.f;

	FPlantGenes Mother = Female;
	EXPECT_TRUE(!ShedsPollen(Mother, Closed, Rules) && !SelfSeed(Mother, Closed, Rules), "closed male flowers shed nothing");
	EXPECT_TRUE(!Mother.bSeeded, "so the plant isn't seeded yet");
	EXPECT_TRUE(ShedsPollen(Mother, Open, Rules), "open ones shed pollen");
	EXPECT_TRUE(!ShowsPollenSacs(Mother, Open), "though she is no male: a few male flowers, not a plant of sacs");

	FPlantGenes Neighbor = FirstSeed(Line("QuietNeighbor"), Rules, 44, false);
	EXPECT_TRUE(Pollinate(Neighbor, Closed, Mother, Open, Rules), "her pollen seeds a flowering female next to her");
	EXPECT_TRUE(Neighbor.bFatherSexReversed, "with pollen a female made");

	EXPECT_TRUE(SelfSeed(Mother, Open, Rules), "and she seeds herself");
	EXPECT_TRUE(Mother.bSeeded && Mother.bFatherSexReversed, "with pollen a female made");
	EXPECT_NEAR(Mother.PollinatedAtProgress, 0.4, 1e-6, "she remembers when");
	EXPECT_TRUE(std::memcmp(&Mother.Father.Copies, &Mother.Genome.Copies, sizeof(Mother.Genome.Copies)) == 0, "and the father's genes are her own");
	EXPECT_TRUE(!SelfSeed(Mother, Open, Rules), "it only happens once");
	EXPECT_LT(Express(Mother, Rules).BudGrowthShare, 1.f, "from then on part of her growth goes into seeds");

	int Females = 0;
	const int Seeds = 2000;
	for (int Index = 0; Index < Seeds; ++Index)
	{
		Females += IsMale(SeedFromSeededPlant(Mother, Rules, SeedIdFor(93, Index))) ? 0 : 1;
	}
	EXPECT_NEAR(100.0 * Females / Seeds, Rules.FeminizedFemaleChancePercent, 1.5, "her seeds are female as often as feminized seed");

	// A sprayed female sheds from her sacs late in flowering. Open male flowers shed before that.
	FGeneticsRules LatePollen = Rules;
	LatePollen.PollenFromFlowerProgress = 0.9f;
	FPlantGenes Sprayed = Female;
	Sprayed.bSexReversed = true;
	EXPECT_TRUE(ShowsPollenSacs(Sprayed, Closed) && !ShedsPollen(Sprayed, Closed, LatePollen), "a sprayed female's sacs aren't shedding yet");
	EXPECT_TRUE(ShedsPollen(Sprayed, Open, LatePollen), "but her open male flowers are");

	FPlantGenes Male = FirstSeed(MalesOf("RentParty"), Rules, 45, true);
	EXPECT_TRUE(!SelfSeed(Male, Open, Rules) && !Male.bSeeded, "a male can't seed himself");
	FPlantGenes NoGenes = Female;
	NoGenes.bHasGenome = false;
	EXPECT_TRUE(!SelfSeed(NoGenes, Open, Rules) && !NoGenes.bSeeded, "with genetics off there are no seeded buds");
	FPlant Ripe = Open;
	Ripe.Stage = EStage::Ripe;
	Ripe.FlowerProgress = 1.f;
	FPlantGenes Late = Female;
	EXPECT_TRUE(!SelfSeed(Late, Ripe, Rules), "a ripe plant is past seeding");
	FPlantGenes Taken = Female;
	Taken.bSeeded = true;
	Taken.PollinatedAtProgress = 0.1f;
	EXPECT_TRUE(!SelfSeed(Taken, Open, Rules) && Taken.PollinatedAtProgress == 0.1f, "the first pollen wins");
}

SIM_TEST("genetics: broken nights cost weight and strength, and a fixed timer or picked flowers save the crop")
{
	for (const char* Row : { "Standard", "Demo" })
	{
		const FGeneticsRules& Rules = GeneticsRow(Row);
		const FRules& Plant = PlantRules(Row);
		for (const char* Name : { "QuietNeighbor", "RentParty", "Bagseed" })
		{
			const std::string What = std::string(Name) + " on the " + Row + " row";
			const FPlantGenes Genes = FirstSeed(Line(Name), Rules, 7, false);
			const float Gain = BrokenNightGain(Express(Genes, Rules), Plant);
			EXPECT_GT(Gain, 0.f, "the rule is on for " + What);
			const int NightsNeeded = static_cast<int>(std::ceil(1.f / Gain - 1e-4f));

			const FNightCrop Clean = GrowWithLampChecks(Genes, Rules, Plant, 0);
			EXPECT_TRUE(Clean.Harvest.bHarvested && Clean.Seeds == 0 && !Clean.Pot.Genes.bSeeded, "an unbroken crop has no seeds, " + What);
			EXPECT_TRUE(Clean.Pot.Plant.NightTrouble == 0.f && !Clean.Pot.Plant.bMaleFlowers, "and no night trouble, " + What);

			if (NightsNeeded > 1)
			{
				const FNightCrop Slip = GrowWithLampChecks(Genes, Rules, Plant, NightsNeeded - 1);
				EXPECT_TRUE(!Slip.Pot.Genes.bSeeded && Slip.GrewAtFlowerHour < 0, "one broken night too few grows no male flowers, " + What);
				EXPECT_TRUE(Slip.Harvest.Grams == Clean.Harvest.Grams && Slip.Harvest.PotencyPercent == Clean.Harvest.PotencyPercent,
					"and that crop weighs and tests the same, " + What);
			}

			const FNightCrop Broken = GrowWithLampChecks(Genes, Rules, Plant, NightsNeeded);
			EXPECT_NEAR(Broken.BrokenNights, NightsNeeded, 0, "every night with a lamp check is a broken night, " + What);
			EXPECT_TRUE(Broken.GrewAtFlowerHour > Broken.LastCheckFlowerHour && Broken.GrewAtFlowerHour < Broken.LastCheckFlowerHour + HoursPerDay,
				"male flowers show within a day of the last lamp check, " + What);
			EXPECT_NEAR(Broken.OpenedAtFlowerHour - Broken.GrewAtFlowerHour, Plant.MaleFlowersOpenGameDays * HoursPerDay, 0,
				"the player gets the table's time to pick them off, " + What);
			EXPECT_TRUE(Broken.Pot.Genes.bSeeded && Broken.Pot.Genes.bFatherSexReversed, "left alone they seed the plant, " + What);
			EXPECT_LT(Broken.Harvest.Grams, Clean.Harvest.Grams * 0.95f, "which makes the crop lighter, " + What);
			EXPECT_LT(Broken.Harvest.PotencyPercent, Clean.Harvest.PotencyPercent * 0.97f, "and weaker, " + What);
			EXPECT_GT(Broken.Seeds, 0, "and full of seeds, " + What);
			std::printf("    %s: %d broken night%s, seeded %.0f%% of the way through flowering: %.1f g and %.1f%% against %.1f g and %.1f%%, %d seeds\n",
				What.c_str(), NightsNeeded, NightsNeeded == 1 ? "" : "s", 100.f * Broken.SeededAtProgress, Broken.Harvest.Grams,
				Broken.Harvest.PotencyPercent, Clean.Harvest.Grams, Clean.Harvest.PotencyPercent, Broken.Seeds);

			const FNightCrop Picked = GrowWithLampChecks(Genes, Rules, Plant, NightsNeeded, true);
			EXPECT_TRUE(Picked.GrewAtFlowerHour > 0 && !Picked.Pot.Genes.bSeeded && Picked.Seeds == 0, "picked off and the timer fixed, there are no seeds, " + What);
			EXPECT_TRUE(Picked.Harvest.Grams == Clean.Harvest.Grams && Picked.Harvest.PotencyPercent == Clean.Harvest.PotencyPercent,
				"and the crop is whole, " + What);
		}
	}
}
