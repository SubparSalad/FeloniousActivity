// The columns of DT_PlantStrains and DT_PlantRules, in plain C++.
//
// Each number column is listed once here with its name and a sanity range. The
// automated tests use this list to read the CSV files in Data/Growing and to fail
// if a column is missing, misspelled or out of range, or if PlantDataRows.h (the
// Unreal side) drifts from it. The game uses the same checks when it loads a row.
//
// The ranges only catch typing mistakes, such as 600 instead of 60. They are not
// balance numbers: balance lives in the data tables.
//
// Adding a column: add the field to FStrain or FRules in PlantModel.h, add a line
// here, add the same name to PlantDataRows.h and PlantDataRows.cpp, and add the
// column to the CSV. The tests say which of those steps is missing.

#pragma once

#include "Growing/PlantModel.h"

namespace PlantSim
{
	template <typename TStruct>
	struct TNumberColumn
	{
		const char* Name;
		float TStruct::*Member;
		float Min;
		float Max;
	};

	// DT_PlantStrains: the row name is the strain id, then DisplayName and FloweringType, then these.
	inline constexpr TNumberColumn<FStrain> StrainNumberColumns[] = {
		{ "GerminationDays", &FStrain::GerminationDays, 0.1f, 30.f },
		{ "SeedlingDays", &FStrain::SeedlingDays, 0.5f, 60.f },
		{ "VegDays", &FStrain::VegDays, 0.5f, 180.f },
		{ "FloweringDays", &FStrain::FloweringDays, 5.f, 200.f },
		{ "RipeWindowDays", &FStrain::RipeWindowDays, 0.5f, 60.f },
		{ "FrameGrowthPerDay", &FStrain::FrameGrowthPerDay, 0.01f, 3.f },
		{ "HeightAtFullFrameCm", &FStrain::HeightAtFullFrameCm, 5.f, 500.f },
		{ "MaxDryYieldGrams", &FStrain::MaxDryYieldGrams, 1.f, 5000.f },
		{ "PotencyPercent", &FStrain::PotencyPercent, 0.f, 40.f },
		{ "AromaPotential", &FStrain::AromaPotential, 0.f, 100.f },
		{ "Stability", &FStrain::Stability, 0.f, 100.f },
		{ "Hardiness", &FStrain::Hardiness, 0.f, 100.f },
		{ "WaterUsePerGameDay", &FStrain::WaterUsePerGameDay, 0.f, 5.f },
		{ "FeedUsePerGameDay", &FStrain::FeedUsePerGameDay, 0.f, 5.f },
	};

	inline constexpr const char* StrainTextColumns[] = { "DisplayName", "FloweringType" };

	// DT_PlantRules: the row name is the preset, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "BiologySpeed", &FRules::BiologySpeed, 0.1f, 100.f },
		{ "StartWater", &FRules::StartWater, 0.f, 1.f },
		{ "StartFeed", &FRules::StartFeed, 0.f, 5.f },
		{ "SeedlingStartFrame", &FRules::SeedlingStartFrame, 0.001f, 0.5f },
		{ "WaterWiltPoint", &FRules::WaterWiltPoint, 0.f, 1.f },
		{ "WaterComfortMin", &FRules::WaterComfortMin, 0.f, 1.f },
		{ "WaterComfortMax", &FRules::WaterComfortMax, 0.f, 1.f },
		{ "WaterSoggyScore", &FRules::WaterSoggyScore, 0.f, 1.f },
		{ "SoggyAverageGameHours", &FRules::SoggyAverageGameHours, 1.f, 240.f },
		{ "SoilDryingPerGameDay", &FRules::SoilDryingPerGameDay, 0.f, 5.f },
		{ "FlushFeedLoss", &FRules::FlushFeedLoss, 0.f, 1.f },
		{ "FeedStarvedScore", &FRules::FeedStarvedScore, 0.f, 1.f },
		{ "FeedComfortMin", &FRules::FeedComfortMin, 0.001f, 5.f },
		{ "FeedComfortMax", &FRules::FeedComfortMax, 0.001f, 5.f },
		{ "FeedBurnMax", &FRules::FeedBurnMax, 0.001f, 10.f },
		{ "FeedUseMultiplier", &FRules::FeedUseMultiplier, 0.f, 10.f },
		{ "FeedPerCapful", &FRules::FeedPerCapful, 0.f, 10.f },
		{ "VegLightHours", &FRules::VegLightHours, 1.f, 24.f },
		{ "FlowerLightHours", &FRules::FlowerLightHours, 1.f, 24.f },
		{ "FlowerTriggerLightHours", &FRules::FlowerTriggerLightHours, 0.f, 24.f },
		{ "LightStarvationBelow", &FRules::LightStarvationBelow, 0.f, 1.f },
		{ "LowLightStretch", &FRules::LowLightStretch, 0.f, 3.f },
		{ "BrokenNightsToMaleFlowers", &FRules::BrokenNightsToMaleFlowers, 0.f, 30.f },
		{ "UnstableStrainNightShare", &FRules::UnstableStrainNightShare, 0.f, 1.f },
		{ "GoodNightFade", &FRules::GoodNightFade, 0.f, 5.f },
		{ "MaleFlowersOpenGameDays", &FRules::MaleFlowersOpenGameDays, 0.f, 30.f },
		{ "FullNightTroubleBudGrowth", &FRules::FullNightTroubleBudGrowth, 0.f, 1.f },
		{ "OpenMaleFlowersBudGrowth", &FRules::OpenMaleFlowersBudGrowth, 0.f, 1.f },
		{ "RoomLightLevel", &FRules::RoomLightLevel, 0.f, 0.01f },
		{ "StressThreshold", &FRules::StressThreshold, 0.01f, 1.f },
		{ "DamageThreshold", &FRules::DamageThreshold, 0.f, 1.f },
		{ "StressGainPerGameDay", &FRules::StressGainPerGameDay, 0.f, 50.f },
		{ "StressRecoveryPerGameDay", &FRules::StressRecoveryPerGameDay, 0.f, 50.f },
		{ "HealthLossPerGameDay", &FRules::HealthLossPerGameDay, 0.f, 50.f },
		{ "HealthRecoveryPerGameDay", &FRules::HealthRecoveryPerGameDay, 0.f, 50.f },
		{ "PotencyScorePerPercent", &FRules::PotencyScorePerPercent, 0.f, 20.f },
		{ "EarlyHarvestPotency", &FRules::EarlyHarvestPotency, 0.f, 1.f },
		{ "OverripePotencyLossPerDay", &FRules::OverripePotencyLossPerDay, 0.f, 1.f },
		{ "AmberPotencyLoss", &FRules::AmberPotencyLoss, 0.f, 1.f },
		{ "RipeBudGrowthLoss", &FRules::RipeBudGrowthLoss, 0.f, 1.f },
		{ "RipeningSpreadGameHours", &FRules::RipeningSpreadGameHours, 0.f, 48.f },
		{ "HairsTurnRipeness", &FRules::HairsTurnRipeness, 0.f, 2.f },
		{ "HairsBrownRipeness", &FRules::HairsBrownRipeness, 0.f, 2.f },
		{ "HairsSpreadGameHours", &FRules::HairsSpreadGameHours, 0.f, 48.f },
		{ "PotencyStressPenalty", &FRules::PotencyStressPenalty, 0.f, 1.f },
		{ "PotencyLowLightPenalty", &FRules::PotencyLowLightPenalty, 0.f, 1.f },
		{ "AromaCareWeight", &FRules::AromaCareWeight, 0.f, 1.f },
		{ "LookTrimWeight", &FRules::LookTrimWeight, 0.f, 1.f },
		{ "DefaultTrimQuality", &FRules::DefaultTrimQuality, 0.f, 1.f },
		{ "WetMoisture", &FRules::WetMoisture, 0.f, 0.95f },
		{ "DryMoisture", &FRules::DryMoisture, 0.f, 0.95f },
		{ "MinMoisture", &FRules::MinMoisture, 0.f, 0.95f },
		{ "IdealDryDays", &FRules::IdealDryDays, 0.1f, 60.f },
		{ "HarshDryDays", &FRules::HarshDryDays, 0.f, 60.f },
		{ "MoldDryDays", &FRules::MoldDryDays, 0.1f, 120.f },
		{ "FastDryAromaKeep", &FRules::FastDryAromaKeep, 0.f, 1.f },
		{ "OverDryAromaLossPerDay", &FRules::OverDryAromaLossPerDay, 0.f, 1.f },
		{ "DrySmoothness", &FRules::DrySmoothness, 0.f, 100.f },
		{ "SellableMaxMoisture", &FRules::SellableMaxMoisture, 0.f, 0.95f },
		{ "JarActivityAtDry", &FRules::JarActivityAtDry, 0.f, 1.f },
		{ "JarActivityPerMoisture", &FRules::JarActivityPerMoisture, 0.f, 20.f },
		{ "JarMoldActivity", &FRules::JarMoldActivity, 0.f, 1.f },
		{ "JarDryActivity", &FRules::JarDryActivity, 0.f, 1.f },
		{ "RoomMoisture", &FRules::RoomMoisture, 0.f, 0.95f },
		{ "BurpExchange", &FRules::BurpExchange, 0.f, 1.f },
		{ "CureSmoothnessMax", &FRules::CureSmoothnessMax, 0.f, 100.f },
		{ "CureHalfDays", &FRules::CureHalfDays, 0.1f, 120.f },
		{ "DryJarAromaLossPerDay", &FRules::DryJarAromaLossPerDay, 0.f, 1.f },
		{ "MoldSafetyLossPerDay", &FRules::MoldSafetyLossPerDay, 0.f, 100.f },
		{ "RailDryingSpeed", &FRules::RailDryingSpeed, 0.1f, 10.f },
		{ "UsualHarvestGrams", &FRules::UsualHarvestGrams, 0.f, 10000.f },
		{ "FatBudDrying", &FRules::FatBudDrying, 0.f, 0.9f },
		{ "TouchingMoldPerDay", &FRules::TouchingMoldPerDay, 0.f, 10.f },
		{ "SnapDays", &FRules::SnapDays, 0.f, 60.f },
		{ "JarDryingPace", &FRules::JarDryingPace, 0.f, 1.f },
		{ "DampJarMoldPace", &FRules::DampJarMoldPace, 0.f, 1.f },
		{ "SweatAtSnap", &FRules::SweatAtSnap, 0.f, 20.f },
		{ "SweatRisePerDay", &FRules::SweatRisePerDay, 0.f, 24.f },
		{ "SweatAirPerDay", &FRules::SweatAirPerDay, 0.f, 24.f },
		{ "SweatAromaLossPerDay", &FRules::SweatAromaLossPerDay, 0.f, 1.f },
		{ "LidOffAromaLossPerDay", &FRules::LidOffAromaLossPerDay, 0.f, 1.f },
		{ "SmellAtRipe", &FRules::SmellAtRipe, 0.f, 10.f },
		{ "SmellVegFactor", &FRules::SmellVegFactor, 0.f, 1.f },
		{ "WeightPotency", &FRules::WeightPotency, 0.f, 100.f },
		{ "WeightAroma", &FRules::WeightAroma, 0.f, 100.f },
		{ "WeightLook", &FRules::WeightLook, 0.f, 100.f },
		{ "WeightSmoothness", &FRules::WeightSmoothness, 0.f, 100.f },
		{ "WeightSafety", &FRules::WeightSafety, 0.f, 100.f },
		{ "WeightConsistency", &FRules::WeightConsistency, 0.f, 100.f },
		{ "GradeExoticMin", &FRules::GradeExoticMin, 0.f, 100.f },
		{ "GradeLoudMin", &FRules::GradeLoudMin, 0.f, 100.f },
		{ "GradeGoodMin", &FRules::GradeGoodMin, 0.f, 100.f },
		{ "GradeMidsMin", &FRules::GradeMidsMin, 0.f, 100.f },
	};

	// Checks every number column against its range. Report(Column, Problem) is called
	// once per problem. Returns how many problems there were.
	template <typename TStruct, int N, typename TReport>
	int CheckRanges(const TStruct& Row, const TNumberColumn<TStruct> (&Columns)[N], TReport&& Report)
	{
		int Problems = 0;
		for (const TNumberColumn<TStruct>& Column : Columns)
		{
			const float Value = Row.*(Column.Member);
			// Written so that a NaN fails too.
			if (!(Value >= Column.Min && Value <= Column.Max))
			{
				Report(Column.Name, "is outside its allowed range");
				++Problems;
			}
		}
		return Problems;
	}

	template <typename TReport>
	int ValidateStrain(const FStrain& Strain, TReport&& Report)
	{
		return CheckRanges(Strain, StrainNumberColumns, Report);
	}

	template <typename TReport>
	int ValidateRules(const FRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, RulesNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Rules.DamageThreshold <= Rules.StressThreshold, "DamageThreshold", "must not be above StressThreshold");
		Require(Rules.WaterWiltPoint < Rules.WaterComfortMin, "WaterWiltPoint", "must be below WaterComfortMin");
		Require(Rules.WaterComfortMin < Rules.WaterComfortMax, "WaterComfortMin", "must be below WaterComfortMax");
		Require(Rules.WaterComfortMax < 1.f, "WaterComfortMax", "must be below 1");
		Require(Rules.FeedComfortMin < Rules.FeedComfortMax, "FeedComfortMin", "must be below FeedComfortMax");
		Require(Rules.FeedComfortMax < Rules.FeedBurnMax, "FeedComfortMax", "must be below FeedBurnMax");
		Require(Rules.HairsBrownRipeness == 0.f || Rules.HairsTurnRipeness < Rules.HairsBrownRipeness,
			"HairsTurnRipeness", "must be below HairsBrownRipeness");
		Require(Rules.MinMoisture <= Rules.DryMoisture, "MinMoisture", "must not be above DryMoisture");
		Require(Rules.DryMoisture <= Rules.WetMoisture, "DryMoisture", "must not be above WetMoisture");
		Require(Rules.DryMoisture <= Rules.SellableMaxMoisture, "SellableMaxMoisture", "must not be below DryMoisture");
		Require(Rules.HarshDryDays < Rules.MoldDryDays, "HarshDryDays", "must be below MoldDryDays");
		Require(Rules.JarDryActivity < Rules.JarMoldActivity, "JarDryActivity", "must be below JarMoldActivity");
		Require(Rules.RoomMoisture < Rules.DryMoisture || Rules.DryMoisture == Rules.WetMoisture,
			"RoomMoisture", "must be below DryMoisture, or burping can't dry a jar");
		Require(Rules.GradeMidsMin < Rules.GradeGoodMin && Rules.GradeGoodMin < Rules.GradeLoudMin
			&& Rules.GradeLoudMin < Rules.GradeExoticMin, "GradeMidsMin", "grade thresholds must rise from Mids to Exotic");
		Require(Rules.WeightPotency + Rules.WeightAroma + Rules.WeightLook + Rules.WeightSmoothness
			+ Rules.WeightSafety + Rules.WeightConsistency > 0.f, "WeightPotency", "the quality weights add up to 0");
		return Problems;
	}
}
