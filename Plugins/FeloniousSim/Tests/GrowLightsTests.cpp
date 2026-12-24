// Automated tests for several pots under the same lamps (GrowLights.h), with the
// real lamps from DT_Equipment.
// Run them with: bash Tools/test-sim.sh

#include "CraftData.h"
#include "TestFramework.h"

#include "Growing/GrowLights.h"
#include "Growing/PlantModel.h"

#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

using namespace PlantSim;

namespace
{
	const char* const LampNames[] = { "Lamp_GC75", "Lamp_SP100", "Lamp_SP200" };

	FLamp Lamp(const std::string& Gear)
	{
		static const SimTest::FCraftData Tables = []
		{
			const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
			return SimTest::LoadCraftData(std::string(FromEnvironment ? FromEnvironment : ".") + "/Data");
		}();
		const auto Number = [&Gear](const char* Column) { return SimTest::FCraftData::Number(Tables.Equipment, Gear, Column); };
		return { Number("LightOutput"), Number("BestDistanceCm"), Number("BurnDistanceCm") };
	}

	FHungLamp Hang(const std::string& Name, float SideCm, float HeightCm)
	{
		FHungLamp Hung;
		Hung.Lamp = Lamp(Name);
		Hung.SideCm = SideCm;
		Hung.HeightAboveSoilCm = HeightCm;
		return Hung;
	}
}

SIM_TEST("grow lights: a plant to the side gets the shares in the design's table")
{
	struct FRow { float Height; float Percent[3]; };
	const float Sides[3] = { 14.f, 28.f, 42.f };
	const FRow Table[] = {
		{ 30.f, { 82.f, 53.f, 34.f } },
		{ 40.f, { 89.f, 67.f, 48.f } },
		{ 50.f, { 93.f, 76.f, 59.f } },
		{ 70.f, { 96.f, 86.f, 74.f } },
	};
	for (const FRow& Row : Table)
	{
		for (int Index = 0; Index < 3; ++Index)
		{
			const std::string Where = std::to_string(static_cast<int>(Row.Height)) + " cm up, " + std::to_string(static_cast<int>(Sides[Index])) + " cm to the side";
			EXPECT_NEAR(LightShare(Row.Height, Sides[Index]) * 100.f, Row.Percent[Index], 0.5f, Where);
			EXPECT_TRUE(LightShare(Row.Height, Sides[Index]) == LightShare(Row.Height, -Sides[Index]), Where + ": left and right are the same");
		}
	}
	EXPECT_TRUE(LightShare(5.f, 28.f) == LightShare(30.f, 28.f), "a lamp closer than 30 cm spreads as if it hung at 30");
}

SIM_TEST("grow lights: right under one lamp nothing changes, whatever its height")
{
	for (const char* Name : LampNames)
	{
		for (float Height = 0.f; Height <= 200.f; Height += 2.5f)
		{
			for (const float Top : { 0.f, 13.7f, 61.3f, 120.f })
			{
				for (const float Side : { 0.f, -20.f })
				{
					const FLight Today = LightAtCanopy(Lamp(Name), true, Height - Top);
					const FLight Now = LightAtPlace({ Hang(Name, Side, Height) }, true, Side, Top);
					EXPECT_TRUE(Now.Intensity == std::fmin(Today.Intensity, 1.f) && Now.Burn == Today.Burn,
						std::string(Name) + " at " + std::to_string(Height) + " cm over a plant of " + std::to_string(Top));
				}
			}
		}
	}
}

SIM_TEST("grow lights: two lamps add up, and a plant never gets more than full light")
{
	const FHungLamp Left = Hang("Lamp_GC75", -20.f, 60.f);
	const FHungLamp Right = Hang("Lamp_GC75", 20.f, 75.f); // each hangs at its own height
	for (const float Side : { -28.f, 0.f, 28.f })
	{
		const float Both = LightAtPlace({ Left, Right }, true, Side, 20.f).Intensity;
		const float Sum = LightAtPlace({ Left }, true, Side, 20.f).Intensity + LightAtPlace({ Right }, true, Side, 20.f).Intensity;
		EXPECT_NEAR(Both, Sum, 1e-6f, "two lamps give what each gives, added");
		EXPECT_TRUE(Both == LightAtPlace({ Right, Left }, true, Side, 20.f).Intensity, "in either order");
	}
	const FHungLamp Strong = Hang("Lamp_SP200", 0.f, 50.f);
	EXPECT_TRUE(LightAtPlace({ Strong, Strong }, true, 0.f, 0.f).Intensity == 1.f, "two strong lamps stop at full light");
	EXPECT_TRUE(LightAtPlace({ Strong, Strong, Strong }, true, 0.f, 0.f).Intensity == 1.f, "and so do three");
	const FHungLamp Dim = Hang("Lamp_GC75", 0.f, 120.f);
	EXPECT_NEAR(LightAtPlace({ Dim, Dim, Dim }, true, 14.f, 0.f).Intensity, 3.f * LightAtPlace({ Dim }, true, 14.f, 0.f).Intensity, 1e-6f, "three dim ones all count");
}

SIM_TEST("grow lights: a second lamp evens out a row of three pots")
{
	const float Best = Lamp("Lamp_GC75").BestDistanceCm;
	const std::vector<FHungLamp> One = { Hang("Lamp_GC75", 0.f, Best) };
	const std::vector<FHungLamp> Two = { Hang("Lamp_GC75", -20.f, Best), Hang("Lamp_GC75", 20.f, Best) };
	const auto SideToMiddle = [](const std::vector<FHungLamp>& Lamps)
	{
		return LightAtPlace(Lamps, true, 28.f, 0.f).Intensity / LightAtPlace(Lamps, true, 0.f, 0.f).Intensity;
	};
	EXPECT_NEAR(SideToMiddle(One), 0.67f, 0.01f, "under one lamp the pot beside the middle gets two thirds of its light");
	EXPECT_TRUE(SideToMiddle(Two) > 0.8f, "under two it gets more than four fifths");
}

SIM_TEST("grow lights: a low lamp burns the plant under it and spares its neighbor")
{
	const float Low = Lamp("Lamp_GC75").BurnDistanceCm - 10.f;
	const std::vector<FHungLamp> Lamps = { Hang("Lamp_GC75", 0.f, Low) };
	EXPECT_TRUE(LightAtPlace(Lamps, true, 0.f, 0.f).Burn > 0.f, "the plant under it burns");
	EXPECT_TRUE(LightAtPlace(Lamps, true, 28.f, 0.f).Burn == 0.f, "the pot beside it doesn't");
	EXPECT_TRUE(LightAtPlace(Lamps, true, 28.f, Low + 30.f).Burn == 0.f, "nor when it has grown past the lamp");

	const std::vector<FHungLamp> Pair = { Hang("Lamp_GC75", 0.f, Low), Hang("Lamp_GC75", 0.f, 80.f) };
	EXPECT_TRUE(LightAtPlace(Pair, true, 0.f, 0.f).Burn == LightAtPlace(Lamps, true, 0.f, 0.f).Burn, "a second lamp higher up doesn't add to the burn");
	const float Close = LightAtPlace(Lamps, true, 0.f, 0.f).Burn;
	EXPECT_TRUE(LightAtPlace({ Lamps[0], Lamps[0] }, true, 0.f, 0.f).Burn == Close, "nor does a second one just as low: the worst lamp counts");
}

SIM_TEST("grow lights: a strong lamp hung very low burns the pot beside it too, by the straight line")
{
	const std::vector<FHungLamp> Lamps = { Hang("Lamp_SP200", 0.f, 10.f) };
	const float BurnsWithin = Lamp("Lamp_SP200").BurnDistanceCm;
	const float StraightLine = std::sqrt(10.f * 10.f + 28.f * 28.f);
	EXPECT_NEAR(LightAtPlace(Lamps, true, 28.f, 0.f).Burn, (BurnsWithin - StraightLine) / BurnsWithin, 1e-5f, "the pot beside it");
	EXPECT_TRUE(LightAtPlace(Lamps, true, 28.f, 0.f).Burn < LightAtPlace(Lamps, true, 0.f, 0.f).Burn, "less than the one under it");
	EXPECT_TRUE(LightAtPlace(Lamps, true, 42.f, 0.f).Burn == 0.f, "and not the one after that");
}

SIM_TEST("grow lights: a lamp hanging below a tall neighbor's top lights it as if it hung close above")
{
	const std::vector<FHungLamp> Lamps = { Hang("Lamp_GC75", 0.f, 20.f) };
	EXPECT_NEAR(LightAtPlace(Lamps, true, 28.f, 120.f).Intensity, Lamp("Lamp_GC75").LightOutput * LightShare(LowestMappedLampCm, 28.f), 1e-6f, "the share at 30 cm");
}

SIM_TEST("grow lights: a wider lamp reaches farther to the side and gives no more in the middle")
{
	FHungLamp Wide = Hang("Lamp_GC75", 0.f, 40.f);
	const FHungLamp Plain = Wide;
	Wide.SpreadPercent = 200.f;
	EXPECT_TRUE(LightAtPlace({ Wide }, true, 0.f, 0.f).Intensity == LightAtPlace({ Plain }, true, 0.f, 0.f).Intensity, "the middle stays the same");
	EXPECT_NEAR(LightAtPlace({ Wide }, true, 28.f, 0.f).Intensity, LightAtPlace({ Plain }, true, 14.f, 0.f).Intensity, 1e-6f, "twice as wide is half as far away");
}

SIM_TEST("grow lights: no lamp, lamps off or a bad number give no light and no burn")
{
	const float NotANumber = std::numeric_limits<float>::quiet_NaN();
	const float Endless = std::numeric_limits<float>::infinity();
	const auto IsDark = [](const FLight& Light) { return Light.Intensity == 0.f && Light.Burn == 0.f; };
	const FHungLamp Good = Hang("Lamp_GC75", 0.f, 20.f);

	EXPECT_TRUE(IsDark(LightAtPlace({}, true, 0.f, 0.f)), "no lamp");
	EXPECT_TRUE(IsDark(LightAtPlace({ Good }, false, 0.f, 0.f)), "lamps off");
	for (const float Bad : { NotANumber, Endless, -Endless })
	{
		EXPECT_TRUE(IsDark(LightAtPlace({ Good }, true, Bad, 0.f)), "a pot that stands nowhere");
		EXPECT_TRUE(IsDark(LightAtPlace({ Good }, true, 0.f, Bad)), "a plant of no height");

		FHungLamp Broken[4] = { Good, Good, Good, Good };
		Broken[0].SideCm = Bad;
		Broken[1].HeightAboveSoilCm = Bad;
		Broken[2].SpreadPercent = Bad;
		Broken[3].Lamp.LightOutput = Bad;
		for (const FHungLamp& Lost : Broken)
		{
			EXPECT_TRUE(IsDark(LightAtPlace({ Lost }, true, 0.f, 0.f)), "a lamp with a bad number");
			EXPECT_TRUE(LightAtPlace({ Lost, Good }, true, 0.f, 0.f).Intensity == LightAtPlace({ Good }, true, 0.f, 0.f).Intensity, "it doesn't take the good one down with it");
		}
	}
	EXPECT_TRUE(LightShare(40.f, 28.f, 0.f) == 0.f && LightShare(40.f, 28.f, -100.f) == 0.f, "a lamp that spreads nowhere");
	EXPECT_TRUE(LightShare(1e30f, 1e30f) == 0.f, "numbers too big to square");
}
