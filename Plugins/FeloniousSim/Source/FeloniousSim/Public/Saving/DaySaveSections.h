// The day in the save: section 3, the notes the day's summary is picked from and the phone
// that somebody still has to look at (Day/DayModel.h). One per save: everybody in the room
// shares the day, the phone and the summary.
//
// Without it, a game closed in the afternoon would forget the light bag or the rent it paid
// that day, and one closed after midnight would forget which day the player has been up
// since, and let them stay up a night longer.
//
// Write it in the same action as whatever changed it: the sale with the light bag, the
// watering, the night. A missing section loads as a fresh first day with a dark phone, so a
// save from before this section opens as it always did.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Day/DayModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t DayVersion = 1;

	struct FDaySave
	{
		DaySim::FDay Day;
		DaySim::FPhone Phone;
	};

	FSection WriteDay(const FDaySave& Day);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadDay(const FSection& Section, FDaySave& Out, std::string& OutProblem);
}
