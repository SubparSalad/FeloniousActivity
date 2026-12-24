// Saves made earlier must load forever, and version one's save must stay as it is.
// Run with: bash Tools/test-sim.sh
//
//   - WeekVersion1 is a real save from a played week of version one. Every section in it, and
//     in the other saves in Tests/Fixtures (every folder with a Run.fasave.hex is found by
//     itself), is read and written again, and must come out byte for byte the same: a later
//     system may add its own section or field, but it may not touch what an older save holds.
//     The few sections that already differ are named in WrittenDifferentlySinceItWasFrozen.
//   - SaveVersion2 is a save in the second file layout, whose journal says which snapshot it goes
//     on from. The files themselves are pinned to the byte, not only what is in them.
//   - LaterVersion1 holds the first version of every system that came after: the run's seed,
//     plants with genes, gear, the stash, the bank, the case file, the crew and the road. Every value in it must
//     load as written down in its Values.txt.
//   - LaterSystemsVersion1 holds the eight kinds that had no frozen save: pre-rolls, regulars,
//     custody, rivals, property, fronts, the investigator and the deputy.

#include "SaveCoverageLists.h"
#include "SaveExamples.h"
#include "SaveFixtureMaker.h"
#include "SaveSamples.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Saving/BankSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/CustodySaveSections.h"
#include "Saving/DeputySaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/FrontSaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/InvestigatorSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/PreRollSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/PropertySaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <type_traits>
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
		switch (Id.Type)
		{
		case Section::Money:
		case Section::Orders:
		case Section::Bills:
			return WriteBackEconomy(All);
		case Section::Regulars:
			// With the rest of selling beside it, as the game reads it, or else by itself.
			return All.count(FSectionId{ Section::Money, "" }) == 1 ? WriteBackEconomy(All) : WriteBack<FRegularsSave>(Saved, &ReadRegulars, &WriteRegulars);
		default:
			break;
		}
		// Every other kind is on the list the save tests share (SaveExamples.h), with the game's own
		// reader and writer, so a new system with a file in Tests/SaveSystems/ needs no line here.
		std::string Wrong = "is a kind of section that is on none of the save lists (SaveExamples.h)";
		SimTest::EverySection([&](const auto&, std::uint16_t Kind, const auto& Sample, auto&& Write, auto&& Read)
		{
			if (Kind == Id.Type)
			{
				Wrong = WriteBack<std::remove_cvref_t<decltype(Sample)>>(Saved, Read, Write);
			}
		});
		return Wrong;
	}

	// The only sections that don't come out as they went in, all in one save, which was checked
	// value by value instead (the LaterVersion1 test below). Since it was made, the game writes more
	// in the plant, the stash, the bank and the case file; and its crew and road use made-up names
	// for hires, cars and customers, which today's tables don't have. A new frozen save doesn't
	// belong on this list: if it is written differently, the change to the save code is the problem.
	bool WrittenDifferentlySinceItWasFrozen(const std::string& Folder, std::uint16_t Kind)
	{
		return Folder == "LaterVersion1" && (Kind == Section::Plant || Kind == Section::Stash || Kind == Section::Bank || Kind == Section::Case
			|| Kind == Section::Crew || Kind == Section::Road);
	}

	// Holds what a frozen save loads with (Got: for each section, its values in words) against the
	// list written the day it was frozen. Values.txt has a line "Crew: Workers[0].Loyalty = 55.5"
	// for each value. A value a later version adds has no line there, and starts as it would in a
	// new game. Returns how many lines were checked.
	int CheckAgainstValues(const std::string& Folder, std::map<std::string, std::vector<std::string>>& Got)
	{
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
		EXPECT_TRUE(Lines.size() == Got.size(), "Values.txt lists every section: " + std::to_string(Lines.size()) + " of " + std::to_string(Got.size()));
		return Checked;
	}

	// Every folder in Tests/Fixtures that holds a frozen save, so a new one needs no line in a test.
	// The other folders there, such as SaveRanges, hold lists and tables and have no Run.fasave.hex.
	std::vector<std::string> FrozenSaves()
	{
		std::vector<std::string> Names;
		for (const std::filesystem::directory_entry& Entry : std::filesystem::directory_iterator(Fixtures()))
		{
			if (std::filesystem::exists(Entry.path() / "Run.fasave.hex"))
			{
				Names.push_back(Entry.path().filename().string());
			}
		}
		std::sort(Names.begin(), Names.end());
		return Names;
	}
}

SIM_TEST("save fixtures: every section of the older saves is written again byte for byte the same, so version one's save hasn't changed")
{
	EXPECT_TRUE(TablesThen().Problems.empty(), "the tables of that day load");
	std::set<std::uint16_t> Kinds;
	const std::vector<std::string> Found = FrozenSaves();
	// The first saves that were frozen can't quietly go: a folder that was lost or renamed stops here.
	for (const char* Name : { "WeekVersion1", "SaveVersion1", "SaveVersion2", "ProductVersion1", "HeatVersion1", "PlayerVersion1" })
	{
		EXPECT_TRUE(std::find(Found.begin(), Found.end(), Name) != Found.end(), std::string(Name) + " is still there");
	}
	for (const std::string& Name : Found)
	{
		const FSections Loaded = Open(Name);
		EXPECT_TRUE(!Loaded.empty(), Name + " holds something");
		for (const auto& [Id, Saved] : Loaded)
		{
			if (WrittenDifferentlySinceItWasFrozen(Name, Id.Type))
			{
				continue;
			}
			Kinds.insert(Id.Type);
			const std::string Wrong = WriteBackSection(Id, Saved, Loaded);
			EXPECT_TRUE(Wrong.empty(), Name + ": section " + std::to_string(Id.Type) + " \"" + Id.Key + "\" " + Wrong);
		}
	}
	for (const std::uint16_t Kind : { Section::RunInfo, Section::Clock, Section::Plant, Section::Batch, Section::Product, Section::Supplies, Section::Bags,
		Section::Scale, Section::Money, Section::Orders, Section::Bills, Section::Heat, Section::Player, Section::PreRolls, Section::Regulars, Section::Custody,
		Section::Rivals, Section::Property, Section::Fronts, Section::Investigator, Section::Deputy })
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

	const int Checked = CheckAgainstValues(Folder, Got);
	EXPECT_TRUE(Checked > 300, "Values.txt lists every section's values: " + std::to_string(Checked));
}

SIM_TEST("save fixtures: the save in LaterSystemsVersion1 loads with the values it was made with")
{
	// Writes the file only with SAVE_FIXTURE=add and only if it isn't there (SaveFixtureMaker.h).
	SimTest::MakeFrozenSave(Fixtures() + "LaterSystemsVersion1/", &SimTest::LaterSystemsSections);
	const FSections Loaded = Open("LaterSystemsVersion1");
	EXPECT_TRUE(Loaded.size() == 8, "it holds eight sections");

	// The names in the tables on the day it was made, so a table that changes can't break the test.
	// A value that points at a table row is checked by its place in these lists.
	const FCustodyNames Rows = {
		{ "PublicDefender", "Bondsman", "Kai", "Mom", "Nadia", "Lenny", "Plumber", "Pruitt", "WrongNumber", "Friend", "Manager" },
		{ "PayInFull", "Bondsman", "Supervised", "WaitInside", "FriendsPay", "FamilyPays", "CrewPays" },
		{ "OddJob", "AskForALetter", "EveningClass", "HelpOut", "CourtClothes", "WriteAStatement", "SeizureHearing", "RentPaid", "SteadyWork", "NoStrikes", "Strike",
			"CaughtLying", "SeenAgain" },
		{ "PublicDefender", "Retained", "Yourself" },
		{ "Dropped", "FirstOffender", "TimeServed", "Fine", "Probation", "CountyWeekend", "HouseArrest", "CountyTen", "CountyThirty", "PrisonTwo", "PrisonFive",
			"PrisonEight", "PrisonFifteen" },
		{ "HomeAgain", "NewsTravels", "DoreenKnows", "TheOffer", "OneBox", "RulingsCall", "LastNight", "CourtDay", "DetectiveSaysHi", "WrongFile", "OnTheList",
			"BriefFame" }
	};
	const FRivalNames Streets = {
		{ "Kilnside_Halcyon", "Kilnside_Brickyard", "Calder_Laundry", "Calder_Market", "Calder_Terrace", "Calder_Green", "Calder_Towers", "Calder_Yard" },
		{ "Lenny", "Kai", "Nadia", "Stranger", "Referral", "Undercover" }
	};
	const std::vector<std::string> Places = { "Halcyon_4B", "Calder_House", "Calder_Laundromat", "Ropewalk_LockUp", "Ropewalk_GrowHouse", "Kilnside_StashHouse",
		"Pellmoor_Bungalow", "Ropewalk_Warehouse", "Calder_FoodPitch", "Calder_NailSalon", "Kilnside_CornerStore", "Calder_Bar", "Ropewalk_Garage", "Quarry_CarWash",
		"Quarry_CarLot", "Exchange_HalfwayRoom", "Exchange_Flat", "Ropewalk_BoatShed", "Harrow_Farm" };
	const FFrontNames Businesses = {
		{ "Drain", "CoinSlot", "Belt", "Latch", "Hose" },
		{ "OddSock", "Ring", "CleanTwenty", "RunnyTwenty", "Teeth", "Harmonica", "HouseKey", "Letter", "PressersTicket", "Photo", "Marble", "Badge" },
		{ "Ordinary", "BoilerOut", "StomachBug", "StreetFair", "NewTerm", "Rain", "Heatwave", "StreetWorks", "HolidayWeek", "Payday" },
		{ "Hours_Late", "Hours_Early", "Machines_All", "Machines_Turns", "Soap_Pile", "Soap_Smell", "Chairs_Quiet", "Chairs_Why", "Lorna_Good", "Lorna_Count",
			"Lorna_Fixed" },
		{ "Polisher", "Sign", "ChangeMachine", "DropOffShelf", "CardReader" }
	};
	const FDeputyNames Leads = {
		{ "Tip_2C", "Tip_1B", "NightNote", "Bin", "Neighbor_2D", "Doreen_4A", "Knock_1B", "Brewer_1B", "Knock_2C", "Lie_2C" },
		{ "Cereal", "Boards", "Bed", "Bath" }
	};

	// One section, read by the game's own reader.
	const auto Take = [&Loaded](std::uint16_t Kind, const char* Key, auto& Out, auto&& Read)
	{
		const auto Found = Loaded.find(FSectionId{ Kind, Key });
		std::string Problem;
		const bool bRead = Found != Loaded.end() && Read(Found->second, Out, Problem);
		EXPECT_TRUE(bRead, "section " + std::to_string(Kind) + " loads: " + Problem);
		return bRead;
	};

	PreRollSim::FPile Pile;
	if (Take(Section::PreRolls, "Drawer", Pile, &ReadPreRolls))
	{
		EXPECT_TRUE(Pile.Count == 11 && Pile.Safety == 62.5f, "eleven pre-rolls in the drawer, not all of them clean");
	}

	FRegularsSave Regulars;
	if (Take(Section::Regulars, "", Regulars, &ReadRegulars))
	{
		EXPECT_TRUE(Regulars.RandomState == 11562461410679941064ull && Regulars.Regulars.size() == 6, "six regulars and their random stream");
		if (Regulars.Regulars.size() == 6)
		{
			const EconomySim::FRegular& Lenny = Regulars.Regulars[0].Regular;
			EXPECT_TRUE(Regulars.Regulars[0].CustomerRow == "Lenny" && Lenny.Trust == 61.5 && Lenny.bHasBought && Lenny.LastPaidPerGram == 1025.5 && Lenny.Owed == 3500,
				"what Lenny paid and owes");
			EXPECT_TRUE(Lenny.Memories.size() == 2 && Lenny.Memories[0].Event == EconomySim::ETrustEvent::LightBag && Lenny.Memories[0].Minute == 13440
				&& Lenny.Memories[0].Strength == 6.5 && Lenny.Memories[0].Detail == 3.2f && Lenny.Memories[0].LastSaidInTextDay == 11
				&& Lenny.Memories[0].LastSaidAtDoorDay == 10 && Lenny.Memories[1].Event == EconomySim::ETrustEvent::OnTime && Lenny.Memories[1].Strength == 2.5,
				"the light bag and the time you were on time");
			EXPECT_TRUE(Regulars.Regulars[1].CustomerRow == "Kai" && Regulars.Regulars[1].Regular.Trust == 55 && Regulars.Regulars[5].CustomerRow == "Undercover"
				&& Regulars.Regulars[5].Regular.Trust == 30, "and the others");
		}
	}

	CustodySim::FCustody Custody;
	if (Take(Section::Custody, "Player1", Custody, [&Rows](const FSection& In, CustodySim::FCustody& Out, std::string& Problem) { return ReadCustody(In, Rows, Out, Problem); }))
	{
		EXPECT_TRUE(Custody.Minute == 16440 && Custody.RandomState == 909090 && Custody.Phase == CustodySim::EPhase::OnBail && Custody.Convictions == 1
			&& Custody.bEverMissedCourt && Custody.Lawyer == 1, "out on bail, with a lawyer");
		EXPECT_TRUE(Custody.Docket.CaseNumber == 2 && Custody.Docket.ChargesBail == 1500000 && Custody.Docket.Bail == 1200000 && Custody.Docket.Paid == 60000
			&& Custody.Docket.StillToPay == 60000 && Custody.Docket.CourtDay == 16 && Custody.Docket.Route == 1 && Custody.Docket.WorkDone[0] == 3
			&& Custody.Docket.WorkDone[2] == 1 && Custody.Docket.SmallEvent[4] == 7 && Custody.Docket.SmallEventDay[5] == 7, "the case waiting for court");
		EXPECT_TRUE(Custody.Terms.Days == 7 && Custody.Terms.Strikes == 1 && Custody.Terms.CallAt == 16740 && Custody.Terms.VisitAt == 17940
			&& Custody.Sentence == 2 && Custody.InsideUntil == 25440 && Custody.FineOwed == 45000 && Custody.FinePaid == 5000 && Custody.FineDueAt == 20440,
			"the rules of release, the sentence and the fine");
	}

	RivalSim::FRivals Rivals;
	if (Take(Section::Rivals, "", Rivals, [&Streets](const FSection& In, RivalSim::FRivals& Out, std::string& Problem) { return ReadRivals(In, Streets, Out, Problem); }))
	{
		EXPECT_TRUE(Rivals.Minute == 16440 && Rivals.RandomState == 27182818 && Rivals.Cash == 512500 && Rivals.Grudge == 41.5f && Rivals.Respect == 12.25f
			&& Rivals.Reliability == 0.8125f && Rivals.Price == 1.125f && Rivals.DaysSelling == 9, "the crew's money and what they think of you");
		EXPECT_TRUE(Rivals.Blocks.size() == 2 && Rivals.Blocks[0].Row == 1 && Rivals.Blocks[0].Yours == 0.3125f && Rivals.Blocks[0].Theirs == 0.25f
			&& Rivals.Blocks[0].SoldToday == 12000 && Rivals.Blocks[1].Row == 0 && Rivals.Blocks[1].Theirs == 0.5f, "two blocks");
		EXPECT_TRUE(Rivals.Ties.size() == 2 && Rivals.Ties[0].Customer == 1 && Rivals.Ties[0].Strikes == 1 && Rivals.Ties[0].LastStrike == 13440
			&& Rivals.Ties[1].Customer == 2 && Rivals.Ties[1].DaysAway == 6, "two customers they're after");
		EXPECT_TRUE(Rivals.Pending.Move == RivalSim::EMove::LeanOnRegular && Rivals.Pending.At == 17880 && Rivals.Deal.bOn && Rivals.Deal.DaysKept == 10
			&& Rivals.Deal.DaysLeft == 18 && Rivals.LastSitDown == 7 && Rivals.bOffered, "their next move and the deal");
	}

	PropertySim::FProperty Property;
	if (Take(Section::Property, "", Property, [&Places](const FSection& In, PropertySim::FProperty& Out, std::string& Problem) { return ReadProperty(In, Places, Out, Problem); }))
	{
		EXPECT_TRUE(Property.Minute == 16440 && Property.Home == 1 && Property.InsideUntilDay == 4 && Property.PayThisWeek == 41000 && Property.ProvenPay.size() == 3
			&& Property.ProvenPay[0] == 88000 && Property.ProvenPay[2] == 91234, "home and proven pay");
		EXPECT_TRUE(Property.Places.size() == 3 && Property.Places[0].Row == 0 && Property.Places[0].Hold == PropertySim::EHold::Rented
			&& Property.Places[2].Row == 3 && Property.Places[2].NotBeforeDay == 52, "the studio and the lost lock-up");
		if (Property.Places.size() == 3)
		{
			const PropertySim::FPlace& House = Property.Places[1];
			EXPECT_TRUE(House.Row == 1 && House.Hold == PropertySim::EHold::Owned && House.Deposit == 5000 && House.bHoles && House.Searches == 1
				&& House.NextBillDay == 15 && House.Owed == 24212 && House.OutDay == 64 && House.LoanLeft == 11183250 && House.LoanPerWeek == 17190
				&& House.bStreetMoney, "the mortgaged house and what is owed on it");
		}
	}

	FrontSim::FFronts Fronts;
	if (Take(Section::Fronts, "Player1", Fronts, [&Businesses](const FSection& In, FrontSim::FFronts& Out, std::string& Problem) { return ReadFronts(In, Businesses, Out, Problem); }))
	{
		EXPECT_TRUE(Fronts.Minute == 16440 && Fronts.AwayUntilDay == 14 && Fronts.RandomState == 0xFEDCBA9876543210ull && Fronts.Shops.size() == 1, "one shop");
		if (Fronts.Shops.size() == 1)
		{
			const FrontSim::FShop& Shop = Fronts.Shops[0];
			EXPECT_TRUE(Shop.Front == 1 && Shop.WordPercent == 71.25f && Shop.Care == 82.5f && Shop.Served == 88 && Shop.TurnedAway == 5 && Shop.CareSum == 361.5
				&& Shop.WrittenIn == 41000 && Shop.WaitingCents == 23400, "the shop's week");
			EXPECT_TRUE(Shop.Broken.size() == 2 && Shop.Broken[0].Machine == 3 && Shop.Broken[0].bOld && Shop.Broken[1].Machine == 17 && Shop.Broken[1].Fault == 2
				&& Shop.Broken[1].FixedOn == 14 && Shop.News == 1 && Shop.NextNews == 2 && Shop.FindsSeen == 0b1011 && Shop.FindsHeld == 0b0010,
				"the dead machines, the news and the finds");
			EXPECT_TRUE(Shop.Visit.Step == FrontSim::EVisitStep::Here && Shop.Visit.Day == 12 && Shop.Visit.Asked.size() == 2 && Shop.Visit.Asked[0].Question == 2
				&& Shop.Visit.Asked[1].Question == 4 && Shop.Visit.Asked[1].Answer == FrontSim::EAnswered::Waiting, "the visit and its questions");
		}
	}

	InvestigatorSim::FFile File;
	if (Take(Section::Investigator, "Player1", File, &ReadInvestigator))
	{
		EXPECT_TRUE(File.Minute == 16440 && File.FirstDay == 2 && File.UsedThroughDay == 3 && File.TrailCount == 2 && File.Trail[0].Day == 4
			&& File.Trail[0].Shown == 90000 && File.Trail[0].Pay == 25000 && File.Trail[1].Day == 9 && File.Trail[1].Shown == 1100000, "the paper trail");
		EXPECT_TRUE(File.Stage == InvestigatorSim::EStage::Asking && File.CaseNumber == 2 && File.DueMinute == 19440 && File.LetterDay == 10
			&& File.Amount == 1150000 && File.Explained == 460000 && File.bAccountant && File.SettledMinute == 12440 && File.BooksReadMinute == 14440,
			"and where the inquiry stands");
	}

	DeputySim::FHour Hour;
	if (Take(Section::Deputy, "", Hour, [&Leads](const FSection& In, DeputySim::FHour& Out, std::string& Problem) { return ReadDeputy(In, Leads, Out, Problem); }))
	{
		EXPECT_TRUE(Hour.Phase == DeputySim::EPhase::Searching && Hour.Shift == 2 && Hour.BlocksLeft == 1 && Hour.AsksLeft == 1 && Hour.Hide == 2 && Hour.Notice == 3
			&& Hour.bKnowsSpot && Hour.Patience == 1 && Hour.SecondsLeft == 70, "the middle of the search");
		EXPECT_TRUE(Hour.bWorked[0] && Hour.bWorked[3] && Hour.bWorked[6] && !Hour.bWorked[1] && Hour.bChecked[0] && Hour.Items[0] == 1 && Hour.Items[3] == 4
			&& Hour.bCleared && Hour.bLieCaught && Hour.bPartnerSent && Hour.bFound[static_cast<int>(DeputySim::EFind::Plants)]
			&& Hour.bFound[static_cast<int>(DeputySim::EFind::Cash)] && Hour.Ending == DeputySim::EEnding::LetGo && Hour.Random.State == 3415345430u,
			"what was looked into, what was found and how it ended");
	}

	// And every value, not only the ones named above, against the list frozen with the save.
	std::map<std::string, std::vector<std::string>> Got;
	Got["PreRolls"] = SimTest::InWords(Pile);
	Got["Regulars"] = SimTest::InWords(Regulars);
	Got["Custody"] = SimTest::InWords(Custody);
	Got["Rivals"] = SimTest::InWords(Rivals);
	Got["Property"] = SimTest::InWords(Property);
	Got["Fronts"] = SimTest::InWords(Fronts);
	Got["Investigator"] = SimTest::InWords(File);
	Got["Deputy"] = SimTest::InWords(Hour);
	SimTest::MakeFrozenValues(Fixtures() + "LaterSystemsVersion1/", Got); // only with SAVE_FIXTURE=add and no list there yet
	const int Checked = CheckAgainstValues(Fixtures() + "LaterSystemsVersion1/", Got);
	EXPECT_TRUE(Checked == 404, "Values.txt still has all of its 404 lines (the list is frozen with the save): " + std::to_string(Checked));
}
