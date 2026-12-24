// While you're away in the save: section 68, one crew's time away (Away/AwayModel.h). One per
// save: who is on and since when, the hours of this absence already run and the part hours
// still to count, how long the regulars have gone unserved, a vacation, the warrants waiting for somebody and the report of what
// happened, until it is read. Only the server writes it, and only where the away rules are on
// (Update 4). Everywhere else the game leaves it out, and a missing section loads as a crew
// that has never left.
//
// Its times are real seconds on the server's own clock (AwaySim::FSec), since the rules are
// about how long people are really gone. A warrant's ApprovedMinute is the one in-game time,
// as the case file has it. What the rules allow (the run window, the grace, what stays hidden)
// comes from DT_AwayRules when the game loads.
//
// The case files those warrants are in have sections of their own (CaseSaveSections.h). Save
// a raid, its case file, what it took and this in one action.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Away/AwayModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t AwayVersion = 1;

	FSection WriteAway(const AwaySim::FAway& Away);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadAway(const FSection& Section, AwaySim::FAway& Out, std::string& OutProblem);
}
