// The lamps in the save: section 15, one per save (docs/proposals/save-plan.md).
//
// A home with one lamp needs no such section: the lamp's height goes with the pot under it
// (section 10). It is written once there is a second lamp.
//
//   1  Lamp, once for each:
//        1  GearRow    the lamp's DT_Equipment row
//        2  SpotRow    the DT_GrowSpots row it hangs at
//        3  HeightCm   above the soil
//        4  bOn
//   2  kept for the hours of each space, which the closet keeps with the day (section 3)
//
// The numbers are written into save files: never change or reuse one.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t LampsVersion = 1;

	struct FLampSave
	{
		std::string GearRow;
		std::string SpotRow;
		float HeightCm = 0.f;
		bool bOn = true;
	};

	struct FLampsSave
	{
		std::vector<FLampSave> Lamps; // from left to right
	};

	FSection WriteLamps(const FLampsSave& Lamps);

	// False for a section of a newer game, or a damaged one: a lamp without a name or at no
	// height. Out is left alone then.
	bool ReadLamps(const FSection& Section, FLampsSave& Out, std::string& OutProblem);
}
