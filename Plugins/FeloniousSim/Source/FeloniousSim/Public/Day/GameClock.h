// The day's clock: how game time runs while you play. The server turns real seconds into game minutes
// with these, and UGameClockComponent moves the world on by them. Time is in game minutes counted from
// midnight at the start of day 1, as the save keeps it (SaveSim::FClockSave).
//
// Everything here is plain C++, so the tests run without Unreal. Nothing here is random.

#pragma once

#include <cstdint>

// Unreal defines this so the game module can call these; the plain C++ tests have no need of it.
#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace ClockSim
{
	inline constexpr std::int64_t MinutesPerHour = 60;
	inline constexpr std::int64_t MinutesPerDay = 24 * MinutesPerHour; // units, not balance numbers

	// Game minutes in one real second, for a game day this many real minutes long (DT_GameRules'
	// RealMinutesPerGameDay). 0 for a length that isn't a real number above 0.
	double MinutesPerRealSecond(double RealMinutesPerGameDay);

	// Takes the real seconds that passed and returns the whole game minutes they make. Part holds the
	// fraction of a minute left over, 0 to 1, and is kept between calls. Seconds that aren't a real
	// number above 0 pass no time.
	std::int64_t Run(double& Part, double RealSeconds, double RealMinutesPerGameDay);

	// How far to go in one step from Now towards To: never past the end of the hour, so whatever
	// runs by the hour is told of every one. To when it comes first, Now when To isn't ahead.
	std::int64_t NextStop(std::int64_t Now, std::int64_t To);

	// The first minute after Now at which the clock reads this hour and minute.
	std::int64_t NextAt(std::int64_t Now, int Hour, int Minute);

	// Where a twelve-hour face's hands point at this minute: degrees clockwise from 12.
	FELONIOUSSIM_API double HourHandDegrees(std::int64_t Minute);
	FELONIOUSSIM_API double MinuteHandDegrees(std::int64_t Minute);
}
