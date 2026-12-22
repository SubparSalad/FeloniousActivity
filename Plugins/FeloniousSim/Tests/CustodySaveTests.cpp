// Automated tests for saving and loading an arrest (section 63).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - years of arrests, weeks on bail, court days and sentences end the same with the game
//     closed and opened again all along: no reload re-rolls a verdict or moves a deputy;
//   - rows are saved by name, and one that's gone never leaves anybody stuck;
//   - numbers that would break the model are refused.

#include "CustodyData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Custody/CustodyModel.h"
#include "Saving/CustodySaveSections.h"

#include <cstdint>
#include <limits>
#include <string>
#include <tuple>
#include <vector>

using namespace CustodySim;
using SaveSim::ReadCustody;
using SaveSim::WriteCustody;
namespace Play = SimTest::PlayCustody;

// The script's own struct, so that two of them can be compared. It isn't something the game
// saves, so it isn't on the SAVE_FIELDS list.
template <>
struct SimTest::TSavedStruct<SimTest::PlayCustody::FArrest>
{
	static constexpr bool bListed = true;
	static constexpr const char* Name = "SimTest::PlayCustody::FArrest";
	static constexpr const char* ValueNames = "Case, Custody, Cash";
	template <typename TStruct>
	static auto Values(TStruct& Struct)
	{
		return std::tie(Struct.Case, Struct.Custody, Struct.Cash);
	}
};

SIM_TEST("custody save: years of arrests, bail and court end the same with the game closed after every 1, 7 or 45 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Custody.Problems.empty() && Play::Tables().Rules.bEnabled, "there is play after an arrest in these rules");
	const Play::FArrest Start = Play::Start();
	const int Steps = 9600;
	for (const int Every : { 1, 7, 45 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The years were worth comparing: every way in and out of trouble was in them.
	Play::FArrest Played = Start;
	bool bPhases[static_cast<int>(EPhase::Count)] = {};
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
		bPhases[static_cast<int>(Played.Custody.Phase)] = true;
	}
	for (int Phase = 0; Phase < static_cast<int>(EPhase::Count); ++Phase)
	{
		EXPECT_TRUE(bPhases[Phase], std::string("the script got to ") + PhaseNames[Phase]);
	}
	for (const EEventType Type : { EEventType::BondCall, EEventType::DeputyVisit, EEventType::Strike, EEventType::Revoked, EEventType::Argued, EEventType::Verdict,
		EEventType::Sentenced, EEventType::MissedCourt, EEventType::FineCall, EEventType::Calendar })
	{
		EXPECT_TRUE(All.find("event " + std::to_string(static_cast<int>(Type)) + " ") != std::string::npos, "the script led to event " + std::to_string(static_cast<int>(Type)));
	}

	// And the check can tell: with the dice rolled again, a jury or a deputy would do something else.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 7, &Play::Step, [](const Play::FArrest& In, Play::FArrest& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		Out.Custody.RandomState = 1;
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that let players re-roll a verdict would be noticed");
}

SIM_TEST("custody save: rows are saved by name, and one that's gone leaves nobody stuck")
{
	const FCustody Custody = SimTest::SaveSample::Custody();
	const SaveSim::FCustodyNames& Today = Play::Names();
	const SaveSim::FSection Saved = WriteCustody(Custody, Today);

	// A new row at the top of every table.
	SaveSim::FCustodyNames Later = Today;
	for (std::vector<std::string>* Names : { &Later.Calls, &Later.Routes, &Later.Work, &Later.Lawyers, &Later.Ladder, &Later.Events })
	{
		Names->insert(Names->begin(), "Brand_New");
	}
	FCustody Back;
	std::string Problem;
	EXPECT_TRUE(ReadCustody(Saved, Later, Back, Problem), "it loads with new rows in the tables: " + Problem);
	EXPECT_TRUE(Back.Docket.Call == Custody.Docket.Call + 1 && Back.Docket.Route == Custody.Docket.Route + 1 && Back.Lawyer == Custody.Lawyer + 1
		&& Back.Sentence == Custody.Sentence + 1, "the same call, way out, lawyer and sentence");
	EXPECT_TRUE(Back.Docket.WorkDone[0] == 0 && Back.Docket.WorkDone[1] == 3 && Back.Docket.WorkDone[3] == 1, "the same work done");
	EXPECT_TRUE(Back.Docket.SmallEvent[0] == 3 && Back.Docket.SmallEventDay[0] == 5 && Back.Docket.SmallEvent[3] == 5 && Back.Docket.SmallEventDay[3] == 6, "and the same week ahead");

	// Every table emptied: the worst a balance change could do.
	const SaveSim::FCustodyNames Gone;
	EXPECT_TRUE(ReadCustody(Saved, Gone, Back, Problem), "it still loads: " + Problem);
	EXPECT_TRUE(Back.Docket.Call == -1 && Back.Docket.Route == -1 && Back.Lawyer == 0 && Back.Sentence == -1 && Back.Docket.WorkDone[0] == 0
		&& Back.Docket.SmallEventDay[0] == 0, "with none of it, and the lawyer everybody gets");
	EXPECT_TRUE(Back.Phase == EPhase::OnBail && Back.Docket.CourtDay == Custody.Docket.CourtDay && Back.FineOwed == Custody.FineOwed, "the rest is as it was");
	Play::FArrest Arrest = Play::With(Back);
	FEvents Events;
	AdvanceTo(Arrest.Custody, { Arrest.Case, SimTest::PlayCase::Tables() }, Play::Tables(), Back.Minute + 60 * MinutesPerDay, Arrest.Cash, Events);
	EXPECT_TRUE(Arrest.Custody.Phase != EPhase::OnBail && Arrest.Custody.Phase != EPhase::WaitingInside, "and the week still ends");

	// The kinds the code itself names can go too.
	const SaveSim::FSection Empty = WriteCustody(NewCustody(5, 600), Today);
	EXPECT_TRUE(ReadCustody(Empty, Today, Back, Problem) && Back.Phase == EPhase::Free && Back.RandomState == NewCustody(5, 600).RandomState, "a clean record comes back clean");
}

SIM_TEST("custody save: broken numbers are refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FCustody Custody = SimTest::SaveSample::Custody();
		Break(Custody);
		FCustody Out;
		Out.Convictions = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadCustody(WriteCustody(Custody, Play::Names()), Play::Names(), Out, Problem) && !Problem.empty() && Out.Convictions == 5 && Out.FineOwed == 0,
			What + " is refused");
	};
	constexpr FCents TooMuch = std::numeric_limits<FCents>::max();
	Refused("a clock from before the game", [](FCustody& Custody) { Custody.Minute = -1; });
	Refused("bail too big to add up", [](FCustody& Custody) { Custody.Docket.ChargesBail = TooMuch; });
	Refused("a fine below nothing", [](FCustody& Custody) { Custody.FineOwed = -1; });
	Refused("strikes below nothing", [](FCustody& Custody) { Custody.Terms.Strikes = -1; });
	Refused("rules for ten thousand years", [](FCustody& Custody) { Custody.Terms.Days = 3'650'000; });
	Refused("a court day before the game began", [](FCustody& Custody) { Custody.Docket.CourtDay = -3; });
	Refused("work done less than never", [](FCustody& Custody) { Custody.Docket.SpotSessions[0] = -2; });
}
