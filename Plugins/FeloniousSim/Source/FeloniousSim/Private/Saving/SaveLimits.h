// The biggest numbers a save may hold. Every section's Read function checks against these.
//
// Zero or more is not enough: a time, an amount of cash or a count at the very top of
// its range loads fine and then overflows on the next sale or hour, and a plant with
// a near-endless amount of water turns into "not a number" as it grows. The game would
// then write a save it refuses to load.
//
// Refusing a good save is much worse than letting an odd one in, so every limit is far
// past anything a run can reach, and still far enough below the top of its range that
// play can go on from it for years. They are not balance numbers: never tune them, and
// never lower them.

#pragma once

#include "Saving/SaveSections.h"

#include <cmath>
#include <cstdint>

namespace SaveSim::Limits
{
	inline constexpr std::int64_t HighestDay = 2'000'000; // over 5,000 in-game years
	inline constexpr std::int64_t HighestMinute = HighestDay * MinutesPerDay;
	inline constexpr std::int64_t HighestCents = 100'000'000'000'000'000; // a million billion dollars
	inline constexpr std::int32_t HighestCount = 2'000'000'000;           // bags, visits, order numbers, practice
	inline constexpr double HighestNumber = 1e12;                         // grams, hours, scores, heat
	inline constexpr float HighestShare = 1000.f;                         // a share of 1 that other numbers are multiplied by

	inline bool IsDay(std::int64_t Value) { return Value >= 0 && Value <= HighestDay; }
	inline bool IsMinute(std::int64_t Value) { return Value >= 0 && Value <= HighestMinute; }
	inline bool IsCents(std::int64_t Value) { return Value >= 0 && Value <= HighestCents; }
	inline bool IsCount(std::int32_t Value) { return Value >= 0 && Value <= HighestCount; }

	// A real number of a sensible size, below zero or above it.
	inline bool IsNumber(double Value) { return std::isfinite(Value) && std::fabs(Value) <= HighestNumber; }

	// The same, and not below zero.
	inline bool IsAmount(double Value) { return IsNumber(Value) && Value >= 0.0; }

	// Cents kept as a number with a fraction, such as a price per gram: as many as cash may be.
	inline bool IsCentsNumber(double Value) { return std::isfinite(Value) && Value >= 0.0 && Value <= static_cast<double>(HighestCents); }
}
