// A fingerprint of everything the plant and its harvest do over a few hundred
// grows: every number of the plant after every hour, and of the batch while it
// dries and cures, folded into one number. A scripted grower with its own dice
// waters too much and too little, feeds, hangs the lamp too low and too high,
// harvests early and late, and jars the buds wet and dry, so nearly every path of
// the plant model is walked.
//
// The grow room tests (GrowRoomTests.cpp) use it to prove that the plant plays
// exactly as it did before a room could have air, mold or pests: the number is
// written into the test, taken from the plant model before that code existed. The
// strain and rules numbers are frozen here too, so tuning a data table doesn't
// change it.

#pragma once

#include "EconomyFingerprint.h"
#include "Growing/PlantModel.h"

#include <bit>
#include <cstdint>

namespace SimTest
{
	// How often the runs did the things they are meant to cover.
	struct FPlantRunCounts
	{
		int Runs = 0;
		int Harvests = 0;
		int Deaths = 0;
		int Burned = 0;
		int Thirsty = 0;
		int Soggy = 0;
		int Moldy = 0;
		int Jarred = 0;
	};

	// The rows of DT_PlantStrains as they were on 22 December 2026, before grow problems.
	inline PlantSim::FStrain FrozenStrain(bool bAutoflower)
	{
		PlantSim::FStrain Strain;
		Strain.FloweringType = bAutoflower ? PlantSim::EFloweringType::Autoflower : PlantSim::EFloweringType::Photoperiod;
		Strain.GerminationDays = 2.f;
		Strain.SeedlingDays = bAutoflower ? 10.f : 12.f;
		Strain.VegDays = bAutoflower ? 18.f : 14.f;
		Strain.FloweringDays = bAutoflower ? 42.f : 63.f;
		Strain.RipeWindowDays = bAutoflower ? 8.f : 12.f;
		Strain.FrameGrowthPerDay = bAutoflower ? 0.125f : 0.13f;
		Strain.HeightAtFullFrameCm = bAutoflower ? 60.f : 110.f;
		Strain.MaxDryYieldGrams = bAutoflower ? 28.f : 95.f;
		Strain.PotencyPercent = bAutoflower ? 14.f : 20.f;
		Strain.AromaPotential = bAutoflower ? 55.f : 85.f;
		Strain.Stability = bAutoflower ? 75.f : 70.f;
		Strain.Hardiness = bAutoflower ? 70.f : 45.f;
		Strain.WaterUsePerGameDay = bAutoflower ? 0.24f : 0.36f;
		Strain.FeedUsePerGameDay = bAutoflower ? 0.064f : 0.104f;
		return Strain;
	}

	// The VersionOne row of DT_PlantRules on the same day, or the Demo row.
	inline PlantSim::FRules FrozenRules(bool bVersionOne)
	{
		PlantSim::FRules Rules;
		Rules.BiologySpeed = bVersionOne ? 20.f : 10.f;
		Rules.StartWater = bVersionOne ? 0.4f : 0.8f;
		Rules.StartFeed = 0.5f;
		Rules.SeedlingStartFrame = 0.03f;
		Rules.WaterWiltPoint = 0.05f;
		Rules.WaterComfortMin = 0.3f;
		Rules.WaterComfortMax = 0.75f;
		Rules.WaterSoggyScore = 0.45f;
		Rules.SoggyAverageGameHours = 12.f;
		Rules.SoilDryingPerGameDay = 0.2f;
		Rules.FlushFeedLoss = 0.5f;
		Rules.FeedStarvedScore = 0.3f;
		Rules.FeedComfortMin = 0.25f;
		Rules.FeedComfortMax = 0.75f;
		Rules.FeedBurnMax = 1.25f;
		Rules.FeedUseMultiplier = bVersionOne ? 0.f : 1.f;
		Rules.VegLightHours = 18.f;
		Rules.FlowerLightHours = 12.f;
		Rules.FlowerTriggerLightHours = 12.f;
		Rules.LightStarvationBelow = 0.2f;
		Rules.LowLightStretch = 0.4f;
		Rules.StressThreshold = 0.7f;
		Rules.DamageThreshold = 0.4f;
		Rules.StressGainPerGameDay = 1.f;
		Rules.StressRecoveryPerGameDay = 0.15f;
		Rules.HealthLossPerGameDay = 2.f;
		Rules.HealthRecoveryPerGameDay = 0.5f;
		Rules.PotencyScorePerPercent = 4.5f;
		Rules.EarlyHarvestPotency = 0.5f;
		Rules.OverripePotencyLossPerDay = 0.02f;
		Rules.PotencyStressPenalty = 0.3f;
		Rules.PotencyLowLightPenalty = 0.3f;
		Rules.AromaCareWeight = 0.4f;
		Rules.LookTrimWeight = 0.3f;
		Rules.DefaultTrimQuality = 0.7f;
		Rules.WetMoisture = bVersionOne ? 0.12f : 0.75f;
		Rules.DryMoisture = 0.12f;
		Rules.MinMoisture = 0.06f;
		Rules.IdealDryDays = 10.f;
		Rules.HarshDryDays = 6.f;
		Rules.MoldDryDays = 16.f;
		Rules.FastDryAromaKeep = 0.6f;
		Rules.OverDryAromaLossPerDay = 0.03f;
		Rules.DrySmoothness = 60.f;
		Rules.SellableMaxMoisture = 0.15f;
		Rules.JarActivityAtDry = 0.62f;
		Rules.JarActivityPerMoisture = 2.f;
		Rules.JarMoldActivity = 0.65f;
		Rules.JarDryActivity = 0.5f;
		Rules.RoomMoisture = 0.09f;
		Rules.BurpExchange = 0.15f;
		Rules.CureSmoothnessMax = 40.f;
		Rules.CureHalfDays = 7.f;
		Rules.DryJarAromaLossPerDay = 0.02f;
		Rules.MoldSafetyLossPerDay = 15.f;
		Rules.SmellAtRipe = 10.f;
		Rules.SmellVegFactor = 0.1f;
		Rules.WeightPotency = 3.f;
		Rules.WeightAroma = 2.f;
		Rules.WeightLook = 2.f;
		Rules.WeightSmoothness = 2.f;
		Rules.WeightSafety = 1.f;
		Rules.WeightConsistency = 1.f;
		Rules.GradeExoticMin = 90.f;
		Rules.GradeLoudMin = 75.f;
		Rules.GradeGoodMin = 55.f;
		Rules.GradeMidsMin = 35.f;
		return Rules;
	}

	// The exact number, down to its last digit.
	inline void AddExact(FFingerprint& Print, float Number)
	{
		Print.Add(static_cast<std::int64_t>(std::bit_cast<std::uint32_t>(Number)));
	}

	inline void AddPlant(FFingerprint& Print, const PlantSim::FPlant& Plant)
	{
		Print.Add(static_cast<std::int64_t>(Plant.Stage));
		for (const float Number : { Plant.AgeHours, Plant.StageHours, Plant.Frame, Plant.BudGrams, Plant.FlowerProgress,
			Plant.Water, Plant.RootWetness, Plant.Feed, Plant.Health, Plant.Stress, Plant.TipBurn, Plant.Legginess,
			Plant.GrowthHours, Plant.LastWaterScore, Plant.LastFeedScore, Plant.LastDailyLight, Plant.FlowerStatHours,
			Plant.FlowerCareSum, Plant.FlowerStressSum, Plant.FlowerLightSum })
		{
			AddExact(Print, Number);
		}
	}

	inline void AddLook(FFingerprint& Print, const PlantSim::FLook& Look)
	{
		for (const float Number : { Look.Size, Look.HeightCm, Look.BudFill, Look.Droop, Look.Yellowing, Look.TipBurn,
			Look.Legginess, Look.WaterLevel, Look.ClearShare, Look.CloudyShare, Look.AmberShare })
		{
			AddExact(Print, Number);
		}
	}

	inline void AddBatch(FFingerprint& Print, const PlantSim::FBatch& Batch, const PlantSim::FRules& Rules)
	{
		Print.Add(static_cast<std::int64_t>(Batch.Stage));
		for (const float Number : { Batch.DryGrams, Batch.Moisture, Batch.PotencyPercent, Batch.Care, Batch.AromaPotential,
			Batch.Consistency, Batch.TrimQuality, Batch.DryingHours, Batch.DryProgress, Batch.DaysToDry,
			Batch.DrySmoothnessScore, Batch.AromaKeep, Batch.MoldDays, Batch.CureHours })
		{
			AddExact(Print, Number);
		}
		// The report card, to a thousandth of a point: curing uses a power of two,
		// whose last digit differs between math libraries.
		const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, Rules);
		for (const float Score : { Quality.Potency, Quality.Aroma, Quality.Look, Quality.Smoothness, Quality.Safety,
			Quality.Consistency, Quality.Overall, Quality.WeightGrams })
		{
			Print.Add(std::llround(static_cast<double>(Score) * 1000.0));
		}
		Print.Add(static_cast<std::int64_t>(Quality.Grade));
		Print.Add(Quality.bReadyToSell ? 1 : 0);
	}

	inline std::uint64_t PlantFingerprint(bool bOpenJars, FPlantRunCounts* OutCounts = nullptr)
	{
		using namespace PlantSim;
		FFingerprint Print;
		FPlantRunCounts Counts;
		for (int Run = 0; Run < 240; ++Run)
		{
			++Counts.Runs;
			FPlayerDice Dice{ static_cast<std::uint64_t>(Run) * 7919u + 13u };
			const FStrain Strain = FrozenStrain(Run % 2 == 0);
			const FRules Rules = FrozenRules(Run % 4 < 2);
			// The habits of this run's grower, good and bad, in tenths and centimeters.
			const float WaterBelow = 0.05f + 0.1f * static_cast<float>(Dice.Roll(8));
			const float WaterShare = 0.2f + 0.2f * static_cast<float>(Dice.Roll(6));
			const float FeedBelow = 0.1f * static_cast<float>(Dice.Roll(10));
			const float FeedAmount = 0.1f * static_cast<float>(1 + Dice.Roll(5));
			const FLamp Lamp{ 0.35f + 0.15f * static_cast<float>(Dice.Roll(5)), 40.f, 25.f };
			const float LampGap = 10.f + 5.f * static_cast<float>(Dice.Roll(10));
			const int LitHours = 12 + 2 * Dice.Roll(4);
			const int LateHours = 12 * Dice.Roll(16);
			FPlant Plant = NewPlant(Rules);
			FBatch Batch;
			int RipeHours = 0;
			bool bCut = false;
			bool bBurned = false;
			bool bSoggy = false;
			for (int Hour = 0; Hour < 24 * 24 && !bCut; ++Hour)
			{
				if (Plant.Water < WaterBelow)
				{
					Water(Plant, Rules, WaterShare);
				}
				if (Plant.Feed < FeedBelow)
				{
					Feed(Plant, FeedAmount);
				}
				const bool bShortDays = Plant.Stage == EStage::Vegetative && Plant.StageHours >= Strain.VegDays * HoursPerDay;
				const bool bFlowering = Plant.FlowerProgress > 0.f;
				const bool bLampOn = Hour % HoursPerDay < (bShortDays || bFlowering ? 12 : LitHours);
				const FLight Light = LightAtCanopy(Lamp, bLampOn, LampGap);
				const std::uint32_t Events = AdvanceGameHour(Plant, Strain, Rules, Light);
				Print.Add(Events);
				AddPlant(Print, Plant);
				AddLook(Print, LookOf(Plant, Strain, Rules));
				AddExact(Print, SmellOf(Plant, Strain, Rules));
				Counts.Deaths += (Events & Event::Died) != 0 ? 1 : 0;
				Counts.Thirsty += (Events & Event::BecameThirsty) != 0 ? 1 : 0;
				bBurned = bBurned || Plant.TipBurn > 0.5f;
				bSoggy = bSoggy || Plant.RootWetness > Rules.WaterComfortMax;
				RipeHours += Plant.Stage == EStage::Ripe || Plant.Stage == EStage::Overripe ? 1 : 0;
				if (RipeHours > LateHours)
				{
					bCut = Harvest(Plant, Strain, Rules, 0.1f * static_cast<float>(Dice.Roll(11)), Batch);
				}
			}
			Counts.Burned += bBurned ? 1 : 0;
			Counts.Soggy += bSoggy ? 1 : 0;
			if (!bCut)
			{
				continue;
			}
			++Counts.Harvests;
			// Drying and curing: some hang it too fast or too slow, some jar it wet.
			const float DryingSpeed = 0.3f + 0.2f * static_cast<float>(Dice.Roll(10));
			const float JarAt = 0.6f + 0.1f * static_cast<float>(Dice.Roll(8));
			const int BurpEvery = 6 + 6 * Dice.Roll(8);
			for (int Hour = 0; Hour < 24 * 10; ++Hour)
			{
				if (Batch.Stage == EBatchStage::Drying && Batch.DryProgress >= JarAt)
				{
					MoveToJar(Batch, Rules);
					++Counts.Jarred;
				}
				if (bOpenJars && Batch.Stage == EBatchStage::Curing && Hour % BurpEvery == 0)
				{
					Burp(Batch, Rules);
				}
				AdvanceBatchGameHour(Batch, Rules, DryingSpeed);
				if (Hour == 100)
				{
					TakeGrams(Batch, 3.5f);
				}
				AddBatch(Print, Batch, Rules);
				AddExact(Print, SmellOf(Batch, Rules));
			}
			Counts.Moldy += Batch.MoldDays > 0.f ? 1 : 0;
		}
		if (OutCounts != nullptr)
		{
			*OutCounts = Counts;
		}
		return Print.Value;
	}
}
