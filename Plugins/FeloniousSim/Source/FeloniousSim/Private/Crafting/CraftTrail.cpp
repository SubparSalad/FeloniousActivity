// What a craft leaves behind. See CraftTrail.h.

#include "Crafting/CraftTrail.h"

#include <cmath>

namespace CraftSim
{
	namespace
	{
		// Written so that a NaN isn't one.
		bool IsAnAmount(float Amount)
		{
			return std::isfinite(Amount) && Amount > 0.f;
		}
	}

	void LeaveTrail(const FRecipe& Recipe, const FCraftResult& Result, FTrail& Out)
	{
		for (int Index = 0; Index < Result.StepCount && Index < MaxSteps; ++Index)
		{
			if (Result.Steps[Index].bHazard)
			{
				Out.push_back({ ETrail::HazardSetOff, 1.f, Recipe.Steps[Index].Hazard });
			}
		}
		if (IsAnAmount(Result.ByproductAmount))
		{
			Out.push_back({ ETrail::WasteLeft, Result.ByproductAmount, -1 });
		}
	}

	void PutInBin(int HeatIfBinned, float Amount, FTrail& Out)
	{
		if (IsAnAmount(Amount))
		{
			Out.push_back({ ETrail::WasteBinned, Amount, HeatIfBinned });
		}
	}

	float ApplyHeat(HeatSim::FHeat& Heat, const HeatSim::FData& HeatData, const FTrail& Trail)
	{
		float Added = 0.f;
		for (const FTrailEvent& Event : Trail)
		{
			if (Event.HeatEvent >= 0 && Event.HeatEvent < HeatSim::EventCount)
			{
				Added += HeatSim::RecordEvent(Heat, HeatData, static_cast<HeatSim::EHeatEvent>(Event.HeatEvent), Event.Amount);
			}
		}
		return Added;
	}
}
