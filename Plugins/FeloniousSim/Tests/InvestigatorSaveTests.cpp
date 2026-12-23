// Automated tests for saving and loading the financial investigator's file (section 67), beside
// the money (section 34) and the case file (section 60) it works from.
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that cut-off and flipped copies are refused, is checked
// for every section at once in SaveCoverageTests.cpp. Here:
//   - whole inquiries end the same with the game closed and opened again all along, in the middle
//     of an hour too: the same signs at the same minutes, the same amounts and the same evidence;
//   - what the investigator filed is still in the case file after a reload, and still makes the tax case;
//   - an answer to a letter and a finding are one action each, and a crash never leaves half of one;
//   - broken numbers and a newer game's file are refused;
//   - a save from before there was an investigator starts a new file, with nothing old counted.

#include "CaseData.h"
#include "InvestigatorData.h"
#include "LaunderingData.h"
#include "SaveCoverageLists.h"
#include "SaveSamples.h"
#include "SaveTestStorage.h"
#include "TestFramework.h"

#include "Case/CaseModel.h"
#include "Investigator/InvestigatorModel.h"
#include "Laundering/LaunderingModel.h"
#include "Saving/BankSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/InvestigatorSaveSections.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace InvestigatorSim;
using CaseSim::EEvidence;

namespace
{
	constexpr std::int64_t Day = 24 * 60;
	constexpr int ThirdsPerDay = 24 * 3; // Step does a third of an hour
	const std::string PlayerKey = "Player1";

	constexpr FCents Dollars(std::int64_t Amount) { return Amount * 100; }

	// The numbers all three play by: the playable slice's, where the investigator arrives.
	struct FTables
	{
		SimTest::FInvestigatorDataLoad Rules;
		SimTest::FCaseDataLoad Case;
		SimTest::FLaunderingData Money;
	};
	const FTables& Tables()
	{
		static const FTables Loaded = []
		{
			const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
			const std::string Folder = std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
			return FTables{ SimTest::LoadInvestigatorData(Folder, "Stage3"), SimTest::LoadCaseData(Folder, "Stage3"), SimTest::LoadMoneyRules(Folder, "Standard") };
		}();
		return Loaded;
	}
	const FData& Rules() { return Tables().Rules.Data; }
	const CaseSim::FData& CaseRules() { return Tables().Case.Data; }
	const LaunderingSim::FSetup& MoneyRules() { return Tables().Money.Setup; }

	// One player's money, the case against them and the investigator's file.
	struct FWorld
	{
		LaunderingSim::FMoney Money;
		CaseSim::FCase Case;
		FFile File;

		int DayNow() const { return LaunderingSim::DayOf(Case.Minute); }
		int HourNow() const { return static_cast<int>(Case.Minute % Day / 60); }
	};

	FWorld Start()
	{
		FWorld World;
		World.Money = LaunderingSim::NewMoney(MoneyRules(), 7 * 60);
		World.Case = CaseSim::NewCase(CaseRules(), 7, { CaseSim::ELinkKind::Person, 1 }, { CaseSim::ELinkKind::Place, 10 }, 7 * 60);
		World.File = NewFile(7 * 60);
		return World;
	}

	// ---- The save ----

	SaveSim::FSections Save(const FWorld& World)
	{
		SaveSim::FSections Sections;
		Sections[{ SaveSim::Section::Bank, PlayerKey }] = SaveSim::WriteBank(World.Money, MoneyRules());
		Sections[{ SaveSim::Section::Case, PlayerKey }] = SaveSim::WriteCase(World.Case);
		Sections[{ SaveSim::Section::Investigator, PlayerKey }] = SaveSim::WriteInvestigator(World.File);
		return Sections;
	}

	// As the game reads them: a save with no investigator's file in it starts a new one.
	bool Load(const SaveSim::FSections& Sections, FWorld& Out, std::string& Problem)
	{
		FWorld World;
		if (!SaveSim::ReadBank(Sections.at({ SaveSim::Section::Bank, PlayerKey }), MoneyRules(), World.Money, Problem)
			|| !SaveSim::ReadCase(Sections.at({ SaveSim::Section::Case, PlayerKey }), World.Case, Problem))
		{
			return false;
		}
		const auto Found = Sections.find({ SaveSim::Section::Investigator, PlayerKey });
		if (Found == Sections.end())
		{
			World.File = NewFile(World.Case.Minute);
		}
		else if (!SaveSim::ReadInvestigator(Found->second, World.File, Problem))
		{
			return false;
		}
		Out = World;
		return true;
	}

	bool Reload(const FWorld& In, FWorld& Out)
	{
		std::string Problem;
		return Load(Save(In), Out, Problem);
	}

	// ---- What the player does ----

	// Everything one hour of a story can do. What came of it goes in the log.
	struct FHands
	{
		FWorld& World;
		LaunderingSim::FSignals& Signals;
		std::string& Log;

		bool At(int DayNumber, int HourOfDay) const { return World.DayNow() == DayNumber && World.HourNow() == HourOfDay; }
		// Days since the letter came, or -1 with none out.
		int LetterDays() const { return World.File.Stage == EStage::Asking ? World.DayNow() - World.File.LetterDay - 1 : -1; }

		void Deposit(FCents Amount) { LaunderingSim::DepositCash(World.Money, MoneyRules(), Amount, Signals); }
		void BuyForCash(FCents Amount, int Seller) { LaunderingSim::PayCash(World.Money, MoneyRules(), { Amount, Seller, true, true }, Signals); }
		// A bank flag, which opens a case by itself.
		void Flag()
		{
			CaseSim::RecordMoneySignal(World.Case, CaseRules(), CaseSim::EMoneySignal::StructuringFlag, 1.f, Dollars(12000), World.Case.Suspect, World.Case.Minute);
		}
		void Hire() { SimTest::Put(Log, "hire", static_cast<int>(HireAccountant(World.File, Rules(), World.Case, World.Money, MoneyRules())), World.File.Explained); }
		void SettleUp()
		{
			World.Money.Bank += SettlePrice(World.File, Rules()); // clean money from somewhere
			SimTest::Put(Log, "settle", static_cast<int>(Settle(World.File, Rules(), World.Case, World.Money, MoneyRules())));
		}
		void Raid()
		{
			CaseSim::RecordEvidence(World.Case, CaseRules(), EEvidence::GrowSeized, 1.f, World.Case.Suspect, CaseSim::EBasis::Warrant, 0);
			CaseSim::RecordEvidence(World.Case, CaseRules(), EEvidence::ProductSeized, 1.f, World.Case.Suspect, CaseSim::EBasis::Warrant, 0);
			const CaseSim::FArrestReport Report = CaseSim::Arrest(World.Case, CaseRules());
			SimTest::Put(Log, "arrest", Report.bHeld, Report.ChargeCount, Report.Strength, Report.ItemsToCourt);
		}
	};

	struct FStory
	{
		const char* Name;
		int Days;
		void (*Live)(FHands& Hands);
	};

	const std::vector<FStory>& Stories()
	{
		static const std::vector<FStory> All = {
			{ "letters nobody answers", 200, [](FHands& Hands)
			{
				if (Hands.World.HourNow() == 10)
				{
					Hands.Deposit(Dollars(900));
				}
			} },
			{ "an accountant", 60, [](FHands& Hands)
			{
				if (Hands.At(1, 7))
				{
					Hands.Flag();
				}
				if (Hands.World.HourNow() == 10 && Hands.World.DayNow() <= 9)
				{
					Hands.Deposit(Dollars(450));
					Hands.Deposit(Dollars(450)); // twice in one minute
				}
				if ((Hands.LetterDays() == 2 || Hands.LetterDays() == 3) && Hands.World.HourNow() == 15)
				{
					Hands.Hire(); // the day after, they say they already work for you
				}
			} },
			{ "a settlement", 130, [](FHands& Hands)
			{
				if (Hands.World.HourNow() == 10 && (Hands.World.DayNow() <= 45 || Hands.World.DayNow() > 75))
				{
					Hands.Deposit(Dollars(Hands.LetterDays() < 0 ? 900 : 20));
				}
				if (Hands.LetterDays() == 4 && Hands.World.HourNow() == 12)
				{
					Hands.SettleUp();
				}
			} },
			{ "two cars for cash", 90, [](FHands& Hands)
			{
				if (Hands.At(2, 12) || Hands.At(3, 12))
				{
					Hands.BuyForCash(Dollars(11000), Hands.World.DayNow());
				}
			} },
			{ "lying low", 70, [](FHands& Hands)
			{
				if (Hands.World.HourNow() == 10 && Hands.World.DayNow() <= 20)
				{
					Hands.Deposit(Dollars(900));
				}
				if (Hands.LetterDays() == 1 && Hands.World.HourNow() == 20)
				{
					Hands.World.Money.Visible.clear(); // the Cover meter's month has passed
					for (int Index = 0; Index < Hands.World.Case.ItemCount; ++Index)
					{
						CaseSim::WithdrawItem(Hands.World.Case, Hands.World.Case.Items[Index].Id); // and the leads dry up
					}
				}
			} },
			{ "arrests", 150, [](FHands& Hands)
			{
				if (Hands.World.HourNow() == 10)
				{
					Hands.Deposit(Dollars(900));
				}
				// The first while the records are out, the next with a letter waiting.
				const bool bFirst = Hands.World.File.Stage == EStage::Records && Hands.World.Case.Arrests == 0 && Hands.World.HourNow() == 13;
				const bool bNext = Hands.LetterDays() == 3 && Hands.World.Case.Arrests == 1 && Hands.World.HourNow() == 13;
				if (bFirst || bNext)
				{
					Hands.Raid();
				}
			} },
			{ "a laundromat's owner", 130, [](FHands& Hands)
			{
				FWorld& World = Hands.World;
				if (Hands.At(1, 8))
				{
					Hands.Flag();
					World.Money.Bank += Dollars(40000);
					for (int Index = 0; Index < 2; ++Index)
					{
						int Front = -1;
						LaunderingSim::BuyFront(World.Money, MoneyRules(), 0, Front); // two, so two payments come in one minute
					}
				}
				if (World.HourNow() == 18)
				{
					for (int Front = 0; Front < static_cast<int>(World.Money.Fronts.size()); ++Front)
					{
						LaunderingSim::RecordRealSales(World.Money, MoneyRules(), Front, Dollars(430));
						LaunderingSim::PutCashThroughTill(World.Money, MoneyRules(), Front, Dollars(Front == 0 ? 60 : 150));
					}
					Hands.Deposit(Dollars(700));
				}
				if (Hands.LetterDays() == 5 && World.HourNow() == 9)
				{
					Hands.Hire();
				}
			} },
			// Whatever the dice say, hour by hour.
			{ "a rough half year", 190, [](FHands& Hands)
			{
				FWorld& World = Hands.World;
				SimTest::FScriptDice Dice(static_cast<int>(World.Case.Minute));
				if (Dice.OneIn(20))
				{
					Hands.Deposit(Dollars(100 + Dice.Below(1500)));
				}
				if (Dice.OneIn(400))
				{
					Hands.BuyForCash(Dollars(3000 + Dice.Below(12000)), Dice.Below(3));
				}
				if (Hands.LetterDays() >= 0 && Dice.OneIn(200))
				{
					Hands.Hire();
				}
				if (Hands.LetterDays() >= 0 && Dice.OneIn(400))
				{
					Hands.SettleUp();
				}
				if (Dice.OneIn(1500))
				{
					Hands.Raid();
				}
			} },
		};
		return All;
	}

	// A third of an hour, because the game can be closed in the middle of one: what the player does
	// and what the bank makes of it, then a look by the investigator, then the police and the clock.
	void Step(const FStory& Story, FWorld& World, int Number, std::string& Log, FReport* OutReport = nullptr)
	{
		const int Third = (Number - 1) % 3;
		if (Third == 0)
		{
			LaunderingSim::FSignals Signals;
			LaunderingSim::FEvents Events;
			LaunderingSim::AdvanceTo(World.Money, MoneyRules(), World.Case.Minute, Signals, Events);
			FHands Hands{ World, Signals, Log };
			Story.Live(Hands);
			CaseSim::RecordMoneySignals(World.Case, CaseRules(), Signals.data(), static_cast<int>(Signals.size()));
			SimTest::Put(Log, "money", World.Money.Bank, Signals.size(), Events.size());
		}
		else if (Third == 1)
		{
			const FReport Report = Advance(World.File, Rules(), World.Case, CaseRules(), World.Money, MoneyRules());
			SimTest::Put(Log, SignNames[static_cast<int>(Report.Sign)], World.File.Minute, Report.Amount, Report.DueMinute, Report.ItemId);
			SimTest::Put(Log, StageNames[static_cast<int>(World.File.Stage)], StillAsked(World.File), SettlePrice(World.File, Rules()),
				Unexplained(World.File, Rules(), MoneyRules()));
			if (OutReport != nullptr)
			{
				*OutReport = Report;
			}
		}
		else
		{
			const CaseSim::FHourReport Report = CaseSim::AdvanceGameHour(World.Case, CaseRules());
			SimTest::Put(Log, "case", Report.Strength, static_cast<int>(Report.State), World.Case.ItemCount, World.Case.NextItemId, static_cast<int>(Report.Whisper), Report.RulingCount);
		}
	}

	// Plays a story from its start until the investigator does this, or for its length. True if they did.
	bool PlayUntil(const FStory& Story, ESign Sign, FWorld& World, int& Number, FReport& Report)
	{
		std::string Log;
		for (Number = 1; Number <= Story.Days * ThirdsPerDay; ++Number)
		{
			Log.clear();
			Report = FReport{};
			Step(Story, World, Number, Log, &Report);
			if (Report.Sign == Sign)
			{
				return true;
			}
		}
		return false;
	}

	// How long a story takes until its first letter has been dealt with, and a day after that.
	int UntilFirstLetterIsOver(const FStory& Story)
	{
		FWorld World = Start();
		std::string Log;
		bool bAsked = false;
		const int Steps = Story.Days * ThirdsPerDay;
		for (int Number = 1; Number <= Steps; ++Number)
		{
			Step(Story, World, Number, Log);
			if (bAsked && World.File.Stage != EStage::Asking)
			{
				return std::min(Number + ThirdsPerDay, Steps);
			}
			bAsked = World.File.Stage == EStage::Asking;
		}
		return Steps;
	}

	const FStory& Story(const char* Name)
	{
		const auto Found = std::find_if(Stories().begin(), Stories().end(), [Name](const FStory& Each) { return std::string(Name) == Each.Name; });
		return Found != Stories().end() ? *Found : Stories().front();
	}

	const CaseSim::FItem* Filed(const CaseSim::FCase& Case)
	{
		for (int Index = 0; Index < Case.ItemCount; ++Index)
		{
			if (Case.Items[Index].Kind == EEvidence::NetWorthAnalysis)
			{
				return &Case.Items[Index];
			}
		}
		return nullptr;
	}
}

template <>
struct SimTest::TSavedStruct<FWorld>
{
	static constexpr bool bListed = true;
	static constexpr const char* Name = "FWorld";
	static constexpr const char* ValueNames = "Money, Case, File";
	template <typename TStruct>
	static auto Values(TStruct& Struct)
	{
		return std::tie(Struct.Money, Struct.Case, Struct.File);
	}
};

SIM_TEST("investigator save: every kind of inquiry ends the same with the game closed in the middle of every hour, once a day or once a week")
{
	for (const std::vector<std::string>* Problems : { &Tables().Rules.Problems, &Tables().Case.Problems, &Tables().Money.Problems })
	{
		EXPECT_TRUE(Problems->empty(), "the tables load");
	}
	bool bStages[static_cast<int>(EStage::Count)] = {};
	int Signs[static_cast<int>(ESign::Count)] = {};
	int Hired = 0;
	int Settled = 0;
	int Paid = 0;
	int Arrests = 0;
	int Longest = 0;
	for (const FStory& Each : Stories())
	{
		const auto Live = [&Each](FWorld& World, int Number, std::string& Log) { Step(Each, World, Number, Log); };
		const int Steps = Each.Days * ThirdsPerDay;
		const int Closely = UntilFirstLetterIsOver(Each);
		// Three times an hour until the first letter is dealt with. Then the whole story, closed
		// about once a day and once a week, at another point of the hour each time.
		for (const auto& [Every, Thirds] : { std::pair{ 1, Closely }, std::pair{ 71, Steps }, std::pair{ 502, Steps } })
		{
			std::string NotTheSame;
			const std::string Different = SimTest::DiffersAfterReloads(Start(), Thirds, Every, Live, [&NotTheSame](const FWorld& In, FWorld& Out)
			{
				const SaveSim::FSections Saved = Save(In);
				std::string Problem;
				const bool bLoaded = Load(Saved, Out, Problem);
				if (NotTheSame.empty() && (!bLoaded || Save(Out) != Saved))
				{
					NotTheSame = "day " + std::to_string(In.DayNow()) + ", hour " + std::to_string(In.HourNow()) + ": " + Problem;
				}
				return bLoaded;
			});
			EXPECT_TRUE(Different.empty(), std::string(Each.Name) + ", closed after every " + std::to_string(Every) + " thirds of an hour: " + Different);
			EXPECT_TRUE(NotTheSame.empty(), std::string(Each.Name) + ": what was loaded saves as something else, " + NotTheSame);
		}

		// What there was to compare.
		FWorld World = Start();
		std::string Log;
		for (int Number = 1; Number <= Steps; ++Number)
		{
			FReport Report;
			Step(Each, World, Number, Log, &Report);
			if (Number <= Closely)
			{
				++Signs[static_cast<int>(Report.Sign)];
				bStages[static_cast<int>(World.File.Stage)] = true;
			}
			Hired += World.File.bAccountant ? 1 : 0;
			Settled += World.File.SettledMinute > 0 ? 1 : 0;
			Paid = std::max(Paid, World.File.PayRead.Count);
			Longest = std::max(Longest, World.File.TrailCount);
		}
		Arrests += World.Case.Arrests;
	}
	for (int Stage = 0; Stage < static_cast<int>(EStage::Count); ++Stage)
	{
		EXPECT_TRUE(bStages[Stage], std::string("the game was closed while the file said ") + StageNames[Stage]);
	}
	for (int Sign = 1; Sign < static_cast<int>(ESign::Count); ++Sign)
	{
		EXPECT_GE(Signs[Sign], 3, std::string("the game was closed right before and after ") + SignNames[Sign]);
	}
	EXPECT_TRUE(Hired > 0 && Settled > 0 && Arrests >= 3, "with accountants, settlements and arrests among them");
	EXPECT_TRUE(Paid >= 2, "two fronts paid in one minute");
	EXPECT_TRUE(Longest == MaxTrailDays, "and one trail was as long as they get, not " + std::to_string(Longest));
}

SIM_TEST("investigator save: the check can tell when a save forgets something the investigator goes by")
{
	struct FForget
	{
		const char* What;
		const char* Story;
		void (*Forget)(FWorld& World);
	};
	const FForget All[] = {
		{ "which deposits were already read", "an accountant", [](FWorld& World) { World.File.ShownRead.Count = 0; } },
		{ "which pay was already read", "a laundromat's owner", [](FWorld& World) { World.File.PayRead.Count = 0; } },
		{ "the oldest day of the trail", "two cars for cash", [](FWorld& World) { World.File.Trail[0].Shown = 0; } },
		{ "what the letter asks about", "letters nobody answers", [](FWorld& World) { World.File.Amount = std::max<FCents>(World.File.Amount - 1, 0); } },
		{ "what the accountant explained", "an accountant", [](FWorld& World) { World.File.Explained = 0; } },
		{ "that there is an accountant", "an accountant", [](FWorld& World) { World.File.bAccountant = false; } },
		{ "which days the letter covers", "letters nobody answers", [](FWorld& World) { World.File.LetterDay = std::min(World.File.LetterDay, 5); } },
		{ "the date on the letter", "two cars for cash", [](FWorld& World) { World.File.DueMinute += 60; } },
		{ "when another inquiry may start", "letters nobody answers", [](FWorld& World) { World.File.NotBeforeMinute = 0; } },
		{ "which days were answered for", "letters nobody answers", [](FWorld& World) { World.File.UsedThroughDay = 0; } },
		{ "that the tax was settled", "a settlement", [](FWorld& World) { World.File.SettledMinute = 0; } },
		{ "which case the letter is about", "arrests", [](FWorld& World) { World.File.CaseNumber = World.Case.CaseNumber; } },
		{ "the analysis in the case file", "two cars for cash", [](FWorld& World)
		{
			if (const CaseSim::FItem* Item = Filed(World.Case))
			{
				CaseSim::WithdrawItem(World.Case, Item->Id);
			}
		} },
	};
	for (const FForget& Each : All)
	{
		const FStory& Played = Story(Each.Story);
		const std::string Different = SimTest::DiffersAfterReloads(Start(), Played.Days * ThirdsPerDay, 1,
			[&Played](FWorld& World, int Number, std::string& Log) { Step(Played, World, Number, Log); },
			[&Each](const FWorld& In, FWorld& Out)
			{
				const bool bLoaded = Reload(In, Out);
				Each.Forget(Out);
				return bLoaded;
			});
		EXPECT_TRUE(!Different.empty(), std::string("a save that forgot ") + Each.What + " would be noticed");
	}
}

SIM_TEST("investigator save: what the investigator filed is still in the case file after a reload, and still makes the tax case")
{
	FWorld World = Start();
	int Number = 0;
	FReport Report;
	EXPECT_TRUE(PlayUntil(Story("two cars for cash"), ESign::FindingFiled, World, Number, Report), "a finding is filed");
	const CaseSim::FItem* Item = Filed(World.Case);
	EXPECT_TRUE(Item != nullptr && Item->Id == Report.ItemId && Item->Strength > 0.f, "as an item in the case file");
	FWorld Back;
	EXPECT_TRUE(Reload(World, Back), "it loads");
	const CaseSim::FItem* Kept = Filed(Back.Case);
	EXPECT_TRUE(Kept != nullptr && Item != nullptr && SimTest::Difference(*Item, *Kept).empty(), "the same item, to the last bit");
	const float Strength = CaseSim::Strength(World.Case, CaseRules());
	EXPECT_TRUE(SimTest::SameBits(Strength, CaseSim::Strength(Back.Case, CaseRules())) && Strength >= CaseRules().Rules.ProbableCauseAt,
		"worth the same, enough for an arrest");

	// The arrest it leads to is the same, tax charge and all, and so is what goes to court.
	const auto Charges = [](const CaseSim::FArrestReport& Arrest)
	{
		std::string Names = Arrest.bHeld ? "held for" : "let go";
		for (int Index = 0; Index < Arrest.ChargeCount; ++Index)
		{
			Names += " " + Tables().Case.ChargeNames[static_cast<std::size_t>(Arrest.Charges[Index].Charge)];
		}
		return Names;
	};
	FWorld Held = World;
	FWorld HeldAfter = Back;
	const std::string Filing = Charges(CaseSim::Arrest(Held.Case, CaseRules()));
	EXPECT_TRUE(Filing.find("TaxEvasion") != std::string::npos && Charges(CaseSim::Arrest(HeldAfter.Case, CaseRules())) == Filing, "the same charges: " + Filing);
	FWorld InCourt;
	EXPECT_TRUE(Reload(HeldAfter, InCourt) && Filed(InCourt.Case) != nullptr && Filed(InCourt.Case)->bWithCourt, "it goes to court with the case, and stays there in the save");
	EXPECT_TRUE(Charges(CaseSim::CourtReview(InCourt.Case, CaseRules(), 1)) == Charges(CaseSim::CourtReview(Held.Case, CaseRules(), 1)), "and court sees the same case");

	// It is saved by name. A game that has no such evidence leaves it out, and only it.
	const SaveSim::FSection Saved = SaveSim::WriteCase(World.Case);
	int LeftOut = 0;
	for (const auto& [Name, Payload] : SimTest::WithEachNameChanged(Saved.Payload))
	{
		if (Name == "NetWorthAnalysis")
		{
			CaseSim::FCase Older;
			std::string Problem;
			EXPECT_TRUE(SaveSim::ReadCase({ Saved.Version, Payload }, Older, Problem), "a game without it still loads the case: " + Problem);
			EXPECT_TRUE(Filed(Older) == nullptr && Older.ItemCount == World.Case.ItemCount - 1 && Older.NextItemId == World.Case.NextItemId, "with only that item left out");
			++LeftOut;
		}
	}
	EXPECT_TRUE(LeftOut == 1, "its kind is in the save by name, once");

	// Half a year on it has faded away, and the case file still knows there was one.
	for (int Hours = 0; Hours < 185 * 24; ++Hours)
	{
		CaseSim::AdvanceGameHour(World.Case, CaseRules());
	}
	EXPECT_TRUE(Reload(World, Back) && Filed(World.Case) == nullptr && Back.Case.FadedAway[static_cast<int>(EEvidence::NetWorthAnalysis)] == 1, "one analysis, faded away");
}

SIM_TEST("investigator save: a settlement takes the lifestyle evidence out for good, however often the game is closed after it")
{
	FWorld World = Start();
	int Number = 0;
	FReport Report;
	EXPECT_TRUE(PlayUntil(Story("letters nobody answers"), ESign::QuestionsAsked, World, Number, Report), "a letter");
	const auto Lifestyle = [](const FWorld& Now)
	{
		int Found = 0;
		for (int Index = 0; Index < Now.Case.ItemCount; ++Index)
		{
			const CaseSim::FItem& Item = Now.Case.Items[Index];
			Found += (Item.Kind == EEvidence::NetWorthGap || Item.Kind == EEvidence::NetWorthAnalysis) && Item.Strength > 0.f ? 1 : 0;
		}
		return Found;
	};
	EXPECT_TRUE(Lifestyle(World) > 0, "with lifestyle evidence on file");
	World.Money.Bank += SettlePrice(World.File, Rules());
	EXPECT_TRUE(Settle(World.File, Rules(), World.Case, World.Money, MoneyRules()) == EAnswer::Done, "settled");
	const FStory Quiet{ "quiet", 30, [](FHands&) {} };
	std::string Log;
	int Back = 0;
	for (int Thirds = 1; Thirds <= Quiet.Days * ThirdsPerDay; ++Thirds)
	{
		FWorld Loaded;
		EXPECT_TRUE(Reload(World, Loaded), "it loads");
		World = Loaded;
		Step(Quiet, World, Thirds, Log);
		Back += Thirds % 3 == 2 && Lifestyle(World) > 0 ? 1 : 0; // after each look by the investigator
	}
	EXPECT_TRUE(Back == 0, "it never comes back for the money that was settled, not in " + std::to_string(Back) + " hours");
	EXPECT_TRUE(Log.find("FindingFiled") == std::string::npos && Log.find("QuestionsAsked") == std::string::npos, "and no new letter comes about it");
}

SIM_TEST("investigator save: an answer or a finding is one action, and a crash in the middle never leaves half of it")
{
	const FStory& Splitter = Story("letters nobody answers");
	FWorld Asked = Start();
	int Number = 0;
	FReport Report;
	EXPECT_TRUE(PlayUntil(Splitter, ESign::QuestionsAsked, Asked, Number, Report), "a letter");
	Asked.Money.Bank += SettlePrice(Asked.File, Rules()) + Rules().Rules.AccountantFee;
	FWorld Hired = Asked;
	EXPECT_TRUE(HireAccountant(Hired.File, Rules(), Hired.Case, Hired.Money, MoneyRules()) == EAnswer::Done, "an accountant is hired");
	FWorld Settled = Asked;
	EXPECT_TRUE(Settle(Settled.File, Rules(), Settled.Case, Settled.Money, MoneyRules()) == EAnswer::Done, "or the tax is settled");
	// Or nobody answers. With only the case file saved, the next look would file it a second time.
	FWorld Due = Asked;
	FWorld Filing = Asked;
	std::string Log;
	for (int Next = Number + 1; Report.Sign != ESign::FindingFiled && Next <= Splitter.Days * ThirdsPerDay; ++Next)
	{
		Due = Filing;
		Step(Splitter, Filing, Next, Log, &Report);
	}
	EXPECT_TRUE(Filed(Filing.Case) != nullptr && Filed(Due.Case) == nullptr && Due.File.Stage == EStage::Asking, "or a finding is filed");

	const auto Changes = [](const FWorld& World)
	{
		std::vector<SaveSim::FChange> All;
		for (const auto& [Id, Section] : Save(World))
		{
			All.push_back({ Id, false, Section });
		}
		return All;
	};
	struct FAction
	{
		const char* What;
		const FWorld& Before;
		const FWorld& After;
	};
	for (const FAction& Action : { FAction{ "hiring an accountant", Asked, Hired }, FAction{ "a settlement", Asked, Settled }, FAction{ "a finding", Due, Filing } })
	{
		SimTest::FMemoryStorage Disk;
		SaveSim::FSaveStore First(Disk, "Run");
		EXPECT_TRUE(First.Load(&SaveSim::CheckVersions).bCanWrite && First.Apply(Changes(Action.Before)), std::string("saved before ") + Action.What);
		int Old = 0;
		int New = 0;
		int Half = 0;
		bool bDone = false;
		for (long long Budget = 0; !bDone; Budget += 61)
		{
			SimTest::FMemoryStorage Crash;
			Crash.Files = Disk.Files;
			SaveSim::FSaveStore Store(Crash, "Run");
			Store.Load(&SaveSim::CheckVersions);
			Crash.CrashBudget = Budget;
			bDone = Store.Apply(Changes(Action.After)); // the power goes after Budget bytes, until that is enough for all of it
			const SaveSim::FSections Loaded = SimTest::Reopen(Crash);
			const bool bOld = Loaded == Save(Action.Before);
			const bool bNew = Loaded == Save(Action.After);
			Old += bOld ? 1 : 0;
			New += bNew ? 1 : 0;
			Half += !bOld && !bNew ? 1 : 0;
		}
		EXPECT_TRUE(Half == 0 && Old > 10 && New >= 1, std::string(Action.What) + " is all there or not at all: " + std::to_string(Old) + " times not, " + std::to_string(New)
			+ " times all of it, " + std::to_string(Half) + " times half");
	}
}

SIM_TEST("investigator save: a file with broken numbers is refused, and what was loaded stays as it was")
{
	FFile Kept;
	Kept.CaseNumber = 5;
	const auto RefusedSection = [&Kept](const std::string& What, const SaveSim::FSection& Section)
	{
		FFile Out = Kept;
		std::string Problem;
		EXPECT_TRUE(!SaveSim::ReadInvestigator(Section, Out, Problem) && !Problem.empty() && SimTest::Difference(Out, Kept).empty(), What + " is refused");
	};
	const auto Refused = [&RefusedSection](const std::string& What, auto&& Break)
	{
		FFile File = SimTest::SaveSample::Investigator();
		Break(File);
		RefusedSection(What, SaveSim::WriteInvestigator(File));
	};
	constexpr std::int64_t TooMuch = std::numeric_limits<std::int64_t>::max();
	Refused("a clock from before the game", [](FFile& File) { File.Minute = -1; });
	Refused("a trail from before the game", [](FFile& File) { File.FirstDay = -1; });
	Refused("days answered for before the game", [](FFile& File) { File.UsedThroughDay = -1; });
	Refused("a trail out of order", [](FFile& File) { std::swap(File.Trail[0], File.Trail[1]); });
	Refused("one day twice on the trail", [](FFile& File) { File.Trail[1].Day = File.Trail[0].Day; });
	Refused("a day that showed less than nothing", [](FFile& File) { File.Trail[0].Shown = -1; });
	Refused("a day that showed too much to add up", [](FFile& File) { File.Trail[1].Shown = TooMuch; });
	Refused("pay of less than nothing", [](FFile& File) { File.Trail[0].Pay = -1; });
	Refused("less than no records read", [](FFile& File) { File.ShownRead.Count = -1; });
	Refused("pay read before the game", [](FFile& File) { File.PayRead.Minute = -1; });
	Refused("a case before the first", [](FFile& File) { File.CaseNumber = -1; });
	Refused("a letter due after the end of time", [](FFile& File) { File.DueMinute = TooMuch; });
	Refused("a wait past the end of time", [](FFile& File) { File.NotBeforeMinute = TooMuch; });
	Refused("a letter from before the game", [](FFile& File) { File.LetterDay = -1; });
	Refused("a letter about nothing", [](FFile& File) { File.Amount = File.Explained = 0; });
	Refused("a letter about less than nothing", [](FFile& File) { File.Amount = -1; });
	Refused("a letter about too much to add up", [](FFile& File) { File.Amount = TooMuch; });
	Refused("more explained than was asked", [](FFile& File) { File.Explained = File.Amount + 1; });
	Refused("less than nothing explained", [](FFile& File) { File.Explained = -1; });
	Refused("a settlement before the game", [](FFile& File) { File.SettledMinute = -1; });

	// The same file is fine with nothing broken, and with a trail as long as they get.
	FFile Full = SimTest::SaveSample::Investigator();
	Full.TrailCount = MaxTrailDays;
	for (int Index = 0; Index < MaxTrailDays; ++Index)
	{
		Full.Trail[Index] = { Index + 1, Index * 100, Index * 10 };
	}
	SaveSim::FSection Saved = SaveSim::WriteInvestigator(Full);
	FFile Back;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadInvestigator(Saved, Back, Problem) && SimTest::Difference(Full, Back).empty(), "a full trail loads whole: " + Problem);
	// One day more than there is room for: the list is the same field again and again, so it can be added at the end.
	SaveSim::FFieldWriter Extra;
	Extra.WriteObjectWith(4, [](SaveSim::FFieldWriter& Line) { Line.WriteInt32(1, MaxTrailDays + 1); });
	const SaveSim::FBytes More = Extra.TakeBytes();
	Saved.Payload.insert(Saved.Payload.end(), More.begin(), More.end());
	RefusedSection("a trail longer than there is room for", Saved);

	RefusedSection("a section with nothing in it", { SaveSim::InvestigatorVersion, {} });
	SaveSim::FSection Cut = SaveSim::WriteInvestigator(SimTest::SaveSample::Investigator());
	Cut.Payload.pop_back();
	RefusedSection("a section cut off in the middle of a field", Cut);
}

SIM_TEST("investigator save: a file saved by a newer game is refused, and so is the whole save it is in")
{
	SaveSim::FSection Newer = SaveSim::WriteInvestigator(SimTest::SaveSample::Investigator());
	Newer.Version = SaveSim::InvestigatorVersion + 1;
	FFile Out;
	Out.CaseNumber = 5;
	std::string Problem;
	EXPECT_TRUE(!SaveSim::ReadInvestigator(Newer, Out, Problem) && Problem.find("newer version") != std::string::npos && Out.CaseNumber == 5 && Out.TrailCount == 0,
		"it says a newer game saved it: " + Problem);
	Newer.Version = 0;
	Problem.clear();
	EXPECT_TRUE(!SaveSim::ReadInvestigator(Newer, Out, Problem) && Problem.find("damaged") != std::string::npos && Out.CaseNumber == 5, "version 0 is damage: " + Problem);

	// The money and the case beside it are fine, and still nothing loads or gets written over.
	SaveSim::FSections Sections = Save(Start());
	EXPECT_TRUE(SaveSim::CheckVersions(Sections, Problem), "today's save is fine");
	Sections[{ SaveSim::Section::Investigator, PlayerKey }].Version = SaveSim::InvestigatorVersion + 1;
	SimTest::FMemoryStorage Disk;
	Disk.Files["Run.fasave"] = SaveSim::EncodeSnapshot(Sections, 3);
	const auto Files = Disk.Files;
	SaveSim::FSaveStore Store(Disk, "Run");
	const SaveSim::FLoadReport Report = Store.Load(&SaveSim::CheckVersions);
	EXPECT_TRUE(!Report.bLoaded && !Report.bCanWrite && Store.Problem() == SaveSim::ESaveProblem::NewerVersion && Disk.Files == Files, "the whole save is left alone");
}

SIM_TEST("investigator save: a save from before there was an investigator starts a new file, and nothing old is counted")
{
	const FStory& Splitter = Story("letters nobody answers");
	// Two cases: one still on its first case number, one after an arrest.
	for (const bool bArrested : { false, true })
	{
		const std::string Who = bArrested ? "after an arrest" : "on the first case";
		// Forty days of $900 a day with nobody looking, as in a game from before the investigator.
		FWorld World = Start();
		std::string Log;
		for (int Number = 1; Number <= 40 * ThirdsPerDay; ++Number)
		{
			if (Number % 3 != 2) // the investigator's third of each hour
			{
				Step(Splitter, World, Number, Log);
			}
			if (bArrested && Number == 30 * ThirdsPerDay)
			{
				LaunderingSim::FSignals Signals;
				FHands{ World, Signals, Log }.Raid();
			}
		}
		EXPECT_TRUE(World.Case.CaseNumber == (bArrested ? 2 : 1), Who);
		SaveSim::FSections Old = Save(World);
		Old.erase({ SaveSim::Section::Investigator, PlayerKey });
		FWorld Back;
		std::string Problem;
		EXPECT_TRUE(Load(Old, Back, Problem), Who + ", the old save loads: " + Problem);
		const int Today = Back.DayNow();
		EXPECT_TRUE(Back.File.Stage == EStage::Watching && Back.File.TrailCount == 0 && Back.File.FirstDay == Today && Back.File.Minute == Back.Case.Minute, Who + ", with a new file from today");
		EXPECT_TRUE(!Back.Money.Visible.empty() && Back.Money.Visible.back().Minute < Back.File.Minute, Who + ", though the money remembers a month of deposits");

		// The first look counts none of the old money, and a first look after a reload doesn't either.
		FWorld Again;
		Advance(Back.File, Rules(), Back.Case, CaseRules(), Back.Money, MoneyRules());
		EXPECT_TRUE(Reload(Back, Again) && Again.File.TrailCount == 0 && Again.File.CaseNumber == World.Case.CaseNumber && SimTest::Difference(Back.File, Again.File).empty(), Who + ", nothing old is on the trail");

		// It goes on from there, and a letter asks only about what has shown since.
		FReport Report;
		FReport Asked;
		std::int64_t Shown = 0;
		int Number = 1;
		for (; Number <= 90 * ThirdsPerDay && Asked.Sign == ESign::None; ++Number)
		{
			Report = FReport{};
			Step(Splitter, Again, Number, Log, &Report);
			Asked = Report.Sign == ESign::QuestionsAsked ? Report : Asked;
		}
		EXPECT_TRUE(Asked.Sign == ESign::QuestionsAsked, Who + ", a letter still comes");
		const int From = std::max(Again.File.FirstDay, Again.File.UsedThroughDay + 1);
		for (int Counted = From; Counted <= Again.File.LetterDay; ++Counted)
		{
			Shown += Dollars(900); // one deposit a day, at 10:00
		}
		const FCents Explained = MoneyRules().Rules.BaseCoverPerMonth * (Again.File.LetterDay - From + 1) / 30;
		EXPECT_TRUE(From >= Today && Asked.Amount == Shown - Explained, Who + ", about what showed since the save: " + std::to_string(Asked.Amount) + " cents, not "
			+ std::to_string(Shown - Explained));
	}

	// The investigator's section alone being there or not is no other section's business.
	SaveSim::FSections Sections = Save(Start());
	Sections.erase({ SaveSim::Section::Investigator, PlayerKey });
	std::string Problem;
	EXPECT_TRUE(SaveSim::CheckVersions(Sections, Problem) && SaveSim::HoldsRun(Sections), "a save without one is a whole save");
}

SIM_TEST("investigator save: a balance patch to the answer time, with a letter out, changes nothing about what a settlement pays for")
{
	FWorld World = Start();
	int Number = 0;
	FReport Report;
	EXPECT_TRUE(PlayUntil(Story("letters nobody answers"), ESign::QuestionsAsked, World, Number, Report), "a letter");
	std::string Log;
	for (int Next = Number + 1; Next <= Number + 1 + 14 * 3; ++Next) // to the next morning's deposit, so something new has shown
	{
		Step(Story("letters nobody answers"), World, Next, Log);
	}
	const auto SettledCase = [&World](int AnswerDays)
	{
		FWorld Loaded;
		EXPECT_TRUE(Reload(World, Loaded), "it loads");
		FData Patched = Rules(); // as the tables say once the patch is in
		Patched.Rules.AnswerDays = AnswerDays;
		Loaded.Money.Bank += SettlePrice(Loaded.File, Patched);
		EXPECT_TRUE(Settle(Loaded.File, Patched, Loaded.Case, Loaded.Money, MoneyRules()) == EAnswer::Done, "settled");
		return Loaded.Case;
	};
	const CaseSim::FCase Same = SettledCase(Rules().Rules.AnswerDays);
	for (const int AnswerDays : { 7, 21, 28 })
	{
		const CaseSim::FCase Patched = SettledCase(AnswerDays);
		const std::string Different = SimTest::Difference(Same, Patched);
		EXPECT_TRUE(Different.empty(), std::to_string(AnswerDays) + " days to answer after the patch: case strength " + SimTest::Num(CaseSim::Strength(Patched, CaseRules())) + ", not "
			+ SimTest::Num(CaseSim::Strength(Same, CaseRules())) + ": " + Different);
	}
}
