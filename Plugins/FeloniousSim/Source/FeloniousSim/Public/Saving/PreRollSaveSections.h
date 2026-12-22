// A pile of pre-rolls in the save: section 26, how many there are and how safe the worst buds in
// them were (Economy/PreRolls.h), keyed by the save id of what holds them. Demo version 4.
//
// Rolling takes buds out of a container and papers out of the supplies, and selling puts cash in
// the jar and changes the order. So write the pile in the same action as those sections: a crash
// can then never leave the buds and the pre-rolls both.
//
// With none, the game leaves the section out, so the save of a version without them is the same
// as before. A missing section loads as an empty pile.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/PreRolls.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t PreRollsVersion = 1;

	FSection WritePreRolls(const PreRollSim::FPile& Pile);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadPreRolls(const FSection& Section, PreRollSim::FPile& Out, std::string& OutProblem);
}
