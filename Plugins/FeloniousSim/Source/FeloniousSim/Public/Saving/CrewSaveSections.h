// The crew in the save: section 61, everyone who works for the player, or did until lately
// (Crew/CrewModel.h). One per save: in co-op it is the crew of the host's run. The first
// release with a crew is Update 2; until then the game leaves this section out, and a missing
// section loads as nobody hired yet (CrewSim::NewCrew).
//
// It holds each person whole, the server's secrets included: who they are, their shifts and
// wages, what they're owed, how loyal they are, what they know, who they've met, whether they
// talk to police, and their own random stream, so a reload can't re-roll anyone. What a role
// pays and how often things go wrong are tuning numbers: they come from the data tables when
// the game loads.
//
// People are saved by their DT_CrewHires row name. Someone whose row is gone is left out: the
// game no longer knows their name or their face.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Crew/CrewModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t CrewVersion = 1;

	// HireNames: the DT_CrewHires row names, in the order of CrewSim::FData::Hires.
	FSection WriteCrew(const CrewSim::FCrew& Crew, const std::vector<std::string>& HireNames);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadCrew(const FSection& Section, const std::vector<std::string>& HireNames, CrewSim::FCrew& Out, std::string& OutProblem);
}
