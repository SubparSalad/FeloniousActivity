// Counts how much work the simulation does, instead of timing it. A clock gives a
// different answer every time, most of all on GitHub's shared machines. A count gives
// the same one every time.
//
// Tools/sim-speed.sh builds the models so that they call __sanitizer_cov_trace_pc
// (StepCounter.cpp) at every step: each straight run of code between two decisions.
// One step takes about as long as the next. Two things that take much longer than a
// step are counted on their own and weigh more: asking for memory, and moving a lot of it.
//
// What it can't see: time inside the C++ library's own maths (pow, exp) and waiting
// for memory that isn't close to the processor. Tools/sim-speed.sh --time shows real
// milliseconds for those.

#pragma once

#include <cstdint>

namespace SimSpeed
{
	// One step takes about 0.4 billionths of a second in the build the game uses, asking for
	// memory and giving it back about 20, and moving 32 bytes about as long as a step.
	inline constexpr std::uint64_t StepsPerAllocation = 50;
	inline constexpr std::uint64_t BytesPerStep = 32;

	struct FTally
	{
		std::uint64_t Steps = 0;
		std::uint64_t Allocations = 0;
		std::uint64_t BytesMoved = 0;

		std::uint64_t Work() const { return Steps + Allocations * StepsPerAllocation + BytesMoved / BytesPerStep; }
	};

	void StartCounting();

	// Everything since StartCounting. In the timed build nothing but Allocations counts.
	FTally StopCounting();
}
