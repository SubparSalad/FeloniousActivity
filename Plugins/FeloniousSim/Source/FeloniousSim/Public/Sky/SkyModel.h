// What the sky is doing at a game minute: where the Sun and Moon stand, the weather and the
// rare sights. All of it follows from the minute and the run's seed, so it needs no saving and
// every player in a co-op game sees the same sky.
//
// The Sun, the Moon and the stars behave as they do on Earth, at 40 degrees north, from a
// 10 May start. The clock runs on summer time, so the Sun rises near 6 and sets near 20,
// DT_GameRules' SunriseHour and SunsetHour.
//
// Plain C++, so the tests run without Unreal.

#pragma once

#include <cstdint>

// Unreal defines this so the game module can call these; the plain C++ tests have no need of it.
#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace SkySim
{
	inline constexpr double Latitude = 40.0;
	inline constexpr int FirstDayOfYear = 130; // 10 May
	inline constexpr double MoonCycleDays = 29.530589;

	struct FPlace
	{
		double Altitude = 0.0; // degrees above the horizon
		double Azimuth = 0.0;  // degrees from north, toward the east
	};

	struct FAstronomy
	{
		FPlace Sun;
		FPlace Moon;
		double MoonLit = 0.0;       // 0 new, 1 full
		bool bMoonWaxing = false;
		double SiderealHours = 0.0; // the right ascension due south
	};

	struct FWeather
	{
		double Cloud = 0.0;  // 0 clear, 1 covered
		double Rain = 0.0;   // 0 dry, 1 pouring
		double Fog = 0.0;    // 0 none, 1 thick
		double Storm = 0.0;  // 0 none, 1 thunder overhead
		double Wind = 0.0;   // 0 still, 1 gale
	};

	struct FSights
	{
		bool bMeteor = false;       // one starts in this game minute
		bool bLightning = false;    // a flash in this game minute
		double Aurora = 0.0;        // 0 none, 1 bright; some nights only
		double Comet = 0.0;         // 0 none, 1 at its best; a few days at a time
		double Rainbow = 0.0;       // 0 none; needs rain and a low Sun
		double SatelliteAt = -1.0;  // 0 to 1 along its pass across the sky, or -1
	};

	FELONIOUSSIM_API FAstronomy Astronomy(double Minute);
	FELONIOUSSIM_API FWeather Weather(std::int64_t Minute, std::uint64_t Seed);
	FELONIOUSSIM_API FSights Sights(std::int64_t Minute, std::uint64_t Seed);

	// A number from 0 to 1 fixed by the seed, a purpose and an index: the same on every machine.
	FELONIOUSSIM_API double Roll(std::uint64_t Seed, std::uint32_t Purpose, std::int64_t Index);

	// Meteors in a game hour on this day: more on the nights of the year's real showers.
	FELONIOUSSIM_API double MeteorsPerHour(int DayOfYear);
}
