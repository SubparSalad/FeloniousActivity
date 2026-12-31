// Automated tests for the day's clock (Day/GameClock.h).
// Run them with: bash Tools/test-sim.sh

#include "TestFramework.h"

#include "Day/GameClock.h"

#include <cmath>
#include <limits>

using namespace ClockSim;

SIM_TEST("the clock: a whole day of small frames takes the day's length")
{
	double Part = 0.0;
	std::int64_t Minutes = 0;
	// 15 real minutes at 60 frames a second.
	for (int Frame = 0; Frame < 15 * 60 * 60; ++Frame)
	{
		Minutes += Run(Part, 1.0 / 60.0, 15.0);
	}
	EXPECT_TRUE(Minutes >= MinutesPerDay - 1, "Minutes >= MinutesPerDay - 1");
	EXPECT_TRUE(Minutes <= MinutesPerDay, "Minutes <= MinutesPerDay");
}

SIM_TEST("the clock: the day's length sets the pace")
{
	EXPECT_TRUE(MinutesPerRealSecond(15.0) == 1.6, "MinutesPerRealSecond(15.0) == 1.6");
	EXPECT_TRUE(MinutesPerRealSecond(2.0) == 12.0, "MinutesPerRealSecond(2.0) == 12.0");
	double Part = 0.0;
	EXPECT_TRUE(Run(Part, 10.0, 2.0) == 120, "Run(Part, 10.0, 2.0) == 120"); // two in-game hours
}

SIM_TEST("the clock: nonsense passes no time")
{
	const double Nan = std::numeric_limits<double>::quiet_NaN();
	const double Endless = std::numeric_limits<double>::infinity();
	double Part = 0.5;
	EXPECT_TRUE(Run(Part, Nan, 15.0) == 0, "Run(Part, Nan, 15.0) == 0");
	EXPECT_TRUE(Run(Part, -5.0, 15.0) == 0, "Run(Part, -5.0, 15.0) == 0");
	EXPECT_TRUE(Run(Part, 1.0, 0.0) == 0, "Run(Part, 1.0, 0.0) == 0");
	EXPECT_TRUE(Run(Part, 1.0, -3.0) == 0, "Run(Part, 1.0, -3.0) == 0");
	EXPECT_TRUE(Run(Part, 1.0, Nan) == 0, "Run(Part, 1.0, Nan) == 0");
	EXPECT_TRUE(Run(Part, 1.0, Endless) == 0, "Run(Part, 1.0, Endless) == 0");
	EXPECT_TRUE(Part >= 0.0, "Part >= 0.0");
	EXPECT_TRUE(Part < 1.0, "Part < 1.0");
	Part = Nan;
	Run(Part, 1.0, 15.0);
	EXPECT_TRUE(std::isfinite(Part), "std::isfinite(Part)");
	// A machine that slept comes back an hour of play later at most.
	Part = 0.0;
	EXPECT_TRUE(Run(Part, 1.0e12, 15.0) == 5760, "Run(Part, 1.0e12, 15.0) == 5760");
}

SIM_TEST("the clock: steps stop at the end of every hour")
{
	EXPECT_TRUE(NextStop(260, 262) == 262, "NextStop(260, 262) == 262");  // 4:20 to 4:22
	EXPECT_TRUE(NextStop(260, 600) == 300, "NextStop(260, 600) == 300");  // stops at 5:00
	EXPECT_TRUE(NextStop(300, 600) == 360, "NextStop(300, 600) == 360");  // and then at 6:00
	EXPECT_TRUE(NextStop(299, 301) == 300, "NextStop(299, 301) == 300");
	EXPECT_TRUE(NextStop(500, 500) == 500, "NextStop(500, 500) == 500");
	EXPECT_TRUE(NextStop(500, 400) == 500, "NextStop(500, 400) == 500");  // the clock never goes back
}

SIM_TEST("the clock: the next time it reads a time of day")
{
	EXPECT_TRUE(NextAt(260, 20, 0) == 20 * 60, "NextAt(260, 20, 0) == 20 * 60");
	EXPECT_TRUE(NextAt(20 * 60, 20, 0) == 20 * 60 + MinutesPerDay, "NextAt(20 * 60, 20, 0) == 20 * 60 + MinutesPerDay");
	EXPECT_TRUE(NextAt(23 * 60, 4, 20) == MinutesPerDay + 260, "NextAt(23 * 60, 4, 20) == MinutesPerDay + 260");
	EXPECT_TRUE(NextAt(MinutesPerDay * 3 + 100, 0, 0) == MinutesPerDay * 4, "NextAt(MinutesPerDay * 3 + 100, 0, 0) == MinutesPerDay * 4");
}

SIM_TEST("the clock: where the hands point")
{
	EXPECT_TRUE(HourHandDegrees(260) == 130.0, "HourHandDegrees(260) == 130.0"); // 4:20
	EXPECT_TRUE(MinuteHandDegrees(260) == 120.0, "MinuteHandDegrees(260) == 120.0");
	EXPECT_TRUE(HourHandDegrees(16 * 60 + 20) == 130.0, "HourHandDegrees(16 * 60 + 20) == 130.0"); // the face has twelve hours
	EXPECT_TRUE(HourHandDegrees(MinutesPerDay) == 0.0, "HourHandDegrees(MinutesPerDay) == 0.0");
	EXPECT_TRUE(MinuteHandDegrees(MinutesPerDay + 45) == 270.0, "MinuteHandDegrees(MinutesPerDay + 45) == 270.0");
}
