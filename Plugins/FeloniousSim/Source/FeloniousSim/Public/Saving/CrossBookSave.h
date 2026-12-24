// The cross book in the save: section 13, everything Growing/CrossBook.h keeps about what
// the player has bred. One per save, left out while the book is empty (PlantSim::IsEmpty),
// and a save without it loads as an empty book.
//
// A cross's name isn't here: a cross is a product, so its name and strain row are in
// section 20 under the cross's key. What one pot's plant is (FPlantSave::Line) and whose
// bud a tray holds (FBatchSave::ProductKey) are in their own sections. The harvest, the
// envelope and the new plant change together, so the game writes them in one action.
//
// After loading, an envelope's mother has no strain numbers, as a loaded plant's genes have
// none. TakeSeed puts them back from the row it is given.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Growing/CrossBook.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t CrossBookVersion = 1;

	FSection WriteCrossBook(const PlantSim::FCrossBook& Book);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadCrossBook(const FSection& Section, PlantSim::FCrossBook& Out, std::string& OutProblem);
}
