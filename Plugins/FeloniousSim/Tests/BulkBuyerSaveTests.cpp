// Automated tests for saving and loading Val, who buys the extra (section 36).
// Run them with: bash Tools/test-sim.sh
//
// That every value of her comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - months of her Saturdays end the same with the game closed at every state she can be in;
//   - a save from before her has her due on the next Saturday, the same every time it's opened;
//   - switched off, the save is as it was before her;
//   - numbers that would break her are refused;
//   - the frozen save in Fixtures/BulkBuyerVersion1 loads with the values it was made with.

#include "SaveCoverageLists.h"
#include "SaveFixtureMaker.h"
#include "SavePlays.h"
#include "SaveSystems/BulkBuyers.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Saving/BulkBuyerSaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace SaveSim;
using BulkBuyerSim::EPhase;
using BulkBuyerSim::FBuyer;
using Play = SimTest::SaveSystem::BulkBuyers;

namespace
{
	bool Reload(const FBuyer& In, FBuyer& Out)
	{
		std::string Problem;
		return ReadBulkBuyer(WriteBulkBuyer(In), Out, Problem);
	}

	// A real save from a played week of version one, from before there was anybody like her.
	FSections OldSave()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		const std::string Folder = std::string(FromEnvironment ? FromEnvironment : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/WeekVersion1/";
		SimTest::FMemoryStorage Disk;
		bool bRead = false;
		Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bRead);
		bool bJournal = false;
		const FBytes Journal = SimTest::ReadHexFile(Folder + "Run.fajournal.hex", bJournal);
		if (bJournal)
		{
			Disk.Files["Run.fajournal"] = Journal;
		}
		FLoadReport Report;
		const FSections Loaded = SimTest::Reopen(Disk, &Report);
		EXPECT_TRUE(bRead && Report.bLoaded && !Loaded.empty(), "the old save opens");
		return Loaded;
	}
}

SIM_TEST("bulk buyer save: months of Saturdays end the same with the game closed after every 1, 3 or 7 things")
{
	const int Steps = 4000;
	for (const int Every : { 1, 3, 7 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Play::Start(), Steps, Every, &Play::Step, &Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + " things: " + Different);
	}

	// The months were worth comparing: she was saved in every state, sold to, and turned away.
	FBuyer Save = Play::Start();
	std::set<EPhase> Saved;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Save, Number, All);
		Saved.insert(Save.Phase);
	}
	EXPECT_TRUE(Saved.size() == 4, "idle, texted, told yes and at the door");
	EXPECT_TRUE(All.find("lid 0") != std::string::npos && Save.LastDay > 0, "she bought");
	EXPECT_TRUE(All.find("lid " + std::to_string(static_cast<int>(BulkBuyerSim::EResult::RegularFirst))) != std::string::npos, "and waited for a regular");

	// And the check can tell: a save that forgot her stream would move her next Saturday.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Play::Start(), Steps, 3, &Play::Step, [](const FBuyer& In, FBuyer& Out)
	{
		Out = In;
		Out.RandomState = 1;
		return true;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that lost her dice would be noticed");
}

SIM_TEST("bulk buyer save: a save from before her has her due next Saturday, the same every time it's opened")
{
	const FSections Old = OldSave();
	EXPECT_TRUE(Old.count({ Section::BulkBuyer, "" }) == 0, "it has no section of hers");
	FRunInfoSave Info;
	FClockSave Clock;
	std::string Problem;
	const auto Run = Old.find({ Section::RunInfo, "" });
	const auto Time = Old.find({ Section::Clock, "" });
	EXPECT_TRUE(Run != Old.end() && ReadRunInfo(Run->second, Info, Problem), "its run info");
	EXPECT_TRUE(Time != Old.end() && ReadClock(Time->second, Clock, Problem), "and its clock");
	if (Run == Old.end() || Time == Old.end())
	{
		return;
	}

	FBuyer First;
	FBuyer Second;
	EXPECT_TRUE(LoadBulkBuyer(Old, Play::Tables(), Play::Setup().Rules, Info.Seed, Clock.GameMinutes, First, Problem), "loads");
	EXPECT_TRUE(LoadBulkBuyer(Old, Play::Tables(), Play::Setup().Rules, Info.Seed, Clock.GameMinutes, Second, Problem), "and again");
	EXPECT_TRUE(First.TextMinute == Second.TextMinute && First.VisitMinute == Second.VisitMinute && First.RandomState == Second.RandomState, "the same game");
	const int Day = EconomySim::DayOf(First.TextMinute);
	EXPECT_TRUE(EconomySim::WeekdayOf(Play::Setup().Rules, Day) == EconomySim::EWeekday::Saturday && First.TextMinute >= Clock.GameMinutes
		&& First.TextMinute < Clock.GameMinutes + 8 * MinutesPerDay, "the next Saturday: day " + std::to_string(Day));
	EXPECT_TRUE(First.Phase == EPhase::Idle && First.LastDay == 0, "nothing sold or asked yet");

	// Another run's seed gives her other minutes.
	FBuyer Other;
	EXPECT_TRUE(LoadBulkBuyer(Old, Play::Tables(), Play::Setup().Rules, Info.Seed + 1, Clock.GameMinutes, Other, Problem), "loads");
	EXPECT_TRUE(Other.RandomState != First.RandomState, "from the run's own seed");
}

SIM_TEST("bulk buyer save: switched off, she is left out of the save")
{
	const BulkBuyerSim::FData Off = SimTest::LoadBulkBuyerData(SimTest::DataFolder(), "GrowersCut").Data;
	FSections Sections = OldSave();
	const std::size_t Before = Sections.size();
	FBuyer Buyer;
	std::string Problem;
	EXPECT_TRUE(!Off.bEnabled && LoadBulkBuyer(Sections, Off, Play::Setup().Rules, 5, 8 * 60, Buyer, Problem) && Buyer.RandomState == 0
		&& Buyer.TextMinute == 0, "no dice");
	KeepBulkBuyer(Sections, Off, Buyer);
	EXPECT_TRUE(Sections.size() == Before, "nothing written");

	KeepBulkBuyer(Sections, Play::Tables(), Play::Example());
	EXPECT_TRUE(Sections.size() == Before + 1 && Sections.count({ 36, "" }) == 1, "switched on, section 36");
	EXPECT_TRUE(CurrentVersionOf(36) == BulkBuyerVersion && CheckVersions(Sections, Problem), "that this game knows");
	EXPECT_TRUE(LoadBulkBuyer(Sections, Play::Tables(), Play::Setup().Rules, 5, 8 * 60, Buyer, Problem) && Buyer.TextMinute == Play::Example().TextMinute
		&& Buyer.RandomState == Play::Example().RandomState, "read back, not rolled again");
}

SIM_TEST("bulk buyer save: numbers that would break her are refused, and what was loaded stays")
{
	const auto Refused = [](const std::string& What, const FSection& Broken)
	{
		FBuyer Out = Play::Example();
		std::string Why;
		EXPECT_TRUE(!ReadBulkBuyer(Broken, Out, Why) && !Why.empty() && Out.TextMinute == Play::Example().TextMinute && Out.Phase == Play::Example().Phase,
			What + " is refused");
		FSections Sections;
		Sections[{ Section::BulkBuyer, "" }] = Broken;
		EXPECT_TRUE(!LoadBulkBuyer(Sections, Play::Tables(), Play::Setup().Rules, 5, 8 * 60, Out, Why), What + " isn't replaced by a new one");
	};
	const auto With = [](auto Change)
	{
		FBuyer Buyer = Play::Example();
		Change(Buyer);
		return WriteBulkBuyer(Buyer);
	};
	Refused("a state she can't be in", With([](FBuyer& Buyer) { Buyer.Phase = static_cast<EPhase>(4); }));
	Refused("a text before the run began", With([](FBuyer& Buyer) { Buyer.TextMinute = -1; }));
	Refused("a knock past the end of time", With([](FBuyer& Buyer) { Buyer.VisitMinute = std::numeric_limits<std::int64_t>::max(); }));
	Refused("less than no grams", With([](FBuyer& Buyer) { Buyer.LastGrams = -1.f; }));
	Refused("grams that are no number", With([](FBuyer& Buyer) { Buyer.LastGrams = std::numeric_limits<float>::quiet_NaN(); }));
	Refused("a day before the first", With([](FBuyer& Buyer) { Buyer.LastDay = -1; }));
	for (const std::uint16_t Field : { 1, 2, 3, 7 })
	{
		FSection Lost = WriteBulkBuyer(Play::Example());
		Lost.Payload = SimTest::WithoutField(Lost.Payload, { Field });
		Refused("a save that lost value " + std::to_string(Field), Lost);
	}
	FSection Cut = WriteBulkBuyer(Play::Example());
	Cut.Payload.resize(Cut.Payload.size() - 3);
	Refused("a section cut short", Cut);
	Refused("an empty section", FSection{ BulkBuyerVersion, {} });
	FSection Newer = WriteBulkBuyer(Play::Example());
	Newer.Version = BulkBuyerVersion + 1;
	Refused("a newer version of the game", Newer);
}

SIM_TEST("bulk buyer save: the save in BulkBuyerVersion1 loads with the values it was made with")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const std::string Folder = std::string(Root != nullptr ? Root : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/BulkBuyerVersion1/";
	SimTest::MakeFrozenSave(Folder, [] // only with SAVE_FIXTURE=add and no file there yet
	{
		FSections Sections;
		Sections[{ Section::BulkBuyer, "" }] = WriteBulkBuyer(Play::Example());
		return Sections;
	});

	SimTest::FMemoryStorage Disk;
	bool bFound = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bFound);
	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(bFound && Report.bLoaded && Report.Problem.empty() && Report.Notes.empty() && Loaded.size() == 1, "it loads cleanly: " + Report.Problem);
	if (Loaded.size() != 1)
	{
		return;
	}
	FBuyer Her;
	std::string Problem;
	EXPECT_TRUE(ReadBulkBuyer(Loaded.at({ Section::BulkBuyer, "" }), Her, Problem), "her section loads: " + Problem);
	EXPECT_TRUE(Her.Phase == EPhase::AtDoor && Her.TextMinute == 12345 && Her.VisitMinute == 19680 && Her.LeaveMinute == 19800 && Her.LastDay == 6,
		"she is at the door, and bought on day 6");

	// And every value, against the list frozen with the save. A value added later has no line there.
	const std::map<std::string, std::vector<std::string>> Got = { { "Buyer", SimTest::InWords(Her) } };
	SimTest::MakeFrozenValues(Folder, Got);
	std::ifstream Frozen(Folder + "Values.txt");
	int Checked = 0;
	for (std::string Line; std::getline(Frozen, Line); ++Checked)
	{
		const std::size_t Colon = Line.find(": ");
		const auto Now = Got.find(Line.substr(0, Colon));
		EXPECT_TRUE(Colon != std::string::npos && Now != Got.end() && std::find(Now->second.begin(), Now->second.end(), Line.substr(Colon + 2)) != Now->second.end(),
			"it was saved with " + Line + ", and loads differently now");
	}
	EXPECT_TRUE(Checked == 7, "Values.txt still has all of its 7 lines (the list is frozen with the save): " + std::to_string(Checked));
}
