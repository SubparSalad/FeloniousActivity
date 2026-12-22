// What a craft leaves behind for the rest of the game to notice, in plain C++ (C7): a
// hazard the whole floor hears, and waste that has to go somewhere. Demo version 2,
// "Someone is watching".
//
// The crafting model knows how a craft went, and nothing about the neighbors. This turns a
// finished craft into events, the way the crew sends its own, and hands them to the heat
// model. The cop side needs nothing extra: the case file reads what heat added
// (CaseSim::SyncHeat).
//
// How the game uses it, on the server:
//   1. LeaveTrail after Craft: HazardSetOff for every step that went too far, then WasteLeft
//      if there is something to throw away.
//   2. PutInBin when the player puts waste in the building's bin, that day or a week later:
//      WasteBinned. Waste that stays on the table, or goes anywhere else, sends nothing.
//   3. ApplyHeat with the events of both, once. It is the only place crafting touches heat.
//
// Which heat event is whose is data: Hazard in DT_RecipeSteps and HeatIfBinned in
// DT_CraftItems, both naming a row of DT_HeatEvents. So is when it starts: a heat event from
// a later demo version than the one being played adds nothing, so earlier versions play as
// they always did.

#pragma once

#include "Crafting/CraftModel.h"
#include "Heat/HeatModel.h"

#include <cstdint>
#include <vector>

namespace CraftSim
{
	enum class ETrail : std::uint8_t
	{
		HazardSetOff, // a step went too far: the board cracked, the noodles burnt
		WasteLeft,    // Amount of the recipe's Byproduct is lying there. Nobody has noticed anything yet.
		WasteBinned   // Amount of something went in the building's bin, where anyone can look
	};

	struct FTrailEvent
	{
		ETrail Type = ETrail::HazardSetOff;
		float Amount = 1.f; // how many: 1 for a hazard
		int HeatEvent = -1; // a HeatSim::EHeatEvent, or -1 for none
	};

	using FTrail = std::vector<FTrailEvent>;

	// A craft is over: adds what it leaves behind to Out, the hazards in step order and then
	// the waste. A ruined craft leaves its trail too.
	void LeaveTrail(const FRecipe& Recipe, const FCraftResult& Result, FTrail& Out);

	// Amount of one item went in the building's bin. HeatIfBinned is that column of its row in
	// DT_CraftItems, as a HeatSim::EHeatEvent, or -1 for None.
	void PutInBin(int HeatIfBinned, float Amount, FTrail& Out);

	// Hands a trail to the heat around the home it happened in. Returns the heat added.
	float ApplyHeat(HeatSim::FHeat& Heat, const HeatSim::FData& HeatData, const FTrail& Trail);
}
