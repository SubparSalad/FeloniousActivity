// The day's clock. See GameClock.h.

#include "Day/GameClock.h"

#include <algorithm>
#include <cmath>

namespace ClockSim
{
	namespace
	{
		// More real time than this in one step isn't play: a machine that slept, or a stopped
		// debugger. It also keeps the minutes far inside what an integer holds.
		constexpr double MostSecondsAtOnce = 3600.0;
		constexpr double MostMinutesPerSecond = 1.0e6;

		std::int64_t IntoDay(std::int64_t Minute)
		{
			const std::int64_t Left = Minute % MinutesPerDay;
			return Left < 0 ? Left + MinutesPerDay : Left;
		}
	}

	double MinutesPerRealSecond(double RealMinutesPerGameDay)
	{
		if (!std::isfinite(RealMinutesPerGameDay) || !(RealMinutesPerGameDay > 0.0))
		{
			return 0.0;
		}
		return std::min(static_cast<double>(MinutesPerDay) / (RealMinutesPerGameDay * 60.0), MostMinutesPerSecond);
	}

	std::int64_t Run(double& Part, double RealSeconds, double RealMinutesPerGameDay)
	{
		if (!std::isfinite(Part) || Part < 0.0 || Part >= 1.0)
		{
			Part = 0.0;
		}
		if (!std::isfinite(RealSeconds) || !(RealSeconds > 0.0))
		{
			return 0;
		}
		Part += std::min(RealSeconds, MostSecondsAtOnce) * MinutesPerRealSecond(RealMinutesPerGameDay);
		const double Whole = std::floor(Part);
		Part -= Whole;
		return static_cast<std::int64_t>(Whole);
	}

	std::int64_t NextStop(std::int64_t Now, std::int64_t To)
	{
		if (To <= Now)
		{
			return Now;
		}
		return std::min(To, Now - IntoDay(Now) % MinutesPerHour + MinutesPerHour);
	}

	std::int64_t NextAt(std::int64_t Now, int Hour, int Minute)
	{
		const std::int64_t Wanted = IntoDay(static_cast<std::int64_t>(Hour) * MinutesPerHour + Minute);
		const std::int64_t Ahead = IntoDay(Wanted - IntoDay(Now));
		return Now + (Ahead == 0 ? MinutesPerDay : Ahead);
	}

	double HourHandDegrees(std::int64_t Minute)
	{
		return static_cast<double>(IntoDay(Minute) % (12 * MinutesPerHour)) * 0.5;
	}

	double MinuteHandDegrees(std::int64_t Minute)
	{
		return static_cast<double>(IntoDay(Minute) % MinutesPerHour) * 6.0;
	}
}
