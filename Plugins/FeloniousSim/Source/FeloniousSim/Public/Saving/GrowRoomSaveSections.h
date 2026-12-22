// The grow room part of the save: section 12, one closet or tent and what lives in it
// (GrowRoom.h and GrowProblems.h), and what is wrong with a plant, which is saved
// inside that plant's own section 10 so the two can never drift apart.
//
// Both arrive in demo version 4. Before that nothing is wrong with any plant, so its
// section is written byte for byte as it always was, and no room is saved at all.
//
// A room holds:
//   - its air: how warm, how damp and how stirred, and the water the pots gave off;
//   - how much of each pest and mold is around, and the traps and helpful bugs still at
//     work, by DT_GrowProblems row name.
// A plant's troubles hold how bad each one is and whether the player has been told, by
// row name, the soil's pH and the leaf spray still on it.
//
// How fast mites breed and what a trap catches are tuning numbers: they come from the
// data tables when the game loads, never from the save.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Growing/GrowProblems.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t GrowRoomVersion = 1;

	// The closet in the one-room demo. A later stage with more rooms gives each its own key.
	inline constexpr const char* DemoGrowRoomSaveKey = "Closet";

	struct FGrowRoomSave
	{
		std::string RulesRow;     // DT_GrowRoomRules row this room plays by, normally "Demo"
		PlantSim::FGrowRoom Room; // the room's whole state
	};

	FSection WriteGrowRoom(const FGrowRoomSave& Closet);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was. A problem the game no
	// longer has is left out, and everything else loads.
	bool ReadGrowRoom(const FSection& Section, FGrowRoomSave& Out, std::string& OutProblem);

	// What is wrong with one plant, on its own. WritePlant and ReadPlant use these.
	void WriteTroublesModel(FFieldWriter& Out, const PlantSim::FPlantTroubles& Troubles);
	bool ReadTroublesModel(const FFieldReader& In, PlantSim::FPlantTroubles& Out, std::string& OutProblem);

	// Whether there is anything to save: false for a plant from before demo version 4.
	bool HasTroubles(const PlantSim::FPlantTroubles& Troubles);
}
