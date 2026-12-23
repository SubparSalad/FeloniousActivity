// The financial investigator's file in the save: section 67, everything
// Investigator/InvestigatorModel.h keeps about one suspect, keyed by the player's
// save id beside their case file (section 60). An answer to a letter changes the
// file, the case and the money together, and a finding changes the file and the
// case, so the game writes all of them in one action. The investigator arrives in stage 3; until then the game leaves this
// section out, and a save without one loads as a new file (InvestigatorSim::NewFile).
//
// It holds the paper trail day by day, how far the money model's records have
// been read, the letter that is out and what has been done about it. The numbers
// it works by come from DT_InvestigatorRules when the game loads.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Investigator/InvestigatorModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t InvestigatorVersion = 1;

	FSection WriteInvestigator(const InvestigatorSim::FFile& File);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadInvestigator(const FSection& Section, InvestigatorSim::FFile& Out, std::string& OutProblem);
}
