// Throwaway probe of the crafting model with inputs the repo's tests don't use.
#include "Crafting/CraftModel.h"
#include "Crafting/CraftModelColumns.h"
#include "Growing/PlantModel.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <vector>

using namespace CraftSim;

static int Failures = 0;
#define CHECK(Cond, ...) do { if (!(Cond)) { if (Failures < 60) { std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } ++Failures; } } while (0)

static void ScaleVersusVerdict()
{
	std::printf("== scale reading against the bag's verdict, every float near each bag size\n");
	const float Band = 0.05f;
	for (float Step : { 0.1f, 0.01f })
	{
		for (float Target : { 1.f, 3.5f, 7.f, 14.f, 28.f })
		{
			long ReadsRightNotExact = 0, ExactReadsWrong = 0, Total = 0;
			float ExampleA = 0.f, ExampleB = 0.f;
			for (float True = std::nextafter(Target - 0.2f, 0.f); True < Target + 0.2f; True = std::nextafter(True, 1e9f))
			{
				++Total;
				const float Reading = ScaleReading(True, Step);
				const bool bReadsRight = std::fabs(Reading - Target) < 0.5f * Step;
				const bool bExact = VerdictFor(True, Target, Band) == EBagVerdict::Exact;
				if (Step == 0.1f)
				{
					if (bReadsRight && !bExact) { ++ReadsRightNotExact; ExampleA = True; }
					if (!bReadsRight && bExact) { ++ExactReadsWrong; ExampleB = True; }
				}
				else
				{
					// A finer scale: a bag that reads the target must still be exact.
					if (bReadsRight && !bExact) { ++ReadsRightNotExact; ExampleA = True; }
				}
			}
			std::printf("  step %.2f target %5.1f: %ld floats, reads-right-but-not-exact %ld (e.g. %.9g), exact-but-reads-wrong %ld (e.g. %.9g shows %.9g)\n",
				static_cast<double>(Step), static_cast<double>(Target), Total, ReadsRightNotExact, static_cast<double>(ExampleA), ExactReadsWrong,
				static_cast<double>(ExampleB), static_cast<double>(ScaleReading(ExampleB, Step)));
		}
	}
}

static void ScoreStepProperties()
{
	std::printf("== ScoreStep properties over random valid steps\n");
	std::mt19937 Rng(12345);
	std::uniform_real_distribution<float> Unit(0.f, 1.f);
	long Runs = 0, PerfectHazard = 0, ScoreRange = 0, PerfectNotOne = 0, ShortHazard = 0, NotMonotone = 0, NotSymmetric = 0, WiderWorse = 0;
	const float Multipliers[] = { 0.f, 1e-45f, 1e-38f, 1e-20f, 1e-6f, 0.1f, 0.25f, 0.5f, 0.999f, 1.f, 1.08f, 1.8f, 5.f, 9.f, 1e20f, 3e38f };
	for (int Trial = 0; Trial < 200000; ++Trial)
	{
		FStep Step;
		Step.Control = EControl::Force;
		Step.Target = Unit(Rng) < 0.5f ? 1.f : 1000.f * Unit(Rng);
		Step.Window = 0.0001f + 999.f * Unit(Rng) * Unit(Rng) * Unit(Rng);
		Step.PerfectBand = Step.Window * Unit(Rng) * 0.999f;
		Step.HazardBeyond = Unit(Rng) < 0.3f ? 0.f : Step.PerfectBand + (Unit(Rng) < 0.3f ? std::nextafter(Step.PerfectBand, 2000.f) - Step.PerfectBand : 1000.f * Unit(Rng) * Unit(Rng));
		Step.QualityWeight = 1.f;
		int Problems = 0;
		ValidateStep(Step, [&Problems](const char*, const char*) { ++Problems; });
		if (Problems != 0)
		{
			continue;
		}
		const float Multiplier = Multipliers[Rng() % (sizeof Multipliers / sizeof Multipliers[0])];
		const float Stretch = Multiplier;
		// values: on target, at each edge, and random
		const float Edges[] = { 0.f, Step.PerfectBand * Stretch, Step.Window * Stretch, Step.HazardBeyond * Stretch,
			std::nextafter(Step.PerfectBand * Stretch, 1e30f), std::nextafter(Step.HazardBeyond * Stretch, -1.f), Step.Window * Stretch * Unit(Rng), 2.f * Step.Window * Stretch * Unit(Rng) };
		float LastScore = 2.f;
		float LastDistance = -1.f;
		// sorted distances for the monotone check
		std::vector<float> Distances(Edges, Edges + sizeof Edges / sizeof Edges[0]);
		std::sort(Distances.begin(), Distances.end());
		for (float Distance : Distances)
		{
			if (!std::isfinite(Distance))
			{
				continue;
			}
			for (int Sign : { 1, -1 })
			{
				const float Value = Step.Target + static_cast<float>(Sign) * Distance;
				const FStepResult R = ScoreStep(Step, Value, Step.Target, Multiplier);
				++Runs;
				if (!(R.Score >= 0.f && R.Score <= 1.f)) { ++ScoreRange; CHECK(false, "score out of range %g", static_cast<double>(R.Score)); }
				if (R.bPerfect && R.Score != 1.f) { ++PerfectNotOne; }
				if (R.bPerfect && R.bHazard)
				{
					if (PerfectHazard < 8)
					{
						std::printf("  perfect AND hazard: target %g band %g window %g hazard %g multiplier %g value %.9g miss %.9g\n",
							static_cast<double>(Step.Target), static_cast<double>(Step.PerfectBand), static_cast<double>(Step.Window), static_cast<double>(Step.HazardBeyond),
							static_cast<double>(Multiplier), static_cast<double>(Value), static_cast<double>(R.Miss));
					}
					++PerfectHazard;
				}
				if (R.bHazard && R.Miss < 0.f) { ++ShortHazard; }
				if (Sign == 1)
				{
					const FStepResult Other = ScoreStep(Step, Step.Target - (Value - Step.Target), Step.Target, Multiplier);
					if (std::fabs(Other.Score - R.Score) > 1e-3f && std::fabs((Value - Step.Target) + (Step.Target - (Step.Target - (Value - Step.Target))) ) >= 0.f)
					{
						// only count when the two misses are really equal in size
						if (std::fabs(Other.Miss) == std::fabs(R.Miss)) { ++NotSymmetric; }
					}
				}
				const FStepResult Wider = ScoreStep(Step, Value, Step.Target, Multiplier * 1.5f);
				if (std::isfinite(Multiplier * 1.5f) && Wider.Score + 1e-5f < R.Score) { ++WiderWorse; }
			}
			const FStepResult Over = ScoreStep(Step, Step.Target + Distance, Step.Target, Multiplier);
			const float RealDistance = std::fabs(Over.Miss);
			if (RealDistance >= LastDistance)
			{
				if (Over.Score > LastScore + 1e-5f) { ++NotMonotone; }
				LastScore = Over.Score;
				LastDistance = RealDistance;
			}
		}
	}
	std::printf("  %ld scored; perfect-and-hazard %ld, score out of range %ld, perfect-but-not-1 %ld, hazard-when-short %ld, not monotone %ld, not symmetric %ld, wider-scores-worse %ld\n",
		Runs, PerfectHazard, ScoreRange, PerfectNotOne, ShortHazard, NotMonotone, NotSymmetric, WiderWorse);
}

static void LevelCurve()
{
	std::printf("== XpForLevel and SkillLevel agree at every level for many curves\n");
	long Bad = 0, Tried = 0;
	for (float First : { 1.f, 3.f, 40.f, 100.f, 12345.f, 100000.f })
	{
		for (float Growth : { 1.f, 1.0001f, 1.1f, 1.5f, 1.6f, 2.f, 3.f, 5.f })
		{
			FRules Rules;
			Rules.XpFirstLevel = First;
			Rules.XpGrowth = Growth;
			Rules.MaxSkillLevel = 100.f;
			float Last = 0.f;
			for (int Level = 1; Level <= 100; ++Level)
			{
				const float Xp = XpForLevel(Rules, Level);
				if (!std::isfinite(Xp))
				{
					break;
				}
				++Tried;
				const bool bRises = Xp > Last;
				const bool bAt = SkillLevel(Rules, Xp) == Level;
				const bool bBelow = SkillLevel(Rules, std::nextafter(Xp, 0.f)) == Level - 1;
				if (!bRises || !bAt || !bBelow)
				{
					if (Bad < 10)
					{
						std::printf("  first %g growth %g level %d: xp %.9g last %.9g rises %d at %d (got %d) below %d (got %d)\n", static_cast<double>(First), static_cast<double>(Growth), Level,
							static_cast<double>(Xp), static_cast<double>(Last), bRises, bAt, SkillLevel(Rules, Xp), bBelow, SkillLevel(Rules, std::nextafter(Xp, 0.f)));
					}
					++Bad;
				}
				Last = Xp;
			}
		}
	}
	std::printf("  %ld levels tried, %ld disagree\n", Tried, Bad);
}

static void PanAndBags()
{
	std::printf("== pan and bags: grams are conserved, the pan never holds more than the batch\n");
	std::mt19937 Rng(99);
	std::uniform_real_distribution<float> Unit(0.f, 1.f);
	FRules Rules;
	Rules.HandfulGrams = 1.f; Rules.PinchGrams = 0.3f; Rules.CrumbGrams = 0.04f; Rules.GrabVariation = 0.5f;
	PlantSim::FRules PlantRules{};
	FStep Weigh; Weigh.Control = EControl::Weight; Weigh.TargetSource = ETargetSource::Order; Weigh.PerfectBand = 0.05f; Weigh.Window = 0.5f;
	long Sessions = 0, Over = 0, Lost = 0, NegativeBatch = 0, BadBag = 0, Dust = 0;
	double WorstLoss = 0.0;
	for (int Trial = 0; Trial < 20000; ++Trial)
	{
		PlantSim::FBatch Batch;
		Batch.DryGrams = 0.01f + 400.f * Unit(Rng) * Unit(Rng);
		Batch.Moisture = Unit(Rng) < 0.2f ? 0.f : 0.8f * Unit(Rng);
		const double Start = static_cast<double>(PlantSim::WeightGrams(Batch));
		double Sealed = 0.0;
		FRandom Hands = SeededRandom(static_cast<std::uint32_t>(Trial));
		FPan Pan;
		for (int Action = 0; Action < 400; ++Action)
		{
			const float Pick = Unit(Rng);
			if (Pick < 0.55f)
			{
				AddToPan(Pan, Batch, Rules, static_cast<EGrab>(Rng() % 3), Hands);
			}
			else if (Pick < 0.75f)
			{
				TakeFromPan(Pan, Rules, static_cast<EGrab>(Rng() % 3), Hands);
			}
			else if (Pick < 0.8f)
			{
				// the batch dries a little while the pan is loaded
				Batch.Moisture *= 0.97f;
			}
			else
			{
				FBag Bag;
				const float Before = PlantSim::WeightGrams(Batch);
				const float OnPan = Pan.TrueGrams;
				if (SealBag(Pan, Batch, PlantRules, Weigh, 3.5f, 0.1f, 20.f, Bag))
				{
					Sealed += static_cast<double>(Bag.TrueGrams);
					if (!(Bag.TrueGrams > 0.f) || !std::isfinite(Bag.ShownGrams) || Bag.TrueGrams > OnPan * 1.000001f + 1e-6f || Pan.TrueGrams != 0.f) { ++BadBag; }
					const double After = static_cast<double>(PlantSim::WeightGrams(Batch));
					const double Loss = std::fabs((static_cast<double>(Before) - After) - static_cast<double>(Bag.TrueGrams));
					if (Loss > WorstLoss) { WorstLoss = Loss; }
					if (Loss > 1e-3 * (1.0 + static_cast<double>(Before))) { ++Lost; }
				}
			}
			const float Have = PlantSim::WeightGrams(Batch);
			if (Pan.TrueGrams > Have * 1.00001f + 1e-5f && Pick < 0.75f) { ++Over; }
			if (!(Batch.DryGrams >= 0.f)) { ++NegativeBatch; }
			if (Batch.DryGrams > 0.f && Have < 1e-4f) { ++Dust; }
		}
		++Sessions;
		(void)Start; (void)Sealed;
	}
	std::printf("  %ld sessions; pan over batch %ld, grams lost at seal %ld (worst %.3g g), negative batch %ld, bad bag %ld, dust left in batch %ld\n",
		Sessions, Over, Lost, WorstLoss, NegativeBatch, BadBag, Dust);
}

static void BrokenScale()
{
	std::printf("== the scale with weights and steps that aren't real numbers\n");
	const float Inf = std::numeric_limits<float>::infinity();
	const float Nan = std::numeric_limits<float>::quiet_NaN();
	const float Weights[] = { 3.5f, Inf, -Inf, Nan, 1e30f, 3e38f, 1e-45f, 0.f, -1.f };
	const float Steps[] = { 0.1f, 0.01f, Inf, -Inf, Nan, 0.f, -0.1f, 1e-45f, 1e-30f, 1e30f, 3e38f };
	for (float Weight : Weights)
	{
		for (float Step : Steps)
		{
			const float Reading = ScaleReading(Weight, Step);
			if (!std::isfinite(Reading) || Reading < 0.f)
			{
				std::printf("  ScaleReading(%g, %g) = %g\n", static_cast<double>(Weight), static_cast<double>(Step), static_cast<double>(Reading));
			}
		}
	}
	// A bag sealed for a target that isn't a real number.
	PlantSim::FRules PlantRules{};
	FStep Weigh; Weigh.PerfectBand = 0.05f;
	for (float Target : { Nan, Inf, -Inf, -3.5f })
	{
		for (float Step : { 0.1f, Inf, 1e-45f })
		{
			PlantSim::FBatch Batch; Batch.DryGrams = 50.f; Batch.Moisture = 0.1f;
			FPan Pan; Pan.TrueGrams = 3.5f;
			FBag Bag;
			const bool bSealed = SealBag(Pan, Batch, PlantRules, Weigh, Target, Step, 20.f, Bag);
			std::printf("  SealBag(target %g, step %g): sealed %d true %g shown %g target %g verdict %d\n", static_cast<double>(Target), static_cast<double>(Step), bSealed,
				static_cast<double>(Bag.TrueGrams), static_cast<double>(Bag.ShownGrams), static_cast<double>(Bag.TargetGrams), static_cast<int>(Bag.Verdict));
		}
	}
}

static void SeedsNextToEachOther()
{
	std::printf("== grabs from neighbouring seeds\n");
	// correlation of the first output between seed s and s+1, and bucket fill of the first output
	const int N = 200000;
	double SumX = 0, SumY = 0, SumXY = 0, SumXX = 0, SumYY = 0;
	int Buckets[16] = {};
	int Same = 0;
	for (int Seed = 0; Seed < N; ++Seed)
	{
		FRandom A = SeededRandom(static_cast<std::uint32_t>(Seed));
		FRandom B = SeededRandom(static_cast<std::uint32_t>(Seed + 1));
		const double X = static_cast<double>(NextUnit(A));
		const double Y = static_cast<double>(NextUnit(B));
		SumX += X; SumY += Y; SumXY += X * Y; SumXX += X * X; SumYY += Y * Y;
		++Buckets[static_cast<int>(X * 16.0)];
		Same += X == Y ? 1 : 0;
	}
	const double Cov = SumXY / N - (SumX / N) * (SumY / N);
	const double Corr = Cov / std::sqrt((SumXX / N - (SumX / N) * (SumX / N)) * (SumYY / N - (SumY / N) * (SumY / N)));
	std::printf("  first output: mean %.4f, neighbour correlation %.4f, identical %d\n  buckets:", SumX / N, Corr, Same);
	for (int Count : Buckets) { std::printf(" %d", Count); }
	std::printf("\n");
	// seeds that differ only in a high bit
	for (std::uint32_t Bit : { 1u << 31, 1u << 30, 1u << 24, 1u << 16 })
	{
		FRandom A = SeededRandom(7u);
		FRandom B = SeededRandom(7u ^ Bit);
		std::printf("  seed 7 against 7 with bit %08x flipped:", Bit);
		for (int Index = 0; Index < 5; ++Index)
		{
			std::printf(" %.4f/%.4f", static_cast<double>(NextUnit(A)), static_cast<double>(NextUnit(B)));
		}
		std::printf("\n");
	}
}

static void CraftProperties()
{
	std::printf("== Craft properties over steadiness and skill\n");
	// The noodles and the floor stash, as in the tables.
	FRules Rules;
	Rules.WindowScale = 1.f; Rules.WindowBonusPerLevel = 0.08f; Rules.SpeedBonusPerLevel = 0.05f;
	Rules.SkillXpScale = 1.f; Rules.XpFirstLevel = 40.f; Rules.XpGrowth = 1.6f; Rules.MaxSkillLevel = 10.f;
	FRecipe Noodles;
	Noodles.StepCount = 1; Noodles.OutputAmount = 1.f; Noodles.WorkMinutes = 15.f;
	Noodles.Steps[0].Control = EControl::Time; Noodles.Steps[0].Target = 20.f; Noodles.Steps[0].PerfectBand = 3.f; Noodles.Steps[0].Window = 12.f;
	Noodles.Steps[0].HazardBeyond = 10.f; Noodles.Steps[0].bHazardRuinsOutput = true; Noodles.Steps[0].QualityWeight = 1.f;
	for (float Steadiness : { 1.f, 0.5f, 0.1f, 0.01f, 0.f, std::numeric_limits<float>::quiet_NaN(), -1.f })
	{
		FCrafter Crafter;
		Crafter.Steadiness = Steadiness;
		const float OnTime = 20.f;
		const FCraftResult Result = Craft(Noodles, Rules, Crafter, &OnTime, 1, 0.f);
		std::printf("  noodles off the heat at exactly 20 s with steadiness %g: perfect %d hazard %d ruined %d finish %g output %g\n", static_cast<double>(Steadiness),
			Result.Steps[0].bPerfect, Result.bHazard, Result.bRuined, static_cast<double>(Result.Finish), static_cast<double>(Result.OutputAmount));
	}
}

int main()
{
	ScaleVersusVerdict();
	ScoreStepProperties();
	LevelCurve();
	PanAndBags();
	BrokenScale();
	SeedsNextToEachOther();
	CraftProperties();
	std::printf("\n%d checks failed\n", Failures);
	return 0;
}
