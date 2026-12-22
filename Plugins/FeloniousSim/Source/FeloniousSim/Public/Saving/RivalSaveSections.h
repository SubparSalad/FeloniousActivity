// The first rival crew in the save: section 64, whose customers are whose on each block, what
// the crew thinks of you and is about to do, which regulars buy from them, and the deal
// (Rivals/RivalModel.h). One per save: everyone in the host's run shares it. The first release
// with a rival is stage 3 of the roadmap; until then the game leaves this section out, and a
// missing section loads as a crew that hasn't heard of you (RivalSim::NewRivals).
//
// It holds the whole model, with its random stream and the move whose sign has been shown, so a
// reload can't re-roll what the crew decided or make it go away. What a move costs, how long a
// deal lasts and how fast a grudge grows are tuning numbers: they come from the data tables
// when the game loads.
//
// Blocks are saved by their DT_Blocks row name and customers by their DT_Customers row name. A
// block or a regular the game no longer has is left out, and so is a move against one. A block
// the save doesn't know starts as it would in a new game.
//
// A regular who buys from the crew is in two sections: here, and as FRegular::bElsewhere in the
// regulars' own. Write both in one save action (Saving.md).
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Rivals/RivalModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t RivalsVersion = 1;

	// The row names behind the numbers in the model.
	struct FRivalNames
	{
		std::vector<std::string> Blocks;    // DT_Blocks, in the order of RivalSim::FData::Blocks
		std::vector<std::string> Customers; // DT_Customers, in the order of the selling model's customers
	};

	FSection WriteRivals(const RivalSim::FRivals& Rivals, const FRivalNames& Names);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was. After it loads, call
	// RivalSim::AfterLoading.
	bool ReadRivals(const FSection& Section, const FRivalNames& Names, RivalSim::FRivals& Out, std::string& OutProblem);
}
