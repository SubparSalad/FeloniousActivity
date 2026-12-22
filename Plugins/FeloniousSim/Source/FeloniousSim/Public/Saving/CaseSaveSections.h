// The case file in the save: section 60, the whole case against one player
// (Case/CaseModel.h), keyed by the player's save id. The first release with a case file is
// stage 2 of the roadmap; until then the game leaves this section out, and a missing section
// loads as a player police know nothing about (CaseSim::NewCase).
//
// It holds every piece of evidence with what it links to, how police got it, its chain of
// custody and what led to it; the warrant a judge signed; what police know is the player's;
// and the case's random stream, so a reload can't re-roll a judge or a detective. What each
// kind of evidence is worth, how fast it fades and where the lines are drawn are tuning
// numbers: they come from the data tables when the game loads.
//
// Kinds of evidence, sources, warrants and the like are saved by name. An item whose kind or
// feed the game no longer has is left out, and the items it led to stay on their own.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Case/CaseModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t CaseVersion = 1;

	FSection WriteCase(const CaseSim::FCase& Case);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadCase(const FSection& Section, CaseSim::FCase& Out, std::string& OutProblem);
}
