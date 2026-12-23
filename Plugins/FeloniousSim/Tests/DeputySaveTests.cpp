// Automated tests for saving and loading the one-hour deputy test (section 70, and the two case
// files that go with it). Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - hundreds of hours end the same with the game closed and opened again all along;
//   - leads and hiding places are saved by name, and one that's gone leaves nobody stuck;
//   - the hour and its files are written and read together, and never half of them.

#include "DeputyData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Deputy/DeputyModel.h"
#include "Saving/DeputySaveSections.h"

#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

using namespace DeputySim;
namespace Play = SimTest::PlayDeputy;

namespace
{
	// The hour with its files, so that two of them can be compared: on the save's own list the
	// files are left out of the hour, because they have sections of their own.
	struct FWhole
	{
		FHour Hour;
	};
	void StepWhole(FWhole& Whole, int Number, std::string& Log) { Play::Step(Whole.Hour, Number, Log); }
	bool ReloadWhole(const FWhole& In, FWhole& Out) { return Play::Reload(In.Hour, Out.Hour); }
}

template <>
struct SimTest::TSavedStruct<FWhole>
{
	static constexpr bool bListed = true;
	static constexpr const char* Name = "FWhole";
	static constexpr const char* ValueNames = "Hour, Files";
	template <typename TStruct>
	static auto Values(TStruct& Struct)
	{
		return std::tie(Struct.Hour, Struct.Hour.Files);
	}
};

SIM_TEST("deputy save: hours of police work end the same with the game closed after every 1, 7 or 45 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Deputy.Problems.empty() && Play::Tables().Rules.bEnabled, "there is an hour to play in these rules");
	const FWhole Start{ Play::Start() };
	const int Steps = 27000;
	for (const int Every : { 1, 7, 45 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &StepWhole, &ReloadWhole);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The hours were worth comparing: every phase and every way for one to end was in them.
	FWhole Played = Start;
	bool bPhases[PhaseCount] = {};
	int Endings[EndingCount] = {};
	int Verdicts[static_cast<int>(EVerdict::Count)] = {};
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		StepWhole(Played, Number, All);
		bPhases[static_cast<int>(Played.Hour.Phase)] = true;
		if (Played.Hour.Phase == EPhase::Over)
		{
			++Endings[static_cast<int>(Played.Hour.Ending)];
			++Verdicts[static_cast<int>(PageOf(Played.Hour, Play::Tables()).Verdict)];
		}
	}
	for (const EPhase Phase : { EPhase::OnShift, EPhase::Talking, EPhase::Searching, EPhase::Over })
	{
		EXPECT_TRUE(bPhases[static_cast<int>(Phase)], std::string("the script got to ") + PhaseNames[static_cast<int>(Phase)]);
	}
	std::string Seen;
	for (int Ending = 1; Ending < EndingCount; ++Ending)
	{
		EXPECT_TRUE(Endings[Ending] > 0, std::string("an hour ended with ") + EndingNames[Ending]);
		Seen += std::string(EndingNames[Ending]) + " " + std::to_string(Endings[Ending]) + ", ";
	}
	EXPECT_TRUE(Verdicts[static_cast<int>(EVerdict::Dropped)] > 0 && Verdicts[static_cast<int>(EVerdict::Convicted)] > 0, "and court went both ways, of " + Seen);

	// And the check can tell: with the dice rolled again, a search would find something else.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 7, &StepWhole, [](const FWhole& In, FWhole& Out)
	{
		const bool bLoaded = ReloadWhole(In, Out);
		Out.Hour.Random.State = 1;
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that let players re-roll a search would be noticed");
}

SIM_TEST("deputy save: leads and hiding places are saved by name, and one that's gone leaves nobody stuck")
{
	const FHour Hour = SimTest::SaveSample::Deputy();
	const SaveSim::FDeputyNames& Today = Play::Names();
	const SaveSim::FSection Saved = SaveSim::WriteDeputy(Hour, Today);

	// A new row at the top of both tables.
	SaveSim::FDeputyNames Later = Today;
	Later.Leads.insert(Later.Leads.begin(), "Brand_New");
	Later.Hides.insert(Later.Hides.begin(), "Brand_New");
	FHour Back;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadDeputy(Saved, Later, Back, Problem), "it loads with new rows in the tables: " + Problem);
	EXPECT_TRUE(Back.Hide == Hour.Hide + 1 && Back.Items[1] == Hour.Items[0] && Back.Items[4] == Hour.Items[3] && Back.bWorked[7] && !Back.bWorked[0] && Back.bChecked[1]
		&& !Back.bChecked[0], "the same leads, and the same hiding place");

	// Both tables emptied: the worst a balance change could do.
	EXPECT_TRUE(SaveSim::ReadDeputy(Saved, SaveSim::FDeputyNames{}, Back, Problem), "it still loads: " + Problem);
	EXPECT_TRUE(Back.Hide == -1 && Back.Items[0] == 0 && !Back.bWorked[0] && Back.Shift == 2 && Back.Phase == EPhase::Searching, "with none of them, and the rest as it was");
	FNews News;
	for (int Spot = 0; Spot < Play::Tables().SpotCount; ++Spot)
	{
		Back.SecondsLeft = 600;
		CheckSpot(Back, Play::Tables(), Spot, News);
	}
	EXPECT_TRUE(FinishSearch(Back, Play::Tables(), News) == EResult::Done && News.bOver, "and the hour still ends");
	EXPECT_TRUE(!Back.bFound[static_cast<int>(EFind::Product)], "with nothing hidden anywhere");
}

SIM_TEST("deputy save: talking with no patience left is a damaged hour")
{
	FHour Hour = SimTest::SaveSample::Deputy();
	Hour.Phase = EPhase::Talking;
	Hour.Patience = 0; // play ends the talk before this can happen, so only a damaged file says it
	FHour Back;
	std::string Problem;
	EXPECT_TRUE(!SaveSim::ReadDeputy(SaveSim::WriteDeputy(Hour, Play::Names()), Play::Names(), Back, Problem) && !Problem.empty(), "it isn't loaded");
	Hour.Patience = 1;
	EXPECT_TRUE(SaveSim::ReadDeputy(SaveSim::WriteDeputy(Hour, Play::Names()), Play::Names(), Back, Problem), "one more card to look at is fine: " + Problem);
}

SIM_TEST("deputy save: the hour and its two files are one action, and half of them is no hour")
{
	FHour Hour = Play::Start();
	std::string Log;
	for (int Number = 1; Number <= 5; ++Number)
	{
		Play::Step(Hour, Number, Log);
	}
	SaveSim::FSections Sections;
	for (const SaveSim::FChange& Change : SaveSim::DeputyChanges(Hour, Play::Names()))
	{
		EXPECT_TRUE(!Change.bRemove, "nothing is taken away");
		Sections[Change.Id] = Change.Section;
	}
	EXPECT_TRUE(Sections.size() == 3 && Sections.count({ SaveSim::Section::Deputy, "" }) == 1 && Sections.count({ SaveSim::Section::Case, "Deputy2C" }) == 1
		&& Sections.count({ SaveSim::Section::Case, "Deputy1B" }) == 1, "an hour and a file for each door");
	FHour Back;
	std::string Problem;
	EXPECT_TRUE(SaveSim::LoadDeputy(Sections, Play::Names(), Back, Problem) && Back.Files[0].ItemCount == Hour.Files[0].ItemCount && Back.Files[1].bWorkedByPlayer
		&& Back.Files[0].Minute == Hour.Files[0].Minute, "they come back together: " + Problem);

	// A file is missing, or damaged: nothing is loaded, and what was there stays.
	for (const char* Key : SaveSim::DeputyFileSaveKeys)
	{
		SaveSim::FSections Half = Sections;
		Half.erase({ SaveSim::Section::Case, Key });
		FHour Kept;
		Kept.Shift = 3;
		Problem.clear();
		EXPECT_TRUE(!SaveSim::LoadDeputy(Half, Play::Names(), Kept, Problem) && !Problem.empty() && Kept.Shift == 3 && Kept.Phase == EPhase::NotStarted, std::string("not without ") + Key);
		Half = Sections;
		Half[{ SaveSim::Section::Case, Key }].Payload.resize(3);
		Problem.clear();
		EXPECT_TRUE(!SaveSim::LoadDeputy(Half, Play::Names(), Kept, Problem) && !Problem.empty() && Kept.Shift == 3, std::string("nor with a damaged ") + Key);
	}

	// No hour in the save: nobody has started one. The player's own case file isn't one.
	SaveSim::FSections Old;
	Old[{ SaveSim::Section::Case, "Player1" }] = Sections[{ SaveSim::Section::Case, "Deputy2C" }];
	Back.Shift = 3;
	EXPECT_TRUE(SaveSim::LoadDeputy(Old, Play::Names(), Back, Problem) && Back.Phase == EPhase::NotStarted && Back.Shift == 0, "an older save loads, with no hour in it");
}
