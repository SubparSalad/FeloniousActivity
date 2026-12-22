// Automated tests for saving and loading the first rival crew (section 64).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - years of sales, visits, moves and deals end the same with the game closed and opened
//     again all along, even between a sign and its move;
//   - blocks and customers are saved by name, so a new row in a table never hands your block
//     to somebody else;
//   - numbers that would break the model are refused.

#include "RivalData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Rivals/RivalModel.h"
#include "Saving/RivalSaveSections.h"

#include <limits>
#include <string>

using namespace RivalSim;
using SaveSim::ReadRivals;
using SaveSim::WriteRivals;
namespace Play = SimTest::PlayRivals;

SIM_TEST("rival save: years beside the crew end the same with the game closed after every 1, 7 or 50 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Rivals.Problems.empty() && Play::Tables().Rules.bEnabled, "there is a crew in these rules");
	const FRivals Start = NewRivals(Play::Tables(), 23, 7 * 60);
	const int Steps = 5000;
	for (const int Every : { 1, 7, 50 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The years were worth comparing: every kind of event but the crew giving up came by.
	FRivals Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	for (int Type = 0; Type < EventCount; ++Type)
	{
		EXPECT_TRUE(static_cast<EEvent>(Type) == EEvent::CrewFolded || All.find("event " + std::to_string(Type) + " ") != std::string::npos,
			std::string("the script led to ") + EventNames[Type]);
	}

	// And the check can tell: a crew that forgot the move it had shown a sign for would never make it.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 7, &Play::Step, [](const FRivals& In, FRivals& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		Out.Pending = FPending();
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that forgot the crew's next move would be noticed");
}

SIM_TEST("rival save: blocks and customers are saved by name, and one the game no longer has is left out")
{
	const FRivals Rivals = SimTest::SaveSample::Rivals();
	const SaveSim::FRivalNames Today = { { "Home", "Corner" }, { "Ana", "Bo", "Cy" } };
	const SaveSim::FSection Saved = WriteRivals(Rivals, Today);

	const SaveSim::FRivalNames Later = { { "New", "Corner", "Home" }, { "Cy", "Dee", "Bo", "Ana" } };
	FRivals Back;
	std::string Problem;
	EXPECT_TRUE(ReadRivals(Saved, Later, Back, Problem), "it loads with the tables in another order: " + Problem);
	const FBlock* const Corner = FindBlock(Back, 1);
	const FBlock* const Home = FindBlock(Back, 2);
	EXPECT_TRUE(Corner && Home && Corner->SoldToday == 12000 && Home->Sold.size() == 1 && !FindBlock(Back, 0), "the corner is still the corner, and the new block starts fresh");
	const FTie* const Bo = FindTie(Back, 2);
	const FTie* const Cy = FindTie(Back, 0);
	EXPECT_TRUE(Bo && Cy && Bo->bAsked && !Bo->bAway && Cy->bAway && Cy->DaysAway == 6, "Cy is still the one who left");
	EXPECT_TRUE(Back.Pending.Move == EMove::LeanOnRegular && Back.Pending.Block == 1 && Back.Pending.Customer == 2, "and the offer is still for Bo, on the corner");

	const SaveSim::FRivalNames Without = { { "Home" }, { "Ana", "Cy" } };
	EXPECT_TRUE(ReadRivals(Saved, Without, Back, Problem) && Back.Blocks.size() == 1 && Back.Ties.size() == 1 && Back.Pending.Move == EMove::Count && Back.Deal.bOn,
		"without the corner and Bo, the rest stays, and the offer to Bo is off");
	EXPECT_TRUE(Back.LastDone[static_cast<int>(EMove::LeanOnRegular)] == Rivals.LastDone[static_cast<int>(EMove::LeanOnRegular)], "which still counts as that week's move");
}

SIM_TEST("rival save: a move the game no longer has is off, and never one of the others")
{
	const FRivals Rivals = SimTest::SaveSample::Rivals();
	const SaveSim::FSection Saved = WriteRivals(Rivals, Play::Names());
	const std::string Move = MoveNames[static_cast<int>(Rivals.Pending.Move)];
	int Off = 0;
	int Forgotten = 0;
	for (const auto& [Text, Payload] : SimTest::WithEachNameChanged(Saved.Payload))
	{
		if (Text != Move)
		{
			continue;
		}
		FRivals Back;
		std::string Problem;
		SaveSim::FSection Renamed = Saved;
		Renamed.Payload = Payload;
		EXPECT_TRUE(ReadRivals(Renamed, Play::Names(), Back, Problem), "it loads: " + Problem);
		EXPECT_TRUE(Back.Pending.Move == EMove::Count || Back.Pending.Move == Rivals.Pending.Move, "the move is on or off, and never another");
		Off += Back.Pending.Move == EMove::Count ? 1 : 0;
		Forgotten += Back.LastDone[static_cast<int>(Rivals.Pending.Move)] == 0 ? 1 : 0;
	}
	EXPECT_TRUE(Off == 1 && Forgotten == 1, "its name is there twice: what is coming, and when it was last made: " + std::to_string(Off) + ", " + std::to_string(Forgotten));
}

SIM_TEST("rival save: a move that was due while the game was closed waits out the quiet after loading")
{
	const FData& Data = Play::Tables();
	FRivals Rivals = NewRivals(Data, 5, 7 * 60);
	Rivals.Step = EStep::Warning;
	Rivals.Grudge = 60.f;
	Rivals.bOffered = true;
	Rivals.Pending = { EMove::SpreadWord, -1, -1, Rivals.Minute + 10 };
	FRivals Back;
	EXPECT_TRUE(Play::Reload(Rivals, Back), "it loads");
	AfterLoading(Back, Data);
	FEvents Events;
	const FMinute Quiet = Rivals.Minute + Data.Rules.QuietMinutes;
	AdvanceTo(Back, Data, FAround(), Quiet - 1, Events);
	EXPECT_TRUE(Data.Rules.QuietMinutes > 10 && Events.empty() && Back.Pending.Move == EMove::SpreadWord, "nothing lands in the first minutes");
	AdvanceTo(Back, Data, FAround(), Quiet, Events);
	EXPECT_TRUE(Events.size() == 1 && Events[0].Type == EEvent::MoveMade && Events[0].Minute == Quiet && Back.StoryDays > 0, "and it comes right after them, so closing the game doesn't make it go away");

	// Nor does closing it again and again: a move waits like that once, saved with it.
	FRivals Often = Rivals;
	AfterLoading(Often, Data);
	Events.clear();
	for (int Load = 0; Load < 20 && Events.empty(); ++Load)
	{
		AdvanceTo(Often, Data, FAround(), Often.Minute + Data.Rules.QuietMinutes / 2, Events);
		FRivals Loaded;
		EXPECT_TRUE(Play::Reload(Often, Loaded), "it loads again");
		Often = Loaded;
		AfterLoading(Often, Data);
	}
	EXPECT_TRUE(Events.size() == 1 && Events[0].Type == EEvent::MoveMade && Often.Minute <= Quiet + 1, "loading every few minutes doesn't hold it off");
}

SIM_TEST("rival save: a crew with broken numbers is refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FRivals Rivals = SimTest::SaveSample::Rivals();
		Break(Rivals);
		FRivals Out;
		Out.DaysSelling = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadRivals(WriteRivals(Rivals, Play::Names()), Play::Names(), Out, Problem) && !Problem.empty() && Out.DaysSelling == 5 && Out.Blocks.empty(), What + " is refused");
	};
	constexpr float NotANumber = std::numeric_limits<float>::quiet_NaN();
	Refused("a share that isn't a number", [](FRivals& Rivals) { Rivals.Blocks[0].Yours = NotANumber; });
	Refused("a share below nothing", [](FRivals& Rivals) { Rivals.Blocks[0].Theirs = -0.5f; });
	Refused("sales below nothing", [](FRivals& Rivals) { Rivals.Blocks[0].Sold[1] = -1; });
	Refused("one block twice", [](FRivals& Rivals) { Rivals.Blocks[0].Row = Rivals.Blocks[1].Row; });
	Refused("one regular twice", [](FRivals& Rivals) { Rivals.Ties[0].Customer = Rivals.Ties[1].Customer; });
	Refused("a grudge that isn't a number", [](FRivals& Rivals) { Rivals.Grudge = NotANumber; });
	Refused("a price that isn't a number", [](FRivals& Rivals) { Rivals.Price = NotANumber; });
	Refused("a day before the first", [](FRivals& Rivals) { Rivals.DecidedDay = -1; });
	Refused("a clock from before the game", [](FRivals& Rivals) { Rivals.Minute = -1; });
}

SIM_TEST("rival save: a damaged clock that is years ahead doesn't make the crew play all those years at once")
{
	const FData& Data = Play::Tables();
	FRivals Rivals = NewRivals(Data, 23, 420);
	Rivals.Minute = 2147483646;
	FRivals Loaded;
	EXPECT_TRUE(Play::Reload(Rivals, Loaded), "it loads: every number in it could be true");
	const int Before = Loaded.DaysOnStep;
	FEvents Events;
	AdvanceTo(Loaded, Data, FAround(), Loaded.Minute + 60, Events);
	EXPECT_TRUE(Loaded.DaysOnStep - Before <= 2 && Loaded.DecidedDay >= HeatSim::DayOf(Loaded.Minute) - 1, "the crew carries on from today");
}
