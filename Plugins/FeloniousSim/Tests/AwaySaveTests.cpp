// Automated tests for saving and loading a crew's time away (section 68).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - months of a community server, with its crew coming and going, vacations, restarts,
//     warrants and raids on an empty home, end the same with the game closed and opened again
//     all along;
//   - the script in SaveSystems/Away.h ends the same too, however often it is closed;
//   - a restarted server counts the crew as gone when they were last seen, runs no hour twice, and
//     counts none of the time it was down;
//   - times before the clock began, too many members or warrants and other broken values are
//     refused.

#include "AwayData.h"
#include "SaveCoverageLists.h"
#include "SaveFixtureMaker.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "SaveSystems/Away.h"
#include "SaveTestStorage.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Away/AwayModel.h"
#include "Saving/AwaySaveSections.h"
#include "Saving/CaseSaveSections.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <map>
#include <string>
#include <tuple>
#include <utility>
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
		// The crew's own clock: the away hours while nobody is on, with nobody evicted unless rent
		// from before they left is still unpaid, and the server's clock while somebody is.
		const EconomySim::FSetup& Trade = SimTest::SaveTables().Economy.Setup;
		const std::int64_t ServerMinute = std::max<std::int64_t>(World.Economy.Minute, EconomySim::StartOfDay(World.InGameDay));
		EconomySim::FEvents Events;
		if (Away.Online > 0)
		{
			EconomySim::AdvanceTo(World.Economy, Trade, ServerMinute, Events);
		}
		else if (BusinessHours > 0)
		{
			EconomySim::AdvanceTo(World.Economy, OwedOnLeaving(World.Economy, Away.LeftDay) ? Trade : SetupForAwayHours(Trade),
				World.Economy.Minute + std::min(BusinessHours, 7 * 24) * 60, Events);
		}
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
				const bool bWasEmpty = Away.Online <= 0;
				const FCameBack Back = Joined(Away, Rules(), World.Now, World.InGameDay, Dice.OneIn(2));
				World.bOn[Member] = true;
				Put(Log, "joined", Back.bWasAway, Back.bVacation, Back.LeftDay, Back.RegularsDriftPercent, Back.WinBackTimes, Back.TurfLeftPercent);
				if (bWasEmpty) // the header's step 4: the crew's clocks catch up with the server's
				{
					BringEconomyBack(World.Economy, Trade, Back, ServerMinute, Events);
					for (int Suspect = 0; Suspect < 2; ++Suspect)
					{
						const std::int64_t FileMinute = std::max<std::int64_t>(World.Files[Suspect].Minute, ServerMinute);
						for (int Run = BringCaseBack(Away, Suspects[Suspect], World.Files[Suspect], FileMinute); Run > 0; --Run)
						{
							CaseSim::AdvanceGameHour(World.Files[Suspect], CaseData);
						}
					}
				}
				if (Back.bWasAway)
				{
					for (const EconomySim::FBillState& Bill : World.Economy.Bills)
					{
						Put(Log, "bill", Bill.NextDueDay, Bill.DaysLate);
					}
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
		case 7: // the server was down for up to two days, and starts again with nobody on it yet
			if (Dice.OneIn(3))
			{
				World.Now += Dice.Below(48) * Hour;
				AfterLoad(Away, Rules(), World.Now);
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
		case 13: // a sale ends the regulars' wait
			if (Away.Online > 0)
			{
				ServedRegulars(Away);
				Log += "served; ";
			}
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
		Put(Log, "away", Away.Online, Away.LeftAt, Away.BusinessHoursRun, Away.PoliceHoursRun, Away.BusinessCarry, Away.PoliceCarry, Away.Unserved, Away.VacationDays,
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
	for (const char* Marker : { "back; ", "back from vacation; ", "vacation declared; ", "restart; ", "served; ", "report read; ", "paper raid; ", "full search; ",
		"sealed; ", "live search; ", "live arrest; " })
	{
		EXPECT_TRUE(All.find(Marker) != std::string::npos, std::string("the script led to ") + Marker);
	}

	// And the check can tell: an absence's hours run again, a second raid on an empty home, or
	// regulars who forget how long they've waited.
	const std::pair<const char*, void (*)(FAway&)> Forgets[] = {
		{ "the hours already run", [](FAway& Away) { Away.PoliceHoursRun = 0; } },
		{ "the raid", [](FAway& Away) { Away.bRaidedThisAbsence = false; } },
		{ "how long the regulars went unserved", [](FAway& Away) { Away.Unserved = 0; } },
	};
	for (const auto& [What, Forget] : Forgets)
	{
		const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 5, &PlayStep, [Forget = Forget](const FWorld& In, FWorld& Out)
		{
			const bool bLoaded = Reload(In, Out);
			Forget(Out.Away);
			return bLoaded;
		});
		EXPECT_TRUE(!Forgetful.empty(), std::string("a save that forgot ") + What + " would be noticed");
	}
}

SIM_TEST("away save: the script the stress tools play ends the same with the game closed after every 1, 7 or 45 steps")
{
	using FSystem = SimTest::SaveSystem::Away;
	const auto ReloadAway = [](const FAway& In, FAway& Out)
	{
		std::string Problem;
		return FSystem::Read(FSystem::Write(In), Out, Problem);
	};
	const int Steps = 4000;
	for (const FAway& Start : { FSystem::Start(), FSystem::Example() })
	{
		for (const int Every : { 1, 7, 45 })
		{
			const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &FSystem::Step, ReloadAway);
			EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
		}
	}
	FAway Played = FSystem::Start();
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		FSystem::Step(Played, Number, All);
	}
	for (const char* Marker : { "back 1", "back from vacation ", "restart; ", "served; ", "declared 0; ", "canceled 0; ", "paper raid 1", "full search 1" })
	{
		EXPECT_TRUE(All.find(Marker) != std::string::npos, std::string("the script led to ") + Marker);
	}
}

SIM_TEST("away save: a restarted server counts the crew as gone when they were last seen, runs no hour twice, and counts none it was down")
{
	FAway Away;
	Joined(Away, Rules(), Opened, 11, false);
	Beat(Away, Opened + 3 * Hour, 12);
	FAway Back;
	std::string Problem;
	EXPECT_TRUE(ReadAway(WriteAway(Away), Back, Problem), "it loads: " + Problem);
	const FSec Up = Opened + 3 * Hour + 2 * Day; // two days after its last heartbeat
	AfterLoad(Back, Rules(), Up);
	EXPECT_TRUE(Back.Online == 0 && Back.LeftAt == Up - 15 * 60 && Back.LeftDay == 12 && !CountsOnline(Back, Rules(), Up),
		"gone since the last heartbeat, and counted as away at once: nobody is home");
	EXPECT_TRUE(TakePoliceHours(Back, Rules(), Up + 5 * Hour) == 5, "five hours since then, not 53");

	CaseSim::FCase File = CaseSim::NewCase(SimTest::SaveTables().Case.Data, 5, { CaseSim::ELinkKind::Person, 1 }, Home, 10 * CaseSim::MinutesPerDay);
	Sign(File, CaseSim::EWarrant::Search);
	EXPECT_TRUE(Step(Back, Rules(), "Player1", false, File, Up + 5 * Hour) == EServe::Wait, "a warrant signed while they're gone waits");

	// Down again, for two more days, with nobody on this time.
	FAway Again;
	CaseSim::FCase FileAgain;
	EXPECT_TRUE(ReadAway(WriteAway(Back), Again, Problem) && SaveSim::ReadCase(SaveSim::WriteCase(File), FileAgain, Problem), "both load again: " + Problem);
	const FSec UpAgain = Up + 5 * Hour + 2 * Day;
	AfterLoad(Again, Rules(), UpAgain);
	EXPECT_TRUE(Again.LeftAt == UpAgain - 5 * Hour - 15 * 60, "they have been gone as long as when it went down");
	EXPECT_TRUE(TakePoliceHours(Again, Rules(), UpAgain) == 0, "no hour runs twice, and none ran in the dark");
	EXPECT_TRUE(TakePoliceHours(Again, Rules(), UpAgain + Hour) == 1, "only the new hour runs");
	EXPECT_TRUE(TakeBusinessHours(Again, Rules(), UpAgain + Hour) == 6, "and the businesses' own count is kept");
	EXPECT_TRUE(Step(Again, Rules(), "Player1", false, FileAgain, UpAgain + 23 * Hour) == EServe::Wait, "still waiting at 23 hours the server was up for");
	EXPECT_TRUE(Step(Again, Rules(), "Player1", false, FileAgain, UpAgain + 24 * Hour) == EServe::Paper, "and then on paper, the day it was due");
}

SIM_TEST("away save: broken values are refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FAway Away = SimTest::SaveSystem::Away::Example();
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
	Refused("less than no unrun time of the businesses", [](FAway& Away) { Away.BusinessCarry = -1; });
	Refused("less than no unrun time of the police", [](FAway& Away) { Away.PoliceCarry = -1; });
	Refused("more unrun time of the businesses than the rules ever count", [](FAway& Away) { Away.BusinessCarry = static_cast<FSec>(MaxDays) * 24 * Hour + 1; });
	Refused("more unrun time of the police than the rules ever count", [](FAway& Away) { Away.PoliceCarry = static_cast<FSec>(MaxDays) * 24 * Hour + 1; });
	Refused("regulars unserved for less than no time", [](FAway& Away) { Away.Unserved = -1; });
	Refused("regulars unserved for longer than any absence counted", [](FAway& Away) { Away.Unserved = MaxDays * Day + 1; });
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
	FAway Full = SimTest::SaveSystem::Away::Example();
	Full.Online = MaxOnline;
	Full.Held = Waiting(MaxHeld);
	Full.VacationDays = MaxDays;
	Full.Unserved = MaxDays * Day;
	FAway Back;
	std::string Problem;
	EXPECT_TRUE(ReadAway(WriteAway(Full), Back, Problem) && Back.Held.size() == static_cast<std::size_t>(MaxHeld) && Back.Online == MaxOnline
		&& Back.Unserved == MaxDays * Day,
		"a full server loads: " + Problem);
}

// ---- The frozen save ----

namespace
{
	// AwayVersion1: one save holding the first version of section 68, from the example the stress
	// tools start from (Tests/SaveSystems/Away.h), which gives every value something to hold.
	SaveSim::FSections AwayVersion1Sections()
	{
		SaveSim::FSections Sections;
		Sections[{ SaveSim::Section::Away, "" }] = WriteAway(SimTest::SaveSystem::Away::Example());
		return Sections;
	}
}

SIM_TEST("away save: the save in AwayVersion1 loads with the values it was made with")
{
	const char* Root = std::getenv("SIM_REPO_ROOT");
	const std::string Folder = std::string(Root ? Root : ".") + "/Plugins/FeloniousSim/Tests/Fixtures/AwayVersion1/";
	// Writes the file only with SAVE_FIXTURE=add and only if it isn't there (SaveFixtureMaker.h).
	SimTest::MakeFrozenSave(Folder, &AwayVersion1Sections);

	SimTest::FMemoryStorage Disk;
	bool bRead = false;
	Disk.Files["Run.fasave"] = SimTest::ReadHexFile(Folder + "Run.fasave.hex", bRead);
	EXPECT_TRUE(bRead, "the save was found in " + Folder);
	SaveSim::FLoadReport Report;
	const SaveSim::FSections Loaded = SimTest::Reopen(Disk, &Report);
	EXPECT_TRUE(Report.bLoaded && Report.Problem.empty() && Report.Notes.empty(), "it loads cleanly: " + Report.Problem);
	const auto Found = Loaded.find(SaveSim::FSectionId{ SaveSim::Section::Away, "" });
	EXPECT_TRUE(Loaded.size() == 1 && Found != Loaded.end(), "it holds the one section");

	// Numbers written here, not taken from today's example: the example may change, the save can't.
	constexpr FSec Left = 1'800'000'000;
	FAway Away;
	std::string Problem;
	if (Found != Loaded.end() && ReadAway(Found->second, Away, Problem))
	{
		EXPECT_TRUE(Away.Online == 0 && Away.LeftAt == Left && Away.LeftDay == 12 && Away.SeenAt == Left - 90 && Away.SeenDay == 12, "when they left and were last seen");
		EXPECT_TRUE(Away.BusinessHoursRun == 30 && Away.PoliceHoursRun == 54 && Away.BusinessCarry == 1'500 && Away.PoliceCarry == 2'700 && Away.Unserved == 100 * Hour + 45,
			"the hours run, the part hours and the regulars' wait");
		EXPECT_TRUE(Away.VacationDays == 7 && Away.VacationFrom == Left && Away.VacationAgainAt == Left - 26 * 24 * Hour && Away.bRaidedThisAbsence, "the vacation and the raid");
		EXPECT_TRUE(Away.Held.size() == 2, "two warrants wait");
		if (Away.Held.size() == 2)
		{
			const FHeld& Search = Away.Held[0];
			const FHeld& Arrest = Away.Held[1];
			EXPECT_TRUE(Search.Suspect == "Player1" && Search.Type == CaseSim::EWarrant::Search && Search.SignedAt == Left + 3 * Hour && Search.bSignedOnline && Search.bWaiting
				&& Search.SeenAt == Left - 300 && Search.TimeOn == 420 && Search.GoneAt == 0, "the search");
			EXPECT_TRUE(Arrest.Suspect == "Player2" && Arrest.Type == CaseSim::EWarrant::Arrest && Arrest.SignedAt == Left - 2 * Hour && !Arrest.bSignedOnline && Arrest.bWaiting
				&& Arrest.SeenAt == 0 && Arrest.TimeOn == 120 && Arrest.GoneAt == Left - 1'200 && Arrest.ApprovedMinute == Search.ApprovedMinute + 540, "the arrest");
		}
		const FReport& Told = Away.Report;
		EXPECT_TRUE(Told.bUnread && Told.AwayHours == 200 && Told.bVacation && Told.BusinessHours == 50 && Told.PoliceHours == 168 && Told.bClosed && Told.bDormant
			&& Told.RegularsDriftPercent == 12.5f && Told.TurfLeftPercent == 37.5f, "the report's hours and what drifted");
		EXPECT_TRUE(Told.bRaided && Told.bFullSearch && Told.CashTaken == 123'450 && Told.BagsTaken == 3 && Told.GramsTaken == 10.5f && Told.bGrowTaken && Told.bStashFound,
			"and what the raid took");
		EXPECT_TRUE(WriteAway(Away) == Found->second, "and it is written again byte for byte the same");
	}
	else
	{
		EXPECT_TRUE(false, "the section reads: " + Problem);
	}

	// And every value, not only the ones named above, against the list frozen with the save.
	std::map<std::string, std::vector<std::string>> Got;
	Got["Away"] = SimTest::InWords(Away);
	SimTest::MakeFrozenValues(Folder, Got); // only with SAVE_FIXTURE=add and no list there yet
	std::ifstream Expected(Folder + "Values.txt");
	int Checked = 0;
	for (std::string Line; std::getline(Expected, Line);)
	{
		const std::string Start = "Away: ";
		if (Line.rfind(Start, 0) != 0)
		{
			continue;
		}
		const std::string Value = Line.substr(Start.size());
		EXPECT_TRUE(std::find(Got["Away"].begin(), Got["Away"].end(), Value) != Got["Away"].end(), "it was saved with " + Value + ", and loads differently now");
		++Checked;
	}
	EXPECT_TRUE(Checked == static_cast<int>(Got["Away"].size()) && Checked > 40, "Values.txt still has every line (the list is frozen with the save): " + std::to_string(Checked));
}
