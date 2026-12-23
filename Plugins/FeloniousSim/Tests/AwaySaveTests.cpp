// Automated tests for saving and loading a crew's time away (section 67).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - months of a community server, with its crew coming and going, vacations, restarts,
//     warrants and raids on an empty home, end the same with the game closed and opened again
//     all along;
//   - a restarted server counts the crew as gone when they were last seen, and runs no hour twice;
//   - times before the clock began, too many members or warrants and other broken values are
//     refused.

#include "AwayData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Away/AwayModel.h"
#include "Saving/AwaySaveSections.h"
#include "Saving/CaseSaveSections.h"

#include <cstddef>
#include <limits>
#include <string>
#include <tuple>
#include <vector>

using namespace AwaySim;
using SaveSim::ReadAway;
using SaveSim::WriteAway;
using SimTest::Put;

namespace
{
	constexpr FSec Minute = 60;
	constexpr FSec Hour = 60 * Minute;
	constexpr FSec Day = 24 * Hour;
	constexpr FSec Opened = 1'800'000'000; // any real time will do
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 41 };
	constexpr const char* Suspects[2] = { "Player1", "Player2" };

	const FRules& Rules()
	{
		static const FRules Loaded = SimTest::LoadAwayData(SimTest::DataFolder()).Rules;
		return Loaded;
	}
	const StashSim::FData& StashRules()
	{
		static const StashSim::FData Loaded = SimTest::LoadStashData(SimTest::DataFolder(), "FullDemo").Data;
		return Loaded;
	}
	const SkillSim::FCarryover& Carryover()
	{
		static std::vector<std::string> Problems;
		static const SkillSim::FCarryover Loaded = SimTest::LoadCarryover(SimTest::DataFolder(), Problems);
		return Loaded;
	}

	// A community server as the away rules see it: three crew, two of them with a case file, and
	// the home a raid searches. The game saves each part in its own section.
	struct FWorld
	{
		FAway Away;
		CaseSim::FCase Files[2];
		EconomySim::FEconomy Economy;
		std::vector<CraftSim::FBag> Bags;
		StashSim::FStash Stash;
		LaunderingSim::FMoney Money;
		CraftSim::FRandom Random; // the raid's luck, from whatever keeps it in the save
		FSec Now = Opened;
		int InGameDay = 10;
		bool bOn[3] = {};
	};

	void Restock(FWorld& World)
	{
		World.Economy.Cash = 250'000;
		World.Bags.assign(4, CraftSim::FBag{});
		for (CraftSim::FBag& Bag : World.Bags)
		{
			Bag.TrueGrams = Bag.ShownGrams = Bag.TargetGrams = 3.5f;
		}
		int Id = 0;
		while (World.Stash.Bags.size() < 4 && StashSim::PutBag(World.Stash, StashRules(), World.Bags[0], Id) == StashSim::EResult::Done)
		{
		}
		StashSim::FCents Jar = 200'000;
		StashSim::PutCash(World.Stash, StashRules(), Jar, 200'000);
	}

	FWorld NewWorld()
	{
		const SimTest::FSaveTables& Tables = SimTest::SaveTables();
		FWorld World;
		for (int Suspect = 0; Suspect < 2; ++Suspect)
		{
			World.Files[Suspect] = CaseSim::NewCase(Tables.Case.Data, static_cast<std::uint64_t>(5 + Suspect),
				{ CaseSim::ELinkKind::Person, static_cast<std::uint32_t>(1 + Suspect) }, Home, 10 * CaseSim::MinutesPerDay);
		}
		EconomySim::FEvents Events;
		World.Economy = EconomySim::NewEconomy(Tables.Economy.Setup, 9 * 24 * 60 + 9 * 60, 7, Events);
		CraftSim::FCraftResult Work;
		Work.Finish = 0.9f;
		Work.OutputAmount = 1.f;
		StashSim::Build(World.Stash, StashRules(), Work, 9 * 24 * 60);
		World.Money = LaunderingSim::NewMoney(Tables.Money.Setup, 9 * 24 * 60);
		World.Money.Bank = 100'000;
		World.Random = CraftSim::SeededRandom(3);
		Restock(World);
		return World;
	}

	CustodySim::FHoldings HoldingsOf(FWorld& World)
	{
		CustodySim::FHoldings Has;
		Has.Economy = &World.Economy;
		Has.Setup = &SimTest::SaveTables().Economy.Setup;
		Has.Bags = &World.Bags;
		Has.Stash = &World.Stash;
		Has.StashData = &StashRules();
		Has.Money = &World.Money;
		Has.MoneySetup = &SimTest::SaveTables().Money.Setup;
		return Has;
	}

	// A warrant a judge has just signed, without the weeks of police work before it.
	void Sign(CaseSim::FCase& File, CaseSim::EWarrant Type)
	{
		File.Warrant = CaseSim::FWarrant{};
		File.Warrant.bActive = true;
		File.Warrant.Type = Type;
		File.Warrant.Place = Home;
		File.Warrant.ApprovedAtMinute = File.Minute;
		File.Warrant.ServeAtMinute = File.Minute + 8 * 60;
		File.Warrant.ExpiresAtMinute = File.Warrant.ServeAtMinute + 3 * CaseSim::MinutesPerDay;
	}

	// Some time passes, the server runs what's due, police work, somebody may come or go or do
	// something about being away, and police come to whoever they have a warrant for.
	void PlayStep(FWorld& World, int Number, std::string& Log)
	{
		SimTest::FScriptDice Dice(Number);
		const CaseSim::FData& CaseData = SimTest::SaveTables().Case.Data;
		FAway& Away = World.Away;

		const int Size = Dice.Below(20);
		World.Now += Size < 12 ? (1 + Dice.Below(20)) * Minute : Size < 19 ? (1 + Dice.Below(20)) * Hour : (1 + Dice.Below(20)) * Day;
		World.InGameDay += Dice.OneIn(5) ? 1 : 0;
		const int BusinessHours = TakeBusinessHours(Away, Rules(), World.Now);
		const int PoliceHours = TakePoliceHours(Away, Rules(), World.Now);
		Put(Log, "hours", BusinessHours, PoliceHours);
		const int LiveHours = Away.Online > 0 ? Dice.Below(3) : 0;
		for (CaseSim::FCase& File : World.Files)
		{
			for (int Run = PoliceHours + LiveHours; Run > 0; --Run)
			{
				CaseSim::AdvanceGameHour(File, CaseData);
			}
		}

		const int Who = Dice.Below(2);
		CaseSim::FCase& Watched = World.Files[Who];
		if (Dice.OneIn(Away.Online > 0 ? 14 : 5)) // police close in while nobody is home
		{
			Sign(Watched, Dice.OneIn(3) ? CaseSim::EWarrant::Arrest : CaseSim::EWarrant::Search);
		}
		else if (Dice.OneIn(6))
		{
			CaseSim::RecordEvidence(Watched, CaseData, static_cast<CaseSim::EEvidence>(Dice.Below(CaseSim::EvidenceCount)), 0.5f + Dice.Unit(), Home,
				static_cast<CaseSim::EBasis>(Dice.Below(static_cast<int>(CaseSim::EBasis::Count))), 0);
		}
		if (Watched.Warrant.bActive && Dice.OneIn(3))
		{
			Watched.Warrant.bServed = true; // police o'clock
		}

		const int Member = Dice.Below(3);
		switch (Dice.Below(14))
		{
		case 0: case 1: case 2: // somebody logs on, less often when the whole crew is off
			if (!World.bOn[Member] && (Away.Online > 0 || Dice.OneIn(3)))
			{
				const FCameBack Back = Joined(Away, Rules(), World.Now, World.InGameDay, Dice.OneIn(2));
				World.bOn[Member] = true;
				Put(Log, "joined", Back.bWasAway, Back.bVacation, Back.LeftDay, Back.RegularsDriftPercent, Back.WinBackTimes, Back.TurfLeftPercent);
				if (Back.bWasAway)
				{
					PushBills(World.Economy, Back.LeftDay, World.InGameDay);
					Log += Back.bVacation ? "back from vacation; " : "back; ";
				}
			}
			break;
		case 3: case 4: case 5: // or off
			if (World.bOn[Member])
			{
				Left(Away, Rules(), World.Now, World.InGameDay);
				World.bOn[Member] = false;
			}
			break;
		case 6:
			Beat(Away, World.Now, World.InGameDay);
			break;
		case 7: // the server starts again, and nobody is on it yet
			if (Dice.OneIn(3))
			{
				AfterLoad(Away, Rules());
				for (bool& bOn : World.bOn)
				{
					bOn = false;
				}
				Log += "restart; ";
			}
			break;
		case 8:
		{
			const EResult Declared = DeclareVacation(Away, Rules(), Dice.Below(16), World.Now);
			Put(Log, "declare", static_cast<int>(Declared));
			Log += Declared == EResult::Done ? "vacation declared; " : "";
			break;
		}
		case 9:
			if (Dice.OneIn(3))
			{
				Put(Log, "cancel", static_cast<int>(CancelVacation(Away, Rules())));
			}
			break;
		case 10:
			if (Away.Report.bUnread && Dice.OneIn(3))
			{
				const FReport& Report = Away.Report;
				Put(Log, "report", Report.AwayHours, Report.BusinessHours, Report.PoliceHours, Report.RegularsDriftPercent, Report.TurfLeftPercent,
					Report.CashTaken, Report.BagsTaken, Report.GramsTaken);
				Put(Log, "flags", Report.bVacation, Report.bClosed, Report.bDormant, Report.bRaided, Report.bFullSearch, Report.bGrowTaken, Report.bStashFound);
				ReadReport(Away);
				Log += "report read; ";
			}
			break;
		case 11:
			Put(Log, "there", CountsOnline(Away, Rules(), World.Now), OnVacation(Away, Rules(), World.Now), RivalsMayMove(Away, Rules(), World.Now),
				PlayersMayRob(Away, Rules(), EPlace::Stash, World.Now), PlayersMayRob(Away, Rules(), EPlace::StaffedCorner, World.Now));
			break;
		case 12:
			Restock(World);
			break;
		default:
			break;
		}

		for (int Suspect = 0; Suspect < 2; ++Suspect)
		{
			CaseSim::FCase& File = World.Files[Suspect];
			const EServe How = Step(Away, Rules(), Suspects[Suspect], World.bOn[Suspect], File, World.Now);
			Put(Log, "police", static_cast<int>(How), File.Warrant.ExpiresAtMinute);
			if (How == EServe::Paper || How == EServe::FullSearch)
			{
				FFinds Finds;
				Finds.bGrowInSight = Dice.OneIn(2);
				Finds.bPackagingInSight = Dice.OneIn(2);
				Finds.bNotebookInSight = Dice.OneIn(4);
				Finds.bCaseNamesStash = Dice.OneIn(4);
				CustodySim::FHeard Heard;
				const FRaid Raid = ServeWhileAway(Away, Rules(), Suspects[Suspect], How, World.Now, Finds, HoldingsOf(World), SimTest::SaveTables().Custody.Data,
					Carryover(), File, CaseData, World.Random, Heard);
				Put(Log, "raid", Raid.bServed, Raid.bStashSealed, Raid.Lost.bFoundStash, Raid.Lost.JarCash, Raid.Lost.StashCash, Raid.Lost.Bags,
					Raid.Lost.Grams, World.Bags.size(), World.Stash.Bags.size());
				if (Raid.bServed)
				{
					Log += How == EServe::Paper ? "paper raid; " : "full search; ";
					Log += Raid.bStashSealed ? "sealed; " : "";
				}
			}
			else if (How == EServe::Live) // played as ever, and then it's over
			{
				if (File.Warrant.Type == CaseSim::EWarrant::Arrest)
				{
					CaseSim::Arrest(File, CaseData);
					Log += "live arrest; ";
				}
				else
				{
					CaseSim::FSearch Search;
					Search.Basis = CaseSim::EBasis::Warrant;
					Search.Place = File.Warrant.Place;
					CaseSim::ResolveSearch(File, CaseData, Search);
					Log += "live search; ";
				}
				File.Warrant = CaseSim::FWarrant{};
			}
		}
		Put(Log, "away", Away.Online, Away.LeftAt, Away.BusinessHoursRun, Away.PoliceHoursRun, Away.BusinessCarry, Away.PoliceCarry, Away.VacationDays,
			Away.VacationFrom, Away.bRaidedThisAbsence, Away.Held.size(), World.Economy.Cash, World.Stash.Cash);
	}

	// The away rules and the case files go through their own sections. What's at home is saved by
	// sections this test isn't about, so it's carried over as it is.
	bool Reload(const FWorld& In, FWorld& Out)
	{
		Out = In;
		std::string Problem;
		return ReadAway(WriteAway(In.Away), Out.Away, Problem) && SimTest::PlayCase::Reload(In.Files[0], Out.Files[0])
			&& SimTest::PlayCase::Reload(In.Files[1], Out.Files[1]);
	}
}

// The script's own struct, so that two of them can be compared. It isn't something the game
// saves, so it isn't on the SAVE_FIELDS list.
template <>
struct SimTest::TSavedStruct<FWorld>
{
	static constexpr bool bListed = true;
	static constexpr const char* Name = "FWorld";
	static constexpr const char* ValueNames = "Away, Files, Cash, StashCash, Bank, Random, Now, InGameDay, bOn";
	template <typename TStruct>
	static auto Values(TStruct& Struct)
	{
		return std::tie(Struct.Away, Struct.Files, Struct.Economy.Cash, Struct.Stash.Cash, Struct.Money.Bank, Struct.Random.State, Struct.Now,
			Struct.InGameDay, Struct.bOn);
	}
};

SIM_TEST("away save: months of a crew coming and going end the same with the game closed after every 1, 7 or 45 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Problems.empty() && Rules().bEnabled, "there are away rules to play by");
	const FWorld Start = NewWorld();
	const int Steps = 4000;
	for (const int Every : { 1, 7, 45 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &PlayStep, &Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The months were worth comparing: everything that can happen while away was in them.
	FWorld Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		PlayStep(Played, Number, All);
	}
	for (const char* Marker : { "back; ", "back from vacation; ", "vacation declared; ", "restart; ", "report read; ", "paper raid; ", "full search; ",
		"sealed; ", "live search; ", "live arrest; " })
	{
		EXPECT_TRUE(All.find(Marker) != std::string::npos, std::string("the script led to ") + Marker);
	}

	// And the check can tell: an absence's hours run again, or a second raid on an empty home.
	for (const bool bHours : { true, false })
	{
		const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 5, &PlayStep, [bHours](const FWorld& In, FWorld& Out)
		{
			const bool bLoaded = Reload(In, Out);
			if (bHours)
			{
				Out.Away.PoliceHoursRun = 0;
			}
			else
			{
				Out.Away.bRaidedThisAbsence = false;
			}
			return bLoaded;
		});
		EXPECT_TRUE(!Forgetful.empty(), std::string("a save that forgot ") + (bHours ? "the hours already run" : "the raid") + " would be noticed");
	}
}

SIM_TEST("away save: a restarted server counts the crew as gone when they were last seen, and runs no hour twice")
{
	FAway Away;
	Joined(Away, Rules(), Opened, 11, false);
	Beat(Away, Opened + 3 * Hour, 12);
	FAway Back;
	std::string Problem;
	EXPECT_TRUE(ReadAway(WriteAway(Away), Back, Problem), "it loads: " + Problem);
	AfterLoad(Back, Rules());
	EXPECT_TRUE(Back.Online == 0 && Back.LeftAt == Opened + 3 * Hour && Back.LeftDay == 12, "they left at the last heartbeat");
	EXPECT_TRUE(TakePoliceHours(Back, Rules(), Opened + 8 * Hour) == 5, "five hours since then");

	CaseSim::FCase File = CaseSim::NewCase(SimTest::SaveTables().Case.Data, 5, { CaseSim::ELinkKind::Person, 1 }, Home, 10 * CaseSim::MinutesPerDay);
	Sign(File, CaseSim::EWarrant::Search);
	const FSec Signed = Opened + 8 * Hour;
	EXPECT_TRUE(Step(Back, Rules(), "Player1", false, File, Signed) == EServe::Wait, "a warrant signed while they're gone waits");

	FAway Again;
	CaseSim::FCase FileAgain;
	EXPECT_TRUE(ReadAway(WriteAway(Back), Again, Problem) && SaveSim::ReadCase(SaveSim::WriteCase(File), FileAgain, Problem), "both load again: " + Problem);
	AfterLoad(Again, Rules());
	EXPECT_TRUE(TakePoliceHours(Again, Rules(), Opened + 9 * Hour) == 1, "only the new hour runs");
	EXPECT_TRUE(TakeBusinessHours(Again, Rules(), Opened + 9 * Hour) == 6 && Again.LeftAt == Opened + 3 * Hour, "and the businesses' own count is kept");
	EXPECT_TRUE(Step(Again, Rules(), "Player1", false, FileAgain, Signed + 23 * Hour) == EServe::Wait, "still waiting at 23 hours");
	EXPECT_TRUE(Step(Again, Rules(), "Player1", false, FileAgain, Signed + 24 * Hour) == EServe::Paper, "and then on paper, the day it was due");
}

SIM_TEST("away save: broken values are refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FAway Away = SimTest::SaveSample::Away();
		Break(Away);
		FAway Out;
		Out.VacationDays = 3;
		std::string Problem;
		EXPECT_TRUE(!ReadAway(WriteAway(Away), Out, Problem) && !Problem.empty() && Out.VacationDays == 3 && Out.Held.empty(), What + " is refused");
	};
	// One warrant for each of so many suspects.
	const auto Waiting = [](int HowMany)
	{
		std::vector<FHeld> Held(static_cast<std::size_t>(HowMany));
		for (std::size_t Index = 0; Index < Held.size(); ++Index)
		{
			Held[Index].Suspect = "Player" + std::to_string(Index + 1);
		}
		return Held;
	};
	constexpr float NotANumber = std::numeric_limits<float>::quiet_NaN();
	constexpr FSec Past = std::numeric_limits<FSec>::max();
	Refused("leaving before the clock began", [](FAway& Away) { Away.LeftAt = -1; });
	Refused("a heartbeat before the clock began", [](FAway& Away) { Away.SeenAt = -Day; });
	Refused("a vacation before the clock began", [](FAway& Away) { Away.VacationFrom = -1; });
	Refused("a warrant signed before the clock began", [](FAway& Away) { Away.Held[0].SignedAt = -1; });
	Refused("a suspect seen before the clock began", [](FAway& Away) { Away.Held[1].SeenAt = -1; });
	Refused("less than no time on for an arrest", [](FAway& Away) { Away.Held[1].TimeOn = -1; });
	Refused("less than no part hour of the businesses", [](FAway& Away) { Away.BusinessCarry = -1; });
	Refused("less than no part hour of the police", [](FAway& Away) { Away.PoliceCarry = -1; });
	Refused("a whole hour of the businesses kept back", [](FAway& Away) { Away.BusinessCarry = Hour; });
	Refused("a whole hour of the police kept back", [](FAway& Away) { Away.PoliceCarry = Hour; });
	Refused("a warrant from before the game", [](FAway& Away) { Away.Held[0].ApprovedMinute = -1; });
	Refused("a time past any clock", [](FAway& Away) { Away.VacationAgainAt = Past; });
	Refused("more members on than there can be", [](FAway& Away) { Away.Online = MaxOnline + 1; });
	Refused("fewer than nobody on", [](FAway& Away) { Away.Online = -1; });
	Refused("more warrants than police keep waiting", [&Waiting](FAway& Away) { Away.Held = Waiting(MaxHeld + 1); });
	Refused("two warrants for one suspect", [](FAway& Away) { Away.Held[1].Suspect = Away.Held[0].Suspect; });
	Refused("a warrant for nobody", [](FAway& Away) { Away.Held[0].Suspect.clear(); });
	Refused("a vacation longer than any absence counted", [](FAway& Away) { Away.VacationDays = MaxDays + 1; });
	Refused("fewer than no hours run", [](FAway& Away) { Away.PoliceHoursRun = -1; });
	Refused("a day before the first", [](FAway& Away) { Away.LeftDay = -1; });
	Refused("a report of more hours than are counted", [](FAway& Away) { Away.Report.AwayHours = MaxDays * 24 + 1; });
	Refused("more than all your turf", [](FAway& Away) { Away.Report.TurfLeftPercent = 100.5f; });
	Refused("regulars that aren't a number", [](FAway& Away) { Away.Report.RegularsDriftPercent = NotANumber; });
	Refused("cash taken below nothing", [](FAway& Away) { Away.Report.CashTaken = -1; });
	Refused("fewer than no bags taken", [](FAway& Away) { Away.Report.BagsTaken = -1; });
	Refused("grams that aren't a number", [](FAway& Away) { Away.Report.GramsTaken = NotANumber; });

	// And the most there can be still loads.
	FAway Full = SimTest::SaveSample::Away();
	Full.Online = MaxOnline;
	Full.Held = Waiting(MaxHeld);
	Full.VacationDays = MaxDays;
	FAway Back;
	std::string Problem;
	EXPECT_TRUE(ReadAway(WriteAway(Full), Back, Problem) && Back.Held.size() == static_cast<std::size_t>(MaxHeld) && Back.Online == MaxOnline,
		"a full server loads: " + Problem);
}
