// The day in the save: section 3, the notes the day's summary is picked from, the phone that
// somebody still has to look at, and the closet's door, light and dial (Day/DayModel.h). One
// per save: everybody in the room shares the day, the phone, the closet and the summary.
//
// Without it, a game closed in the afternoon would forget the light bag or the rent it paid
// that day, and one closed after midnight would forget which day the player has been up
// since, and let them stay up a night longer.
//
// Write it in the same action as whatever changed it: the sale with the light bag, the
// watering, the closet door, the night. A save from before this section has none: give it DayWhenMissing, with
// the clock the save holds, and it opens as it always did. A plain FDaySave won't do, because
// that one woke on day 1, and a player on day 5 would pass out on the spot.
//
// The phone comes back as it was, buzzes still to come and all, so a game closed and opened
// plays the same as one left running. (The browser prototype's own save keeps only the light,
// which is why it asks DaySim::WokeUp for a fresh round of buzzes after a load.)
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Day/DayModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

// Set where Unreal's linker needs a function by name; the plain C++ tests have no need of it.
#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace SaveSim
{
	inline constexpr std::uint16_t DayVersion = 1;

	struct FDaySave
	{
		DaySim::FDay Day;
		DaySim::FPhone Phone;
		DaySim::FCloset Closet{};
	};

	FELONIOUSSIM_API FSection WriteDay(const FDaySave& Day);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	FELONIOUSSIM_API bool ReadDay(const FSection& Section, FDaySave& Out, std::string& OutProblem);

	// What a save without section 3 holds: awake since the day its clock says, nothing has
	// happened yet, a dark phone, and a shut closet with its lamp always on.
	FELONIOUSSIM_API FDaySave DayWhenMissing(DaySim::FMinute Now);

	// Whether the day the player woke on can be right for the clock: not after today, and not
	// so long ago that they would have passed out already. ReadDay can't know the clock, so
	// whoever loads a save asks this once both are read, and treats a no as a damaged save.
	FELONIOUSSIM_API bool DayFitsClock(const FDaySave& Day, DaySim::FMinute Now, const DaySim::FHours& Hours);
}
