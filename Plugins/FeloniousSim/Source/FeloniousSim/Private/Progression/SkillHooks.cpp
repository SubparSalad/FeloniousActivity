// Joins the skills to growing, crafting and selling. See SkillHooks.h.

#include "Progression/SkillHooks.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <vector>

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

		PlantSim::FLight LightOn(const PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const FLampSetup& Lamp)
		{
			return PlantSim::LightAtCanopy(Lamp.Lamp, Lamp.bOn, Lamp.HeightAboveSoilCm - PlantSim::HeightCm(Plant, Strain, Rules));
		}

		// Watches Ahead, a copy of the plant, while RunHour grows it one hour at a time.
		template <typename FRunHour>
		FOutlook Watch(const FPerks& Perks, const PlantSim::FPlant& Ahead, const PlantSim::FRules& Rules, FRunHour RunHour)
		{
			FOutlook Outlook;
			const int ThirstHours = WholeHours(Perks.ThirstWarningHours);
			const int TroubleHours = WholeHours(Perks.TroubleWarningHours);
			const int Farthest = std::max(ThirstHours, TroubleHours);
			if (Farthest <= 0)
			{
				return Outlook;
			}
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
				RunHour();
			}
			return Outlook;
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

	bool IsInTrouble(const PlantSim::FPlant& Plant, const PlantSim::FRules& Rules, const PlantSim::FPlantTroubles& Troubles)
	{
		const bool bShows = std::any_of(std::begin(Troubles.bShows), std::end(Troubles.bShows), [](bool bOne) { return bOne; });
		return Plant.Stage != PlantSim::EStage::Dead
			&& (bShows || Plant.LastWaterScore < Rules.StressThreshold || Plant.LastFeedScore < Rules.StressThreshold || Plant.TipBurn > 0.f);
	}

	void PracticePlantHour(FSkills& Skills, const FData& Data, const PlantSim::FPlant& Before, const PlantSim::FPlant& After,
		std::uint32_t PlantEvents, const PlantSim::FRules& Rules, FMinute Minute, FPractices& Out,
		const PlantSim::FPlantTroubles& TroublesBefore, const PlantSim::FPlantTroubles& TroublesAfter)
	{
		if (After.Stage == PlantSim::EStage::Dead)
		{
			return;
		}
		if ((PlantEvents & PlantSim::Event::StageChanged) != 0)
		{
			PracticeEvent(Skills, Data, GameEvent::PlantStageChanged, Minute, Out);
		}
		if (IsInTrouble(Before, Rules, TroublesBefore) && !IsInTrouble(After, Rules, TroublesAfter))
		{
			PracticeEvent(Skills, Data, GameEvent::PlantRecovered, Minute, Out);
		}
	}

	FOutlook LookAhead(const FPerks& Perks, const PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain,
		const PlantSim::FRules& Rules, const FLampSetup& Lamp)
	{
		PlantSim::FPlant Ahead = Plant;
		return Watch(Perks, Ahead, Rules, [&]()
		{
			PlantSim::AdvanceGameHour(Ahead, Strain, Rules, LightOn(Ahead, Strain, Rules, Lamp));
		});
	}

	FOutlook LookAheadInRoom(const FPerks& Perks, const PlantSim::FGrowRoom& Room, const PlantSim::FRoomPot* Pots, int PotCount, int Which,
		const PlantSim::FRoomGear& Gear, const FLampSetup& Lamp, const PlantSim::FRules& Rules,
		const PlantSim::FRoomRules& RoomRules, const PlantSim::FProblemRules& Problems)
	{
		if (Pots == nullptr || Which < 0 || Which >= PotCount || Pots[Which].Plant == nullptr || Pots[Which].Strain == nullptr)
		{
			return FOutlook();
		}
		// Copies of everything that changes, so looking changes nothing.
		const size_t Count = static_cast<size_t>(PotCount);
		PlantSim::FGrowRoom RoomAhead = Room;
		std::vector<PlantSim::FRoomPot> PotsAhead(Pots, Pots + PotCount);
		std::vector<PlantSim::FPlant> PlantsAhead(Count);
		std::vector<PlantSim::FPlantTroubles> TroublesAhead(Count);
		for (size_t Index = 0; Index < Count; ++Index)
		{
			PlantSim::FRoomPot& Pot = PotsAhead[Index];
			if (Pot.Plant != nullptr)
			{
				PlantsAhead[Index] = *Pot.Plant;
				Pot.Plant = &PlantsAhead[Index];
			}
			if (Pot.Troubles != nullptr)
			{
				TroublesAhead[Index] = *Pot.Troubles;
				Pot.Troubles = &TroublesAhead[Index];
			}
		}
		PlantSim::FRoomPot& Seen = PotsAhead[static_cast<size_t>(Which)];
		return Watch(Perks, *Seen.Plant, Rules, [&]()
		{
			Seen.Light = LightOn(*Seen.Plant, *Seen.Strain, Rules, Lamp);
			PlantSim::AdvanceGrowRoom(RoomAhead, PotsAhead.data(), PotCount, Gear, Rules, RoomRules, Problems);
		});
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
