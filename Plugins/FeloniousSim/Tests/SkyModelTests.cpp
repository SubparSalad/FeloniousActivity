// The sky behaves like Earth's, never jumps, and is the same for everyone with the same seed.

#include "TestFramework.h"

#include "Sky/SkyModel.h"

#include <cmath>

using namespace SkySim;

namespace
{
	constexpr std::int64_t Day = 1440;
}

SIM_TEST("sky: the sun rises near six and sets near twenty")
{
	EXPECT_TRUE(Astronomy(5 * 60 + 30).Sun.Altitude < 0.0, "Astronomy(5 * 60 + 30).Sun.Altitude < 0.0");
	EXPECT_TRUE(Astronomy(6 * 60 + 30).Sun.Altitude > 0.0, "Astronomy(6 * 60 + 30).Sun.Altitude > 0.0");
	EXPECT_TRUE(Astronomy(19 * 60 + 30).Sun.Altitude > 0.0, "Astronomy(19 * 60 + 30).Sun.Altitude > 0.0");
	EXPECT_TRUE(Astronomy(20 * 60 + 30).Sun.Altitude < 0.0, "Astronomy(20 * 60 + 30).Sun.Altitude < 0.0");
	const FPlace Noon = Astronomy(13 * 60).Sun;
	EXPECT_TRUE(std::abs(Noon.Altitude - 67.7) < 1.0, "std::abs(Noon.Altitude - 67.7) < 1.0"); // 90 - 40 + the Sun's declination on 10 May
	EXPECT_TRUE(std::abs(Noon.Azimuth - 180.0) < 2.0, "std::abs(Noon.Azimuth - 180.0) < 2.0");
	EXPECT_TRUE(std::abs(Astronomy(4 * 60 + 20).SiderealHours - 18.4) < 0.3, "std::abs(Astronomy(4 * 60 + 20).SiderealHours - 18.4) < 0.3");
}

SIM_TEST("sky: the moon goes through its phases")
{
	EXPECT_TRUE(Astronomy(0).MoonLit < 0.2, "Astronomy(0).MoonLit < 0.2");
	EXPECT_TRUE(!Astronomy(0).bMoonWaxing, "!Astronomy(0).bMoonWaxing");
	double Least = 1.0, Most = 0.0;
	for (std::int64_t Minute = 0; Minute < 30 * Day; Minute += 360)
	{
		const double Lit = Astronomy(Minute).MoonLit;
		Least = std::fmin(Least, Lit);
		Most = std::fmax(Most, Lit);
	}
	EXPECT_TRUE(Least < 0.01, "Least < 0.01");
	EXPECT_TRUE(Most > 0.99, "Most > 0.99");
}

SIM_TEST("sky: the weather never jumps and varies")
{
	int Clear = 0, Wet = 0, Foggy = 0;
	FWeather Last = Weather(0, 7);
	double Jump = 0.0, FogJump = 0.0;
	for (std::int64_t Minute = 1; Minute < 200 * Day; ++Minute)
	{
		const FWeather Now = Weather(Minute, 7);
		Jump = std::fmax(Jump, std::fmax(std::abs(Now.Cloud - Last.Cloud), std::abs(Now.Rain - Last.Rain)));
		FogJump = std::fmax(FogJump, std::abs(Now.Fog - Last.Fog));
		Clear += Now.Cloud < 0.2;
		Wet += Now.Rain > 0.2;
		Foggy += Now.Fog > 0.5;
		Last = Now;
	}
	const double Minutes = 200.0 * Day;
	EXPECT_TRUE(Jump < 0.02 && FogJump < 0.05, "Jump < 0.02 && FogJump < 0.05");
	EXPECT_TRUE(Clear / Minutes > 0.12 && Clear / Minutes < 0.40, "Clear / Minutes > 0.12 && Clear / Minutes < 0.40");
	EXPECT_TRUE(Wet / Minutes > 0.08 && Wet / Minutes < 0.30, "Wet / Minutes > 0.08 && Wet / Minutes < 0.30");
	EXPECT_TRUE(Foggy > 0, "Foggy > 0");
}

SIM_TEST("sky: the same seed gives the same sky and another seed another")
{
	int Different = 0;
	for (std::int64_t Minute = 0; Minute < 20 * Day; Minute += 97)
	{
		EXPECT_TRUE(Weather(Minute, 42).Cloud == Weather(Minute, 42).Cloud, "Weather(Minute, 42).Cloud == Weather(Minute, 42).Cloud");
		EXPECT_TRUE(Sights(Minute, 42).bMeteor == Sights(Minute, 42).bMeteor, "Sights(Minute, 42).bMeteor == Sights(Minute, 42).bMeteor");
		Different += std::abs(Weather(Minute, 42).Cloud - Weather(Minute, 43).Cloud) > 0.1;
	}
	EXPECT_TRUE(Different > 100, "Different > 100");
}

SIM_TEST("sky: sights happen but stay rare")
{
	int Meteors = 0, AuroraMinutes = 0, Flashes = 0, Rainbows = 0, Passes = 0, Comets = 0;
	for (std::int64_t Minute = 0; Minute < 400 * Day; ++Minute)
	{
		const FSights Now = Sights(Minute, 11);
		Meteors += Now.bMeteor;
		AuroraMinutes += Now.Aurora > 0.0;
		Flashes += Now.bLightning;
		Rainbows += Now.Rainbow > 0.2;
		Passes += Now.SatelliteAt == 0.0;
		Comets += Now.Comet > 0.5;
	}
	EXPECT_TRUE(Meteors > 1000, "Meteors > 1000");
	EXPECT_TRUE(AuroraMinutes > 0, "AuroraMinutes > 0");
	EXPECT_TRUE(Flashes > 0, "Flashes > 0");
	EXPECT_TRUE(Rainbows > 0, "Rainbows > 0");
	EXPECT_TRUE(Passes > 150 && Passes < 320, "Passes > 150 && Passes < 320");
	EXPECT_TRUE(Comets > 0, "Comets > 0");
	EXPECT_TRUE(MeteorsPerHour(224) > MeteorsPerHour(180) * 5.0, "MeteorsPerHour(224) > MeteorsPerHour(180) * 5.0"); // the Perseids
}
