// While you're away in the save (section 68), for the save tests and the stress tools: what is
// saved of it, one of everything, and a crew that comes and goes. README.md says how these are used.

#pragma once

#include "AwayData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SkillData.h"

#include "Away/AwayModel.h"
#include "Saving/AwaySaveSections.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

SAVE_FIELDS(AwaySim::FAway, Online, LeftAt, LeftDay, SeenAt, SeenDay, BusinessHoursRun, PoliceHoursRun, BusinessCarry, PoliceCarry, Unserved,
	VacationDays, VacationFrom, VacationAgainAt, bRaidedThisAbsence, Held, Report)
SAVE_FIELDS(AwaySim::FHeld, Suspect, Type, ApprovedMinute, SignedAt, bSignedOnline, bWaiting, SeenAt, TimeOn, GoneAt)
SAVE_FIELDS(AwaySim::FReport, bUnread, AwayHours, bVacation, BusinessHours, PoliceHours, bClosed, bDormant, RegularsDriftPercent, TurfLeftPercent,
	bRaided, bFullSearch, CashTaken, BagsTaken, GramsTaken, bGrowTaken, bStashFound)

NOT_SAVED(AwaySim::FRules, FromTables)
NOT_SAVED(AwaySim::FCameBack, HandedOver, bWasAway, bVacation, LeftDay, RegularsDriftPercent, WinBackTimes, TurfLeftPercent)
NOT_SAVED(AwaySim::FFinds, HandedOver, bGrowInSight, bPackagingInSight, bNotebookInSight, bCaseNamesStash)
NOT_SAVED(AwaySim::FRaid, HandedOver, bServed, Lost, Result, bGrowTaken, bStashSealed) // what it took is saved by whatever held it, in the same action
NOT_SAVED(AwaySim::FBeforeYouGo, WorkedOut, CashInSight, BagsInSight, bGrowInSight, CashHidden, BagsHidden, Banked)
NOT_SAVED(AwaySim::FTrouble, HandedOver, bCuffed, bChased, bPoliceInSight)

namespace SimTest::SaveSystem
{
	struct Away
	{
		using FSave = AwaySim::FAway;
		static constexpr const char* Name = "away";
		static constexpr std::uint16_t Kind = SaveSim::Section::Away;
		static constexpr const char* Key = "";

		static const AwaySim::FRules& Rules()
		{
			static const AwaySim::FRules Loaded = SimTest::LoadAwayData(SimTest::DataFolder()).Rules;
			return Loaded;
		}

		static const SkillSim::FCarryover& Carryover()
		{
			static std::vector<std::string> Problems;
			static const SkillSim::FCarryover Loaded = SimTest::LoadCarryover(SimTest::DataFolder(), Problems);
			return Loaded;
		}

		// A week's vacation on a community server: part hours carried over, regulars unserved since
		// before it, a search and an arrest waiting for two of the crew, the second one's suspect on
		// for a while since, and a report nobody has read. Its times are real seconds, not in-game minutes.
		static FSave Example()
		{
			using namespace AwaySim;
			constexpr FSec Left = 1'800'000'000;
			constexpr FSec Hour = 60 * 60;
			constexpr std::int64_t Today = SimTest::SaveSample::Now;
			FSave Out;
			Out.LeftAt = Left;
			Out.LeftDay = 12;
			Out.SeenAt = Left - 90;
			Out.SeenDay = 12;
			Out.BusinessHoursRun = 30;
			Out.PoliceHoursRun = 54;
			Out.BusinessCarry = 1'500;
			Out.PoliceCarry = 2'700;
			Out.Unserved = 100 * Hour + 45;
			Out.VacationDays = 7;
			Out.VacationFrom = Left;
			Out.VacationAgainAt = Left - 26 * 24 * Hour;
			Out.bRaidedThisAbsence = true;
			FHeld Search;
			Search.Suspect = "Player1";
			Search.ApprovedMinute = Today - 600;
			Search.SignedAt = Left + 3 * Hour;
			Search.bSignedOnline = true;
			Search.bWaiting = true;
			Search.SeenAt = Left - 300;
			Search.TimeOn = 420;
			FHeld Arrest;
			Arrest.Suspect = "Player2";
			Arrest.Type = CaseSim::EWarrant::Arrest;
			Arrest.ApprovedMinute = Today - 60;
			Arrest.SignedAt = Left - 2 * Hour;
			Arrest.bWaiting = true;
			Arrest.TimeOn = 120;
			Arrest.GoneAt = Left - 1'200;
			Out.Held = { Search, Arrest };
			FReport& Report = Out.Report;
			Report.bUnread = true;
			Report.AwayHours = 200;
			Report.bVacation = true;
			Report.BusinessHours = 50;
			Report.PoliceHours = 168;
			Report.bClosed = true;
			Report.bDormant = true;
			Report.RegularsDriftPercent = 12.5f;
			Report.TurfLeftPercent = 37.5f;
			Report.bRaided = true;
			Report.bFullSearch = true;
			Report.CashTaken = 123'450;
			Report.BagsTaken = 3;
			Report.GramsTaken = 10.5f;
			Report.bGrowTaken = true;
			Report.bStashFound = true;
			return Out;
		}

		// A crew of one that has just joined.
		static FSave Start()
		{
			FSave Out;
			AwaySim::Joined(Out, Rules(), 1'800'000'000, 10, false);
			return Out;
		}

		// Time passes on the server's clock, somebody comes or goes, and the police act on a warrant.
		// Only the away state is saved here, so the rest of the server is made new each step.
		static void Step(FSave& Save, int Number, std::string& Log)
		{
			using namespace AwaySim;
			FScriptDice Dice(Number);
			const SimTest::FSaveTables& Tables = SimTest::SaveTables();
			// A damaged save can say any time up to the last one that loads, and any haul. The script
			// plays on from there on a clock, and with a report, that a real server could get to.
			constexpr FSec LastPlayed = 900'000'000'000;
			if (Save.Report.CashTaken > 1'000'000'000'000 || Save.Report.BagsTaken > 1'000'000'000)
			{
				ReadReport(Save);
			}
			const FSec Latest = std::max({ Save.SeenAt, Save.LeftAt, FSec{ 1'800'000'000 } });
			const FSec Unit = Dice.OneIn(2) ? 60 : Dice.OneIn(2) ? 3'600 : 86'400;
			const FSec Now = std::min(Latest, LastPlayed) + Dice.Below(20) * Unit;
			const int Day = std::min(std::max(Save.SeenDay, Save.LeftDay) + Dice.Below(3), 1'999'999);
			const int Business = TakeBusinessHours(Save, Rules(), Now);
			const int Police = TakePoliceHours(Save, Rules(), Now);
			Put(Log, "hours", Business, Police);
			Put(Log, "there", CountsOnline(Save, Rules(), Now), OnVacation(Save, Rules(), Now), PlayersMayRob(Save, Rules(), EPlace::StaffedCorner, Now),
				RivalsMayMove(Save, Rules(), Now));
			EconomySim::FEvents Events;
			EconomySim::FEconomy Economy = EconomySim::NewEconomy(SetupForAwayHours(Tables.Economy.Setup), 480, 7, Events);
			switch (Dice.Below(9))
			{
			case 0:
			{
				const FCameBack Back = Joined(Save, Rules(), Now, Day, Dice.OneIn(2));
				// The server's clock is some days on if they were away, and some hours on either way.
				const std::int64_t ServerMinute = Economy.Minute + (Back.bWasAway ? Dice.Below(40) * EconomySim::MinutesPerDay : 0) + Dice.Below(600);
				BringEconomyBack(Economy, Tables.Economy.Setup, Back, ServerMinute, Events);
				Put(Log, Back.bVacation ? "back from vacation" : Back.bWasAway ? "back" : "joined", Back.LeftDay, Back.RegularsDriftPercent,
					Back.WinBackTimes, Back.TurfLeftPercent, Economy.Minute);
				for (const EconomySim::FBillState& Bill : Economy.Bills)
				{
					Put(Log, "bill", Bill.NextDueDay, Bill.DaysLate);
				}
				break;
			}
			case 1:
				Left(Save, Rules(), Now, Day);
				break;
			case 2:
				Beat(Save, Now, Day);
				break;
			case 3: // the server was down for a while, and starts again
			{
				FSec Furthest = std::max({ Latest, Save.VacationFrom, Save.VacationAgainAt });
				for (const FHeld& Held : Save.Held)
				{
					Furthest = std::max(Furthest, Held.SignedAt);
				}
				const FSec Down = Dice.Below(20) * Unit;
				AfterLoad(Save, Rules(), Furthest < LastPlayed ? Now + Down : Now);
				Log += "restart; ";
				break;
			}
			case 4:
				Put(Log, "declared", static_cast<int>(DeclareVacation(Save, Rules(), Dice.Below(40), Now)));
				break;
			case 5:
				Put(Log, "canceled", static_cast<int>(CancelVacation(Save, Rules())));
				break;
			case 6:
				ReadReport(Save);
				break;
			case 7:
				if (Save.Online > 0) // only somebody who is on can sell
				{
					ServedRegulars(Save);
					Log += "served; ";
				}
				break;
			default:
				StepPolice(Save, Number, Dice, Economy, Now, Log);
				break;
			}
			Put(Log, "away", Save.Online, Save.LeftAt, Save.BusinessHoursRun, Save.PoliceHoursRun, Save.Unserved, Save.VacationDays, Save.VacationAgainAt,
				Save.Held.size());
		}

		static SaveSim::FSection Write(const FSave& In) { return SaveSim::WriteAway(In); }
		static bool Read(const SaveSim::FSection& Saved, FSave& Out, std::string& Problem) { return SaveSim::ReadAway(Saved, Out, Problem); }

	private:
		// A warrant a judge has signed, often one the save has waiting, and the raid if it's time for one.
		static void StepPolice(FSave& Save, int Number, FScriptDice& Dice, EconomySim::FEconomy& Economy, AwaySim::FSec Now, std::string& Log)
		{
			using namespace AwaySim;
			const SimTest::FSaveTables& Tables = SimTest::SaveTables();
			std::string Suspect = "Player1";
			CaseSim::FCase File = CaseSim::NewCase(Tables.Case.Data, static_cast<std::uint64_t>(Number), { CaseSim::ELinkKind::Person, 1 },
				{ CaseSim::ELinkKind::Place, 41 }, 10 * CaseSim::MinutesPerDay);
			File.Warrant.bActive = true;
			File.Warrant.Type = Dice.OneIn(3) ? CaseSim::EWarrant::Arrest : CaseSim::EWarrant::Search;
			File.Warrant.ApprovedAtMinute = File.Minute;
			File.Warrant.ServeAtMinute = File.Minute + 8 * 60;
			File.Warrant.ExpiresAtMinute = File.Warrant.ServeAtMinute + 3 * CaseSim::MinutesPerDay;
			if (!Save.Held.empty() && !Dice.OneIn(3))
			{
				const FHeld& Held = Save.Held[static_cast<std::size_t>(Dice.Below(static_cast<int>(Save.Held.size())))];
				Suspect = Held.Suspect;
				File.Warrant.Type = Held.Type;
				File.Warrant.ApprovedAtMinute = Held.ApprovedMinute;
			}
			const bool bSuspectOnline = Save.Online > 0 && Dice.OneIn(3);
			const EServe How = AwaySim::Step(Save, Rules(), Suspect, bSuspectOnline, File, Now);
			Put(Log, "police", static_cast<int>(How));
			if (How != EServe::Paper && How != EServe::FullSearch)
			{
				return;
			}
			std::vector<CraftSim::FBag> Bags(static_cast<std::size_t>(Dice.Below(4)));
			for (CraftSim::FBag& Bag : Bags)
			{
				Bag.TrueGrams = Bag.ShownGrams = Bag.TargetGrams = 3.5f;
			}
			LaunderingSim::FMoney Money = LaunderingSim::NewMoney(Tables.Money.Setup, 480);
			StashSim::FStash Stash;
			CraftSim::FCraftResult Work;
			Work.Finish = 0.9f;
			Work.OutputAmount = 1.f;
			StashSim::Build(Stash, SimTest::PlayStash::Tables(), Work, 480);
			Economy.Cash = Dice.Below(1'000'000);
			CustodySim::FHoldings Has;
			Has.Economy = &Economy;
			Has.Setup = &Tables.Economy.Setup;
			Has.Bags = &Bags;
			Has.Stash = &Stash;
			Has.StashData = &SimTest::PlayStash::Tables();
			Has.Money = &Money;
			Has.MoneySetup = &Tables.Money.Setup;
			FFinds Finds;
			Finds.bGrowInSight = Dice.OneIn(2);
			Finds.bPackagingInSight = Dice.OneIn(2);
			Finds.bNotebookInSight = Dice.OneIn(4);
			Finds.bCaseNamesStash = Dice.OneIn(4);
			CraftSim::FRandom Random = CraftSim::SeededRandom(static_cast<std::uint32_t>(Number));
			CustodySim::FHeard Heard;
			const FRaid Raid = ServeWhileAway(Save, Rules(), Suspect, How, Now, Finds, Has, Tables.Custody.Data, Carryover(), File, Tables.Case.Data, Random, Heard);
			Put(Log, How == EServe::Paper ? "paper raid" : "full search", Raid.bServed, Raid.bStashSealed, Raid.Lost.JarCash, Raid.Lost.StashCash, Raid.Lost.Bags,
				Raid.Lost.Grams);
		}
	};
}
