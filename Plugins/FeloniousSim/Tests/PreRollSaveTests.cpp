// Automated tests for saving and loading a pile of pre-rolls (section 26).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - months of rolling and selling end the same with the game closed all along;
//   - a pile that is sold out loads as an empty one, and numbers that would break it are refused.

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Economy/PreRolls.h"
#include "Saving/PreRollSaveSections.h"

#include <limits>
#include <string>

using namespace SaveSim;
using PreRollSim::FPile;
namespace Play = SimTest::PlayPreRolls;

SIM_TEST("pre-roll save: months of rolling and selling end the same with the game closed after every 1, 5 or 30 things")
{
	EXPECT_TRUE(Play::Tables().bEnabled, "the full demo has pre-rolls");
	const int Steps = 2000;
	for (const int Every : { 1, 5, 30 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(FPile(), Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " things: " + Different);
	}

	// The months were worth comparing: some were rolled from moldy buds, and the pile ran out now and then.
	FPile Pile;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Pile, Number, All);
	}
	EXPECT_TRUE(All.find("rolled 0") != std::string::npos && All.find("sold out") != std::string::npos, "the script rolls and sells out");

	// And the check can tell: a save that lost how safe they are would clean up a moldy pile.
	const std::string Forgetful = SimTest::DiffersAfterReloads(FPile(), Steps, 5, &Play::Step, [](const FPile& In, FPile& Out)
	{
		Out.Count = In.Count;
		return true;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that made moldy pre-rolls clean would be noticed");
}

SIM_TEST("pre-roll save: a pile that is sold out loads empty, and numbers that would break it are refused")
{
	FPile Back = SimTest::SaveSample::PreRolls();
	std::string Problem;
	EXPECT_TRUE(ReadPreRolls(WritePreRolls({ 0, 40.f }), Back, Problem) && Back.Count == 0, "the last one was sold");

	const auto Refused = [](const std::string& What, const FSection& Broken)
	{
		FPile Out = { 5, 90.f };
		std::string Why;
		EXPECT_TRUE(!ReadPreRolls(Broken, Out, Why) && !Why.empty() && Out.Count == 5 && Out.Safety == 90.f, What + " is refused");
	};
	Refused("less than none", WritePreRolls({ -1, 100.f }));
	Refused("more than there can be", WritePreRolls({ std::numeric_limits<int>::max(), 100.f }));
	Refused("a pile as safe as no number", WritePreRolls({ 6, std::numeric_limits<float>::quiet_NaN() }));
	Refused("a pile less safe than the worst there is", WritePreRolls({ 6, -1.f }));
	Refused("a pile safer than a clean one", WritePreRolls({ 6, 101.f }));

	// Read as clean, a moldy pile would never make anyone sick.
	FSection LostSafety = WritePreRolls(SimTest::SaveSample::PreRolls());
	LostSafety.Payload = SimTest::WithoutField(LostSafety.Payload, { 2 });
	Refused("a save that lost how safe they are", LostSafety);

	FSection Newer = WritePreRolls(SimTest::SaveSample::PreRolls());
	Newer.Version = PreRollsVersion + 1;
	Refused("a pile from a newer version of the game", Newer);
}
