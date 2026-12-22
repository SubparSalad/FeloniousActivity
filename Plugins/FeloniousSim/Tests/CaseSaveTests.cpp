// Automated tests for saving and loading the case file (section 60).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - a year of leads, warrants, searches, arrests and a lawyer's challenges ends the same with
//     the game closed and opened again all along: no reload re-rolls a judge or a detective;
//   - evidence the game no longer knows is left out, and what it led to stays;
//   - numbers that would break the model are refused.

#include "CaseData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Saving/CaseSaveSections.h"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace CaseSim;
using SaveSim::ReadCase;
using SaveSim::WriteCase;
namespace Play = SimTest::PlayCase;

SIM_TEST("case save: a year of leads, warrants, searches and arrests ends the same with the game closed after every 1, 6 or 40 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Case.Problems.empty() && Play::Tables().Rules.bEnabled, "there is a case file in these rules");
	const FCase Start = Play::Start();
	const int Steps = 2500;
	for (const int Every : { 1, 6, 40 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The year was worth comparing: a judge ruled, a warrant was served, people were held.
	FCase Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	EXPECT_TRUE(Played.Arrests >= 2 && Played.CaseNumber >= 3 && Played.bHasApproved, "several arrests, on more than one case, with a judge's yes among them");
	EXPECT_TRUE(All.find("ruling") != std::string::npos && All.find("search") != std::string::npos && All.find("challenge 2") != std::string::npos,
		"judges ruled, police searched, and a lawyer got something thrown out");
	EXPECT_TRUE(Played.Minute > 340LL * 24 * 60, "over about a year");

	// And the check can tell: with the dice rolled again, a judge or a detective would do something else.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 6, &Play::Step, [](const FCase& In, FCase& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		Out.RandomState = 1;
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that let players re-roll the judge would be noticed");
}

SIM_TEST("case save: a case with broken numbers is refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FCase Case = SimTest::SaveSample::Case();
		Break(Case);
		FCase Out;
		Out.CaseNumber = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadCase(WriteCase(Case), Out, Problem) && !Problem.empty() && Out.CaseNumber == 5 && Out.ItemCount == 0, What + " is refused");
	};
	constexpr float NotANumber = std::numeric_limits<float>::quiet_NaN();
	constexpr std::int64_t TooMuch = std::numeric_limits<std::int64_t>::max();
	Refused("evidence that isn't worth a number", [](FCase& Case) { Case.Items[0].Strength = NotANumber; });
	Refused("endless evidence", [](FCase& Case) { Case.Items[1].Strength = std::numeric_limits<float>::infinity(); });
	Refused("two items with one number", [](FCase& Case) { Case.Items[1].Id = Case.Items[0].Id; });
	Refused("evidence that led to itself", [](FCase& Case) { Case.Items[4].LedBy = Case.Items[4].Id; });
	Refused("cash too big to add up", [](FCase& Case) { Case.Items[1].Cents = TooMuch; });
	Refused("grams that aren't a number", [](FCase& Case) { Case.Items[4].Grams = NotANumber; });
	Refused("a clock from before the game", [](FCase& Case) { Case.Minute = -1; });
	Refused("heat that isn't a number", [](FCase& Case) { Case.HeatSeen[0] = NotANumber; });
	Refused("a ruling on no number", [](FCase& Case) { Case.LastApproved.Strength = NotANumber; });
}
