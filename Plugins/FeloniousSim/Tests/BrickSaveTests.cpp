// Automated tests for saving and loading the jar's cash bricks (section 35).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp, and bricks under the floor in GearSaveTests.cpp. Here:
//   - months of sales, banding and paying end the same with the game closed all along;
//   - a jar with no bricks and a save from before there were any are the same cash, loose;
//   - numbers that would break the jar are refused.

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Economy/CashBricks.h"
#include "Saving/BrickSaveSections.h"

#include <cstdint>
#include <limits>
#include <string>

using namespace SaveSim;
namespace Play = SimTest::PlayJar;

SIM_TEST("brick save: months of sales, banding and paying end the same with the game closed after every 1, 5 or 30 things")
{
	EXPECT_TRUE(Play::Tables().bEnabled, "the full demo has cash bricks");
	// The jar is two values, and a save has to bring back both.
	const auto Run = [](int Every, auto&& Reload)
	{
		Play::FJar Straight;
		Play::FJar Reloaded;
		for (int Number = 1; Number <= 2000; ++Number)
		{
			std::string A;
			std::string B;
			Play::Step(Straight, Number, A);
			Play::Step(Reloaded, Number, B);
			if (A != B)
			{
				return "thing " + std::to_string(Number) + ": \"" + A + "\" became \"" + B + "\"";
			}
			if (Number % Every == 0)
			{
				Play::FJar Back;
				if (!Reload(Reloaded, Back))
				{
					return "thing " + std::to_string(Number) + ": what was saved doesn't load";
				}
				Reloaded = Back;
			}
		}
		return SimTest::Difference(Straight.Bricks, Reloaded.Bricks);
	};
	for (const int Every : { 1, 5, 30 })
	{
		const std::string Different = Run(Every, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " things: " + Different);
	}
	EXPECT_TRUE(!Run(5, [](const Play::FJar& In, Play::FJar& Out) { Out.Cash = In.Cash; return true; }).empty(), "a save that forgot the bricks would be noticed");
}

SIM_TEST("brick save: no bricks loads as loose cash, and bricks that would break the jar are refused")
{
	CashSim::FBricks Back = SimTest::SaveSample::Bricks();
	std::string Problem;
	EXPECT_TRUE(ReadBricks(WriteBricks({ { 10000, 0.5f } }), Back, Problem) && Back.size() == 1 && CashSim::LooseCash(31500, Back) == 21500,
		"one brick comes back in place of what was there");

	EXPECT_TRUE(ReadBricks(WriteBricks({}), Back, Problem) && Back.empty(), "a jar whose last brick was opened loads with none");
	FSection LostOne = WriteBricks(SimTest::SaveSample::Bricks());
	LostOne.Payload = SimTest::WithoutField(LostOne.Payload, { 2 });
	EXPECT_TRUE(!ReadBricks(LostOne, Back, Problem), "a save that lost a brick is refused");

	const auto Refused = [](const std::string& What, const CashSim::FBricks& Broken)
	{
		CashSim::FBricks Out = { { 5, 1.f } };
		std::string Why;
		EXPECT_TRUE(!ReadBricks(WriteBricks(Broken), Out, Why) && !Why.empty() && Out.size() == 1 && Out[0].Cash == 5, What + " is refused");
	};
	Refused("a brick of nothing", { { 10000, 1.f }, { 0, 1.f } });
	Refused("a brick that takes cash away", { { -10000, 1.f } });
	Refused("a brick as neat as no number", { { 10000, std::numeric_limits<float>::quiet_NaN() } });
	Refused("a brick with too much in it", { { std::numeric_limits<std::int64_t>::max(), 1.f } });
	Refused("bricks that are too much together", { { 60'000'000'000'000'000, 1.f }, { 60'000'000'000'000'000, 1.f } });
}
