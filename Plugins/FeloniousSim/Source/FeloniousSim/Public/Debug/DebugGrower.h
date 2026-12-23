// The careful grower behind the debug room's "fa.Grow", in plain C++ so the sim tests
// can check it against every strain without Unreal.

#pragma once

#include "Growing/PlantModel.h"

namespace PlantSim
{
	// Runs in-game hours until the plant has reached a stage (or is past it, or dead), watering,
	// feeding and lighting it well: a full lamp held at its best height, 18 hours a day, then 12
	// once a photoperiod plant is ready to flower. Returns the hours it ran. OutEvents, if given,
	// collects every signal the plant gave on the way.
	//
	// A plant that is already flowering, and has nights to break, is lit by its own nights rather
	// than by this function's clock: a night it is in the middle of is left dark until it is whole,
	// and otherwise the lamp is on until 12 hours after its last whole night, then off. So a plant
	// that was on a steady timer is handed over without a broken night, whatever hour its nights
	// fall on.
	inline int GrowToStage(FPlant& Plant, const FStrain& Strain, const FRules& Rules, int MaxHours, EStage Until,
		std::uint32_t* OutEvents = nullptr)
	{
		const bool bHasNights = BrokenNightGain(Strain, Rules) > 0.f;
		const FLamp Lamp{ 1.0f, 45.f, 30.f };
		int Hour = 0;
		for (; Hour < MaxHours && Plant.Stage < Until; ++Hour)
		{
			if (Plant.Water < 0.35f)
			{
				Water(Plant, Rules, 0.8f);
			}
			if (Plant.Stage != EStage::Seed && Plant.Feed < 0.35f)
			{
				Feed(Plant, 0.3f);
			}
			const bool bShortDays = Strain.FloweringType == EFloweringType::Photoperiod
				&& (Plant.Stage == EStage::Flowering
					|| (Plant.Stage == EStage::Vegetative && Plant.StageHours >= Strain.VegDays * HoursPerDay));
			const int Dark = DarkHoursNow(Plant);
			const bool bLampOn = bHasNights && Plant.Stage == EStage::Flowering
				? !(Dark > 0 && Dark < 12) && Plant.NightHours < 12
				: Hour % HoursPerDay < (bShortDays ? 12 : 18);
			const std::uint32_t Events = AdvanceGameHour(Plant, Strain, Rules, LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
			if (OutEvents != nullptr)
			{
				*OutEvents |= Events;
			}
		}
		return Hour;
	}

	// The same, until the plant is ripe.
	inline int GrowToRipe(FPlant& Plant, const FStrain& Strain, const FRules& Rules, int MaxHours)
	{
		return GrowToStage(Plant, Strain, Rules, MaxHours, EStage::Ripe);
	}
}
