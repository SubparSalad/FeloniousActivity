// The crafting model, in plain C++. See CraftModel.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Crafting/CraftModel.h"

#include <cmath>
#include <limits>

namespace CraftSim
{
	namespace
	{
		float Clamp01(float Value)
		{
			// Written so that a NaN becomes 0.
			return Value > 0.f ? (Value < 1.f ? Value : 1.f) : 0.f;
		}

		// The value if it is above 0, otherwise 0. A NaN becomes 0 too.
		float Positive(float Value)
		{
			return Value > 0.f ? Value : 0.f;
		}

		float Smaller(float A, float B)
		{
			return A < B ? A : B;
		}

		// Taking grams out of a batch rounds. When somebody else takes exactly what is off the pan,
		// the batch can be left a few millionths of a gram short of the pan. Less than half a
		// milligram coming off the pan is that rounding, never buds, and no reason to refuse a seal.
		constexpr float RoundingHairGrams = 0.0005f;

		// A whole level from a table number, safe against NaN and nonsense.
		int WholeLevel(float Value)
		{
			if (!(Value >= 0.f))
			{
				return 0;
			}
			return Value > 100.f ? 100 : static_cast<int>(Value);
		}

		int SkillIndex(ESkill Skill)
		{
			return static_cast<int>(Skill);
		}

		int StepsIn(const FRecipe& Recipe)
		{
			return Recipe.StepCount < 0 ? 0 : (Recipe.StepCount > MaxSteps ? MaxSteps : Recipe.StepCount);
		}
	}

	bool WeighsToOrder(const FRecipe& Recipe)
	{
		for (int Index = 0; Index < StepsIn(Recipe); ++Index)
		{
			if (Recipe.Steps[Index].TargetSource == ETargetSource::Order)
			{
				return true;
			}
		}
		return false;
	}

	float InputNeeded(const FRecipe& Recipe, int Input, float OrderGrams)
	{
		if (Input == Recipe.WeighedInput && WeighsToOrder(Recipe))
		{
			return Positive(OrderGrams);
		}
		if (Input == 0)
		{
			return Positive(Recipe.Input1Amount);
		}
		if (Input == 1)
		{
			return Positive(Recipe.Input2Amount);
		}
		return 0.f;
	}

	ECraftCheck CheckCanCraft(const FRecipe& Recipe, const FCraftContext& Context)
	{
		if (Recipe.StepCount < 1 || Recipe.StepCount > MaxSteps)
		{
			return ECraftCheck::NoSteps;
		}
		if (!Context.bKnowsRecipe)
		{
			return ECraftCheck::NotLearned;
		}
		if (!Context.bAtStation)
		{
			return ECraftCheck::NotAtStation;
		}
		if (!Context.bHasTool)
		{
			return ECraftCheck::NoTool;
		}
		if (WeighsToOrder(Recipe) && !(Context.OrderGrams > 0.f))
		{
			return ECraftCheck::NoOrder;
		}
		for (int Input = 0; Input < MaxInputs; ++Input)
		{
			const float Needed = InputNeeded(Recipe, Input, Context.OrderGrams);
			if (Needed > 0.f && !(Context.InputsOnHand[Input] >= Needed))
			{
				return ECraftCheck::MissingInput;
			}
		}
		return ECraftCheck::Ok;
	}

	bool IsMeasured(EControl Control)
	{
		return Control == EControl::Weight;
	}

	float XpForLevel(const FRules& Rules, int Level)
	{
		if (Level <= 0)
		{
			return 0.f;
		}
		const float First = Positive(Rules.XpFirstLevel);
		const float Growth = Rules.XpGrowth > 1.f ? Rules.XpGrowth : 1.f;
		if (Growth == 1.f)
		{
			return First * static_cast<float>(Level);
		}
		// First + First * Growth + ... for Level terms.
		const double Total = static_cast<double>(First)
			* (std::pow(static_cast<double>(Growth), static_cast<double>(Level)) - 1.0)
			/ (static_cast<double>(Growth) - 1.0);
		return static_cast<float>(Total);
	}

	int SkillLevel(const FRules& Rules, float Xp)
	{
		const int Max = WholeLevel(Rules.MaxSkillLevel);
		int Level = 0;
		while (Level < Max && Xp >= XpForLevel(Rules, Level + 1))
		{
			++Level;
		}
		return Level;
	}

	int SkillLevelOf(const FCrafter& Crafter, const FRules& Rules, ESkill Skill)
	{
		const int Index = SkillIndex(Skill);
		if (Skill == ESkill::None || Index < 0 || Index >= SkillCount)
		{
			return 0;
		}
		return SkillLevel(Rules, Crafter.SkillXp[Index]);
	}

	FReveal RevealFor(const FRules& Rules, int Level)
	{
		FReveal Reveal;
		const float AsNumber = static_cast<float>(Level);
		Reveal.bShowsEdges = Rules.RevealEdgesLevel > 0.f && AsNumber >= Rules.RevealEdgesLevel;
		Reveal.bShowsPerfect = Rules.RevealPerfectLevel > 0.f && AsNumber >= Rules.RevealPerfectLevel;
		return Reveal;
	}

	float WindowMultiplier(const FRules& Rules, EControl Control, int Level, float Steadiness, float ToolShare)
	{
		if (IsMeasured(Control))
		{
			return 1.f;
		}
		const float Skill = 1.f + Positive(Rules.WindowBonusPerLevel) * static_cast<float>(Level > 0 ? Level : 0);
		return Positive(Rules.WindowScale) * Skill * Clamp01(Steadiness) * Clamp01(ToolShare);
	}

	float WorkMinutesAt(const FRecipe& Recipe, const FRules& Rules, int Level)
	{
		const float Speed = 1.f + Positive(Rules.SpeedBonusPerLevel) * static_cast<float>(Level > 0 ? Level : 0);
		return Positive(Recipe.WorkMinutes) / Speed;
	}

	float TargetFor(const FStep& Step, float OrderGrams)
	{
		return Step.TargetSource == ETargetSource::Order ? OrderGrams : Step.Target;
	}

	FStepResult ScoreStep(const FStep& Step, float Value, float Target, float Multiplier)
	{
		FStepResult Result;
		Result.Value = Value;
		Result.Target = Target;
		Result.Miss = Value - Target;

		const float Stretch = Positive(Multiplier);
		const float Perfect = Positive(Step.PerfectBand) * Stretch;
		const float Window = Positive(Step.Window) * Stretch;
		const float HazardAt = Positive(Step.HazardBeyond) * Stretch;

		if (!std::isfinite(Result.Miss))
		{
			// A broken reading scores nothing. Only a value off the top of the scale counts as overdoing it.
			Result.bHazard = Step.HazardBeyond > 0.f && Result.Miss > 0.f;
			return Result;
		}

		const float Distance = std::fabs(Result.Miss);
		Result.bPerfect = Distance <= Perfect;
		if (Result.bPerfect)
		{
			Result.Score = 1.f;
		}
		else if (Distance >= Window)
		{
			Result.Score = 0.f;
		}
		else
		{
			// Perfect < Distance < Window here, so the division is safe.
			Result.Score = Clamp01(1.f - (Distance - Perfect) / (Window - Perfect));
		}
		// Hazards come only from overdoing it: too long, too hard, too hot. Never from a perfect
		// step, even with hands so shaky that the whole window shrinks to the target itself.
		Result.bHazard = Step.HazardBeyond > 0.f && Result.Miss >= HazardAt && !Result.bPerfect;
		return Result;
	}

	FCraftResult Craft(const FRecipe& Recipe, const FRules& Rules, const FCrafter& Crafter,
		const float* Values, int ValueCount, float OrderGrams, float ToolShare)
	{
		FCraftResult Result;
		const int Level = SkillLevelOf(Crafter, Rules, Recipe.Skill);
		const int Count = StepsIn(Recipe);
		Result.StepCount = Count;

		float WeightSum = 0.f;
		float WeightedScore = 0.f;
		float PlainScore = 0.f;
		for (int Index = 0; Index < Count; ++Index)
		{
			const FStep& Step = Recipe.Steps[Index];
			const float Value = (Values != nullptr && Index < ValueCount) ? Values[Index] : 0.f;
			const float Stretch = WindowMultiplier(Rules, Step.Control, Level, Crafter.Steadiness, ToolShare);
			const FStepResult StepResult = ScoreStep(Step, Value, TargetFor(Step, OrderGrams), Stretch);
			Result.Steps[Index] = StepResult;
			if (StepResult.bHazard)
			{
				Result.bHazard = true;
				Result.bRuined = Result.bRuined || Step.bHazardRuinsOutput;
			}
			const float Weight = Positive(Step.QualityWeight);
			WeightSum += Weight;
			WeightedScore += Weight * StepResult.Score;
			PlainScore += StepResult.Score;
		}

		// Steps that only count as practice (weight 0) don't move the finish, unless every step is like that.
		const float Practice = Count > 0 ? PlainScore / static_cast<float>(Count) : 0.f;
		Result.ProcessScore = WeightSum > 0.f ? WeightedScore / WeightSum : Practice;

		const float Floor = Clamp01(Recipe.QualityFloor);
		Result.Finish = Result.bRuined ? 0.f : Clamp01(Floor + (1.f - Floor) * Result.ProcessScore);
		Result.OutputAmount = Result.bRuined ? 0.f : Positive(Recipe.OutputAmount);
		Result.ByproductAmount = Positive(Recipe.ByproductAmount);
		Result.WorkMinutes = WorkMinutesAt(Recipe, Rules, Level);
		Result.Grip = Clamp01(Crafter.Steadiness) * Clamp01(ToolShare);

		// Doing counts, doing it well counts more: half the practice for any finished attempt.
		if (Recipe.Skill != ESkill::None)
		{
			Result.XpGained = Positive(Recipe.Xp) * (0.5f + 0.5f * Practice) * Positive(Rules.SkillXpScale);
		}
		return Result;
	}

	int AddPractice(FCrafter& Crafter, const FRecipe& Recipe, const FRules& Rules, const FCraftResult& Result)
	{
		const int Index = SkillIndex(Recipe.Skill);
		if (Recipe.Skill == ESkill::None || Index < 0 || Index >= SkillCount)
		{
			return 0;
		}
		Crafter.SkillXp[Index] = Positive(Crafter.SkillXp[Index]) + Positive(Result.XpGained);
		return SkillLevel(Rules, Crafter.SkillXp[Index]);
	}

	// ---------------------------------------------------------------------------
	// Version one: the scale and the bags

	FRandom SeededRandom(std::uint32_t Seed)
	{
		FRandom Random;
		// Spread the seed's bits so neighbouring seeds don't start alike. xorshift needs a state that isn't 0.
		const std::uint32_t Mixed = (Seed ^ 0x5BD1E995u) * 2654435761u;
		Random.State = Mixed != 0u ? Mixed : 0x9E3779B9u;
		return Random;
	}

	float NextUnit(FRandom& Random)
	{
		std::uint32_t State = Random.State != 0u ? Random.State : 0x9E3779B9u;
		State ^= State << 13;
		State ^= State >> 17;
		State ^= State << 5;
		Random.State = State;
		// The top 24 bits, which a float holds exactly.
		return static_cast<float>(State >> 8) * (1.f / 16777216.f);
	}

	float ScaleReading(float TrueGrams, float StepGrams, float DriftGrams)
	{
		if (!(TrueGrams > 0.f))
		{
			return 0.f;
		}
		const float Shown = std::isfinite(DriftGrams) ? Positive(TrueGrams + DriftGrams) : TrueGrams;
		if (!(StepGrams > 0.f))
		{
			return Shown;
		}
		return std::round(Shown / StepGrams) * StepGrams;
	}

	float GrabSize(const FRules& Rules, EGrab Grab, FRandom& Random)
	{
		const float Average = Positive(Grab == EGrab::Handful ? Rules.HandfulGrams
			: Grab == EGrab::Pinch                            ? Rules.PinchGrams
															  : Rules.CrumbGrams);
		const float Variation = Clamp01(Rules.GrabVariation);
		return Positive(Average * (1.f + Variation * (2.f * NextUnit(Random) - 1.f)));
	}

	float SettlePan(FPan& Pan, const PlantSim::FBatch& Batch)
	{
		// A pan that isn't a real number holds nothing anybody weighed.
		const float On = std::isfinite(Pan.TrueGrams) ? Positive(Pan.TrueGrams) : 0.f;
		const float Have = Positive(PlantSim::WeightGrams(Batch));
		Pan.TrueGrams = Smaller(On, Have);
		return On - Pan.TrueGrams;
	}

	float GramsLeftOffPan(const PlantSim::FBatch& Batch, const FPan& Pan)
	{
		return Positive(PlantSim::WeightGrams(Batch) - Positive(Pan.TrueGrams));
	}

	float AddToPan(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, EGrab Grab, FRandom& Random)
	{
		SettlePan(Pan, Batch);
		const float Added = Smaller(GrabSize(Rules, Grab, Random), GramsLeftOffPan(Batch, Pan));
		if (!(Added > 0.f))
		{
			return 0.f;
		}
		Pan.TrueGrams = Positive(Pan.TrueGrams) + Added;
		return Added;
	}

	float TakeFromPan(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, EGrab Grab, FRandom& Random)
	{
		SettlePan(Pan, Batch);
		const float Taken = Smaller(GrabSize(Rules, Grab, Random), Positive(Pan.TrueGrams));
		if (!(Taken > 0.f))
		{
			return 0.f;
		}
		Pan.TrueGrams = Positive(Pan.TrueGrams - Taken);
		return Taken;
	}

	float ReadPan(FPan& Pan, const PlantSim::FBatch& Batch, float StepGrams, float DriftGrams)
	{
		SettlePan(Pan, Batch);
		return ScaleReading(Pan.TrueGrams, StepGrams, DriftGrams);
	}

	EBagVerdict VerdictFor(float TrueGrams, float TargetGrams, float ExactBand)
	{
		const float Miss = TrueGrams - TargetGrams;
		// A number in the computer can't hold 0.95 or 6.95 exactly, only the nearest step on
		// either side of it. On the step just below, the pocket scale still rounds up to a
		// clean 1.0 or 7.0, but the miss works out a hair wider than the band, and a bag that
		// read right was marked light. That hair, the rounding of the weight itself, counts as
		// inside the band. (Subtracted, not added to the band, so infinity is still never exact.)
		const float Heavier = std::fabs(TrueGrams) > std::fabs(TargetGrams) ? std::fabs(TrueGrams) : std::fabs(TargetGrams);
		const float Hair = 2.f * std::numeric_limits<float>::epsilon() * Heavier;
		if (std::fabs(Miss) - Hair <= Positive(ExactBand))
		{
			return EBagVerdict::Exact;
		}
		return Miss < 0.f ? EBagVerdict::Light : EBagVerdict::Heavy;
	}

	bool SealBag(FPan& Pan, PlantSim::FBatch& Batch, const PlantSim::FRules& PlantRules, const FStep& WeighStep,
		float TargetGrams, float ScaleStepGrams, float SmellReductionPercent, FBag& OutBag, float ScaleDriftGrams)
	{
		// The batch may have shrunk under the pan since the pan last settled: the other player's
		// hands in the jar, a burp, hours of drying. The pan settles first, whatever comes next, so
		// no buds stay on the scale that are nowhere. If that makes the scale show less than it did
		// a moment ago, nothing is sealed: the player sees the new reading and decides.
		const float ShownBefore = ScaleReading(Pan.TrueGrams, ScaleStepGrams, ScaleDriftGrams);
		const float CameOff = SettlePan(Pan, Batch);
		if (!(Pan.TrueGrams > 0.f))
		{
			return false;
		}
		if (CameOff > RoundingHairGrams && ScaleReading(Pan.TrueGrams, ScaleStepGrams, ScaleDriftGrams) < ShownBefore)
		{
			return false;
		}
		// The report card is read before the grams leave the batch: the bag carries the batch's quality.
		const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, PlantRules);
		if (!Quality.bReadyToSell)
		{
			return false; // still wet: buyers pay by the gram, and most of these grams are water
		}
		const float Taken = PlantSim::TakeGrams(Batch, Pan.TrueGrams);
		if (!(Taken > 0.f))
		{
			return false;
		}

		FBag Bag;
		Bag.TrueGrams = Taken;
		Bag.ShownGrams = ScaleReading(Taken, ScaleStepGrams, ScaleDriftGrams);
		Bag.TargetGrams = TargetGrams;
		Bag.Verdict = VerdictFor(Taken, TargetGrams, WeighStep.PerfectBand);
		Bag.SmellReductionPercent = Positive(SmellReductionPercent) < 100.f ? Positive(SmellReductionPercent) : 100.f;
		Bag.Quality = Quality;
		Bag.Quality.WeightGrams = Taken;

		OutBag = Bag;
		Pan.TrueGrams = 0.f;
		return true;
	}
}
