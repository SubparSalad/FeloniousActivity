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
		MoveToJar(Batch);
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

SIM_TEST("a tall strain outgrows a closet and burns on the lamp; a short one fits")
{
	const FRules& Rules = RulesRow("Demo");
	FGrower Grower;
	Grower.Lamp = UpgradeLamp;
	Grower.CeilingAboveSoilCm = 140.f; // the lamp can't hang any higher than this
	const FRun Tall = Grow(StrainRow("RentParty"), Rules, Grower, CropHours(StrainRow("RentParty"), Rules), IsRipe);
	const FRun Short = Grow(StrainRow("ShortNotice"), Rules, Grower, CropHours(StrainRow("ShortNotice"), Rules), IsRipe);
	std::printf("    tip burn: Rent Party %.2f, Short Notice %.2f\n", Tall.MaxTipBurn, Short.MaxTipBurn);
	EXPECT_GT(Tall.MaxTipBurn, 0.1f, "Rent Party burns on a lamp at the closet ceiling");
	EXPECT_LT(Short.MaxTipBurn, 0.01f, "Short Notice stays clear of the same lamp");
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
	MoveToJar(Damp);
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
	EXPECT_LT(Seconds, 1.0, "seconds for all the 100-day runs");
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
