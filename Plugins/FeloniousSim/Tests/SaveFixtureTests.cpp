// Saves made earlier must load forever, and version one's save must stay as it is.
// Run with: bash Tools/test-sim.sh
//
//   - WeekVersion1 is a real save from a played week of version one. Every section in it, and
//     in the other saves in Tests/Fixtures, is read and written again, and must come out byte
//     for byte the same: a later system may add its own section or field, but it may not touch
//     what version one saves.
//   - SaveVersion2 is a save in the second file layout, whose journal says which snapshot it goes
//     on from. The files themselves are pinned to the byte, not only what is in them.
//   - LaterVersion1 holds the first version of every system that came after: the run's seed,
//     plants with genes, gear, the stash, the bank, the case file, the crew and the road. Every value in it must
//     load as written down in its Values.txt.

#include "SaveCoverageLists.h"
#include "SaveSamples.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Saving/BankSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace SaveSim;
using SimTest::FMemoryStorage;

namespace
{
	std::string Fixtures()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/";
	}

	// Opens a fixture as the game would, with its journal if it has one.
	FSections Open(const std::string& Name)
	{
		FMemoryStorage Disk;
		bool bRead = false;
		Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Fixtures() + Name + "/Run.fasave.hex", bRead);
		EXPECT_TRUE(bRead, "the save was found in " + Fixtures() + Name);
		bool bJournal = false;
		const FBytes Journal = SimTest::ReadHexFile(Fixtures() + Name + "/Run.fajournal.hex", bJournal);
		if (bJournal)
		{
			Disk.Files["Run.fajournal"] = Journal;
		}
		FLoadReport Report;
		const FSections Loaded = SimTest::Reopen(Disk, &Report);
		EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), Name + " loads cleanly: " + Report.Problem);
		return Loaded;
	}

	// Reads a section with this Read and writes it with this Write, and compares the bytes.
	template <typename T, typename TRead, typename TWrite>
	std::string WriteBack(const FSection& Section, TRead&& Read, TWrite&& Write)
	{
		T Value{};
		std::string Problem;
		if (!Read(Section, Value, Problem))
		{
			return "doesn't load: " + Problem;
		}
		const FSection Again = Write(Value);
		return Again.Version == Section.Version && Again.Payload == Section.Payload ? "" : "is written differently now";
	}

	// The tables of the day the older saves were made, for the names in them.
	const SimTest::FEconomyData& TablesThen()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(Fixtures() + "EconomyVersion1", "VersionOne");
		return Loaded;
	}

	std::string WriteBackEconomy(const FSections& All)
	{
		const auto Find = [&All](std::uint16_t Type) -> const FSection*
		{
			const auto Found = All.find(FSectionId{ Type, "" });
			return Found != All.end() ? &Found->second : nullptr;
		};
		const FSection* const Regulars = Find(Section::Regulars);
		EconomySim::FEvents Ignored;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(TablesThen().Setup, 0, 1, Ignored);
		std::vector<std::string> Notes;
		std::string Problem;
		if (!ReadEconomy(Find(Section::Money), Find(Section::Orders), Find(Section::Bills), Regulars, TablesThen().Setup, Economy, Notes, Problem) || !Notes.empty())
		{
			return "doesn't load: " + Problem + (Notes.empty() ? "" : Notes[0]);
		}
		const FEconomySave Again = WriteEconomy(Economy, TablesThen().Setup);
		const auto Same = [](const FSection* Before, const FSection& After)
		{
			return Before != nullptr && Before->Version == After.Version && Before->Payload == After.Payload;
		};
		if (Again.bHasRegulars != (Regulars != nullptr) || (Again.bHasRegulars && !Same(Regulars, Again.Regulars)))
		{
			return "writes the regulars differently now";
		}
		return Same(Find(Section::Money), Again.Money) && Same(Find(Section::Orders), Again.Orders) && Same(Find(Section::Bills), Again.Bills)
			? "" : "is written differently now";
	}

	// What is wrong with one section of an older save after reading and writing it, or nothing.
	std::string WriteBackSection(const FSectionId& Id, const FSection& Saved, const FSections& All)
	{
		const std::vector<std::string>& Levels = SimTest::SaveTables().Heat.LevelNames;
		const SkillSim::FData& Skills = SimTest::SaveTables().Skills.Data;
		switch (Id.Type)
		{
		case Section::RunInfo:
			return WriteBack<FRunInfoSave>(Saved, &ReadRunInfo, &WriteRunInfo);
		case Section::Clock:
			return WriteBack<FClockSave>(Saved, &ReadClock, &WriteClock);
		case Section::Plant:
			return WriteBack<FPlantSave>(Saved, &ReadPlant, &WritePlant);
		case Section::Batch:
			return WriteBack<FBatchSave>(Saved, &ReadBatch, &WriteBatch);
		case Section::Product:
			return WriteBack<FProductSave>(Saved, &ReadProduct, &WriteProduct);
		case Section::Supplies:
			return WriteBack<FSuppliesSave>(Saved, &ReadSupplies, &WriteSupplies);
		case Section::Bags:
			return WriteBack<FBagsSave>(Saved, &ReadBags, &WriteBags);
		case Section::Scale:
			return WriteBack<FScaleSave>(Saved, &ReadScale, &WriteScale);
		case Section::Money:
		case Section::Orders:
		case Section::Bills:
		case Section::Regulars:
			return WriteBackEconomy(All);
		case Section::Heat:
			return WriteBack<FHeatSave>(Saved, [&Levels](const FSection& In, FHeatSave& Out, std::string& Problem) { return ReadHeat(In, Levels, Out, Problem); },
				[&Levels](const FHeatSave& In) { return WriteHeat(In, Levels); });
		case Section::Player:
			return WriteBack<FPlayerSave>(Saved, [&Skills](const FSection& In, FPlayerSave& Out, std::string& Problem) { return ReadPlayer(In, Skills, Out, Problem); },
				[&Skills](const FPlayerSave& In) { return WritePlayer(In, Skills); });
		default:
			return "isn't a section version one had";
		}
	}
}

SIM_TEST("save fixtures: every section of the older saves is written again byte for byte the same, so version one's save hasn't changed")
{
	EXPECT_TRUE(TablesThen().Problems.empty(), "the tables of that day load");
	std::set<std::uint16_t> Kinds;
	for (const char* Name : { "WeekVersion1", "SaveVersion1", "SaveVersion2", "ProductVersion1", "HeatVersion1", "PlayerVersion1" })
	{
		const FSections Loaded = Open(Name);
		EXPECT_TRUE(!Loaded.empty(), std::string(Name) + " holds something");
		for (const auto& [Id, Saved] : Loaded)
		{
			Kinds.insert(Id.Type);
			const std::string Wrong = WriteBackSection(Id, Saved, Loaded);
			EXPECT_TRUE(Wrong.empty(), std::string(Name) + ": section " + std::to_string(Id.Type) + " \"" + Id.Key + "\" " + Wrong);
		}
	}
	for (const std::uint16_t Kind : { Section::RunInfo, Section::Clock, Section::Plant, Section::Batch, Section::Product, Section::Supplies, Section::Bags,
		Section::Scale, Section::Money, Section::Orders, Section::Bills, Section::Heat, Section::Player })
	{
		EXPECT_TRUE(Kinds.count(Kind) == 1, "one of them has a section " + std::to_string(Kind));
	}
}

SIM_TEST("save fixtures: a save in the second file layout loads whole, and is still written to the byte while that layout is the newest")
{
	const std::string Folder = Fixtures() + "SaveVersion2/";
	bool bSnapshot = false;
	bool bJournal = false;
	const FBytes Snapshot = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bSnapshot);
	const FBytes Journal = SimTest::ReadHexFile(Folder + "Run.fajournal.hex", bJournal);
	EXPECT_TRUE(bSnapshot && bJournal, "the fixture files were found in " + Folder);

	FMemoryStorage Disk;
	Disk.Files["Run.fasave"] = Snapshot;
	Disk.Files["Run.fajournal"] = Journal;
	FLoadReport Report;
	const FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty() && Report.ChangesLost == 0, "it loads cleanly: " + Report.Problem);
	EXPECT_TRUE(Report.JournalRecordsApplied == 3 && Report.SnapshotSequence == 10 && Report.LastSequence == 13, "with three changes from its journal");
	EXPECT_TRUE(Loaded.size() == 4 && Loaded.count(FSectionId{ Section::Batch, "Tray2" }) == 0, "and the tray its journal deleted stays deleted");

	std::string Problem;
	FRunInfoSave Info;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::RunInfo, "" }) == 1 && ReadRunInfo(Loaded.at(FSectionId{ Section::RunInfo, "" }), Info, Problem) && Info.GameRulesRow == "VersionOne"
		&& Info.SavedByBuild == "fixture-2", "run info: " + Problem);
	FClockSave Clock;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Clock, "" }) == 1 && ReadClock(Loaded.at(FSectionId{ Section::Clock, "" }), Clock, Problem) && Clock.GameMinutes == 4985,
		"the clock reads 11:05 on day 4: " + Problem);
	FPlantSave Pot;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Plant, "Pot1" }) == 1 && ReadPlant(Loaded.at(FSectionId{ Section::Plant, "Pot1" }), Pot, Problem) && Pot.LampHeightAboveSoilCm == 70.f
		&& Pot.Plant.AgeHours == 820.f && Pot.Plant.Water == 0.427832842f, "the lamp is at 70 cm over the plant it was over: " + Problem);
	FBatchSave Tray;
	EXPECT_TRUE(Loaded.count(FSectionId{ Section::Batch, "Tray1" }) == 1 && ReadBatch(Loaded.at(FSectionId{ Section::Batch, "Tray1" }), Tray, Problem) && Tray.Batch.DryGrams == 4.47027349f,
		"and the buds on the tray weigh what they did: " + Problem);

	// The files byte for byte. A layout that changes without a new number would load as damage in
	// every game that has the old one, so this fails first: raise FileFormatVersion, keep reading
	// layout 2, and let this part be about the layout that was the newest then.
	FSections Sections;
	std::uint64_t Sequence = 0;
	EXPECT_TRUE(DecodeSnapshot(Snapshot, Sections, Sequence) == EDecode::Ok && Sequence == 10, "the snapshot is read");
	if (FileFormatVersion == 2)
	{
		EXPECT_TRUE(EncodeSnapshot(Sections, Sequence) == Snapshot, "the snapshot is written the same");
		const auto Put = [&Loaded](std::uint16_t Type, const std::string& Key) { return FChange{ { Type, Key }, false, Loaded.at(FSectionId{ Type, Key }) }; };
		FClockSave Hour;
		Hour.GameMinutes = 4925;
		FBytes Again = EncodeJournalHeader(SnapshotMark(Snapshot));
		for (const FBytes& Record : { EncodeJournalRecord(11, { FChange{ { Section::Clock, "" }, false, WriteClock(Hour) } }),
			EncodeJournalRecord(12, { Put(Section::Plant, "Pot1"), Put(Section::Clock, "") }), EncodeJournalRecord(13, { FChange{ { Section::Batch, "Tray2" }, true, {} } }) })
		{
			Again.insert(Again.end(), Record.begin(), Record.end());
		}
		EXPECT_TRUE(Again == Journal, "and so is the journal, from its mark to its last change");
	}
}

SIM_TEST("save fixtures: the save in LaterVersion1 loads with every value it was made with")
{
	const std::string Folder = Fixtures() + "LaterVersion1/";
	const FSections Loaded = Open("LaterVersion1");

	// The names in the tables on the day it was made, so a table that changes can't break the test.
	LaunderingSim::FSetup Fronts;
	Fronts.FrontTypes.resize(1);
	Fronts.FrontTypes[0].Name = "Laundromat";
	const std::vector<std::string> Hires = { "Nobody", "Hire1", "Hire2", "Hire3" };
	const FRoadNames Road = { { "Bike", "UsedCar" }, { "Customer1", "Customer2" } };
	SkillSim::FData Skills;
	Skills.Sources.resize(1);
	Skills.Sources[0].Name = "Hort_Water";

	std::map<std::string, std::vector<std::string>> Got;
	const auto Take = [&](const char* Name, std::uint16_t Kind, const char* Key, auto Value, auto&& Read)
	{
		const auto Found = Loaded.find(FSectionId{ Kind, Key });
		std::string Problem;
		const bool bRead = Found != Loaded.end() && Read(Found->second, Value, Problem);
		EXPECT_TRUE(bRead, std::string(Name) + " loads: " + Problem);
		Got[Name] = bRead ? SimTest::InWords(Value) : std::vector<std::string>();
	};
	Take("RunInfo", Section::RunInfo, "", FRunInfoSave(), &ReadRunInfo);
	Take("Pot", Section::Plant, "Pot1", FPlantSave(), &ReadPlant);
	const std::vector<std::string>& Pot = Got["Pot"];
	EXPECT_TRUE(std::find(Pot.begin(), Pot.end(), "Genes.Evenness = 0.75") != Pot.end(),
		"that plant was saved before Evenness, so its lot is as even as its strains are stable");
	Take("Scale", Section::Scale, "Scale1", FScaleSave(), &ReadScale);
	Take("Bricks", Section::Bricks, "", CashSim::FBricks(), &ReadBricks);
	Take("Player", Section::Player, "Player1", FPlayerSave(), [&Skills](const FSection& In, FPlayerSave& Out, std::string& Problem) { return ReadPlayer(In, Skills, Out, Problem); });
	Take("Gear", Section::Gear, DemoHomeSaveKey, FHomeGearSave(), &ReadHomeGear);
	Take("Stash", Section::Stash, FloorStashSaveKey, FStashSave(), &ReadStash);
	const std::vector<std::string>& Stash = Got["Stash"];
	EXPECT_TRUE(!Stash.empty() && std::none_of(Stash.begin(), Stash.end(), [](const std::string& Words) { return Words.starts_with("Stash.Aged"); }), "that stash was saved before one could be aged, so nobody has aged it");
	Take("Bank", Section::Bank, "Player1", LaunderingSim::FMoney(), [&Fronts](const FSection& In, LaunderingSim::FMoney& Out, std::string& Problem)
	{
		return ReadBank(In, Fronts, Out, Problem);
	});
	Take("Case", Section::Case, "Player1", CaseSim::FCase(), &ReadCase);
	Take("Crew", Section::Crew, "", CrewSim::FCrew(), [&Hires](const FSection& In, CrewSim::FCrew& Out, std::string& Problem) { return ReadCrew(In, Hires, Out, Problem); });
	Take("Road", Section::Road, "", RoadSim::FRoad(), [&Road](const FSection& In, RoadSim::FRoad& Out, std::string& Problem) { return ReadRoad(In, Road, Out, Problem); });

	// Values.txt has a line "Crew: Workers[0].Loyalty = 55.5" for each value. A value a later
	// version adds has no line there, and starts as it would in a new game.
	std::ifstream Expected(Folder + "Values.txt");
	std::map<std::string, std::set<std::string>> Lines;
	std::string Line;
	int Checked = 0;
	while (std::getline(Expected, Line))
	{
		const std::size_t Colon = Line.find(": ");
		if (Line.empty() || Colon == std::string::npos)
		{
			continue;
		}
		const std::string Name = Line.substr(0, Colon);
		const std::string Value = Line.substr(Colon + 2);
		Lines[Name].insert(Value);
		const std::vector<std::string>& Now = Got[Name];
		EXPECT_TRUE(std::find(Now.begin(), Now.end(), Value) != Now.end(), Name + " was saved with " + Value + ", and loads differently now");
		++Checked;
	}
	EXPECT_TRUE(Checked > 300 && Lines.size() == Got.size(), "Values.txt lists every section's values: " + std::to_string(Checked));
}
