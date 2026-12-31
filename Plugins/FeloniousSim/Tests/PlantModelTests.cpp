// Automated tests for the plant model. They read the real data tables in
// Data/Growing, so they also check that the tuned numbers still make a playable plant.
// Run them with: bash Tools/test-sim.sh
//
// Most tests compare two runs (good care against bad care) rather than checking an
// exact number, so retuning the data tables doesn't break them unless the rules
// themselves stop making sense.

#include "PlantData.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Growing/PlantModelColumns.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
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

	const SimTest::FPlantData& Data()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	const FStrain& StrainRow(const char* Name)
	{
		EXPECT_TRUE(Data().Strains.count(Name) == 1, std::string("strain row missing: ") + Name);
		return Data().Strain(Name);
	}

	const FRules& RulesRow(const char* Name)
	{
		EXPECT_TRUE(Data().Rules.count(Name) == 1, std::string("rules row missing: ") + Name);
		return Data().RulesRow(Name);
	}

	// Test lamps, matching the lamp rows planned for DT_Equipment.
	const FLamp StarterLamp{ 0.35f, 40.f, 25.f }; // Glowcrate GC-75
	const FLamp UpgradeLamp{ 0.65f, 45.f, 30.f }; // Sunpeddler SP-100
	const FLamp FullLamp{ 1.0f, 45.f, 30.f };     // full light, to test the best case

	// How a test grower looks after a plant.
	struct FGrower
	{
		bool bWaters = true;
		float WaterBelow = 0.35f;  // waters when the pot drops below this
		float WaterShare = 0.8f;   // share of a pot one watering pours
		int WaterEveryHours = 0;   // above 0: waters on a fixed clock instead, wet or not

		bool bFeeds = true;
		float FeedBelow = 0.35f;
		float FeedAmount = 0.3f;

		FLamp Lamp = FullLamp;
		bool bLampAtBestDistance = true;     // raises the lamp as the plant grows...
		float CeilingAboveSoilCm = 1000.f;   // ...up to the ceiling
		float LampHeightAboveSoilCm = 0.f;   // used when the lamp hangs at a fixed height
		int LightHours = 18;               // lamp hours per in-game day
		bool bShortDaysWhenReady = true;   // switches to 12 hours once a photoperiod plant is ready to flower
	};

	struct FRun
	{
		FPlant Plant;
		int GameHours = 0;
		std::uint32_t Events = 0;
		float MinHealth = 1.f;
		float MaxStress = 0.f;
		float MaxTipBurn = 0.f;
		float MaxDroop = 0.f;
		bool bSawNaN = false;
	};

	bool AnyNaN(const FPlant& Plant)
	{
		const float Values[] = { Plant.AgeHours, Plant.Frame, Plant.BudGrams, Plant.FlowerProgress, Plant.Water,
			Plant.RootWetness, Plant.Feed, Plant.Health, Plant.Stress, Plant.TipBurn, Plant.Legginess };
		for (float Value : Values)
		{
			if (!std::isfinite(Value))
			{
				return true;
			}
		}
		return false;
	}

	std::uint32_t TendOneHour(FPlant& Plant, const FStrain& Strain, const FRules& Rules, FGrower& Grower, int Hour)
	{
		if (Grower.bWaters)
		{
			const bool bTime = Grower.WaterEveryHours > 0 ? Hour % Grower.WaterEveryHours == 0 : Plant.Water < Grower.WaterBelow;
			if (bTime)
			{
				Water(Plant, Rules, Grower.WaterShare);
			}
		}
		if (Grower.bFeeds && Plant.Stage != EStage::Seed && Plant.Feed < Grower.FeedBelow)
		{
			Feed(Plant, Grower.FeedAmount);
		}
		if (Grower.bShortDaysWhenReady && Strain.FloweringType == EFloweringType::Photoperiod
			&& Plant.Stage == EStage::Vegetative && Plant.StageHours >= Strain.VegDays * HoursPerDay)
		{
			Grower.LightHours = 12;
		}
		const bool bLampOn = Hour % HoursPerDay < Grower.LightHours;
		const float PlantHeight = HeightCm(Plant, Strain, Rules);
		const float LampHeight = Grower.bLampAtBestDistance
			? std::fmin(PlantHeight + Grower.Lamp.BestDistanceCm, Grower.CeilingAboveSoilCm)
			: Grower.LampHeightAboveSoilCm;
		const float Distance = LampHeight - PlantHeight;
		return AdvanceGameHour(Plant, Strain, Rules, LightAtCanopy(Grower.Lamp, bLampOn, Distance));
	}

	FRun Grow(const FStrain& Strain, const FRules& Rules, FGrower Grower, int MaxGameHours,
		const std::function<bool(const FPlant&)>& StopWhen = nullptr)
	{
		FRun Run;
		Run.Plant = NewPlant(Rules);
		for (int Hour = 0; Hour < MaxGameHours; ++Hour)
		{
			if (StopWhen && StopWhen(Run.Plant))
			{
				break;
			}
			Run.Events |= TendOneHour(Run.Plant, Strain, Rules, Grower, Hour);
			++Run.GameHours;
			Run.MinHealth = std::fmin(Run.MinHealth, Run.Plant.Health);
			Run.MaxStress = std::fmax(Run.MaxStress, Run.Plant.Stress);
			Run.MaxTipBurn = std::fmax(Run.MaxTipBurn, Run.Plant.TipBurn);
			Run.MaxDroop = std::fmax(Run.MaxDroop, LookOf(Run.Plant, Strain, Rules).Droop);
			Run.bSawNaN = Run.bSawNaN || AnyNaN(Run.Plant);
		}
		return Run;
	}

	bool IsRipe(const FPlant& Plant)
	{
		return Plant.Stage == EStage::Ripe || Plant.Stage == EStage::Dead;
	}

	int Days(float GameDays)
	{
		return static_cast<int>(GameDays * HoursPerDay);
	}

	// Biological days from planting to ripe with the shortest veg.
	float DaysToRipe(const FStrain& Strain)
	{
		return Strain.GerminationDays + Strain.SeedlingDays + Strain.VegDays + Strain.FloweringDays;
	}

	// Game hours a crop has to reach ripe, with room to spare.
	int CropHours(const FStrain& Strain, const FRules& Rules)
	{
		return Days(DaysToRipe(Strain) / Rules.BiologySpeed * 1.5f + 3.f);
	}

	// Dries a batch at a steady speed until it is dry, then jars and cures it, burping once a game day.
	FBatch DryAndCure(FBatch Batch, const FRules& Rules, float DryingSpeed, float CureBioDays)
	{
		int Guard = 0;
		while (Batch.DryProgress < 1.f && Guard++ < 100000)
		{
			AdvanceBatchGameHour(Batch, Rules, DryingSpeed);
		}
		MoveToJar(Batch, Rules);
		const int CureHours = static_cast<int>(std::ceil(CureBioDays * HoursPerDay / Rules.BiologySpeed));
		for (int Hour = 0; Hour < CureHours; ++Hour)
		{
			if (Hour % HoursPerDay == 0)
			{
				Burp(Batch, Rules);
			}
			AdvanceBatchGameHour(Batch, Rules, 1.f);
		}
		return Batch;
	}

	FBatch HarvestOrFail(const FPlant& Plant, const FStrain& Strain, const FRules& Rules)
	{
		FBatch Batch;
		EXPECT_TRUE(Harvest(Plant, Strain, Rules, Rules.DefaultTrimQuality, Batch), "the plant could be harvested");
		return Batch;
	}

	const char* GradeName(EGrade Grade)
	{
		switch (Grade)
		{
		case EGrade::Exotic: return "Exotic";
		case EGrade::Loud: return "Loud";
		case EGrade::Good: return "Good";
		case EGrade::Mids: return "Mids";
		case EGrade::Shake: return "Shake";
		}
		return "?";
	}

	// Every number of a plant, so a test can check that a call changed nothing at all.
	// A number that isn't real never equals anything, so a broken one shows as a change.
	std::vector<float> Numbers(const FPlant& Plant)
	{
		std::vector<float> Out = { static_cast<float>(Plant.Stage), Plant.AgeHours, Plant.StageHours, Plant.Frame,
			Plant.BudGrams, Plant.FlowerProgress, Plant.Water, Plant.RootWetness, Plant.Feed, Plant.Health,
			Plant.Stress, Plant.TipBurn, Plant.Legginess, Plant.GrowthHours, Plant.LastWaterScore,
			Plant.LastFeedScore, Plant.LastDailyLight, Plant.FlowerStatHours, Plant.FlowerCareSum,
			Plant.FlowerStressSum, Plant.FlowerLightSum, static_cast<float>(Plant.LightHistoryNext),
			static_cast<float>(Plant.LightHoursRecorded) };
		Out.insert(Out.end(), std::begin(Plant.LightHistory), std::end(Plant.LightHistory));
		return Out;
	}

	std::vector<float> Numbers(const FBatch& Batch)
	{
		return { static_cast<float>(Batch.Stage), Batch.DryGrams, Batch.Moisture, Batch.PotencyPercent, Batch.Care,
			Batch.AromaPotential, Batch.Consistency, Batch.TrimQuality, Batch.DryingHours, Batch.DryProgress,
			Batch.DaysToDry, Batch.DrySmoothnessScore, Batch.AromaKeep, Batch.MoldDays, Batch.CureHours };
	}

	bool AllReal(const std::vector<float>& Values)
	{
		for (float Value : Values)
		{
			if (!std::isfinite(Value))
			{
				return false;
			}
		}
		return true;
	}

	// The numbers a buggy Blueprint, a bad float or a modified client could send.
	const float NotReal[] = { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
		-std::numeric_limits<float>::infinity() };

	std::string NameOf(float Value)
	{
		return std::isnan(Value) ? "not-a-number" : (Value > 0.f ? "infinity" : "minus infinity");
	}

	std::string ReadFile(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the plant data tables load with every column present, spelled right and in range")
{
	for (const std::string& Problem : Data().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(!Data().Strains.empty(), "DT_PlantStrains has rows");
	EXPECT_TRUE(Data().Rules.count("VersionOne") == 1, "DT_PlantRules has a VersionOne row");
	EXPECT_TRUE(Data().Rules.count("Demo") == 1, "DT_PlantRules has a Demo row");
}

SIM_TEST("the Unreal row structs list exactly the columns the model reads")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Header = ReadFile(Folder + "/Public/Growing/PlantDataRows.h");
	const std::string Source = ReadFile(Folder + "/Private/Growing/PlantDataRows.cpp");
	EXPECT_TRUE(!Header.empty(), "PlantDataRows.h can be read");
	EXPECT_TRUE(!Source.empty(), "PlantDataRows.cpp can be read");

	const auto StructBody = [&Header](const std::string& Name)
	{
		const size_t Start = Header.find("struct FELONIOUSSIM_API " + Name);
		const size_t End = Header.find("};", Start);
		return Start == std::string::npos ? std::string() : Header.substr(Start, End - Start);
	};
	const std::string StrainRow = StructBody("FPlantStrainRow");
	const std::string RulesRow = StructBody("FPlantRulesRow");
	EXPECT_TRUE(!StrainRow.empty(), "FPlantStrainRow is in PlantDataRows.h");
	EXPECT_TRUE(!RulesRow.empty(), "FPlantRulesRow is in PlantDataRows.h");

	const auto CountFloats = [](const std::string& Body)
	{
		const std::regex Property(R"(UPROPERTY\([^)]*\)\s*float\s+\w+)");
		return static_cast<int>(std::distance(std::sregex_iterator(Body.begin(), Body.end(), Property), std::sregex_iterator()));
	};
	const auto Check = [&Source](const std::string& Body, const char* Column, const char* RowName)
	{
		const std::regex Property(std::string(R"(UPROPERTY\([^)]*\)\s*float\s+)") + Column + R"(\s*=)");
		EXPECT_TRUE(std::regex_search(Body, Property), std::string(RowName) + " has no float property " + Column);
		const std::string Copy = std::string("Out.") + Column + " = " + Column + ";";
		EXPECT_TRUE(Source.find(Copy) != std::string::npos, std::string("PlantDataRows.cpp doesn't copy ") + Column + " (expected: " + Copy + ")");
	};

	int StrainColumns = 0;
	for (const auto& Column : StrainNumberColumns)
	{
		Check(StrainRow, Column.Name, "FPlantStrainRow");
		++StrainColumns;
	}
	int RulesColumns = 0;
	for (const auto& Column : RulesNumberColumns)
	{
		Check(RulesRow, Column.Name, "FPlantRulesRow");
		++RulesColumns;
	}
	EXPECT_TRUE(CountFloats(StrainRow) == StrainColumns, "FPlantStrainRow has a float the model doesn't list (add it to PlantModelColumns.h)");
	EXPECT_TRUE(CountFloats(RulesRow) == RulesColumns, "FPlantRulesRow has a float the model doesn't list (add it to PlantModelColumns.h)");
	for (const char* Column : StrainTextColumns)
	{
		EXPECT_TRUE(StrainRow.find(std::string(" ") + Column + ";") != std::string::npos
			|| StrainRow.find(std::string(" ") + Column + " =") != std::string::npos,
			std::string("FPlantStrainRow has no property ") + Column);
	}
}

// ---------------------------------------------------------------------------
// Growing from seed to ripe

SIM_TEST("every strain grows from seed to ripe through every stage with good care, under every rules row")
{
	for (const std::string& RulesName : Data().RulesOrder)
	{
		const FRules& Rules = Data().RulesRow(RulesName);
		for (const std::string& StrainName : Data().StrainOrder)
		{
			const FStrain& Strain = Data().Strain(StrainName);
			const std::string Where = StrainName + " on " + RulesName;

			FPlant Plant = NewPlant(Rules);
			FGrower Grower;
			EStage Last = Plant.Stage;
			int Changes = 0;
			bool bInOrder = true;
			int Hour = 0;
			for (; Hour < CropHours(Strain, Rules) && Plant.Stage != EStage::Ripe && Plant.Stage != EStage::Dead; ++Hour)
			{
				TendOneHour(Plant, Strain, Rules, Grower, Hour);
				if (Plant.Stage != Last)
				{
					bInOrder = bInOrder && static_cast<int>(Plant.Stage) == static_cast<int>(Last) + 1;
					Last = Plant.Stage;
					++Changes;
				}
			}
			EXPECT_TRUE(Plant.Stage == EStage::Ripe, Where + " reached ripe");
			EXPECT_TRUE(bInOrder && Changes == 4, Where + " went seed, seedling, vegetative, flowering, ripe in order");
			EXPECT_GT(Plant.Health, 0.9f, Where + " health at ripe");

			// The crop takes the biological days the strain lists, sped up by the biology speed,
			// plus at most a game day for a photoperiod plant to notice short days.
			const float GameDays = static_cast<float>(Hour) / HoursPerDay;
			const float Expected = DaysToRipe(Strain) / Rules.BiologySpeed;
			EXPECT_GE(GameDays, Expected - 0.1f, Where + " game days to ripe");
			EXPECT_LE(GameDays, Expected + 1.2f, Where + " game days to ripe");
		}
	}
}

SIM_TEST("version one: Short Notice is ready in about three and a half game days, before the day 7 rent")
{
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRules& Rules = RulesRow("VersionOne");
	FGrower Grower;
	Grower.Lamp = StarterLamp;
	Grower.LightHours = 24; // version one has no light switch
	const FRun Run = Grow(Strain, Rules, Grower, Days(14), IsRipe);
	const float GameDays = static_cast<float>(Run.GameHours) / HoursPerDay;
	std::printf("    Short Notice on VersionOne: ripe on game day %.2f\n", GameDays);
	EXPECT_TRUE(Run.Plant.Stage == EStage::Ripe, "ripe");
	EXPECT_GE(GameDays, 3.f, "game days to ripe");
	EXPECT_LE(GameDays, 4.f, "game days to ripe");
}

SIM_TEST("version one: a well-kept first plant gives about 19 g, the weight the demo's prices were set for; neglect costs a lot of it")
{
	// Data/README.md (the economy numbers) assumes about 19 g from a well-kept
	// Short Notice under the starter lamp, so the first rent is tight but payable.
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRules& Rules = RulesRow("VersionOne");
	FGrower Kept;
	Kept.Lamp = StarterLamp;
	Kept.LightHours = 24;
	FGrower Neglected = Kept;
	Neglected.WaterBelow = 0.12f;                  // waters only once the leaves hang
	Neglected.bLampAtBestDistance = false;         // and never lowers the lamp
	Neglected.LampHeightAboveSoilCm = 90.f;
	FGrower Upgraded = Kept;
	Upgraded.Lamp = UpgradeLamp;
	// Weight on the scale: version one's harvest comes off dry, ready to bag.
	const auto ScaleGrams = [&](const FGrower& Grower)
	{
		const FRun Run = Grow(Strain, Rules, Grower, Days(14), IsRipe);
		return GradeBatch(HarvestOrFail(Run.Plant, Strain, Rules), Rules).WeightGrams;
	};
	const float KeptGrams = ScaleGrams(Kept);
	const float NeglectedGrams = ScaleGrams(Neglected);
	const float UpgradedGrams = ScaleGrams(Upgraded);
	std::printf("    well kept %.1f g, neglected %.1f g, with the upgrade lamp %.1f g\n", KeptGrams, NeglectedGrams, UpgradedGrams);
	EXPECT_GE(KeptGrams, 17.f, "grams from a well-kept plant");
	EXPECT_LE(KeptGrams, 22.f, "grams from a well-kept plant");
	EXPECT_LT(NeglectedGrams, 0.65f * KeptGrams, "grams from a neglected plant");
	EXPECT_GT(UpgradedGrams, 1.3f * KeptGrams, "grams with the upgrade lamp");
}

SIM_TEST("version one runs on water and light alone: an unfed plant does as well as a fed one")
{
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRules& Rules = RulesRow("VersionOne");
	FGrower Fed;
	Fed.Lamp = StarterLamp;
	FGrower Unfed = Fed;
	Unfed.bFeeds = false;
	const FRun A = Grow(Strain, Rules, Fed, Days(14), IsRipe);
	const FRun B = Grow(Strain, Rules, Unfed, Days(14), IsRipe);
	EXPECT_NEAR(B.Plant.BudGrams, A.Plant.BudGrams, 0.01f, "bud grams fed and unfed");
	EXPECT_LT(B.Plant.Stress, 0.01f, "stress of the unfed plant");
}

SIM_TEST("version one: the plant looks different every in-game day until it is ready")
{
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRules& Rules = RulesRow("VersionOne");
	FGrower Grower;
	Grower.Lamp = StarterLamp;
	Grower.LightHours = 24;
	FPlant Plant = NewPlant(Rules);
	FLook Yesterday = LookOf(Plant, Strain, Rules);
	int Hour = 0;
	for (int Day = 1; Plant.Stage != EStage::Ripe && Day < 10; ++Day)
	{
		for (int Step = 0; Step < HoursPerDay; ++Step, ++Hour)
		{
			TendOneHour(Plant, Strain, Rules, Grower, Hour);
		}
		const FLook Today = LookOf(Plant, Strain, Rules);
		const bool bChanged = Today.Stage != Yesterday.Stage
			|| std::fabs(Today.HeightCm - Yesterday.HeightCm) > 2.f
			|| std::fabs(Today.BudFill - Yesterday.BudFill) > 0.02f;
		EXPECT_TRUE(bChanged, "the plant changed visibly on game day " + std::to_string(Day));
		Yesterday = Today;
	}
}

// ---------------------------------------------------------------------------
// Quality from good and bad care

SIM_TEST("a well-kept plant, dried and cured, makes Good or better; the starter lamp still makes a sellable bag")
{
	const FRules& Rules = RulesRow("Demo");
	for (const std::string& StrainName : Data().StrainOrder)
	{
		const FStrain& Strain = Data().Strain(StrainName);
		for (const FLamp& Lamp : { FullLamp, UpgradeLamp, StarterLamp })
		{
			FGrower Grower;
			Grower.Lamp = Lamp;
			const FRun Run = Grow(Strain, Rules, Grower, CropHours(Strain, Rules), IsRipe);
			const FBatch Batch = DryAndCure(HarvestOrFail(Run.Plant, Strain, Rules), Rules, 1.f, 14.f);
			const FQuality Quality = GradeBatch(Batch, Rules);
			std::printf("    %-13s lamp %.2f: %5.1f g dry, %4.1f%% THC, overall %4.1f %s\n", StrainName.c_str(),
				Lamp.LightOutput, Batch.DryGrams, Quality.PotencyPercent, Quality.Overall, GradeName(Quality.Grade));
			EXPECT_TRUE(Quality.bReadyToSell, StrainName + " is ready to sell");
			EXPECT_GE(Quality.Safety, 99.f, StrainName + " safety with good drying");
			if (Lamp.LightOutput >= 1.f)
			{
				EXPECT_TRUE(Quality.Grade >= EGrade::Good, StrainName + " in full light grades Good or better");
				EXPECT_GE(Batch.DryGrams, 0.6f * Strain.MaxDryYieldGrams, StrainName + " yield in full light");
				EXPECT_LE(Batch.DryGrams, 1.0f * Strain.MaxDryYieldGrams, StrainName + " yield in full light");
			}
			if (Lamp.LightOutput < 0.5f)
			{
				EXPECT_TRUE(Quality.Grade >= EGrade::Mids, StrainName + " under the starter lamp grades Mids or better");
			}
		}
	}
}

SIM_TEST("a better lamp gives a bigger, better harvest")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("ShortNotice");
	float LastGrams = 0.f;
	float LastScore = 0.f;
	for (const FLamp& Lamp : { StarterLamp, UpgradeLamp, FullLamp })
	{
		FGrower Grower;
		Grower.Lamp = Lamp;
		const FRun Run = Grow(Strain, Rules, Grower, CropHours(Strain, Rules), IsRipe);
		const FBatch Batch = DryAndCure(HarvestOrFail(Run.Plant, Strain, Rules), Rules, 1.f, 14.f);
		const float Score = GradeBatch(Batch, Rules).Overall;
		EXPECT_GT(Batch.DryGrams, LastGrams, "grams rise with the lamp");
		EXPECT_GT(Score, LastScore, "overall score rises with the lamp");
		LastGrams = Batch.DryGrams;
		LastScore = Score;
	}
}

SIM_TEST("a plant that is never watered dies, and dies before it could ripen")
{
	for (const char* RulesName : { "VersionOne", "Demo" })
	{
		const FRules& Rules = RulesRow(RulesName);
		for (const std::string& StrainName : Data().StrainOrder)
		{
			const FStrain& Strain = Data().Strain(StrainName);
			FGrower Neglect;
			Neglect.bWaters = false;
			Neglect.bFeeds = false;
			const FRun Run = Grow(Strain, Rules, Neglect, CropHours(Strain, Rules));
			EXPECT_TRUE((Run.Events & Event::Died) != 0 && Run.Plant.Stage == EStage::Dead,
				StrainName + " on " + RulesName + " died of neglect");
			EXPECT_TRUE(!CanHarvest(Run.Plant), "a dead plant can't be harvested");
			EXPECT_GT(LookOf(Run.Plant, Strain, Rules).Droop, 0.99f, "a dead plant droops");
		}
	}
}

SIM_TEST("too little water and too much water both hurt the harvest")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("QuietNeighbor");
	FGrower Good;
	FGrower Dry = Good;
	Dry.WaterBelow = 0.12f; // waits until the leaves wilt
	FGrower Soaked = Good;
	Soaked.WaterEveryHours = 3; // waters again long before the soil dries
	const int Hours = CropHours(Strain, Rules);
	const FRun A = Grow(Strain, Rules, Good, Hours, IsRipe);
	const FRun B = Grow(Strain, Rules, Dry, Hours, IsRipe);
	const FRun C = Grow(Strain, Rules, Soaked, Hours, IsRipe);
	std::printf("    good %.1f g, too dry %.1f g, too wet %.1f g\n", A.Plant.BudGrams, B.Plant.BudGrams, C.Plant.BudGrams);
	EXPECT_LT(B.Plant.BudGrams, A.Plant.BudGrams, "too dry yields less than good care");
	EXPECT_LT(C.Plant.BudGrams, A.Plant.BudGrams, "too wet yields less than good care");
	EXPECT_GT(B.MaxDroop, 0.3f, "a dry plant droops");
	EXPECT_GT(C.MaxDroop, 0.2f, "a soaked plant droops");
	EXPECT_LT(A.MaxDroop, 0.2f, "a well-watered plant barely droops");
	EXPECT_GT(B.MaxStress, A.MaxStress, "too dry stresses the plant");
	EXPECT_GT(C.MaxStress, A.MaxStress, "too wet stresses the plant");
}

SIM_TEST("two dry in-game days make a plant in mid-flower droop")
{
	for (const char* RulesName : { "VersionOne", "Demo" })
	{
		const FRules& Rules = RulesRow(RulesName);
		const FStrain& Strain = StrainRow("ShortNotice");
		FGrower Grower;
		FRun Run = Grow(Strain, Rules, Grower, Days(30), [](const FPlant& Plant) { return Plant.FlowerProgress >= 0.5f; });
		Water(Run.Plant, Rules, 1.f);
		Grower.bWaters = false;
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			TendOneHour(Run.Plant, Strain, Rules, Grower, Hour);
		}
		const float DroopAfterOneDay = LookOf(Run.Plant, Strain, Rules).Droop;
		for (int Hour = 0; Hour < HoursPerDay; ++Hour)
		{
			TendOneHour(Run.Plant, Strain, Rules, Grower, Hour);
		}
		const float DroopAfterTwoDays = LookOf(Run.Plant, Strain, Rules).Droop;
		std::printf("    %s: droop after one dry day %.2f, after two %.2f\n", RulesName, DroopAfterOneDay, DroopAfterTwoDays);
		EXPECT_LT(DroopAfterOneDay, 0.1f, std::string(RulesName) + ": droop after one dry game day");
		EXPECT_GT(DroopAfterTwoDays, 0.3f, std::string(RulesName) + ": droop after two dry game days");
	}
}

SIM_TEST("watering again and again before the soil dries shows overwatering within a game day")
{
	const FRules& Rules = RulesRow("VersionOne");
	const FStrain& Strain = StrainRow("ShortNotice");
	FGrower Grower;
	FRun Run = Grow(Strain, Rules, Grower, Days(30), [](const FPlant& Plant) { return Plant.Stage == EStage::Flowering; });
	const float StressBefore = Run.Plant.Stress;
	Grower.WaterEveryHours = 3;
	for (int Hour = 0; Hour < HoursPerDay; ++Hour)
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour);
	}
	EXPECT_GT(LookOf(Run.Plant, Strain, Rules).Droop, 0.2f, "droop after a day of overwatering");
	EXPECT_GT(Run.Plant.Stress, StressBefore, "stress after a day of overwatering");
}

SIM_TEST("after a problem is fixed, the plant recovers slowly, not at once")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("QuietNeighbor");
	FGrower Grower;
	FRun Run = Grow(Strain, Rules, Grower, Days(30), [](const FPlant& Plant) { return Plant.Stage == EStage::Vegetative; });
	Grower.bWaters = false;
	int Hour = 0;
	while (Run.Plant.Stress < 0.3f && Hour < Days(10))
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour++);
	}
	EXPECT_GE(Run.Plant.Stress, 0.3f, "a drought stressed the plant");
	Grower.bWaters = true;
	for (int Step = 0; Step < HoursPerDay; ++Step)
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour++);
	}
	EXPECT_GT(Run.Plant.Stress, 0.05f, "stress is still there a game day after the fix");
	for (int Step = 0; Step < Days(4); ++Step)
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour++);
	}
	EXPECT_LT(Run.Plant.Stress, 0.05f, "stress has faded a few game days after the fix");
	EXPECT_GT(Run.Plant.Health, 0.9f, "health has come back");
}

// ---------------------------------------------------------------------------
// The lamp

SIM_TEST("lamp light: full at the best distance, a quarter at twice the distance, nothing when off, burn when too close")
{
	const FLamp Lamp{ 0.8f, 40.f, 20.f };
	EXPECT_NEAR(LightAtCanopy(Lamp, true, 40.f).Intensity, 0.8f, 1e-5, "at the best distance");
	EXPECT_NEAR(LightAtCanopy(Lamp, true, 30.f).Intensity, 0.8f, 1e-5, "closer than the best distance");
	EXPECT_NEAR(LightAtCanopy(Lamp, true, 80.f).Intensity, 0.2f, 1e-5, "at twice the distance");
	EXPECT_NEAR(LightAtCanopy(Lamp, false, 40.f).Intensity, 0.f, 1e-6, "switched off");
	EXPECT_NEAR(LightAtCanopy(Lamp, true, 20.f).Burn, 0.f, 1e-6, "burn at the burn distance");
	EXPECT_NEAR(LightAtCanopy(Lamp, true, 10.f).Burn, 0.5f, 1e-5, "burn halfway in");
	EXPECT_NEAR(LightAtCanopy(Lamp, true, -5.f).Burn, 1.f, 1e-5, "burn with the plant touching the lamp");
}

SIM_TEST("a lamp starts on the notch it was left on, and on its day-1 notch when it never hung there")
{
	const FLampChain Chain{ 80.f, 25.f, 140.f, 5.f }; // the starter lamp's
	EXPECT_TRUE(LampStartNotch(Chain, 0.f) == 11, "a pot no lamp ever told anything: 80 cm, not the lowest notch");
	for (int Notch = 0; Notch <= 23; ++Notch)
	{
		EXPECT_TRUE(LampStartNotch(Chain, 25.f + 5.f * static_cast<float>(Notch)) == Notch, "left on this notch");
	}
	// The Blueprint works the height out from the notch, so it can be a hair off.
	EXPECT_TRUE(LampStartNotch(Chain, 109.98f) == 17, "a hair under");
	EXPECT_TRUE(LampStartNotch(Chain, 110.02f) == 17, "a hair over");

	// The data can change after the save was made. The lamp still hangs on a notch it has.
	EXPECT_TRUE(LampStartNotch(FLampChain{ 60.f, 40.f, 100.f, 10.f }, 140.f) == 6, "a shorter chain: its top notch");
	EXPECT_TRUE(LampStartNotch(FLampChain{ 60.f, 40.f, 100.f, 10.f }, 25.f) == 0, "its lowest notch");
	EXPECT_TRUE(LampStartNotch(FLampChain{ 60.f, 40.f, 98.f, 10.f }, 140.f) == 5, "a chain that isn't a whole number of notches");

	const float NotReal = std::numeric_limits<float>::quiet_NaN();
	EXPECT_TRUE(LampStartNotch(Chain, NotReal) == 11, "a height that isn't a number");
	EXPECT_TRUE(LampStartNotch(Chain, 1e30f) == 23, "a height out of this world");
	EXPECT_TRUE(LampStartNotch(Chain, -10.f) == 11, "a height below the soil");
	EXPECT_TRUE(LampStartNotch(FLampChain{}, 80.f) == 0, "gear that doesn't hang");
	EXPECT_TRUE(LampStartNotch(FLampChain{ 80.f, 25.f, 140.f, NotReal }, 80.f) == 0, "a notch that isn't a number");
	EXPECT_TRUE(LampStartNotch(FLampChain{ NotReal, 25.f, 140.f, 5.f }, 0.f) == 0, "a day-1 height that isn't a number");
}

SIM_TEST("a lamp hung too low burns the leaves within a game day, and raising it stops the burn growing")
{
	const FRules& Rules = RulesRow("VersionOne");
	const FStrain& Strain = StrainRow("ShortNotice");
	FGrower Grower;
	Grower.Lamp = StarterLamp;
	Grower.LightHours = 24; // version one has no light switch
	FRun Run = Grow(Strain, Rules, Grower, Days(30), [](const FPlant& Plant) { return Plant.Stage == EStage::Vegetative; });
	Grower.bLampAtBestDistance = false;
	Grower.LampHeightAboveSoilCm = HeightCm(Run.Plant, Strain, Rules) + 5.f; // the lowest notch
	int Hour = 0;
	for (; Hour < HoursPerDay; ++Hour)
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour);
	}
	const float Burnt = Run.Plant.TipBurn;
	EXPECT_GT(Burnt, 0.15f, "tip burn after a game day with the lamp too low");
	Grower.bLampAtBestDistance = true;
	float Previous = Burnt;
	bool bNeverGrew = true;
	for (int Step = 0; Step < Days(2); ++Step)
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour++);
		bNeverGrew = bNeverGrew && Run.Plant.TipBurn <= Previous + 1e-6f;
		Previous = Run.Plant.TipBurn;
	}
	EXPECT_TRUE(bNeverGrew, "tip burn stops growing once the lamp is raised");
}

SIM_TEST("a lamp moves a notch at a time and stops at the ends of its chain")
{
	const FLampChain Chain{ 80.f, 25.f, 140.f, 5.f }; // the starter lamp's
	EXPECT_NEAR(LampHeightAfter(Chain, 80.f, 1), 85.f, 1e-4, "one notch up");
	EXPECT_NEAR(LampHeightAfter(Chain, 80.f, -1), 75.f, 1e-4, "one notch down");
	EXPECT_NEAR(LampHeightAfter(Chain, 140.f, 1), 140.f, 1e-4, "no higher than the top notch");
	EXPECT_NEAR(LampHeightAfter(Chain, 25.f, -1), 25.f, 1e-4, "no lower than the lowest");
	EXPECT_NEAR(LampHeightAfter(Chain, 130.f, 4), 140.f, 1e-4, "a long pull ends at the top notch");
	EXPECT_NEAR(LampHeightAfter(FLampChain{ 60.f, 40.f, 98.f, 10.f }, 90.f, 1), 90.f, 1e-4, "a chain that isn't a whole number of notches");
	EXPECT_NEAR(LampHeightAfter(FLampChain{}, 80.f, 1), 80.f, 1e-4, "gear that doesn't hang");
}

SIM_TEST("the starter lamp on its lowest notch burns a plant within a game day, and notches up stop it spreading")
{
	const FRules& Rules = RulesRow("VersionOne");
	const FStrain& Strain = StrainRow("ShortNotice"); // the demo room's quick seed
	const FLampChain Chain{ 80.f, 25.f, 140.f, 5.f };
	FGrower Grower;
	Grower.Lamp = StarterLamp;
	Grower.LightHours = 24; // its lamp has no timer
	Grower.bLampAtBestDistance = false;
	Grower.LampHeightAboveSoilCm = Chain.StartCm;
	FRun Run = Grow(Strain, Rules, Grower, Days(30), [&](const FPlant& Plant) { return HeightCm(Plant, Strain, Rules) >= 15.f; });
	EXPECT_NEAR(Run.Plant.TipBurn, 0.f, 1e-6, "no burn at the height it starts at");
	Grower.LampHeightAboveSoilCm = LampHeightAfter(Chain, Chain.StartCm, -100);
	int Hour = 0;
	for (; Hour < HoursPerDay; ++Hour)
	{
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour);
	}
	EXPECT_GT(Run.Plant.TipBurn, 0.25f, "burnt enough for the pot to draw it (ShownTipBurn in PottedPlant.cpp)");
	float Previous = Run.Plant.TipBurn;
	bool bNeverGrew = true;
	for (int Step = 0; Step < Days(1); ++Step)
	{
		// It keeps growing, so the lamp goes up a notch whenever the top nears it again.
		for (int Notch = 0; Notch < 23 && Grower.LampHeightAboveSoilCm < HeightCm(Run.Plant, Strain, Rules) + Grower.Lamp.BestDistanceCm; ++Notch)
		{
			Grower.LampHeightAboveSoilCm = LampHeightAfter(Chain, Grower.LampHeightAboveSoilCm, 1);
		}
		TendOneHour(Run.Plant, Strain, Rules, Grower, Hour++);
		bNeverGrew = bNeverGrew && Run.Plant.TipBurn <= Previous + 1e-6f;
		Previous = Run.Plant.TipBurn;
	}
	EXPECT_TRUE(bNeverGrew, "tip burn stops growing once the lamp is up again");
}

SIM_TEST("a lamp hung too high slows the plant and makes it stretch")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("ShortNotice");
	FGrower Right;
	Right.Lamp = UpgradeLamp;
	FGrower TooHigh = Right;
	TooHigh.bLampAtBestDistance = false;
	TooHigh.LampHeightAboveSoilCm = 250.f;
	const int Hours = CropHours(Strain, Rules);
	const FRun A = Grow(Strain, Rules, Right, Hours, IsRipe);
	const FRun B = Grow(Strain, Rules, TooHigh, Hours, IsRipe);
	EXPECT_LT(B.Plant.BudGrams, 0.6f * A.Plant.BudGrams, "buds under a lamp hung far too high");
	EXPECT_GT(B.Plant.Legginess, A.Plant.Legginess, "legginess under a lamp hung far too high");
	const float StretchA = HeightCm(A.Plant, Strain, Rules) / A.Plant.Frame;
	const float StretchB = HeightCm(B.Plant, Strain, Rules) / B.Plant.Frame;
	EXPECT_GT(StretchB, StretchA, "height for its size under a lamp hung far too high");
}

SIM_TEST("a tall strain outgrows a closet and burns on the lamp; the strains sold as packets fit")
{
	const FRules& Rules = RulesRow("Demo");
	FStrain TooTall = StrainRow("RentParty");
	TooTall.HeightAtFullFrameCm = 110.f; // Rent Party before it was bred to fit the closet
	TooTall.Hardiness = 45.f;
	FGrower Grower;
	Grower.Lamp = UpgradeLamp;
	Grower.CeilingAboveSoilCm = 140.f; // the lamp can't hang any higher than this
	const FRun Tall = Grow(TooTall, Rules, Grower, CropHours(TooTall, Rules), IsRipe);
	const FRun Party = Grow(StrainRow("RentParty"), Rules, Grower, CropHours(StrainRow("RentParty"), Rules), IsRipe);
	const FRun Short = Grow(StrainRow("ShortNotice"), Rules, Grower, CropHours(StrainRow("ShortNotice"), Rules), IsRipe);
	std::printf("    tip burn: a 110 cm strain %.2f, Rent Party %.2f, Short Notice %.2f\n", Tall.MaxTipBurn, Party.MaxTipBurn, Short.MaxTipBurn);
	EXPECT_GT(Tall.MaxTipBurn, 0.1f, "a 110 cm strain burns on a lamp at the closet ceiling");
	EXPECT_LT(Party.MaxTipBurn, 0.01f, "Rent Party stays clear of the same lamp");
	EXPECT_LT(Short.MaxTipBurn, 0.01f, "and so does Short Notice");
}

SIM_TEST("a photoperiod plant waits for short days to flower; an autoflower flowers on its own")
{
	const FRules& Rules = RulesRow("Demo");
	FGrower LongDays;
	LongDays.bShortDaysWhenReady = false;
	LongDays.LightHours = 18;
	const FStrain& Photo = StrainRow("QuietNeighbor");
	const int Hours = Days((DaysToRipe(Photo) + 30.f) / Rules.BiologySpeed);
	const FRun Waiting = Grow(Photo, Rules, LongDays, Hours);
	EXPECT_TRUE(Waiting.Plant.Stage == EStage::Vegetative, "Quiet Neighbor under 18 hours stays vegetative");

	FPlant Plant = Waiting.Plant;
	LongDays.LightHours = 12;
	int Hour = 0;
	while (Plant.Stage == EStage::Vegetative && Hour < Days(3))
	{
		TendOneHour(Plant, Photo, Rules, LongDays, Hour++);
	}
	EXPECT_TRUE(Plant.Stage == EStage::Flowering, "it flowers once the lamp runs 12 hours");
	EXPECT_LE(Hour, HoursPerDay + 1, "it starts flowering after one full short day");

	LongDays.LightHours = 18;
	const FStrain& Auto = StrainRow("ShortNotice");
	const FRun AutoRun = Grow(Auto, Rules, LongDays, CropHours(Auto, Rules), IsRipe);
	EXPECT_TRUE(AutoRun.Plant.Stage == EStage::Ripe, "Short Notice ripens under 18 hours");
}

// ---------------------------------------------------------------------------
// Harvest, drying and curing

SIM_TEST("cutting early gives less weight and potency; leaving it overripe costs potency")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("QuietNeighbor");
	FGrower Grower;
	const auto PlantAt = [&](float Progress)
	{
		return Grow(Strain, Rules, Grower, CropHours(Strain, Rules) * 2,
			[Progress](const FPlant& Plant) { return Plant.FlowerProgress >= Progress; }).Plant;
	};
	const FPlant Early = PlantAt(0.6f);
	const FPlant Ripe = PlantAt(1.05f);
	const float Window = Strain.RipeWindowDays / Strain.FloweringDays;
	const FPlant Late = PlantAt(1.f + Window + 20.f / Strain.FloweringDays);
	EXPECT_TRUE(Ripe.Stage == EStage::Ripe && Late.Stage == EStage::Overripe, "stages at the cut");
	const FBatch A = HarvestOrFail(Early, Strain, Rules);
	const FBatch B = HarvestOrFail(Ripe, Strain, Rules);
	const FBatch C = HarvestOrFail(Late, Strain, Rules);
	EXPECT_LT(A.DryGrams, 0.8f * B.DryGrams, "weight cut early");
	EXPECT_LT(A.PotencyPercent, B.PotencyPercent, "potency cut early");
	EXPECT_LT(C.PotencyPercent, B.PotencyPercent, "potency left overripe");
	EXPECT_GE(C.DryGrams, B.DryGrams, "an overripe plant doesn't lose weight");
}

SIM_TEST("a seedling or vegetative plant has nothing to harvest")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRun Run = Grow(Strain, Rules, FGrower{}, Days(30), [](const FPlant& Plant) { return Plant.Stage == EStage::Vegetative; });
	FBatch Batch;
	Batch.DryGrams = -1.f;
	EXPECT_TRUE(!Harvest(Run.Plant, Strain, Rules, 1.f, Batch), "harvest refused");
	EXPECT_NEAR(Batch.DryGrams, -1.f, 1e-6, "the batch is left alone");
}

SIM_TEST("fresh-cut buds can't be sold until dry; version one's harvest comes off dry")
{
	const FStrain& Strain = StrainRow("ShortNotice");
	for (const char* RulesName : { "Demo", "VersionOne" })
	{
		const FRules& Rules = RulesRow(RulesName);
		const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
		FBatch Batch = HarvestOrFail(Run.Plant, Strain, Rules);
		const FQuality Fresh = GradeBatch(Batch, Rules);
		if (std::string(RulesName) == "Demo")
		{
			EXPECT_TRUE(!Fresh.bReadyToSell, "Demo: fresh buds are not ready to sell");
			EXPECT_GT(Fresh.WeightGrams, 3.f * Batch.DryGrams, "Demo: fresh buds weigh several times their dry weight");
			while (Batch.DryProgress < 1.f)
			{
				AdvanceBatchGameHour(Batch, Rules, 1.f);
			}
			EXPECT_TRUE(GradeBatch(Batch, Rules).bReadyToSell, "Demo: dry buds are ready to sell");
		}
		else
		{
			EXPECT_TRUE(Fresh.bReadyToSell, "VersionOne: buds go straight to the scale");
			EXPECT_GE(Fresh.Smoothness, Rules.DrySmoothness - 0.01f, "VersionOne: counts as a good dry");
			EXPECT_LT(Fresh.WeightGrams, 1.2f * Batch.DryGrams, "VersionOne: sells at dry weight");
		}
	}
}

SIM_TEST("bagging takes grams out of a batch, keeps its quality, and the last gram empties it")
{
	const FRules& Rules = RulesRow("VersionOne");
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	FBatch Batch = HarvestOrFail(Run.Plant, Strain, Rules);
	const FQuality Before = GradeBatch(Batch, Rules);
	EXPECT_NEAR(TakeGrams(Batch, 3.5f), 3.5f, 1e-4, "an eighth comes out at the weight asked");
	EXPECT_NEAR(WeightGrams(Batch), Before.WeightGrams - 3.5f, 1e-3, "and the batch is that much lighter");
	EXPECT_NEAR(GradeBatch(Batch, Rules).Overall, Before.Overall, 1e-4, "what stays keeps its grade");
	EXPECT_NEAR(TakeGrams(Batch, -2.f), 0.f, 1e-6, "a negative weight takes nothing");
	const float Rest = WeightGrams(Batch);
	EXPECT_NEAR(TakeGrams(Batch, 1000.f), Rest, 1e-4, "asking for more than there is takes the rest");
	EXPECT_NEAR(Batch.DryGrams, 0.f, 1e-9, "the batch is empty");
	EXPECT_NEAR(TakeGrams(Batch, 1.f), 0.f, 1e-6, "an empty batch gives nothing");
}

SIM_TEST("a fast, hot dry is harsh; a slow, damp dry grows mold")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("RentParty");
	const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	const FBatch Cut = HarvestOrFail(Run.Plant, Strain, Rules);
	const FQuality Ideal = GradeBatch(DryAndCure(Cut, Rules, 1.f, 0.f), Rules);
	const FQuality Fast = GradeBatch(DryAndCure(Cut, Rules, 3.f, 0.f), Rules);
	const FQuality Slow = GradeBatch(DryAndCure(Cut, Rules, 0.4f, 0.f), Rules);
	EXPECT_LT(Fast.Smoothness, Ideal.Smoothness, "smoothness after a fast dry");
	EXPECT_LT(Fast.Aroma, Ideal.Aroma, "aroma after a fast dry");
	EXPECT_LT(Slow.Safety, Ideal.Safety, "safety after a slow, damp dry");
	EXPECT_NEAR(Ideal.Safety, 100.f, 0.01, "safety after an ideal dry");
}

SIM_TEST("jarring buds too wet grows mold unless the jar is burped")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("QuietNeighbor");
	const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	FBatch Damp = HarvestOrFail(Run.Plant, Strain, Rules);
	while (Damp.DryProgress < 0.9f)
	{
		AdvanceBatchGameHour(Damp, Rules, 1.f);
	}
	MoveToJar(Damp, Rules);
	FBatch Burped = Damp;
	const int Hours = Days(10.f / Rules.BiologySpeed);
	for (int Hour = 0; Hour < Hours; ++Hour)
	{
		if (Hour % 3 == 0)
		{
			Burp(Burped, Rules);
		}
		AdvanceBatchGameHour(Damp, Rules, 1.f);
		AdvanceBatchGameHour(Burped, Rules, 1.f);
	}
	EXPECT_LT(GradeBatch(Damp, Rules).Safety, 90.f, "safety of a damp jar never burped");
	EXPECT_GT(GradeBatch(Burped, Rules).Safety, GradeBatch(Damp, Rules).Safety, "burping keeps the jar safer");
}

SIM_TEST("opening a wet jar over and over never dries the buds faster than hanging them up")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("RentParty");
	const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	const FBatch Cut = HarvestOrFail(Run.Plant, Strain, Rules);
	const auto OpenManyTimes = [&Rules](FBatch& Batch)
	{
		for (int Time = 0; Time < 100; ++Time)
		{
			Burp(Batch, Rules);
		}
	};

	FBatch Jarred = Cut;
	MoveToJar(Jarred, Rules);
	OpenManyTimes(Jarred);
	EXPECT_NEAR(WeightGrams(Jarred), WeightGrams(Cut), 0.01, "no time has passed, so the water is still in them");
	EXPECT_TRUE(!GradeBatch(Jarred, Rules).bReadyToSell, "straight from the plant, through the jar, and still not ready");

	// Opened a hundred times every hour, the jar keeps up with the line and never beats it.
	FBatch Hanging = Cut;
	int Hours = 0;
	while (!GradeBatch(Hanging, Rules).bReadyToSell && Hours < 10 * HoursPerDay)
	{
		EXPECT_TRUE(!GradeBatch(Jarred, Rules).bReadyToSell, "not ready before the buds on the line");
		AdvanceBatchGameHour(Hanging, Rules, 1.f);
		AdvanceBatchGameHour(Jarred, Rules, 1.f);
		OpenManyTimes(Jarred);
		EXPECT_GE(Jarred.Moisture, Hanging.Moisture - 0.0001f, "as damp as the buds on the line, or damper");
		++Hours;
	}
	EXPECT_GT(Hours, HoursPerDay / 4, "drying takes most of a day here");
	EXPECT_LT(GradeBatch(Jarred, Rules).Safety, GradeBatch(Hanging, Rules).Safety, "and the wet jar molded all that time");

	// Closed a little too soon, a jar is still worth opening: that is what opening it is for.
	FBatch Damp = Cut;
	while (Damp.DryProgress < 0.9f)
	{
		AdvanceBatchGameHour(Damp, Rules, 1.f);
	}
	MoveToJar(Damp, Rules);
	EXPECT_GT(JarWaterActivity(Damp, Rules), Rules.JarMoldActivity, "damp enough to mold");
	for (int Hour = 0; Hour < 4; ++Hour)
	{
		AdvanceBatchGameHour(Damp, Rules, 1.f);
	}
	OpenManyTimes(Damp);
	EXPECT_LT(JarWaterActivity(Damp, Rules), Rules.JarMoldActivity, "a few hours later, letting the damp air out stops the mold");
}

SIM_TEST("curing adds smoothness, most of it in the first two weeks")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("QuietNeighbor");
	const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	const FBatch Cut = HarvestOrFail(Run.Plant, Strain, Rules);
	const float None = GradeBatch(DryAndCure(Cut, Rules, 1.f, 0.f), Rules).Smoothness;
	const float TwoWeeks = GradeBatch(DryAndCure(Cut, Rules, 1.f, 14.f), Rules).Smoothness;
	const float TwoMonths = GradeBatch(DryAndCure(Cut, Rules, 1.f, 60.f), Rules).Smoothness;
	EXPECT_GT(TwoWeeks, None, "two weeks of curing adds smoothness");
	EXPECT_GT(TwoMonths, TwoWeeks, "two months adds a little more");
	EXPECT_GE(TwoWeeks - None, 0.7f * (TwoMonths - None), "most of the gain comes in the first two weeks");
}

// ---------------------------------------------------------------------------
// Food (switched off in version one)

SIM_TEST("feeding: a hungry plant yellows and yields less, too much food burns, and a flush washes it out")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("RentParty");
	FGrower Fed;
	FGrower Hungry = Fed;
	Hungry.bFeeds = false;
	const int Hours = CropHours(Strain, Rules);
	const FRun A = Grow(Strain, Rules, Fed, Hours, IsRipe);
	const FRun B = Grow(Strain, Rules, Hungry, Hours, IsRipe);
	EXPECT_LT(B.Plant.BudGrams, A.Plant.BudGrams, "an unfed plant yields less");
	EXPECT_GT(LookOf(B.Plant, Strain, Rules).Yellowing, 0.2f, "an unfed plant yellows");

	FRun Burnt = Grow(Strain, Rules, Fed, Hours, [](const FPlant& Plant) { return Plant.Stage == EStage::Vegetative; });
	Feed(Burnt.Plant, Rules.FeedBurnMax);
	Fed.bFeeds = false;
	for (int Hour = 0; Hour < HoursPerDay; ++Hour)
	{
		TendOneHour(Burnt.Plant, Strain, Rules, Fed, Hour);
	}
	EXPECT_GT(Burnt.Plant.TipBurn, 0.1f, "too much food burns the leaf tips");
	const float Before = Burnt.Plant.Feed;
	Water(Burnt.Plant, Rules, 3.f);
	EXPECT_LT(Burnt.Plant.Feed, Before, "a flush with plenty of water washes food out");
}

// ---------------------------------------------------------------------------
// Smell, grades and sturdiness

SIM_TEST("smell rises through flowering; a ripe Rent Party smells about 8 to 9 out of 10")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("RentParty");
	FPlant Plant = NewPlant(Rules);
	EXPECT_NEAR(SmellOf(Plant, Strain, Rules), 0.f, 1e-6, "a seed doesn't smell");
	const FRun Veg = Grow(Strain, Rules, FGrower{}, Days(30), [](const FPlant& P) { return P.Stage == EStage::Vegetative; });
	const FRun Mid = Grow(Strain, Rules, FGrower{}, Days(30), [](const FPlant& P) { return P.FlowerProgress >= 0.5f; });
	const FRun Ripe = Grow(Strain, Rules, FGrower{}, Days(30), IsRipe);
	const float SmellVeg = SmellOf(Veg.Plant, Strain, Rules);
	const float SmellMid = SmellOf(Mid.Plant, Strain, Rules);
	const float SmellRipe = SmellOf(Ripe.Plant, Strain, Rules);
	EXPECT_LT(SmellVeg, SmellMid, "veg smells less than mid-flower");
	EXPECT_LT(SmellMid, SmellRipe, "mid-flower smells less than ripe");
	EXPECT_GE(SmellRipe, 8.f, "ripe Rent Party smell");
	EXPECT_LE(SmellRipe, 9.f, "ripe Rent Party smell");
	const FBatch Batch = HarvestOrFail(Ripe.Plant, Strain, Rules);
	EXPECT_GT(SmellOf(Batch, Rules), 0.f, "hanging buds smell");
}

SIM_TEST("grades follow the thresholds in the rules")
{
	const FRules& Rules = RulesRow("Demo");
	EXPECT_TRUE(GradeForScore(Rules.GradeExoticMin, Rules) == EGrade::Exotic, "at the Exotic threshold");
	EXPECT_TRUE(GradeForScore(Rules.GradeExoticMin - 0.01f, Rules) == EGrade::Loud, "just under Exotic");
	EXPECT_TRUE(GradeForScore(Rules.GradeLoudMin, Rules) == EGrade::Loud, "at the Loud threshold");
	EXPECT_TRUE(GradeForScore(Rules.GradeGoodMin, Rules) == EGrade::Good, "at the Good threshold");
	EXPECT_TRUE(GradeForScore(Rules.GradeMidsMin, Rules) == EGrade::Mids, "at the Mids threshold");
	EXPECT_TRUE(GradeForScore(Rules.GradeMidsMin - 0.01f, Rules) == EGrade::Shake, "under Mids");
	EXPECT_TRUE(GradeForScore(0.f, Rules) == EGrade::Shake, "zero");
}

SIM_TEST("the same care gives exactly the same plant every time")
{
	const FRules& Rules = RulesRow("Demo");
	const FStrain& Strain = StrainRow("RentParty");
	const FRun A = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	const FRun B = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	EXPECT_TRUE(A.GameHours == B.GameHours && A.Plant.BudGrams == B.Plant.BudGrams && A.Plant.Health == B.Plant.Health,
		"two identical runs match exactly");
}

SIM_TEST("100 in-game days of every strain under every rules row run in well under a second, with no broken numbers")
{
	const auto Start = std::chrono::steady_clock::now();
	int PlantDays = 0;
	for (const std::string& RulesName : Data().RulesOrder)
	{
		const FRules& Rules = Data().RulesRow(RulesName);
		for (const std::string& StrainName : Data().StrainOrder)
		{
			const FRun Run = Grow(Data().Strain(StrainName), Rules, FGrower{}, Days(100));
			EXPECT_TRUE(!Run.bSawNaN, StrainName + " on " + RulesName + " kept every number finite");
			EXPECT_TRUE(Run.Plant.Stage == EStage::Overripe, StrainName + " on " + RulesName + " is overripe after 100 days of good care");
			PlantDays += 100;
		}
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("    %d plant-days in %.3f s\n", PlantDays, Seconds);
	EXPECT_SECONDS(Seconds, 1.0, "seconds for all the 100-day runs");
}

SIM_TEST("empty or nonsense data can't crash the model or produce broken numbers")
{
	const FRules Zero{};
	const FStrain Nothing{};
	FPlant Plant = NewPlant(Zero);
	for (int Hour = 0; Hour < Days(50); ++Hour)
	{
		Water(Plant, Zero, 0.5f);
		AdvanceGameHour(Plant, Nothing, Zero, LightAtCanopy(FLamp{}, true, 0.f));
	}
	EXPECT_TRUE(!AnyNaN(Plant), "a plant with all-zero data keeps finite numbers");
	FBatch Batch;
	AdvanceBatchGameHour(Batch, Zero, 1.f);
	const FQuality Quality = GradeBatch(Batch, Zero);
	EXPECT_TRUE(std::isfinite(Quality.Overall) && std::isfinite(Quality.WeightGrams), "grading an empty batch stays finite");

	FRules Silly = RulesRow("Demo");
	Silly.BiologySpeed = 99.f;
	FGrower Grower;
	const FRun Run = Grow(StrainRow("RentParty"), Silly, Grower, Days(100));
	EXPECT_TRUE(!Run.bSawNaN, "a huge biology speed keeps finite numbers");

	int Problems = 0;
	FRules Broken = RulesRow("Demo");
	Broken.WaterComfortMin = 0.9f;
	Broken.GradeLoudMin = 95.f;
	ValidateRules(Broken, [&Problems](const char*, const char*) { ++Problems; });
	EXPECT_TRUE(Problems == 2, "the rules check catches a backwards water band and backwards grades");
}

SIM_TEST("a pour, food, a lamp or a trim that isn't a real number changes nothing, so one bad request can't break the pot")
{
	const FRules& Rules = RulesRow("VersionOne");
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRun Growing = Grow(Strain, Rules, FGrower{}, Days(2.f));
	const FRun Ripe = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	EXPECT_TRUE(AllReal(Numbers(Growing.Plant)) && CanHarvest(Ripe.Plant), "the test plants grew normally");

	for (float Bad : NotReal)
	{
		const std::string What = " of " + NameOf(Bad);

		FPlant Poured = Growing.Plant;
		Water(Poured, Rules, Bad);
		EXPECT_TRUE(Numbers(Poured) == Numbers(Growing.Plant), "a pour" + What + " leaves the plant exactly as it was");

		FPlant Fed = Growing.Plant;
		Feed(Fed, Bad);
		EXPECT_TRUE(Numbers(Fed) == Numbers(Growing.Plant), "food" + What + " leaves the plant exactly as it was");

		const FLight AtBadDistance = LightAtCanopy(StarterLamp, true, Bad);
		EXPECT_TRUE(AtBadDistance.Intensity == 0.f && AtBadDistance.Burn == 0.f, "a lamp at a distance" + What + " gives no light and no burn");
		EXPECT_TRUE(!IsUsableLamp(StarterLamp, Bad), "a lamp height" + What + " is refused");
		const FLamp BadLamps[] = { { Bad, 40.f, 25.f }, { 0.35f, Bad, 25.f }, { 0.35f, 40.f, Bad } };
		for (const FLamp& Lamp : BadLamps)
		{
			const FLight Light = LightAtCanopy(Lamp, true, 30.f);
			EXPECT_TRUE(Light.Intensity == 0.f && Light.Burn == 0.f, "a lamp with a number" + What + " gives no light and no burn");
			EXPECT_TRUE(!IsUsableLamp(Lamp, 60.f), "a lamp with a number" + What + " is refused");
		}

		FBatch Untouched;
		Untouched.DryGrams = 12.5f;
		EXPECT_TRUE(!Harvest(Ripe.Plant, Strain, Rules, Bad, Untouched) && Untouched.DryGrams == 12.5f,
			"a harvest with a trim quality" + What + " is refused and leaves the tray alone");
	}
	EXPECT_TRUE(IsUsableLamp(StarterLamp, 60.f), "a real lamp at a real height is accepted");
}

SIM_TEST("light or a drying speed that isn't a real number counts as none, so the plant and the batch keep only real numbers")
{
	const FRules& Rules = RulesRow("VersionOne");
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRun Growing = Grow(Strain, Rules, FGrower{}, Days(2.f));
	const FRun Ripe = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules), IsRipe);
	const FBatch Cut = HarvestOrFail(Ripe.Plant, Strain, Rules);

	FPlant Dark = Growing.Plant;
	FBatch Still = Cut;
	for (int Hour = 0; Hour < Days(2.f); ++Hour)
	{
		AdvanceGameHour(Dark, Strain, Rules, FLight{});
		AdvanceBatchGameHour(Still, Rules, 0.f);
	}

	for (float Bad : NotReal)
	{
		const std::string What = " of " + NameOf(Bad);
		FPlant Plant = Growing.Plant;
		FBatch Batch = Cut;
		for (int Hour = 0; Hour < Days(2.f); ++Hour)
		{
			AdvanceGameHour(Plant, Strain, Rules, FLight{ Bad, Bad });
			AdvanceBatchGameHour(Batch, Rules, Bad);
		}
		EXPECT_TRUE(AllReal(Numbers(Plant)) && Numbers(Plant) == Numbers(Dark),
			"two days of light" + What + " grow the plant exactly like two dark days");
		EXPECT_TRUE(AllReal(Numbers(Batch)) && Numbers(Batch) == Numbers(Still),
			"two days at a drying speed" + What + " leave the batch exactly like two days that don't dry it");
	}
}

// ---------------------------------------------------------------------------
// The sums, worked out by hand. These use a made-up strain and made-up rules with
// round numbers, so each answer can be checked with a calculator and retuning the
// data tables never changes them. Each test catches a rule that is dropped or
// changed by mistake but still leaves a plant that looks about right.

namespace
{
	constexpr double Close = 1e-5;

	FStrain RoundStrain()
	{
		FStrain Strain;
		Strain.FloweringType = EFloweringType::Autoflower;
		Strain.GerminationDays = 1.f;
		Strain.SeedlingDays = 2.f;
		Strain.VegDays = 3.f;
		Strain.FloweringDays = 64.f / 24.f;  // 64 hours of flowering...
		Strain.RipeWindowDays = 32.f / 24.f; // ...then 32 at its best
		Strain.FrameGrowthPerDay = 0.24f;
		Strain.HeightAtFullFrameCm = 100.f;
		Strain.MaxDryYieldGrams = 64.f;
		Strain.PotencyPercent = 20.f;
		Strain.AromaPotential = 50.f;
		Strain.Stability = 80.f;
		Strain.Hardiness = 40.f; // so it feels 0.6 of every problem
		Strain.WaterUsePerGameDay = 0.48f;
		Strain.FeedUsePerGameDay = 0.24f;
		return Strain;
	}

	FRules RoundRules()
	{
		FRules Rules;
		Rules.BiologySpeed = 1.f;
		Rules.StartWater = 0.6f;
		Rules.StartFeed = 0.5f;
		Rules.SeedlingStartFrame = 0.1f;
		Rules.WaterWiltPoint = 0.1f;
		Rules.WaterComfortMin = 0.3f;
		Rules.WaterComfortMax = 0.7f;
		Rules.WaterSoggyScore = 0.5f;
		Rules.SoggyAverageGameHours = 10.f;
		Rules.SoilDryingPerGameDay = 0.24f; // 0.01 an hour
		Rules.FlushFeedLoss = 0.5f;
		Rules.FeedStarvedScore = 0.2f;
		Rules.FeedComfortMin = 0.4f;
		Rules.FeedComfortMax = 0.8f;
		Rules.FeedBurnMax = 1.2f;
		Rules.FeedUseMultiplier = 0.f;
		Rules.VegLightHours = 18.f;
		Rules.FlowerLightHours = 12.f;
		Rules.FlowerTriggerLightHours = 12.f;
		Rules.LightStarvationBelow = 0.25f;
		Rules.LowLightStretch = 0.5f;
		Rules.StressThreshold = 0.8f;
		Rules.DamageThreshold = 0.4f;
		Rules.StressGainPerGameDay = 1.2f;
		Rules.StressRecoveryPerGameDay = 0.24f;
		Rules.HealthLossPerGameDay = 2.4f;
		Rules.HealthRecoveryPerGameDay = 0.48f;
		Rules.PotencyScorePerPercent = 4.f;
		Rules.EarlyHarvestPotency = 0.6f;
		Rules.OverripePotencyLossPerDay = 0.05f;
		Rules.PotencyStressPenalty = 0.4f;
		Rules.PotencyLowLightPenalty = 0.2f;
		Rules.AromaCareWeight = 0.25f;
		Rules.LookTrimWeight = 0.4f;
		Rules.WetMoisture = 0.12f; // off the plant dry, as in version one
		Rules.DryMoisture = 0.12f;
		Rules.MinMoisture = 0.06f;
		Rules.DrySmoothness = 60.f;
		Rules.SellableMaxMoisture = 0.15f;
		Rules.MoldSafetyLossPerDay = 15.f;
		Rules.WeightPotency = 3.f;
		Rules.WeightAroma = 2.f;
		Rules.WeightLook = 4.f;
		Rules.WeightSmoothness = 7.f;
		Rules.WeightSafety = 5.f;
		Rules.WeightConsistency = 6.f;
		Rules.GradeExoticMin = 90.f;
		Rules.GradeLoudMin = 75.f;
		Rules.GradeGoodMin = 55.f;
		Rules.GradeMidsMin = 35.f;
		return Rules;
	}

	// A plant with nothing wrong with it, half grown, that has had this much light every hour for a day.
	FPlant ContentPlant(EStage Stage, float Light = 1.f)
	{
		FPlant Plant;
		Plant.Stage = Stage;
		Plant.Water = 0.5f;
		Plant.RootWetness = 0.5f;
		Plant.Feed = 0.5f;
		Plant.Frame = 0.5f;
		for (float& Hour : Plant.LightHistory)
		{
			Hour = Light;
		}
		Plant.LightHoursRecorded = HoursPerDay;
		return Plant;
	}
}

SIM_TEST("a new pot starts with the rules' water and food, and its roots feel that water from the first hour")
{
	const FPlant Plant = NewPlant(RoundRules());
	EXPECT_NEAR(Plant.Water, 0.6, Close, "water");
	EXPECT_NEAR(Plant.RootWetness, 0.6, Close, "what the roots feel");
	EXPECT_NEAR(Plant.Feed, 0.5, Close, "food");
}

SIM_TEST("each stage lasts exactly its days, and every stage change is announced in the hour it happens and in no other")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	const std::vector<std::pair<int, EStage>> Expected = {
		{ 24, EStage::Seedling }, { 72, EStage::Vegetative }, { 144, EStage::Flowering }, { 208, EStage::Ripe }, { 240, EStage::Overripe } };
	std::vector<std::pair<int, EStage>> Seen;
	FPlant Plant = NewPlant(Rules);
	for (int Hour = 1; Hour <= 300; ++Hour)
	{
		Plant.Water = 0.5f;
		const std::uint32_t Events = AdvanceGameHour(Plant, Strain, Rules, FLight{ 1.f, 0.f });
		EXPECT_TRUE(Events == Event::None || Events == Event::StageChanged, "only stage changes happen to a well-kept plant");
		if (Events == Event::StageChanged)
		{
			Seen.push_back({ Hour, Plant.Stage });
		}
		const int StageBegan = Seen.empty() ? 0 : Seen.back().first;
		EXPECT_NEAR(Plant.StageHours, Hour - StageBegan, Close, "hours in this stage, at hour " + std::to_string(Hour));
		EXPECT_NEAR(Plant.AgeHours, Hour, Close, "hours since planting");
	}
	EXPECT_TRUE(Seen.size() == Expected.size(), "five stage changes, got " + std::to_string(Seen.size()));
	for (size_t Index = 0; Index < Seen.size() && Index < Expected.size(); ++Index)
	{
		EXPECT_TRUE(Seen[Index] == Expected[Index], "stage change " + std::to_string(Index + 1) + " came at hour " + std::to_string(Seen[Index].first)
			+ ", expected " + std::to_string(Expected[Index].first));
	}
}

SIM_TEST("sped-up biology grows a plant an hour at a time: one game hour at speed 20 is twenty hours at speed 1")
{
	const FStrain Strain = RoundStrain();
	const FRules Slow = RoundRules();
	FRules Fast = Slow;
	Fast.BiologySpeed = 20.f;
	FPlant Hare = ContentPlant(EStage::Vegetative);
	Hare.StageHours = 60.f; // 72 hours of this stage: both start to flower on the way
	FPlant Tortoise = Hare;
	AdvanceGameHour(Hare, Strain, Fast, FLight{ 1.f, 0.f });
	for (int Hour = 0; Hour < 20; ++Hour)
	{
		Tortoise.Water = 0.5f;
		AdvanceGameHour(Tortoise, Strain, Slow, FLight{ 1.f, 0.f });
	}
	EXPECT_TRUE(Hare.Stage == EStage::Flowering && Tortoise.Stage == EStage::Flowering, "both flower");
	EXPECT_NEAR(Hare.StageHours, 8.0, Close, "after 12 hours, with 8 left over");
	EXPECT_NEAR(Hare.Frame, Tortoise.Frame, Close, "and stand exactly as big");
	EXPECT_NEAR(Hare.BudGrams, Tortoise.BudGrams, 1e-4, "with the same buds");
}

SIM_TEST("in the game's own version one, every stage change and a death are announced once, and nothing else is called a stage change")
{
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRules& Rules = RulesRow("VersionOne");
	for (const bool bWaters : { true, false })
	{
		FGrower Grower;
		Grower.Lamp = StarterLamp;
		Grower.bWaters = bWaters;
		FPlant Plant = NewPlant(Rules);
		int Changes = 0;
		int Deaths = 0;
		for (int Hour = 0; Hour < Days(12.f); ++Hour)
		{
			const EStage Before = Plant.Stage;
			const std::uint32_t Events = TendOneHour(Plant, Strain, Rules, Grower, Hour);
			EXPECT_TRUE(((Events & Event::StageChanged) != 0) == (Plant.Stage != Before), "announced exactly when it changed, at hour " + std::to_string(Hour));
			EXPECT_TRUE(((Events & Event::Died) != 0) == (Plant.Stage == EStage::Dead && Before != EStage::Dead), "a death is announced once");
			EXPECT_TRUE(Before != EStage::Dead || Events == Event::None, "nothing more happens to a dead plant");
			Changes += (Events & Event::StageChanged) != 0 ? 1 : 0;
			Deaths += (Events & Event::Died) != 0 ? 1 : 0;
		}
		EXPECT_TRUE(Deaths == (bWaters ? 0 : 1), "only the plant nobody waters dies");
		EXPECT_TRUE(!bWaters || Changes == 5, "a watered plant goes through all five stage changes");
	}
}

SIM_TEST("the pot loses the soil's drying plus what the plant drinks for its size, and keeps drying around a dead plant")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	const auto LostInAnHour = [&](EStage Stage, float Frame)
	{
		FPlant Plant = ContentPlant(Stage);
		Plant.Frame = Frame;
		AdvanceGameHour(Plant, Strain, Rules, FLight{ 1.f, 0.f });
		return 0.5 - static_cast<double>(Plant.Water);
	};
	EXPECT_NEAR(LostInAnHour(EStage::Seed, 0.f), 0.01, Close, "a seed drinks nothing: only the soil dries");
	EXPECT_NEAR(LostInAnHour(EStage::Vegetative, 0.5f), 0.02, Close, "a half-size plant drinks half of 0.02 more");
	EXPECT_NEAR(LostInAnHour(EStage::Vegetative, 1.f), 0.03, Close, "a full-size one drinks all of it");
	EXPECT_NEAR(LostInAnHour(EStage::Dead, 1.f), 0.01, Close, "a dead one drinks nothing");
	for (const EStage Stage : { EStage::Vegetative, EStage::Dead })
	{
		FPlant Dry = ContentPlant(Stage);
		Dry.Water = 0.005f;
		AdvanceGameHour(Dry, Strain, Rules, FLight{ 1.f, 0.f });
		EXPECT_TRUE(Dry.Water == 0.f, "and the pot stops at empty");
	}
}

SIM_TEST("thirst is announced once each time the pot dries past the comfort band")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	FPlant Plant = ContentPlant(EStage::Vegetative);
	Plant.Frame = 0.f;
	for (int Drying = 1; Drying <= 2; ++Drying)
	{
		Plant.Water = 0.325f; // 0.315, 0.305, then 0.295: under 0.3 in the third hour
		for (int Hour = 1; Hour <= 6; ++Hour)
		{
			const std::uint32_t Events = AdvanceGameHour(Plant, Strain, Rules, FLight{ 1.f, 0.f });
			EXPECT_TRUE(Events == (Hour == 3 ? Event::BecameThirsty : Event::None),
				"drying " + std::to_string(Drying) + ", hour " + std::to_string(Hour) + ": got events " + std::to_string(Events));
		}
	}
}

SIM_TEST("water past a full pot drains out and takes its share of the food with it")
{
	const FRules Rules = RoundRules();
	FPlant Plant = ContentPlant(EStage::Vegetative);
	Water(Plant, Rules, 0.25f);
	EXPECT_NEAR(Plant.Water, 0.75, Close, "a small pour stays in the pot");
	EXPECT_NEAR(Plant.Feed, 0.5, Close, "and washes out nothing");
	Water(Plant, Rules, 0.65f);
	EXPECT_NEAR(Plant.Water, 1.0, Close, "a big one fills it to the brim and no more");
	EXPECT_NEAR(Plant.Feed, 0.4, Close, "0.4 of a pot drained out, and half that share of the food went with it");
}

SIM_TEST("a day's light is the last 24 hours against the stage's full day, and a first day counts as if it went on the same way")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	FPlant New = ContentPlant(EStage::Vegetative, 0.f);
	New.LightHoursRecorded = 0;
	AdvanceGameHour(New, Strain, Rules, FLight{ 0.6f, 0.f });
	EXPECT_NEAR(New.LastDailyLight, 0.8, Close, "one hour at 0.6 is a day of 14.4 out of 18");
	AdvanceGameHour(New, Strain, Rules, FLight{ 0.f, 0.f });
	EXPECT_NEAR(New.LastDailyLight, 0.8, Close, "a dark second hour may be the start of its night, so it doesn't count against it yet");

	FPlant Old = ContentPlant(EStage::Vegetative, 0.6f);
	AdvanceGameHour(Old, Strain, Rules, FLight{ 0.f, 0.f });
	EXPECT_NEAR(Old.LastDailyLight, 23.0 * 0.6 / 18.0, Close, "after a day, a dark hour takes the place of one lit hour");
	for (int Hour = 0; Hour < HoursPerDay - 1; ++Hour)
	{
		EXPECT_GT(Old.LastDailyLight, 0.f, "some of the last day was lit");
		AdvanceGameHour(Old, Strain, Rules, FLight{ 0.f, 0.f });
	}
	EXPECT_TRUE(Old.LastDailyLight == 0.f, "a whole dark day leaves nothing");

	FPlant Flowering = ContentPlant(EStage::Flowering, 0.3f);
	AdvanceGameHour(Flowering, Strain, Rules, FLight{ 0.3f, 0.f });
	EXPECT_NEAR(Flowering.LastDailyLight, 0.6, Close, "in flower, 12 hours are a full day");
}

SIM_TEST("a new plant is allowed one night on its first day, so a seed planted at dusk comes through it unhurt")
{
	const FStrain Strain = RoundStrain();
	FRules Rules = RoundRules(); // a flowering day is 12 lit hours, so one night is 12 dark ones
	Rules.RoomLightLevel = 0.001f;
	// An hour with the pot kept watered, so only the light is in question.
	const auto Hour = [&Strain, &Rules](FPlant& Plant, float Light)
	{
		Plant.Water = 0.5f;
		Plant.RootWetness = 0.5f;
		AdvanceGameHour(Plant, Strain, Rules, FLight{ Light, 0.f });
	};
	const auto Hours = [&Hour](FPlant& Plant, int Count, float Light)
	{
		for (int Index = 0; Index < Count; ++Index)
		{
			Hour(Plant, Light);
		}
	};
	const auto New = []()
	{
		FPlant Plant = ContentPlant(EStage::Vegetative, 0.f);
		Plant.LightHoursRecorded = 0; // just up, with no day behind it
		return Plant;
	};
	const auto Unhurt = [](const FPlant& Plant)
	{
		return Plant.Stress == 0.f && Plant.Health == 1.f;
	};

	// Planted as the lamp goes off, with the closet door open for the planting.
	FPlant Dusk = New();
	Hour(Dusk, Rules.RoomLightLevel);
	Hours(Dusk, 10, 0.f);
	EXPECT_TRUE(Dusk.LastDailyLight == 0.f, "the night it came up in is no day's light");
	EXPECT_TRUE(Unhurt(Dusk), "and it doesn't stress or injure the plant");
	Hour(Dusk, 0.6f);
	EXPECT_NEAR(Dusk.LastDailyLight, (0.6 + 0.001) * 24.0 / 18.0, Close, "its first lit hour counts as a day that goes on the same way");
	Hours(Dusk, 11, 0.6f);
	EXPECT_TRUE(Unhurt(Dusk), "so the morning isn't a dim day either");
	Hour(Dusk, 0.f);
	EXPECT_NEAR(Dusk.LastDailyLight, (12.0 * 0.6 + 0.001) / 18.0, Close, "after 24 hours the night counts like any other: 12 lit hours of 24");
	EXPECT_TRUE(Unhurt(Dusk), "and that day is enough to live on");

	// Planted an hour before the lamp goes off: the night after it is the same night.
	FPlant Evening = New();
	Hour(Evening, 0.6f);
	Hours(Evening, 11, 0.f);
	EXPECT_NEAR(Evening.LastDailyLight, 0.8, Close, "one lit hour and a night are still a day of 14.4 out of 18");
	EXPECT_TRUE(Unhurt(Evening), "and the plant is unhurt");

	// One night, not a day: dark past a night's length counts as dark.
	FPlant Dark = New();
	Hours(Dark, 12, 0.f);
	EXPECT_TRUE(Unhurt(Dark), "12 dark hours are its one night");
	Hour(Dark, 0.f);
	EXPECT_GT(Dark.Stress, 0.f, "a 13th dark hour is a day with no light so far, and that stresses it");
	EXPECT_LT(Dark.Health, 1.f, "and injures it");
	FPlant Skimped = New();
	Hour(Skimped, 0.6f);
	Hours(Skimped, 13, 0.f);
	EXPECT_NEAR(Skimped.LastDailyLight, 0.4, Close, "one lit hour doesn't buy a day in the dark: the 13th dark hour halves it");

	// And a lamp that is on but far too dim is judged from its first hour, as it always was.
	FPlant Dim = New();
	Hour(Dim, 0.0375f);
	EXPECT_NEAR(Dim.LastDailyLight, 0.05, Close, "an hour at 0.0375 is a day of 0.9 out of 18");
	EXPECT_GT(Dim.Stress, 0.f, "a dim lamp stresses a new plant at once");
}

SIM_TEST("the worst problem sets the stress: a mild one only stresses the plant, a bad one injures it too, and each fades at its own rate")
{
	const FStrain Strain = RoundStrain();
	FRules Rules = RoundRules();
	Rules.SoilDryingPerGameDay = 0.f; // hold the water still, so each score is a round number
	struct FCase
	{
		const char* What;
		EStage Stage;
		float Water, Feed, Light, Burn;
		double Stress, Health, TipBurn; // the change in an hour
	};
	const double Rest = -0.01;             // stress and tip burn fade 0.24 a day
	const double Heal = 0.02 * (1 - 0.24); // health comes back 0.48 a day, slowed by the 0.24 stress left
	const FCase Cases[] = {
		{ "nothing wrong", EStage::Vegetative, 0.5f, 0.5f, 1.f, 0.f, Rest, Heal, Rest },
		{ "a little dry (score 0.5)", EStage::Vegetative, 0.2f, 0.5f, 1.f, 0.f, 0.01125, 0.0, Rest },
		{ "very dry (0.2)", EStage::Vegetative, 0.14f, 0.5f, 1.f, 0.f, 0.0225, -0.03, Rest },
		{ "soggy roots (0.75)", EStage::Vegetative, 0.85f, 0.5f, 1.f, 0.f, 0.001875, 0.0, Rest },
		{ "hungry (0.3)", EStage::Vegetative, 0.5f, 0.05f, 1.f, 0.f, 0.01875, -0.015, Rest },
		{ "overfed (0.5)", EStage::Vegetative, 0.5f, 1.f, 1.f, 0.f, 0.01125, 0.0, 0.015 },
		{ "nearly dark (0.2)", EStage::Vegetative, 0.5f, 0.5f, 0.0375f, 0.f, 0.0225, -0.03, Rest },
		{ "lamp too close (0.3)", EStage::Vegetative, 0.5f, 0.5f, 1.f, 0.7f, 0.01875, -0.015, 0.021 },
		{ "a little dry under a lamp too close (0.3)", EStage::Vegetative, 0.2f, 0.5f, 1.f, 0.7f, 0.01875, -0.015, 0.021 },
		{ "very dry under a lamp too close (0.2)", EStage::Vegetative, 0.14f, 0.5f, 1.f, 0.7f, 0.0225, -0.03, 0.021 },
		{ "hungry and a little dry (0.3)", EStage::Vegetative, 0.2f, 0.05f, 1.f, 0.f, 0.01875, -0.015, Rest },
		{ "a seed in the dark, unfed, under a lamp too close", EStage::Seed, 0.5f, 0.f, 0.f, 0.7f, Rest, Heal, Rest },
	};
	for (const FCase& Case : Cases)
	{
		FPlant Plant = ContentPlant(Case.Stage, Case.Light);
		Plant.Frame = 0.f;
		Plant.Water = Case.Water;
		Plant.RootWetness = Case.Water;
		Plant.Feed = Case.Feed;
		Plant.Health = 0.5f;
		Plant.Stress = 0.25f;
		Plant.TipBurn = 0.25f;
		AdvanceGameHour(Plant, Strain, Rules, FLight{ Case.Light, Case.Burn });
		EXPECT_NEAR(Plant.Stress, 0.25 + Case.Stress, Close, std::string("stress, ") + Case.What);
		EXPECT_NEAR(Plant.Health, 0.5 + Case.Health, Close, std::string("health, ") + Case.What);
		EXPECT_NEAR(Plant.TipBurn, 0.25 + Case.TipBurn, Close, std::string("burnt tips, ") + Case.What);
	}
}

SIM_TEST("the frame grows by the worst of water, food and light to live on, times health; buds by light, times the worst of water and food, times health")
{
	const FStrain Strain = RoundStrain();
	FRules Rules = RoundRules();
	Rules.SoilDryingPerGameDay = 0.f;
	FStrain Sipping = Strain;
	Sipping.WaterUsePerGameDay = 0.f;
	struct FCase
	{
		const char* What;
		float Water, Feed, Light, Health;
		double FrameCare, BudCare;
	};
	// Light is per hour; in flower, 12 hours of 1 are a full day, so 0.4 every hour is a day of 0.8.
	const FCase Cases[] = {
		{ "perfect care", 0.5f, 0.5f, 1.f, 1.f, 1.0, 1.0 },
		{ "half health", 0.5f, 0.5f, 1.f, 0.5f, 0.5, 0.5 },
		{ "a little dry", 0.2f, 0.5f, 1.f, 1.f, 0.5, 0.5 },
		{ "hungry", 0.5f, 0.05f, 1.f, 1.f, 0.3, 0.3 },
		{ "hungry and a little dry", 0.2f, 0.05f, 1.f, 1.f, 0.3, 0.3 },
		{ "a weaker lamp slows the buds but not the frame", 0.5f, 0.5f, 0.4f, 1.f, 1.0, 0.8 },
		{ "too little light to live on", 0.5f, 0.5f, 0.05f, 1.f, 0.4, 0.1 },
		{ "a little dry, weaker lamp, half health", 0.2f, 0.5f, 0.4f, 0.5f, 0.25, 0.2 },
	};
	for (const FCase& Case : Cases)
	{
		FPlant Plant = ContentPlant(EStage::Flowering, Case.Light);
		Plant.Water = Case.Water;
		Plant.RootWetness = Case.Water;
		Plant.Feed = Case.Feed;
		Plant.Health = Case.Health;
		Plant.Frame = 0.4f;
		Plant.BudGrams = 3.f;
		Plant.Stress = 0.5f;
		Plant.FlowerStatHours = 10.f;
		Plant.FlowerCareSum = 7.f;
		Plant.FlowerStressSum = 2.f;
		Plant.FlowerLightSum = 6.f;
		AdvanceGameHour(Plant, Sipping, Rules, FLight{ Case.Light, 0.f });
		const double Frame = 0.4 + 0.01 * Case.FrameCare * 0.4 * 0.6; // 0.24 a day, slowing as it fills out
		EXPECT_NEAR(Plant.Frame, Frame, Close, std::string("frame, ") + Case.What);
		EXPECT_NEAR(Plant.BudGrams, 3.0 + Frame * Case.BudCare, Close, std::string("buds, 1 g an hour on a full frame, ") + Case.What);
		EXPECT_NEAR(Plant.FlowerStatHours, 11.0, Close, std::string("hours in flower, ") + Case.What);
		EXPECT_NEAR(Plant.FlowerCareSum, 7.0 + Case.BudCare, Close, std::string("care remembered for the harvest, ") + Case.What);
		EXPECT_NEAR(Plant.FlowerStressSum, 2.0 + static_cast<double>(Plant.Stress), Close, std::string("stress remembered, ") + Case.What);
		EXPECT_NEAR(Plant.FlowerLightSum, 6.0 + static_cast<double>(Plant.LastDailyLight), Close, std::string("light remembered, ") + Case.What);
	}
}

SIM_TEST("a plant eats for its size and how well it is doing, and with feeding switched off it eats nothing")
{
	const FStrain Strain = RoundStrain();
	FRules Rules = RoundRules();
	FPlant Plant = ContentPlant(EStage::Vegetative);
	AdvanceGameHour(Plant, Strain, Rules, FLight{ 1.f, 0.f });
	EXPECT_TRUE(Plant.Feed == 0.5f, "version one switches feeding off with a multiplier of 0");
	Rules.FeedUseMultiplier = 2.f;
	Plant = ContentPlant(EStage::Vegetative);
	Plant.Health = 0.5f;
	AdvanceGameHour(Plant, Strain, Rules, FLight{ 1.f, 0.f });
	EXPECT_NEAR(Plant.Feed, 0.5 - 0.01 * 2.0 * 0.5 * 0.5, Close, "0.24 a day, doubled, for half a frame at half health");
}

SIM_TEST("long, thin stems come from the average shortage of light over all the hours it grew")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	FPlant Plant = ContentPlant(EStage::Vegetative, 0.375f); // 24 hours of 0.375 are half of 18
	Plant.Legginess = 0.2f;
	Plant.GrowthHours = 29.f;
	AdvanceGameHour(Plant, Strain, Rules, FLight{ 0.375f, 0.f });
	EXPECT_NEAR(Plant.Legginess, (0.2 * 29.0 + 0.5) / 30.0, Close, "one hour at half light among thirty");
	EXPECT_NEAR(Plant.GrowthHours, 30.0, Close, "hours it has grown");
	EXPECT_NEAR(HeightCm(Plant, Strain, Rules), 100.0 * static_cast<double>(Plant.Frame) * (1.0 + 0.5 * 0.21), 1e-3, "and it stands taller for it");
}

SIM_TEST("buds keep gaining through the ripe window and stop when it ends; the frame stops at ripe")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	FPlant Ripe = ContentPlant(EStage::Ripe);
	Ripe.FlowerProgress = 1.1f;
	Ripe.BudGrams = 10.f;
	FPlant Overripe = Ripe;
	Overripe.Stage = EStage::Overripe;
	Overripe.FlowerProgress = 1.6f;
	AdvanceGameHour(Ripe, Strain, Rules, FLight{ 1.f, 0.f });
	AdvanceGameHour(Overripe, Strain, Rules, FLight{ 1.f, 0.f });
	EXPECT_NEAR(Ripe.BudGrams, 10.5, Close, "half a frame puts on half a gram an hour while ripe");
	EXPECT_TRUE(Overripe.BudGrams == 10.f, "and nothing once overripe");
	EXPECT_TRUE(Ripe.Frame == 0.5f && Overripe.Frame == 0.5f, "neither grows taller");
	EXPECT_NEAR(Ripe.FlowerProgress, 1.1 + 1.0 / 64.0, Close, "ripeness moves on");
	EXPECT_NEAR(Overripe.FlowerProgress, 1.6 + 1.0 / 64.0, Close, "and goes on after the window");
}

SIM_TEST("there is something to cut only once a flowering plant has buds, however few")
{
	FPlant Plant = ContentPlant(EStage::Flowering);
	EXPECT_TRUE(!CanHarvest(Plant), "no buds yet");
	Plant.BudGrams = 0.2f;
	EXPECT_TRUE(CanHarvest(Plant), "a fifth of a gram is enough");
	Plant.Stage = EStage::Vegetative;
	EXPECT_TRUE(!CanHarvest(Plant), "but not before it flowers");
}

SIM_TEST("potency by when it's cut: from the early share up to full at ripe, full through the window, then a share lost each day after it")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	const auto PotencyAt = [&](EStage Stage, float Progress)
	{
		FPlant Plant = ContentPlant(Stage);
		Plant.FlowerProgress = Progress;
		Plant.BudGrams = 10.f;
		Plant.FlowerStatHours = 10.f; // ten perfect hours: nothing but ripeness decides
		Plant.FlowerCareSum = 10.f;
		Plant.FlowerLightSum = 10.f;
		return HarvestOrFail(Plant, Strain, Rules).PotencyPercent;
	};
	EXPECT_NEAR(PotencyAt(EStage::Flowering, 0.f), 12.0, 1e-4, "0.6 of 20% on the first day of flowering");
	EXPECT_NEAR(PotencyAt(EStage::Flowering, 0.5f), 16.0, 1e-4, "half way there");
	EXPECT_NEAR(PotencyAt(EStage::Ripe, 1.f), 20.0, 1e-4, "full at ripe");
	EXPECT_NEAR(PotencyAt(EStage::Ripe, 1.49f), 20.0, 1e-4, "and to the end of the window");
	const float OneDay = 24.f / 64.f;
	EXPECT_NEAR(PotencyAt(EStage::Overripe, 1.5f + OneDay), 19.0, 1e-4, "a twentieth lost a day later");
	EXPECT_NEAR(PotencyAt(EStage::Overripe, 1.5f + 3.f * OneDay), 17.0, 1e-4, "three days later");
	EXPECT_TRUE(PotencyAt(EStage::Overripe, 1.5f + 30.f * OneDay) == 0.f, "and never below nothing");
}

SIM_TEST("the harvest remembers the whole of flowering: its average care, stress and light, not the last hour's")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	FPlant Plant = ContentPlant(EStage::Ripe);
	Plant.FlowerProgress = 1.f;
	Plant.BudGrams = 12.f;
	Plant.Stress = 1.f;         // a terrible last hour...
	Plant.LastDailyLight = 0.f;
	Plant.FlowerStatHours = 10.f; // ...after ten good ones
	Plant.FlowerCareSum = 9.f;
	Plant.FlowerStressSum = 5.f;
	Plant.FlowerLightSum = 8.f;
	FBatch Batch;
	EXPECT_TRUE(Harvest(Plant, Strain, Rules, 0.7f, Batch), "ripe enough to cut");
	EXPECT_NEAR(Batch.PotencyPercent, 20.0 * (1.0 - 0.4 * 0.5 - 0.2 * 0.2), 1e-4, "half stressed and a fifth short of light");
	EXPECT_NEAR(Batch.Care, 0.9, Close, "care");
	EXPECT_NEAR(Batch.DryGrams, 12.0, Close, "every gram it grew");
	EXPECT_NEAR(Batch.TrimQuality, 0.7, Close, "the trim");
	EXPECT_NEAR(Batch.AromaPotential, 50.0, Close, "the strain's aroma");
	EXPECT_NEAR(Batch.Consistency, 80.0, Close, "and how alike its plants are");

	Plant.FlowerStressSum = 0.f;
	Plant.FlowerLightSum = 10.f;
	EXPECT_NEAR(HarvestOrFail(Plant, Strain, Rules).PotencyPercent, 20.0, 1e-4, "no stress and full light keep it all");
}

SIM_TEST("the report card: each score, and the overall as their weighted average")
{
	const FRules Rules = RoundRules();
	FBatch Batch;
	Batch.DryGrams = 8.8f;
	Batch.Moisture = 0.12f;
	Batch.PotencyPercent = 15.f;
	Batch.Care = 0.6f;
	Batch.AromaPotential = 50.f;
	Batch.AromaKeep = 0.8f;
	Batch.TrimQuality = 0.9f;
	Batch.Consistency = 80.f;
	Batch.MoldDays = 2.f;
	const FQuality Quality = GradeBatch(Batch, Rules);
	EXPECT_NEAR(Quality.PotencyPercent, 15.0, 1e-3, "% THC");
	EXPECT_NEAR(Quality.Potency, 60.0, 1e-3, "potency, 4 points a percent");
	EXPECT_NEAR(Quality.Aroma, 36.0, 1e-3, "aroma: half, times 0.9 for its care, times what it kept");
	EXPECT_NEAR(Quality.Look, 72.0, 1e-3, "look: 0.6 of it care, 0.4 the trim");
	EXPECT_NEAR(Quality.Smoothness, 60.0, 1e-3, "smoothness: a good dry");
	EXPECT_NEAR(Quality.Safety, 70.0, 1e-3, "safety: two days of mold");
	EXPECT_NEAR(Quality.Consistency, 80.0, 1e-3, "consistency");
	EXPECT_NEAR(Quality.Overall, (60.0 * 3 + 36.0 * 2 + 72.0 * 4 + 60.0 * 7 + 70.0 * 5 + 80.0 * 6) / 27.0, 1e-3, "the overall score");
	EXPECT_TRUE(Quality.Grade == EGrade::Good, "which grades Good");
	EXPECT_NEAR(Quality.WeightGrams, 10.0, 1e-3, "10 g on the scale, 1.2 g of it water");
	EXPECT_TRUE(Quality.bReadyToSell, "dry enough to sell");

	Batch.PotencyPercent = 0.5f;
	Batch.DryGrams = 0.44f;
	const FQuality Weak = GradeBatch(Batch, Rules);
	EXPECT_NEAR(Weak.PotencyPercent, 0.5, 1e-4, "half a percent is half a percent");
	EXPECT_NEAR(Weak.Potency, 2.0, 1e-4, "and scores 2");
	EXPECT_TRUE(Weak.bReadyToSell, "half a gram can be sold");
	Batch.PotencyPercent = 40.f;
	EXPECT_NEAR(GradeBatch(Batch, Rules).Potency, 100.0, 1e-3, "no score passes 100");
	EXPECT_NEAR(TakeGrams(Batch, 0.2f), 0.2, Close, "a pinch of 0.2 g comes out");
	EXPECT_NEAR(WeightGrams(Batch), 0.3, Close, "and leaves the rest");
}

SIM_TEST("what players see is the plant itself: size, height, buds, burnt tips, thin stems and how heavy the pot feels")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	FPlant Plant = ContentPlant(EStage::Flowering);
	Plant.Frame = 0.4f;
	Plant.BudGrams = 16.f;
	Plant.TipBurn = 0.3f;
	Plant.Legginess = 0.2f;
	Plant.Water = 0.55f;
	Plant.LastWaterScore = 0.7f;
	const FLook Look = LookOf(Plant, Strain, Rules);
	EXPECT_TRUE(Look.Stage == EStage::Flowering, "stage");
	EXPECT_NEAR(Look.Size, 0.4, Close, "size");
	EXPECT_NEAR(Look.HeightCm, 100.0 * 0.4 * 1.1, 1e-3, "height");
	EXPECT_NEAR(Look.BudFill, 0.25, Close, "16 g of the strain's 64");
	EXPECT_NEAR(Look.TipBurn, 0.3, Close, "burnt tips");
	EXPECT_NEAR(Look.Legginess, 0.2, Close, "thin stems");
	EXPECT_NEAR(Look.WaterLevel, 0.55, Close, "the pot's weight");
	EXPECT_NEAR(Look.Droop, 0.3, Close, "droop is the water score it is missing");
}

SIM_TEST("leaves yellow from poor health or hunger, whichever is worse; a dead plant is all yellow and hanging")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	const auto YellowOf = [&](EStage Stage, float Health, float Feed)
	{
		FPlant Plant = ContentPlant(Stage);
		Plant.Health = Health;
		Plant.Feed = Feed;
		return LookOf(Plant, Strain, Rules).Yellowing;
	};
	EXPECT_NEAR(YellowOf(EStage::Vegetative, 1.f, 0.5f), 0.0, Close, "healthy and fed");
	EXPECT_NEAR(YellowOf(EStage::Vegetative, 0.7f, 0.5f), 0.3, Close, "poor health");
	EXPECT_NEAR(YellowOf(EStage::Vegetative, 1.f, 0.1f), 0.75, Close, "a quarter of the food it needs");
	EXPECT_NEAR(YellowOf(EStage::Vegetative, 1.f, 0.f), 1.0, Close, "no food at all");
	EXPECT_NEAR(YellowOf(EStage::Seedling, 0.7f, 0.1f), 0.75, Close, "both: hunger is worse");
	EXPECT_NEAR(YellowOf(EStage::Vegetative, 0.2f, 0.3f), 0.8, Close, "both: health is worse");
	EXPECT_NEAR(YellowOf(EStage::Seed, 1.f, 0.f), 0.0, Close, "a seed doesn't hunger");
	const FLook Dead = LookOf(ContentPlant(EStage::Dead), Strain, Rules);
	EXPECT_TRUE(Dead.Droop == 1.f && Dead.Yellowing == 1.f, "dead, whatever the pot still holds");
}

SIM_TEST("under the loupe: clear turns cloudy up to ripe, then amber, half amber when the window ends")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RoundRules();
	const auto Check = [&](EStage Stage, float Progress, double Clear, double Cloudy, double Amber, const std::string& What)
	{
		FPlant Plant = ContentPlant(Stage);
		Plant.FlowerProgress = Progress;
		const FLook Look = LookOf(Plant, Strain, Rules);
		EXPECT_NEAR(Look.ClearShare, Clear, Close, What + ": clear");
		EXPECT_NEAR(Look.CloudyShare, Cloudy, Close, What + ": cloudy");
		EXPECT_NEAR(Look.AmberShare, Amber, Close, What + ": amber");
	};
	Check(EStage::Vegetative, 0.f, 1.0, 0.0, 0.0, "before flowering");
	Check(EStage::Flowering, 0.25f, 0.75, 0.25, 0.0, "a quarter through flowering");
	Check(EStage::Ripe, 1.f, 0.0, 1.0, 0.0, "just ripe");
	Check(EStage::Ripe, 1.25f, 0.0, 0.75, 0.25, "half way through the window");
	Check(EStage::Overripe, 1.5f, 0.0, 0.5, 0.5, "as the window ends");
	Check(EStage::Overripe, 1.75f, 0.0, 0.25, 0.75, "past it");
	Check(EStage::Overripe, 3.f, 0.0, 0.0, 1.0, "long past it");
	Check(EStage::Dead, 0.25f, 0.75, 0.25, 0.0, "a plant that died in flower keeps its buds as they were");
	Check(EStage::Dead, 0.f, 1.0, 0.0, 0.0, "one that died before flowering has none");
}

namespace
{
	// The hour (1 is the first) a plant that is old enough to flower does so under a lamp
	// timed by bLit, after a day of constant light. 0 if it is still vegetative after ten days.
	int FlowersAtHour(bool (*bLit)(int Hour))
	{
		const FRules Rules = RoundRules();
		const FStrain& Strain = StrainRow("QuietNeighbor");
		FPlant Plant = ContentPlant(EStage::Vegetative);
		Plant.StageHours = Strain.VegDays * HoursPerDay;
		for (int Hour = 0; Hour < Days(10); ++Hour)
		{
			Plant.Water = 0.5f;
			AdvanceGameHour(Plant, Strain, Rules, FLight{ bLit(Hour) ? 1.f : 0.f, 0.f });
			if (Plant.Stage != EStage::Vegetative)
			{
				return Plant.Stage == EStage::Flowering ? Hour + 1 : 0;
			}
		}
		return 0;
	}
}

SIM_TEST("flowering needs one unbroken night, not the same dark hours in pieces")
{
	const auto Steady = [](int Hour) { return Hour % HoursPerDay < 12; };
	const auto NightOverMidnight = [](int Hour) { return (Hour + 18) % HoursPerDay < 12; };
	const auto SixOnSixOff = [](int Hour) { return Hour / 6 % 2 == 0; };
	const auto OneLampCheck = [](int Hour) { return Hour % HoursPerDay < 12 || Hour == 18; };
	const auto NightlyLampCheck = [](int Hour) { return Hour % HoursPerDay < 12 || Hour % HoursPerDay == 18; };

	EXPECT_NEAR(FlowersAtHour(Steady), 24, 0, "12 on, 12 off flowers at the end of the first night");
	EXPECT_NEAR(FlowersAtHour(NightOverMidnight), 24, 0, "a daily night that the 24-hour record cuts in two still counts as one");
	EXPECT_NEAR(FlowersAtHour(SixOnSixOff), 0, 0, "two 6-hour nights a day never flower");
	EXPECT_TRUE(FlowersAtHour(OneLampCheck) > 24, "one lit hour in the middle of the night puts it off");
	EXPECT_NEAR(FlowersAtHour(NightlyLampCheck), 0, 0, "a lamp check every night stops it flowering at all");
}

// ---------------------------------------------------------------------------
// Broken nights (docs/proposals/broken-nights.md)
// ---------------------------------------------------------------------------

namespace
{
	// Round numbers: a fully stable strain needs 3 broken nights, a good night undoes half
	// of one, and male flowers take one in-game day to open.
	FRules NightRules()
	{
		FRules Rules = RoundRules();
		Rules.BrokenNightsToMaleFlowers = 3.f;
		Rules.UnstableStrainNightShare = 0.25f;
		Rules.GoodNightFade = 0.5f;
		Rules.MaleFlowersOpenGameDays = 1.f;
		return Rules;
	}

	// Quiet Neighbor with every plant alike, so the round numbers above apply as they are.
	FStrain StablePhotoperiod()
	{
		FStrain Strain = StrainRow("QuietNeighbor");
		Strain.Stability = 100.f;
		return Strain;
	}

	struct FNightRun
	{
		FPlant Plant;
		int BrokenNights = 0;
		int GrewAtHour = 0;   // the hour (1 is the first) male flowers showed; 0 if they never did
		int OpenedAtHour = 0; // the hour they opened; 0 if they never did
		std::uint32_t Seen = Event::None;
	};

	// Keeps a plant watered and fed under a lamp timed by bLit, hour by hour, and notes what it signals.
	void RunNights(FNightRun& Run, const FStrain& Strain, const FRules& Rules, int FromHour, int ToHour,
		const std::function<bool(int)>& bLit)
	{
		for (int Hour = FromHour; Hour < ToHour; ++Hour)
		{
			Run.Plant.Water = 0.5f;
			Run.Plant.Feed = 0.5f;
			const std::uint32_t Events = AdvanceGameHour(Run.Plant, Strain, Rules, FLight{ bLit(Hour) ? 1.f : 0.f, 0.f });
			Run.Seen |= Events;
			Run.BrokenNights += Events & Event::NightBroken ? 1 : 0;
			if ((Events & Event::GrewMaleFlowers) && Run.GrewAtHour == 0)
			{
				Run.GrewAtHour = Hour + 1;
			}
			if ((Events & Event::MaleFlowersOpened) && Run.OpenedAtHour == 0)
			{
				Run.OpenedAtHour = Hour + 1;
			}
		}
	}

	FNightRun FlowerUnder(const FStrain& Strain, const FRules& Rules, int Hours, const std::function<bool(int)>& bLit)
	{
		FNightRun Run;
		Run.Plant = ContentPlant(EStage::Flowering);
		RunNights(Run, Strain, Rules, 0, Hours, bLit);
		return Run;
	}

	bool Steady(int Hour)
	{
		return Hour % HoursPerDay < 12;
	}

	// 12 on, 12 off, with the lamp switched on for one hour in the middle of the dark.
	bool LampCheckEveryNight(int Hour)
	{
		return Hour % HoursPerDay < 12 || Hour % HoursPerDay == 18;
	}
}

SIM_TEST("broken nights: a steady timer never breaks one, whatever hour it starts and however long the night")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	for (int Offset = 0; Offset < HoursPerDay; ++Offset)
	{
		for (int LitHours : { 8, 10, 12 })
		{
			// As in play: a grown plant that starts flowering under this timer, whatever hour that is.
			FNightRun Run;
			Run.Plant = ContentPlant(EStage::Vegetative);
			Run.Plant.StageHours = Strain.VegDays * HoursPerDay;
			RunNights(Run, Strain, Rules, 0, Days(20), [=](int Hour) { return (Hour + Offset) % HoursPerDay < LitHours; });
			const std::string What = std::to_string(LitHours) + " lit hours, starting " + std::to_string(Offset) + " hours in";
			EXPECT_TRUE(Run.Plant.Stage == EStage::Flowering, "the plant is still flowering, " + What);
			EXPECT_NEAR(Run.BrokenNights, 0, 0, "no broken night, " + What);
			EXPECT_NEAR(Run.Plant.NightTrouble, 0.0, 0.0, "no night trouble, " + What);
			EXPECT_TRUE(!Run.Plant.bMaleFlowers
				&& !(Run.Seen & (Event::NightBroken | Event::GrewMaleFlowers | Event::MaleFlowersOpened)), "no male flowers and no signal, " + What);
		}
	}
}

SIM_TEST("broken nights: a steady timer breaks no night of a plant that comes of age under it, or of one with no light on record")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	const std::uint32_t NightSignals = Event::NightBroken | Event::GrewMaleFlowers | Event::MaleFlowersOpened;
	for (int Start = 0; Start < HoursPerDay; ++Start)
	{
		for (int LitHours : { 8, 10, 12 })
		{
			const auto Timer = [=](int Hour) { return Hour % HoursPerDay < LitHours; };
			const std::string What = std::to_string(LitHours) + " lit hours, " + std::to_string(Start) + " hours into the day";

			// A young plant that has lived under the timer for days and is old enough to flower at this hour.
			FNightRun Grown;
			Grown.Plant = ContentPlant(EStage::Vegetative);
			RunNights(Grown, Strain, Rules, 0, Days(2) + Start, Timer);
			EXPECT_TRUE(Grown.Plant.Stage == EStage::Vegetative, "it is still too young to flower, " + What);
			Grown.Plant.StageHours = Strain.VegDays * HoursPerDay;
			RunNights(Grown, Strain, Rules, Days(2) + Start, Days(22), Timer);
			EXPECT_TRUE(Grown.Plant.Stage == EStage::Flowering && !(Grown.Seen & NightSignals) && Grown.Plant.NightTrouble == 0.f,
				"it flowers with no broken night, " + What);

			// A flowering plant with nothing on record, as a save without its light history loads.
			FNightRun Bare;
			Bare.Plant = ContentPlant(EStage::Flowering);
			Bare.Plant.LightHoursRecorded = 0;
			RunNights(Bare, Strain, Rules, Start, Start + Days(20), Timer);
			EXPECT_TRUE(Bare.Plant.Stage == EStage::Flowering && !(Bare.Seen & NightSignals) && Bare.Plant.NightTrouble == 0.f,
				"a plant with no light on record has no broken night, " + What);
		}
	}
}

SIM_TEST("broken nights: a plant that starts flowering when the timer changes is blamed for a night cut short, and never for the old timing")
{
	// 18 on, 6 off, then 12 on, 12 off from a chosen hour: every change of timer a player can make.
	// Dark hours of the old night and the new one together can start a plant flowering. If the lamp
	// then comes on before that night is whole, it's a broken night like any other, and the only one.
	int CutShort = 0;
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	for (int ChangeAt = 24; ChangeAt < 48; ++ChangeAt)
	{
		for (int Offset = 0; Offset < HoursPerDay; ++Offset)
		{
			FNightRun Run;
			Run.Plant = ContentPlant(EStage::Vegetative);
			Run.Plant.StageHours = Strain.VegDays * HoursPerDay;
			const auto Timer = [=](int Hour)
			{ return Hour < ChangeAt ? Hour % HoursPerDay < 18 : (Hour - ChangeAt + Offset) % HoursPerDay < 12; };
			int Started = 0; // the hour it was in when it started flowering
			while (Started < Days(12))
			{
				RunNights(Run, Strain, Rules, Started, Started + 1, Timer);
				if (Run.Plant.Stage == EStage::Flowering)
				{
					break;
				}
				++Started;
			}
			const std::string What = "timer changed at hour " + std::to_string(ChangeAt) + ", " + std::to_string(Offset) + " hours into its day";
			EXPECT_TRUE(Run.Plant.Stage == EStage::Flowering, "it started flowering, " + What);
			int DarkInARow = 0; // of the night it started in
			for (int Hour = Started; Hour >= 0 && !Timer(Hour); --Hour)
			{
				++DarkInARow;
			}
			const bool bInTheDark = DarkInARow > 0;
			for (int Hour = Started + 1; bInTheDark && DarkInARow < 12 && !Timer(Hour); ++Hour)
			{
				++DarkInARow;
			}
			const int Expected = bInTheDark && DarkInARow < 12 ? 1 : 0;
			CutShort += Expected;
			RunNights(Run, Strain, Rules, Started + 1, Days(12), Timer);
			EXPECT_NEAR(Run.BrokenNights, Expected, 0, "a night cut short counts once and nothing else does, " + What);
		}
	}
	std::printf("    %d of %d changes cut the first night short\n", CutShort, HoursPerDay * HoursPerDay);
	EXPECT_TRUE(CutShort > 0 && CutShort < 30, "which few changes of the timer do");
}

SIM_TEST("broken nights: three of them grow male flowers, which open a day later")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	EXPECT_NEAR(BrokenNightGain(Strain, Rules), 1.0 / 3.0, 1e-6, "a stable strain is a third of the way after one broken night");

	FNightRun Run = FlowerUnder(Strain, Rules, Days(2), LampCheckEveryNight);
	EXPECT_NEAR(Run.BrokenNights, 2, 0, "one lit hour in the dark breaks the night, once a day");
	EXPECT_NEAR(Run.Plant.NightTrouble, 2.0 / 3.0, 1e-6, "two broken nights are two thirds of the way");
	EXPECT_TRUE(!Run.Plant.bMaleFlowers && !LookOf(Run.Plant, Strain, Rules).bMaleFlowers, "and show nothing yet");

	RunNights(Run, Strain, Rules, Days(2), Days(3), LampCheckEveryNight);
	EXPECT_NEAR(Run.GrewAtHour, Days(3), 0, "the third broken night grows male flowers");
	EXPECT_NEAR(Run.Plant.NightTrouble, 1.0, 0.0, "with the trouble full");
	FLook Look = LookOf(Run.Plant, Strain, Rules);
	EXPECT_TRUE(Look.bMaleFlowers && Look.MaleFlowersOpen < 0.01f, "they show on the plant, closed");
	EXPECT_TRUE(!HasOpenMaleFlowers(Run.Plant), "and shed nothing yet");

	RunNights(Run, Strain, Rules, Days(3), Days(4) - 1, Steady);
	EXPECT_TRUE(Run.OpenedAtHour == 0 && !HasOpenMaleFlowers(Run.Plant), "an hour short of a day they are still closed");
	EXPECT_GT(LookOf(Run.Plant, Strain, Rules).MaleFlowersOpen, 0.9f, "but swollen");
	RunNights(Run, Strain, Rules, Days(4) - 1, Days(6), Steady);
	EXPECT_NEAR(Run.OpenedAtHour, Days(4), 0, "they open one in-game day after showing, good nights or not");
	EXPECT_TRUE(HasOpenMaleFlowers(Run.Plant), "and stay open");
	EXPECT_NEAR(LookOf(Run.Plant, Strain, Rules).MaleFlowersOpen, 1.0, 0.0, "which the look shows");

	// A timer left on long days is the same mistake as a light in the dark.
	const FNightRun LongDays = FlowerUnder(Strain, Rules, Days(3), [](int Hour) { return Hour % HoursPerDay < 13; });
	EXPECT_NEAR(LongDays.GrewAtHour, Days(3), 0, "13 lit hours a day breaks every night too");
}

SIM_TEST("broken nights: good nights forgive a slip, and trouble that keeps coming back adds up")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();

	const auto OneSlip = [](int Hour) { return Steady(Hour) || Hour == 18; };
	FNightRun Slip = FlowerUnder(Strain, Rules, Days(1), OneSlip);
	EXPECT_NEAR(Slip.Plant.NightTrouble, 1.0 / 3.0, 1e-6, "one slip is a third of the way");
	RunNights(Slip, Strain, Rules, Days(1), Days(2), OneSlip);
	EXPECT_NEAR(Slip.Plant.NightTrouble, 1.0 / 6.0, 1e-6, "one good night undoes half of it");
	RunNights(Slip, Strain, Rules, Days(2), Days(20), OneSlip);
	EXPECT_NEAR(Slip.Plant.NightTrouble, 0.0, 0.0, "and the second the rest");
	EXPECT_TRUE(Slip.BrokenNights == 1 && Slip.GrewAtHour == 0, "so a single slip never grows male flowers");

	// A night longer than it has to be is still one good night: 10 on, 14 off undoes half a slip a night.
	const auto LongNights = [](int Hour) { return Hour % HoursPerDay < 10 || Hour == 18; };
	FNightRun Long = FlowerUnder(Strain, Rules, Days(1), LongNights);
	EXPECT_NEAR(Long.Plant.NightTrouble, 1.0 / 3.0, 1e-6, "one slip under long nights is a third of the way too");
	RunNights(Long, Strain, Rules, Days(1), Days(2), LongNights);
	EXPECT_NEAR(Long.Plant.NightTrouble, 1.0 / 6.0, 1e-6, "and one 14-hour night undoes half of it, not more");

	// A lamp check every other night: each pair of nights leaves the plant a sixth worse off.
	const auto EveryOtherNight = [](int Hour) { return Steady(Hour) || (Hour % HoursPerDay == 18 && Hour / HoursPerDay % 2 == 0); };
	const FNightRun Other = FlowerUnder(Strain, Rules, Days(20), EveryOtherNight);
	EXPECT_NEAR(Other.GrewAtHour, Days(9), 0, "every other night broken grows male flowers on the fifth one");
}

SIM_TEST("broken nights: picking male flowers off saves the buds until the next broken night")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();

	FPlant None = ContentPlant(EStage::Flowering);
	EXPECT_TRUE(!PickMaleFlowers(None), "there is nothing to pick on a plant without them");

	FNightRun Run = FlowerUnder(Strain, Rules, Days(3) + 6, LampCheckEveryNight);
	EXPECT_TRUE(Run.Plant.bMaleFlowers && PickMaleFlowers(Run.Plant), "closed male flowers can be picked off");
	EXPECT_TRUE(!Run.Plant.bMaleFlowers && Run.Plant.MaleFlowersOpen == 0.f, "and are gone");
	EXPECT_NEAR(Run.Plant.NightTrouble, 1.0, 0.0, "but the plant is as troubled as before");

	FNightRun Fixed = Run;
	RunNights(Fixed, Strain, Rules, Days(3) + 6, Days(20), Steady);
	EXPECT_TRUE(!Fixed.Plant.bMaleFlowers && Fixed.OpenedAtHour == 0, "with the timer fixed they never come back");
	EXPECT_NEAR(Fixed.Plant.NightTrouble, 0.0, 0.0, "and the trouble fades");

	FNightRun Again = Run;
	Again.GrewAtHour = 0;
	RunNights(Again, Strain, Rules, Days(3) + 6, Days(4), LampCheckEveryNight);
	EXPECT_NEAR(Again.GrewAtHour, Days(4), 0, "with the timer still wrong they are back the next morning");

	RunNights(Run, Strain, Rules, Days(3) + 6, Days(6), LampCheckEveryNight);
	EXPECT_TRUE(HasOpenMaleFlowers(Run.Plant) && !PickMaleFlowers(Run.Plant), "once they have opened it is too late to pick them");
	EXPECT_TRUE(Run.Plant.bMaleFlowers, "and they stay");
}

SIM_TEST("broken nights: unstable strains go sooner, and the table's numbers give the nights the design page says")
{
	FStrain Unstable = StablePhotoperiod();
	Unstable.Stability = 0.f;
	FRules Rules = NightRules();
	EXPECT_NEAR(BrokenNightGain(Unstable, Rules), 1.0, 0.0, "a quarter of three nights is less than one night, so one is enough");
	Rules.BrokenNightsToMaleFlowers = 8.f;
	EXPECT_NEAR(BrokenNightGain(Unstable, Rules), 0.5, 1e-6, "a fully unstable strain needs a quarter of the nights: 2 of 8");
	Unstable.Stability = 50.f;
	EXPECT_NEAR(BrokenNightGain(Unstable, Rules), 1.0 / 5.0, 1e-6, "and one halfway needs 5 of 8");
	Rules.UnstableStrainNightShare = 0.f;
	Unstable.Stability = 0.f;
	EXPECT_NEAR(BrokenNightGain(Unstable, Rules), 1.0, 0.0, "a share of 0 means one night for a fully unstable strain, not never");

	struct FCase { const char* RulesName; const char* Strain; int Nights; };
	for (const FCase& Case : { FCase{ "Standard", "QuietNeighbor", 3 }, FCase{ "Standard", "RentParty", 3 }, FCase{ "Standard", "Bagseed", 2 },
			FCase{ "Demo", "QuietNeighbor", 1 }, FCase{ "Demo", "RentParty", 1 }, FCase{ "Demo", "Bagseed", 1 } })
	{
		// Slowed right down so the plant is still flowering when the nights have been counted.
		FRules Row = RulesRow(Case.RulesName);
		Row.BiologySpeed = 1.f;
		const FNightRun Run = FlowerUnder(StrainRow(Case.Strain), Row, Days(6), LampCheckEveryNight);
		EXPECT_NEAR(Run.GrewAtHour, Days(static_cast<float>(Case.Nights)), 0,
			std::string(Case.Strain) + " on the " + Case.RulesName + " row grows male flowers after this many broken nights");
	}
}

SIM_TEST("broken nights: autoflowers, males, plants not in flower and version one are left alone")
{
	const FRules Rules = NightRules();
	const auto NeverDark = [](int) { return true; };

	const FNightRun Auto = FlowerUnder(StrainRow("ShortNotice"), Rules, Days(10), NeverDark);
	EXPECT_TRUE(Auto.Seen == Event::None || Auto.Seen == Event::StageChanged, "an autoflower under constant light signals nothing about nights");
	EXPECT_TRUE(Auto.Plant.NightTrouble == 0.f && !Auto.Plant.bMaleFlowers, "and has no night trouble");
	EXPECT_NEAR(BrokenNightGain(StrainRow("ShortNotice"), Rules), 0.0, 0.0, "the rule doesn't apply to it");

	FStrain Male = StablePhotoperiod();
	Male.MaxDryYieldGrams = 0.f; // how the genetics grow a male
	const FNightRun MaleRun = FlowerUnder(Male, Rules, Days(10), NeverDark);
	EXPECT_TRUE(MaleRun.BrokenNights == 0 && !MaleRun.Plant.bMaleFlowers, "a male has pollen sacs anyway");

	FNightRun Veg;
	Veg.Plant = ContentPlant(EStage::Vegetative);
	RunNights(Veg, StablePhotoperiod(), Rules, 0, Days(10), NeverDark);
	EXPECT_TRUE(Veg.Plant.Stage == EStage::Vegetative && Veg.BrokenNights == 0, "a plant kept in veg under constant light has no nights to break");
	EXPECT_TRUE(NightPassed(Veg.Plant, StablePhotoperiod(), Rules, true) == Event::None && Veg.Plant.NightTrouble == 0.f,
		"and the debug room's broken night does nothing to it either");

	// Tables at the ends of what a row may hold. With no light allowed the night is 23 hours, the
	// longest the plant's record of a day can tell.
	FRules AllNight = Rules;
	AllNight.FlowerTriggerLightHours = 0.f;
	FNightRun Dark = FlowerUnder(StablePhotoperiod(), AllNight, Days(1), [](int Hour) { return Hour == 0 || Hour == 12; });
	EXPECT_NEAR(Dark.BrokenNights, 1, 0, "with a trigger of 0 two lit hours a day break the night");
	RunNights(Dark, StablePhotoperiod(), AllNight, Days(1), Days(3), [](int) { return false; });
	EXPECT_NEAR(Dark.Plant.NightTrouble, 1.0 / 6.0, 1e-6, "and two days of darkness are one good night, not one every hour");
	FRules NoNight = Rules;
	NoNight.FlowerTriggerLightHours = 24.f;
	EXPECT_NEAR(BrokenNightGain(StablePhotoperiod(), NoNight), 0.0, 0.0, "with a trigger of 24 there is no night to break");

	FNightRun Ripe;
	Ripe.Plant = ContentPlant(EStage::Ripe);
	Ripe.Plant.FlowerProgress = 1.f;
	RunNights(Ripe, StablePhotoperiod(), Rules, 0, Days(3), NeverDark);
	EXPECT_TRUE(Ripe.BrokenNights == 0 && !Ripe.Plant.bMaleFlowers, "a ripe plant is past it");

	const FNightRun Off = FlowerUnder(StablePhotoperiod(), RoundRules(), Days(10), NeverDark);
	EXPECT_TRUE(Off.BrokenNights == 0 && !Off.Plant.bMaleFlowers, "with BrokenNightsToMaleFlowers at 0 the rule is off");
	EXPECT_NEAR(RulesRow("VersionOne").BrokenNightsToMaleFlowers, 2.0, 0.0, "version one's row has it on, for the PC room's second packet (DarkNightsTests.cpp)");

}

SIM_TEST("broken nights: one short night is one broken night, wherever the light falls in it")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	const int Night = Days(6) + 12; // the first dark hour of the seventh night

	FNightRun Young;
	Young.Plant = NewPlant(Rules);
	Young.Plant.Stage = EStage::Flowering;
	const auto NeverDark = [](int) { return true; };
	RunNights(Young, Strain, Rules, 0, HoursPerDay - 1, NeverDark);
	EXPECT_NEAR(Young.BrokenNights, 0, 0, "23 hours without a whole night is not yet a broken one");
	RunNights(Young, Strain, Rules, HoursPerDay - 1, HoursPerDay, NeverDark);
	EXPECT_NEAR(Young.BrokenNights, 1, 0, "the 24th hour makes it one");
	RunNights(Young, Strain, Rules, HoursPerDay, Days(3), NeverDark);
	EXPECT_NEAR(Young.BrokenNights, 3, 0, "and every further 24 hours another");

	for (int At = 0; At < 12; ++At)
	{
		// One lit hour: the lamp left on an hour late (0), a look at the plants (1 to 10), on an hour early (11).
		const FNightRun Check = FlowerUnder(Strain, Rules, Days(14), [=](int Hour) { return Steady(Hour) || Hour == Night + At; });
		EXPECT_NEAR(Check.BrokenNights, 1, 0, "one lit hour, " + std::to_string(At) + " hours into the night, breaks exactly one night");
		EXPECT_NEAR(Check.Plant.NightTrouble, 0.0, 0.0, "and the good nights after it clear the trouble");

		// Two looks in the same night are still one broken night.
		const FNightRun Twice = FlowerUnder(Strain, Rules, Days(14), [=](int Hour) { return Steady(Hour) || Hour == Night + At || Hour == Night + (At + 5) % 12; });
		EXPECT_NEAR(Twice.BrokenNights, 1, 0, "two lit hours in one night, the first " + std::to_string(At) + " hours in, break it once");
	}
	for (int Short = 1; Short < 12; ++Short)
	{
		const std::string What = "a night " + std::to_string(Short) + " hours short";
		const FNightRun LateOff = FlowerUnder(Strain, Rules, Days(14), [=](int Hour) { return Steady(Hour) || (Hour >= Night && Hour < Night + Short); });
		EXPECT_NEAR(LateOff.BrokenNights, 1, 0, What + " because the lamp went off late is one broken night");
		const FNightRun EarlyOn = FlowerUnder(Strain, Rules, Days(14), [=](int Hour) { return Steady(Hour) || (Hour >= Night + 12 - Short && Hour < Night + 12); });
		EXPECT_NEAR(EarlyOn.BrokenNights, 1, 0, What + " because the lamp came on early is one broken night");
	}
}

SIM_TEST("broken nights: a timer moved while flowering counts only when it makes a day longer than the plant allows")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	const int Change = Days(6); // the lamp has just come on
	for (int By = 1; By < 12; ++By)
	{
		const std::string What = ", timer moved by " + std::to_string(By) + " hours";
		// The lamp stays on longer once, then keeps the new times: one day of more than 12 lit hours.
		const FNightRun LongDay = FlowerUnder(Strain, Rules, Days(14),
			[=](int Hour) { return Hour < Change ? Steady(Hour) : Hour < Change + By || Steady(Hour - By); });
		EXPECT_NEAR(LongDay.BrokenNights, 1, 0, "one long day is one broken night" + What);
		// The lamp goes off sooner once, then keeps the new times: a short day and whole nights.
		const FNightRun ShortDay = FlowerUnder(Strain, Rules, Days(14), [=](int Hour) { return Hour < Change ? Steady(Hour) : Steady(Hour + By); });
		EXPECT_NEAR(ShortDay.BrokenNights, 0, 0, "a short day breaks nothing" + What);
		// The lamp stays off longer once, then keeps the new times: a long night and whole nights.
		const FNightRun LongNight = FlowerUnder(Strain, Rules, Days(14),
			[=](int Hour) { return Hour < Change ? Steady(Hour) : Hour >= Change + By && Steady(Hour - By); });
		EXPECT_NEAR(LongNight.BrokenNights, 0, 0, "a long night breaks nothing" + What);
	}
}

SIM_TEST("broken nights: the night a plant starts flowering in is judged like every other, at the hour it should be whole")
{
	// 18 on, 6 off for two days, then 12 on, 12 off: the usual way to start flowering.
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();
	const auto Timer = [](int Hour) { return Hour < Days(2) ? Hour % HoursPerDay < 18 : Steady(Hour); };
	FNightRun Start;
	Start.Plant = ContentPlant(EStage::Vegetative);
	Start.Plant.StageHours = Strain.VegDays * HoursPerDay;
	int Hour = 0;
	for (; Hour < Days(4) && Start.Plant.Stage != EStage::Flowering; ++Hour)
	{
		RunNights(Start, Strain, Rules, Hour, Hour + 1, Timer);
	}
	EXPECT_TRUE(Start.Plant.Stage == EStage::Flowering && !Timer(Hour), "it starts flowering partway through its first long night");
	EXPECT_LT(DarkHoursNow(Start.Plant), 12, "before that night is whole");
	EXPECT_NEAR(Start.Plant.NightHours, 12 + DarkHoursNow(Start.Plant), 0, "so it has the rest of that night left before it's judged");

	FNightRun Alone = Start;
	RunNights(Alone, Strain, Rules, Hour, Hour + Days(10), Timer);
	EXPECT_NEAR(Alone.BrokenNights, 0, 0, "left alone it has no broken night");

	FNightRun Checked = Start;
	const int Check = Hour;
	RunNights(Checked, Strain, Rules, Hour, Hour + Days(10), [=](int At) { return At == Check || Timer(At); });
	EXPECT_NEAR(Checked.BrokenNights, 1, 0, "a lamp check in that very night is one broken night");

	// Kept in the dark it is never judged for the light it didn't get: a whole night is a whole night.
	FNightRun Dark = Start;
	RunNights(Dark, Strain, Rules, Hour, Hour + Days(3), [](int) { return false; });
	EXPECT_NEAR(Dark.BrokenNights, 0, 0, "days of darkness break no night");
	EXPECT_NEAR(Dark.Plant.NightHours, 0, 0, "and its count has started");
}

SIM_TEST("broken nights: male flowers that show just before the plant is ripe still open, and odd saved numbers do no harm")
{
	const FRules Rules = NightRules();
	const FStrain Strain = StablePhotoperiod();

	FNightRun Late;
	Late.Plant = ContentPlant(EStage::Ripe);
	Late.Plant.FlowerProgress = 1.f;
	Late.Plant.bMaleFlowers = true;
	Late.Plant.MaleFlowersOpen = 0.5f;
	RunNights(Late, Strain, Rules, 0, 11, Steady);
	EXPECT_TRUE(!HasOpenMaleFlowers(Late.Plant) && Late.Plant.MaleFlowersOpen > 0.9f, "on a ripe plant they keep swelling");
	RunNights(Late, Strain, Rules, 11, 12, Steady);
	EXPECT_TRUE(HasOpenMaleFlowers(Late.Plant) && Late.OpenedAtHour == 12, "and open when their day is up");

	// Numbers no game would write, as a damaged or edited save could hold them.
	FPlant Low = ContentPlant(EStage::Flowering);
	Low.NightTrouble = -0.5f;
	NightPassed(Low, Strain, Rules, true);
	EXPECT_NEAR(Low.NightTrouble, 1.0 / 3.0, 1e-6, "trouble below nothing counts as none");
	FPlant High = ContentPlant(EStage::Flowering);
	High.NightTrouble = 7.f;
	NightPassed(High, Strain, Rules, false);
	EXPECT_NEAR(High.NightTrouble, 1.0 - 1.0 / 6.0, 1e-6, "trouble above full counts as full, and fades from there");

	FNightRun Negative;
	Negative.Plant = ContentPlant(EStage::Flowering);
	Negative.Plant.bMaleFlowers = true;
	Negative.Plant.MaleFlowersOpen = -3.f;
	RunNights(Negative, Strain, Rules, 0, Days(1), Steady);
	EXPECT_TRUE(HasOpenMaleFlowers(Negative.Plant) && Negative.OpenedAtHour == Days(1), "flowers less than closed open a day later, like closed ones");
	FNightRun Past;
	Past.Plant = ContentPlant(EStage::Flowering);
	Past.Plant.bMaleFlowers = true;
	Past.Plant.MaleFlowersOpen = 7.f;
	EXPECT_TRUE(HasOpenMaleFlowers(Past.Plant), "flowers more than open are open");
	RunNights(Past, Strain, Rules, 0, 1, Steady);
	EXPECT_NEAR(Past.Plant.MaleFlowersOpen, 1.0, 0.0, "and are put right the next hour");
	EXPECT_NEAR(LookOf(Past.Plant, Strain, Rules).MaleFlowersOpen, 1.0, 0.0, "so the look never shows more than open");
}

SIM_TEST("broken nights: they change nothing else about the plant")
{
	const FStrain Strain = StablePhotoperiod();
	const FNightRun On = FlowerUnder(Strain, NightRules(), Days(8), LampCheckEveryNight);
	const FNightRun Off = FlowerUnder(Strain, RoundRules(), Days(8), LampCheckEveryNight);
	EXPECT_TRUE(HasOpenMaleFlowers(On.Plant) && !Off.Plant.bMaleFlowers, "one plant has open male flowers and the other none");
	FPlant Same = On.Plant;
	Same.NightTrouble = Off.Plant.NightTrouble;
	Same.bMaleFlowers = Off.Plant.bMaleFlowers;
	Same.MaleFlowersOpen = Off.Plant.MaleFlowersOpen;
	EXPECT_TRUE(Same.BudGrams == Off.Plant.BudGrams && Same.FlowerProgress == Off.Plant.FlowerProgress && Same.Frame == Off.Plant.Frame
		&& Same.Stress == Off.Plant.Stress && Same.Health == Off.Plant.Health && Same.AgeHours == Off.Plant.AgeHours
		&& Same.FlowerLightSum == Off.Plant.FlowerLightSum && Same.FlowerCareSum == Off.Plant.FlowerCareSum,
		"its growth, stress and health are the same to the last digit: the seeds are the genetics' job");
}

// ---------------------------------------------------------------------------
// Ripeness worth reading, and hunger that comes (slices 4 and 5 of
// docs/proposals/perfect-weed-simulator.md). VersionOne has every one of them at 0.

namespace
{
	// RoundStrain flowers for 64 hours and keeps its best for 32, so ripeness is the flower
	// progress less the seed's shift in 64ths of an hour.
	FRules RipenessRules()
	{
		FRules Rules = RoundRules();
		Rules.RipeningSpreadGameHours = 16.f; // a quarter of flowering either way
		return Rules;
	}

	// The potency of a harvest from a full, well-lit, unstressed plant at this flower progress.
	float PotencyAt(const FRules& Rules, float Progress)
	{
		FPlant Plant = ContentPlant(EStage::Ripe);
		Plant.FlowerProgress = Progress;
		Plant.BudGrams = 10.f;
		Plant.FlowerStatHours = 1.f;
		Plant.FlowerCareSum = 1.f;
		Plant.FlowerLightSum = 1.f;
		FBatch Batch;
		return Harvest(Plant, RoundStrain(), Rules, 1.f, Batch) ? Batch.PotencyPercent : -1.f;
	}
}

SIM_TEST("a seed ripens early or late by its own roll, and nothing moves without a spread")
{
	const FStrain Strain = RoundStrain();
	FRules NoSpread = RoundRules();
	FPlant Plain = NewPlant(NoSpread);
	RollRipening(Plain, NoSpread, 0.f);
	EXPECT_TRUE(Plain.RipenShift == 0.f, "no spread, no shift");

	const FRules Rules = RipenessRules();
	const auto RipenessOf = [&](float Roll, float Progress)
	{
		FPlant Plant = NewPlant(Rules);
		RollRipening(Plant, Rules, Roll);
		Plant.FlowerProgress = Progress;
		return Ripeness(Plant, Strain, Rules);
	};
	EXPECT_NEAR(RipenessOf(0.f, 0.75f), 1.0, Close, "the earliest seed is ripe 16 hours early");
	EXPECT_NEAR(RipenessOf(1.f, 1.25f), 1.0, Close, "the latest one 16 hours late");
	EXPECT_NEAR(RipenessOf(0.5f, 1.f), 1.0, Close, "a middle roll is on the strain's hour");
	EXPECT_NEAR(RipenessOf(0.75f, 1.f), 0.875, Close, "and a roll between is in between");
	EXPECT_NEAR(RipenessOf(7.f, 1.25f), 1.0, Close, "a roll past 1 is the latest");
	EXPECT_NEAR(RipenessOf(std::nanf(""), 1.f), 1.0, Close, "a roll that isn't a number is the middle one");

	FPlant Huge = NewPlant(Rules);
	Huge.RipenShift = -1000.f; // a save may hold any number
	Huge.FlowerProgress = 0.75f;
	EXPECT_NEAR(Ripeness(Huge, Strain, Rules), 1.0, Close, "a shift past the spread counts as the whole spread");
}

SIM_TEST("a seed's ripening hour moves its ripe stage, and the hours it ripens with it")
{
	const FRules Rules = RipenessRules();
	const FStrain Strain = RoundStrain();
	const auto RipeAtHour = [&](float Roll)
	{
		FGrower Grower;
		Grower.LightHours = 24;
		FPlant Plant = NewPlant(Rules);
		RollRipening(Plant, Rules, Roll);
		for (int Hour = 1; Hour <= 24 * 30; ++Hour)
		{
			TendOneHour(Plant, Strain, Rules, Grower, Hour - 1);
			if (Plant.Stage == EStage::Ripe)
			{
				return Hour;
			}
		}
		return 0;
	};
	const int Middle = RipeAtHour(0.5f);
	EXPECT_TRUE(Middle > 0, "the middle seed ripens");
	EXPECT_NEAR(RipeAtHour(0.f), Middle - 16, 1.01, "the earliest seed 16 hours sooner");
	EXPECT_NEAR(RipeAtHour(1.f), Middle + 16, 1.01, "the latest one 16 hours later");
}

SIM_TEST("strength peaks when the heads are all cloudy and slides as the amber spreads, as the loupe shows")
{
	FRules Rules = RoundRules();
	Rules.AmberPotencyLoss = 0.4f;
	EXPECT_NEAR(PotencyAt(Rules, 0.5f), 16.0, Close, "half way through flower");
	EXPECT_NEAR(PotencyAt(Rules, 1.f), 20.0, Close, "all cloudy: the peak");
	EXPECT_NEAR(PotencyAt(Rules, 1.25f), 18.0, Close, "a quarter amber");
	EXPECT_NEAR(PotencyAt(Rules, 1.5f), 16.0, Close, "half amber, as the window ends");
	EXPECT_NEAR(PotencyAt(Rules, 1.75f), 20.0 * (1.0 - 0.05 * 16.0 / 24.0 - 0.4 * 0.75), Close,
		"past the window it goes on losing to amber and to age");
	for (float Progress : { 1.f, 1.1f, 1.3f, 1.5f })
	{
		FPlant Plant = ContentPlant(EStage::Ripe);
		Plant.FlowerProgress = Progress;
		const float Amber = LookOf(Plant, RoundStrain(), Rules).AmberShare;
		EXPECT_NEAR(PotencyAt(Rules, Progress), 20.0 * (1.0 - 0.4 * Amber), Close,
			"the potency falls with the amber the loupe shows, so the loupe can't mislead");
	}
}

SIM_TEST("once ripe, weight only creeps on")
{
	FRules Rules = RoundRules();
	const auto GainedInAnHour = [&](float Loss, EStage Stage = EStage::Ripe, float Progress = 1.f)
	{
		Rules.RipeBudGrowthLoss = Loss;
		FPlant Plant = ContentPlant(Stage);
		Plant.FlowerProgress = Progress;
		AdvanceGameHour(Plant, RoundStrain(), Rules, FLight{ 1.f, 0.f });
		return Plant.BudGrams;
	};
	EXPECT_NEAR(GainedInAnHour(0.f), 0.5, Close, "as before");
	EXPECT_NEAR(GainedInAnHour(0.75f), 0.125, Close, "a quarter of the rate");
	const float Flowering = GainedInAnHour(0.f, EStage::Flowering, 0.25f);
	EXPECT_GT(Flowering, 0.f, "buds grow in flower");
	EXPECT_NEAR(GainedInAnHour(0.75f, EStage::Flowering, 0.25f), Flowering, Close, "and only a ripe plant's growth slows");
}

SIM_TEST("the hairs turn brown before the resin turns cloudy")
{
	const FStrain Strain = RoundStrain();
	FRules Rules = RoundRules();
	const auto Hairs = [&](EStage Stage, float Progress)
	{
		FPlant Plant = ContentPlant(Stage);
		Plant.FlowerProgress = Progress;
		return LookOf(Plant, Strain, Rules);
	};
	EXPECT_TRUE(Hairs(EStage::Flowering, 0.9f).BrownHairShare == 0.f, "no browning unless the rules say");
	Rules.HairsTurnRipeness = 0.25f;
	Rules.HairsBrownRipeness = 0.75f;
	EXPECT_NEAR(Hairs(EStage::Flowering, 0.2f).BrownHairShare, 0.0, Close, "all white at first");
	EXPECT_NEAR(Hairs(EStage::Flowering, 0.5f).BrownHairShare, 0.5, Close, "half brown");
	EXPECT_NEAR(Hairs(EStage::Flowering, 0.75f).BrownHairShare, 1.0, Close, "all brown");
	EXPECT_NEAR(Hairs(EStage::Flowering, 0.75f).ClearShare, 0.25, Close, "while a quarter of the heads are still clear");
	EXPECT_NEAR(Hairs(EStage::Vegetative, 0.f).BrownHairShare, 0.0, Close, "none before flowering");
	EXPECT_NEAR(Hairs(EStage::Dead, 0.5f).BrownHairShare, 0.5, Close, "a plant that died in flower keeps its hairs");
}

SIM_TEST("a seed's hairs run early or late of its resin, so they only hint")
{
	const FStrain Strain = RoundStrain();
	FRules Rules = RoundRules();
	Rules.HairsTurnRipeness = 0.25f;
	Rules.HairsBrownRipeness = 0.75f;
	Rules.HairsSpreadGameHours = 3.f;

	// In-game hours this seed's hairs run behind its resin, read off half-browned hairs.
	const float PerHour = Rules.BiologySpeed / (Strain.FloweringDays * static_cast<float>(HoursPerDay));
	const auto HoursBehind = [&](const FPlant& Seed, const FRules& Under)
	{
		FPlant Plant = Seed;
		Plant.Stage = EStage::Flowering;
		Plant.FlowerProgress = 0.5f;
		const float Hairs = 0.25f + 0.5f * LookOf(Plant, Strain, Under).BrownHairShare;
		return (Ripeness(Plant, Strain, Under) - Hairs) / PerHour;
	};

	// Seeds that ripen early and seeds that ripen late, each with hairs both early and late.
	float Least[2] = { 0.f, 0.f };
	float Most[2] = { 0.f, 0.f };
	for (int Roll = 0; Roll <= 200; ++Roll)
	{
		FPlant Seed = ContentPlant(EStage::Flowering);
		RollRipening(Seed, Rules, static_cast<float>(Roll) / 200.f);
		const float Behind = HoursBehind(Seed, Rules);
		EXPECT_TRUE(std::fabs(Behind) <= 3.001f, "no further out than the rules say");
		const int Half = Roll < 100 ? 0 : 1;
		Least[Half] = std::min(Least[Half], Behind);
		Most[Half] = std::max(Most[Half], Behind);

		FRules Exact = Rules;
		Exact.HairsSpreadGameHours = 0.f;
		EXPECT_NEAR(HoursBehind(Seed, Exact), 0.0, 0.001, "0 keeps the hairs with the resin");
	}
	for (const int Half : { 0, 1 })
	{
		EXPECT_TRUE(Least[Half] < -2.5f && Most[Half] > 2.5f, "the hairs don't follow how early the seed ripens");
	}

	FPlant Unrolled = ContentPlant(EStage::Flowering);
	EXPECT_NEAR(HoursBehind(Unrolled, Rules), 0.0, 0.001, "a plant that was never rolled");
	Unrolled.RipenShift = std::numeric_limits<float>::quiet_NaN();
	EXPECT_NEAR(HoursBehind(Unrolled, Rules), 0.0, 0.001, "an edited save's nonsense");
}

SIM_TEST("plant food: the preset's capful, and a pot that holds only so much")
{
	FRules Rules = RoundRules();
	Rules.FeedPerCapful = 0.4f;
	FPlant Plant = ContentPlant(EStage::Vegetative);
	FeedCapfuls(Plant, Rules, 1.f);
	EXPECT_NEAR(Plant.Feed, 0.9, Close, "one capful");
	FeedCapfuls(Plant, Rules, 0.5f);
	EXPECT_NEAR(Plant.Feed, 1.1, Close, "half a capful");
	FeedCapfuls(Plant, Rules, -3.f);
	FeedCapfuls(Plant, Rules, std::nanf(""));
	EXPECT_NEAR(Plant.Feed, 1.1, Close, "nothing taken back, and no number that isn't one");

	Feed(Plant, 3e38f);
	Feed(Plant, 3e38f);
	EXPECT_NEAR(Plant.Feed, MostSoilFood, Close, "a huge amount twice stops at what the pot holds");
	Water(Plant, Rules, 1e30f);
	EXPECT_TRUE(std::isfinite(Plant.Feed), "and washing it out stays a number");

	Plant.Feed = 1e30f; // a save from before the limit
	AdvanceGameHour(Plant, RoundStrain(), Rules, FLight{ 1.f, 0.f });
	EXPECT_TRUE(Plant.Feed <= MostSoilFood, "comes back into range in the next hour");
}

// ---------------------------------------------------------------------------
// The seed's own hour reaches everything that reads ripeness

namespace
{
	// The ripeness rules with biology sped up, as the game runs it, and everything that reads ripeness on.
	FRules SeedHourRules()
	{
		FRules Rules = RipenessRules(); // 16 game hours either way
		Rules.BiologySpeed = 2.f;       // 32 biological hours at this speed: half the 64 of flowering
		Rules.AmberPotencyLoss = 0.4f;
		Rules.HairsTurnRipeness = 0.25f;
		Rules.HairsBrownRipeness = 0.75f;
		Rules.SmellAtRipe = 10.f;
		Rules.SmellVegFactor = 0.2f;
		return Rules;
	}

	// A flowering plant with buds and a clean record, this far through flower, with this seed's shift.
	FPlant SeedInFlower(float Shift, float Progress)
	{
		FPlant Plant = ContentPlant(EStage::Flowering);
		Plant.RipenShift = Shift;
		Plant.FlowerProgress = Progress;
		Plant.BudGrams = 10.f;
		Plant.FlowerStatHours = 1.f;
		Plant.FlowerCareSum = 1.f;
		Plant.FlowerLightSum = 1.f;
		return Plant;
	}
}

SIM_TEST("a seed's own hour reaches the potency, the loupe, the hairs, the smell and what the harvest remembers")
{
	const FStrain Strain = RoundStrain(); // its ripe window is half of flowering
	const FRules Rules = SeedHourRules();

	// The earliest seed is half of flowering ahead: at 7/8 of the way it is well past its peak.
	const FPlant Early = SeedInFlower(-1.f, 0.875f);
	EXPECT_NEAR(Ripeness(Early, Strain, Rules), 1.375, Close, "16 game hours are 32 biological ones at twice the speed");
	FBatch Batch;
	EXPECT_TRUE(Harvest(Early, Strain, Rules, 1.f, Batch), "it can be cut");
	EXPECT_NEAR(Batch.PotencyPercent, 17.0, Close, "3/8 of the heads are amber");
	EXPECT_NEAR(Batch.CutRipeness, 1.0, Close, "this seed was inside its window, though the strain was 7/8 of the way");
	EXPECT_NEAR(GradeBatch(Batch, Rules).CutRipeness, 1.0, Close, "and the report card carries it to the bag");
	FBatch Stood;
	EXPECT_TRUE(Harvest(SeedInFlower(-1.f, 1.25f), Strain, Rules, 1.f, Stood), "it can still be cut");
	EXPECT_NEAR(Stood.CutRipeness, 1.25, Close, "a quarter of flowering past the end of this seed's window");
	EXPECT_NEAR(LookOf(Early, Strain, Rules).AmberShare, 0.375, Close, "the loupe shows the amber");
	EXPECT_NEAR(LookOf(Early, Strain, Rules).BrownHairShare, 1.0, Close, "and brown hairs");
	EXPECT_NEAR(SmellOf(SeedInFlower(-1.f, 0.49f), Strain, Rules), 5.0 * 0.992, Close,
		"just short of its peak it smells almost ripe, so nothing jumps when it ripens");

	// The latest seed is as far behind.
	const FPlant Late = SeedInFlower(1.f, 0.75f);
	EXPECT_TRUE(Harvest(Late, Strain, Rules, 1.f, Batch), "it can be cut");
	EXPECT_NEAR(Batch.PotencyPercent, 14.0, Close, "a quarter of the way up from an early cut");
	EXPECT_NEAR(Batch.CutRipeness, 0.25, Close, "and the harvest says so");
	EXPECT_NEAR(LookOf(Late, Strain, Rules).CloudyShare, 0.25, Close, "most heads still clear");
	EXPECT_NEAR(LookOf(Late, Strain, Rules).BrownHairShare, 0.0, Close, "hairs still white");

	// Early in flower a late seed is behind the start, which counts as the start and no less.
	const FPlant Young = SeedInFlower(1.f, 0.25f);
	EXPECT_TRUE(Harvest(Young, Strain, Rules, 1.f, Batch), "it can be cut");
	EXPECT_NEAR(Batch.PotencyPercent, 12.0, Close, "no weaker than a cut on the first day");
	EXPECT_NEAR(Batch.CutRipeness, 0.0, Close, "not below 0, which would read as not known");
	EXPECT_NEAR(SmellOf(Young, Strain, Rules), 1.0, Close, "and no fainter than before it flowered");
}

SIM_TEST("a seed's own hour moves the end of its ripe window too")
{
	const FRules Rules = RipenessRules();
	const FStrain Strain = RoundStrain();
	const auto OverripeAtHour = [&](float Roll)
	{
		FGrower Grower;
		Grower.LightHours = 24;
		FPlant Plant = NewPlant(Rules);
		RollRipening(Plant, Rules, Roll);
		for (int Hour = 1; Hour <= 24 * 30; ++Hour)
		{
			TendOneHour(Plant, Strain, Rules, Grower, Hour - 1);
			if (Plant.Stage == EStage::Overripe)
			{
				return Hour;
			}
		}
		return 0;
	};
	const int Middle = OverripeAtHour(0.5f);
	EXPECT_TRUE(Middle > 0, "the middle seed goes overripe");
	EXPECT_NEAR(OverripeAtHour(0.f), Middle - 16, 1.01, "the earliest seed 16 hours sooner");
	EXPECT_NEAR(OverripeAtHour(1.f), Middle + 16, 1.01, "the latest one 16 hours later");
}

SIM_TEST("a seed's shift is always a number from -1 to 1, and one that isn't never moves it past the spread")
{
	const FStrain Strain = RoundStrain();
	const FRules Rules = RipenessRules();
	for (const float Roll : { -3.f, 7.f, std::nanf("") })
	{
		FPlant Plant = NewPlant(Rules);
		RollRipening(Plant, Rules, Roll);
		// Not a number here would be written to the save, and the save would then not load.
		EXPECT_TRUE(Plant.RipenShift >= -1.f && Plant.RipenShift <= 1.f, "rolled " + std::to_string(Roll));
	}
	FPlant Odd = NewPlant(Rules);
	Odd.FlowerProgress = 1.25f;
	Odd.RipenShift = 1e9f; // a damaged save
	EXPECT_NEAR(Ripeness(Odd, Strain, Rules), 1.0, Close, "no later than the latest seed");
	Odd.RipenShift = std::nanf("");
	EXPECT_NEAR(Ripeness(Odd, Strain, Rules), 1.25, Close, "no number at all is the middle seed");
}

SIM_TEST("a harvest from a save with impossible sums still comes out a sane strength")
{
	FPlant Plant = SeedInFlower(0.f, 1.f);
	Plant.FlowerStatHours = 1e-30f;
	Plant.FlowerStressSum = 1e30f;
	Plant.FlowerLightSum = 1e30f;
	FBatch Batch;
	EXPECT_TRUE(Harvest(Plant, RoundStrain(), RoundRules(), 1.f, Batch), "it can be cut");
	EXPECT_NEAR(Batch.PotencyPercent, 12.0, Close, "stress and light are each at most 1: 20 % less the full stress penalty");
}

SIM_TEST("a pot holds more food than any rules row needs to burn a plant")
{
	int Found = 0;
	for (const auto& Column : RulesNumberColumns)
	{
		if (std::string(Column.Name) == "FeedBurnMax")
		{
			++Found;
			EXPECT_TRUE(Column.Max <= MostSoilFood, "every burn level the tables allow can be reached");
		}
	}
	EXPECT_TRUE(Found == 1, "FeedBurnMax is a rules column");
}

SIM_TEST("a batch nobody measured reads as not known, not as cut when flowering began")
{
	EXPECT_TRUE(FBatch{}.CutRipeness < 0.f && FQuality{}.CutRipeness < 0.f, "a harvest or bag saved before this reads as below 0");
}

SIM_TEST("the rules check wants the hairs to start browning before they have all browned")
{
	const auto Problems = [](float Turn, float Brown)
	{
		FRules Rules = RulesRow("GrowersCut");
		Rules.HairsTurnRipeness = Turn;
		Rules.HairsBrownRipeness = Brown;
		int Count = 0;
		ValidateRules(Rules, [&Count](const char*, const char*) { ++Count; });
		return Count;
	};
	EXPECT_TRUE(Problems(0.3f, 0.7f) == 0, "in order");
	EXPECT_TRUE(Problems(0.3f, 0.f) == 0, "no browning at all needs no order");
	EXPECT_TRUE(Problems(0.7f, 0.7f) == 1, "both at once is refused");
	EXPECT_TRUE(Problems(0.7f, 0.3f) == 1, "backwards is refused");
}

SIM_TEST("every column in the plant tables fills the number it is named for")
{
	const std::string Table = ReadFile(RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public/Growing/PlantModelColumns.h");
	for (const auto& Column : RulesNumberColumns)
	{
		EXPECT_TRUE(Table.find(std::string("\"") + Column.Name + "\", &FRules::" + Column.Name + ",") != std::string::npos,
			std::string("PlantModelColumns.h: the rules column ") + Column.Name + " fills another number");
	}
	for (const auto& Column : StrainNumberColumns)
	{
		EXPECT_TRUE(Table.find(std::string("\"") + Column.Name + "\", &FStrain::" + Column.Name + ",") != std::string::npos,
			std::string("PlantModelColumns.h: the strain column ") + Column.Name + " fills another number");
	}
}

SIM_TEST("the Unreal plant look copies everything the model's look holds")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Header = ReadFile(Folder + "/Public/Growing/PlantModel.h");
	const std::string Source = ReadFile(Folder + "/Private/Growing/PlantDataRows.cpp");
	const size_t At = Header.find("struct FLook");
	const size_t From = Source.find("FPlantLook::FromModel(");
	EXPECT_TRUE(At != std::string::npos && From != std::string::npos, "FLook and FPlantLook::FromModel are there");
	const std::string Look = Header.substr(At, Header.find("};", At) - At);
	const std::string Copies = Source.substr(From, Source.find("\n}", From) - From);

	const std::regex Member(R"((?:EStage|bool|float|int)\s+(\w+)\s*=)");
	int Count = 0;
	for (std::sregex_iterator It(Look.begin(), Look.end(), Member), End; It != End; ++It, ++Count)
	{
		const std::string Name = (*It)[1].str();
		EXPECT_TRUE(std::regex_search(Copies, std::regex("Out\\." + Name + R"( = [^;]*Look\.)" + Name + R"(\b)")),
			"PlantDataRows.cpp: FPlantLook::FromModel doesn't copy " + Name);
	}
	EXPECT_TRUE(Count >= 15, "FLook's values were found");
}

// What a harvest remembers: how ripe it was cut and the worst trouble its plant had, so a
// buyer can talk about it. The exact sums use the made-up strain and rules above.

namespace
{
	// The made-up rules with soil that never dries by itself, so an hour goes exactly as set.
	FRules StillRules()
	{
		FRules Rules = RoundRules();
		Rules.SoilDryingPerGameDay = 0.f;
		return Rules;
	}

	// A flowering plant with buds to cut and no frame to drink with.
	FPlant Budding()
	{
		FPlant Plant = ContentPlant(EStage::Flowering);
		Plant.Frame = 0.f;
		Plant.BudGrams = 5.f;
		Plant.FlowerProgress = 0.5f;
		return Plant;
	}

	// One hour's conditions. Left as it is, nothing is wrong.
	struct FHour
	{
		float Water = 0.5f;
		float Feed = 0.5f;
		float Light = 1.f;     // what the lamp gives, this hour and all the day before it
		float Burn = 0.f;      // how much too close the lamp is
		float Condition = 1.f; // how well it copes with the heat, pests and mold around it
	};

	void Live(FPlant& Plant, const FHour& Hour, int Hours = 1)
	{
		const FStrain Strain = RoundStrain();
		const FRules Rules = StillRules();
		FSurroundings Around;
		Around.Condition = Hour.Condition;
		for (int Done = 0; Done < Hours; ++Done)
		{
			Plant.Water = Hour.Water;
			Plant.RootWetness = Hour.Water;
			Plant.Feed = Hour.Feed;
			for (float& Past : Plant.LightHistory)
			{
				Past = Hour.Light;
			}
			AdvanceGameHour(Plant, Strain, Rules, FLight{ Hour.Light, Hour.Burn }, Around);
		}
	}

	FBatch Cut(const FPlant& Plant)
	{
		return HarvestOrFail(Plant, RoundStrain(), RoundRules());
	}

	std::string TroubleName(ETrouble Trouble)
	{
		const char* const Names[TroubleCount] = { "nothing", "dry", "soaked", "hungry", "burnt", "dim" };
		return Names[static_cast<int>(Trouble)];
	}

	double Tally(const FPlant& Plant, ETrouble Trouble)
	{
		return Plant.TroubleStress[static_cast<int>(Trouble)];
	}

	bool NoTroubleCounted(const FPlant& Plant)
	{
		for (float Stress : Plant.TroubleStress)
		{
			if (Stress != 0.f)
			{
				return false;
			}
		}
		return true;
	}
}

SIM_TEST("what a harvest remembers: each trouble alone is counted, and is the one the harvest reports")
{
	// An hour adds (0.8 - score) / 0.8 of 1.2 a day / 24, times the 0.6 of it this strain feels.
	struct FCase
	{
		const char* What;
		FHour Hour;
		ETrouble Trouble;
		double Added;
	};
	const FCase Cases[] = {
		{ "a dry pot, score 0.5", { .Water = 0.2f }, ETrouble::Dry, 0.01125 },
		{ "a wilting pot, score 0.2", { .Water = 0.14f }, ETrouble::Dry, 0.0225 },
		{ "wet roots, score 0.75", { .Water = 0.85f }, ETrouble::Soaked, 0.001875 },
		{ "drowned roots, score 0.5", { .Water = 1.f }, ETrouble::Soaked, 0.01125 },
		{ "little food, score 0.3", { .Feed = 0.05f }, ETrouble::Hungry, 0.01875 },
		{ "no food, score 0.2", { .Feed = 0.f }, ETrouble::Hungry, 0.0225 },
		{ "too much food, score 0.5", { .Feed = 1.f }, ETrouble::Burnt, 0.01125 },
		{ "a lamp too close, score 0.3", { .Burn = 0.7f }, ETrouble::Burnt, 0.01875 },
		{ "very weak light, score 0.2", { .Light = 0.025f }, ETrouble::Dim, 0.0225 },
		{ "no light at all, score 0", { .Light = 0.f }, ETrouble::Dim, 0.03 },
	};
	for (const FCase& Case : Cases)
	{
		const std::string What = Case.What;
		FPlant Plant = Budding();
		Live(Plant, Case.Hour);
		for (int Index = 0; Index < TroubleCount; ++Index)
		{
			const ETrouble Trouble = static_cast<ETrouble>(Index);
			EXPECT_NEAR(Tally(Plant, Trouble), Trouble == Case.Trouble ? Case.Added : 0.0, Close, What + ": counted as " + TroubleName(Trouble));
		}
		EXPECT_NEAR(Plant.Stress, Case.Added, Close, What + ": the plant's own stress");
		const FBatch Batch = Cut(Plant);
		EXPECT_TRUE(Batch.WorstTrouble == Case.Trouble, What + ": the harvest says " + TroubleName(Batch.WorstTrouble));
		EXPECT_NEAR(Batch.WorstTroubleStress, Case.Added, Close, What + ": with the stress it added");
	}
}

SIM_TEST("what a harvest remembers: too much food and a close lamp burn it once, by whichever is worse")
{
	FPlant Lamp = Budding();
	Live(Lamp, { .Feed = 1.f, .Burn = 0.7f }); // food scores 0.5, the lamp 0.3
	EXPECT_NEAR(Tally(Lamp, ETrouble::Burnt), 0.01875, Close, "the lamp's burn, without the food's on top");
	EXPECT_NEAR(Lamp.Stress, 0.01875, Close, "as much as the plant's own stress");

	FPlant Food = Budding();
	Live(Food, { .Feed = 1.12f, .Burn = 0.3f }); // food scores 0.2, the lamp 0.7
	EXPECT_NEAR(Tally(Food, ETrouble::Burnt), 0.0225, Close, "the food's burn, without the lamp's on top");

	// So two small burns don't hide a worse thirst.
	FPlant Thirsty = Budding();
	Live(Thirsty, { .Water = 0.14f, .Feed = 1.04f, .Burn = 0.6f }); // the dry pot scores 0.2, each burn 0.4
	EXPECT_TRUE(Cut(Thirsty).WorstTrouble == ETrouble::Dry, "the harvest says " + TroubleName(Cut(Thirsty).WorstTrouble));

	// A close lamp on a hungry plant is two troubles, each counted.
	FPlant Both = Budding();
	Live(Both, { .Feed = 0.05f, .Burn = 0.5f }); // food scores 0.3, the lamp 0.5
	EXPECT_NEAR(Tally(Both, ETrouble::Hungry), 0.01875, Close, "the hunger");
	EXPECT_NEAR(Tally(Both, ETrouble::Burnt), 0.01125, Close, "and the lamp");
}

SIM_TEST("what a harvest remembers: the worst trouble wins, added up over the whole grow")
{
	FPlant Hungrier = Budding();
	Live(Hungrier, { .Water = 0.2f, .Feed = 0.05f }); // the dry pot scores 0.5, little food 0.3
	EXPECT_TRUE(Cut(Hungrier).WorstTrouble == ETrouble::Hungry, "the hunger was worse");
	EXPECT_NEAR(Tally(Hungrier, ETrouble::Dry), 0.01125, Close, "the dry pot is counted too");
	FPlant Drier = Budding();
	Live(Drier, { .Water = 0.14f, .Feed = 0.05f }); // 0.2 against 0.3
	EXPECT_TRUE(Cut(Drier).WorstTrouble == ETrouble::Dry, "the thirst was worse");

	// Time adds up: three hours of a dry pot outweigh one in the dark, but not two.
	FPlant Plant = Budding();
	Live(Plant, { .Water = 0.2f }, 3);
	Live(Plant, { .Light = 0.f });
	EXPECT_TRUE(Cut(Plant).WorstTrouble == ETrouble::Dry, "three dry hours, 0.034, against one dark one, 0.03");
	Live(Plant, { .Light = 0.f });
	EXPECT_TRUE(Cut(Plant).WorstTrouble == ETrouble::Dim, "two dark hours, 0.06");

	// Putting it right calms the plant, but the bud keeps what it went through.
	const float Stressed = Plant.Stress;
	Live(Plant, FHour{}, HoursPerDay);
	EXPECT_LT(Plant.Stress, Stressed, "the plant's own stress fades");
	const FBatch Later = Cut(Plant);
	EXPECT_TRUE(Later.WorstTrouble == ETrouble::Dim, "the harvest still says it was left in the dark");
	EXPECT_NEAR(Later.WorstTroubleStress, 0.06, Close, "and how much");
}

SIM_TEST("what a harvest remembers: a little off or a bad room is no grow trouble, and a seed only minds its soil")
{
	// Each of these scores 0.8 or more, the stress threshold: off, but not stress.
	FPlant Nearly = Budding();
	Live(Nearly, { .Water = 0.27f, .Feed = 0.35f, .Light = 0.11f, .Burn = 0.1f }, HoursPerDay);
	Live(Nearly, { .Water = 0.75f, .Feed = 0.85f }, HoursPerDay);
	EXPECT_TRUE(Nearly.Stress == 0.f && NoTroubleCounted(Nearly), "nothing is counted");
	const FBatch Batch = Cut(Nearly);
	EXPECT_TRUE(Batch.WorstTrouble == ETrouble::None && Batch.WorstTroubleStress == 0.f, "and the harvest has nothing to say");

	// Heat, pests and mold stress a plant too, but they aren't one of these troubles.
	FPlant Sick = Budding();
	Live(Sick, { .Condition = 0.3f }, HoursPerDay);
	EXPECT_GT(Sick.Stress, 0.f, "the plant feels the room");
	EXPECT_TRUE(Cut(Sick).WorstTrouble == ETrouble::None, "but no grow trouble is remembered");

	// A seed has no leaves to burn and lives on what it carries.
	FPlant Seed = ContentPlant(EStage::Seed);
	Live(Seed, { .Feed = 0.f, .Light = 0.f, .Burn = 1.f }, 3);
	EXPECT_TRUE(Seed.Stage == EStage::Seed && NoTroubleCounted(Seed), "dark, unfed and burnt mean nothing to a seed");

	// Nor is anything from before it began to flower: a buyer tastes the bud.
	FPlant Leafy = ContentPlant(EStage::Vegetative);
	Live(Leafy, { .Feed = 0.f, .Burn = 1.f }, 3);
	EXPECT_GT(Leafy.Stress, 0.f, "a leafy plant feels it");
	EXPECT_TRUE(Leafy.Stage == EStage::Vegetative && NoTroubleCounted(Leafy), "but nothing from before flowering is remembered");
}

SIM_TEST("what a harvest remembers: how far flowering had come when it was cut")
{
	// The round strain's ripe window is half its flowering, so anywhere from 1 to 1.5 is a ripe cut.
	const std::pair<float, float> Cuts[] = { { 0.f, 0.f }, { 0.25f, 0.25f }, { 0.999f, 0.999f }, { 1.f, 1.f }, { 1.3f, 1.f }, { 1.5f, 1.f }, { 1.7f, 1.2f } };
	for (const auto& [Progress, Remembered] : Cuts)
	{
		FPlant Plant = Budding();
		Plant.FlowerProgress = Progress;
		EXPECT_NEAR(Cut(Plant).CutRipeness, Remembered, Close, "cut at " + SimTest::Num(Progress));
	}
	FPlant Odd = Budding();
	Odd.FlowerProgress = -0.5f;
	EXPECT_NEAR(Cut(Odd).CutRipeness, 0, Close, "less than nothing reads as cut early, not as unknown");

	// The same grow on the real numbers, cut young, ripe and late.
	const FStrain& Strain = StrainRow("ShortNotice");
	const FRules& Rules = RulesRow("Demo");
	const float Window = Strain.RipeWindowDays / Strain.FloweringDays;
	const auto CutWhen = [&](const std::function<bool(const FPlant&)>& Ready)
	{
		const FRun Run = Grow(Strain, Rules, FGrower{}, CropHours(Strain, Rules) * 2, Ready);
		return HarvestOrFail(Run.Plant, Strain, Rules).CutRipeness;
	};
	const float Young = CutWhen([](const FPlant& Plant) { return Plant.Stage == EStage::Flowering && Plant.BudGrams > 1.f; });
	const float Ripe = CutWhen(IsRipe);
	const float Late = CutWhen([&](const FPlant& Plant) { return Plant.FlowerProgress > 1.f + Window; });
	EXPECT_LT(Young, 1.f, "cut young");
	EXPECT_NEAR(Ripe, 1.f, Close, "cut ripe, inside the window");
	EXPECT_GT(Late, 1.f, "left standing");
}

SIM_TEST("what a harvest remembers: it stays with the bud through drying, curing and weighing out, onto its report card")
{
	const FRules& Rules = RulesRow("Demo");
	FPlant Plant = Budding();
	Live(Plant, { .Water = 0.14f }, 4);
	const float Progress = Plant.FlowerProgress;
	FBatch Batch = DryAndCure(HarvestOrFail(Plant, RoundStrain(), Rules), Rules, 1.f, 4.f);
	TakeGrams(Batch, WeightGrams(Batch) / 2.f);
	const FQuality Card = GradeBatch(Batch, Rules);
	EXPECT_TRUE(Batch.Stage == EBatchStage::Curing && Card.bReadyToSell, "the buds went through the jar");
	EXPECT_NEAR(Card.CutRipeness, Progress, Close, "how ripe it was cut");
	EXPECT_TRUE(Card.WorstTrouble == ETrouble::Dry, "the report card says " + TroubleName(Card.WorstTrouble));
	EXPECT_NEAR(Card.WorstTroubleStress, 4 * 0.0225, Close, "and how much stress it was");
	EXPECT_TRUE(Batch.CutRipeness == Card.CutRipeness && Batch.WorstTrouble == Card.WorstTrouble
		&& Batch.WorstTroubleStress == Card.WorstTroubleStress, "the jar keeps it for the next bag");

	const FQuality Unknown = GradeBatch(FBatch{}, Rules);
	EXPECT_TRUE(Unknown.CutRipeness < 0.f && Unknown.WorstTrouble == ETrouble::None && Unknown.WorstTroubleStress == 0.f,
		"buds nobody cut have nothing remembered");
}

SIM_TEST("what a harvest remembers: a well-kept plant is cut ripe with no trouble, every strain, rules row and lamp")
{
	for (const std::string& RulesName : Data().RulesOrder)
	{
		const FRules& Rules = Data().RulesRow(RulesName);
		for (const std::string& StrainName : Data().StrainOrder)
		{
			const FStrain& Strain = Data().Strain(StrainName);
			for (const FLamp& Lamp : { StarterLamp, FullLamp })
			{
				FGrower Kept;
				Kept.Lamp = Lamp;
				const FRun Run = Grow(Strain, Rules, Kept, CropHours(Strain, Rules), IsRipe);
				const FBatch Batch = HarvestOrFail(Run.Plant, Strain, Rules);
				const std::string Where = StrainName + " on " + RulesName + (Lamp.LightOutput < 1.f ? ", starter lamp" : ", full lamp");
				EXPECT_TRUE(Batch.WorstTrouble == ETrouble::None && Batch.WorstTroubleStress == 0.f,
					Where + ": the harvest says " + TroubleName(Batch.WorstTrouble));
				EXPECT_GE(Batch.CutRipeness, 1.f, Where);
				EXPECT_LE(Batch.CutRipeness, 1.f + Strain.RipeWindowDays / Strain.FloweringDays, Where);
			}
		}
	}
}

SIM_TEST("what a harvest remembers: careless growing is reported as what it was, on the real numbers")
{
	const FRules& Rules = RulesRow("Demo");
	FGrower Forgetful; // waters only once the leaves hang
	Forgetful.WaterBelow = 0.12f;
	Forgetful.WaterShare = 0.6f;
	FGrower Drowning; // waters every three hours, wet or not
	Drowning.WaterEveryHours = 3;
	FGrower Overfeeding;
	Overfeeding.FeedBelow = 0.75f;
	Overfeeding.FeedAmount = 0.4f;
	FGrower Scorching; // the lamp 10 cm over the leaves, which burn closer than 30
	Scorching.Lamp = FLamp{ 1.f, 10.f, 30.f };
	FGrower Closet; // one hour of light a day
	Closet.LightHours = 1;
	Closet.bShortDaysWhenReady = false;
	FGrower Stingy; // never feeds
	Stingy.bFeeds = false;

	struct FCase
	{
		const char* What;
		const char* Strain;
		FGrower Grower;
		ETrouble Expected;
	};
	const FCase Cases[] = {
		{ "forgetting to water", "ShortNotice", Forgetful, ETrouble::Dry },
		{ "drowning the pot", "ShortNotice", Drowning, ETrouble::Soaked },
		{ "pouring food on", "ShortNotice", Overfeeding, ETrouble::Burnt },
		{ "hanging the lamp in the leaves", "ShortNotice", Scorching, ETrouble::Burnt },
		{ "growing in a closet", "ShortNotice", Closet, ETrouble::Dim },
		{ "never feeding a hungry strain", "RentParty", Stingy, ETrouble::Hungry },
	};
	for (const FCase& Case : Cases)
	{
		const FStrain& Strain = StrainRow(Case.Strain);
		const FRun Run = Grow(Strain, Rules, Case.Grower, CropHours(Strain, Rules) * 2, IsRipe);
		const FBatch Batch = HarvestOrFail(Run.Plant, Strain, Rules);
		EXPECT_TRUE(Batch.WorstTrouble == Case.Expected, std::string(Case.What) + ": the harvest says " + TroubleName(Batch.WorstTrouble));
		EXPECT_GT(Batch.WorstTroubleStress, 0.f, Case.What);
	}
}

SIM_TEST("an impossible frame size in a save doesn't turn the buds into less than nothing")
{
	FPlant Plant = ContentPlant(EStage::Ripe);
	Plant.FlowerProgress = 1.f;
	Plant.Frame = -1e12f;
	AdvanceGameHour(Plant, RoundStrain(), RipenessRules(), FLight{ 1.f, 0.f });
	EXPECT_TRUE(Plant.BudGrams >= 0.f && Plant.BudGrams < 1000.f, "the bud weight stays sane: " + SimTest::Num(Plant.BudGrams));
}
