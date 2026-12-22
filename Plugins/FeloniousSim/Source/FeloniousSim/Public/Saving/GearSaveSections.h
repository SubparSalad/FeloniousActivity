// The gear and the hiding spot in the save.
//
//   - Gear, section 24: every piece of gear that can wear out or that the player built, in
//     one home, keyed by the home's save id. How worn each piece is, its luck, whether a
//     stuck timer left the lamp on and how well it was built (Gear/GearModel.h), and the
//     random stream a new piece's luck is rolled from, so a reload can't roll a better fan.
//     Demo versions 3 (gear the player builds) and 5 (gear that wears out).
//   - Stash, section 25: one hiding spot the player built and what is in it
//     (Storage/StashModel.h), keyed by the spot's save id. Demo version 2.
//
// How long gear lasts, what a repair brings back, and how much a stash holds and hides are
// tuning numbers: they come from the data tables when the game loads, never from the save.
//
// A build that doesn't have these yet leaves the sections out, so its save is the same as
// before. A missing section loads as no gear to keep track of, and no stash built.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Crafting/CraftModel.h"
#include "Gear/GearModel.h"
#include "Saving/SaveStore.h"
#include "Storage/StashModel.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t GearVersion = 1;
	inline constexpr std::uint16_t StashVersion = 1;

	// The floorboard stash, the first hiding spot. A later one gets a key of its own.
	inline constexpr const char* FloorStashSaveKey = "FloorStash";

	// ---- Gear: section 24, one per home ----

	struct FGearPieceSave
	{
		std::string SaveId;       // which piece this is in the home, such as "Fan1"
		std::string EquipmentRow; // DT_Equipment row
		GearSim::FGear Gear;      // the gear model's whole state
	};

	struct FHomeGearSave
	{
		std::vector<FGearPieceSave> Pieces;
		CraftSim::FRandom Random; // where the next new piece gets its luck
	};

	FSection WriteHomeGear(const FHomeGearSave& Home);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadHomeGear(const FSection& Section, FHomeGearSave& Out, std::string& OutProblem);

	// ---- Stash: section 25, one per hiding spot ----

	// What the game keeps next to a bag in the stash. The model knows bags only by their id.
	struct FStashLabelSave
	{
		std::string ProductKey;   // the product's save id, such as FirstProductSaveKey
		std::string PackagingRow; // DT_Equipment row of what sealed it, such as Baggies_100
	};

	struct FStashSave
	{
		StashSim::FStash Stash;                // the stash model's whole state
		std::map<int, FStashLabelSave> Labels; // by the bag's id in the stash
	};

	// A label with no bag in the stash is left out.
	FSection WriteStash(const FStashSave& Spot);
	bool ReadStash(const FSection& Section, FStashSave& Out, std::string& OutProblem);
}
