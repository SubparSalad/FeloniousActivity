// Automated tests for how a harvest is dried and cured: the drying line and the rail by the
// lamp, the stem test, fat buds, branches that touch, a gift branch, the jar, its sweat and
// its lid, taking a jar back to the line, the penalty for a rushed dry, and how all of it
// saves. Run them with: bash Tools/test-sim.sh
//
// Every number the rules under test use is set here (see TestRules), so retuning the data
// tables doesn't break these tests. BiologySpeed is 1, so one call of AdvanceBatchGameHour is
// one biological hour, and "days" below are biological days.

#include "PlantData.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Growing/PlantModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace PlantSim;
using SimTest::SameBits;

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

	const FRules& RulesRow(const char* Name)
	{
		EXPECT_TRUE(Data().Rules.count(Name) == 1, std::string("rules row missing: ") + Name);
		return Data().RulesRow(Name);
	}

	constexpr float NaN = std::numeric_limits<float>::quiet_NaN();
	constexpr float Endless = std::numeric_limits<float>::infinity();

	// The drying and curing numbers these tests play by, on top of a real row.
	FRules TestRules()
	{
		FRules Rules = RulesRow("VersionOne");
		Rules.BiologySpeed = 1.f;
		Rules.WetMoisture = 0.75f;
		Rules.DryMoisture = 0.12f;
		Rules.MinMoisture = 0.06f;
		Rules.IdealDryDays = 10.f;
		Rules.HarshDryDays = 10.f; // anything quicker than the line costs
		Rules.MoldDryDays = 16.f;
		Rules.FastDryAromaKeep = 0.6f;
		Rules.OverDryAromaLossPerDay = 0.03f;
		Rules.DrySmoothness = 60.f;
		Rules.SellableMaxMoisture = 0.15f;
		Rules.JarActivityAtDry = 0.62f;
		Rules.JarActivityPerMoisture = 2.f;
		Rules.JarMoldActivity = 0.65f; // buds wetter than 13.5% mold in the jar
		Rules.JarDryActivity = 0.5f;
		Rules.RoomMoisture = 0.09f;
		Rules.BurpExchange = 0.25f;
		Rules.CureSmoothnessMax = 40.f;
		Rules.CureHalfDays = 7.f;
		Rules.DryJarAromaLossPerDay = 0.02f;
		Rules.MoldSafetyLossPerDay = 15.f;
		Rules.RailDryingSpeed = 2.f;
		Rules.UsualHarvestGrams = 20.f;
		Rules.FatBudDrying = 0.5f;
		Rules.TouchingMoldPerDay = 0.2f;
		Rules.SnapDays = 2.f;
		Rules.JarDryingPace = 0.5f;
		Rules.DampJarMoldPace = 0.25f;
		Rules.SweatAtSnap = 3.f;
		Rules.SweatRisePerDay = 0.25f;
		Rules.SweatAirPerDay = 3.f;
		Rules.SweatAromaLossPerDay = 0.01f;
		Rules.LidOffAromaLossPerDay = 0.02f;
		return Rules;
	}

	// A fresh cut of a usual harvest, as Harvest would make it.
	FBatch FreshCut(const FRules& Rules, float DryGrams = 20.f)
	{
		FBatch Batch;
		Batch.DryGrams = DryGrams;
		Batch.Moisture = Rules.WetMoisture;
		Batch.PotencyPercent = 15.f;
		Batch.Care = 0.8f;
		Batch.AromaPotential = 60.f;
		Batch.Consistency = 70.f;
		Batch.TrimQuality = 0.8f;
		if (Rules.UsualHarvestGrams > 0.f)
		{
			Batch.Thickness = 1.f + Rules.FatBudDrying * (DryGrams / Rules.UsualHarvestGrams - 1.f);
		}
		return Batch;
	}

	void Hours(FBatch& Batch, const FRules& Rules, int Count, float Speed = 1.f)
	{
		for (int Hour = 0; Hour < Count; ++Hour)
		{
			AdvanceBatchGameHour(Batch, Rules, Speed);
		}
	}

	// Hangs until the buds are this far along (1 is dry). Returns the hours it took.
	int HangUntil(FBatch& Batch, const FRules& Rules, float Progress)
	{
		int Count = 0;
		while (Batch.DryProgress < Progress && Count < 100000)
		{
			AdvanceBatchGameHour(Batch, Rules, 1.f);
			++Count;
		}
		return Count;
	}

	// What the line has left in the buds at this much progress, up to dry.
	float MoistureAt(const FRules& Rules, float Progress)
	{
		return Rules.WetMoisture + (Rules.DryMoisture - Rules.WetMoisture) * Progress;
	}

	// A jar filled the moment the stems snap on the line.
	FBatch JarredAtSnap(const FRules& Rules)
	{
		FBatch Batch = FreshCut(Rules);
		HangUntil(Batch, Rules, 1.f);
		MoveToJar(Batch, Rules);
		return Batch;
	}

	bool SameBatchBits(const FBatch& A, const FBatch& B)
	{
		return A.Stage == B.Stage && SameBits(A.DryGrams, B.DryGrams) && SameBits(A.Moisture, B.Moisture)
			&& SameBits(A.PotencyPercent, B.PotencyPercent) && SameBits(A.Care, B.Care) && SameBits(A.AromaPotential, B.AromaPotential)
			&& SameBits(A.Consistency, B.Consistency) && SameBits(A.TrimQuality, B.TrimQuality) && SameBits(A.DryingHours, B.DryingHours)
			&& SameBits(A.DryProgress, B.DryProgress) && SameBits(A.DaysToDry, B.DaysToDry)
			&& SameBits(A.DrySmoothnessScore, B.DrySmoothnessScore) && SameBits(A.AromaKeep, B.AromaKeep)
			&& SameBits(A.MoldDays, B.MoldDays) && SameBits(A.CureHours, B.CureHours) && SameBits(A.Taint, B.Taint)
			&& A.bOnRail == B.bOnRail && SameBits(A.Touching, B.Touching) && SameBits(A.Thickness, B.Thickness)
			&& SameBits(A.Sweat, B.Sweat) && SameBits(A.SweatInside, B.SweatInside) && A.bLidOff == B.bLidOff && A.bAired == B.bAired;
	}

	bool SameQualityBits(const FQuality& A, const FQuality& B)
	{
		return SameBits(A.PotencyPercent, B.PotencyPercent) && SameBits(A.Potency, B.Potency) && SameBits(A.Aroma, B.Aroma)
			&& SameBits(A.Look, B.Look) && SameBits(A.Smoothness, B.Smoothness) && SameBits(A.Safety, B.Safety)
			&& SameBits(A.Consistency, B.Consistency) && SameBits(A.Overall, B.Overall) && A.Grade == B.Grade
			&& A.bReadyToSell == B.bReadyToSell && SameBits(A.WeightGrams, B.WeightGrams);
	}

	bool AllNumbersReal(const FBatch& Batch, const FRules& Rules)
	{
		const FQuality Quality = GradeBatch(Batch, Rules);
		const float Values[] = { Batch.DryGrams, Batch.Moisture, Batch.DryingHours, Batch.DryProgress, Batch.DaysToDry,
			Batch.DrySmoothnessScore, Batch.AromaKeep, Batch.MoldDays, Batch.CureHours, Batch.Sweat, Batch.SweatInside,
			Quality.Aroma, Quality.Smoothness, Quality.Safety, Quality.Overall, Quality.WeightGrams };
		for (const float Value : Values)
		{
			if (!std::isfinite(Value))
			{
				return false;
			}
		}
		return true;
	}

	// The same dice every run.
	struct FDice
	{
		std::uint32_t State;
		int Roll(int Sides)
		{
			State = State * 1664525u + 1013904223u;
			return static_cast<int>((State >> 16) % static_cast<std::uint32_t>(Sides));
		}
		float Share() { return static_cast<float>(Roll(10001)) / 10000.f; }
	};
}

// Drying and curing as they were before the hanging and sweat rules, copied from the model, so
// "switched off" can be checked bit for bit against what a save or a player had before.
namespace BeforeTheRules
{
	namespace
	{
		float Clamp01(float Value) { return Value < 0.f ? 0.f : (Value > 1.f ? 1.f : Value); }
		float AtLeast(float Value, float Floor) { return Value < Floor ? Floor : Value; }
		float Mix(float From, float To, float Share) { return From + (To - From) * Share; }
		float Smaller(float A, float B) { return A < B ? A : B; }
		float Larger(float A, float B) { return A > B ? A : B; }
		float Ramp(float Value, float From, float To)
		{
			if (From == To)
			{
				return Value >= To ? 1.f : 0.f;
			}
			return Clamp01((Value - From) / (To - From));
		}
		float MoistureForProgress(float Progress, const FRules& Rules)
		{
			if (Progress <= 1.f)
			{
				return Mix(Rules.WetMoisture, Rules.DryMoisture, Clamp01(Progress));
			}
			return Larger(Rules.MinMoisture, Rules.DryMoisture - (Progress - 1.f) * (Rules.DryMoisture - Rules.MinMoisture));
		}
		float Activity(const FBatch& Batch, const FRules& Rules)
		{
			return Clamp01(Rules.JarActivityAtDry + (Batch.Moisture - Rules.DryMoisture) * Rules.JarActivityPerMoisture);
		}
	}

	static void Advance(FBatch& Batch, const FRules& Rules, float DryingSpeed)
	{
		const float Day = static_cast<float>(HoursPerDay);
		const float BioHours = AtLeast(Rules.BiologySpeed, 0.f);
		if (BioHours <= 0.f)
		{
			return;
		}
		const int Steps = std::max(1, static_cast<int>(std::ceil(BioHours)));
		const float Step = BioHours / static_cast<float>(Steps);
		const float Speed = std::isfinite(DryingSpeed) ? AtLeast(DryingSpeed, 0.f) : 0.f;
		for (int Index = 0; Index < Steps; ++Index)
		{
			if (Batch.Stage == EBatchStage::Drying)
			{
				Batch.DryingHours += Step;
				if (Rules.IdealDryDays > 0.f)
				{
					Batch.DryProgress += Speed * Step / (Rules.IdealDryDays * Day);
				}
				if (Batch.DryProgress >= 1.f && Batch.DaysToDry < 0.f)
				{
					Batch.DaysToDry = Batch.DryingHours / Day;
					const float Gentle = Ramp(Batch.DaysToDry, 0.f, Rules.HarshDryDays);
					Batch.AromaKeep *= Mix(Rules.FastDryAromaKeep, 1.f, Gentle);
					Batch.DrySmoothnessScore = Rules.DrySmoothness * Gentle;
				}
				else if (Batch.DryProgress > 1.f)
				{
					Batch.AromaKeep -= Rules.OverDryAromaLossPerDay * Step / Day;
				}
				if (Batch.DryProgress < 1.f && Batch.DryingHours > Rules.MoldDryDays * Day)
				{
					Batch.MoldDays += Step / Day;
				}
				Batch.Moisture = MoistureForProgress(Batch.DryProgress, Rules);
			}
			else
			{
				Batch.CureHours += Step;
				const float Damp = Activity(Batch, Rules);
				if (Damp > Rules.JarMoldActivity)
				{
					Batch.MoldDays += Step / Day;
				}
				if (Damp < Rules.JarDryActivity)
				{
					Batch.AromaKeep -= Rules.DryJarAromaLossPerDay * Step / Day;
				}
			}
			Batch.AromaKeep = Clamp01(Batch.AromaKeep);
		}
	}

	static void Jar(FBatch& Batch) { Batch.Stage = EBatchStage::Curing; }

	static void Burp(FBatch& Batch, const FRules& Rules)
	{
		if (Batch.Stage == EBatchStage::Curing && Batch.Moisture > Rules.RoomMoisture)
		{
			const float Aired = Batch.Moisture - Clamp01(Rules.BurpExchange) * (Batch.Moisture - Rules.RoomMoisture);
			const float DryHours = Rules.IdealDryDays * static_cast<float>(HoursPerDay);
			const float OnTheLine = Batch.DryProgress + (DryHours > 0.f ? Batch.CureHours / DryHours : 0.f);
			Batch.Moisture = Smaller(Batch.Moisture, Larger(Aired, MoistureForProgress(OnTheLine, Rules)));
		}
	}

	static FQuality Grade(const FBatch& Batch, const FRules& Rules)
	{
		const float Day = static_cast<float>(HoursPerDay);
		FQuality Quality;
		Quality.PotencyPercent = AtLeast(Batch.PotencyPercent, 0.f);
		Quality.Potency = 100.f * Clamp01(Batch.PotencyPercent * Rules.PotencyScorePerPercent / 100.f);
		Quality.Aroma = 100.f * Clamp01(Batch.AromaPotential / 100.f
			* Mix(1.f - Rules.AromaCareWeight, 1.f, Batch.Care) * Clamp01(Batch.AromaKeep));
		Quality.Look = 100.f * Clamp01(Mix(Batch.Care, Batch.TrimQuality, Rules.LookTrimWeight));
		float Smoothness = Batch.DrySmoothnessScore >= 0.f ? Batch.DrySmoothnessScore
			: (Batch.Moisture <= Rules.SellableMaxMoisture ? Rules.DrySmoothness : 0.f);
		if (Batch.Stage == EBatchStage::Curing && Rules.CureHalfDays > 0.f)
		{
			Smoothness += Rules.CureSmoothnessMax * (1.f - std::exp2(-(Batch.CureHours / Day) / Rules.CureHalfDays));
		}
		const float Taint = AtLeast(Batch.Taint, 0.f);
		Quality.Smoothness = 100.f * Clamp01((Smoothness - Taint) / 100.f);
		Quality.Safety = 100.f * Clamp01((100.f - Rules.MoldSafetyLossPerDay * Batch.MoldDays - Taint) / 100.f);
		Quality.Consistency = 100.f * Clamp01(Batch.Consistency / 100.f);
		const float WeightSum = Rules.WeightPotency + Rules.WeightAroma + Rules.WeightLook
			+ Rules.WeightSmoothness + Rules.WeightSafety + Rules.WeightConsistency;
		if (WeightSum > 0.f)
		{
			Quality.Overall = (Quality.Potency * Rules.WeightPotency + Quality.Aroma * Rules.WeightAroma
				+ Quality.Look * Rules.WeightLook + Quality.Smoothness * Rules.WeightSmoothness
				+ Quality.Safety * Rules.WeightSafety + Quality.Consistency * Rules.WeightConsistency) / WeightSum;
		}
		Quality.Grade = GradeForScore(Quality.Overall, Rules);
		Quality.bReadyToSell = Batch.DryGrams > 0.f && Batch.Moisture <= Rules.SellableMaxMoisture;
		Quality.WeightGrams = WeightGrams(Batch);
		return Quality;
	}
}

// ---------------------------------------------------------------------------
// The line, the rail and the stem

SIM_TEST("the rail by the lamp dries RailDryingSpeed times as fast as the line, and a branch can be moved back")
{
	const FRules Rules = TestRules();
	FBatch Line = FreshCut(Rules);
	FBatch Rail = FreshCut(Rules);
	EXPECT_TRUE(HangBatch(Rail, Rules, true, 0.f), "hung on the rail");
	Hours(Line, Rules, 100);
	Hours(Rail, Rules, 100);
	EXPECT_NEAR(Line.DryProgress, 100.f / 240.f, 1e-4, "100 hours of a 10 day line dry");
	EXPECT_NEAR(Rail.DryProgress, 2.f * Line.DryProgress, 1e-4, "twice as far on the rail");
	EXPECT_LT(Rail.Moisture, Line.Moisture, "and drier for it");

	EXPECT_TRUE(HangBatch(Rail, Rules, false, 0.f), "moved to the line");
	const float Before = Rail.DryProgress;
	Hours(Rail, Rules, 10);
	EXPECT_NEAR(Rail.DryProgress - Before, 10.f / 240.f, 1e-4, "back at the line's speed");
}

SIM_TEST("hanging refuses a jarred batch and a share that is no real number, and clamps the share")
{
	const FRules Rules = TestRules();
	FBatch Jarred = JarredAtSnap(Rules);
	const FBatch Sealed = Jarred;
	EXPECT_TRUE(!HangBatch(Jarred, Rules, true, 0.5f), "a jar isn't hung");
	EXPECT_TRUE(SameBatchBits(Jarred, Sealed), "and nothing about it changes");

	FBatch Batch = FreshCut(Rules);
	HangBatch(Batch, Rules, true, 0.25f);
	const FBatch Hung = Batch;
	for (const float Share : { NaN, Endless, -Endless })
	{
		EXPECT_TRUE(!HangBatch(Batch, Rules, false, Share), "a share that isn't a real number is refused");
		EXPECT_TRUE(SameBatchBits(Batch, Hung), "and it stays where it was");
	}
	EXPECT_TRUE(HangBatch(Batch, Rules, true, -3.f), "a share below 0");
	EXPECT_NEAR(Batch.Touching, 0.f, 0.0, "counts as none touching");
	EXPECT_TRUE(HangBatch(Batch, Rules, true, FLT_MAX), "a huge share");
	EXPECT_NEAR(Batch.Touching, 1.f, 0.0, "counts as all of them");
}

SIM_TEST("a drying speed that is no real number or below zero dries nothing, and a huge one breaks no number")
{
	const FRules Rules = TestRules();
	for (const float Speed : { NaN, Endless, -Endless, -5.f, 0.f })
	{
		FBatch Batch = FreshCut(Rules);
		HangBatch(Batch, Rules, true, 0.f);
		Hours(Batch, Rules, 48, Speed);
		EXPECT_NEAR(Batch.DryProgress, 0.f, 0.0, "no drying at speed " + SimTest::Num(Speed));
		EXPECT_NEAR(Batch.Moisture, Rules.WetMoisture, 0.0, "still wet");
		EXPECT_TRUE(AllNumbersReal(Batch, Rules), "no broken numbers");
	}
	FBatch Batch = FreshCut(Rules);
	HangBatch(Batch, Rules, true, 1.f);
	Hours(Batch, Rules, 48, 1e20f);
	EXPECT_TRUE(AllNumbersReal(Batch, Rules), "a furnace leaves real numbers");
	EXPECT_NEAR(Batch.Moisture, Rules.MinMoisture, 1e-6, "bone dry, no drier");
	EXPECT_TRUE(StemSign(Batch, Rules) == EStemSign::Crumbles, "and it crumbles");
	EXPECT_GE(Batch.AromaKeep, 0.f, "smell never goes below nothing");
}

SIM_TEST("a stem bends while damp, snaps for SnapDays past dry and then crumbles")
{
	const FRules Rules = TestRules();
	for (const float Grams : { 12.f, 20.f, 28.f })
	{
		FBatch Batch = FreshCut(Rules, Grams);
		int Hour = 0;
		int FirstSnap = -1;
		int Snaps = 0;
		bool bBentAgain = false;
		EStemSign Sign = StemSign(Batch, Rules);
		EXPECT_TRUE(Sign == EStemSign::Bends, "a fresh stem bends");
		while (Sign != EStemSign::Crumbles && Hour < 2000)
		{
			Hours(Batch, Rules, 1);
			++Hour;
			Sign = StemSign(Batch, Rules);
			if (Sign == EStemSign::Snaps)
			{
				FirstSnap = FirstSnap < 0 ? Hour : FirstSnap;
				++Snaps;
			}
			bBentAgain = bBentAgain || (Sign == EStemSign::Bends && FirstSnap >= 0);
		}
		const std::string Size = SimTest::Num(Grams) + " g";
		EXPECT_NEAR(FirstSnap, 240.f * Batch.Thickness, 2.0, Size + ": snaps once the line has dried it");
		EXPECT_NEAR(Snaps, 24.f * Rules.SnapDays, 2.0, Size + ": and for SnapDays after");
		EXPECT_TRUE(!bBentAgain, Size + ": a dry stem doesn't bend again");
	}
}

SIM_TEST("days past dry on the stem are counted in the batch's own line days")
{
	const FRules Rules = TestRules();
	FBatch Usual = FreshCut(Rules);
	FBatch Fat = FreshCut(Rules, 30.f); // thickness 1.25: 12.5 days on the line
	Usual.DryProgress = Fat.DryProgress = 1.18f;
	EXPECT_TRUE(StemSign(Usual, Rules) == EStemSign::Snaps, "1.8 days past dry still snaps");
	EXPECT_TRUE(StemSign(Fat, Rules) == EStemSign::Crumbles, "2.25 days past dry crumbles");
}

SIM_TEST("branches that touch grow mold while damp, more the more of them touch, and stop once dry")
{
	const FRules Rules = TestRules();
	FBatch Apart = FreshCut(Rules);
	FBatch Half = FreshCut(Rules);
	FBatch All = FreshCut(Rules);
	FBatch OnRail = FreshCut(Rules);
	HangBatch(Apart, Rules, false, 0.f);
	HangBatch(Half, Rules, false, 0.5f);
	HangBatch(All, Rules, false, 1.f);
	HangBatch(OnRail, Rules, true, 1.f);
	for (FBatch* Batch : { &Apart, &Half, &All, &OnRail })
	{
		HangUntil(*Batch, Rules, 1.f);
	}
	EXPECT_NEAR(Apart.MoldDays, 0.f, 0.0, "none when nothing touches");
	EXPECT_NEAR(All.MoldDays, 10.f * Rules.TouchingMoldPerDay, 0.02, "ten damp days of touching");
	EXPECT_NEAR(Half.MoldDays, 0.5f * All.MoldDays, 0.02, "half as much for half the branches");
	EXPECT_NEAR(OnRail.MoldDays, 0.5f * All.MoldDays, 0.02, "half as many damp days on the rail");
	EXPECT_LT(GradeBatch(All, Rules).Safety, GradeBatch(Apart, Rules).Safety, "and it shows");

	const float Grown = All.MoldDays;
	Hours(All, Rules, 48);
	EXPECT_NEAR(All.MoldDays, Grown, 0.0, "dry branches don't mold for touching");

	FBatch Moved = FreshCut(Rules);
	HangBatch(Moved, Rules, false, 1.f);
	Hours(Moved, Rules, 120);
	HangBatch(Moved, Rules, false, 0.f);
	const float Before = Moved.MoldDays;
	HangUntil(Moved, Rules, 1.f);
	EXPECT_NEAR(Moved.MoldDays, Before, 0.0, "moving them apart stops it");
}

// ---------------------------------------------------------------------------
// Fat buds and the gift branch

SIM_TEST("a heavier harvest than usual has fatter buds, which dry slower in proportion")
{
	FRules Rules = TestRules();
	const FStrain Strain = Data().Strain("ShortNotice");
	const auto Cut = [&Strain](const FRules& With, float Grams)
	{
		FPlant Plant;
		Plant.Stage = EStage::Ripe;
		Plant.BudGrams = Grams;
		Plant.FlowerProgress = 1.f;
		Plant.FlowerStatHours = 100.f;
		Plant.FlowerCareSum = 80.f;
		Plant.FlowerLightSum = 100.f;
		FBatch Batch;
		EXPECT_TRUE(Harvest(Plant, Strain, With, 0.8f, Batch), "harvested");
		return Batch;
	};
	EXPECT_NEAR(Cut(Rules, 20.f).Thickness, 1.f, 1e-6, "a usual harvest");
	EXPECT_NEAR(Cut(Rules, 30.f).Thickness, 1.25f, 1e-6, "half as much again is a quarter fatter");
	EXPECT_NEAR(Cut(Rules, 10.f).Thickness, 0.75f, 1e-6, "a thin harvest");

	for (const float Grams : { 10.f, 30.f })
	{
		FBatch Batch = Cut(Rules, Grams);
		const float Thickness = Batch.Thickness;
		const int Taken = HangUntil(Batch, Rules, 1.f);
		EXPECT_NEAR(Taken, 240.f * Thickness, 2.0, "dries for its thickness");
		EXPECT_NEAR(GradeBatch(Batch, Rules).Smoothness, Rules.DrySmoothness, 0.5, "and isn't rushed for taking less or more time");
	}

	Rules.FatBudDrying = 0.f;
	EXPECT_NEAR(Cut(Rules, 60.f).Thickness, 1.f, 0.0, "switched off");
	Rules = TestRules();
	Rules.UsualHarvestGrams = 0.f;
	EXPECT_NEAR(Cut(Rules, 60.f).Thickness, 1.f, 0.0, "no usual harvest, no fat buds");
}

SIM_TEST("a gift branch weighs what was asked once dry and is as good as it was grown")
{
	const FRules Rules = TestRules();
	FStrain Strain;
	Strain.PotencyPercent = 14.f;
	Strain.AromaPotential = 55.f;
	Strain.Stability = 75.f;
	FBatch Branch;
	EXPECT_TRUE(GiftBranch(Strain, Rules, 3.5f, 0.5f, Branch), "a branch");
	EXPECT_TRUE(Branch.Stage == EBatchStage::Drying, "fresh cut, to be hung");
	EXPECT_NEAR(Branch.Moisture, Rules.WetMoisture, 0.0, "wet");
	EXPECT_NEAR(Branch.PotencyPercent, 7.f, 1e-5, "half as strong as the strain can be");
	EXPECT_NEAR(Branch.Care, 0.5f, 0.0, "half the care");
	EXPECT_NEAR(Branch.TrimQuality, 0.5f, 0.0, "half the trim");
	EXPECT_NEAR(Branch.AromaPotential, 55.f, 0.0, "the strain's smell");
	EXPECT_NEAR(Branch.Consistency, 75.f, 0.0, "and its sameness");
	EXPECT_NEAR(Branch.Thickness, 1.f, 0.0, "a usual bud");
	FBatch Dried = Branch;
	while (Dried.Moisture > Rules.DryMoisture)
	{
		Hours(Dried, Rules, 1);
	}
	EXPECT_NEAR(WeightGrams(Dried), 3.5f, 0.03, "an eighth once dry");

	FBatch Best;
	EXPECT_TRUE(GiftBranch(Strain, Rules, 3.5f, 7.f, Best), "quality above 1");
	EXPECT_NEAR(Best.PotencyPercent, 14.f, 1e-5, "is just the best");
	EXPECT_TRUE(GiftBranch(Strain, Rules, 3.5f, FLT_MAX, Best), "a huge quality");
	EXPECT_NEAR(Best.Care, 1.f, 0.0, "is the best too");

	FBatch Untouched = JarredAtSnap(Rules);
	const FBatch Kept = Untouched;
	const float Bad[] = { 0.f, -1.f, -FLT_MAX, NaN, Endless, -Endless };
	for (const float Value : Bad)
	{
		EXPECT_TRUE(!GiftBranch(Strain, Rules, Value, 0.5f, Untouched), "no branch of " + SimTest::Num(Value) + " grams");
		EXPECT_TRUE(!GiftBranch(Strain, Rules, 3.5f, Value, Untouched), "no branch of quality " + SimTest::Num(Value));
	}
	EXPECT_TRUE(SameBatchBits(Untouched, Kept), "and the batch given is left alone");
}

// ---------------------------------------------------------------------------
// The jar, the sweat and the lid

SIM_TEST("jarring fills the damp inside by how wet the buds are, and jarring a jar again changes nothing")
{
	const FRules Rules = TestRules();
	FBatch Wet = FreshCut(Rules);
	Wet.Sweat = 2.f;
	Wet.bAired = true;
	Wet.bLidOff = true;
	MoveToJar(Wet, Rules);
	EXPECT_TRUE(Wet.Stage == EBatchStage::Curing, "in the jar");
	EXPECT_NEAR(Wet.SweatInside, 3.f * 0.75f / 0.12f, 1e-4, "buds jarred wet have far more to sweat out");
	EXPECT_NEAR(Wet.Sweat, 0.f, 0.0, "a dry surface at first");
	EXPECT_TRUE(!Wet.bLidOff && !Wet.bAired, "a closed jar, not aired yet");

	FBatch Snapped = JarredAtSnap(Rules);
	EXPECT_NEAR(Snapped.SweatInside, 3.f * Snapped.Moisture / 0.12f, 1e-4, "SweatAtSnap at the snap");

	Hours(Snapped, Rules, 30);
	Burp(Snapped, Rules);
	const FBatch Aired = Snapped;
	MoveToJar(Snapped, Rules);
	EXPECT_TRUE(SameBatchBits(Snapped, Aired), "jarring it again doesn't fill the sweat back up");
}

SIM_TEST("damp inside comes up to the surface, and from 1 up the buds feel soft")
{
	const FRules Rules = TestRules();
	FBatch Jar = JarredAtSnap(Rules);
	const float Start = Jar.SweatInside;
	int SoftAfter = -1;
	for (int Hour = 1; Hour <= 240; ++Hour)
	{
		Hours(Jar, Rules, 1);
		EXPECT_NEAR(Jar.Sweat + Jar.SweatInside, Start, 1e-3, "no damp appears or vanishes under a closed lid");
		if (SoftAfter < 0 && JarSign(Jar, Rules) == EJarSign::Soft)
		{
			SoftAfter = Hour;
		}
	}
	const float PerHour = 1.f - Rules.SweatRisePerDay / 24.f;
	EXPECT_NEAR(Jar.SweatInside, Start * std::pow(PerHour, 240.f), 1e-3, "a quarter of what is inside comes up each day");
	EXPECT_NEAR(SoftAfter, std::ceil(std::log(1.f - 1.f / Start) / std::log(PerHour)), 1.0, "soft once 1 is on the surface");
}

SIM_TEST("the jar shows fog above the mold line, soft buds from 1 up, else crisp, and nothing on the line")
{
	const FRules Rules = TestRules();
	FBatch Jar = JarredAtSnap(Rules);
	EXPECT_TRUE(JarSign(Jar, Rules) == EJarSign::Crisp, "just filled");
	Jar.Sweat = 0.999f;
	EXPECT_TRUE(JarSign(Jar, Rules) == EJarSign::Crisp, "not soft yet");
	Jar.Sweat = 1.f;
	EXPECT_TRUE(JarSign(Jar, Rules) == EJarSign::Soft, "soft");
	Jar.Moisture = 0.2f;
	EXPECT_TRUE(JarSign(Jar, Rules) == EJarSign::Fog, "fog, even when soft");
	Jar.Sweat = 0.f;
	EXPECT_TRUE(JarSign(Jar, Rules) == EJarSign::Fog, "fog with a dry surface");
	FBatch Hanging = FreshCut(Rules);
	Hanging.Sweat = 5.f;
	EXPECT_TRUE(JarSign(Hanging, Rules) == EJarSign::Crisp, "there is no jar to read");
}

SIM_TEST("under a closed lid soft buds lose smell for each softening still inside, and crisp ones don't")
{
	const FRules Rules = TestRules();
	const auto AfterOneHour = [&Rules](float Surface, float Inside)
	{
		FBatch Jar = JarredAtSnap(Rules);
		Jar.Sweat = Surface;
		Jar.SweatInside = Inside;
		Hours(Jar, Rules, 1);
		return Jar;
	};
	const FBatch Soft = AfterOneHour(1.5f, 2.f);
	EXPECT_NEAR(Soft.AromaKeep, 1.f - Rules.SweatAromaLossPerDay * Soft.SweatInside / 24.f, 1e-6, "soft, with more to come");
	EXPECT_NEAR(AfterOneHour(1.5f, 4.f).AromaKeep, 1.f - Rules.SweatAromaLossPerDay * 4.f * (1.f - 0.25f / 24.f) / 24.f, 1e-6,
		"twice as much inside costs twice as much");
	EXPECT_NEAR(AfterOneHour(0.5f, 0.2f).AromaKeep, 1.f, 0.0, "crisp buds lose nothing");
	EXPECT_NEAR(AfterOneHour(5.f, 0.f).AromaKeep, 1.f, 0.0, "nor soft ones with nothing left inside");
}

SIM_TEST("with the lid off the surface damp leaves, nothing cures and the smell fades")
{
	FRules Rules = TestRules();
	FBatch Jar = JarredAtSnap(Rules);
	Hours(Jar, Rules, 60);
	const float Cured = Jar.CureHours;
	const float Kept = Jar.AromaKeep;
	EXPECT_TRUE(SetLid(Jar, Rules, true), "lid off");
	EXPECT_GE(Jar.Sweat, 1.f, "soft when it came off");
	const float Inside = Jar.SweatInside;
	Hours(Jar, Rules, 24);
	EXPECT_NEAR(Jar.SweatInside, Inside * std::pow(1.f - Rules.SweatRisePerDay / 24.f, 24.f), 1e-4, "damp keeps coming up");
	EXPECT_NEAR(Jar.CureHours, Cured, 0.0, "no curing with the lid off");
	EXPECT_LT(Jar.Sweat, 0.2f, "a day of air takes the surface damp");
	EXPECT_NEAR(Jar.AromaKeep, Kept - Rules.LidOffAromaLossPerDay, 1e-5, "a day of smell lost, and no more for being soft");
	EXPECT_TRUE(JarSign(Jar, Rules) == EJarSign::Crisp, "crisp again");

	// No airing: the buds stay soft, and still only the lid-off loss counts.
	Rules.SweatAirPerDay = 0.f;
	FBatch Still = JarredAtSnap(Rules);
	Still.Sweat = 2.f;
	Still.bLidOff = true;
	Hours(Still, Rules, 24);
	EXPECT_NEAR(Still.AromaKeep, 1.f - Rules.LidOffAromaLossPerDay, 1e-5, "no sweat loss through an open lid");
}

SIM_TEST("lifting a lid counts as one burp, and only when it was on")
{
	const FRules Rules = TestRules();
	FBatch Jar = JarredAtSnap(Rules);
	Jar.Sweat = 2.f;
	EXPECT_TRUE(SetLid(Jar, Rules, true), "lifted");
	EXPECT_TRUE(Jar.bLidOff && Jar.bAired, "off, and the jar has been aired");
	EXPECT_NEAR(Jar.Sweat, 2.f, 1e-6, "a quick lift takes no sweat: the lid has to stay off a while");
	const FBatch Open = Jar;
	EXPECT_TRUE(SetLid(Jar, Rules, true), "lifting an open lid");
	EXPECT_TRUE(SameBatchBits(Jar, Open), "changes nothing");
	EXPECT_TRUE(SetLid(Jar, Rules, false), "closed");
	EXPECT_TRUE(!Jar.bLidOff, "on");
	EXPECT_NEAR(Jar.Sweat, 2.f, 1e-6, "closing it airs nothing");
	EXPECT_TRUE(SetLid(Jar, Rules, true), "lifted again");
	EXPECT_NEAR(Jar.Sweat, 2.f, 1e-6, "nor does lifting it again");

	FBatch Hanging = FreshCut(Rules);
	const FBatch Before = Hanging;
	EXPECT_TRUE(!SetLid(Hanging, Rules, true) && !SetLid(Hanging, Rules, false), "nothing to lift on the line");
	Burp(Hanging, Rules);
	EXPECT_TRUE(SameBatchBits(Hanging, Before), "and a burp does nothing there");
}

SIM_TEST("a burp lets damp out of the buds but not the sweat, and does nothing through a lid already off")
{
	const FRules Rules = TestRules();
	FBatch Jar = JarredAtSnap(Rules);
	const float AtTheSnap = Jar.Moisture;
	Jar.Sweat = 2.f;
	Burp(Jar, Rules);
	EXPECT_NEAR(Jar.Sweat, 2.f, 1e-6, "tapping the lid doesn't clear the sweat");
	EXPECT_NEAR(Jar.Moisture, AtTheSnap, 1e-6, "no time in the jar, so no water has left the buds");
	Hours(Jar, Rules, 24);
	Burp(Jar, Rules);
	EXPECT_NEAR(Jar.Moisture, AtTheSnap - 0.05f * 0.06f, 1e-4, "a day in the jar dries like half a day on the line");

	SetLid(Jar, Rules, true);
	const FBatch Open = Jar;
	Burp(Jar, Rules);
	EXPECT_TRUE(SameBatchBits(Jar, Open), "an open jar can't be burped");
}

SIM_TEST("burping a jar over and over never dries it faster than JarDryingPace times the line")
{
	for (const float Pace : { 0.f, 0.5f, 1.f })
	{
		FRules Rules = TestRules();
		Rules.JarDryingPace = Pace;
		FBatch Jar = FreshCut(Rules);
		MoveToJar(Jar, Rules);
		for (int Hour = 1; Hour <= 240; ++Hour)
		{
			Hours(Jar, Rules, 1);
			for (int Lift = 0; Lift < 20; ++Lift)
			{
				Burp(Jar, Rules);
				SetLid(Jar, Rules, true);
				SetLid(Jar, Rules, false);
			}
			const float Floor = MoistureAt(Rules, Pace * static_cast<float>(Hour) / 240.f);
			EXPECT_GE(Jar.Moisture, Floor - 1e-4f, "no drier than the line at this pace, pace " + SimTest::Num(Pace));
		}
		EXPECT_NEAR(Jar.Moisture, MoistureAt(Rules, Pace), 1e-3, "and it does keep up with that, pace " + SimTest::Num(Pace));
	}
}

SIM_TEST("a damp jar molds DampJarMoldPace days a day, and a dry one not at all")
{
	const FRules Rules = TestRules();
	FBatch Damp = FreshCut(Rules);
	Damp.Moisture = 0.2f;
	MoveToJar(Damp, Rules);
	Hours(Damp, Rules, 48);
	EXPECT_NEAR(Damp.MoldDays, 2.f * Rules.DampJarMoldPace, 1e-4, "two damp days");
	FBatch Dry = JarredAtSnap(Rules);
	Hours(Dry, Rules, 240);
	EXPECT_NEAR(Dry.MoldDays, 0.f, 0.0, "none in a dry jar");
}

// ---------------------------------------------------------------------------
// Back to the line

SIM_TEST("taking a jar back to the line restarts the cure and counts what it aired as time on the line")
{
	const FRules Rules = TestRules();
	FBatch Batch = FreshCut(Rules);
	HangBatch(Batch, Rules, true, 0.5f);
	HangUntil(Batch, Rules, 0.5f);
	const float Hung = Batch.DryingHours;
	const float Reached = Batch.DryProgress;
	MoveToJar(Batch, Rules);
	for (int Hour = 0; Hour < 96; ++Hour)
	{
		Hours(Batch, Rules, 1);
		Burp(Batch, Rules);
	}
	const float Aired = (Rules.WetMoisture - Batch.Moisture) / (Rules.WetMoisture - Rules.DryMoisture);
	EXPECT_GT(Aired, Reached + 0.1f, "four days of burping dried it some more");
	const float Mold = Batch.MoldDays;
	const float Keep = Batch.AromaKeep;
	SetLid(Batch, Rules, true);

	EXPECT_TRUE(BackToLine(Batch, Rules), "hung again");
	EXPECT_TRUE(Batch.Stage == EBatchStage::Drying, "on the line");
	EXPECT_NEAR(Batch.DryProgress, Aired, 1e-3, "as far along as the jar got it");
	EXPECT_NEAR(Batch.DryingHours, Hung + (Aired - Reached) * 240.f, 0.3, "counted as time on the line");
	EXPECT_TRUE(!Batch.bOnRail, "on the line, not the rail");
	EXPECT_NEAR(Batch.Touching, 0.f, 0.0, "hung apart");
	EXPECT_NEAR(Batch.CureHours, 0.f, 0.0, "the cure starts over");
	EXPECT_NEAR(Batch.Sweat + Batch.SweatInside, 0.f, 0.0, "no jar, no sweat");
	EXPECT_TRUE(!Batch.bLidOff && !Batch.bAired, "no lid");
	EXPECT_NEAR(Batch.MoldDays, Mold, 0.0, "mold stays");
	EXPECT_NEAR(Batch.AromaKeep, Keep, 0.0, "and lost smell stays lost");

	const FBatch Once = Batch;
	EXPECT_TRUE(!BackToLine(Batch, Rules), "it is on the line already");
	EXPECT_TRUE(SameBatchBits(Batch, Once), "so nothing changes");

	FBatch Fresh = FreshCut(Rules);
	HangUntil(Fresh, Rules, 0.5f);
	FBatch Back = Fresh;
	MoveToJar(Back, Rules);
	BackToLine(Back, Rules);
	EXPECT_NEAR(Back.DryProgress, Fresh.DryProgress, 1e-6, "in and straight out again gains nothing");
	EXPECT_NEAR(Back.DryingHours, Fresh.DryingHours, 0.01, "nor any time");
}

SIM_TEST("taking a jar back to the line never wipes the verdict on a rushed dry or unwinds over-drying")
{
	const FRules Rules = TestRules();
	FBatch Rushed = FreshCut(Rules);
	HangBatch(Rushed, Rules, true, 0.f);
	HangUntil(Rushed, Rules, 1.4f);
	const float Smooth = Rushed.DrySmoothnessScore;
	const float Progress = Rushed.DryProgress;
	const float Days = Rushed.DaysToDry;
	MoveToJar(Rushed, Rules);
	BackToLine(Rushed, Rules);
	EXPECT_NEAR(Rushed.DaysToDry, Days, 0.0, "judged once");
	EXPECT_NEAR(Rushed.DrySmoothnessScore, Smooth, 0.0, "the verdict stays");
	EXPECT_NEAR(Rushed.DryProgress, Progress, 0.0, "over-dried buds stay over-dried");
	Hours(Rushed, Rules, 240);
	EXPECT_NEAR(Rushed.DrySmoothnessScore, Smooth, 0.0, "a slow finish doesn't soften it");
}

// ---------------------------------------------------------------------------
// A rushed dry

SIM_TEST("rail buds taken down before they are dry count as rushed, the same as finished ones")
{
	FRules Rules = TestRules();
	Rules.CureSmoothnessMax = 0.f; // only the drying counts here
	FBatch Finished = FreshCut(Rules);
	HangBatch(Finished, Rules, true, 0.f);
	HangUntil(Finished, Rules, 1.f);
	const FQuality Judged = GradeBatch(Finished, Rules);
	EXPECT_NEAR(Judged.Smoothness, 30.f, 0.3, "twice the line's speed, half the smoothness");

	FBatch Early = FreshCut(Rules);
	HangBatch(Early, Rules, true, 0.f);
	HangUntil(Early, Rules, 0.96f);
	EXPECT_TRUE(GradeBatch(Early, Rules).bReadyToSell && Early.DaysToDry < 0.f, "sellable before it is judged");
	EXPECT_NEAR(GradeBatch(Early, Rules).Smoothness, Judged.Smoothness, 0.3, "sold off the line early");
	EXPECT_NEAR(GradeBatch(Early, Rules).Aroma, Judged.Aroma, 0.3, "with the same lost smell");

	// Jarred halfway, then burped dry: what the jar aired counts as time on the line, so it is kinder
	// than the rail alone and still not as good as a whole dry on the line.
	FBatch Jarred = FreshCut(Rules);
	HangBatch(Jarred, Rules, true, 0.f);
	HangUntil(Jarred, Rules, 0.5f);
	MoveToJar(Jarred, Rules);
	while (!GradeBatch(Jarred, Rules).bReadyToSell && Jarred.CureHours < 2000.f)
	{
		Hours(Jarred, Rules, 1);
		Burp(Jarred, Rules);
	}
	EXPECT_TRUE(GradeBatch(Jarred, Rules).bReadyToSell, "burped dry");
	EXPECT_GT(GradeBatch(Jarred, Rules).Smoothness, Judged.Smoothness, "the slow finish in glass counts");
	EXPECT_LT(GradeBatch(Jarred, Rules).Smoothness, Rules.DrySmoothness - 1.f, "the rushed half still costs");
}

SIM_TEST("line buds taken down early and a cut not yet hung aren't counted as rushed")
{
	FRules Rules = TestRules();
	Rules.CureSmoothnessMax = 0.f;
	for (const float Grams : { 12.f, 20.f, 28.f })
	{
		FBatch Early = FreshCut(Rules, Grams);
		HangUntil(Early, Rules, 0.96f);
		EXPECT_NEAR(GradeBatch(Early, Rules).Smoothness, Rules.DrySmoothness, 0.3, "off the line a little early");
	}
	FBatch Cut = FreshCut(Rules);
	const float Full = GradeBatch(Cut, Rules).Aroma;
	HangBatch(Cut, Rules, true, 0.f);
	EXPECT_NEAR(GradeBatch(Cut, Rules).Aroma, Full, 0.0, "hanging it costs nothing until time passes");
}

SIM_TEST("a rushed dry is charged once, when it is judged, and not again")
{
	const FRules Rules = TestRules();
	FBatch Rail = FreshCut(Rules);
	HangBatch(Rail, Rules, true, 0.f);
	HangUntil(Rail, Rules, 1.f);
	EXPECT_NEAR(Rail.AromaKeep, 0.8f, 0.005, "half way from the whole smell to what an instant dry keeps");
	const float Full = 100.f * 0.6f * (1.f - Rules.AromaCareWeight + Rules.AromaCareWeight * 0.8f);
	EXPECT_NEAR(GradeBatch(Rail, Rules).Aroma, Full * Rail.AromaKeep, 0.01, "the report card takes it off once");
}

SIM_TEST("for a usual harvest the rail is only quicker than the line, never better")
{
	const FRules Rules = TestRules();
	for (const float Grams : { 12.f, 20.f, 28.f })
	{
		FBatch Line = FreshCut(Rules, Grams);
		FBatch Rail = FreshCut(Rules, Grams);
		HangBatch(Rail, Rules, true, 0.f);
		int LineJarred = -1;
		int RailJarred = -1;
		for (int Hour = 1; Hour <= 24 * 40; ++Hour)
		{
			for (FBatch* Batch : { &Line, &Rail })
			{
				Hours(*Batch, Rules, 1);
				if (Batch->Stage == EBatchStage::Drying && StemSign(*Batch, Rules) == EStemSign::Snaps)
				{
					MoveToJar(*Batch, Rules);
					(Batch == &Line ? LineJarred : RailJarred) = Hour;
				}
				else if (Batch->Stage == EBatchStage::Curing)
				{
					SetLid(*Batch, Rules, !Batch->bLidOff && JarSign(*Batch, Rules) == EJarSign::Soft);
				}
			}
			if (Hour % 48 == 0 && Hour >= 24 * 10 * Line.Thickness)
			{
				EXPECT_LT(GradeBatch(Rail, Rules).Overall, GradeBatch(Line, Rules).Overall,
					"the line wins " + SimTest::Num(Hour / 24.0) + " days after the cut, " + SimTest::Num(Grams) + " g");
			}
		}
		EXPECT_TRUE(LineJarred > 0 && RailJarred > 0, "both were jarred");
		EXPECT_LT(RailJarred, LineJarred, "and the rail is sooner");
	}
}

// ---------------------------------------------------------------------------
// Switched off

SIM_TEST("with the new rules switched off, drying and curing go exactly as before them")
{
	for (const char* Name : { "VersionOne", "Demo", "Standard", "GrowersCut" })
	{
		FRules Rules = RulesRow(Name);
		Rules.RailDryingSpeed = 1.f;
		Rules.UsualHarvestGrams = 17.f;
		Rules.FatBudDrying = 0.f;
		Rules.TouchingMoldPerDay = 0.f;
		Rules.JarDryingPace = 1.f;
		Rules.DampJarMoldPace = 1.f;
		Rules.SweatAtSnap = 0.f;
		Rules.LidOffAromaLossPerDay = 0.f;
		Rules.IdealDryDays = 10.f;
		Rules.HarshDryDays = 6.f; // a quicker dry than the line is free down to here, as before
		FDice Dice{ 2025u };
		bool bSame = true;
		std::string FirstDifference;
		for (int Play = 0; Play < 40; ++Play)
		{
			FBatch Old = FreshCut(Rules, 5.f + 40.f * Dice.Share());
			Old.Thickness = 1.f;
			if (Dice.Roll(4) == 0)
			{
				Old.Moisture = Rules.DryMoisture; // cut dry, as version one does
			}
			FBatch New = Old;
			const float Speeds[] = { 0.f, 0.4f, 1.f, 1.f, 1.7f, 3.f, 8.f, -1.f, NaN };
			const float Speed = Speeds[Dice.Roll(9)];
			const int JarAt = Dice.Roll(600);
			for (int Hour = 0; Hour < 600 && bSame; ++Hour)
			{
				if (Dice.Roll(20) == 0)
				{
					HangBatch(New, Rules, Dice.Roll(2) == 0, Dice.Share());
				}
				if (Hour == JarAt)
				{
					BeforeTheRules::Jar(Old);
					MoveToJar(New, Rules);
				}
				if (Dice.Roll(12) == 0)
				{
					for (int Lift = Dice.Roll(6); Lift >= 0; --Lift)
					{
						BeforeTheRules::Burp(Old, Rules);
						Burp(New, Rules);
					}
				}
				BeforeTheRules::Advance(Old, Rules, Speed);
				AdvanceBatchGameHour(New, Rules, Speed);
				const FQuality Was = BeforeTheRules::Grade(Old, Rules);
				const FQuality Is = GradeBatch(New, Rules);
				bSame = Old.Stage == New.Stage && SameBits(Old.Moisture, New.Moisture) && SameBits(Old.DryingHours, New.DryingHours)
					&& SameBits(Old.DryProgress, New.DryProgress) && SameBits(Old.DaysToDry, New.DaysToDry)
					&& SameBits(Old.DrySmoothnessScore, New.DrySmoothnessScore) && SameBits(Old.AromaKeep, New.AromaKeep)
					&& SameBits(Old.MoldDays, New.MoldDays) && SameBits(Old.CureHours, New.CureHours)
					&& SameQualityBits(Was, Is) && New.Sweat == 0.f && New.SweatInside == 0.f
					&& JarSign(New, Rules) != EJarSign::Soft;
				if (!bSame)
				{
					FirstDifference = "play " + std::to_string(Play) + ", hour " + std::to_string(Hour);
				}
			}
		}
		EXPECT_TRUE(bSame, std::string(Name) + " went differently: " + FirstDifference);
	}
}

// ---------------------------------------------------------------------------
// Saving. The fields these rules added are written only when they aren't plain.

SIM_TEST("a hung, jarred, sweating batch saves and loads exactly, and goes on the same")
{
	const FRules Rules = TestRules();
	FBatch Hanging = FreshCut(Rules, 30.f);
	HangBatch(Hanging, Rules, true, 0.5f);
	Hours(Hanging, Rules, 30);

	FBatch Jarred = Hanging;
	HangUntil(Jarred, Rules, 0.9f);
	MoveToJar(Jarred, Rules);
	Hours(Jarred, Rules, 50);
	SetLid(Jarred, Rules, true);
	Hours(Jarred, Rules, 3);
	EXPECT_TRUE(Jarred.bOnRail && Jarred.Touching > 0.f && Jarred.Thickness > 1.f && Jarred.Sweat > 0.f
		&& Jarred.SweatInside > 0.f && Jarred.bLidOff && Jarred.bAired && Jarred.MoldDays > 0.f, "every new value is in use");

	for (const FBatch& Batch : { Hanging, Jarred })
	{
		const SaveSim::FBatchSave Tray{ true, "GrowersCut", Batch };
		SaveSim::FBatchSave Back;
		std::string Problem;
		EXPECT_TRUE(SaveSim::ReadBatch(SaveSim::WriteBatch(Tray), Back, Problem), "loads: " + Problem);
		EXPECT_TRUE(Back.bHasBatch && Back.RulesRow == "GrowersCut", "the tray and its rules");
		EXPECT_TRUE(SameBatchBits(Back.Batch, Batch), "every value, bit for bit");

		FBatch Straight = Batch;
		FBatch Loaded = Back.Batch;
		for (int Hour = 0; Hour < 200; ++Hour)
		{
			if (Hour == 5 || Hour == 120)
			{
				for (FBatch* Each : { &Straight, &Loaded })
				{
					if (!SetLid(*Each, Rules, false))
					{
						MoveToJar(*Each, Rules);
					}
				}
			}
			if (Hour % 30 == 7)
			{
				Burp(Straight, Rules);
				Burp(Loaded, Rules);
			}
			AdvanceBatchGameHour(Straight, Rules, 1.f);
			AdvanceBatchGameHour(Loaded, Rules, 1.f);
		}
		EXPECT_TRUE(SameBatchBits(Straight, Loaded), "goes on the same after loading");
		EXPECT_TRUE(SameQualityBits(GradeBatch(Straight, Rules), GradeBatch(Loaded, Rules)), "same report card");
	}
}

SIM_TEST("a plain batch writes none of the new fields, and a save from before them reads as plain")
{
	const FRules Rules = TestRules();
	FBatch Plain = FreshCut(Rules);
	Hours(Plain, Rules, 100);
	SaveSim::FBatchSave Tray{ true, "VersionOne", Plain };
	const SaveSim::FSection Written = SaveSim::WriteBatch(Tray);
	SaveSim::FFieldReader Section(Written.Payload);
	SaveSim::FFieldReader Model;
	EXPECT_TRUE(Section.ReadObject(3, Model), "the batch model");
	for (std::uint16_t Tag = 32; Tag <= 38; ++Tag)
	{
		EXPECT_TRUE(!Model.Has(Tag), "field " + std::to_string(Tag) + " isn't written for a plain batch");
	}

	// A section as the game wrote it before these rules: fields 1 to 15 only.
	FBatch Old = JarredAtSnap(Rules);
	Old.SweatInside = 0.f;
	Old.CureHours = 30.f;
	SaveSim::FFieldWriter Fields;
	Fields.WriteInt32(1, static_cast<std::int32_t>(Old.Stage));
	const float Values[] = { Old.DryGrams, Old.Moisture, Old.PotencyPercent, Old.Care, Old.AromaPotential, Old.Consistency,
		Old.TrimQuality, Old.DryingHours, Old.DryProgress, Old.DaysToDry, Old.DrySmoothnessScore, Old.AromaKeep, Old.MoldDays,
		Old.CureHours };
	std::uint16_t Tag = 2;
	for (const float Value : Values)
	{
		Fields.WriteFloat(Tag++, Value);
	}
	SaveSim::FFieldWriter Out;
	Out.WriteBool(1, true);
	Out.WriteString(2, "VersionOne");
	Out.WriteObject(3, Fields);
	SaveSim::FSection Section1;
	Section1.Version = SaveSim::BatchVersion;
	Section1.Payload = Out.TakeBytes();

	SaveSim::FBatchSave Back;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadBatch(Section1, Back, Problem), "the old section loads: " + Problem);
	const FBatch& Read = Back.Batch;
	EXPECT_TRUE(!Read.bOnRail, "hung on the line");
	EXPECT_NEAR(Read.Touching, 0.f, 0.0, "nothing touching");
	EXPECT_NEAR(Read.Thickness, 1.f, 0.0, "a usual bud");
	EXPECT_NEAR(Read.Sweat + Read.SweatInside, 0.f, 0.0, "no sweat");
	EXPECT_TRUE(!Read.bLidOff && !Read.bAired, "a closed jar, not aired");
	EXPECT_TRUE(SameBatchBits(Read, Old), "and everything else as it was saved");
}

SIM_TEST("a new field that is no real number is refused, never loaded")
{
	const FRules Rules = TestRules();
	float FBatch::* const Fields[] = { &FBatch::Touching, &FBatch::Thickness, &FBatch::Sweat,
		&FBatch::SweatInside };
	for (float FBatch::* const Field : Fields)
	{
		for (const float Value : { NaN, Endless, -Endless, FLT_MAX })
		{
			SaveSim::FBatchSave Tray{ true, "GrowersCut", JarredAtSnap(Rules) };
			Tray.Batch.*Field = Value;
			SaveSim::FBatchSave Back;
			std::string Problem;
			EXPECT_TRUE(!SaveSim::ReadBatch(SaveSim::WriteBatch(Tray), Back, Problem) && !Problem.empty(),
				"refused: " + SimTest::Num(Value));
		}
	}
}

SIM_TEST("a fat harvest hung the careful way on the line doesn't mold before the rail would")
{
	const FRules Rules = TestRules();
	FBatch Line = FreshCut(Rules, 50.f); // well over a usual harvest, so longer on the line than MoldDryDays
	FBatch Rail = Line;
	HangBatch(Rail, Rules, true, 0.f);
	HangUntil(Line, Rules, 1.f);
	HangUntil(Rail, Rules, 1.f);
	EXPECT_NEAR(Line.MoldDays, 0.f, 0.0, "mold days on the line");
	EXPECT_GE(GradeBatch(Line, Rules).Safety, GradeBatch(Rail, Rules).Safety, "safety: line against rail");
}

SIM_TEST("buds aired below dry weigh no more when they go back on the line")
{
	const FRules Rules = TestRules();
	FBatch Jar = JarredAtSnap(Rules);
	for (int Hour = 0; Hour < 240; ++Hour)
	{
		Hours(Jar, Rules, 1);
		Burp(Jar, Rules);
	}
	const float InJar = WeightGrams(Jar);
	EXPECT_TRUE(BackToLine(Jar, Rules), "hung again");
	Hours(Jar, Rules, 1);
	EXPECT_LE(WeightGrams(Jar), InJar + 1e-4f, "grams after an hour back on the line");
}

SIM_TEST("with the lid off the buds go on drying, slower than on the line and never past dry")
{
	const FRules Rules = TestRules();
	FBatch Jar = FreshCut(Rules);
	HangUntil(Jar, Rules, 0.5f);
	FBatch Line = Jar;
	MoveToJar(Jar, Rules);
	EXPECT_TRUE(SetLid(Jar, Rules, true), "lifted");
	const float Start = Jar.Moisture;
	Hours(Jar, Rules, 4);
	Hours(Line, Rules, 4);
	EXPECT_LT(Jar.Moisture, Start, "it dries");
	EXPECT_GT(Jar.Moisture, Line.Moisture, "slower than the line");
	EXPECT_NEAR(Jar.CureHours, 0.f, 0.0, "and nothing cures");
	Hours(Jar, Rules, 500);
	EXPECT_NEAR(Jar.Moisture, Rules.DryMoisture, 1e-6, "as far as dry");
}

SIM_TEST("a branch on the rail dries at whatever the rail's number says now")
{
	FRules Rules = TestRules();
	FBatch Rail = FreshCut(Rules);
	HangBatch(Rail, Rules, true, 0.f);
	FBatch Retuned = Rail;
	Hours(Rail, Rules, 2);
	Rules.RailDryingSpeed = 3.f;
	Hours(Retuned, Rules, 2);
	EXPECT_GT(Retuned.DryProgress, Rail.DryProgress, "the spot is saved, not its speed");
}

SIM_TEST("a save with a drying number out of its range is refused")
{
	const FRules Rules = TestRules();
	const auto Loads = [](const FBatch& Batch)
	{
		SaveSim::FBatchSave Back;
		std::string Problem;
		return SaveSim::ReadBatch(SaveSim::WriteBatch(SaveSim::FBatchSave{ true, "GrowersCut", Batch }), Back, Problem);
	};
	float FBatch::* const Fields[] = { &FBatch::Touching, &FBatch::Thickness, &FBatch::Sweat, &FBatch::SweatInside };
	for (float FBatch::* const Field : Fields)
	{
		for (const float Value : { -1.f, 1e9f })
		{
			FBatch Batch = JarredAtSnap(Rules);
			Batch.*Field = Value;
			EXPECT_TRUE(!Loads(Batch), "refused: " + SimTest::Num(Value));
		}
	}
	EXPECT_TRUE(Loads(JarredAtSnap(Rules)), "a sound jar loads");
}
