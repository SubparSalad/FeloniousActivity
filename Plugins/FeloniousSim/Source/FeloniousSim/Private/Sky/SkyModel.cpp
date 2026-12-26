#include "Sky/SkyModel.h"

#include <algorithm>
#include <cmath>

namespace SkySim
{
	namespace
	{
		constexpr double Pi = 3.14159265358979323846;
		constexpr double Rad = Pi / 180.0;
		constexpr double Tilt = 23.44; // of the Earth's axis
		constexpr std::int64_t MinutesPerDay = 1440;
		constexpr std::int64_t BlockMinutes = 180; // weather holds about this long

		enum : std::uint32_t { DayKind = 1, BlockKind, BlockMix, BlockWind, MorningFog, Meteor, Flash, AuroraNight, AuroraStrength, CometStart, Satellite, SatelliteTime };

		double Wrap(double Value, double Range) { return Value - Range * std::floor(Value / Range); }
		double Smooth(double T) { T = std::clamp(T, 0.0, 1.0); return T * T * (3.0 - 2.0 * T); }

		// Declination and right ascension (degrees) of a point on the ecliptic.
		void FromEcliptic(double Longitude, double& Declination, double& Ascension)
		{
			const double L = Longitude * Rad, E = Tilt * Rad;
			Declination = std::asin(std::sin(E) * std::sin(L)) / Rad;
			Ascension = Wrap(std::atan2(std::cos(E) * std::sin(L), std::cos(L)) / Rad, 360.0);
		}

		FPlace Place(double HourAngle, double Declination)
		{
			const double H = HourAngle * Rad, D = Declination * Rad, P = Latitude * Rad;
			const double North = std::sin(D) * std::cos(P) - std::cos(D) * std::sin(P) * std::cos(H);
			const double East = -std::cos(D) * std::sin(H);
			const double Up = std::sin(D) * std::sin(P) + std::cos(D) * std::cos(P) * std::cos(H);
			return { std::asin(std::clamp(Up, -1.0, 1.0)) / Rad, Wrap(std::atan2(East, North) / Rad, 360.0) };
		}

		// The five kinds of day and what each brings. Shares lean a little gray, as the game does.
		struct FKind { double Share, Cloud, Rain, Storm, Wind; };
		constexpr FKind Kinds[] = {
			{ 0.26, 0.06, 0.0, 0.0, 0.15 }, // clear
			{ 0.30, 0.40, 0.0, 0.0, 0.30 }, // scattered cloud
			{ 0.24, 0.92, 0.0, 0.0, 0.30 }, // overcast
			{ 0.14, 0.95, 0.6, 0.0, 0.50 }, // rain
			{ 0.06, 1.00, 1.0, 1.0, 0.85 }, // storm
		};

		const FKind& KindFor(double Roll01)
		{
			double Sum = 0.0;
			for (const FKind& Kind : Kinds)
			{
				Sum += Kind.Share;
				if (Roll01 < Sum)
				{
					return Kind;
				}
			}
			return Kinds[1];
		}

		// The weather at the middle of a three-hour block: usually the day's kind, sometimes not.
		FWeather Block(std::int64_t Index, std::uint64_t Seed)
		{
			const std::int64_t Day = (Index * BlockMinutes) / MinutesPerDay;
			const FKind& Kind = KindFor(Roll(Seed, BlockMix, Index) < 0.35 ? Roll(Seed, BlockKind, Index) : Roll(Seed, DayKind, Day));
			const double Gust = Roll(Seed, BlockWind, Index);
			FWeather Out;
			Out.Cloud = std::clamp(Kind.Cloud + (Gust - 0.5) * 0.16, 0.0, 1.0);
			Out.Rain = Kind.Rain * (0.5 + 0.5 * Gust);
			Out.Storm = Kind.Storm;
			Out.Wind = std::clamp(Kind.Wind + (Gust - 0.5) * 0.3, 0.0, 1.0);
			return Out;
		}
	}

	double Roll(std::uint64_t Seed, std::uint32_t Purpose, std::int64_t Index)
	{
		// SplitMix64: whole-number maths only, so every machine gets the same.
		std::uint64_t Z = Seed ^ (static_cast<std::uint64_t>(Purpose) << 56) ^ (static_cast<std::uint64_t>(Index) * 0x9E3779B97F4A7C15ULL);
		Z += 0x9E3779B97F4A7C15ULL;
		Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ULL;
		Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBULL;
		Z ^= Z >> 31;
		return static_cast<double>(Z >> 11) * 0x1.0p-53;
	}

	FAstronomy Astronomy(double Minute)
	{
		const double Days = Minute / MinutesPerDay;
		const double Clock = Wrap(Minute, MinutesPerDay) / 60.0;
		const double SolarHour = Clock - 1.0; // summer time
		// The Sun's ecliptic longitude: 0 at the spring equinox, day 80 of the year.
		const double SunLongitude = Wrap((FirstDayOfYear - 80 + Days) * 360.0 / 365.2422, 360.0);
		// The Moon's age in days; on the first morning it is a thin waning crescent.
		const double Age = Wrap(25.8 + Days, MoonCycleDays);
		const double Apart = Age / MoonCycleDays * 360.0; // east of the Sun

		double SunDec, SunAsc, MoonDec, MoonAsc;
		FromEcliptic(SunLongitude, SunDec, SunAsc);
		FromEcliptic(SunLongitude + Apart, MoonDec, MoonAsc);
		const double SunHourAngle = (SolarHour - 12.0) * 15.0;
		const double Sidereal = SunAsc + SunHourAngle;

		FAstronomy Out;
		Out.Sun = Place(SunHourAngle, SunDec);
		Out.Moon = Place(Sidereal - MoonAsc, MoonDec);
		Out.MoonLit = (1.0 - std::cos(Apart * Rad)) / 2.0;
		Out.bMoonWaxing = Age < MoonCycleDays / 2.0;
		Out.SiderealHours = Wrap(Sidereal, 360.0) / 15.0;
		return Out;
	}

	FWeather Weather(std::int64_t Minute, std::uint64_t Seed)
	{
		// Blend the two nearest block middles, so nothing ever jumps.
		const double At = static_cast<double>(Minute) / BlockMinutes - 0.5;
		const std::int64_t First = static_cast<std::int64_t>(std::floor(At));
		const double T = Smooth(At - static_cast<double>(First));
		const FWeather A = Block(First, Seed), B = Block(First + 1, Seed);
		const auto Mix = [T](double X, double Y) { return X + (Y - X) * T; };
		FWeather Out{ Mix(A.Cloud, B.Cloud), Mix(A.Rain, B.Rain), 0.0, Mix(A.Storm, B.Storm), Mix(A.Wind, B.Wind) };

		// Some mornings start in fog, which lifts by ten.
		const std::int64_t Day = Minute / MinutesPerDay;
		const double Clock = static_cast<double>(Minute % MinutesPerDay) / 60.0;
		if (Roll(Seed, MorningFog, Day) < 0.18)
		{
			Out.Fog = Smooth(Clock - 3.0) * Smooth((10.0 - Clock) / 2.0) * (1.0 - Out.Wind * 0.6);
		}
		Out.Fog = std::max(Out.Fog, Out.Rain * 0.35);
		return Out;
	}

	double MeteorsPerHour(int DayOfYear)
	{
		// The year's strongest showers: the day of the year each peaks, and its rate by game measure.
		struct FShower { int Peak; double Rate; };
		constexpr FShower Showers[] = { { 3, 6.0 }, { 112, 4.0 }, { 126, 5.0 }, { 224, 9.0 }, { 294, 4.0 }, { 348, 10.0 } };
		double Rate = 0.6;
		for (const FShower& Shower : Showers)
		{
			const int Gap = std::abs(DayOfYear - Shower.Peak);
			const int Apart = std::min(Gap, 365 - Gap);
			Rate += Shower.Rate * std::max(0.0, 1.0 - Apart / 4.0);
		}
		return Rate;
	}

	FSights Sights(std::int64_t Minute, std::uint64_t Seed)
	{
		const FAstronomy Sky = Astronomy(static_cast<double>(Minute));
		const FWeather Now = Weather(Minute, Seed);
		const std::int64_t Day = Minute / MinutesPerDay;
		const int DayOfYear = static_cast<int>((FirstDayOfYear + Day) % 365);
		const bool bDark = Sky.Sun.Altitude < -9.0;
		// The night that starts this evening keeps one number until the next afternoon.
		const std::int64_t Night = (Minute - 720) / MinutesPerDay;

		FSights Out;
		Out.bMeteor = bDark && Roll(Seed, Meteor, Minute) < MeteorsPerHour(DayOfYear) / 60.0;
		Out.bLightning = Roll(Seed, Flash, Minute) < Now.Storm * 0.12;
		if (bDark && Roll(Seed, AuroraNight, Night) < 0.04)
		{
			Out.Aurora = (0.35 + 0.65 * Roll(Seed, AuroraStrength, Night)) * Smooth((-9.0 - Sky.Sun.Altitude) / 4.0); // fades in
		}
		// A comet in about one stretch of sixty days in three, on show for twenty of them.
		const std::int64_t Stretch = Day / 60;
		if (Roll(Seed, CometStart, Stretch) < 0.35)
		{
			const double Into = static_cast<double>(Minute) / MinutesPerDay - static_cast<double>(Stretch * 60);
			Out.Comet = std::max(0.0, 1.0 - std::abs(Into - 30.0) / 10.0);
		}
		// Rain still falling while the Sun is out low behind you.
		const double LowSun = Smooth((Sky.Sun.Altitude - 2.0) / 4.0) * Smooth((40.0 - Sky.Sun.Altitude) / 4.0);
		Out.Rainbow = LowSun * std::clamp(std::min(1.0, Now.Rain * 4.0) * (0.85 - Now.Cloud) / 0.45, 0.0, 1.0);
		// Most nights one satellite crosses, around four minutes, in the evening or before dawn.
		if (Roll(Seed, Satellite, Night) < 0.6)
		{
			const double Start = std::floor(1260.0 + Roll(Seed, SatelliteTime, Night) * 120.0); // 21:00 to 23:00
			const double Since = static_cast<double>(Minute - Night * MinutesPerDay) - Start;
			if (Since >= 0.0 && Since <= 4.0)
			{
				Out.SatelliteAt = Since / 4.0;
			}
		}
		return Out;
	}
}
