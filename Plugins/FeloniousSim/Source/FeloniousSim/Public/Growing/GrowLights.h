// Several pots under one or more lamps, in plain C++ with no Unreal headers, like
// PlantModel.h.
//
// PlantModel.h knows how much light a lamp gives the plant right under it
// (LightAtCanopy). This file decides what reaches a plant that stands to the side:
//
//   share = height² / (height² + side²)
//
// where height is the lamp above that plant's top, and side is how far the plant
// stands from under the lamp. It fits the light maps that makers of real lamps
// publish. Where the numbers come from: docs/proposals/lamps-and-gear.md.
//
// It works everything out fresh every time, so there is nothing to save.

#pragma once

#include "Growing/PlantModel.h"

#include <vector>

namespace PlantSim
{
	// Lower than this, a lamp counts as hanging this high when its light spreads to the
	// side: no maker publishes a map of a lamp hung closer.
	inline constexpr float LowestMappedLampCm = 30.f;

	// One lamp on its hook. The lamps of one space share one timer, so whether it's on isn't here.
	struct FHungLamp
	{
		FLamp Lamp;
		float SideCm = 0.f;            // where it hangs along the row of pots; 0 is the middle, left of it is below 0
		float HeightAboveSoilCm = 0.f;
		float SpreadPercent = 100.f;   // 100 is the rule above; 200 lights a plant twice as far to the side as well
	};

	// The share of a lamp's light that a plant to the side of it gets: 1 right under it,
	// and less the farther it stands. 0 when a number isn't real, or nothing can spread.
	float LightShare(float LampAbovePlantCm, float SideCm, float SpreadPercent = 100.f);

	// The light one plant gets from every lamp in its space. SideCm is where its pot stands
	// along the row and PlantTopCm how high its top is above the soil.
	//
	// The lamps add up, to full light (1) at most. Burn is the worst of the lamps, by the
	// straight line from lamp to plant, so a low lamp can burn the plant under it and spare
	// the one beside it. Right under one lamp of up to full light this is LightAtCanopy,
	// unchanged. Keep the lamps in the same order from hour to hour: with three or more,
	// another order can move the last digit.
	FLight LightAtPlace(const std::vector<FHungLamp>& Lamps, bool bLampsOn, float SideCm, float PlantTopCm);
}
