// The one-hour deputy test in the save: section 70, everything Deputy/DeputyModel.h keeps about
// the hour except its two case files. Those are case files like any other (section 60), each
// under a key of its own, so they can't be taken for the player's. A piece of legwork changes a
// file and the hour together, so the three are always written in one action (DeputyChanges).
// The hour comes after stage 2; until then the game leaves these out, and a save without them
// loads as an hour nobody has started.
//
// It holds the shift and what's left of it, what has been done with each lead, what 2C has
// noticed, where things are hidden, what a search has found so far and the random stream, so a
// reload can't re-roll a search. What a card is worth, what people say and how long a spot
// takes come from the data tables when the game loads.
//
// Leads and hiding places are saved by row name. A lead whose row is gone is forgotten, and an
// hour whose hiding place is gone has nothing hidden: the plants are still in the closet.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Deputy/DeputyModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t DeputyVersion = 1;

	// The save keys of the hour's two case files, by door.
	inline constexpr const char* DeputyFileSaveKeys[DeputySim::DoorCount] = { "Deputy2C", "Deputy1B" };

	// The row names of the hour's tables, each in the order of its list in DeputySim::FData.
	struct FDeputyNames
	{
		std::vector<std::string> Leads; // DT_DeputyLeads
		std::vector<std::string> Hides; // DT_DeputyHides
	};

	// The hour without its case files.
	FSection WriteDeputy(const DeputySim::FHour& Hour, const FDeputyNames& Names);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was. The files in Out are empty.
	bool ReadDeputy(const FSection& Section, const FDeputyNames& Names, DeputySim::FHour& Out, std::string& OutProblem);

	// The hour with both its files, as the changes of one action.
	std::vector<FChange> DeputyChanges(const DeputySim::FHour& Hour, const FDeputyNames& Names);

	// Everything DeputyChanges wrote. True with an hour nobody has started if the save has none.
	// False if a part is damaged or missing: an hour isn't played with half of what it needs.
	bool LoadDeputy(const FSections& Sections, const FDeputyNames& Names, DeputySim::FHour& Out, std::string& OutProblem);
}
