// Joins the skills to growing, crafting and selling. See SkillHooks.h.

#include "Progression/SkillHooks.h"

#include <algorithm>
#include <cmath>

namespace SkillSim
{
	namespace
	{
		// A year: a limit on how far a look ahead runs, not a balance number.
		constexpr float MostHoursAhead = 24.f * 365.f;

		int WholeHours(float Hours)
		{
			return std::isfinite(Hours) && Hours > 0.f ? static_cast<int>(std::min(Hours, MostHoursAhead)) : 0;
		}

		std::uint32_t GrowOneHour(PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const FLampSetup& Lamp)
		{
			const float Distance = Lamp.HeightAboveSoilCm - PlantSim::HeightCm(Plant, Strain, Rules);
			return PlantSim::AdvanceGameHour(Plant, Strain, Rules, PlantSim::LightAtCanopy(Lamp.Lamp, Lamp.bOn, Distance));
		}

		// The crafting model names three of the skills.
		struct FCraftSkill
		{
			CraftSim::ESkill Craft;
			ESkill Skill;
		};
		constexpr FCraftSkill CraftSkills[] = {
			{ CraftSim::ESkill::PostHarvest, ESkill::PostHarvest },
			{ CraftSim::ESkill::Engineering, ESkill::Engineering },
			{ CraftSim::ESkill::Chemistry, ESkill::Chemistry },
		};
	}

	// ---- Growing

	bool IsInTrouble(const PlantSim::FPlant& Plant, const PlantSim::FRules& Rules)
	{
		return Plant.Stage != PlantSim::EStage::Dead
			&& (Plant.LastWaterScore < Rules.StressThreshold || Plant.LastFeedScore < Rules.StressThreshold || Plant.TipBurn > 0.f);
	}

	void PracticePlantHour(FSkills& Skills, const FData& Data, const PlantSim::FPlant& Before, const PlantSim::FPlant& After,
		std::uint32_t PlantEvents, const PlantSim::FRules& Rules, FMinute Minute, FPractices& Out)
	{
		if (After.Stage == PlantSim::EStage::Dead)
		{
			return;
		}
		if ((PlantEvents & PlantSim::Event::StageChanged) != 0)
		{
			PracticeEvent(Skills, Data, GameEvent::PlantStageChanged, Minute, Out);
		}
		if (IsInTrouble(Before, Rules) && !IsInTrouble(After, Rules))
		{
			PracticeEvent(Skills, Data, GameEvent::PlantRecovered, Minute, Out);
		}
	}

	FOutlook LookAhead(const FPerks& Perks, const PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain,
		const PlantSim::FRules& Rules, const FLampSetup& Lamp)
	{
		FOutlook Outlook;
		const int ThirstHours = WholeHours(Perks.ThirstWarningHours);
		const int TroubleHours = WholeHours(Perks.TroubleWarningHours);
		const int Farthest = std::max(ThirstHours, TroubleHours);
		if (Farthest <= 0)
		{
			return Outlook;
		}
		PlantSim::FPlant Ahead = Plant;
		for (int Hour = 0; Hour <= Farthest && Ahead.Stage != PlantSim::EStage::Dead; ++Hour)
		{
			if (Outlook.HoursToThirst < 0 && Hour <= ThirstHours && ThirstHours > 0 && Ahead.Water < Rules.WaterComfortMin)
			{
				Outlook.HoursToThirst = Hour;
			}
			if (Outlook.HoursToBurn < 0 && Hour <= TroubleHours && TroubleHours > 0 && Ahead.TipBurn > 0.f)
			{
				Outlook.HoursToBurn = Hour;
			}
			if (Outlook.HoursToRot < 0 && Hour <= TroubleHours && TroubleHours > 0 && Ahead.RootWetness > Rules.WaterComfortMax)
			{
				Outlook.HoursToRot = Hour;
			}
			GrowOneHour(Ahead, Strain, Rules, Lamp);
		}
		return Outlook;
	}

	int HoursToMold(const FPerks& Perks, const PlantSim::FBatch& Batch, const PlantSim::FRules& Rules, float DryingSpeed)
	{
		PlantSim::FBatch Ahead = Batch;
		const int Farthest = WholeHours(Perks.TroubleWarningHours);
		for (int Hour = 1; Hour <= Farthest; ++Hour)
		{
			const float Before = Ahead.MoldDays;
			PlantSim::AdvanceBatchGameHour(Ahead, Rules, DryingSpeed);
			if (Ahead.MoldDays > Before)
			{
				return Hour == 1 && Batch.MoldDays > 0.f ? 0 : Hour;
			}
		}
		return -1;
	}

	FHarvestGuess GuessHarvest(const FPerks& Perks, const PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain,
		const PlantSim::FRules& Rules, std::uint32_t PlantId)
	{
		FHarvestGuess Guess;
		PlantSim::FBatch Cut;
		if (!(Perks.HarvestGuessError < 1.f) || !PlantSim::Harvest(Plant, Strain, Rules, 1.f, Cut))
		{
			return Guess;
		}
		Cut.Moisture = Rules.DryMoisture;
		CraftSim::FRandom Random = CraftSim::SeededRandom(PlantId);
		const float Miss = 2.f * CraftSim::NextUnit(Random) - 1.f; // -1 to 1, always the same for this plant
		Guess.bKnows = true;
		Guess.Grams = PlantSim::WeightGrams(Cut) * (1.f + std::max(Perks.HarvestGuessError, 0.f) * Miss);
		return Guess;
	}

	// ---- Crafting

	CraftSim::FCrafter CrafterFor(const FSkills& Skills, const FData& Data, float Steadiness)
	{
		CraftSim::FCrafter Crafter;
		Crafter.Steadiness = Steadiness;
		for (const FCraftSkill& Pair : CraftSkills)
		{
			const int Index = static_cast<int>(Pair.Skill);
			if (IsOn(Data) && Data.bSkillActive[Index])
			{
				Crafter.SkillXp[static_cast<int>(Pair.Craft)] = Skills.Skills[Index].Xp;
			}
		}
		return Crafter;
	}

	void PracticeCraft(FSkills& Skills, const FData& Data, const char* RecipeRow, const CraftSim::FCraftResult& Result,
		FMinute Minute, FPractices& Out)
	{
		PracticeRecipe(Skills, Data, RecipeRow, Result.XpGained, Minute, Out);
	}

	// ---- Selling

	EconomySim::FCharm CharmFor(const FSkills& Skills, const FData& Data)
	{
		const FPerks Perks = PerksOf(Skills, Data);
		return { Perks.BetterPriceShare, Perks.ReferralBonus };
	}

	void PracticeSelling(FSkills& Skills, const FData& Data, const EconomySim::FEvents& Events, FPractices& Out)
	{
		for (const EconomySim::FEvent& Event : Events)
		{
			if (Event.Type == EconomySim::EEventType::Referred)
			{
				PracticeEvent(Skills, Data, GameEvent::CustomerReferred, Event.Minute, Out);
			}
			if (Event.Type != EconomySim::EEventType::SaleCompleted)
			{
				continue;
			}
			PracticeEvent(Skills, Data, GameEvent::SaleCompleted, Event.Minute, Out);
			if (Event.Line == EconomySim::ELine::MetInMiddle || Event.Line == EconomySim::ELine::HeldPays)
			{
				PracticeEvent(Skills, Data, GameEvent::SaleHaggled, Event.Minute, Out);
			}
		}
	}
}
