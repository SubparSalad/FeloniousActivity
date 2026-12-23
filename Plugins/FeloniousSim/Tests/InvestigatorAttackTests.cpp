// The financial investigator (Investigator/InvestigatorModel.h), played by somebody
// trying to get away with it, and by an honest player with bad luck. Each test
// stands guard over a way round the rules, or an unfair trap, that was closed.
// Still open (docs/bug-hunt/bugs/cash-taken-from-the-bank-counts-twice.md): clean
// money taken out of the bank and spent in the open looks unexplained.
// Run them with: bash Tools/test-sim.sh

#include "CaseData.h"
#include "InvestigatorData.h"
#include "LaunderingData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Investigator/InvestigatorModel.h"
#include "Laundering/LaunderingModel.h"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

using namespace InvestigatorSim;
using CaseSim::ECaseState;
using CaseSim::EEvidence;

namespace
{
	constexpr std::int64_t Hour = 60;
	constexpr std::int64_t Day = 24 * Hour;

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	std::int64_t At(int DayNumber, int HourOfDay)
	{
		return (DayNumber - 1) * Day + HourOfDay * Hour;
	}

	const SimTest::FCaseDataLoad& CaseLoad()
	{
		static const SimTest::FCaseDataLoad Loaded = SimTest::LoadCaseData(Root() + "/Data", "Stage3");
		return Loaded;
	}

	const SimTest::FLaunderingData& MoneyLoad()
	{
		static const SimTest::FLaunderingData Loaded = SimTest::LoadMoneyRules(Root() + "/Data", "Standard");
		return Loaded;
	}

	const SimTest::FInvestigatorDataLoad& Load()
	{
		static const SimTest::FInvestigatorDataLoad Loaded = SimTest::LoadInvestigatorData(Root() + "/Data", "Stage3");
		return Loaded;
	}

	constexpr LaunderingSim::FCents Dollars(std::int64_t Amount)
	{
		return Amount * 100;
	}

	// The same rig as InvestigatorModelTests.cpp: one player, played hour by hour.
	struct FRig
	{
		FData Data = Load().Data;
		CaseSim::FData CaseData = CaseLoad().Data;
		LaunderingSim::FSetup MoneySetup = MoneyLoad().Setup;
		LaunderingSim::FMoney Money = LaunderingSim::NewMoney(MoneySetup, At(1, 7));
		CaseSim::FCase Case = CaseSim::NewCase(CaseData, 7, CaseSim::FLink{ CaseSim::ELinkKind::Person, 1 },
			CaseSim::FLink{ CaseSim::ELinkKind::Place, 10 }, At(1, 7));
		FFile File = NewFile(At(1, 7));
		LaunderingSim::FSignals Signals;
		std::vector<FReport> Signs;
		std::function<void(FRig&)> Player; // what the player does, asked every hour

		int DayNow() const { return LaunderingSim::DayOf(Case.Minute); }
		int HourNow() const { return static_cast<int>((Case.Minute % Day) / Hour); }

		void Deposit(LaunderingSim::FCents Amount)
		{
			LaunderingSim::DepositCash(Money, MoneySetup, Amount, Signals);
		}

		// A big cash buy from a dealer who has to report it.
		void BuyACar(LaunderingSim::FCents Amount, int Seller)
		{
			LaunderingSim::PayCash(Money, MoneySetup, { Amount, Seller, true, true }, Signals);
		}

		// Cash for something people can see, from somebody who reports nothing: a private sale.
		void BuyPrivately(LaunderingSim::FCents Amount)
		{
			LaunderingSim::PayCash(Money, MoneySetup, { Amount, -1, false, true }, Signals);
		}

		void Play(int Hours)
		{
			for (int Index = 0; Index < Hours; ++Index)
			{
				LaunderingSim::FEvents Events;
				LaunderingSim::AdvanceTo(Money, MoneySetup, Case.Minute, Signals, Events);
				if (Player)
				{
					Player(*this);
				}
				CaseSim::RecordMoneySignals(Case, CaseData, Signals.data(), static_cast<int>(Signals.size()));
				Signals.clear();
				const FReport Report = Advance(File, Data, Case, CaseData, Money, MoneySetup);
				if (Report.Sign != ESign::None)
				{
					Signs.push_back(Report);
				}
				CaseSim::AdvanceGameHour(Case, CaseData);
			}
		}

		void Days(int Count) { Play(Count * 24); }

		bool Until(ESign Sign, int MostDays)
		{
			for (int Index = 0; Index < MostDays * 24; ++Index)
			{
				const size_t Before = Signs.size();
				Play(1);
				if (Signs.size() > Before && Signs.back().Sign == Sign)
				{
					return true;
				}
			}
			return false;
		}

		int Count(ESign Sign) const
		{
			return static_cast<int>(std::count_if(Signs.begin(), Signs.end(), [Sign](const FReport& Report) { return Report.Sign == Sign; }));
		}

		// Items of a kind that still count in the case being built now.
		int Items(EEvidence Kind) const
		{
			int Found = 0;
			for (int Index = 0; Index < Case.ItemCount; ++Index)
			{
				const CaseSim::FItem& Item = Case.Items[Index];
				Found += Item.Kind == Kind && Item.Strength > 0.f && !Item.bWithCourt ? 1 : 0;
			}
			return Found;
		}

		// A search that found the grow and the product, then an arrest. True if it holds.
		bool CaughtGrowing()
		{
			CaseSim::RecordEvidence(Case, CaseData, EEvidence::GrowSeized, 1.f, Case.Suspect, CaseSim::EBasis::Warrant, 0);
			CaseSim::RecordEvidence(Case, CaseData, EEvidence::ProductSeized, 1.f, Case.Suspect, CaseSim::EBasis::Warrant, 0);
			return CaseSim::Arrest(Case, CaseData).bHeld;
		}

		EAnswer SettleWithEnough()
		{
			Money.Bank += SettlePrice(File, Data);
			return Settle(File, Data, Case, Money, MoneySetup);
		}
	};

	void CarBuyer(FRig& Rig)
	{
		if (Rig.HourNow() == 12 && (Rig.DayNow() == 2 || Rig.DayNow() == 3))
		{
			Rig.BuyACar(Dollars(11000), Rig.DayNow());
		}
	}

	std::function<void(FRig&)> Depositor(int StopDay)
	{
		return [StopDay](FRig& Rig)
		{
			if (Rig.HourNow() == 10 && Rig.DayNow() <= StopDay)
			{
				Rig.Deposit(Dollars(900));
			}
		};
	}
}

// ----- Ways round the rules, and unfair traps (failing until they are closed)

SIM_TEST("attack: settling a later, smaller letter leaves an earlier unanswered finding in the file")
{
	FRig Rig;
	// Somebody saw something once, which opens a case. Then two private cash buys, weeks apart:
	// the first letter is ignored, and the second, smaller one is settled.
	CaseSim::RecordEvidence(Rig.Case, Rig.CaseData, EEvidence::WitnessStatement, 2.f, Rig.Case.Suspect, CaseSim::EBasis::Report, 0);
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 12 && R.DayNow() == 1)
		{
			R.BuyPrivately(Dollars(9500));
		}
		if (R.HourNow() == 12 && R.DayNow() == 40)
		{
			R.BuyPrivately(Dollars(8000));
		}
	};
	EXPECT_TRUE(Rig.Until(ESign::FindingFiled, 40), "the first letter goes unanswered");
	if (Rig.Count(ESign::FindingFiled) != 1)
	{
		return;
	}
	const int First = Rig.Signs.back().ItemId;
	const FCents FirstAmount = Rig.Signs.back().Amount;
	EXPECT_LT(CaseSim::Strength(Rig.Case, Rig.CaseData), Rig.CaseData.Rules.ProbableCauseAt, "not enough to arrest yet");
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a second letter");
	EXPECT_LT(Rig.Signs.back().Amount, FirstAmount, "about the new money only, so it is cheap to settle");
	const CaseSim::FItem* Before = CaseSim::FindItem(Rig.Case, First);
	EXPECT_TRUE(Before != nullptr && Before->Strength > 0.f, "the first finding is still there before settling");
	EXPECT_TRUE(!Rig.Case.bHasApproved && !Rig.Case.Warrant.bActive, "no judge has signed a warrant: police haven't come for them");
	EXPECT_TRUE(Rig.SettleWithEnough() == EAnswer::Done, "settled");
	const CaseSim::FItem* Finding = CaseSim::FindItem(Rig.Case, First);
	EXPECT_TRUE(Finding != nullptr && Finding->Strength > 0.f, "the first finding was never paid for, so it must stay");
}

SIM_TEST("trap: a small deposit within Cover while the letter waits doesn't keep the settled money in the case file")
{
	FRig Rig;
	Rig.Player = Depositor(100);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 120), "a letter");
	Rig.Player = nullptr;
	Rig.Days(2); // the weekly Cover check runs meanwhile, over the same money
	Rig.Deposit(Dollars(900)); // less than the $1,200 a month a life explains
	Rig.Days(1);
	EXPECT_TRUE(Rig.SettleWithEnough() == EAnswer::Done, "settled");
	Rig.Days(40);
	std::int64_t Cents = 0;
	for (int Index = 0; Index < Rig.Case.ItemCount; ++Index)
	{
		const CaseSim::FItem& Item = Rig.Case.Items[Index];
		if (Item.Kind == EEvidence::NetWorthGap && Item.Strength > 0.f)
		{
			Cents = std::max(Cents, Item.Cents);
		}
	}
	EXPECT_TRUE(Cents <= Dollars(900), "$900 was the only new money, but the file still holds a gap of $" + std::to_string(Cents / 100));
}

SIM_TEST("attack: takings the books can't support don't explain spending to the investigator")
{
	FRig Rig;
	Rig.Money.Bank = Rig.MoneySetup.FrontTypes[0].Price;
	int Front = -1;
	EXPECT_TRUE(LaunderingSim::BuyFront(Rig.Money, Rig.MoneySetup, 0, Front) == LaunderingSim::EResult::Done, "a laundromat");
	// Far more than it could ever earn, through the till in one week, with no customer at all.
	EXPECT_TRUE(LaunderingSim::PutCashThroughTill(Rig.Money, Rig.MoneySetup, Front, Dollars(40000)) == LaunderingSim::EResult::Done,
		"through the till");
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 12 && (R.DayNow() == 9 || R.DayNow() == 10))
		{
			R.BuyACar(Dollars(11000), R.DayNow());
		}
	};
	Rig.Days(11);
	EXPECT_TRUE(Rig.Count(ESign::RecordsRequested) == 1, "the books bring the investigator");
	EXPECT_LT(CaseSim::Strength(Rig.Case, Rig.CaseData), Rig.CaseData.Rules.ProbableCauseAt, "the audit and the cars can't arrest");
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "the cars were paid for by takings that don't add up, but no letter comes");
}

SIM_TEST("attack: money spent after an arrest, the same day, still counts for the next inquiry")
{
	FRig Rig;
	Rig.Days(2);
	EXPECT_TRUE(Rig.CaughtGrowing(), "an arrest");
	Rig.Play(1); // the investigator hears of it
	for (int Seller = 1; Seller <= 3; ++Seller)
	{
		Rig.BuyACar(Dollars(11000), Seller); // out on bail, the same morning
	}
	Rig.Days(2);
	EXPECT_GE(static_cast<double>(Unexplained(Rig.File, Rig.Data, Rig.MoneySetup)), static_cast<double>(Dollars(30000)),
		"three cars bought after the arrest");
}

SIM_TEST("trap: once the case has gone cold, settling takes no money, even before the investigator's next look")
{
	FRig Rig;
	Rig.Player = Depositor(20);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	for (int Index = 0; Index < Rig.Case.ItemCount; ++Index)
	{
		CaseSim::WithdrawItem(Rig.Case, Rig.Case.Items[Index].Id); // the leads dry up
	}
	for (int Hours = 0; Hours < 10 * 24 && Rig.Case.State != ECaseState::Cold; ++Hours)
	{
		CaseSim::AdvanceGameHour(Rig.Case, Rig.CaseData);
	}
	EXPECT_TRUE(Rig.Case.State == ECaseState::Cold, "cold");
	Rig.Money.Bank += SettlePrice(Rig.File, Rig.Data);
	const FCents Before = Rig.Money.Bank;
	const EAnswer Answer = Settle(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup);
	EXPECT_TRUE(Answer == EAnswer::NothingAsked && Rig.Money.Bank == Before, "paid for an inquiry that's already over");
}

// ----- Defences worth keeping

SIM_TEST("defence: an arrest that doesn't hold leaves the inquiry and the trail as they were")
{
	FRig Rig;
	Rig.Player = CarBuyer;
	EXPECT_TRUE(Rig.Until(ESign::RecordsRequested, 20), "records asked");
	EXPECT_TRUE(!CaseSim::Arrest(Rig.Case, Rig.CaseData).bHeld, "no probable cause");
	Rig.Play(1);
	EXPECT_TRUE(Rig.File.Stage == EStage::Records, "still looking");
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 20), "the letter still comes");
	EXPECT_GE(static_cast<double>(Rig.Signs.back().Amount), static_cast<double>(Dollars(20000)), "about both cars");
}

SIM_TEST("defence: money moved on the letter's own day isn't forgotten")
{
	FRig Rig;
	Rig.Player = Depositor(20);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	Rig.Player = nullptr;
	Rig.Deposit(Dollars(20000)); // after the letter, before settling it
	EXPECT_TRUE(Rig.SettleWithEnough() == EAnswer::Done, "settled");
	Rig.Days(2);
	EXPECT_GE(static_cast<double>(Unexplained(Rig.File, Rig.Data, Rig.MoneySetup)), static_cast<double>(Dollars(19000)),
		"the next inquiry sees it");
}

SIM_TEST("defence: a gap too small to chase isn't written off, so splitting it up doesn't help")
{
	FRig Rig;
	CaseSim::RecordMoneySignal(Rig.Case, Rig.CaseData, CaseSim::EMoneySignal::StructuringFlag, 1.f, Dollars(12000), Rig.Case.Suspect, At(1, 7));
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 10 && (R.DayNow() == 2 || R.DayNow() == 20))
		{
			R.Deposit(Dollars(4000));
		}
	};
	EXPECT_TRUE(Rig.Until(ESign::Dropped, 20), "the first half is too small");
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "both together aren't");
	EXPECT_GE(static_cast<double>(Rig.Signs.back().Amount), static_cast<double>(Dollars(6000)), "both are in the letter");
}

SIM_TEST("defence: settling after an arrest, before the investigator has heard of it, takes no money")
{
	FRig Rig;
	Rig.Player = Depositor(20);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	EXPECT_TRUE(Rig.CaughtGrowing(), "an arrest");
	Rig.Money.Bank += SettlePrice(Rig.File, Rig.Data);
	const FCents Before = Rig.Money.Bank;
	const EAnswer Answer = Settle(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup);
	EXPECT_TRUE(Answer == EAnswer::NothingAsked && Rig.Money.Bank == Before, "that money is the court's business now");
}
