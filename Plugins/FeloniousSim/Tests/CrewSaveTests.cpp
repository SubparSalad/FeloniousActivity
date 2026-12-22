// Automated tests for saving and loading the crew (section 61).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - three years of hiring, paying, stealing, arrests and rivals end the same with the game
//     closed and opened again all along, and send the case file the same signals;
//   - people are saved by name, so a new row in the table never turns one person into another;
//   - numbers that would break the model are refused.

#include "CrewData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Crew/CrewModel.h"
#include "Saving/CrewSaveSections.h"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace CrewSim;
using SaveSim::ReadCrew;
using SaveSim::WriteCrew;
namespace Play = SimTest::PlayCrew;

SIM_TEST("crew save: three years of hiring, paying, stealing and arrests end the same with the game closed after every 1, 5 or 30 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Crew.Problems.empty() && Play::Tables().Rules.bEnabled, "there is a crew in these rules");
	const FCrew Start = NewCrew(Play::Tables(), 77, 7 * 60);
	const int Steps = 2000;
	for (const int Every : { 1, 5, 30 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The years were worth comparing: people came, left and talked.
	FCrew Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	for (const char* Signal : SignalNames)
	{
		EXPECT_TRUE(All.find(Signal) != std::string::npos, std::string("the script led to ") + Signal);
	}
	EXPECT_TRUE(Played.NextId > 10 && Played.Minute > 2 * 365LL * 24 * 60, "more than ten people over more than two years");

	// And the check can tell: people whose luck starts again would do something else tomorrow.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 5, &Play::Step, [](const FCrew& In, FCrew& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		for (FWorker& Worker : Out.Workers)
		{
			Worker.RandomState = static_cast<std::uint64_t>(Worker.Id);
		}
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that let players re-roll their people would be noticed");
}

SIM_TEST("crew save: people are saved by name, and someone the game no longer has is left out")
{
	const FCrew Crew = SimTest::SaveSample::Crew();
	const std::vector<std::string> Today = { "Ana", "Bo", "Cleo", "Dex" };
	const SaveSim::FSection Saved = WriteCrew(Crew, Today);

	const std::vector<std::string> Later = { "Dex", "New", "Cleo", "Bo" };
	FCrew Back;
	std::string Problem;
	EXPECT_TRUE(ReadCrew(Saved, Later, Back, Problem), "it loads with the table in another order: " + Problem);
	EXPECT_TRUE(FindWorker(Back, 2) && FindWorker(Back, 2)->Hire == 3 && FindWorker(Back, 5) && FindWorker(Back, 5)->Hire == 2, "Bo is still Bo, and Cleo is still Cleo");
	EXPECT_TRUE(Back.HiredOnce == 0b1001, "Bo and Dex can't be hired a second time, and the new person can be hired");

	const std::vector<std::string> Without = { "Ana", "Cleo", "Dex" };
	EXPECT_TRUE(ReadCrew(Saved, Without, Back, Problem) && !FindWorker(Back, 2) && FindWorker(Back, 5) && FindWorker(Back, 6) && Back.NextId == Crew.NextId,
		"without Bo in the table, the others stay and nobody gets Bo's number");
}

SIM_TEST("crew save: a crew with broken numbers is refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FCrew Crew = SimTest::SaveSample::Crew();
		Break(Crew);
		FCrew Out;
		Out.Seed = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadCrew(WriteCrew(Crew, Play::Names()), Play::Names(), Out, Problem) && !Problem.empty() && Out.Seed == 5 && CrewSize(Out) == 0, What + " is refused");
	};
	constexpr float NotANumber = std::numeric_limits<float>::quiet_NaN();
	constexpr FCents TooMuch = std::numeric_limits<FCents>::max();
	Refused("two people with one number", [](FCrew& Crew) { Crew.Workers[2].Id = Crew.Workers[0].Id; });
	Refused("loyalty that isn't a number", [](FCrew& Crew) { Crew.Workers[0].Loyalty = NotANumber; });
	Refused("endless practice", [](FCrew& Crew) { Crew.Workers[0].Xp = std::numeric_limits<float>::infinity(); });
	Refused("wages below nothing", [](FCrew& Crew) { Crew.Workers[0].Wage = -1; });
	Refused("a wage too big to pay for a week", [](FCrew& Crew) { Crew.Workers[0].Wage = 1'000'000'000'000'000; });
	Refused("wages too big to add up", [](FCrew& Crew) { Crew.Workers[0].Due = TooMuch; });
	Refused("a shift that starts at hour 30", [](FCrew& Crew) { Crew.Workers[0].ShiftStartHour = 30; });
	Refused("police pressure that isn't a number", [](FCrew& Crew) { Crew.PolicePressure = NotANumber; });
	Refused("a clock from before the game", [](FCrew& Crew) { Crew.Minute = -1; });
}
