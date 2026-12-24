// Random sequences against the rules for while you're away (Away/AwayModel.h): joins, leaves,
// server ticks, warrants, raids, vacations and restarts in any order. A seed plays the same
// every time. After everything that happens the promises of docs/mechanics/13 must still hold,
// and a seed that breaks one is cut down to the shortest sequence that still does.
//
// The server here does what the header asks of it: it catches up before Joined, calls Step on
// every tick and on every case hour, beats while somebody is on, runs the hours it is handed
// and pushes the bills on the way back. The test keeps its own count of who was there and for
// how long, and judges the rules by that, not by what they remember.
// Run them with: bash Tools/test-sim.sh

#include "AwayData.h"
#include "CaseData.h"
#include "CustodyData.h"
#include "EconomyData.h"
#include "LaunderingData.h"
#include "SkillData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Away/AwayModel.h"
#include "Case/CaseModel.h"
#include "Progression/Carryover.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace AwaySim;

namespace
{
	std::string Data()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const FRules& Rules()
	{
		static const FRules Loaded = SimTest::LoadAwayData(Data()).Rules;
		return Loaded;
	}
	const CaseSim::FData& CaseRules()
	{
		static const CaseSim::FData Loaded = SimTest::LoadCaseData(Data(), "Stage2").Data;
		return Loaded;
	}
	const CustodySim::FData& CustodyRules()
	{
		static const SimTest::FCustodyDataLoad Loaded = SimTest::LoadCustodyData(Data(), "Stage2");
		return Loaded.Data;
	}
	const SkillSim::FCarryover& Carryover()
	{
		static std::vector<std::string> Problems;
		static const SkillSim::FCarryover Loaded = SimTest::LoadCarryover(Data(), Problems);
		return Loaded;
	}
	// Rent, with the full game's few days' grace on it, as a community server would have.
	const EconomySim::FSetup& Trade()
	{
		static const EconomySim::FSetup Loaded = []
		{
			EconomySim::FSetup Out = SimTest::LoadEconomyData(Data(), "VersionOne", 3).Setup;
			Out.Rules.EvictionDaysLate = SimTest::LoadEconomyData(Data(), "FullGame", 3).Setup.Rules.EvictionDaysLate;
			return Out;
		}();
		return Loaded;
	}
	bool BelowZero(const FAway& Away)
	{
		bool bBelow = Away.BusinessCarry < 0 || Away.PoliceCarry < 0 || Away.Unserved < 0;
		for (const FHeld& Held : Away.Held)
		{
			bBelow = bBelow || Held.SignedAt < 0 || Held.TimeOn < 0 || Held.GoneAt < 0;
		}
		return bBelow;
	}
	// What the server runs the away hours with: nobody is evicted while away.
	EconomySim::FSetup ForAwayHours(const EconomySim::FSetup& Setup)
	{
		return SetupForAwayHours(Setup);
	}
	const EconomySim::FSetup& AwayTrade()
	{
		static const EconomySim::FSetup Loaded = ForAwayHours(Trade());
		return Loaded;
	}
	const StashSim::FData& StashRules()
	{
		static const StashSim::FData Loaded = SimTest::LoadStashData(Data(), "FullDemo").Data;
		return Loaded;
	}
	const LaunderingSim::FSetup& MoneyRules()
	{
		static const LaunderingSim::FSetup Loaded = SimTest::LoadMoneyRules(Data(), "Standard").Setup;
		return Loaded;
	}

	constexpr FSec Minute = 60;
	constexpr FSec Hour = 60 * Minute;
	constexpr FSec Day = 24 * Hour;
	constexpr FSec Start = 1'000'000'000;
	constexpr std::int64_t StartMinute = 9 * 24 * 60 + 9 * 60; // day 10, 09:00
	constexpr FCents Banked = 100'000;

	constexpr int Members = 3;
	constexpr const char* Ids[Members] = { "p1", "p2", "p3" };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };

	constexpr int Seeds = 120;
	constexpr int Length = 250; // actions for each seed
	constexpr int SeedsPlayedTwice = 20;

	// How long a restart keeps the server down: straight back up most of the time, otherwise
	// for minutes, hours or days.
	FSec DownFor(std::int64_t N)
	{
		constexpr FSec Lengths[] = { 0, 0, 0, 0, 90, 20 * Minute, 3 * Hour, 30 * Hour, 9 * Day };
		return Lengths[(N / 60) % static_cast<std::int64_t>(std::size(Lengths))];
	}

	enum class EDo : std::uint8_t { Wait, Join, Leave, Sign, Evidence, Serve, Vacation, Cancel, Money, Restart, Read };

	struct FAction
	{
		EDo Do = EDo::Wait;
		int Who = 0;        // which member, or whose case file
		std::int64_t N = 0; // seconds to wait, days of vacation, or a choice
	};

	enum EPromise
	{
		HoursOnce,
		BankAlone,
		EmptyHome,
		NoArrest,
		GraceFirst,
		NoEviction,
		LateAsLate,
		NeverNegative,
		PromiseCount
	};

	std::vector<FAction> Sequence(std::uint32_t Seed, int Count)
	{
		CraftSim::FRandom Random = CraftSim::SeededRandom(Seed);
		const auto Below = [&Random](std::int64_t Most) { return static_cast<std::int64_t>(static_cast<double>(CraftSim::NextUnit(Random)) * static_cast<double>(Most)); };
		// Out of 100, in the order of EDo.
		constexpr int Weights[] = { 33, 17, 17, 8, 3, 5, 4, 2, 7, 2, 2 };
		constexpr FSec Edges[] = { 59, 60, 599, 600, 601, 899, 900, 901, Hour - 1, Hour, Day - 1, Day, Day + 1, 7 * Day - 1, 7 * Day, 14 * Day };
		std::vector<FAction> Actions;
		for (int Index = 0; Index < Count; ++Index)
		{
			std::int64_t Pick = Below(100);
			int Kind = 0;
			while (Pick >= Weights[Kind])
			{
				Pick -= Weights[Kind++];
			}
			FAction Action{ static_cast<EDo>(Kind), static_cast<int>(Below(Members)), Below(1'000'000) };
			if (Action.Do == EDo::Wait)
			{
				const std::int64_t Range = Below(100);
				Action.N = Range < 15 ? Edges[Below(static_cast<std::int64_t>(std::size(Edges)))]
					: Range < 45 ? 1 + Below(15 * Minute)
					: Range < 70 ? 15 * Minute + Below(3 * Hour)
					: Range < 93 ? 3 * Hour + Below(27 * Hour)
					: 30 * Hour + Below(18 * Day);
			}
			Actions.push_back(Action);
		}
		Actions.push_back({ EDo::Join, 0, 1 }); // so the last absence is added up too
		return Actions;
	}

	// What a Money action's number stands for.
	struct FMoneyChoice
	{
		FCents Jar = 0;
		FCents Hidden = 0;
		int BagsOut = 0;
		int BagsHidden = 0;
		int Rent = 0;       // 0: as it is; 1: paid up and due in RentDays; 2: RentDays nights late
		int RentDays = 0;
	};

	FMoneyChoice MoneyOf(std::int64_t N)
	{
		constexpr FCents Jar[] = { 0, 5'000, 90'000, 500'000 };
		constexpr FCents Hidden[] = { 0, 30'000, 50'000, 60'000, 200'000 };
		FMoneyChoice Choice;
		Choice.Jar = Jar[N % 4];
		Choice.BagsOut = static_cast<int>(N / 4 % 8);
		Choice.Hidden = Hidden[N / 32 % 5];
		Choice.BagsHidden = static_cast<int>(N / 160 % 6);
		Choice.Rent = static_cast<int>(N / 7 % 3);
		const int Most = Trade().Rules.EvictionDaysLate;
		Choice.RentDays = Choice.Rent == 1 ? static_cast<int>(N / 21 % 3) : (Most > 0 ? 1 + static_cast<int>(N / 21 % Most) : 0);
		return Choice;
	}

	// A warrant as the test knows it: since when it waits for its target, and how long they've
	// been on since.
	struct FKnown
	{
		bool bKnown = false;
		std::int64_t ApprovedMinute = 0;
		CaseSim::EWarrant Type = CaseSim::EWarrant::Search;
		bool bWaiting = false;
		FSec OnSince = 0;
		FSec GoneAt = 0; // an arrest: since when its suspect has been seen gone; 0 while they're on
	};

	struct FReached
	{
		int Raids = 0;
		int FullSearches = 0;
		int WaitedLive = 0; // waiting warrants played once their target was back long enough
		int Vacations = 0;
		int Restarts = 0;
		int DownHours = 0;
		int AwayHours = 0;
		int DaysSkipped = 0; // whole days a crew's world stood still, skipped on the way back
		int Evictions = 0;   // with rent owed from before they left
	};

	// One crew on one server, and the test's own account of it.
	struct FPlay
	{
		FAway Away;
		FSec Now = Start;  // the time the server has been up for, which is all the time there is here
		FSec Down = 0;     // how long it has been down in all: its own clock is ahead of Now by this
		FSec Wall() const { return Now + Down; } // what the server's clock says, and all the model is told
		bool bOn[Members] = {};
		CaseSim::FCase Files[Members];
		EconomySim::FEconomy Economy;
		std::vector<CraftSim::FBag> Shelf;
		StashSim::FStash Stash;
		LaunderingSim::FMoney Money;
		CraftSim::FRandom Random;
		CustodySim::FHeard Heard;

		FSec LeftAt = 0; // when the last member left; 0 while somebody is on
		FSec SeenAt = Start;
		int Declared = 0;  // vacation days declared and not spent
		int LeftWith = 0;  // ...as this absence started
		FSec BusinessTime = 0; // of the absences that ended, up to the window
		FSec PoliceTime = 0;
		std::int64_t BusinessRun = 0; // all hours ever handed out
		std::int64_t PoliceRun = 0;
		std::int64_t AbsenceBusiness = 0; // of this absence
		std::int64_t AbsencePolice = 0;
		int Raids = 0; // of this absence
		FKnown Known[Members];
		FSec LiveTime = 0; // toward the next case hour while somebody is on
		std::vector<EconomySim::FBillState> BillsAtLeaving;
		int LeftDay = 0; // the crew's own day as the absence started

		FReached Reached;
		std::uint64_t Digest = 1469598103934665603ull;
		std::string Broken[PromiseCount]; // how each promise was first broken
		int BrokenAt[PromiseCount] = {};
		int Action = 0;

		explicit FPlay(std::uint32_t Seed)
			: Random(CraftSim::SeededRandom(Seed * 7919 + 1))
		{
			EconomySim::FEvents Events;
			Economy = EconomySim::NewEconomy(Trade(), StartMinute, Seed, Events);
			for (int Who = 0; Who < Members; ++Who)
			{
				Files[Who] = CaseSim::NewCase(CaseRules(), Seed * 31 + static_cast<std::uint32_t>(Who),
					{ CaseSim::ELinkKind::Person, static_cast<std::uint32_t>(Who + 1) }, Home, StartMinute);
			}
			Money = LaunderingSim::NewMoney(MoneyRules(), StartMinute);
			Money.Bank = Banked;
			Stock({ 90'000, 60'000, 6, 4, 0, 0 });
			Joined(Away, Rules(), Wall(), Today(), false);
			bOn[0] = true;
		}

		void Break(EPromise Promise, const std::string& How)
		{
			if (Broken[Promise].empty())
			{
				Broken[Promise] = How;
				BrokenAt[Promise] = Action;
			}
		}

		void Mix(std::int64_t Value)
		{
			Digest = (Digest ^ static_cast<std::uint64_t>(Value)) * 1099511628211ull;
		}

		bool AnyOn() const { return bOn[0] || bOn[1] || bOn[2]; }
		bool CountedAway() const { return !AnyOn() && LeftAt > 0 && Now - LeftAt >= static_cast<FSec>(Rules().OfflineAfterMinutes) * Minute; }
		int Today() const { return EconomySim::DayOf(Economy.Minute); }
		std::int64_t ServerMinute() const { return StartMinute + (Now - Start) / 60; }
		static FSec Window() { return static_cast<FSec>(Rules().RunWindowDays) * Day; }
		// The business time of this absence. A vacation starts once the crew counts as away; until
		// then no business hour runs with one declared, and a crew back sooner had ordinary time.
		FSec BusinessSoFar(bool bBack = false) const
		{
			const FSec Gone = LeftAt > 0 ? Now - LeftAt : 0;
			const bool bStarted = Gone >= static_cast<FSec>(Rules().OfflineAfterMinutes) * Minute;
			const FSec Vacation = LeftWith <= 0 ? 0 : bStarted ? std::min(Gone, LeftWith * Day) : bBack ? 0 : Gone;
			return std::min(Gone - Vacation, Window());
		}
		FSec PoliceSoFar() const { return LeftAt > 0 ? std::min(Now - LeftAt, Window()) : 0; }

		// What a player with a hand on the money might leave behind: the jar, the bags, the
		// hiding spot, and the rent paid up, nearly due, or a night or more behind.
		void Stock(const FMoneyChoice& Choice)
		{
			Economy.Cash = Choice.Jar;
			CraftSim::FBag Bag;
			Bag.TrueGrams = Bag.ShownGrams = Bag.TargetGrams = 3.5f;
			Shelf.assign(static_cast<size_t>(Choice.BagsOut), Bag);
			Stash = StashSim::FStash{};
			CraftSim::FCraftResult Work;
			Work.Finish = 0.9f;
			Work.OutputAmount = 1.f;
			StashSim::Build(Stash, StashRules(), Work, ServerMinute());
			FCents Spare = Choice.Hidden;
			if (Spare > 0)
			{
				StashSim::PutCash(Stash, StashRules(), Spare, Spare);
			}
			int Id = 0;
			for (int Index = 0; Index < Choice.BagsHidden; ++Index)
			{
				StashSim::PutBag(Stash, StashRules(), Bag, Id);
			}
			if (!Economy.Bills.empty() && Choice.Rent == 1)
			{
				Economy.Bills.front() = { Today() + Choice.RentDays, 0 };
			}
			else if (!Economy.Bills.empty() && Choice.Rent == 2 && Choice.RentDays > 0)
			{
				Economy.Bills.front() = { Today() - Choice.RentDays, Choice.RentDays };
			}
		}

		CustodySim::FHoldings Has()
		{
			CustodySim::FHoldings All;
			All.Economy = &Economy;
			All.Setup = &Trade();
			All.Bags = &Shelf;
			All.Stash = &Stash;
			All.StashData = &StashRules();
			All.Money = &Money;
			All.MoneySetup = &MoneyRules();
			return All;
		}

		// The server asks what police do about one file, and does it.
		void Ask(int Who)
		{
			CaseSim::FCase& File = Files[Who];
			FKnown& Seen = Known[Who];
			const CaseSim::FWarrant Warrant = File.Warrant;
			const bool bArrest = Warrant.bActive && Warrant.Type == CaseSim::EWarrant::Arrest;
			if (!Warrant.bActive)
			{
				Seen = FKnown{};
			}
			else
			{
				if (!Seen.bKnown || Seen.ApprovedMinute != Warrant.ApprovedAtMinute || Seen.Type != Warrant.Type)
				{
					Seen = FKnown{ true, Warrant.ApprovedAtMinute, Warrant.Type, false, 0, 0 };
				}
				// Police begin waiting for a crew once it counts as away, and for an arrest's suspect
				// once they have been gone as long as that takes: a dropped connection isn't leaving.
				if (bArrest && bOn[Who])
				{
					Seen.GoneAt = 0;
				}
				else if (bArrest && Seen.GoneAt == 0)
				{
					Seen.GoneAt = !AnyOn() && LeftAt > 0 ? LeftAt : Now;
				}
				Seen.bWaiting = Seen.bWaiting || CountedAway()
					|| (bArrest && !bOn[Who] && Now - Seen.GoneAt >= static_cast<FSec>(Rules().OfflineAfterMinutes) * Minute);
			}

			const EServe How = AwaySim::Step(Away, Rules(), Ids[Who], bOn[Who], File, Wall());
			Mix(static_cast<std::int64_t>(How));
			if (bArrest && How != EServe::Wait && (How != EServe::Live || !bOn[Who]))
			{
				Break(NoArrest, std::string("an arrest warrant for ") + Ids[Who] + (bOn[Who] ? " was served on paper" : " was served while they were away"));
			}
			if (How == EServe::Live)
			{
				if (Seen.bWaiting)
				{
					const bool bThere = bArrest ? bOn[Who] : AnyOn();
					if (!bThere || Seen.OnSince < static_cast<FSec>(Rules().LoginGraceMinutes) * Minute)
					{
						Break(GraceFirst, std::string("police came live for ") + Ids[Who] + "'s waiting " + (bArrest ? "arrest" : "search")
							+ " warrant after " + std::to_string(Seen.OnSince) + " s of their time on");
					}
					++Reached.WaitedLive;
				}
				File.Warrant = CaseSim::FWarrant{}; // played, so it's gone from the file
			}
			else if (How == EServe::Paper || How == EServe::FullSearch)
			{
				Raid(Who, How);
			}
		}

		void Raid(int Who, EServe How)
		{
			CaseSim::FCase& File = Files[Who];
			FFinds Finds;
			const float Roll = CraftSim::NextUnit(Random);
			Finds.bGrowInSight = Roll < 0.5f;
			Finds.bPackagingInSight = Roll < 0.3f;
			Finds.bCaseNamesStash = CraftSim::NextUnit(Random) < 0.6f;
			const bool bEmpty = !AnyOn() && LeftAt > 0;
			const bool bArrest = File.Warrant.bActive && File.Warrant.Type == CaseSim::EWarrant::Arrest;
			const FCents HiddenBefore = Stash.Cash;
			const size_t BagsBefore = Stash.Bags.size();
			const FRaid Done = ServeWhileAway(Away, Rules(), Ids[Who], How, Wall(), Finds, Has(), CustodyRules(), Carryover(), File, CaseRules(), Random, Heard);
			Mix(Done.bServed);
			if (!Done.bServed)
			{
				return;
			}
			Mix(Done.Lost.JarCash + Done.Lost.StashCash);
			Mix(Done.Lost.Bags);
			++Reached.Raids;
			Reached.FullSearches += How == EServe::FullSearch ? 1 : 0;
			if (!bEmpty)
			{
				Break(EmptyHome, "a home was raided as empty while somebody was on");
			}
			if (bArrest)
			{
				Break(NoArrest, "an arrest warrant was served on an empty home");
			}
			if (++Raids > 1)
			{
				Break(EmptyHome, "a second raid in one absence");
			}
			const FCents KeepCash = std::min(HiddenBefore, static_cast<FCents>(std::llround(static_cast<double>(Rules().SecureCashUSD) * 100.0)));
			const size_t KeepBags = std::min(BagsBefore, static_cast<size_t>(Rules().SecureBags));
			if (Stash.Cash < KeepCash || Stash.Bags.size() < KeepBags)
			{
				Break(EmptyHome, "the raid left " + std::to_string(Stash.Cash) + " cents and " + std::to_string(Stash.Bags.size()) + " bags hidden");
			}
			if (Done.Lost.CleanMoney != 0)
			{
				Break(BankAlone, "the raid took clean money");
			}
			if (Done.Lost.JarCash < 0 || Done.Lost.StashCash < 0 || Done.Lost.Bags < 0 || Done.Lost.Grams < 0.f)
			{
				Break(NeverNegative, "a raid took a negative amount");
			}
		}

		// Whatever hours are due now, run.
		void CatchUp()
		{
			const int Business = TakeBusinessHours(Away, Rules(), Wall());
			const int Police = TakePoliceHours(Away, Rules(), Wall());
			Mix(Business);
			Mix(Police);
			if (Business < 0 || Police < 0)
			{
				Break(NeverNegative, "negative hours");
			}
			if (AnyOn() && (Business != 0 || Police != 0))
			{
				Break(HoursOnce, "away hours were handed out while somebody was on");
			}
			AbsenceBusiness += Business;
			AbsencePolice += Police;
			BusinessRun += Business;
			PoliceRun += Police;
			Reached.AwayHours += Business + Police;
			// Never an hour that hasn't passed, in this absence or in all of them.
			if (BusinessRun * Hour > BusinessTime + BusinessSoFar())
			{
				Break(HoursOnce, "more business hours than real time: " + std::to_string(AbsenceBusiness) + " for " + std::to_string(BusinessSoFar()) + " s");
			}
			if (PoliceRun * Hour > PoliceTime + PoliceSoFar() || AbsencePolice * Hour - PoliceSoFar() >= Hour)
			{
				Break(HoursOnce, "more police hours than real time: " + std::to_string(AbsencePolice) + " for " + std::to_string(PoliceSoFar()) + " s");
			}
			for (int Index = 0; Index < Business; ++Index)
			{
				EconomySim::FEvents Events;
				// The header: nobody is evicted in an away hour, unless rent from before they left is still unpaid.
				const bool bOwed = OwedOnLeaving(Economy, Away.LeftDay);
				if (bOwed != OwedAtLeaving())
				{
					Break(LateAsLate, bOwed ? "rent counts as owed on leaving that wasn't" : "rent owed on leaving stopped counting, unpaid");
				}
				EconomySim::AdvanceTo(Economy, bOwed ? Trade() : AwayTrade(), Economy.Minute + 60, Events);
				Evicted(bOwed, "in an away hour");
			}
			for (int Index = 0; Index < Police; ++Index)
			{
				for (int Who = 0; Who < Members; ++Who)
				{
					CaseSim::AdvanceGameHour(Files[Who], CaseRules());
					Ask(Who);
				}
			}
		}

		void Check()
		{
			if (Money.Bank != Banked)
			{
				Break(BankAlone, "the bank holds " + std::to_string(Money.Bank) + " cents");
			}
			const FReport& Report = Away.Report;
			bool bBelow = BelowZero(Away) || Economy.Cash < 0 || Stash.Cash < 0 || Away.Online < 0 || Away.BusinessHoursRun < 0 || Away.PoliceHoursRun < 0
				|| Away.VacationDays < 0 || Away.LeftAt < 0 || Report.AwayHours < 0 || Report.BusinessHours < 0
				|| Report.PoliceHours < 0 || Report.CashTaken < 0 || Report.BagsTaken < 0 || Report.GramsTaken < 0.f
				|| Report.RegularsDriftPercent < 0.f || Report.TurfLeftPercent < 0.f;
			for (const EconomySim::FBillState& Bill : Economy.Bills)
			{
				bBelow = bBelow || Bill.DaysLate < 0;
			}
			if (bBelow)
			{
				Break(NeverNegative, "something went below zero");
			}
		}

		// One server tick.
		void Tick()
		{
			Beat(Away, Wall(), Today()); // the header: on every tick, whether or not anybody is on
			if (AnyOn())
			{
				SeenAt = Now;
			}
			CatchUp();
			for (int Who = 0; Who < Members; ++Who)
			{
				Ask(Who);
			}
			Check();
		}

		// Time goes by, and the server ticks: often while somebody is on, hourly while nobody is.
		void Pass(FSec Total)
		{
			for (FSec Done = 0; Done < Total;)
			{
				const bool bSomebody = AnyOn();
				const FSec Gap = std::min(Total - Done, bSomebody ? (Done < 30 * Minute ? Minute : 10 * Minute) : Hour);
				Now += Gap;
				Done += Gap;
				CountOn(Gap);
				if (bSomebody)
				{
					for (LiveTime += Gap; LiveTime >= Hour; LiveTime -= Hour)
					{
						for (int Who = 0; Who < Members; ++Who)
						{
							CaseSim::AdvanceGameHour(Files[Who], CaseRules());
						}
						LiveHour();
					}
				}
				Tick();
			}
		}

		// The crew's clock runs with the server's while they're there, rent and all. Losing the
		// room then is the ordinary game, not this test's business: they start over.
		void LiveHour()
		{
			EconomySim::FEvents Events;
			EconomySim::AdvanceTo(Economy, Trade(), ServerMinute(), Events);
			if (Economy.bEvicted)
			{
				Economy.bEvicted = false;
				for (EconomySim::FBillState& Bill : Economy.Bills)
				{
					Bill = { Today() + 7, 0 };
				}
			}
		}

		// Is rent from before they left still unpaid? Worked out here from the bills as they were
		// on leaving: such a bill is still owed until its due day has moved.
		bool OwedAtLeaving() const
		{
			bool bOwed = false;
			for (size_t Index = 0; Index < std::min(Economy.Bills.size(), BillsAtLeaving.size()); ++Index)
			{
				bOwed = bOwed || (BillsAtLeaving[Index].NextDueDay < LeftDay && Economy.Bills[Index].NextDueDay < LeftDay);
			}
			return bOwed;
		}

		// Losing the room with rent owed from before is the ordinary game, not this test's business:
		// they start over. Losing it in an absence that owed nothing breaks a promise.
		void Evicted(bool bOwed, const char* When)
		{
			if (!Economy.bEvicted)
			{
				return;
			}
			if (!bOwed)
			{
				Break(NoEviction, std::string("evicted ") + When + " with nothing owed on leaving, on day " + std::to_string(Today()));
			}
			Reached.Evictions += bOwed ? 1 : 0;
			Economy.bEvicted = false;
			for (EconomySim::FBillState& Bill : Economy.Bills)
			{
				Bill = { Today() + 7, 0 };
			}
			BillsAtLeaving = Economy.Bills;
		}

		void CountOn(FSec Gap)
		{
			for (int Who = 0; Who < Members; ++Who)
			{
				FKnown& Seen = Known[Who];
				if (Seen.bWaiting && (Seen.Type == CaseSim::EWarrant::Arrest ? bOn[Who] : AnyOn()))
				{
					Seen.OnSince += Gap;
				}
			}
		}

		void StartAbsence(FSec At)
		{
			LeftAt = At;
			LeftWith = Declared;
			AbsenceBusiness = 0;
			AbsencePolice = 0;
			BillsAtLeaving = Economy.Bills;
			LeftDay = Today();
			Raids = 0; // one raid an absence, however short the absence
		}

		void Join(int Who, bool bDealers)
		{
			if (bOn[Who])
			{
				return;
			}
			const bool bWasEmpty = !AnyOn();
			const bool bAbsent = CountedAway();
			if (bWasEmpty)
			{
				CatchUp(); // the header: catch up before calling Joined
				// All of it ran, to within the hour that hasn't finished.
				// With a vacation declared, a crew back before it started had its business hours held:
				// they run in the next absence. Otherwise every hour of every absence has run by now.
				const bool bHeld = LeftWith > 0 && !bAbsent;
				if ((!bHeld && BusinessTime + BusinessSoFar(true) - BusinessRun * Hour >= Hour) || AbsencePolice * Hour - PoliceSoFar() <= -Hour)
				{
					Break(HoursOnce, "hours lost: " + std::to_string(AbsenceBusiness) + " for " + std::to_string(BusinessSoFar(true)) + " s of business, "
						+ std::to_string(AbsencePolice) + " for " + std::to_string(PoliceSoFar()) + " s of police");
				}
				BusinessTime += BusinessSoFar(true);
				PoliceTime += PoliceSoFar();
				AbsenceBusiness = 0;
				AbsencePolice = 0;
			}
			const FCameBack Back = Joined(Away, Rules(), Wall(), Today(), bDealers);
			Mix(Back.bWasAway);
			if (Back.bWasAway != (bWasEmpty && bAbsent))
			{
				Break(HoursOnce, Back.bWasAway ? "came back as away from a crew that wasn't" : "came back as never away from a crew that was");
			}
			if (Back.RegularsDriftPercent < 0.f || Back.TurfLeftPercent < 0.f)
			{
				Break(NeverNegative, "came back to a negative amount");
			}
			bOn[Who] = true;
			SeenAt = Now;
			if (bWasEmpty)
			{
				LeftAt = 0;
				if (bAbsent)
				{
					Raids = 0;
					Declared = LeftWith > 0 ? 0 : Declared;
					for (FKnown& Seen : Known)
					{
						Seen.bWaiting = Seen.bKnown;
					}
				}
				ComeBack(Back);
			}
			Ask(Who); // the header: on every tick
		}

		// The header's step 4: the crew's own clocks catch up with the server's. Whole days are
		// skipped with every date moved, and what is left of a day is run.
		void ComeBack(const FCameBack& Back)
		{
			const bool bOwed = OwedAtLeaving();
			const std::int64_t Behind = std::max<std::int64_t>(ServerMinute() - Economy.Minute, 0);
			const int Skipped = Back.bWasAway ? static_cast<int>(Behind / EconomySim::MinutesPerDay) : 0;
			const std::vector<EconomySim::FBillState> Shut = Economy.Bills;
			EconomySim::FEvents Events;
			BringEconomyBack(Economy, Trade(), Back, ServerMinute(), Events);
			Mix(Skipped);
			Reached.DaysSkipped += Skipped;
			if (Economy.Minute < ServerMinute())
			{
				Break(HoursOnce, "the crew's clock is still behind the server's after coming back");
			}
			Evicted(bOwed || !Back.bWasAway, "on the way back");
			for (size_t Index = 0; Index < std::min(std::min(Economy.Bills.size(), BillsAtLeaving.size()), Shut.size()); ++Index)
			{
				const EconomySim::FBillState& Bill = Economy.Bills[Index];
				const bool bWaited = BillsAtLeaving[Index].NextDueDay >= LeftDay;
				const bool bUnpaid = Bill.NextDueDay == BillsAtLeaving[Index].NextDueDay + Skipped;
				if (Back.bWasAway && bWaited && Bill.DaysLate != 0)
				{
					Break(LateAsLate, "a bill that wasn't overdue on leaving is " + std::to_string(Bill.DaysLate) + " nights late on the way back");
				}
				if (!bWaited && bUnpaid && Bill.DaysLate < BillsAtLeaving[Index].DaysLate)
				{
					Break(LateAsLate, "a bill " + std::to_string(BillsAtLeaving[Index].DaysLate) + " nights late on leaving is " + std::to_string(Bill.DaysLate)
						+ " late on the way back, unpaid");
				}
				if (Bill.NextDueDay < Shut[Index].NextDueDay + Skipped)
				{
					Break(LateAsLate, "a bill's due day moved by fewer days than the " + std::to_string(Skipped) + " that were skipped");
				}
			}
			// Each case file the same way. The warrant police hold is known by the minute a judge
			// signed it, which moves with the file.
			for (int Member = 0; Member < Members; ++Member)
			{
				const std::int64_t Was = Files[Member].Warrant.ApprovedAtMinute;
				int Hours = BringCaseBack(Away, Ids[Member], Files[Member], ServerMinute());
				Known[Member].ApprovedMinute += Known[Member].bKnown && Files[Member].Warrant.bActive ? Files[Member].Warrant.ApprovedAtMinute - Was : 0;
				if (Hours < 0 || Hours >= 24 + 1)
				{
					Break(HoursOnce, "the way back handed a case file " + std::to_string(Hours) + " hours to run");
				}
				for (; Hours > 0; --Hours)
				{
					CaseSim::AdvanceGameHour(Files[Member], CaseRules());
					Ask(Member);
				}
			}
		}

		void Leave(int Who)
		{
			if (!bOn[Who])
			{
				return;
			}
			bOn[Who] = false;
			Left(Away, Rules(), Wall(), Today());
			SeenAt = Now;
			if (!AnyOn())
			{
				StartAbsence(Now);
			}
		}

		// The server goes down up to a minute after its last heartbeat, stays down for a while, and
		// reads its save. Whoever was on left when it came back: the time it was down, and the
		// moment before that the save never heard of, are nobody's time away. Nothing else here knows
		// it was ever down, so every promise is also checked against a server that never was.
		void Restart(FSec SinceBeat, FSec DownFor)
		{
			if (AnyOn())
			{
				Now += SinceBeat;
				CountOn(SinceBeat);
				++Reached.Restarts;
				for (bool& bMember : bOn)
				{
					bMember = false;
				}
				StartAbsence(Now);
				// Nobody left: the server did. They count as away at once, and a vacation they had
				// declared hasn't started.
				LeftAt = std::max<FSec>(Now - static_cast<FSec>(Rules().OfflineAfterMinutes) * Minute, 1);
				LeftWith = 0;
			}
			Down += DownFor;
			Reached.DownHours += static_cast<int>(DownFor / Hour);
			AfterLoad(Away, Rules(), Wall());
		}


		void Do(const FAction& Act)
		{
			switch (Act.Do)
			{
			case EDo::Wait:
				Pass(Act.N);
				break;
			case EDo::Join:
				Join(Act.Who, Act.N % 2 == 0);
				break;
			case EDo::Leave:
				Leave(Act.Who);
				break;
			case EDo::Sign:
			{
				CaseSim::FCase& File = Files[Act.Who];
				File.Warrant = CaseSim::FWarrant{};
				File.Warrant.bActive = true;
				File.Warrant.Type = Act.N % 3 == 0 ? CaseSim::EWarrant::Arrest : CaseSim::EWarrant::Search;
				File.Warrant.Place = File.Warrant.Type == CaseSim::EWarrant::Search ? Home : File.Suspect;
				File.Warrant.ApprovedAtMinute = File.Minute;
				File.Warrant.ServeAtMinute = File.Minute + (Act.N / 3 % 12) * 60;
				File.Warrant.ExpiresAtMinute = File.Warrant.ServeAtMinute + 3 * CaseSim::MinutesPerDay;
				break;
			}
			case EDo::Evidence:
				if (Act.N % 3 == 0)
				{
					CaseSim::RecordUndercoverBuy(Files[Act.Who], CaseRules(), 3.5f, 3'500, Home);
				}
				else if (Act.N % 3 == 1)
				{
					CaseSim::RecordEvidence(Files[Act.Who], CaseRules(), CaseSim::EEvidence::NeighborTip, 1.f, Home, CaseSim::EBasis::Report, 0);
				}
				else
				{
					CaseSim::RecordEvidence(Files[Act.Who], CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
				}
				break;
			case EDo::Serve: // out of turn: the rules must refuse unless it's due
				Raid(Act.Who, Act.N % 2 == 0 ? EServe::Paper : EServe::FullSearch);
				break;
			case EDo::Vacation:
			{
				const int Days = static_cast<int>(Act.N % 36);
				if (DeclareVacation(Away, Rules(), Days, Wall()) == EResult::Done)
				{
					Declared = Days;
					++Reached.Vacations;
				}
				break;
			}
			case EDo::Cancel:
				if (CancelVacation(Away, Rules()) == EResult::Done)
				{
					Declared = 0;
				}
				break;
			case EDo::Money:
				if (AnyOn()) // nobody moves money while away
				{
					Stock(MoneyOf(Act.N));
				}
				break;
			case EDo::Restart:
				Restart(Act.N % 60, DownFor(Act.N));
				break;
			case EDo::Read:
				ReadReport(Away);
				break;
			}
		}
	};

	FPlay Run(const std::vector<FAction>& Actions, std::uint32_t Seed)
	{
		FPlay Play(Seed);
		for (size_t Index = 0; Index < Actions.size(); ++Index)
		{
			Play.Action = static_cast<int>(Index);
			Play.Do(Actions[Index]);
			Play.Tick();
		}
		Play.Mix(Play.Economy.Cash);
		Play.Mix(Play.Economy.Minute);
		Play.Mix(Play.Stash.Cash);
		Play.Mix(static_cast<std::int64_t>(Play.Shelf.size() + Play.Stash.Bags.size()));
		Play.Mix(Play.Away.Report.CashTaken);
		Play.Mix(Play.Away.Report.AwayHours);
		for (const CaseSim::FCase& File : Play.Files)
		{
			Play.Mix(static_cast<std::int64_t>(File.RandomState));
			Play.Mix(File.ItemCount);
		}
		return Play;
	}

	// The fewest actions that still break the promise, and then the shortest waits.
	std::vector<FAction> Shrink(std::vector<FAction> Actions, std::uint32_t Seed, EPromise Promise)
	{
		const auto Breaks = [&](const std::vector<FAction>& Try) { return !Run(Try, Seed).Broken[Promise].empty(); };
		const auto Cut = [&]
		{
			Actions.resize(std::min(Actions.size(), static_cast<size_t>(Run(Actions, Seed).BrokenAt[Promise]) + 1));
			for (size_t Chunk = std::max<size_t>(Actions.size() / 2, 1); Chunk > 0; Chunk /= 2)
			{
				for (size_t At = 0; At < Actions.size();)
				{
					std::vector<FAction> Try = Actions;
					Try.erase(Try.begin() + static_cast<std::ptrdiff_t>(At), Try.begin() + static_cast<std::ptrdiff_t>(std::min(At + Chunk, Try.size())));
					if (Breaks(Try))
					{
						Actions = Try;
					}
					else
					{
						At += Chunk;
					}
				}
			}
		};
		Cut();
		for (size_t Index = 0; Index < Actions.size(); ++Index)
		{
			for (int Who = 0; Who < Members && Actions[Index].Do == EDo::Restart; ++Who)
			{
				std::vector<FAction> Try = Actions;
				Try[Index] = { EDo::Leave, Who, 0 };
				if (Breaks(Try))
				{
					Actions = Try;
				}
			}
			while (Index + 1 < Actions.size() && Actions[Index].Do == EDo::Wait && Actions[Index + 1].Do == EDo::Wait)
			{
				std::vector<FAction> Try = Actions;
				Try[Index].N += Try[Index + 1].N;
				Try.erase(Try.begin() + static_cast<std::ptrdiff_t>(Index) + 1);
				if (!Breaks(Try))
				{
					break;
				}
				Actions = Try;
			}
			if (Actions[Index].Do != EDo::Wait)
			{
				continue;
			}
			for (const FSec Shorter : { FSec{ 1 }, Minute, 10 * Minute, 15 * Minute, Hour, 4 * Hour, Day, 2 * Day, 4 * Day, 8 * Day })
			{
				std::vector<FAction> Try = Actions;
				Try[Index].N = Shorter;
				if (Shorter < Actions[Index].N && Breaks(Try))
				{
					Actions = Try;
					break;
				}
			}
		}
		Cut();
		return Actions;
	}

	std::string Spell(const std::vector<FAction>& Actions)
	{
		const auto Time = [](FSec Seconds)
		{
			std::string Out;
			for (const auto& [Size, Unit] : { std::pair<FSec, char>{ Day, 'd' }, { Hour, 'h' }, { Minute, 'm' }, { 1, 's' } })
			{
				if (Seconds >= Size)
				{
					Out += std::to_string(Seconds / Size) + Unit;
					Seconds %= Size;
				}
			}
			return Out;
		};
		std::string Out = "p1 joins";
		for (const FAction& Act : Actions)
		{
			const std::string Who = Ids[Act.Who];
			Out += ", ";
			switch (Act.Do)
			{
			case EDo::Wait: Out += "wait " + Time(Act.N); break;
			case EDo::Join: Out += Who + " joins" + (Act.N % 2 == 0 ? " (dealers)" : ""); break;
			case EDo::Leave: Out += Who + " leaves"; break;
			case EDo::Sign:
				Out += std::string(Act.N % 3 == 0 ? "arrest" : "search") + " warrant for " + Who + ", police in " + std::to_string(Act.N / 3 % 12) + "h";
				break;
			case EDo::Evidence: Out += "evidence on " + Who + " (" + std::to_string(Act.N % 3) + ")"; break;
			case EDo::Serve: Out += std::string(Act.N % 2 == 0 ? "paper" : "full") + " raid asked for " + Who; break;
			case EDo::Vacation: Out += "declare vacation " + std::to_string(Act.N % 36) + "d"; break;
			case EDo::Cancel: Out += "cancel vacation"; break;
			case EDo::Money:
			{
				const FMoneyChoice Choice = MoneyOf(Act.N);
				Out += "jar $" + std::to_string(Choice.Jar / 100) + ", hidden $" + std::to_string(Choice.Hidden / 100) + ", bags " + std::to_string(Choice.BagsOut)
					+ " out " + std::to_string(Choice.BagsHidden) + " hidden";
				if (Choice.Rent == 1)
				{
					Out += ", rent due in " + std::to_string(Choice.RentDays) + "d";
				}
				else if (Choice.Rent == 2)
				{
					Out += ", rent " + std::to_string(Choice.RentDays) + " nights late";
				}
				break;
			}
			case EDo::Restart: Out += "restart " + std::to_string(Act.N % 60) + "s after the last beat, down " + std::to_string(DownFor(Act.N)) + "s"; break;
			case EDo::Read: Out += "read report"; break;
			}
		}
		return Out;
	}

	struct FCampaign
	{
		std::string Broken[PromiseCount]; // the first seed that broke each, and its shortest sequence
		int Times[PromiseCount] = {};     // how many seeds broke it
		FReached Reached;
		std::vector<std::uint64_t> Digests;
	};

	const FCampaign& Campaign()
	{
		static const FCampaign Result = []
		{
			FCampaign Out;
			for (std::uint32_t Seed = 1; Seed <= Seeds; ++Seed)
			{
				const std::vector<FAction> Actions = Sequence(Seed, Length);
				const FPlay Play = Run(Actions, Seed);
				Out.Digests.push_back(Play.Digest);
				Out.Reached.Raids += Play.Reached.Raids;
				Out.Reached.FullSearches += Play.Reached.FullSearches;
				Out.Reached.WaitedLive += Play.Reached.WaitedLive;
				Out.Reached.Vacations += Play.Reached.Vacations;
				Out.Reached.Restarts += Play.Reached.Restarts;
				Out.Reached.DownHours += Play.Reached.DownHours;
				Out.Reached.DaysSkipped += Play.Reached.DaysSkipped;
				Out.Reached.Evictions += Play.Reached.Evictions;
				Out.Reached.AwayHours += Play.Reached.AwayHours;
				for (int Promise = 0; Promise < PromiseCount; ++Promise)
				{
					if (Play.Broken[Promise].empty())
					{
						continue;
					}
					++Out.Times[Promise];
					if (Out.Broken[Promise].empty())
					{
						const std::vector<FAction> Short = Shrink(Actions, Seed, static_cast<EPromise>(Promise));
						Out.Broken[Promise] = "seed " + std::to_string(Seed) + ", " + std::to_string(Short.size()) + " actions: " + Spell(Short)
							+ " -> " + Run(Short, Seed).Broken[Promise];
					}
				}
			}
			return Out;
		}();
		return Result;
	}

	void Expect(EPromise Promise)
	{
		const FCampaign& Result = Campaign();
		EXPECT_TRUE(Result.Times[Promise] == 0, std::to_string(Result.Times[Promise]) + " seeds broke it; " + Result.Broken[Promise]);
	}
}

SIM_TEST("away fuzz: no hour runs twice and every absence runs its real time")
{
	Expect(HoursOnce);
}

SIM_TEST("away fuzz: the bank is never touched")
{
	Expect(BankAlone);
}

SIM_TEST("away fuzz: an empty home is raided once an absence at most and keeps its secure floor")
{
	Expect(EmptyHome);
}

SIM_TEST("away fuzz: nobody is arrested while away")
{
	Expect(NoArrest);
}

SIM_TEST("away fuzz: no live police before ten minutes of the target's time on since waiting")
{
	Expect(GraceFirst);
}

SIM_TEST("away fuzz: nobody is evicted in away hours")
{
	Expect(NoEviction);
}

SIM_TEST("away fuzz: rent is no later on the way back than on leaving")
{
	Expect(LateAsLate);
}

SIM_TEST("away fuzz: nothing goes below zero")
{
	Expect(NeverNegative);
}

SIM_TEST("away fuzz: the same seed plays the same twice")
{
	for (std::uint32_t Seed = 1; Seed <= SeedsPlayedTwice; ++Seed)
	{
		EXPECT_TRUE(Run(Sequence(Seed, Length), Seed).Digest == Campaign().Digests[Seed - 1], "seed " + std::to_string(Seed) + " played differently");
	}
}

SIM_TEST("away fuzz: the sequences reach raids, waiting warrants, vacations and restarts")
{
	const FReached& Reached = Campaign().Reached;
	EXPECT_TRUE(Reached.Raids > 50 && Reached.FullSearches > 5 && Reached.WaitedLive > 50 && Reached.Vacations > 50 && Reached.Restarts > 50 && Reached.DownHours > 1'000 && Reached.AwayHours > 10'000
		&& Reached.DaysSkipped > 0 && Reached.Evictions > 0,
		"raids " + std::to_string(Reached.Raids) + ", full searches " + std::to_string(Reached.FullSearches) + ", waited " + std::to_string(Reached.WaitedLive)
			+ ", vacations " + std::to_string(Reached.Vacations) + ", restarts " + std::to_string(Reached.Restarts) + ", away hours " + std::to_string(Reached.AwayHours)
			+ ", days skipped " + std::to_string(Reached.DaysSkipped) + ", evictions with rent owed " + std::to_string(Reached.Evictions));
}
