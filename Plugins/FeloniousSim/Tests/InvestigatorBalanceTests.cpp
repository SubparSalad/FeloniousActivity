// Long balance runs of the financial investigator (the law side design's L31, "The
// Capone route"): six kinds of player with several seeds each, months of play on the
// real money and case models and data tables, with the investigator off, on, and on
// with the player answering the letter. Each test prints what happened and checks the
// design holds: a careful player never gets a letter, every finding is warned of
// first, and the money alone only wins a case when a lot of it can't be explained.
// Run them with: bash Tools/test-sim.sh

#include "CaseData.h"
#include "InvestigatorData.h"
#include "LaunderingData.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Investigator/InvestigatorModel.h"
#include "Laundering/LaunderingModel.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

using namespace InvestigatorSim;
using CaseSim::EEvidence;
using CaseSim::ETrack;

namespace
{
	constexpr std::int64_t Hour = 60;
	constexpr std::int64_t Day = 24 * Hour;
	constexpr int RunDays = 140; // twenty weeks
	constexpr int Seeds = 5;
	// What the checks call a lot of money: this much that nothing explains, within the
	// weeks the investigator looks at. Twice the gap that is worth a letter.
	constexpr FCents HeavyAt = 1000000;

	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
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

	constexpr FCents Dollars(std::int64_t Amount)
	{
		return Amount * 100;
	}

	// Our own dice, so a run is the same every time and both sides of a comparison see the same player.
	struct FDice
	{
		std::uint64_t State = 1;

		int Between(int Low, int High)
		{
			State = State * 6364136223846793005ull + 1442695040888963407ull;
			return Low + static_cast<int>((State >> 33) % static_cast<std::uint64_t>(High - Low + 1));
		}
	};

	enum class EMode
	{
		Off,    // no investigator
		On,     // the investigator, and the player says nothing
		Answers // hires the accountant, then settles if the bank covers it
	};

	struct FOutcome
	{
		int Records = 0;
		int Letters = 0;
		int Dropped = 0;
		int Filed = 0;
		int Settled = 0;
		int FirstLetterDay = 0;
		int LineDay = 0;        // the first day the money evidence alone reached probable cause
		FCents Asked = 0;       // the biggest letter
		FCents Unexplained = 0; // the most nothing explains in any one lookback
		FCents Paid = 0;        // to the accountant and in settlements
		float PeakMoney = 0.f;
		float PeakStreet = 0.f;
		std::string Broke;      // what happened that a warning should have come before
	};

	// One player, played hour by hour.
	struct FSim
	{
		FData Data;
		const CaseSim::FData& CaseData = CaseLoad().Data;
		const LaunderingSim::FSetup& Setup = MoneyLoad().Setup;
		LaunderingSim::FMoney Money;
		CaseSim::FCase Case;
		FFile File;
		LaunderingSim::FSignals Signals;
		std::function<void(FSim&)> Player;
		FDice Street;
		int NextStir = 0;
		bool bAnswers = false;
		int Waiting = 0; // 0 nothing, 1 records asked for, 2 a letter is out
		std::int64_t WaitingSince = 0;
		FOutcome Out;

		FSim(EMode Mode, int Seed)
		{
			const std::int64_t Start = 7 * Hour;
			Data = Mode == EMode::Off ? FData{} : Load().Data;
			bAnswers = Mode == EMode::Answers;
			Money = LaunderingSim::NewMoney(Setup, Start);
			Case = CaseSim::NewCase(CaseData, static_cast<std::uint64_t>(100 + Seed), CaseSim::FLink{ CaseSim::ELinkKind::Person, 1 },
				CaseSim::FLink{ CaseSim::ELinkKind::Place, 10 }, Start);
			File = NewFile(Start);
			Street.State = static_cast<std::uint64_t>(7919 * (Seed + 1));
			NextStir = Street.Between(3, 9);
		}

		int Today() const { return LaunderingSim::DayOf(Case.Minute); }
		int Now() const { return static_cast<int>((Case.Minute % Day) / Hour); }

		void Deposit(FCents Amount) { LaunderingSim::DepositCash(Money, Setup, Amount, Signals); }

		// Cash people can see. A reporting seller is a car dealer, say.
		void Spend(FCents Amount, int Seller = -1, bool bReports = false)
		{
			LaunderingSim::PayCash(Money, Setup, { Amount, Seller, bReports, true }, Signals);
		}

		// The little the street sees of anybody who grows: two statements early on, which opens
		// a case, then a neighbor's tip now and then. Always thin.
		void Stir()
		{
			if (Now() != 8 || Today() != NextStir)
			{
				return;
			}
			const bool bFirst = Today() < 10;
			const EEvidence Kind = bFirst ? EEvidence::WitnessStatement : EEvidence::NeighborTip;
			CaseSim::RecordEvidence(Case, CaseData, Kind, bFirst ? 2.f : 1.f, Case.Suspect, CaseSim::EBasis::Report, 0);
			NextStir += Street.Between(18, 30);
		}

		void Note(const FReport& Report)
		{
			const std::int64_t Waited = Case.Minute - WaitingSince;
			const auto Require = [this](bool bOk, const char* What)
			{
				if (!bOk && Out.Broke.empty())
				{
					Out.Broke = std::string(What) + " on day " + std::to_string(Today());
				}
			};
			switch (Report.Sign)
			{
			case ESign::RecordsRequested:
				Require(Waiting == 0, "records asked twice");
				++Out.Records;
				Waiting = 1;
				break;
			case ESign::QuestionsAsked:
				Require(Waiting == 1 && Waited >= Data.Rules.RecordsDays * Day, "a letter without its records warning");
				Require(Report.DueMinute == Case.Minute + Data.Rules.AnswerDays * Day, "a letter without the full time to answer");
				++Out.Letters;
				Out.FirstLetterDay = Out.FirstLetterDay == 0 ? Today() : Out.FirstLetterDay;
				Out.Asked = std::max(Out.Asked, Report.Amount);
				Waiting = 2;
				break;
			case ESign::Dropped:
				Require(Waiting != 0, "dropped with nothing open");
				++Out.Dropped;
				Waiting = 0;
				break;
			case ESign::FindingFiled:
				Require(Waiting == 2 && Waited >= Data.Rules.AnswerDays * Day, "a finding without its letter");
				++Out.Filed;
				Waiting = 0;
				break;
			default:
				return;
			}
			WaitingSince = Case.Minute;
		}

		void Answer()
		{
			const FCents Before = Money.Bank;
			HireAccountant(File, Data, Case, Money, Setup);
			if (StillAsked(File) >= Data.Rules.MinUnexplained && Settle(File, Data, Case, Money, Setup) == EAnswer::Done)
			{
				++Out.Settled;
				Waiting = 0;
			}
			Out.Paid += Before - Money.Bank;
		}

		FOutcome Run(int Days)
		{
			LaunderingSim::FEvents Events;
			while (Today() <= Days)
			{
				Events.clear();
				LaunderingSim::AdvanceTo(Money, Setup, Case.Minute, Signals, Events);
				Player(*this);
				Stir();
				CaseSim::RecordMoneySignals(Case, CaseData, Signals.data(), static_cast<int>(Signals.size()));
				Signals.clear();

				const int FirstNewId = Case.NextItemId;
				const FReport Report = Advance(File, Data, Case, CaseData, Money, Setup);
				for (int Index = 0; Index < Case.ItemCount; ++Index)
				{
					const CaseSim::FItem& Item = Case.Items[Index];
					if (Item.Id >= FirstNewId && Item.Kind == EEvidence::NetWorthAnalysis && Report.Sign != ESign::FindingFiled)
					{
						Out.Broke = "an analysis filed without saying so";
					}
				}
				Note(Report);
				if (bAnswers && Report.Sign == ESign::QuestionsAsked)
				{
					Answer();
				}
				CaseSim::AdvanceGameHour(Case, CaseData);

				if (Now() == 12)
				{
					const float Paper = CaseSim::TrackStrength(Case, CaseData, ETrack::Money);
					Out.PeakMoney = std::max(Out.PeakMoney, Paper);
					Out.PeakStreet = std::max(Out.PeakStreet, CaseSim::TrackStrength(Case, CaseData, ETrack::Street));
					if (Out.LineDay == 0 && Paper >= CaseData.Rules.ProbableCauseAt)
					{
						Out.LineDay = Today();
					}
				}
			}
			Out.Unexplained = MostUnexplained(Days);
			return Out;
		}

		// The most that nothing explains over any stretch of days no longer than the lookback,
		// counted as the letter counts it. No letter can ask for more.
		FCents MostUnexplained(int Days) const
		{
			std::vector<FCents> Net(static_cast<size_t>(Days) + 1, 0); // shown less pay, by day
			for (int Index = 0; Index < File.TrailCount; ++Index)
			{
				const FDay& Line = File.Trail[Index];
				if (Line.Day >= 1 && Line.Day <= Days)
				{
					Net[static_cast<size_t>(Line.Day)] = Line.Shown - Line.Pay;
				}
			}
			FCents Most = 0;
			const int Window = Load().Data.Rules.LookbackWeeks * 7;
			for (int First = 1; First <= Days; ++First)
			{
				FCents Sum = 0;
				for (int Last = First; Last <= std::min(Days, First + Window - 1); ++Last)
				{
					Sum += Net[static_cast<size_t>(Last)];
					Most = std::max(Most, Sum - Setup.Rules.BaseCoverPerMonth * (Last - First + 1) / 30);
				}
			}
			return Most;
		}
	};

	enum class EStyle
	{
		Careful,
		Spender,
		Splitter,
		CarBuyer,
		Washer,
		BigDepositor,
		Count
	};
	constexpr int StyleCount = static_cast<int>(EStyle::Count);
	const char* const StyleNames[StyleCount] = {
		"careful", "lifestyle spender", "deposit splitter", "car buyer", "laundromat washer", "big dirty depositor",
	};

	std::function<void(FSim&)> Behavior(EStyle Style, int Seed)
	{
		FDice Dice{ static_cast<std::uint64_t>(1009 * (static_cast<int>(Style) + 1) + Seed) };
		switch (Style)
		{
		case EStyle::Careful:
			// $150 to $250 a week in the bank and the odd small treat: within the $1,200 a month a life
			// explains. Seeds 3 and 4 split one deposit long ago, so the investigator does look at them.
			return [Dice, Seed](FSim& S) mutable
			{
				if (Seed >= 3 && S.Today() == 1 && S.Now() == 7)
				{
					CaseSim::RecordMoneySignal(S.Case, S.CaseData, CaseSim::EMoneySignal::StructuringFlag, 1.f, Dollars(12000),
						S.Case.Suspect, S.Case.Minute);
				}
				if (S.Now() == 10 && S.Today() % 7 == 2)
				{
					S.Deposit(Dollars(Dice.Between(150, 250)));
				}
				if (S.Now() == 15 && Dice.Between(1, 10) == 1)
				{
					S.Spend(Dollars(Dice.Between(40, 120)));
				}
			};
		case EStyle::Spender:
			// Cash on nice things every other day or so, from modest (seed 0) to lavish (seed 4).
			return [Dice, Seed](FSim& S) mutable
			{
				if (S.Now() == 20 && Dice.Between(0, 1) == 1)
				{
					S.Spend(Dollars(Dice.Between(60 + 40 * Seed, 200 + 100 * Seed)));
				}
			};
		case EStyle::Splitter:
			// Under the report limit, most days.
			return [Dice, Seed](FSim& S) mutable
			{
				if (S.Now() == 10 && Dice.Between(1, 7) <= 3 + Seed)
				{
					S.Deposit(Dollars(Dice.Between(600, 950)));
				}
			};
		case EStyle::CarBuyer:
			// One cheap car, one car, two cars, two dear ones, three: each from its own dealer.
			{
				const int Cars = Seed == 0 || Seed == 1 ? 1 : (Seed == 4 ? 3 : 2);
				const int Price = Seed == 0 ? 9500 : (Seed == 3 ? 15000 : 11000);
				const int First = Dice.Between(5, 15);
				return [Cars, Price, First](FSim& S)
				{
					for (int Car = 0; Car < Cars; ++Car)
					{
						if (S.Now() == 12 && S.Today() == First + 25 * Car)
						{
							S.Spend(Dollars(Price), Car + 1, true);
						}
					}
				};
			}
		case EStyle::Washer:
			// Runs a laundromat and washes through its till. Seeds 0 to 2 stay inside what it could have
			// taken and spend within what it pays them; 3 and 4 put more through and spend twice that.
			return [Dice, Seed](FSim& S) mutable
			{
				const bool bGreedy = Seed >= 3;
				if (S.Today() == 1 && S.Now() == 8)
				{
					const int Type = MoneyLoad().FrontType("Laundromat");
					S.Money.Bank += S.Setup.FrontTypes[static_cast<size_t>(Type)].Price + Dollars(3000);
					int Front = -1;
					LaunderingSim::BuyFront(S.Money, S.Setup, Type, Front);
				}
				if (S.Money.Fronts.empty())
				{
					return;
				}
				if (S.Now() == 18)
				{
					LaunderingSim::RecordRealSales(S.Money, S.Setup, 0, Dollars(Dice.Between(220, 320)));
				}
				const LaunderingSim::EWeekday Weekday = LaunderingSim::WeekdayOf(S.Setup.Rules, S.Today());
				if (Weekday == LaunderingSim::EWeekday::Sunday && S.Now() == 20)
				{
					const LaunderingSim::FFrontLimit Limit = LaunderingSim::FrontLimit(S.Money, S.Setup, 0);
					const FCents Short = std::min(Limit.Capacity, Limit.TrafficSupport) - Limit.SupplySupport;
					if (Short > 0)
					{
						LaunderingSim::BuySupplies(S.Money, S.Setup, 0, Short / 4);
					}
					const FCents Room = LaunderingSim::FrontLimit(S.Money, S.Setup, 0).Room;
					const FCents Cash = bGreedy ? Room + Dollars(Dice.Between(1000, 2000)) : Room * Dice.Between(85, 100) / 100;
					if (Cash > 0)
					{
						LaunderingSim::PutCashThroughTill(S.Money, S.Setup, 0, Cash);
					}
				}
				if (Weekday == LaunderingSim::EWeekday::Monday && S.Now() == 12)
				{
					const FCents Explains = Dollars(280) + S.Money.Fronts[0].LastWeek.PaidToOwner;
					const FCents Spent = Explains * (bGreedy ? 200 : 80) / 100;
					if (Spent > 0)
					{
						S.Spend(Spent);
					}
				}
			};
		default:
		{
			// $12,000 to $25,000 over the counter every two or three weeks, and some spending.
			int Next = Dice.Between(3, 10);
			return [Dice, Next](FSim& S) mutable
			{
				if (S.Now() == 11 && S.Today() == Next)
				{
					S.Deposit(Dollars(Dice.Between(12000, 25000)));
					Next += Dice.Between(14, 21);
				}
				if (S.Now() == 20 && Dice.Between(1, 5) == 1)
				{
					S.Spend(Dollars(Dice.Between(100, 300)));
				}
			};
		}
		}
	}

	FOutcome Play(EStyle Style, int Seed, EMode Mode)
	{
		FSim Sim(Mode, Seed);
		Sim.Player = Behavior(Style, Seed);
		return Sim.Run(RunDays);
	}

	double Seconds(std::chrono::steady_clock::time_point Since)
	{
		return std::chrono::duration<double>(std::chrono::steady_clock::now() - Since).count();
	}

	double InDollars(FCents Cents)
	{
		return static_cast<double>(Cents) / 100.0;
	}

	// How the sum of money a player can't explain reaches the world.
	enum class EChannel
	{
		Treats,     // cash spent where people see it, a little each day for four weeks
		OneCar,     // one car from a dealer who reports it
		Split,      // deposits of $950 a day until it is all in
		OneDeposit, // all over the counter at once
		Count
	};
	constexpr int ChannelCount = static_cast<int>(EChannel::Count);
	const char* const ChannelNames[ChannelCount] = { "treats", "one car", "split deposits", "one deposit" };

	FOutcome Spree(EChannel Channel, int Gross, int Seed, EMode Mode)
	{
		FSim Sim(Mode, Seed);
		int Left = Gross;
		Sim.Player = [Channel, Gross, Left](FSim& S) mutable
		{
			const int Today = S.Today();
			if (Channel == EChannel::Treats && S.Now() == 20 && Today >= 8 && Today < 36)
			{
				S.Spend(Dollars(Gross) / 28);
			}
			else if (Channel == EChannel::OneCar && S.Now() == 12 && Today == 8)
			{
				S.Spend(Dollars(Gross), 1, true);
			}
			else if (Channel == EChannel::Split && S.Now() == 10 && Today >= 8 && Left > 0)
			{
				S.Deposit(Dollars(std::min(950, Left)));
				Left -= std::min(950, Left);
			}
			else if (Channel == EChannel::OneDeposit && S.Now() == 12 && Today == 8)
			{
				S.Deposit(Dollars(Gross));
			}
		};
		return Sim.Run(100);
	}

	// Spends the same amount where people see it every month, for forty weeks. Paying: hires the
	// accountant for every letter, from clean money earned some other way, and never settles.
	FOutcome Steady(int Monthly, int Seed, bool bPaying)
	{
		FSim Sim(EMode::On, Seed);
		Sim.Money.Bank = Dollars(100000);
		Sim.Player = [Monthly, bPaying](FSim& S)
		{
			if (S.Now() == 20)
			{
				S.Spend(Dollars(Monthly) / 30);
			}
			if (bPaying && S.File.Stage == EStage::Asking && !S.File.bAccountant)
			{
				const FCents Before = S.Money.Bank;
				HireAccountant(S.File, S.Data, S.Case, S.Money, S.Setup);
				S.Out.Paid += Before - S.Money.Bank;
			}
		};
		return Sim.Run(280);
	}
}

SIM_TEST("balance: a careful player never gets a letter, even when an old slip puts the investigator on them")
{
	const auto Began = std::chrono::steady_clock::now();
	int Looked = 0;
	for (int Seed = 0; Seed < Seeds; ++Seed)
	{
		const FOutcome Off = Play(EStyle::Careful, Seed, EMode::Off);
		const FOutcome On = Play(EStyle::Careful, Seed, EMode::On);
		Looked += On.Records;
		const std::string Where = "seed " + std::to_string(Seed);
		EXPECT_TRUE(On.Letters == 0 && On.Filed == 0, Where + ": a letter or a finding");
		EXPECT_TRUE(On.PeakMoney == Off.PeakMoney && On.LineDay == 0, Where + ": the investigator changes nothing");
		EXPECT_LT(InDollars(On.Unexplained), InDollars(Load().Data.Rules.MinUnexplained), Where + ": within what a life explains");
	}
	EXPECT_GE(Looked, 1, "the investigator did ask for records on a slip");
	EXPECT_SECONDS(Seconds(Began), 5.0, "careful runs");
}

SIM_TEST("balance: six kinds of player over twenty weeks: each finding is warned of, and only heavy money wins alone")
{
	const auto Began = std::chrono::steady_clock::now();
	std::printf("    %d seeds, %d days. off/on = investigator; line = seeds where money alone reaches probable cause\n", Seeds, RunDays);
	std::printf("    %-19s %-13s %-13s %-8s %-7s %-9s %-6s %-9s | %s\n", "style", "unexplained $", "let/file/drop", "biggest", "1st day",
		"money", "line", "line day", "answers: let/settled/filed, paid $");
	int Findings = 0;
	for (int Index = 0; Index < StyleCount; ++Index)
	{
		const EStyle Style = static_cast<EStyle>(Index);
		FOutcome Sum;
		FOutcome Said;
		FCents Least = -1;
		FCents Most = 0;
		float PeakOff = 0.f;
		int LinesOff = 0;
		int LinesOn = 0;
		int FirstLineOff = 0; // the earliest day, of any seed
		int FirstLineOn = 0;
		const auto Earliest = [](int A, int B) { return A == 0 || (B != 0 && B < A) ? B : A; };
		for (int Seed = 0; Seed < Seeds; ++Seed)
		{
			const FOutcome Off = Play(Style, Seed, EMode::Off);
			const FOutcome On = Play(Style, Seed, EMode::On);
			const FOutcome Answered = Play(Style, Seed, EMode::Answers);
			const std::string Where = std::string(StyleNames[Index]) + ", seed " + std::to_string(Seed);
			EXPECT_TRUE(On.Broke.empty(), Where + ": " + On.Broke);
			EXPECT_TRUE(Answered.Broke.empty(), Where + ", answering: " + Answered.Broke);
			EXPECT_TRUE(Off.Records == 0 && Off.Filed == 0, Where + ": switched off, silent");
			EXPECT_LT(On.PeakStreet, Load().Data.Rules.DrugThinBelow, Where + ": the drug evidence stays thin");
			EXPECT_TRUE(On.Letters == 0 || (On.Asked >= Load().Data.Rules.MinUnexplained && On.Asked <= On.Unexplained),
				Where + ": a letter about money that isn't there");
			EXPECT_TRUE(Style != EStyle::Washer || Seed >= 3 || On.Letters == 0, Where + ": a careful washer got a letter");
			EXPECT_TRUE(On.LineDay == 0 || On.Unexplained >= HeavyAt, Where + ": money alone won on "
				+ SimTest::Num(InDollars(On.Unexplained)) + " unexplained");

			Sum.Letters += On.Letters;
			Sum.Filed += On.Filed;
			Sum.Dropped += On.Dropped;
			Sum.Asked = std::max(Sum.Asked, On.Asked);
			Sum.PeakMoney = std::max(Sum.PeakMoney, On.PeakMoney);
			PeakOff = std::max(PeakOff, Off.PeakMoney);
			LinesOff += Off.LineDay > 0 ? 1 : 0;
			LinesOn += On.LineDay > 0 ? 1 : 0;
			FirstLineOff = Earliest(FirstLineOff, Off.LineDay);
			FirstLineOn = Earliest(FirstLineOn, On.LineDay);
			Sum.FirstLetterDay = Earliest(Sum.FirstLetterDay, On.FirstLetterDay);
			Least = Least < 0 ? On.Unexplained : std::min(Least, On.Unexplained);
			Most = std::max(Most, On.Unexplained);
			Said.Letters += Answered.Letters;
			Said.Settled += Answered.Settled;
			Said.Filed += Answered.Filed;
			Said.Paid += Answered.Paid;
		}
		Findings += Sum.Filed;
		std::printf("    %-19s %5.0f-%-7.0f %3d/%2d/%-7d %-8.0f %-7d %3.0f>%-5.0f %d>%-4d %3d>%-5d | %d/%d/%d, %.0f\n", StyleNames[Index], InDollars(Least),
			InDollars(Most), Sum.Letters, Sum.Filed, Sum.Dropped, InDollars(Sum.Asked), Sum.FirstLetterDay, PeakOff, Sum.PeakMoney, LinesOff,
			LinesOn, FirstLineOff, FirstLineOn, Said.Letters, Said.Settled, Said.Filed, InDollars(Said.Paid));
	}
	EXPECT_GE(Findings, 10, "enough findings for the warning checks to mean something");
	EXPECT_SECONDS(Seconds(Began), 5.0, "the six styles");
}

SIM_TEST("balance: the money alone reaches probable cause only when a lot of it can't be explained")
{
	const auto Began = std::chrono::steady_clock::now();
	const int Gross[] = { 6000, 8000, 10000, 12000, 15000, 20000, 30000, 50000 };
	std::printf("    cell: biggest letter $k, then money peak off>on, * = reaches probable cause (50)\n");
	std::printf("    %-9s", "shown $k");
	for (const char* Name : ChannelNames)
	{
		std::printf(" %-18s", Name);
	}
	std::printf("\n");
	for (const int Amount : Gross)
	{
		std::printf("    %-9d", Amount / 1000);
		for (int Index = 0; Index < ChannelCount; ++Index)
		{
			const EChannel Channel = static_cast<EChannel>(Index);
			const FOutcome Off = Spree(Channel, Amount, 1, EMode::Off);
			const FOutcome On = Spree(Channel, Amount, 1, EMode::On);
			const std::string Where = std::string(ChannelNames[Index]) + " of " + std::to_string(Amount);
			EXPECT_TRUE(On.Broke.empty(), Where + ": " + On.Broke);
			EXPECT_TRUE(On.LineDay == 0 || On.Unexplained >= HeavyAt, Where + ": money alone won on "
				+ SimTest::Num(InDollars(On.Unexplained)) + " unexplained");
			EXPECT_TRUE(Channel == EChannel::Split || Off.LineDay == 0, Where + ": without the investigator only splitting gets there");
			EXPECT_TRUE(Amount < 30000 || On.LineDay > 0, Where + ": with them, a lot of money always does");
			std::printf(" %4.1f %3.0f%s>%3.0f%-6s", InDollars(On.Asked) / 1000.0, Off.PeakMoney, Off.LineDay > 0 ? "*" : "",
				On.PeakMoney, On.LineDay > 0 ? "*" : "");
		}
		std::printf("\n");
	}
	EXPECT_SECONDS(Seconds(Began), 5.0, "the sweep");
}

SIM_TEST("balance: steady spending: twice what a life explains is left alone, and the accountant can't cover five times it")
{
	const auto Began = std::chrono::steady_clock::now();
	std::printf("    280 days, 3 seeds. letters/findings in all, silent and paying the accountant for every letter\n");
	std::printf("    %-9s %-8s %-8s %s\n", "$/month", "silent", "paying", "paid $");
	for (const int Monthly : { 2500, 3500, 4500, 5500, 6000 })
	{
		FOutcome Silent;
		FOutcome Paying;
		for (int Seed = 0; Seed < 3; ++Seed)
		{
			const FOutcome Quiet = Steady(Monthly, Seed, false);
			const FOutcome Hired = Steady(Monthly, Seed, true);
			const std::string Where = "$" + std::to_string(Monthly) + " a month, seed " + std::to_string(Seed);
			EXPECT_TRUE(Quiet.Broke.empty() && Hired.Broke.empty(), Where + ": " + Quiet.Broke + Hired.Broke);
			EXPECT_TRUE(Monthly > 2500 || Quiet.Letters == 0, Where + ": a letter for twice what a life explains");
			EXPECT_TRUE(Monthly < 6000 || Hired.Filed > 0, Where + ": the accountant covered five times what a life explains");
			EXPECT_TRUE(Hired.LineDay == 0 || Hired.Unexplained >= HeavyAt, Where + ": money alone won on light money");
			Silent.Letters += Quiet.Letters;
			Silent.Filed += Quiet.Filed;
			Paying.Letters += Hired.Letters;
			Paying.Filed += Hired.Filed;
			Paying.Paid += Hired.Paid;
		}
		std::printf("    %-9d %2d/%-5d %2d/%-5d %.0f\n", Monthly, Silent.Letters, Silent.Filed, Paying.Letters, Paying.Filed, InDollars(Paying.Paid));
	}
	EXPECT_SECONDS(Seconds(Began), 5.0, "steady spenders");
}
