// The careful grower behind the debug room's "fa.Grow", in plain C++ so the sim tests
// can check it against every strain without Unreal.

#pragma once

#include "Growing/PlantModel.h"

namespace PlantSim
{
	// Runs in-game hours until the plant has reached a stage (or is past it, or dead), watering,
	// feeding and lighting it well: a full lamp held at its best height, 18 hours a day, then 12
	// once a photoperiod plant is ready to flower. Returns the hours it ran.
	inline int GrowToStage(FPlant& Plant, const FStrain& Strain, const FRules& Rules, int MaxHours, EStage Until)
	{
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
			const bool bLampOn = Hour % HoursPerDay < (bShortDays ? 12 : 18);
			AdvanceGameHour(Plant, Strain, Rules, LightAtCanopy(Lamp, bLampOn, Lamp.BestDistanceCm));
		}
		return Hour;
	}

	// The same, until the plant is ripe.
	inline int GrowToRipe(FPlant& Plant, const FStrain& Strain, const FRules& Rules, int MaxHours)
	{
		return GrowToStage(Plant, Strain, Rules, MaxHours, EStage::Ripe);
	}
}
