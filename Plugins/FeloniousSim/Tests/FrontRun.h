// A front business to play with in the tests: the money, the shop and everything they said, and
// owners who drop by the way the ones in Tools/fronts.py do.

#pragma once

#include "FrontData.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace SimTest
{
	inline const FLaunderingData& FrontMoneyTables()
	{
		static const FLaunderingData Loaded = LoadMoneyRules(std::string(std::getenv("SIM_REPO_ROOT") ? std::getenv("SIM_REPO_ROOT") : ".") + "/Data", "Standard");
		return Loaded;
	}

	inline const FFrontDataLoad& FrontTables()
	{
		static const FFrontDataLoad Loaded = LoadFrontData(std::string(std::getenv("SIM_REPO_ROOT") ? std::getenv("SIM_REPO_ROOT") : ".") + "/Data", "Stage3", FrontMoneyTables());
		return Loaded;
	}

	// One player with money in the bank, and the laundromat if it's bought.
	struct FFrontRun
	{
		FrontSim::FData Data = FrontTables().Data; // a copy, so a test can change a number
		LaunderingSim::FSetup Setup = FrontMoneyTables().Setup;
		LaunderingSim::FMoney Money;
		FrontSim::FFronts Fronts;
		LaunderingSim::FSignals Signals;
		LaunderingSim::FEvents MoneyEvents;
		FrontSim::FEvents Events;
		LaunderingSim::FCents Spent = 0; // out of your own pocket, on parts
		int Front = -1;

		explicit FFrontRun(std::uint64_t Seed = 1, std::int64_t BankDollars = 10'000, int Hour = 7)
		{
			Money = LaunderingSim::NewMoney(Setup, Hour * FrontSim::MinutesPerHour);
			Money.Bank = BankDollars * 100;
			Fronts = FrontSim::NewFronts(Data, Seed, Hour * FrontSim::MinutesPerHour);
		}

		FrontSim::FWorld World() { return FrontSim::FWorld{ Data, Money, Setup }; }
		FrontSim::EResult Buy() { return FrontSim::Buy(Fronts, World(), FrontMoneyTables().FrontType("Laundromat"), Front); }
		void AdvanceTo(LaunderingSim::FMinute Minute) { FrontSim::AdvanceTo(Fronts, World(), Minute, Signals, MoneyEvents, Events); }
		void GoTo(int Day, int Hour) { AdvanceTo(LaunderingSim::StartOfDay(Day) + Hour * FrontSim::MinutesPerHour); }
		FrontSim::FShop& Shop() { return Fronts.Shops.at(0); }
		LaunderingSim::FFront& Books() { return Money.Fronts.at(0); }

		int Count(FrontSim::EEvent Type) const
		{
			return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type](const FrontSim::FEvent& Event) { return Event.Type == Type; }));
		}
		const FrontSim::FEvent* Last(FrontSim::EEvent Type) const
		{
			const auto Found = std::find_if(Events.rbegin(), Events.rend(), [Type](const FrontSim::FEvent& Event) { return Event.Type == Type; });
			return Found == Events.rend() ? nullptr : &*Found;
		}
		int Letters() const { return static_cast<int>(std::count_if(Signals.begin(), Signals.end(), [](const LaunderingSim::FSignal& Each) { return Each.Signal == LaunderingSim::ESignal::FrontDoesntAddUp; })); }
	};

	enum class EWrites { Nothing, Line, Greedy };

	struct FOwner
	{
		std::vector<int> Days; // 0 is Monday
		EWrites Writes = EWrites::Line;
		int UpgradesInWeek = 0;
	};

	struct FWeekLog
	{
		double Full = 0.0;  // percent
		double Clean = 0.0; // dollars the week left, before the seller's part
		double Washed = 0.0;
		double Owed = 0.0;
		int Pile = 0;
		bool bLetter = false; // the page didn't add up
	};

	// What one owner does in a visit: hello, mop, lint, one machine, the table, a sheet. On Sundays the page.
	inline void DropBy(FFrontRun& Run, const FOwner& Owner, bool bSunday)
	{
		using namespace FrontSim;
		const FWorld World = Run.World();
		EWords Words;
		FCents Cost = 0;
		int Found = -1;
		SayHello(Run.Fronts, World, Run.Front, Words);
		Mop(Run.Fronts, World, Run.Front);
		ClearLint(Run.Fronts, World, Run.Front, false, Found);
		if (!Run.Shop().Broken.empty())
		{
			// The new ones first, as they stand in the way of a popular shop just the same.
			FixMachine(Run.Fronts, World, Run.Front, Run.Shop().Broken.back().Machine, false, Cost, Found, Run.Events);
			Run.Spent += Cost;
		}
		FillTable(Run.Fronts, World, Run.Front);
		for (int Regular = 0; Regular < static_cast<int>(Run.Data.Regulars.size()); ++Regular)
		{
			if (IsIn(Run.Fronts, World, Run.Front, Regular))
			{
				Fold(Run.Fronts, World, Run.Front, Regular, false, Found);
			}
		}
		if (!bSunday)
		{
			return;
		}
		const FPage Page = PageOf(Run.Fronts, World, Run.Front, true);
		const FCents Cash = Owner.Writes == EWrites::Line ? std::min(Page.Line, Page.SoapFor) : (Owner.Writes == EWrites::Greedy ? Page.SoapFor : 0);
		// About what next week can hide, going by this week and any news.
		const LaunderingSim::FFrontLimit Limit = LaunderingSim::FrontLimit(Run.Money, Run.Setup, Run.Front);
		const int Heard = NewsHeard(Run.Fronts, Run.Front);
		const double Now = Run.Data.News[static_cast<std::size_t>(Run.Shop().News)].VisitsPercent;
		const double Next = Heard < 0 ? 100.0 : Run.Data.News[static_cast<std::size_t>(Heard)].VisitsPercent;
		const double Real = static_cast<double>(Page.InTheBoxes) * Next / Now;
		const double Hides = std::max(0.0, std::min(static_cast<double>(Limit.Capacity) - Real, Real * static_cast<double>(Run.Setup.FrontTypes[static_cast<std::size_t>(Run.Books().Type)].UncountedTradePercent) / 100.0));
		const int Boxes = Owner.Writes == EWrites::Nothing ? 0 : (Owner.Writes == EWrites::Greedy ? Page.MostBoxes : std::min(Page.MostBoxes, static_cast<int>(Hides / static_cast<double>(Page.BoxWashes) + 0.5)));
		WritePage(Run.Fronts, World, Run.Front, Cash, Boxes);
	}

	// Truthful, or with a story the room backs up. Never one it doesn't.
	inline void Talk(FFrontRun& Run)
	{
		using namespace FrontSim;
		for (int Question = QuestionNow(Run.Fronts, Run.Front); Question >= 0; Question = QuestionNow(Run.Fronts, Run.Front))
		{
			const FQuestionRow& Row = Run.Data.Questions[static_cast<std::size_t>(Question)];
			const bool bTrue = Holds(Run.Fronts, Run.World(), Run.Front, Row.TrueHelpsWhen);
			EAnswered Answered;
			Answer(Run.Fronts, Run.World(), Run.Front, !bTrue && Holds(Run.Fronts, Run.World(), Run.Front, Row.StoryHoldsWhen) ? EReply::Story : EReply::Truth, Answered, Run.Signals, Run.Events);
		}
	}

	inline std::vector<FWeekLog> PlayWeeks(FFrontRun& Run, const FOwner& Owner, int Weeks)
	{
		std::vector<FWeekLog> Log;
		if (Run.Front < 0 && Run.Buy() != FrontSim::EResult::Done)
		{
			return Log;
		}
		const int FirstDay = LaunderingSim::DayOf(Run.Fronts.Minute);
		for (int Day = FirstDay; Day < FirstDay + Weeks * FrontSim::DaysPerWeek; ++Day)
		{
			const int Weekday = static_cast<int>(LaunderingSim::WeekdayOf(Run.Setup.Rules, Day));
			const bool bComes = std::find(Owner.Days.begin(), Owner.Days.end(), Weekday) != Owner.Days.end();
			const int Week = (Day - FirstDay) / FrontSim::DaysPerWeek + 1;
			if (bComes && Owner.UpgradesInWeek > 0 && Week >= Owner.UpgradesInWeek)
			{
				for (int Upgrade = 0; Upgrade < static_cast<int>(Run.Data.Upgrades.size()); ++Upgrade)
				{
					FrontSim::BuyUpgrade(Run.Fronts, Run.World(), Run.Front, Upgrade);
				}
			}
			if (bComes)
			{
				Run.GoTo(Day, 18);
				DropBy(Run, Owner, Weekday == 6);
			}
			else
			{
				Run.GoTo(Day, 18);
			}
			if (!Owner.Days.empty())
			{
				Talk(Run); // the letter says when he comes, so an owner who comes at all is there
			}
			Run.GoTo(Day, 22);
			const float Waiting = Run.Shop().WaitingSize;
			Run.GoTo(Day + 1, 0);
			if (Weekday == 6)
			{
				const LaunderingSim::FBooks& Page = Run.Books().LastWeek;
				FWeekLog Out;
				Out.Full = static_cast<double>(Run.Shop().LastWeek.FullPercent);
				Out.Clean = static_cast<double>(Page.PaidToOwner + Page.PaidToSeller - Page.OwnerPaidIn - Page.ExtraSupplies) / 100.0;
				Out.Washed = static_cast<double>(Page.CashThroughTill) / 100.0;
				Out.Owed = static_cast<double>(Run.Books().SellerOwed) / 100.0;
				Out.Pile = Run.Shop().Pile;
				Out.bLetter = Run.Shop().WaitingSize > Waiting;
				Log.push_back(Out);
			}
		}
		return Log;
	}
}
