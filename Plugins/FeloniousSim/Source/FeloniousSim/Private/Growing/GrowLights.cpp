#include "Growing/GrowLights.h"

#include <algorithm>
#include <cmath>

namespace PlantSim
{
	float LightShare(float LampAbovePlantCm, float SideCm, float SpreadPercent)
	{
		if (!std::isfinite(LampAbovePlantCm) || !std::isfinite(SideCm) || !std::isfinite(SpreadPercent) || SpreadPercent <= 0.f)
		{
			return 0.f;
		}
		// A lamp that spreads twice as wide treats a plant as if it stood half as far away.
		const float Height = std::max(LampAbovePlantCm, LowestMappedLampCm);
		const float Side = SideCm / (SpreadPercent / 100.f);
		const float HeightSquared = Height * Height;
		const float Share = HeightSquared / (HeightSquared + Side * Side);
		return std::isfinite(Share) ? Share : 0.f; // numbers too big to square
	}

	FLight LightAtPlace(const std::vector<FHungLamp>& Lamps, bool bLampsOn, float SideCm, float PlantTopCm)
	{
		FLight Total;
		for (const FHungLamp& Hung : Lamps)
		{
			const float Above = Hung.HeightAboveSoilCm - PlantTopCm;
			const float Side = SideCm - Hung.SideCm;
			const float Share = LightShare(Above, Side, Hung.SpreadPercent);
			if (Share <= 0.f)
			{
				continue;
			}
			Total.Intensity += LightAtCanopy(Hung.Lamp, bLampsOn, Above).Intensity * Share;

			// A lamp below the plant's top counts as level with it, as it does under one lamp.
			const float Up = std::max(Above, 0.f);
			const float StraightLine = Side == 0.f ? Up : std::sqrt(Up * Up + Side * Side);
			Total.Burn = std::max(Total.Burn, LightAtCanopy(Hung.Lamp, bLampsOn, StraightLine).Burn);
		}
		Total.Intensity = std::min(Total.Intensity, 1.f);
		return Total;
	}
}
