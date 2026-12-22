// The jar's cash bricks in the save: section 35, which part of the cash in the jar has a rubber
// band around it (Economy/CashBricks.h), keyed by the pile's save id. Demo version 3.
//
// The jar's cash itself is in the Money section, and its number counts the bricks too. So write
// both in the same action whenever cash leaves the jar or a brick is made or moved. A stash keeps
// its bricks in its own section (GearSaveSections.h).
//
// After loading, call CashSim::OpenToPay once with the cash in the jar: it does nothing to a
// good save, and opens the bricks that couldn't be there in one that was put together by hand.
//
// With no bricks the game leaves the section out, so the save of a version without them is the
// same as before. A missing section loads as no bricks: the same cash, loose.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Economy/CashBricks.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t BricksVersion = 1;

	FSection WriteBricks(const CashSim::FBricks& Bricks);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadBricks(const FSection& Section, CashSim::FBricks& Out, std::string& OutProblem);
}
