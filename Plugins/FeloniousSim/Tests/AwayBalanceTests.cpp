// Balance checks for the rules for while you're away: whole absences played through
// Away/AwayModel.h together with the real crew, bills, case file and raid, in the order the
// header gives the server. The model tests (AwayModelTests.cpp) check each rule by itself.
//
// The game's glue for an away server doesn't exist yet, so these stand in for it:
// - One real hour away is one in-game hour. After the window the crew's clocks stand still.
// - Somebody selling (a runner) takes each order texted and serves it on their shift.
// - Wages are paid while away only by a manager at work (docs/design/crew.md), rent money kept aside.
// - EvictionDaysLate is the full game's 3 (DT_GameRules), the kindest of the economy rules.
// - A raid is the worst one: the grow is in sight and the case file knows the hiding spot.
// Run them with: bash Tools/test-sim.sh

#include "AwayData.h"
#include "CaseData.h"
#include "CrewData.h"
#include "CustodyData.h"
#include "EconomyData.h"
#include "LaunderingData.h"
#include "SkillData.h"
#include "StashData.h"
#include "TestFramework.h"

#include "Away/AwayModel.h"
#include "Case/CaseModel.h"
#include "Crew/CrewModel.h"
#include "Economy/EconomyModel.h"
#include "Progression/Carryover.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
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
		static const CaseSim::FData Loaded = SimTest::LoadCaseData(Data(), "Update2").Data;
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
	const SimTest::FCrewDataLoad& Workers()
	{
		static const SimTest::FCrewDataLoad Loaded = SimTest::LoadCrewData(Data(), "Update2");
		return Loaded;
	}
	const EconomySim::FSetup& Setup()
	{
		static const EconomySim::FSetup Loaded = []
		{
			EconomySim::FSetup Trade = SimTest::LoadEconomyData(Data(), "VersionOne", 3).Setup;
			Trade.Rules.EvictionDaysLate = 3; // FullGame's row of DT_GameRules
			return Trade;
		}();
		return Loaded;
	}
	// What the server runs the away hours with: nobody is evicted while away.
	const EconomySim::FSetup& AwaySetup()
	{
		static const EconomySim::FSetup Loaded = SetupForAwayHours(Setup());
		return Loaded;
	}

	constexpr FSec Hour = 60 * 60;
	constexpr FSec Day = 24 * Hour;
	constexpr FSec Start = 1'000'000'000;
	constexpr std::int64_t StartMinute = 9 * 24 * 60 + 9 * 60; // day 10, 09:00
	constexpr std::uint32_t Post = 77;
	constexpr CaseSim::FLink Me{ CaseSim::ELinkKind::Person, 1 };
	constexpr CaseSim::FLink Home{ CaseSim::ELinkKind::Place, 10 };

	enum class EStaff { None, Helpers, Dealers, Managed };
	constexpr const char* StaffNames[] = { "no staff", "helpers, no dealers", "2 dealers", "manager + 2 dealers" };

	struct FTally
	{
		FCents Sales = 0;
		FCents Wages = 0;
		FCents Rent = 0;
		int Served = 0;
		int RentDue = 0; // bills that came due, counted once each
		int Raids = 0;
		int Quits = 0;
		bool bRentMissed = false;
	};

	struct FWorld
	{
		EconomySim::FEconomy Economy;
		CrewSim::FCrew Crew;
		CaseSim::FCase File;
		FAway Away;
		std::vector<CraftSim::FBag> Shelf;
		StashSim::FStash Stash;
		StashSim::FData StashData = SimTest::LoadStashData(Data(), "FullDemo").Data;
		LaunderingSim::FSetup MoneySetup = SimTest::LoadMoneyRules(Data(), "Standard").Setup;
		LaunderingSim::FMoney Money;
		CraftSim::FRandom Random = CraftSim::SeededRandom(3);
		CustodySim::FHeard Heard;
		std::vector<FCents> Orders; // taken by a dealer and not served yet, at their price
		float DealerWork = 0.f;     // part of an order done
		FSec Now = Start;
		FTally Tally;

		explicit FWorld(EStaff Staff)
		{
			EconomySim::FEvents Events;
			Economy = EconomySim::NewEconomy(Setup(), StartMinute, 7, Events);
			Economy.Cash = 90'000;
			for (EconomySim::FBillState& Bill : Economy.Bills)
			{
				Bill.NextDueDay = 14; // paid up: next due at the end of day 14
			}
			Crew = CrewSim::NewCrew(Workers().Data, 11, StartMinute);
			if (Staff == EStaff::Helpers)
			{
				Hire("TrimHand");
				Hire("GardenHand");
			}
			else if (Staff != EStaff::None)
			{
				Hire("Tobes");
				Hire("StreetHand");
				if (Staff == EStaff::Managed)
				{
					const int Manager = Hire("Wren");
					EXPECT_TRUE(CrewSim::Promote(Crew, Workers().Data, Manager) == CrewSim::EResult::Done, "Wren manages");
				}
			}
			File = CaseSim::NewCase(CaseRules(), 5, Me, Home, StartMinute);
			Restock();
			CraftSim::FCraftResult Work;
			Work.Finish = 0.9f;
			Work.OutputAmount = 1.f;
			EXPECT_TRUE(StashSim::Build(Stash, StashData, Work, StartMinute) == StashSim::EResult::Done, "a stash under the floor");
			int Id = 0;
			StashSim::FCents Jar = 200'000;
			for (int Index = 0; Index < 4; ++Index)
			{
				EXPECT_TRUE(StashSim::PutBag(Stash, StashData, Shelf.front(), Id) == StashSim::EResult::Done, "a bag under the floor");
			}
			EXPECT_TRUE(StashSim::PutCash(Stash, StashData, Jar, 200'000) == StashSim::EResult::Done, "and $2,000");
			Money = LaunderingSim::NewMoney(MoneySetup, StartMinute);
			Money.Bank = 100'000;
			Joined(Away, Rules(), Now, EconomySim::DayOf(Economy.Minute), false);
		}

		int Hire(const char* Name)
		{
			const int Row = Workers().HireRow(Name);
			int Worker = 0;
			EXPECT_TRUE(CrewSim::Hire(Crew, Workers().Data, Row, 1, Post, CrewSim::PayToStart(Workers().Data, Row), Worker) == CrewSim::EResult::Done, Name);
			return Worker;
		}

		void Restock()
		{
			CraftSim::FBag Bag;
			Bag.TrueGrams = Bag.ShownGrams = Bag.TargetGrams = 3.5f;
			Shelf.assign(40, Bag);
		}

		// Trouble brewing: enough on file for a judge to sign a search within a few days.
		void HeatUp()
		{
			CaseSim::RecordUndercoverBuy(File, CaseRules(), 3.5f, 3'500, Home);
			CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::NeighborTip, 1.f, Home, CaseSim::EBasis::Report, 0);
			CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
			CaseSim::RecordEvidence(File, CaseRules(), CaseSim::EEvidence::PlainView, 1.f, Home, CaseSim::EBasis::PlainView, 0);
		}

		std::vector<int> Dealers() const
		{
			std::vector<int> Ids;
			for (const CrewSim::FWorker& Worker : Crew.Workers)
			{
				if (Worker.Status == CrewSim::EStatus::Working && Worker.Role == CrewSim::ERole::Runner)
				{
					Ids.push_back(Worker.Id);
				}
			}
			return Ids;
		}

		void PayIfAble(int Worker, FCents Due)
		{
			const FCents Rent = Setup().Bills.front().Amount;
			FCents Paid = 0;
			FCents Tax = 0;
			if (Due > 0 && Economy.Cash - Rent >= Due
				&& CrewSim::Pay(Crew, Workers().Data, Worker, Due, CrewSim::EPay::Cash, Paid, Tax) == CrewSim::EResult::Done)
			{
				Economy.Cash -= Paid;
				Tally.Wages += Paid;
			}
		}

		void CountBills(const EconomySim::FEvents& Events)
		{
			for (const EconomySim::FEvent& Event : Events)
			{
				if (Event.Type == EconomySim::EEventType::BillPaid)
				{
					Tally.Rent += Event.Amount;
					Tally.RentDue += Tally.bRentMissed ? 0 : 1;
					Tally.bRentMissed = false;
				}
				else if (Event.Type == EconomySim::EEventType::BillMissed)
				{
					Tally.RentDue += Tally.bRentMissed ? 0 : 1; // the same bill, night after night
					Tally.bRentMissed = true;
				}
			}
		}

		// One in-game hour of staff, shops and bills.
		void BusinessHour(bool bAway)
		{
			Crew.bBossAway = bAway;
			const std::vector<int> Selling = Dealers();
			for (const int Id : Selling)
			{
				CrewSim::SetWork(Crew, Workers().Data, Id, static_cast<float>(Orders.size()) / static_cast<float>(Selling.size()));
			}

			EconomySim::FEvents Events;
			// Nobody is evicted in an away hour, unless rent from before they left is still unpaid.
			const bool bSheltered = bAway && !OwedOnLeaving(Economy, Away.LeftDay);
			EconomySim::AdvanceTo(Economy, bSheltered ? AwaySetup() : Setup(), Economy.Minute + 60, Events);
			CountBills(Events);
			for (const EconomySim::FEvent& Event : Events)
			{
				if (Selling.empty() || Event.Type != EconomySim::EEventType::OrderTexted)
				{
					continue;
				}
				const auto Order = std::find_if(Economy.Orders.begin(), Economy.Orders.end(), [&Event](const EconomySim::FOrder& Open) { return Open.Id == Event.OrderId; });
				if (Order != Economy.Orders.end())
				{
					const float Grams = Setup().PackageSizes[static_cast<size_t>(Order->Package)].Grams;
					const FCents Price = static_cast<FCents>(static_cast<double>(Economy.PricePerGram) * static_cast<double>(Grams));
					EconomySim::FCustomerState& Buyer = Economy.Customers[static_cast<size_t>(Order->Customer)];
					Buyer.Urge = std::max(0.0, Buyer.Urge - 1.0);
					Buyer.BudgetLeft = std::max<FCents>(0, Buyer.BudgetLeft - Price);
					Orders.push_back(Price);
					Economy.Orders.erase(Order);
				}
			}

			CrewSim::FEvents Shifts;
			CrewSim::FSignals Signals;
			CrewSim::AdvanceTo(Crew, Workers().Data, Crew.Minute + 60, Shifts, Signals);
			CaseSim::RecordCrewSignals(File, CaseRules(), Signals.data(), static_cast<int>(Signals.size()), 0);
			for (const CrewSim::FEvent& Event : Shifts)
			{
				if (Event.Type == CrewSim::EEvent::ShiftDone && Event.Role == CrewSim::ERole::Runner && Event.Amount > 0.f)
				{
					DealerWork += Event.Amount;
					const float Kept = 1.f - Event.Lost / Event.Amount;
					while (DealerWork >= 1.f && !Orders.empty() && !Shelf.empty())
					{
						const FCents Take = static_cast<FCents>(static_cast<float>(Orders.front()) * Kept);
						Economy.Cash += Take;
						Tally.Sales += Take;
						++Tally.Served;
						Orders.erase(Orders.begin());
						Shelf.pop_back();
						DealerWork -= 1.f;
					}
					DealerWork = std::min(DealerWork, 1.f);
				}
				else if (Event.Type == CrewSim::EEvent::Left)
				{
					++Tally.Quits;
				}
				else if (Event.Type == CrewSim::EEvent::Payday && bAway && CrewSim::ManagerAtWork(Crew, Workers().Data))
				{
					PayIfAble(Event.Worker, Event.Cents);
				}
			}
		}

		CustodySim::FHoldings Has()
		{
			CustodySim::FHoldings All;
			All.Economy = &Economy;
			All.Setup = &Setup();
			All.Bags = &Shelf;
			All.Stash = &Stash;
			All.StashData = &StashData;
			All.Money = &Money;
			All.MoneySetup = &MoneySetup;
			All.Crew = &Crew;
			All.CrewData = &Workers().Data;
			return All;
		}

		// One tick of an away server: the case file's hours that are due, if any, then what
		// police do about it. Step is asked on every tick, hours or not.
		void PoliceTick(FSec At, int Hours)
		{
			for (int Run = 0; Run < Hours; ++Run)
			{
				CaseSim::AdvanceGameHour(File, CaseRules());
			}
			const EServe How = Step(Away, Rules(), "p1", false, File, At);
			if (How == EServe::Paper || How == EServe::FullSearch)
			{
				FFinds Finds;
				Finds.bGrowInSight = true;
				Finds.bCaseNamesStash = true;
				if (ServeWhileAway(Away, Rules(), "p1", How, At, Finds, Has(), CustodyRules(), Carryover(), File, CaseRules(), Random, Heard).bServed)
				{
					++Tally.Raids;
				}
			}
		}
	};

	struct FAbsent
	{
		int Business = 0;
		int Police = 0;
		int LeftDay = 0;
		int ReturnDay = 0;
		int Skipped = 0;                          // whole days the crew's world stood still, skipped on the way back
		std::vector<EconomySim::FBillState> Shut; // the bills as the away hours left them
		bool bArrestWaiting = false; // police come for them once the login grace is over
		FCameBack Back;
		FReport Report;
	};

	// Leaves, lets the server tick every hour, and comes back.
	FAbsent Absent(FWorld& World, FSec Length, int Vacation)
	{
		FAbsent Result;
		World.Tally.RentDue = 0;
		World.Tally.Raids = 0;
		World.Tally.bRentMissed = false;
		ReadReport(World.Away);
		if (Vacation > 0)
		{
			EXPECT_TRUE(DeclareVacation(World.Away, Rules(), Vacation, World.Now) == EResult::Done, "a vacation is declared");
		}
		const FSec LeftAt = World.Now;
		Result.LeftDay = EconomySim::DayOf(World.Economy.Minute);
		Left(World.Away, Rules(), LeftAt, Result.LeftDay);
		for (FSec Gone = Hour; Gone <= Length; Gone += Hour)
		{
			const FSec At = LeftAt + Gone;
			for (int Hours = TakeBusinessHours(World.Away, Rules(), At); Hours > 0; --Hours, ++Result.Business)
			{
				World.BusinessHour(true);
			}
			const int PoliceHours = TakePoliceHours(World.Away, Rules(), At);
			World.PoliceTick(At, PoliceHours);
			Result.Police += PoliceHours;
		}
		World.Now = LeftAt + Length;
		Result.Shut = World.Economy.Bills;

		// The server's clock moved on. The crew's own clocks catch up the way the header asks: whole
		// days skipped, the rest run. The staff's clock is still the server's to bring back.
		const std::int64_t ServerMinute = StartMinute + (World.Now - Start) / 60;
		Result.Skipped = static_cast<int>(std::max<std::int64_t>(ServerMinute - World.Economy.Minute, 0) / EconomySim::MinutesPerDay);
		Result.Back = Joined(World.Away, Rules(), World.Now, EconomySim::DayOf(World.Economy.Minute), !World.Dealers().empty());
		Result.Report = World.Away.Report;
		EconomySim::FEvents Events;
		BringEconomyBack(World.Economy, Setup(), Result.Back, ServerMinute, Events);
		World.CountBills(Events);
		Result.ReturnDay = EconomySim::DayOf(World.Economy.Minute);
		World.Crew.Minute = std::max(World.Crew.Minute, ServerMinute);
		for (int Run = BringCaseBack(World.Away, "p1", World.File, ServerMinute); Run > 0; --Run)
		{
			CaseSim::AdvanceGameHour(World.File, CaseRules());
			Step(World.Away, Rules(), "p1", true, World.File, World.Now);
		}
		Step(World.Away, Rules(), "p1", true, World.File, World.Now);
		const FSec Graced = World.Now + static_cast<FSec>(Rules().LoginGraceMinutes) * 60;
		Result.bArrestWaiting = Step(World.Away, Rules(), "p1", true, World.File, Graced) == EServe::Live
			&& World.File.Warrant.Type == CaseSim::EWarrant::Arrest;
		return Result;
	}

	// At home: every order is answered, served and haggled to the middle, and wages are paid.
	void Play(FWorld& World, int Days)
	{
		World.Crew.bBossAway = false;
		for (int Step10 = 0; Step10 < Days * 24 * 6; ++Step10)
		{
			EconomySim::FEvents Events;
			EconomySim::AdvanceTo(World.Economy, Setup(), World.Economy.Minute + 10, Events);
			World.CountBills(Events);
			std::vector<int> Ids;
			for (const EconomySim::FOrder& Order : World.Economy.Orders)
			{
				Ids.push_back(Order.Id);
			}
			for (const int Id : Ids)
			{
				const auto Order = std::find_if(World.Economy.Orders.begin(), World.Economy.Orders.end(), [Id](const EconomySim::FOrder& Open) { return Open.Id == Id; });
				if (Order == World.Economy.Orders.end())
				{
					continue;
				}
				EconomySim::FEvents Sale;
				if (Order->Status == EconomySim::EOrderStatus::Texted)
				{
					EconomySim::AnswerOrder(World.Economy, Setup(), Id, true, Sale);
				}
				else if (Order->Status == EconomySim::EOrderStatus::AtDoor && !World.Shelf.empty())
				{
					EconomySim::FBag Bag;
					Bag.Grams = Setup().PackageSizes[static_cast<size_t>(Order->Package)].Grams;
					Bag.Grade = PlantSim::EGrade::Good;
					const FCents Before = World.Economy.Cash;
					if (EconomySim::OfferBag(World.Economy, Setup(), Id, Bag, Sale) == EconomySim::EOfferResult::Haggling)
					{
						EconomySim::AnswerHaggle(World.Economy, Setup(), Id, EconomySim::EHaggleAnswer::MeetInMiddle, Sale);
					}
					if (World.Economy.Cash > Before)
					{
						World.Tally.Sales += World.Economy.Cash - Before;
						++World.Tally.Served;
						World.Shelf.pop_back();
					}
				}
			}
		}
		World.Crew.Minute = World.Economy.Minute;
		World.File.Minute = std::max(World.File.Minute, World.Economy.Minute / 60 * 60);
		World.Now = std::max(World.Now, Start + (World.Economy.Minute - StartMinute) * 60);
		for (const CrewSim::FWorker& Worker : World.Crew.Workers)
		{
			if (Worker.Status != CrewSim::EStatus::None)
			{
				World.PayIfAble(Worker.Id, Worker.Due + Worker.Earned);
			}
		}
	}

	FCents Owed(const FWorld& World)
	{
		FCents Total = 0;
		for (const CrewSim::FWorker& Worker : World.Crew.Workers)
		{
			Total += Worker.Due + Worker.Earned;
		}
		return Total;
	}

	// The most the case can add up to: every kind at its cap, every extra source counted.
	float CaseCap()
	{
		float Kinds = 0.f;
		for (const CaseSim::FEvidenceRow& Row : CaseRules().Evidence)
		{
			Kinds += Row.bActive ? Row.MaxStrength : 0.f;
		}
		const CaseSim::FRules& Law = CaseRules().Rules;
		return Kinds * (1.f + Law.CorroborationPercent / 100.f * static_cast<float>(Law.MaxCorroboratingSources));
	}

	// Counts how many of the runs break a promise, and names the first.
	struct FBroken
	{
		int Count = 0;
		std::string First;
		void Check(bool bOk, const std::string& Run)
		{
			if (!bOk && ++Count == 1)
			{
				First = Run;
			}
		}
		std::string Say(const char* What) const
		{
			return std::string(What) + ": broken in " + std::to_string(Count) + " runs, first " + First;
		}
	};

	std::string Fingerprint(FWorld& World)
	{
		std::string Text = std::to_string(World.Economy.Cash) + "," + std::to_string(World.Stash.Cash) + "," + std::to_string(World.Money.Bank)
			+ "," + std::to_string(World.Shelf.size()) + "," + std::to_string(World.Tally.Sales) + "," + std::to_string(World.Tally.Wages)
			+ "," + std::to_string(World.File.ItemCount) + "," + std::to_string(World.File.RandomState) + "," + std::to_string(World.Economy.RandomState);
		for (const CrewSim::FWorker& Worker : World.Crew.Workers)
		{
			Text += "," + std::to_string(Worker.Loyalty) + "/" + std::to_string(Worker.Due + Worker.Earned);
		}
		return Text;
	}

	double Dollars(FCents Cents)
	{
		return static_cast<double>(Cents) / 100.0;
	}
}

SIM_TEST("away balance: absences of a day to six months keep their promises")
{
	FBroken Bank, Hidden, Evicted, Rent, Late, Counted, Raids, Hours, Items;
	int Runs = 0;
	int Raided = 0;
	for (const int Days : { 1, 7, 30, 182 })
	{
		for (const EStaff Staff : { EStaff::None, EStaff::Helpers, EStaff::Dealers, EStaff::Managed })
		{
			for (const bool bVacation : { false, true })
			{
				for (const bool bHot : { false, true })
				{
					FWorld World(Staff);
					if (bHot)
					{
						World.HeatUp();
					}
					const int Vacation = bVacation ? std::min(Days, static_cast<int>(Rules().VacationMostDays)) : 0;
					const FCents Stashed = World.Stash.Cash;
					const FAbsent Result = Absent(World, Days * Day, Vacation);
					const std::string Run = std::to_string(Days) + " days, " + StaffNames[static_cast<int>(Staff)] + (bVacation ? ", vacation" : "") + (bHot ? ", hot" : "");
					++Runs;
					Raided += World.Tally.Raids;

					Bank.Check(World.Money.Bank == 100'000, Run);
					Hidden.Check(World.Stash.Cash >= std::min(Stashed, static_cast<FCents>(Rules().SecureCashUSD * 100.f)) && World.Stash.Bags.size() >= 2, Run);
					Evicted.Check(!World.Economy.bEvicted, Run);
					Rent.Check(World.Tally.RentDue <= 1, Run);
					for (const EconomySim::FBillState& Bill : World.Economy.Bills)
					{
						Late.Check(Bill.DaysLate == 0, Run);
					}
					Raids.Check(World.Tally.Raids <= 1 && (bHot || World.Tally.Raids == 0), Run);
					const int Business = std::min((Days - Vacation) * 24, static_cast<int>(Rules().RunWindowDays) * 24);
					const int Police = std::min(Days * 24, static_cast<int>(Rules().RunWindowDays) * 24);
					Hours.Check(Result.Business == Business && Result.Police == Police && Result.Report.BusinessHours == Business
						&& Result.Report.PoliceHours == Police && Result.Report.AwayHours == Days * 24, Run);
					// Rent stands still while the crew's world does: every due day moves by the whole
					// days skipped on the way back, and the crew's clock is the server's again.
					for (size_t Index = 0; Index < World.Economy.Bills.size(); ++Index)
					{
						Counted.Check(World.Economy.Bills[Index].NextDueDay == Result.Shut[Index].NextDueDay + Result.Skipped, Run);
					}
					Counted.Check(Result.Skipped == Days - Business / 24 && Result.ReturnDay == Result.LeftDay + Days, Run);
					Items.Check(World.File.ItemCount <= 64 && World.Away.Held.size() <= 1, Run);
				}
			}
		}
	}
	std::printf("    %d absences played, %d hot ones raided\n", Runs, Raided);
	EXPECT_TRUE(Bank.Count == 0, Bank.Say("the bank is untouched"));
	EXPECT_TRUE(Hidden.Count == 0, Hidden.Say("$500 and two bags stay hidden"));
	EXPECT_TRUE(Evicted.Count == 0, Evicted.Say("nobody is evicted while away"));
	EXPECT_TRUE(Rent.Count == 0, Rent.Say("rent comes due at most once"));
	EXPECT_TRUE(Late.Count == 0, Late.Say("no bill is late on the day you're back (BringEconomyBack)"));
	EXPECT_TRUE(Counted.Count == 0, Counted.Say("rent moves by exactly the days that were skipped (BringEconomyBack)"));
	EXPECT_TRUE(Raids.Count == 0, Raids.Say("one raid at most, and only with a case"));
	EXPECT_TRUE(Hours.Count == 0, Hours.Say("the hours add up"));
	EXPECT_TRUE(Items.Count == 0, Items.Say("the case file stays small"));
}

// $1,000 banked and $2,000 hidden, and a week away. Rent day is tried on each day of it.
SIM_TEST("away balance: nobody is evicted while away with money in the bank and the stash")
{
	for (const bool bRaid : { false, true })
	{
		int Evicted = 0;
		int Raided = 0;
		for (int DueDay = 10; DueDay <= 16; ++DueDay)
		{
			FWorld World(EStaff::None);
			World.Economy.Bills.front().NextDueDay = DueDay;
			if (bRaid)
			{
				World.HeatUp(); // $900 in the jar until the paper raid takes it
			}
			else
			{
				World.Economy.Cash = 0;
			}
			Absent(World, 7 * Day, 0);
			Evicted += World.Economy.bEvicted ? 1 : 0;
			Raided += World.Tally.Raids;
		}
		std::printf("    %s: evicted on %d of 7 rent days (%d raided)\n", bRaid ? "a funded jar and a raid" : "an empty jar", Evicted, Raided);
		EXPECT_TRUE(Evicted == 0, bRaid ? "evicted after a paper raid: the raid takes the jar, then business hours run the rent"
			: "evicted while away: business hours run the rent and nothing pays it from savings");
	}
}

SIM_TEST("away balance: a bill left unpaid while away is due the night you're back, not late")
{
	FCameBack Back; // left on day 10, and the businesses ran four days
	Back.bWasAway = true;
	Back.LeftDay = 10;
	EconomySim::FEvents Events;
	EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup(), EconomySim::StartOfDay(14) + 9 * 60, 7, Events);
	Economy.Bills.assign(Economy.Bills.size(), { 12, 2 }); // came due on day 12, two days after leaving, and went two nights unpaid
	BringEconomyBack(Economy, Setup(), Back, EconomySim::StartOfDay(15) + 9 * 60, Events); // the server is a day on
	EXPECT_TRUE(Economy.Minute == EconomySim::StartOfDay(15) + 9 * 60 && Economy.Bills[0].NextDueDay == 13, "the day skipped moved it a day");
	EXPECT_TRUE(Economy.Bills[0].DaysLate == 0, "BringEconomyBack keeps DaysLate " + std::to_string(Economy.Bills[0].DaysLate));
	EXPECT_TRUE(!OwedOnLeaving(Economy, 10) && OwedOnLeaving(Economy, 15), "and leaving again without paying it is leaving it owed");
}

SIM_TEST("away balance: a week away against a week of playing")
{
	FWorld Home7(EStaff::None);
	Play(Home7, 7);
	std::printf("    played 7 days, solo:            sales $%.0f, rent $%.0f, wages $0, %d orders\n",
		Dollars(Home7.Tally.Sales), Dollars(Home7.Tally.Rent), Home7.Tally.Served);
	for (const EStaff Staff : { EStaff::None, EStaff::Helpers, EStaff::Dealers, EStaff::Managed })
	{
		FWorld World(Staff);
		const FAbsent Result = Absent(World, 7 * Day, 0);
		std::printf("    away 7 days, %-19s sales $%.0f, rent $%.0f, wages paid $%.0f, owed $%.0f, %d orders, drift %.0f%%, turf %.0f%%\n",
			StaffNames[static_cast<int>(Staff)], Dollars(World.Tally.Sales), Dollars(World.Tally.Rent), Dollars(World.Tally.Wages),
			Dollars(Owed(World)), World.Tally.Served, static_cast<double>(Result.Back.RegularsDriftPercent), static_cast<double>(Result.Back.TurfLeftPercent));
		if (Staff == EStaff::Dealers || Staff == EStaff::Managed)
		{
			EXPECT_TRUE(World.Tally.Sales <= Home7.Tally.Sales * 5 / 4, "being away doesn't beat playing");
		}
	}
}

// Seven days away, one in-game day at home, 26 times over. A careless grower gives police
// something new every fourth week. Nobody plays the arrests, so a warrant for one stays.
SIM_TEST("away balance: logging in once a week for half a year")
{
	for (const bool bCareless : { false, true })
	{
		for (const EStaff Staff : { EStaff::None, EStaff::Dealers, EStaff::Managed })
		{
			FWorld World(Staff);
			const int Hired = CrewSim::CrewSize(World.Crew);
			float Strongest[2] = {};
			int MostItems = 0;
			int Raids = 0;
			int MostRaids = 0;
			int Rents = 0;
			int EvictedWeek = 0;
			int Arrests = 0;
			for (int Week = 0; Week < 26; ++Week)
			{
				if (bCareless && Week % 4 == 0)
				{
					World.HeatUp();
				}
				const FAbsent Result = Absent(World, 7 * Day, 0);
				Arrests += Result.bArrestWaiting ? 1 : 0;
				Raids += World.Tally.Raids;
				MostRaids = std::max(MostRaids, World.Tally.Raids);
				Rents = std::max(Rents, World.Tally.RentDue);
				Strongest[Week / 13] = std::max(Strongest[Week / 13], CaseSim::Strength(World.File, CaseRules()));
				MostItems = std::max(MostItems, World.File.ItemCount);
				World.Restock();
				World.Orders.clear();
				Play(World, 1);
				if (EvictedWeek == 0 && World.Economy.bEvicted)
				{
					EvictedWeek = Week + 1;
				}
			}
			const char* Kind = bCareless ? "careless" : "quiet";
			std::printf("    weekly, %-8s %-19s jar $%.0f, sales $%.0f, wages $%.0f, crew %d of %d left, %s\n", Kind,
				StaffNames[static_cast<int>(Staff)], Dollars(World.Economy.Cash), Dollars(World.Tally.Sales), Dollars(World.Tally.Wages),
				CrewSim::CrewSize(World.Crew), Hired, EvictedWeek > 0 ? ("evicted in week " + std::to_string(EvictedWeek)).c_str() : "home kept");
			if (bCareless)
			{
				std::printf("            %d raids, arrest warrant waiting at %d of 26 logins, case max %.0f then %.0f, %d items at most\n",
					Raids, Arrests, static_cast<double>(Strongest[0]), static_cast<double>(Strongest[1]), MostItems);
			}
			EXPECT_TRUE(World.Money.Bank == 100'000, "the bank is untouched after half a year");
			EXPECT_TRUE(World.Stash.Cash >= 50'000 && World.Stash.Bags.size() >= 2, "and the secure part of the stash");
			EXPECT_TRUE(Rents <= 1, "rent comes due at most once each week away");
			EXPECT_TRUE(MostRaids <= 1, "one raid each week at most");
			EXPECT_TRUE(MostItems <= 64 && Strongest[0] <= CaseCap() && Strongest[1] <= CaseCap(), "the case stays within its caps");
			EXPECT_TRUE(Strongest[1] <= Strongest[0] * 1.5f + 1.f, "and doesn't keep growing");
		}
	}
}

SIM_TEST("away balance: the same absences come out the same")
{
	FWorld One(EStaff::Managed);
	FWorld Two(EStaff::Managed);
	for (FWorld* World : { &One, &Two })
	{
		World->HeatUp();
		Absent(*World, 30 * Day, 0);
		Play(*World, 1);
		Absent(*World, 7 * Day, 3);
	}
	EXPECT_TRUE(Fingerprint(One) == Fingerprint(Two), "deterministic");
}

SIM_TEST("away balance: six months away runs in well under a second")
{
	FWorld World(EStaff::Managed);
	World.HeatUp();
	const auto Before = std::chrono::steady_clock::now();
	Absent(World, 182 * Day, 0);
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Before).count();
	std::printf("    six months away: %.2f ms\n", Seconds * 1000.0);
	EXPECT_TRUE(Seconds < 0.25 * SimTest::SpeedAllowance, "well under a second");
}
