// Automated tests for the financial investigator, played against the real money
// and case models and the real data tables: nothing happens without a warning
// first, spending within what a life explains never gets a letter, lying low,
// the accountant and the settlement all work, and the money alone can win a case
// when the drug evidence is thin (the law side design's L31).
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
using CaseSim::ETrack;
using LaunderingSim::ESignal;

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

	// One player: their money, the case against them and the investigator's file, played hour by hour.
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
		std::vector<std::int64_t> SignAt;
		std::function<void(FRig&)> Player; // what the player does, asked every hour

		bool Paid(std::int64_t Amount) const { return Money.Bank >= Amount; }
		int DayNow() const { return LaunderingSim::DayOf(Case.Minute); }
		int HourNow() const { return static_cast<int>((Case.Minute % Day) / Hour); }

		void Deposit(LaunderingSim::FCents Amount)
		{
			LaunderingSim::DepositCash(Money, MoneySetup, Amount, Signals);
		}

		// A big cash buy from a dealer who has to report it: a car, say.
		void BuyACar(LaunderingSim::FCents Amount, int Seller)
		{
			LaunderingSim::PayCash(Money, MoneySetup, { Amount, Seller, true, true }, Signals);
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
					SignAt.push_back(Case.Minute);
				}
				CaseSim::AdvanceGameHour(Case, CaseData);
			}
		}

		void Days(int Count) { Play(Count * 24); }

		// Plays until the sign comes, or for Days at most. True if it came.
		bool Until(ESign Sign, int MostDays)
		{
			for (int Index = 0; Index < MostDays * 24; ++Index)
			{
				Play(1);
				if (!Signs.empty() && Signs.back().Sign == Sign)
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

		int Items(EEvidence Kind) const
		{
			int Found = 0;
			for (int Index = 0; Index < Case.ItemCount; ++Index)
			{
				Found += Case.Items[Index].Kind == Kind && Case.Items[Index].Strength > 0.f ? 1 : 0;
			}
			return Found;
		}
	};

	// Two cars for cash, bought on days 2 and 3, then quiet. No deposits, so nothing
	// is split and nothing is reported by the bank: a careful crew with a taste for cars.
	void CarBuyer(FRig& Rig)
	{
		if (Rig.HourNow() == 12 && (Rig.DayNow() == 2 || Rig.DayNow() == 3))
		{
			Rig.BuyACar(Dollars(11000), Rig.DayNow());
		}
	}

	// $900 in the bank every day until StopDay: under the report limit, and split.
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

SIM_TEST("the investigator's tables: the data loads clean, and the demo presets leave the investigator off")
{
	for (const std::string& Problem : Load().Problems)
	{
		EXPECT_TRUE(false, "Stage3: " + Problem);
	}
	EXPECT_TRUE(Load().Data.bEnabled, "the Stage3 row switches it on");
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FInvestigatorDataLoad Demo = SimTest::LoadInvestigatorDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Demo.Problems.empty() && !Demo.Data.bEnabled, std::string(Preset) + " leaves it off");
	}
	const SimTest::FInvestigatorDataLoad Full = SimTest::LoadInvestigatorDataForPreset(Root() + "/Data", "FullGame");
	EXPECT_TRUE(Full.Problems.empty() && Full.Data.bEnabled, "the full game has it");
}

SIM_TEST("switched off, the investigator does nothing at all")
{
	FRig Rig;
	Rig.Data = FData{};
	Rig.Player = Depositor(100);
	Rig.Days(60);
	EXPECT_TRUE(Rig.Signs.empty() && Rig.File.TrailCount == 0, "no signs and no trail");
	EXPECT_TRUE(Rig.Items(EEvidence::NetWorthAnalysis) == 0, "no evidence");
	EXPECT_TRUE(HireAccountant(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::Off
		&& Settle(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::Off, "no answers either");
}

SIM_TEST("every consequence is announced first: records asked, then a letter, and only after its date a finding")
{
	FRig Rig;
	Rig.Player = Depositor(100);
	EXPECT_TRUE(Rig.Until(ESign::FindingFiled, 120), "an unanswered splitter gets a finding");
	EXPECT_TRUE(Rig.Signs.size() >= 3 && Rig.Signs[0].Sign == ESign::RecordsRequested && Rig.Signs[1].Sign == ESign::QuestionsAsked
		&& Rig.Signs[2].Sign == ESign::FindingFiled, "in that order");
	if (Rig.Signs.size() >= 3)
	{
		EXPECT_GE(Rig.SignAt[1] - Rig.SignAt[0], Rig.Data.Rules.RecordsDays * Day, "the records take their time");
		EXPECT_GE(Rig.SignAt[2] - Rig.SignAt[1], Rig.Data.Rules.AnswerDays * Day, "the player has the whole answer time");
		EXPECT_GE(Rig.Signs[1].Amount, Rig.Data.Rules.MinUnexplained, "the letter names the money");
		EXPECT_TRUE(Rig.Signs[1].DueMinute == Rig.SignAt[1] + Rig.Data.Rules.AnswerDays * Day, "and the date");
	}
	EXPECT_TRUE(Rig.Items(EEvidence::NetWorthAnalysis) == 1, "the analysis is one item in the file");
}

SIM_TEST("nothing reaches the case file before the letter's date")
{
	FRig Rig;
	Rig.Player = Depositor(100);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 120), "the letter comes");
	for (int Hours = 0; Hours < Rig.Data.Rules.AnswerDays * 24 - 1; ++Hours)
	{
		Rig.Play(1);
		if (Rig.Items(EEvidence::NetWorthAnalysis) != 0)
		{
			EXPECT_TRUE(false, "an analysis was filed early, hour " + std::to_string(Hours));
			break;
		}
	}
}

SIM_TEST("money within what a life explains never draws a letter, however long it goes on")
{
	FRig Rig;
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 10 && R.DayNow() % 30 == 1)
		{
			R.Deposit(Dollars(1000)); // under the $1,200 a month a life explains
		}
	};
	// A case to worry about: a flag, which opens one on its own.
	CaseSim::RecordMoneySignal(Rig.Case, Rig.CaseData, CaseSim::EMoneySignal::StructuringFlag, 1.f, Dollars(12000), Rig.Case.Suspect, At(1, 7));
	Rig.Days(120);
	EXPECT_TRUE(Rig.Count(ESign::QuestionsAsked) == 0 && Rig.Count(ESign::FindingFiled) == 0, "no letter and no finding");
	EXPECT_TRUE(Rig.Count(ESign::RecordsRequested) >= 1 && Rig.Count(ESign::Dropped) >= 1, "the records were asked for, and dropped");
}

SIM_TEST("the money alone can win a case when the drug evidence is thin: the analysis takes it past probable cause")
{
	float Without = 0.f;
	{
		FRig Rig;
		Rig.Data = FData{};
		Rig.Player = CarBuyer;
		Rig.Days(45);
		Without = CaseSim::Strength(Rig.Case, Rig.CaseData);
	}
	FRig Rig;
	Rig.Player = CarBuyer;
	EXPECT_TRUE(Rig.Until(ESign::FindingFiled, 45), "the investigator files");
	const float With = CaseSim::Strength(Rig.Case, Rig.CaseData);
	const float Needed = Rig.CaseData.Rules.ProbableCauseAt;
	EXPECT_LT(Without, Needed, "without the investigator the money case stays short of an arrest");
	EXPECT_GE(With, Needed, "with the analysis it gets there");
	EXPECT_TRUE(CaseSim::TrackStrength(Rig.Case, Rig.CaseData, ETrack::Street) == 0.f, "no drug evidence at all");

	const CaseSim::FArrestReport Report = CaseSim::Arrest(Rig.Case, Rig.CaseData);
	EXPECT_TRUE(Report.bHeld, "an arrest holds");
	bool bTax = false;
	for (int Index = 0; Index < Report.ChargeCount; ++Index)
	{
		bTax = bTax || CaseLoad().ChargeNames[static_cast<size_t>(Report.Charges[Index].Charge)] == "TaxEvasion";
	}
	EXPECT_TRUE(bTax, "tax evasion is filed, the Capone route");
}

SIM_TEST("when the drug evidence is strong the detective doesn't need the money, so no investigator comes")
{
	FRig Rig;
	Rig.Player = CarBuyer;
	CaseSim::RecordEvidence(Rig.Case, Rig.CaseData, EEvidence::GrowSeized, 1.f, Rig.Case.Suspect, CaseSim::EBasis::Warrant, 0);
	CaseSim::RecordEvidence(Rig.Case, Rig.CaseData, EEvidence::ProductSeized, 1.f, Rig.Case.Suspect, CaseSim::EBasis::Warrant, 0);
	CaseSim::HandToPlayer(Rig.Case, Rig.CaseData); // opens it
	Rig.Case.bWorkedByPlayer = false;
	EXPECT_GE(CaseSim::TrackStrength(Rig.Case, Rig.CaseData, ETrack::Street), Rig.Data.Rules.DrugThinBelow, "the drug case is strong");
	Rig.Days(10);
	EXPECT_TRUE(Rig.Signs.empty(), "no investigator");
}

SIM_TEST("an accountant explains their share, once, and only for clean money; a small gap then drops")
{
	FRig Rig;
	Rig.Player = Depositor(9); // about $6,000 more than the life explains by the letter
	CaseSim::RecordMoneySignal(Rig.Case, Rig.CaseData, CaseSim::EMoneySignal::StructuringFlag, 1.f, Dollars(12000), Rig.Case.Suspect, At(1, 7));
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	const FCents Asked = StillAsked(Rig.File);
	LaunderingSim::FMoney Broke = Rig.Money;
	Broke.Bank = Rig.Data.Rules.AccountantFee - 1;
	EXPECT_TRUE(HireAccountant(Rig.File, Rig.Data, Rig.Case, Broke, Rig.MoneySetup) == EAnswer::NotEnoughMoney && !Rig.File.bAccountant, "not for too little");
	const FCents Before = Rig.Money.Bank;
	EXPECT_TRUE(HireAccountant(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::Done, "hired");
	EXPECT_TRUE(Rig.Money.Bank == Before - Rig.Data.Rules.AccountantFee, "paid from the bank");
	EXPECT_TRUE(StillAsked(Rig.File) < Asked && StillAsked(Rig.File) > Asked / 2, "their share is explained");
	EXPECT_TRUE(HireAccountant(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::AlreadyHired, "once");
	EXPECT_LT(StillAsked(Rig.File), Rig.Data.Rules.MinUnexplained, "what is left isn't worth a case");
	EXPECT_TRUE(Rig.Until(ESign::Dropped, 30), "so it is dropped");
	EXPECT_TRUE(Rig.Items(EEvidence::NetWorthAnalysis) == 0, "and nothing is filed");
}

SIM_TEST("settling costs the back tax and penalty from the bank and takes the lifestyle evidence out of the file")
{
	FRig Rig;
	Rig.Player = Depositor(100);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 120), "a letter");
	const FCents Price = SettlePrice(Rig.File, Rig.Data);
	const double Share = (Rig.Data.Rules.SettleTaxPercent + Rig.Data.Rules.SettlePenaltyPercent) / 100.0;
	EXPECT_TRUE(Price >= static_cast<FCents>(static_cast<double>(StillAsked(Rig.File)) * Share) && Price > 0, "tax and penalty");
	Rig.Player = nullptr;
	LaunderingSim::FMoney Broke = Rig.Money;
	Broke.Bank = Price - 1;
	EXPECT_TRUE(Settle(Rig.File, Rig.Data, Rig.Case, Broke, Rig.MoneySetup) == EAnswer::NotEnoughMoney && Rig.File.Stage == EStage::Asking,
		"not without the money");
	Rig.Money.Bank += Price; // whatever the bank holds, make sure it covers it
	const FCents Before = Rig.Money.Bank;
	EXPECT_TRUE(Settle(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::Done, "settled");
	EXPECT_TRUE(Rig.Money.Bank == Before - Price, "paid");
	EXPECT_TRUE(Rig.Items(EEvidence::NetWorthGap) == 0 && Rig.Items(EEvidence::NetWorthAnalysis) == 0, "the lifestyle evidence is gone");
	EXPECT_TRUE(Settle(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::NothingAsked, "only once");
	Rig.Days(30);
	EXPECT_TRUE(Rig.Items(EEvidence::NetWorthGap) == 0 && Rig.Count(ESign::FindingFiled) == 0,
		"the Cover meter still shows the settled money, but it doesn't come back");
}

SIM_TEST("money put in the bank after the letter still counts, even after a settlement")
{
	FRig Rig;
	Rig.Player = Depositor(20);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 11)
		{
			R.Deposit(Dollars(5000));
		}
	};
	Rig.Days(3);
	Rig.Money.Bank += SettlePrice(Rig.File, Rig.Data);
	EXPECT_TRUE(Settle(Rig.File, Rig.Data, Rig.Case, Rig.Money, Rig.MoneySetup) == EAnswer::Done, "settled");
	EXPECT_GT(static_cast<double>(Unexplained(Rig.File, Rig.Data, Rig.MoneySetup)), 0.0, "the new deposits are still unexplained");
}

SIM_TEST("a case that goes cold takes the inquiry with it, with nothing filed")
{
	FRig Rig;
	Rig.Player = Depositor(20);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	Rig.Player = nullptr;
	Rig.Money.Visible.clear(); // the meter's month has passed
	for (int Index = 0; Index < Rig.Case.ItemCount; ++Index)
	{
		CaseSim::WithdrawItem(Rig.Case, Rig.Case.Items[Index].Id); // and the leads dry up
	}
	EXPECT_TRUE(Rig.Until(ESign::Dropped, 30), "dropped when the case goes cold");
	EXPECT_TRUE(Rig.Case.State == ECaseState::Cold && Rig.Count(ESign::FindingFiled) == 0, "cold, and nothing filed");
}

SIM_TEST("an arrest ends the inquiry, and the money it went to court over isn't counted again")
{
	FRig Rig;
	Rig.Player = Depositor(20);
	EXPECT_TRUE(Rig.Until(ESign::RecordsRequested, 60), "records asked");
	CaseSim::RecordEvidence(Rig.Case, Rig.CaseData, EEvidence::GrowSeized, 1.f, Rig.Case.Suspect, CaseSim::EBasis::Warrant, 0);
	CaseSim::RecordEvidence(Rig.Case, Rig.CaseData, EEvidence::ProductSeized, 1.f, Rig.Case.Suspect, CaseSim::EBasis::Warrant, 0);
	EXPECT_TRUE(CaseSim::Arrest(Rig.Case, Rig.CaseData).bHeld, "an arrest");
	Rig.Player = nullptr;
	Rig.Play(1);
	EXPECT_TRUE(Rig.File.Stage == EStage::Watching, "the inquiry is over");
	EXPECT_TRUE(Unexplained(Rig.File, Rig.Data, Rig.MoneySetup) == 0, "the old money is that case's business");
	Rig.Days(30);
	EXPECT_TRUE(Rig.Count(ESign::QuestionsAsked) == 0, "no letter about it later");
}

SIM_TEST("money answered for is counted once: the next inquiry only sees what came after")
{
	FRig Rig;
	Rig.Player = Depositor(15); // everything before the letter
	EXPECT_TRUE(Rig.Until(ESign::FindingFiled, 80), "filed");
	EXPECT_TRUE(Unexplained(Rig.File, Rig.Data, Rig.MoneySetup) == 0, "nothing left over");
}

SIM_TEST("each record is read once, whatever the order of the calls, and several in one minute all count")
{
	FRig Rig;
	Rig.Deposit(Dollars(100));
	Rig.Deposit(Dollars(200));
	Rig.Signals.clear();
	for (int Index = 0; Index < 3; ++Index)
	{
		Advance(Rig.File, Rig.Data, Rig.Case, Rig.CaseData, Rig.Money, Rig.MoneySetup);
	}
	Rig.Deposit(Dollars(300)); // the same minute again, after a look
	Advance(Rig.File, Rig.Data, Rig.Case, Rig.CaseData, Rig.Money, Rig.MoneySetup);
	Advance(Rig.File, Rig.Data, Rig.Case, Rig.CaseData, Rig.Money, Rig.MoneySetup);
	FCents Shown = 0;
	for (int Index = 0; Index < Rig.File.TrailCount; ++Index)
	{
		Shown += Rig.File.Trail[Index].Shown;
	}
	EXPECT_TRUE(Shown == Dollars(600), "each deposit once, not " + std::to_string(Shown));
}

SIM_TEST("the trail keeps only the last half year, however long the game runs")
{
	FRig Rig;
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 10)
		{
			R.Deposit(Dollars(10));
		}
	};
	Rig.Days(MaxTrailDays + 30);
	EXPECT_TRUE(Rig.File.TrailCount <= MaxTrailDays, "it forgets the oldest days");
	EXPECT_TRUE(Rig.File.TrailCount > 0 && Rig.File.Trail[0].Day > 1, "and only those");
}

SIM_TEST("the same play gives the same signs at the same minutes")
{
	std::vector<std::int64_t> First;
	for (int Run = 0; Run < 2; ++Run)
	{
		FRig Rig;
		Rig.Player = Depositor(30);
		Rig.Days(90);
		if (Run == 0)
		{
			First = Rig.SignAt;
		}
		else
		{
			EXPECT_TRUE(Rig.SignAt == First && !First.empty(), "the same every time");
		}
	}
}

SIM_TEST("rules that leave the player no time, or make no sense, are refused")
{
	FData Bad = Load().Data;
	Bad.Rules.AnswerDays = 0;
	EXPECT_TRUE(CheckRules(Bad) != nullptr, "no answer time");
	Bad = Load().Data;
	Bad.Rules.RecordsDays = 0;
	EXPECT_TRUE(CheckRules(Bad) != nullptr, "no warning time");
	Bad = Load().Data;
	Bad.Rules.LookbackWeeks = MaxLookbackWeeks + 1;
	EXPECT_TRUE(CheckRules(Bad) != nullptr, "more than the trail holds");
	Bad = Load().Data;
	Bad.Rules.MinUnexplained = 0;
	EXPECT_TRUE(CheckRules(Bad) != nullptr, "every penny would be a case");
	EXPECT_TRUE(CheckRules(Load().Data) == nullptr, "the real ones are fine");
}

SIM_TEST("a letter does not run out while the player is held, and they get their full answer time")
{
	FRig Rig;
	Rig.Player = [](FRig& R)
	{
		if (R.HourNow() == 12 && R.DayNow() <= 9)
		{
			R.Deposit(Dollars(900));
		}
	};
	CaseSim::RecordMoneySignal(Rig.Case, Rig.CaseData, CaseSim::EMoneySignal::StructuringFlag, 1.f, Dollars(12000), Rig.Case.Suspect, Rig.Case.Minute);
	EXPECT_TRUE(Rig.Until(ESign::QuestionsAsked, 60), "a letter");
	const int Home = Rig.DayNow() + 30;
	LockedUp(Rig.File, Rig.Data, Home);
	EXPECT_TRUE(Rig.File.DueMinute >= LaunderingSim::StartOfDay(Home) + Rig.Data.Rules.AnswerDays * Day, "the answer time starts when they get home");
	Rig.Days(30);
	EXPECT_TRUE(Rig.Count(ESign::FindingFiled) == 0, "nothing is filed while they are away");

	FRig Watching;
	LockedUp(Watching.File, Watching.Data, 40);
	EXPECT_TRUE(Watching.File.DueMinute == 0, "with no inquiry there is nothing to push back");
}
