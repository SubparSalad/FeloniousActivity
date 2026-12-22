// The player's arrest in the save: section 63, everything Custody/CustodyModel.h keeps about
// one player. Keyed by the player's save id, like the case file (section 60), and always
// written with it in one action: a ruling changes both. The first release with an arrest is
// stage 2; until then the game leaves this section out, and a missing section loads as nobody
// arrested yet (CustodySim::NewCustody).
//
// It holds the record (convictions, a missed court day, the photo, the lawyer), the case in
// court with what was done about it, the rules the player lives under with their strikes, the
// sentence and the fine, and the random stream, so a reload can't re-roll a verdict or move a
// deputy's visit. Bail, odds, rules and sentences themselves are tuning numbers: they come
// from the data tables when the game loads. What was agreed stays agreed: the bail that was
// set, the day of court and a fine's parts are saved.
//
// Rows are saved by name. A row that is gone by then loads as none: the call is forgotten, the
// lawyer is the one everybody gets, and a sentence runs out on the day it was going to.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Custody/CustodyModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t CustodyVersion = 1;

	// The row names of the custody tables, each in the order of its list in CustodySim::FData.
	struct FCustodyNames
	{
		std::vector<std::string> Calls;   // DT_PhoneCalls
		std::vector<std::string> Routes;  // DT_ReleaseRoutes
		std::vector<std::string> Work;    // DT_DefenseWork
		std::vector<std::string> Lawyers; // DT_Lawyers
		std::vector<std::string> Ladder;  // DT_SentenceLadder
		std::vector<std::string> Events;  // DT_CustodyEvents
	};

	FSection WriteCustody(const CustodySim::FCustody& Custody, const FCustodyNames& Names);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadCustody(const FSection& Section, const FCustodyNames& Names, CustodySim::FCustody& Out, std::string& OutProblem);
}
