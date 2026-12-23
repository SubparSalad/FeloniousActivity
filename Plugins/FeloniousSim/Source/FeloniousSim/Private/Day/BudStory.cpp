// What a bud tells about its grow, and what each part of it costs. See BudStory.h.

#include "Day/BudStory.h"

#include "Day/DayModel.h"

#include <algorithm>
#include <cmath>

namespace DaySim
{
	namespace
	{
		constexpr int DaysLeftOnAtMost = 7; // a ripe plant is past its best well before that

		// The share of its strength a harvest keeps when it is cut this far along (FBatch::CutRipeness,
		// where 1 is the whole ripe window): 1 when it was cut on time. Asked of the plant model itself, by cutting a plant that has had nothing
		// but perfect care, so the two can't come to disagree.
		float StrengthWhenCut(float CutRipeness, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules)
		{
			PlantSim::FPlant Perfect;
			Perfect.Stage = PlantSim::EStage::Ripe;
			const float Window = Strain.FloweringDays > 0.f ? Strain.RipeWindowDays / Strain.FloweringDays : 0.f;
			Perfect.FlowerProgress = CutRipeness > 1.f ? CutRipeness + Window : CutRipeness;
			Perfect.BudGrams = 1.f;
			Perfect.FlowerStatHours = 1.f;
			Perfect.FlowerCareSum = 1.f;
			Perfect.FlowerLightSum = 1.f;
			PlantSim::FBatch Cut;
			if (!(Strain.PotencyPercent > 0.f) || !PlantSim::Harvest(Perfect, Strain, Rules, 1.f, Cut))
			{
				return 1.f;
			}
			return std::clamp(Cut.PotencyPercent / Strain.PotencyPercent, 0.f, 1.f);
		}

		// What to call a grow that fell short by this much strength. A trouble can take at most its
		// own stress times the penalty for stress. When it explains less than half of what is
		// missing, the rest was the light, which weakens a plant long before it stresses one.
		PlantSim::ETrouble TroubleBehind(const PlantSim::FBatch& Batch, float MissingPotency, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules)
		{
			const float Explained = Rules.PotencyStressPenalty * Batch.WorstTroubleStress * Strain.PotencyPercent;
			return MissingPotency > 2.f * Explained + 0.01f ? PlantSim::ETrouble::Dim : Batch.WorstTrouble;
		}

		EconomySim::FCents StreetPrice(float Score, EconomySim::FCents Usual, const EconomySim::FSetup& Setup, const PlantSim::FRules& Rules)
		{
			EconomySim::FBag Bag;
			Bag.Score = Score;
			Bag.Grade = PlantSim::GradeForScore(Score, Rules);
			return static_cast<EconomySim::FCents>(std::llround(static_cast<double>(Usual)
				* static_cast<double>(EconomySim::QualityPriceScale(Setup, Bag))));
		}

		EconomySim::FCents WholeDollars(EconomySim::FCents Cents)
		{
			return (Cents + 50) / 100 * 100;
		}
	}

	bool BestHarvest(const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, float TrimQuality,
		PlantSim::FBatch& OutBatch)
	{
		if (!CarefulHarvest(Strain, Rules, Lamp, TrimQuality, OutBatch))
		{
			return false;
		}
		PlantSim::FBatch Later;
		for (int Hours = 1; Hours <= PlantSim::HoursPerDay * DaysLeftOnAtMost && CarefulHarvest(Strain, Rules, Lamp, TrimQuality, Later, Hours); ++Hours)
		{
			if (StrengthWhenCut(Later.CutRipeness, Strain, Rules) < 1.f || PlantSim::WeightGrams(Later) <= PlantSim::WeightGrams(OutBatch))
			{
				break;
			}
			OutBatch = Later;
		}
		return true;
	}

	FBudStory TellBud(const PlantSim::FBatch& Batch, const PlantSim::FBatch& Best, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules)
	{
		FBudStory Story;
		const float Kept = Batch.CutRipeness >= 0.f ? StrengthWhenCut(Batch.CutRipeness, Strain, Rules) : 1.f;
		Story.Cut = Batch.CutRipeness < 0.f ? ECutTime::Unknown
			: Kept >= 1.f ? ECutTime::Right
			: Batch.CutRipeness < 1.f ? ECutTime::Early : ECutTime::Late;
		Story.TrimQuality = std::clamp(Batch.TrimQuality, 0.f, 1.f);
		Story.CareShare = Best.Care > 0.f ? std::clamp(Batch.Care / Best.Care, 0.f, 1.f) : 1.f;

		// Start from the best, then let each thing that happened happen, one at a time.
		const auto ScoreOf = [&Rules](const PlantSim::FBatch& Bud) { return PlantSim::GradeBatch(Bud, Rules).Overall; };
		PlantSim::FBatch Bud = Batch;
		Bud.Care = std::max(Best.Care, Batch.Care);
		Bud.PotencyPercent = std::max(Best.PotencyPercent, Batch.PotencyPercent);
		Bud.TrimQuality = std::max(Best.TrimQuality, Batch.TrimQuality);
		Story.BestScore = ScoreOf(Bud);

		Bud.Care = Batch.Care;
		// The strength it had before the hour took its part.
		const float BestPotency = Bud.PotencyPercent;
		Bud.PotencyPercent = std::clamp(Kept > 0.f ? Batch.PotencyPercent / Kept : BestPotency, Batch.PotencyPercent, BestPotency);
		Story.Trouble = TroubleBehind(Batch, BestPotency - Bud.PotencyPercent, Strain, Rules);
		Story.ScoreAfter[static_cast<int>(EBudCause::Grow)] = ScoreOf(Bud);

		Bud.PotencyPercent = Batch.PotencyPercent;
		Story.ScoreAfter[static_cast<int>(EBudCause::Cut)] = ScoreOf(Bud);

		Story.ScoreAfter[static_cast<int>(EBudCause::Trim)] = ScoreOf(Batch);
		return Story;
	}

	FBudPrice PriceBud(const FBudStory& Story, const EconomySim::FSetup& Setup, const PlantSim::FRules& Rules, int Package)
	{
		FBudPrice Price;
		if (Package < 0 || Package >= static_cast<int>(Setup.PackageSizes.size()))
		{
			return Price;
		}
		const EconomySim::FPackageSize& Size = Setup.PackageSizes[static_cast<std::size_t>(Package)];
		Price.Usual = Size.StreetPrice;
		Price.Best = WholeDollars(StreetPrice(Story.BestScore, Size.StreetPrice, Setup, Rules));
		EconomySim::FCents Before = Price.Best;
		for (int Index = 0; Index < BudCauseCount; ++Index)
		{
			const EconomySim::FCents After = WholeDollars(StreetPrice(Story.ScoreAfter[Index], Size.StreetPrice, Setup, Rules));
			Price.Lost[Index] = Before - After;
			Before = After;
		}
		Price.Worth = Before;
		if (Size.Grams > 0.f)
		{
			Price.WorthPerGram = static_cast<EconomySim::FCents>(std::llround(
				static_cast<double>(StreetPrice(Story.Score(), Size.StreetPrice, Setup, Rules)) / static_cast<double>(Size.Grams)));
		}
		return Price;
	}
}
