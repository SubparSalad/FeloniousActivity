// Automated tests for the first rival crew: turf, customers who choose, the notice and the
// warning, the three small moves and the deal. They read the real data tables in
// Data/Rivals, so they also check that the tuned numbers play the way docs/design/rivals.md wants:
// nothing happens without a sign, there is always a peaceful way out, staying small is quiet,
// and the richest way to play is never the quietest.
// Run them with: bash Tools/test-sim.sh

#include "BiggerBagWorld.h"
#include "EconomyData.h"
#include "HeatData.h"
#include "RivalData.h"
#include "SaveCoverageLists.h"
#include "SaveCoverage.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Heat/HeatModel.h"
#include "Rivals/RivalModel.h"
#include "Rivals/RivalStreet.h"
#include "Saving/RivalSaveSections.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace RivalSim;

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FRivalDataLoad& RivalLoad()
	{
		static const SimTest::FRivalDataLoad Loaded = SimTest::LoadRivalData(Root() + "/Data", "Stage3");
		return Loaded;
	}

	const FData& Stage3()
	{
		return RivalLoad().Data;
	}

	int Block(const char* Name)
	{
		const int Row = RivalLoad().BlockRow(Name);
		EXPECT_TRUE(Row >= 0, std::string("the crew sells on ") + Name);
		return std::max(0, Row);
	}

	// Midnight at the start of a day, or an hour of it.
	FMinute At(int Day, int Hour = 0, int Minute = 0)
	{
		return static_cast<FMinute>(Day - 1) * MinutesPerDay + static_cast<FMinute>(Hour) * MinutesPerHour + Minute;
	}
	constexpr int Noon = 12; // after the crew's decision, which is at 10:00

	// The tests' own dice, so a test's choices never touch the model's.
	struct FDice
	{
		std::uint64_t State;

		std::uint64_t Next()
		{
			std::uint64_t Value = (State += 0x9E3779B97F4A7C15ull);
			Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
			Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
			return Value ^ (Value >> 31);
		}
		double Share() { return static_cast<double>(Next() >> 11) / 9007199254740992.0; }
		int Below(int Count) { return static_cast<int>(Share() * Count); }
	};

	// Seeds for tests that count over many games: neighbors would roll alike.
	std::uint64_t SeedFor(int Index)
	{
		return FDice{ static_cast<std::uint64_t>(Index) }.Next();
	}

	FRivals Fresh(const FData& Data = Stage3(), std::uint64_t Seed = 7)
	{
		return NewRivals(Data, Seed, At(1, 7));
	}

	FCents DemandPerDay(const FData& Data, int Row)
	{
		return Data.Blocks[Row].DemandPerWeek / DaysPerWeek;
	}

	// Sells this share of what every block spends in a day.
	void SellShare(FRivals& Rivals, const FData& Data, double Share)
	{
		for (int Row = 0; Row < Data.BlockCount; ++Row)
		{
			const FCents Money = static_cast<FCents>(std::llround(static_cast<double>(DemandPerDay(Data, Row)) * Share));
			RecordSale(Rivals, Data, Row, Money, Money);
		}
	}

	// Days of selling that share, up to noon each day.
	FEvents SellForDays(FRivals& Rivals, const FData& Data, int Days, double Share, const FAround& Around = FAround())
	{
		FEvents Events;
		for (int Day = 0; Day < Days; ++Day)
		{
			SellShare(Rivals, Data, Share);
			AdvanceTo(Rivals, Data, Around, Rivals.Minute + MinutesPerDay, Events);
		}
		return Events;
	}

	int CountOf(const FEvents& Events, EEvent Type)
	{
		return static_cast<int>(std::count_if(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; }));
	}

	const FEvent* First(const FEvents& Events, EEvent Type)
	{
		const auto Found = std::find_if(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; });
		return Found != Events.end() ? &*Found : nullptr;
	}

	// A crew on the warning step, the day before it decides, with a grudge that lasts.
	FRivals Warned(const FData& Data = Stage3(), std::uint64_t Seed = 7)
	{
		FRivals Rivals = Fresh(Data, Seed);
		Rivals.bKnowYou = true;
		Rivals.Step = EStep::Warning;
		Rivals.Grudge = 60.f;
		return Rivals;
	}

	// The real numbers, with a crew that always acts when it can, and always this way.
	FData Always(EMove Move)
	{
		FData Data = Stage3();
		Data.Crew.Boldness = 1.f;
		Data.Crew.KeepsWord = 1.f;
		for (int Index = 0; Index < MoveCount; ++Index)
		{
			Data.Moves[Index].bCrewCan = Index == static_cast<int>(Move);
		}
		return Data;
	}

	// Even the boldest crew only acts every other day. This one makes up its mind on the first
	// morning, whichever dice it takes, so a test never hangs on the luck of one seed.
	FRivals WarnedAndReady(const FData& Data)
	{
		for (std::uint64_t Seed = 1; Seed < 100; ++Seed)
		{
			FRivals Try = Warned(Data, Seed);
			FEvents Ignored;
			AdvanceTo(Try, Data, FAround(), At(1, Noon), Ignored);
			if (Try.Pending.Move != EMove::Count)
			{
				return Warned(Data, Seed);
			}
		}
		return Warned(Data);
	}

	FVisit VisitBy(int Customer, EVisit How, float Trust, int Where = 0)
	{
		FVisit Visit;
		Visit.How = How;
		Visit.Block = Where;
		Visit.Customer = Customer;
		Visit.Trust = Trust;
		return Visit;
	}

	std::vector<std::string> Words(const FRivals& Rivals)
	{
		return SimTest::InWords(Rivals);
	}
	std::string Words(const FEvents& Events)
	{
		std::string Out;
		for (const FEvent& Event : Events)
		{
			SimTest::Put(Out, EventNames[static_cast<int>(Event.Type)], Event.Minute, static_cast<int>(Event.Step), static_cast<int>(Event.Level), static_cast<int>(Event.Move),
				Event.Block, Event.Customer, Event.At, Event.Days, Event.bByThem);
		}
		return Out;
	}
}

// ---------------------------------------------------------------------------
// The tables and the switch
// ---------------------------------------------------------------------------

SIM_TEST("the rival tables load into the model without problems, and stage 3 has one crew on eight blocks")
{
	for (const std::string& Problem : RivalLoad().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	const FData& Data = Stage3();
	EXPECT_TRUE(Data.Rules.bEnabled && RivalLoad().CrewName == "Pressers" && Data.BlockCount == 8, "the Pressers, on the first neighborhood's eight blocks");
	EXPECT_TRUE(Data.Blocks[Block("Calder_Market")].bHome && Data.Blocks[Block("Kilnside_Halcyon")].bWalkable && !Data.Blocks[Block("Calder_Towers")].bWalkable,
		"their home is the dry cleaner's block, and some blocks can't be walked to yet");
	EXPECT_TRUE(Data.Crew.Signature == EMove::LandlordWord && Data.Crew.MaxStep == EStep::Warning, "their signature is a word with the landlord, and stage 3 ends at the warning");
}

SIM_TEST("there is no rival crew in either one-room demo preset: their RivalRules is None, so it loads switched off")
{
	for (const char* Preset : { "VersionOne", "FullDemo" })
	{
		const SimTest::FRivalDataLoad Demo = SimTest::LoadRivalDataForPreset(Root() + "/Data", Preset);
		EXPECT_TRUE(Demo.RulesRow == "None", std::string(Preset) + "'s RivalRules is None, not " + Demo.RulesRow);
		EXPECT_TRUE(!Demo.Data.Rules.bEnabled && Demo.Problems.empty(), std::string(Preset) + " loads with the crew switched off");
	}
	const SimTest::FRivalDataLoad Full = SimTest::LoadRivalDataForPreset(Root() + "/Data", "FullGame");
	EXPECT_TRUE(Full.Data.Rules.bEnabled && Full.Problems.empty(), "the full game has it");
	std::ifstream File(Root() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h");
	std::stringstream Text;
	Text << File.rdbuf();
	EXPECT_TRUE(Text.str().find("FName RivalRules;") != std::string::npos, "the Unreal game rules row has the RivalRules switch");
}

SIM_TEST("switched off, no call changes anything, and every one says so")
{
	const FData Off;
	FRivals Rivals = NewRivals(Off, 9, At(3));
	EXPECT_TRUE(Words(Rivals).empty(), "a new game without a rival is an empty one");
	Rivals = Warned(); // even a crew from another preset stays exactly as it was
	Rivals.Pending = { EMove::SpreadWord, -1, -1, At(2) };
	const std::vector<std::string> Before = Words(Rivals);
	FEvents Events;
	FCents Cost = 5;
	EXPECT_TRUE(RecordSale(Rivals, Off, 0, 4000, 4000) == EResult::Off && RecordVisit(Rivals, Off, VisitBy(1, EVisit::Late, 10.f), Events) == EResult::Off
		&& TakeNewCustomers(Rivals, Off, true) == EResult::Off && SignDeal(Rivals, Off, 1, 1, Cost, Events) == EResult::Off && Cost == 0
		&& BreakDeal(Rivals, Off, Events) == EResult::Off && RenewDeal(Rivals, Off, false) == EResult::Off && AskForSitDown(Rivals, Off) == EResult::Off
		&& MakeMove(Rivals, Off, EMove::SpreadWord, 0, Cost, Events) == EResult::Off, "every call says there is no rival");
	AdvanceTo(Rivals, Off, FAround(), At(400), Events);
	AfterLoading(Rivals, Off);
	EXPECT_TRUE(!NewcomerPicksYou(Rivals, Off, 0) && CustomersOn(Rivals, Off, 0) <= 0.f && BlockPage(Rivals, Off, 0).Whose == EHolder::Nobody, "nobody new comes, and the notebook has no page");
	EXPECT_TRUE(Events.empty() && Words(Rivals) == Before, "and 400 days later everything is as it was");
}

SIM_TEST("every mistake in the rival numbers that the model can't play is reported")
{
	const auto Found = [](const FData& Data)
	{
		std::string All;
		ValidateData(Data, [&All](const char* Where, const char* Problem) { All += std::string(Where) + ": " + Problem + "; "; });
		return All;
	};
	EXPECT_TRUE(Found(Stage3()).empty(), "the real numbers have none: " + Found(Stage3()));
	EXPECT_TRUE(Found(FData()).empty(), "and nothing is checked while it's switched off");
	const std::pair<const char*, std::function<void(FData&)>> Mistakes[] = {
		{ "SalesWindowDays", [](FData& Data) { Data.Rules.SalesWindowDays = 0; } },
		{ "ShopAroundPercentPerDay", [](FData& Data) { Data.Rules.ShopAroundPerDay = std::numeric_limits<float>::quiet_NaN(); } },
		{ "PricePower", [](FData& Data) { Data.Rules.PricePower = -1.f; } },
		{ "ReachDays", [](FData& Data) { Data.Rules.ReachDays = 0; } },
		{ "StartingReliability", [](FData& Data) { Data.Rules.StartingReliability = 1.5f; } },
		{ "RememberedVisits", [](FData& Data) { Data.Rules.RememberedVisits = 0; } },
		{ "LoyalTrust", [](FData& Data) { Data.Rules.LoyalTrust = 101.f; } },
		{ "nobody leaves without a warning", [](FData& Data) { Data.Rules.StrikesToLeave = 1; } },
		{ "AwayDays", [](FData& Data) { Data.Rules.AwayDays = 0; } },
		{ "RespectSharePercent", [](FData& Data) { Data.Rules.RespectShare = 2.f; } },
		{ "tolerated shares", [](FData& Data) { Data.Rules.ToleratedPercent = -1.f; } },
		{ "grudge and respect", [](FData& Data) { Data.Rules.GrudgePerPointPerDay = 0.f; } },
		{ "DecisionHour", [](FData& Data) { Data.Rules.DecisionHour = 24; } },
		{ "HostileMovesPerWeek", [](FData& Data) { Data.Rules.HostileMovesPerWeek = 8; } },
		{ "no sign, no move", [](FData& Data) { Data.Rules.WarningSignDays = 0; } },
		{ "SecondChanceDays", [](FData& Data) { Data.Rules.SecondChanceDays = Data.Rules.AwayDays - 1; } },
		{ "QuietMinutesAfterLoading", [](FData& Data) { Data.Rules.QuietMinutes = -1; } },
		{ "SignatureTimes", [](FData& Data) { Data.Rules.SignatureTimes = 0.5f; } },
		{ "FoldAfterBrokeDays", [](FData& Data) { Data.Rules.FoldAfterBrokeDays = 0; } },
		{ "exactly one crew", [](FData& Data) { Data.Crew.bActive = false; } },
		{ "PriceFactor", [](FData& Data) { Data.Crew.PriceFactor = 0.f; } },
		{ "must be shares", [](FData& Data) { Data.Crew.KeepsWord = 1.2f; } },
		{ "money must not be negative", [](FData& Data) { Data.Crew.StartingCash = -1; } },
		{ "GrudgeScale", [](FData& Data) { Data.Crew.GrudgeScale = -1.f; } },
		{ "SignatureMove", [](FData& Data) { Data.Crew.Signature = EMove::Count; } },
		{ "1 to 32 blocks", [](FData& Data) { Data.BlockCount = 0; } },
		{ "customers who spend something", [](FData& Data) { Data.Blocks[2].DemandPerWeek = 0; } },
		{ "StartSharePercent", [](FData& Data) { Data.Blocks[2].StartShare = 1.1f; } },
		{ "exactly one home block", [](FData& Data) { Data.Blocks[Block("Calder_Market")].bHome = false; } },
		{ "DT_RivalSteps", [](FData& Data) { Data.Steps[1].bActive = false; } },
		{ "more grudge than the one before", [](FData& Data) { Data.Steps[2].MinGrudge = Data.Steps[1].MinGrudge; } },
		{ "nothing hostile before the warning", [](FData& Data) { Data.Steps[1].bHostile = true; } },
		{ "at least a week", [](FData& Data) { Data.Moves[1].CooldownDays = 3; } },
		{ "hostile step", [](FData& Data) { Data.Moves[1].MinStep = EStep::Notice; } },
		{ "a story has to cost", [](FData& Data) { Data.Moves[0].ReliabilityChange = 0.f; } },
		{ "SharePointsTaken", [](FData& Data) { Data.Moves[1].ShareTaken = 0.f; } },
		{ "peaceful way out", [](FData& Data) { Data.Deal.bActive = false; } },
		{ "nothing to sign for", [](FData& Data) { Data.Deal.CapPercent = 20.f; } },
		{ "time to pull back", [](FData& Data) { Data.Deal.OverDays = 1; } },
		{ "UpfrontUSD", [](FData& Data) { Data.Deal.Upfront = -1; } },
		{ "need EveryDays", [](FData& Data) { Data.Standing[0].EveryDays = 0; } },
		{ "DT_TurfLevels", [](FData& Data) { Data.Levels[2].bActive = false; } },
		{ "levels start at 0", [](FData& Data) { Data.Levels[1].MinPercent = 0.f; } },
	};
	for (const auto& [What, Break] : Mistakes)
	{
		FData Data = Stage3();
		Break(Data);
		const std::string All = Found(Data);
		EXPECT_TRUE(All.find(What) != std::string::npos, std::string("a mistake is reported with \"") + What + "\", and not only: " + All);
	}
}

// ---------------------------------------------------------------------------
// The clock
// ---------------------------------------------------------------------------

SIM_TEST("a hundred days beside a rival crew play in well under a second")
{
	const auto Start = std::chrono::steady_clock::now();
	const FRivals Before = Fresh();
	FRivals Rivals = Before;
	TakeNewCustomers(Rivals, Stage3(), true);
	SellForDays(Rivals, Stage3(), 100, 0.35);
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	EXPECT_SECONDS(Seconds, 0.2, "seconds for a hundred days");
	EXPECT_TRUE(Rivals.DecidedDay >= 100 && Rivals.Step == EStep::Warning, "and they were played");
}

SIM_TEST("one call for three weeks ends the same as a call every minute, moves and all")
{
	const FData& Data = Stage3();
	FAround Around;
	Around.Regulars = { { 0, 0, 40.f, 0.1f }, { 1, 0, 80.f, 0.25f } };
	int Moves = 0;
	for (int Game = 0; Game < 6; ++Game)
	{
		FRivals AtOnce = Warned(Data, SeedFor(Game));
		TakeNewCustomers(AtOnce, Data, true);
		FRivals Often = AtOnce;
		FEvents One;
		FEvents Many;
		const FMinute End = At(22, 13, 7);
		AdvanceTo(AtOnce, Data, Around, End, One);
		while (Often.Minute < End)
		{
			AdvanceTo(Often, Data, Around, Often.Minute + 1, Many);
		}
		Moves += CountOf(One, EEvent::MoveMade);
		EXPECT_TRUE(Words(One) == Words(Many) && Words(AtOnce) == Words(Often), "game " + std::to_string(Game) + " is the same either way");
	}
	EXPECT_TRUE(Moves > 5, "and there were moves in them: " + std::to_string(Moves));
}

SIM_TEST("the crew decides at ten in the morning, and turning the clock back changes nothing")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	SellShare(Rivals, Data, 0.3);
	FEvents Events;
	AdvanceTo(Rivals, Data, FAround(), At(1, Data.Rules.DecisionHour) - 1, Events);
	EXPECT_TRUE(Rivals.DecidedDay == 0 && Rivals.Blocks[0].SoldToday > 0, "a minute before ten the day is still open");
	AdvanceTo(Rivals, Data, FAround(), At(1, Data.Rules.DecisionHour), Events);
	EXPECT_TRUE(Rivals.DecidedDay == 1 && Rivals.Blocks[0].SoldToday == 0 && Rivals.Blocks[0].Sold.size() == 1, "at ten it closes");
	const std::vector<std::string> Then = Words(Rivals);
	AdvanceTo(Rivals, Data, FAround(), At(1, 2), Events);
	EXPECT_TRUE(Words(Rivals) == Then, "an earlier time does nothing");
	EXPECT_TRUE(NewRivals(Data, 1, At(5, 15)).DecidedDay == 5 && NewRivals(Data, 1, At(5, 9)).DecidedDay == 4, "a run that starts in the afternoon waits for tomorrow's ten o'clock");
}

// ---------------------------------------------------------------------------
// Customers who choose
// ---------------------------------------------------------------------------

SIM_TEST("turf is what you sold in the last 14 days: a block you stop working is worth half after a week and nothing after two")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	const int Here = Block("Kilnside_Brickyard");
	SellForDays(Rivals, Data, 20, 0.25);
	EXPECT_NEAR(SalesShare(Rivals, Data, Here), 0.25f, 0.002f, "two weeks of selling a quarter of what they spend");
	EXPECT_NEAR(SalesShareOfAll(Rivals, Data), 0.25f, 0.002f, "and the same over all the blocks");
	EXPECT_TRUE(FindBlock(Rivals, Here)->Level == ELevel::Working && FindBlock(Rivals, Here)->Sold.size() == 14, "you're working the block");
	SellForDays(Rivals, Data, 7, 0.0);
	EXPECT_NEAR(SalesShare(Rivals, Data, Here), 0.125f, 0.002f, "a week later");
	const FEvents Gone = SellForDays(Rivals, Data, 7, 0.0);
	EXPECT_TRUE(SalesShare(Rivals, Data, Here) <= 0.f && FindBlock(Rivals, Here)->Level == ELevel::Nobody && CountOf(Gone, EEvent::LevelChanged) >= Data.BlockCount,
		"two weeks later nobody knows your number, and the notebook says so");

	Rivals = Fresh();
	SellForDays(Rivals, Data, 14, 0.2);
	Rivals.Respect = 50.f;
	EXPECT_NEAR(Turf(Rivals, Data, Here), SalesShare(Rivals, Data, Here) * 1.05f, 0.0005f, "half the respect there is adds half of 10% to it");
	EXPECT_TRUE(SalesShare(Rivals, Data, 99) <= 0.f && Turf(Rivals, Data, -1) <= 0.f && RecordSale(Rivals, Data, 99, 100, 100) == EResult::NoSuchBlock, "and a block that isn't theirs has none");
}

SIM_TEST("customers go where the price is lower and the bag is there, and only if you let them in")
{
	// Eight weeks of the same seller, with one thing different.
	const auto SharesAfter = [](double PriceTimes, EVisit How, bool bTakingNew, int EveryNthVisit)
	{
		const FData& Data = Stage3();
		FRivals Rivals = Fresh();
		TakeNewCustomers(Rivals, Data, bTakingNew);
		FEvents Events;
		for (int Day = 0; Day < 56; ++Day)
		{
			for (int Row = 0; Row < Data.BlockCount; ++Row)
			{
				RecordSale(Rivals, Data, Row, static_cast<FCents>(5000.0 * PriceTimes), 5000);
			}
			for (int Visit = 0; Visit < 12; ++Visit)
			{
				RecordVisit(Rivals, Data, VisitBy(-1, Visit % EveryNthVisit == 0 ? How : EVisit::Good, 0.f), Events);
			}
			AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + MinutesPerDay, Events);
		}
		return static_cast<double>(CustomersOn(Rivals, Data, 0)) / static_cast<double>(Data.Blocks[0].Buyers);
	};
	const double Usual = SharesAfter(1.0, EVisit::Good, true, 1);
	const double Cheap = SharesAfter(0.8, EVisit::Good, true, 1);
	const double Dear = SharesAfter(1.3, EVisit::Good, true, 1);
	const double Late = SharesAfter(1.0, EVisit::Late, true, 3);
	const double OutOfStock = SharesAfter(1.0, EVisit::TurnedDown, true, 3);
	EXPECT_TRUE(Usual > 0.3 && Usual < 0.6, "somebody reliable at the usual price wins a good part of a block: " + SimTest::Num(Usual));
	EXPECT_TRUE(Cheap > Usual + 0.05 && Dear < Usual - 0.05, "a lower price wins more and a higher one less: " + SimTest::Num(Cheap) + ", " + SimTest::Num(Dear));
	EXPECT_TRUE(Late < Usual - 0.05, "being late every third time costs customers: " + SimTest::Num(Late));
	EXPECT_NEAR(OutOfStock, Late, 0.0001, "and so does having nothing to sell");
	EXPECT_TRUE(SharesAfter(1.0, EVisit::Good, false, 1) <= 0.0, "with nobody new let in, nobody comes");

	// Letting nobody new in keeps who you have, and people who look around can still go.
	FRivals Rivals = Fresh();
	for (FBlock& Each : Rivals.Blocks)
	{
		Each.Yours = 0.9f;
	}
	SellForDays(Rivals, Stage3(), 10, 0.1);
	EXPECT_TRUE(Rivals.Blocks[0].Yours < 0.9f && Rivals.Blocks[0].Yours > 0.5f, "they go a few at a time: " + SimTest::Num(Rivals.Blocks[0].Yours));
}

SIM_TEST("what you charge is weighed by money, so a few tiny cheap bags win nobody over")
{
	const FData& Data = Stage3();
	const auto PriceWith = [&Data](int CheapBags, FCents Bag)
	{
		FRivals Rivals = Fresh();
		FEvents Events;
		for (int Day = 0; Day < 60; ++Day)
		{
			RecordSale(Rivals, Data, 0, 50000, 50000);
			for (int Each = 0; Each < CheapBags; ++Each)
			{
				RecordSale(Rivals, Data, 0, Bag / 4, Bag);
			}
			AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + MinutesPerDay, Events);
		}
		return Rivals.Price;
	};
	EXPECT_NEAR(PriceWith(0, 1000), 1.f, 0.0001f, "the usual price");
	EXPECT_TRUE(PriceWith(5, 1000) > 0.9f, "five $10 bags at a quarter of it beside $500 of sales: " + SimTest::Num(PriceWith(5, 1000)));
	EXPECT_TRUE(PriceWith(1, 50000) < 0.7f, "half of what you sell at a quarter of it does count: " + SimTest::Num(PriceWith(1, 50000)));

	// Old prices are forgotten about as fast as old sales.
	FRivals Rivals = Fresh();
	for (const double Times : { 0.5, 1.0 })
	{
		FEvents Events;
		for (int Day = 0; Day < 42; ++Day)
		{
			RecordSale(Rivals, Data, 0, static_cast<FCents>(20000.0 * Times), 20000);
			AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + MinutesPerDay, Events);
		}
		EXPECT_NEAR(Rivals.Price, static_cast<float>(Times), 0.05f, "six weeks at a new price and that's your price");
	}
}

SIM_TEST("before your first sale nobody has heard of you, and word gets round in four weeks")
{
	const FData& Data = Stage3();
	FRivals Nobody = Fresh();
	TakeNewCustomers(Nobody, Data, true);
	SellForDays(Nobody, Data, 30, 0.0);
	EXPECT_TRUE(CustomersOn(Nobody, Data, 0) <= 0.f && !Nobody.bKnowYou && Nobody.Blocks[0].Theirs > 0.09f, "a month without a sale changes nothing on the street");
	FRivals Rivals = Fresh();
	TakeNewCustomers(Rivals, Data, true);
	const auto Gained = [&Rivals, &Data]()
	{
		const float Before = Rivals.Blocks[0].Yours;
		Rivals.Blocks[0].Yours = 0.f;
		Rivals.Blocks[0].Theirs = 0.1f;
		SellForDays(Rivals, Data, 1, 0.02);
		const float Won = Rivals.Blocks[0].Yours;
		Rivals.Blocks[0].Yours = Before;
		return Won;
	};
	const float Early = Gained();
	SellForDays(Rivals, Data, 30, 0.02);
	const float Later = Gained();
	EXPECT_TRUE(Early > 0.f && Later > Early * 1.4f, "the same day wins more once everyone has heard of you: " + SimTest::Num(Early) + ", " + SimTest::Num(Later));
	EXPECT_TRUE(Rivals.DaysSelling == Data.Rules.ReachDays, "and it stops counting there");
}

SIM_TEST("shares stay shares, whatever anyone does for a year")
{
	const FData& Data = Stage3();
	for (int Game = 0; Game < 20; ++Game)
	{
		FDice Dice{ SeedFor(Game) };
		FRivals Rivals = Fresh(Data, Dice.Next());
		FEvents Events;
		std::string Wrong;
		for (int Day = 0; Day < 365 && Wrong.empty(); ++Day)
		{
			FAround Around;
			Around.PlayersOnline = 1 + Dice.Below(6);
			for (int Thing = 0; Thing < 6; ++Thing)
			{
				const int Row = Dice.Below(Data.BlockCount);
				FCents Cost = 0;
				switch (Dice.Below(7))
				{
				case 0: RecordSale(Rivals, Data, Row, Dice.Below(2) ? 100000000000 : Dice.Below(9000), Dice.Below(9000)); break;
				case 1: RecordVisit(Rivals, Data, VisitBy(Dice.Below(5) - 1, static_cast<EVisit>(Dice.Below(5)), static_cast<float>(Dice.Below(101)), Row), Events); break;
				case 2: TakeNewCustomers(Rivals, Data, Dice.Below(3) > 0); break;
				case 3: SignDeal(Rivals, Data, Around.PlayersOnline, 2, Cost, Events); break;
				case 4: MakeMove(Rivals, Data, static_cast<EMove>(Dice.Below(4)), Row, Cost, Events); break;
				case 5: SellShare(Rivals, Data, Dice.Share()); break;
				default: AskForSitDown(Rivals, Data); break;
				}
			}
			AdvanceTo(Rivals, Data, Around, Rivals.Minute + Dice.Below(2 * MinutesPerDay), Events);
			for (const FBlock& Each : Rivals.Blocks)
			{
				const float Turned = Turf(Rivals, Data, Each.Row);
				if (!(Each.Yours >= 0.f && Each.Theirs >= 0.f && Each.Yours + Each.Theirs <= 1.0001f && Turned >= 0.f && Turned <= 1.f))
				{
					Wrong = "block " + std::to_string(Each.Row) + ": " + SimTest::Num(Each.Yours) + " and " + SimTest::Num(Each.Theirs);
				}
			}
			for (const float Hundred : { Rivals.Grudge, Rivals.Respect, Rivals.Tolerated, 100.f * Rivals.Reliability })
			{
				Wrong += Hundred >= 0.f && Hundred <= 100.f ? "" : "a number is " + SimTest::Num(Hundred);
			}
			Wrong += Rivals.Cash >= 0 ? "" : "the crew owes money";
		}
		EXPECT_TRUE(Wrong.empty(), "game " + std::to_string(Game) + ", " + Wrong);
	}
}

SIM_TEST("somebody new on a block texts you more often the better you're known there")
{
	const FData& Data = Stage3();
	const auto Share = [&Data](ELevel Level, bool bDeal)
	{
		FRivals Rivals = Fresh();
		TakeNewCustomers(Rivals, Data, true);
		SellForDays(Rivals, Data, 3, 0.02);
		Rivals.Blocks[0].Level = Level;
		if (bDeal)
		{
			Rivals.Deal.bOn = true;
			for (FBlock& Each : Rivals.Blocks)
			{
				Each.Yours = 0.3f;
			}
		}
		int Yes = 0;
		for (int Newcomer = 0; Newcomer < 20000; ++Newcomer)
		{
			Yes += NewcomerPicksYou(Rivals, Data, 0) ? 1 : 0;
		}
		return Yes / 20000.0;
	};
	const double Nobody = Share(ELevel::Nobody, false);
	const double Working = Share(ELevel::Working, false);
	EXPECT_NEAR(Working, 0.2 + 0.8 * Nobody, 0.015, "one in five comes to you first where you're working the block, and the rest look around");
	EXPECT_TRUE(Nobody > 0.1 && Nobody < 0.5, "and somebody nobody knows still gets some: " + SimTest::Num(Nobody));
	EXPECT_TRUE(Share(ELevel::Working, true) <= 0.0, "past the line you agreed to, they go to the crew's side");
}

// ---------------------------------------------------------------------------
// The regulars you know by name
// ---------------------------------------------------------------------------

SIM_TEST("being late twice in two weeks loses you a customer you can name, after a warning")
{
	const FData& Data = Stage3();
	constexpr int Kai = 1;
	FRivals Rivals = Fresh();
	FEvents Events;
	RecordVisit(Rivals, Data, VisitBy(Kai, EVisit::Late, 55.f), Events);
	EXPECT_TRUE(Events.size() == 1 && Events[0].Type == EEvent::RegularWarned && Events[0].Customer == Kai, "the first time they say so");
	RecordVisit(Rivals, Data, VisitBy(Kai, EVisit::Light, 50.f), Events);
	EXPECT_TRUE(Events.size() == 1 && FindTie(Rivals, Kai)->Strikes == 1, "a light bag on the same visit is still one bad day");
	AdvanceTo(Rivals, Data, FAround(), At(8, Noon), Events);
	Events.clear();
	RecordVisit(Rivals, Data, VisitBy(Kai, EVisit::Late, 45.f), Events);
	EXPECT_TRUE(Events.size() == 1 && Events[0].Type == EEvent::RegularLeft && Events[0].Customer == Kai && !Events[0].bByThem && FindTie(Rivals, Kai)->bAway,
		"the second time they're gone");

	// They look again after two weeks, if you've been the more reliable one since.
	FRivals Better = Rivals;
	Better.Reliability = 0.97f;
	Events.clear();
	AdvanceTo(Better, Data, FAround(), At(22, 9), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularBack) == 0, "not before two weeks are up");
	AdvanceTo(Better, Data, FAround(), At(23, 9), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularBack) == 1 && !FindTie(Better, Kai)->bAway, "and then they text you again");
	FRivals Worse = Rivals;
	Worse.Reliability = 0.6f;
	Events.clear();
	AdvanceTo(Worse, Data, FAround(), At(36, 9), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularBack) == 0, "they stay away longer from someone who was late with everybody");
	AdvanceTo(Worse, Data, FAround(), At(37, 9), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularBack) == 1, "and after four weeks they try you once more, or you could never show that you've changed");
	Events.clear();
	RecordVisit(Worse, Data, VisitBy(Kai, EVisit::Late, 45.f), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularWarned) == 1 && CountOf(Events, EEvent::RegularLeft) == 0, "with a warning first, as ever");
}

SIM_TEST("a regular leaves for two bad days close together, and never for a no, an old story or while they trust you")
{
	const FData& Data = Stage3();
	const auto LeavesAfter = [&Data](EVisit How, float Trust, int DaysBetween)
	{
		FRivals Rivals = Fresh();
		FEvents Events;
		for (int Time = 0; Time < 2; ++Time)
		{
			RecordVisit(Rivals, Data, VisitBy(2, How, Trust), Events);
			AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + static_cast<FMinute>(DaysBetween) * MinutesPerDay, Events);
		}
		return CountOf(Events, EEvent::RegularLeft) == 1;
	};
	for (const EVisit Bad : { EVisit::Late, EVisit::Light, EVisit::Missed })
	{
		EXPECT_TRUE(LeavesAfter(Bad, 60.f, 5), std::string("twice ") + VisitNames[static_cast<int>(Bad)] + " in a week, and they go");
		EXPECT_TRUE(!LeavesAfter(Bad, 60.f, 15), "15 days apart it's forgotten");
		EXPECT_TRUE(!LeavesAfter(Bad, 71.f, 5), "over 70 trust they shrug it off");
	}
	EXPECT_TRUE(LeavesAfter(EVisit::Late, 70.f, 5), "at 70 they don't yet");
	EXPECT_TRUE(!LeavesAfter(EVisit::TurnedDown, 30.f, 5), "nobody leaves because you had nothing to sell");
	EXPECT_TRUE(!LeavesAfter(EVisit::Good, 5.f, 5), "or because you turned up");

	// Nobody leaves without a warning, however many bad days they let go while they trusted you.
	FRivals Rivals = Fresh();
	FEvents Events;
	for (int Time = 0; Time < 3; ++Time)
	{
		RecordVisit(Rivals, Data, VisitBy(2, EVisit::Late, 85.f), Events);
		AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + 2 * MinutesPerDay, Events);
	}
	EXPECT_TRUE(CountOf(Events, EEvent::RegularLeft) == 0 && CountOf(Events, EEvent::RegularWarned) == 0, "three late bags are nothing to someone on your side");
	RecordVisit(Rivals, Data, VisitBy(2, EVisit::Late, 69.f), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularLeft) == 0 && CountOf(Events, EEvent::RegularWarned) == 1, "once they stop trusting you they say so");
	AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + 2 * MinutesPerDay, Events);
	RecordVisit(Rivals, Data, VisitBy(2, EVisit::Late, 60.f), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::RegularLeft) == 1, "and the next time they go");

	// A warning is forgotten with the bad day it was about.
	Rivals = Fresh();
	Events.clear();
	for (const int Days : { 15, 15, 0 })
	{
		RecordVisit(Rivals, Data, VisitBy(2, EVisit::Late, 60.f), Events);
		AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + static_cast<FMinute>(Days) * MinutesPerDay, Events);
	}
	EXPECT_TRUE(CountOf(Events, EEvent::RegularLeft) == 0 && CountOf(Events, EEvent::RegularWarned) == 3, "late once in a while is a word each time, and no more");
}

SIM_TEST("somebody the crew doesn't sell to, or whose name you don't know, never leaves by name")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	FEvents Events;
	for (int Time = 0; Time < 6; ++Time)
	{
		RecordVisit(Rivals, Data, VisitBy(-1, EVisit::Late, 0.f), Events);
		RecordVisit(Rivals, Data, VisitBy(3, EVisit::Late, 0.f, -1), Events);
		AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + MinutesPerDay, Events);
	}
	EXPECT_TRUE(Rivals.Ties.empty() && Events.empty(), "nobody left");
	EXPECT_TRUE(Rivals.Reliability < 0.55f, "but the street noticed: " + SimTest::Num(Rivals.Reliability));
}

// ---------------------------------------------------------------------------
// Grudge, the notice and the warning
// ---------------------------------------------------------------------------

SIM_TEST("staying under what the crew puts up with never brings more than a new face at the bus stop")
{
	const FData& Data = Stage3();
	for (int Game = 0; Game < 50; ++Game)
	{
		FRivals Rivals = Fresh(Data, SeedFor(Game));
		TakeNewCustomers(Rivals, Data, true);
		const FEvents Events = SellForDays(Rivals, Data, 200, 0.195);
		EXPECT_TRUE(Rivals.bKnowYou && CountOf(Events, EEvent::StepChanged) == 1 && Rivals.Step == EStep::Watching && CountOf(Events, EEvent::MoveMade) == 0,
			"they know your name, and that's all");
	}
	FRivals Quiet = Fresh();
	EXPECT_TRUE(CountOf(SellForDays(Quiet, Data, 60, 0.03), EEvent::StepChanged) == 0 && !Quiet.bKnowYou, "somebody who sells to a few friends isn't noticed at all");
}

SIM_TEST("trouble climbs one step at a time, with time to answer, and stops where stage 3 stops")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	const FEvents Events = SellForDays(Rivals, Data, 120, 0.6);
	std::vector<std::pair<EStep, FMinute>> Steps;
	for (const FEvent& Event : Events)
	{
		if (Event.Type == EEvent::StepChanged)
		{
			Steps.push_back({ Event.Step, Event.Minute });
		}
	}
	EXPECT_TRUE(Steps.size() == 3 && Steps[0].first == EStep::Watching && Steps[1].first == EStep::Notice && Steps[2].first == EStep::Warning, "a new face, a notice, a warning");
	if (Steps.size() == 3)
	{
		EXPECT_TRUE(Steps[2].second - Steps[1].second >= 6 * MinutesPerDay, "with at least six days between the notice and the warning, however much you sell");
	}
	EStep On = EStep::Watching;
	for (const FEvent& Event : Events)
	{
		if (Event.Type == EEvent::StepChanged)
		{
			EXPECT_TRUE(Event.Before == On, "each says which step they were on");
			On = Event.Step;
		}
	}
	EXPECT_TRUE(Rivals.Step == EStep::Warning && Rivals.Grudge > 90.f, "and it goes no further, whatever the grudge");
	EXPECT_TRUE(CountOf(Events, EEvent::DealOffered) == 1, "the way out is on the table with the notice");
	for (const FEvent& Event : Events)
	{
		EXPECT_TRUE(Event.Type != EEvent::SignShown || Event.Minute >= Steps.back().second, "nothing hostile before the warning");
	}
}

SIM_TEST("pulling back cools it down a step at a time, and leaving the block does it faster")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	SellForDays(Rivals, Data, 30, 0.35);
	EXPECT_TRUE(Rivals.Step == EStep::Warning, "there's a warning");
	const float Grudge = Rivals.Grudge;
	const float Before = Rivals.Tolerated;
	FRivals Left = Rivals;
	const auto DaysUntilCalm = [&Data](FRivals& Each, double Share)
	{
		int Days = 0;
		for (; Each.Step > EStep::Watching && Days < 400; ++Days)
		{
			for (const FEvent& Event : SellForDays(Each, Data, 1, Share))
			{
				EXPECT_TRUE(Event.Type != EEvent::StepChanged || static_cast<int>(Event.Before) == static_cast<int>(Event.Step) + 1, "it says they came down from the step above");
			}
		}
		return Days;
	};
	const int Slower = DaysUntilCalm(Rivals, 0.1);
	const int Gone = DaysUntilCalm(Left, 0.0);
	EXPECT_TRUE(Slower < 200 && Gone < Slower, "a grudge of " + SimTest::Num(Grudge) + " takes " + std::to_string(Slower) + " days of selling less, or " + std::to_string(Gone) + " of not selling at all");
	EXPECT_TRUE(Rivals.Tolerated > Before + 1.f, "and they got used to a little more of you on the way");
}

SIM_TEST("asking for a sit-down helps once a month, once there is somebody to ask")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	EXPECT_TRUE(AskForSitDown(Rivals, Data) == EResult::NotNow, "not before they've written to you");
	Rivals = Warned();
	EXPECT_TRUE(AskForSitDown(Rivals, Data) == EResult::Done && Rivals.Grudge < 60.f && Rivals.Respect > 0.f, "it takes something off the grudge and earns some respect");
	const float After = Rivals.Grudge;
	EXPECT_TRUE(AskForSitDown(Rivals, Data) == EResult::TooSoon && Rivals.Grudge >= After, "not twice");
	FEvents Events;
	AdvanceTo(Rivals, Data, FAround(), At(28, Noon), Events);
	EXPECT_TRUE(AskForSitDown(Rivals, Data) == EResult::TooSoon, "or within four weeks");
	AdvanceTo(Rivals, Data, FAround(), At(29, Noon), Events);
	Rivals.Step = EStep::Notice;
	EXPECT_TRUE(AskForSitDown(Rivals, Data) == EResult::Done, "and then again");
}

// ---------------------------------------------------------------------------
// The three small moves
// ---------------------------------------------------------------------------

SIM_TEST("every move shows its sign a day before, there is at most one a week, and friends online bring one more")
{
	const FData& Data = Stage3();
	for (const int Players : { 1, 2, 3, 4 })
	{
		const int Limit = Data.Rules.HostileMovesPerWeek + (Players >= 3 ? 1 : 0);
		int Moves = 0;
		int Kinds[MoveCount] = {};
		int MostInAWeek = 0;
		std::string Wrong;
		for (int Game = 0; Game < 60; ++Game)
		{
			FRivals Rivals = Fresh(Data, SeedFor(Game));
			FAround Around;
			Around.PlayersOnline = Players;
			Around.Regulars = { { 0, 0, 40.f, 0.1f }, { 1, 0, 80.f, 0.25f } };
			const FEvents Events = SellForDays(Rivals, Data, 150, 0.4, Around);
			std::vector<FMinute> Made;
			const FEvent* Sign = nullptr;
			for (const FEvent& Event : Events)
			{
				if (Event.Type == EEvent::SignShown)
				{
					Wrong += Sign != nullptr ? "two signs at once; " : "";
					Sign = &Event;
				}
				else if (Event.Type == EEvent::MoveMade)
				{
					const bool bSigned = Sign != nullptr && Sign->Move == Event.Move && Sign->Block == Event.Block && Sign->Customer == Event.Customer
						&& Sign->At == Event.Minute && Event.Minute - Sign->Minute == Data.Rules.WarningSignDays * MinutesPerDay;
					Wrong += bSigned ? "" : "a move with no sign the day before; ";
					Sign = nullptr;
					Made.push_back(Event.Minute);
					++Kinds[static_cast<int>(Event.Move)];
				}
			}
			for (const FMinute From : Made)
			{
				MostInAWeek = std::max(MostInAWeek, static_cast<int>(std::count_if(Made.begin(), Made.end(), [From](FMinute Each)
				{
					return Each >= From && Each < From + 7 * MinutesPerDay;
				})));
			}
			Moves += static_cast<int>(Made.size());
		}
		EXPECT_TRUE(Wrong.empty(), Wrong);
		EXPECT_TRUE(MostInAWeek <= Limit, std::to_string(Players) + " players see at most " + std::to_string(Limit) + " a week, not " + std::to_string(MostInAWeek));
		EXPECT_TRUE(Moves > 300 && Kinds[0] > 50 && Kinds[1] > 50 && Kinds[2] > 50, "all three kinds come: " + std::to_string(Kinds[0]) + ", " + std::to_string(Kinds[1]) + ", " + std::to_string(Kinds[2]));
	}
}

SIM_TEST("the crew never makes the same move again before its cooldown, and never with its last week's rent")
{
	const FData Data = Always(EMove::SpreadWord);
	FRivals Rivals = Warned(Data);
	const FEvents Events = SellForDays(Rivals, Data, 90, 0.5);
	FMinute Last = -1;
	int Stories = 0;
	for (const FEvent& Event : Events)
	{
		if (Event.Type == EEvent::MoveMade)
		{
			EXPECT_TRUE(Last < 0 || Event.Minute - Last >= Data.Moves[0].CooldownDays * MinutesPerDay, "a story at most every 14 days");
			Last = Event.Minute;
			++Stories;
		}
	}
	EXPECT_TRUE(Stories >= 3, "and they keep coming while there's a grudge: " + std::to_string(Stories));

	FData Poor = Always(EMove::LandlordWord);
	Poor.Crew.Margin = Poor.Crew.Tribute + 0.0001f; // they earn next to nothing
	FRivals Broke = Warned(Poor);
	Broke.Cash = Poor.Moves[static_cast<int>(EMove::LandlordWord)].Cost + Poor.Crew.FixedCostPerWeek - 1;
	FEvents Quiet;
	AdvanceTo(Broke, Poor, FAround(), At(1, 11), Quiet);
	EXPECT_TRUE(Broke.Pending.Move == EMove::Count && Broke.Cash > 0, "a crew that can't pay for it and the rent leaves it");
}

SIM_TEST("a story makes you look less reliable for ten days, and one loyal regular with a scale ends it")
{
	const FData Data = Always(EMove::SpreadWord);
	FRivals Rivals = WarnedAndReady(Data);
	TakeNewCustomers(Rivals, Data, true);
	SellShare(Rivals, Data, 0.3);
	Rivals.DaysSelling = 20;
	FEvents Events;
	AdvanceTo(Rivals, Data, FAround(), At(1, Noon), Events);
	EXPECT_TRUE(Rivals.Pending.Move == EMove::SpreadWord && Rivals.StoryDays == 0, "the sign is there, and the story isn't yet");
	FRivals Without = Rivals;
	Without.Pending = FPending();
	Without.LastDone[0] = 2;
	AdvanceTo(Rivals, Data, FAround(), At(2, Noon), Events);
	EXPECT_TRUE(Rivals.StoryDays > 0 && Rivals.StoryDays <= 10, "now it goes round");
	FRivals Weighed = Rivals;
	Events.clear();
	AdvanceTo(Rivals, Data, FAround(), At(10, Noon), Events);
	EXPECT_TRUE(Rivals.StoryDays == 1 && Events.empty(), "nine mornings later people still tell it");
	AdvanceTo(Rivals, Data, FAround(), At(11, Noon), Events);
	EXPECT_TRUE(Rivals.StoryDays == 0 && First(Events, EEvent::StoryEnded) && !First(Events, EEvent::StoryEnded)->bByThem, "the tenth morning is the last it counts for");
	AdvanceTo(Without, Data, FAround(), At(11, Noon), Events);
	EXPECT_TRUE(CustomersOn(Rivals, Data, 0) < CustomersOn(Without, Data, 0), "and fewer people came than would have");

	FEvents Said;
	RecordVisit(Weighed, Data, VisitBy(0, EVisit::Good, 60.f), Said);
	RecordVisit(Weighed, Data, VisitBy(-1, EVisit::Good, 99.f), Said);
	EXPECT_TRUE(Weighed.StoryDays > 0 && Said.empty(), "a fair bag to somebody who isn't on your side changes nothing");
	RecordVisit(Weighed, Data, VisitBy(0, EVisit::Good, 75.f), Said);
	EXPECT_TRUE(Weighed.StoryDays == 0 && CountOf(Said, EEvent::StoryEnded) == 1, "\"i weighed it. it's fine\"");
}

SIM_TEST("the crew courts whoever knows the most people, once each, and somebody who trusts you shows you the text")
{
	FData Data = Always(EMove::LeanOnRegular);
	constexpr int Lenny = 0;
	constexpr int Kai = 1;
	constexpr int Nadia = 2;
	FAround Around;
	Around.Regulars = { { Lenny, 0, 50.f, 0.10f }, { Kai, 0, 90.f, 0.25f }, { Nadia, 0, 40.f, 0.20f } };
	FRivals Rivals = Warned(Data);
	SellShare(Rivals, Data, 0.3);
	Rivals.Blocks[0].Yours = 0.4f;
	std::vector<std::pair<int, EEvent>> What;
	FEvents Events;
	for (int Day = 0; Day < 80; ++Day)
	{
		Rivals.Grudge = 60.f;
		Rivals.Blocks[0].Yours = 0.4f;
		Rivals.Reliability = 0.5f; // nobody comes back during the test
		const float Before = Rivals.Blocks[0].Yours;
		Events.clear();
		AdvanceTo(Rivals, Data, Around, Rivals.Minute + MinutesPerDay, Events);
		for (const FEvent& Event : Events)
		{
			if (Event.Type == EEvent::RegularTold || Event.Type == EEvent::RegularLeft)
			{
				What.push_back({ Event.Customer, Event.Type });
				EXPECT_TRUE(Event.Type == EEvent::RegularTold || Event.bByThem, "it was the crew's offer that did it");
				if (Event.Type == EEvent::RegularLeft)
				{
					std::erase_if(Around.Regulars, [&Event](const FRegular& Each) { return Each.Customer == Event.Customer; });
				}
			}
			else if (Event.Type == EEvent::MoveMade && Event.Customer < 0)
			{
				What.push_back({ -1, Event.Type });
				EXPECT_TRUE(Event.Block == 0 && Rivals.Blocks[0].Yours <= Before - 0.029f, "with nobody left to ask, a few customers on your best block get a free bag");
			}
		}
	}
	const std::vector<std::pair<int, EEvent>> Wanted = { { Kai, EEvent::RegularTold }, { Nadia, EEvent::RegularLeft }, { Lenny, EEvent::RegularLeft }, { -1, EEvent::MoveMade } };
	EXPECT_TRUE(What.size() >= 4 && std::equal(Wanted.begin(), Wanted.end(), What.begin()), "Kai shows you the text, then Nadia goes, then Lenny, and then it's strangers");

	// Somebody who stopped texting you between the sign and the offer costs you nothing more.
	FRivals Late = Warned(Data);
	Late.Pending = { EMove::LeanOnRegular, 0, Nadia, At(1, 8) };
	Events.clear();
	AdvanceTo(Late, Data, FAround(), At(1, 9), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 1 && CountOf(Events, EEvent::RegularLeft) == 0, "an offer to somebody who isn't yours any more comes to nothing");
}

SIM_TEST("you can spread a story and court their customers too, and it costs you when they find out")
{
	FData Data = Stage3();
	Data.Moves[static_cast<int>(EMove::SpreadWord)].TraceChance = 0.f;
	Data.Moves[static_cast<int>(EMove::LeanOnRegular)].TraceChance = 1.f;
	const int Towers = Block("Calder_Towers");
	FCents Cost = 0;
	FEvents Events;
	FRivals Rivals = Fresh(Data);
	EXPECT_TRUE(MakeMove(Rivals, Data, EMove::SpreadWord, 0, Cost, Events) == EResult::NotNow, "not before it has come to a warning");
	Rivals = Warned(Data);
	EXPECT_TRUE(MakeMove(Rivals, Data, EMove::LandlordWord, 0, Cost, Events) == EResult::NotNow && MakeMove(Rivals, Data, EMove::Count, 0, Cost, Events) == EResult::NotNow,
		"the landlord is theirs to talk to");
	EXPECT_TRUE(MakeMove(Rivals, Data, EMove::SpreadWord, -1, Cost, Events) == EResult::Done && Cost == 0 && Events.empty() && Rivals.TheirStoryDays == 10, "a story is free, and nobody knows it was you");
	EXPECT_TRUE(MakeMove(Rivals, Data, EMove::SpreadWord, -1, Cost, Events) == EResult::TooSoon, "one is enough for two weeks");

	const float Theirs = FindBlock(Rivals, Towers)->Theirs;
	const float Grudge = Rivals.Grudge;
	EXPECT_TRUE(MakeMove(Rivals, Data, EMove::LeanOnRegular, 99, Cost, Events) == EResult::NoSuchBlock && Cost == 0, "somewhere they don't sell there's nobody to court");
	EXPECT_TRUE(MakeMove(Rivals, Data, EMove::LeanOnRegular, Towers, Cost, Events) == EResult::Done && Cost == 12000, "free first bags cost $120");
	EXPECT_NEAR(FindBlock(Rivals, Towers)->Yours, 0.03f, 0.0001f, "three in a hundred of the block's customers come over");
	EXPECT_NEAR(FindBlock(Rivals, Towers)->Theirs, Theirs - 0.03f, 0.0001f, "from them");
	EXPECT_TRUE(CountOf(Events, EEvent::Traced) == 1 && Rivals.Grudge > Grudge && Rivals.Respect > 0.f, "they found out: they mind, and think a little more of you");
}

// ---------------------------------------------------------------------------
// The deal to keep to your side
// ---------------------------------------------------------------------------

SIM_TEST("signing the deal calls off what was coming, holds you under the line and lets the grudge go")
{
	const FData Data = Always(EMove::LandlordWord);
	FCents Cost = 5;
	FEvents Events;
	FRivals Early = Fresh(Data);
	EXPECT_TRUE(SignDeal(Early, Data, 1, 1, Cost, Events) == EResult::NotNow && Cost == 0, "there's no deal before there's a notice");

	FRivals Rivals = WarnedAndReady(Data);
	TakeNewCustomers(Rivals, Data, true);
	Rivals.DaysSelling = 28;
	AdvanceTo(Rivals, Data, FAround(), At(1, Noon), Events);
	EXPECT_TRUE(Rivals.Pending.Move == EMove::LandlordWord, "a word with the landlord is coming");
	for (FBlock& Each : Rivals.Blocks)
	{
		Each.Yours = 0.5f;
		Each.Theirs = 0.3f;
	}
	EXPECT_TRUE(SignDeal(Rivals, Data, 2, 1, Cost, Events) == EResult::NeedsSecondKey && !Rivals.Deal.bOn, "with a friend online, the friend has to agree");
	EXPECT_TRUE(SignDeal(Rivals, Data, 2, 2, Cost, Events) == EResult::Done && Rivals.Deal.bOn, "two hands on it");
	EXPECT_TRUE(SignDeal(Rivals, Data, 1, 1, Cost, Events) == EResult::NotNow, "and there's only one deal");
	EXPECT_TRUE(Rivals.Pending.Move == EMove::LandlordWord && CountOf(Events, EEvent::DealSigned) == 1, "the word with the landlord is put aside while the deal holds");
	EXPECT_NEAR(Rivals.Blocks[0].Yours, 0.3f, 0.0001f, "whoever you had past the line goes to the others");

	Events.clear();
	float Most = 0.f;
	for (int Day = 0; Day < 90; ++Day)
	{
		double Yours = 0.0;
		double All = 0.0;
		for (const FBlock& Each : Rivals.Blocks)
		{
			const FCents Money = static_cast<FCents>(static_cast<double>(DemandPerDay(Data, Each.Row)) * static_cast<double>(Each.Yours));
			RecordSale(Rivals, Data, Each.Row, Money, Money);
			Yours += static_cast<double>(Money);
			All += static_cast<double>(DemandPerDay(Data, Each.Row));
		}
		Most = std::max(Most, static_cast<float>(Yours / All));
		AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + MinutesPerDay, Events);
	}
	EXPECT_TRUE(Most > 0.29f && Most <= 0.3001f, "you hold 30% and no more: " + SimTest::Num(Most));
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 0 && CountOf(Events, EEvent::DealBroken) == 0 && Rivals.Deal.bOn, "three months go by without a move, and the deal runs on by itself");
	EXPECT_TRUE(Rivals.Pending.Move == EMove::Count, "nobody talks to the landlord: once it has blown over, what they had planned is forgotten");
	EXPECT_TRUE(Rivals.Step == EStep::Watching && Rivals.Grudge < 1.f && Rivals.Respect > 10.f, "the grudge is gone and there's some respect: " + SimTest::Num(Rivals.Respect));
}

SIM_TEST("selling past the line for a week breaks the deal, after a word on the first day")
{
	const FData Data = Always(EMove::LandlordWord);
	FRivals Rivals = Warned(Data);
	FCents Cost = 0;
	FEvents Events;
	SignDeal(Rivals, Data, 1, 1, Cost, Events);
	Rivals.Blocks[0].Sold.clear();
	Events = SellForDays(Rivals, Data, 14, 0.32);
	EXPECT_TRUE(Rivals.Deal.bOn && CountOf(Events, EEvent::DealLine) == 0, "a couple of points over is let go");
	const float Grudge = Rivals.Grudge;
	Events = SellForDays(Rivals, Data, 20, 0.5);
	const FEvent* const Line = First(Events, EEvent::DealLine);
	const FEvent* const Broken = First(Events, EEvent::DealBroken);
	EXPECT_TRUE(Line && Broken && Line->Days == 6 && Broken->Minute - Line->Minute == 6 * MinutesPerDay && !Broken->bByThem, "a week over it, told on the first day, and it's off");
	EXPECT_TRUE(!Rivals.Deal.bOn && Rivals.Grudge > Grudge + 20.f, "and they remember who broke it");

	// One day under the line starts the count again.
	Rivals = Warned(Data);
	SignDeal(Rivals, Data, 1, 1, Cost, Events);
	Rivals.Deal.DaysOver = 6;
	Events = SellForDays(Rivals, Data, 1, 0.1);
	EXPECT_TRUE(Rivals.Deal.bOn && Rivals.Deal.DaysOver == 0, "pulling back in time keeps it");
}

SIM_TEST("whoever keeps to the deal keeps it, however much they sold before they signed")
{
	const FData Data = Always(EMove::LandlordWord); // a crew that keeps its word
	for (const double Start : { 0.30, 0.38, 0.50, 0.70, 1.0 })
	{
		FRivals Rivals = Warned(Data);
		Rivals.DaysSelling = Data.Rules.ReachDays;
		TakeNewCustomers(Rivals, Data, true);
		SellForDays(Rivals, Data, 14, Start);
		for (FBlock& Each : Rivals.Blocks)
		{
			Each.Yours = static_cast<float>(Start);
			Each.Theirs = 0.f;
		}
		SellShare(Rivals, Data, Start); // the day they sign on, before they do
		FCents Cost = 0;
		FEvents Events;
		EXPECT_TRUE(SignDeal(Rivals, Data, 1, 1, Cost, Events) == EResult::Done, "they sign");
		const float Grudge = Rivals.Grudge;
		Events.clear();
		for (int Day = 0; Day < 56; ++Day)
		{
			AdvanceTo(Rivals, Data, FAround(), Rivals.Minute + MinutesPerDay, Events);
			SellShare(Rivals, Data, static_cast<double>(FindBlock(Rivals, 0)->Yours));
		}
		const std::string From = " from " + SimTest::Num(100.0 * Start) + "%";
		EXPECT_TRUE(Rivals.Deal.bOn && CountOf(Events, EEvent::DealBroken) == 0 && CountOf(Events, EEvent::DealLine) == 0, "two terms with no word about the line" + From);
		EXPECT_TRUE(Rivals.Grudge < Grudge, "and it cools down" + From);
	}

	// Going on as before still ends it, and one good day doesn't.
	for (const int BusyDays : { 1, 28 })
	{
		FRivals Rivals = Warned(Data);
		SellForDays(Rivals, Data, 14, 0.5);
		FCents Cost = 0;
		FEvents Events;
		SignDeal(Rivals, Data, 1, 1, Cost, Events);
		Events = SellForDays(Rivals, Data, 1, 0.3);
		const FEvents Busy = SellForDays(Rivals, Data, BusyDays, BusyDays == 1 ? 0.7 : 0.5);
		Events.insert(Events.end(), Busy.begin(), Busy.end());
		const FEvents After = SellForDays(Rivals, Data, 28 - BusyDays, 0.3);
		Events.insert(Events.end(), After.begin(), After.end());
		EXPECT_TRUE(CountOf(Events, EEvent::DealBroken) == (BusyDays == 1 ? 0 : 1), BusyDays == 1 ? "one busy day is let go" : "selling on as before breaks it");
	}
}

SIM_TEST("the way out is announced again the morning after a deal is over, and again with the next notice")
{
	const FData Data = Always(EMove::LandlordWord);
	FRivals Rivals = Warned(Data);
	FEvents Events;
	FCents Cost = 0;
	SignDeal(Rivals, Data, 1, 1, Cost, Events);
	Events.clear();
	BreakDeal(Rivals, Data, Events);
	EXPECT_TRUE(CountOf(Events, EEvent::DealOffered) == 0, "not in the same breath");
	AdvanceTo(Rivals, Data, FAround(), At(1, Noon), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::DealOffered) == 1, "the next morning it's there to be had again");
	AdvanceTo(Rivals, Data, FAround(), At(5, Noon), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::DealOffered) == 1, "and said once");
	Rivals.Grudge = 0.f;
	Events.clear();
	AdvanceTo(Rivals, Data, FAround(), At(9, Noon), Events);
	EXPECT_TRUE(Rivals.Step == EStep::Watching && CountOf(Events, EEvent::DealOffered) == 0, "it blows over");
	Events = SellForDays(Rivals, Data, 40, 0.6);
	EXPECT_TRUE(CountOf(Events, EEvent::DealOffered) == 1, "and the next notice comes with a way out");
}

SIM_TEST("a deal ends when you say so, when you break it, or when they do")
{
	const FData Data = Always(EMove::LandlordWord);
	FCents Cost = 0;
	FEvents Events;
	FRivals Rivals = Warned(Data);
	EXPECT_TRUE(RenewDeal(Rivals, Data, false) == EResult::NotNow && BreakDeal(Rivals, Data, Events) == EResult::NotNow, "with no deal there's nothing to end");
	SignDeal(Rivals, Data, 1, 1, Cost, Events);
	FRivals Breaks = Rivals;
	RenewDeal(Rivals, Data, false);
	const float Kept = Rivals.Respect;
	Events.clear();
	AdvanceTo(Rivals, Data, FAround(), At(28, 9), Events);
	EXPECT_TRUE(Rivals.Deal.bOn && CountOf(Events, EEvent::DealEnded) == 0, "until the 28th morning it's on");
	AdvanceTo(Rivals, Data, FAround(), At(28, Noon), Events);
	EXPECT_TRUE(!Rivals.Deal.bOn && CountOf(Events, EEvent::DealEnded) == 1 && CountOf(Events, EEvent::DealBroken) == 0 && Rivals.Respect > Kept, "it runs out, and nobody minds");

	const float Grudge = Breaks.Grudge;
	EXPECT_TRUE(BreakDeal(Breaks, Data, Events) == EResult::Done && !Breaks.Deal.bOn && Breaks.Grudge > Grudge + 20.f, "breaking it is another matter");

	FData Traces = Data;
	Traces.Moves[static_cast<int>(EMove::SpreadWord)].TraceChance = 1.f;
	Rivals = Warned(Traces);
	SignDeal(Rivals, Traces, 1, 1, Cost, Events);
	Events.clear();
	MakeMove(Rivals, Traces, EMove::SpreadWord, -1, Cost, Events);
	EXPECT_TRUE(CountOf(Events, EEvent::Traced) == 1 && CountOf(Events, EEvent::DealBroken) == 1 && !Rivals.Deal.bOn, "so is going behind their back");

	FData Liars = Data;
	Liars.Crew.KeepsWord = 0.f;
	int Broken = 0;
	for (int Game = 0; Game < 400; ++Game)
	{
		Rivals = Warned(Liars, SeedFor(Game));
		SignDeal(Rivals, Liars, 1, 1, Cost, Events);
		Events.clear();
		AdvanceTo(Rivals, Liars, FAround(), At(28, Noon), Events);
		const FEvent* const Event = First(Events, EEvent::DealBroken);
		Broken += Event != nullptr && Event->bByThem ? 1 : 0;
	}
	EXPECT_TRUE(Broken > 220 && Broken < 290, "a crew whose word is worth nothing breaks about two in three within the four weeks: " + std::to_string(Broken) + " of 400");
}

// ---------------------------------------------------------------------------
// The crew's own business
// ---------------------------------------------------------------------------

SIM_TEST("the crew keeps its books, and left alone it does fine")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	FEvents Events;
	AdvanceTo(Rivals, Data, FAround(), At(100, Noon), Events);
	EXPECT_TRUE(Events.empty() && !Rivals.bFolded && Rivals.Cash > Data.Crew.StartingCash, "a hundred days without you are quiet and profitable");
	for (const FBlock& Each : Rivals.Blocks)
	{
		EXPECT_NEAR(Each.Theirs, Data.Blocks[Each.Row].StartShare, 0.0001f, "and they hold what they held");
	}
}

SIM_TEST("a crew that is broke for two weeks gives up: its customers look around, regulars come back and it's over for good")
{
	FData Data = Stage3();
	Data.Crew.Margin = 0.f; // nothing is left of a sale
	FRivals Rivals = Warned(Data);
	TakeNewCustomers(Rivals, Data, true);
	Rivals.Cash = 100;
	Rivals.DaysSelling = 28;
	Rivals.Pending = { EMove::LandlordWord, -1, -1, At(40) };
	Rivals.Ties.push_back({ 1, 0, 0, true, true, 1 });
	FEvents Events;
	const int Last = Data.Rules.FoldAfterBrokeDays;
	EXPECT_TRUE(Last == 14, "two weeks");
	Rivals.Reliability = 0.5f; // the one who left has no other reason to come back
	AdvanceTo(Rivals, Data, FAround(), At(Last - 1, Noon), Events);
	EXPECT_TRUE(!Rivals.bFolded && Rivals.BrokeDays == Last - 1 && CountOf(Events, EEvent::RegularBack) == 0, "a day short of it they're still here");
	const float Before = Rivals.Blocks[0].Yours;
	AdvanceTo(Rivals, Data, FAround(), At(Last, Noon), Events);
	EXPECT_TRUE(Rivals.bFolded && CountOf(Events, EEvent::CrewFolded) == 1 && CountOf(Events, EEvent::RegularBack) == 1, "and then they're gone");
	EXPECT_TRUE(Rivals.Blocks[0].Theirs <= 0.f && Rivals.Blocks[0].Yours > Before && Rivals.Pending.Move == EMove::Count && Rivals.Step == EStep::Watching, "with everything they had planned");
	FCents Cost = 0;
	EXPECT_TRUE(SignDeal(Rivals, Data, 1, 1, Cost, Events) == EResult::NotNow && MakeMove(Rivals, Data, EMove::SpreadWord, 0, Cost, Events) == EResult::NotNow
		&& AskForSitDown(Rivals, Data) == EResult::NotNow, "there's nobody to talk to");
	Events = SellForDays(Rivals, Data, 60, 0.6);
	RecordVisit(Rivals, Data, VisitBy(2, EVisit::Late, 10.f), Events);
	RecordVisit(Rivals, Data, VisitBy(2, EVisit::Late, 10.f), Events);
	EXPECT_TRUE(CountOf(Events, EEvent::StepChanged) + CountOf(Events, EEvent::SignShown) + CountOf(Events, EEvent::RegularLeft) == 0 && Rivals.Grudge <= 0.f, "nobody minds what you sell, and nobody leaves for them");
	EXPECT_TRUE(BlockPage(Rivals, Data, Block("Calder_Market")).Whose == EHolder::You && !BlockPage(Rivals, Data, Block("Calder_Market")).bTheirHome, "and the market is yours to work");
}

SIM_TEST("a block's page says whose it is and how you stand there")
{
	const FData& Data = Stage3();
	FRivals Rivals = Fresh();
	const int Market = Block("Calder_Market");
	const int Home = Block("Kilnside_Halcyon");
	FBlockPage Page = BlockPage(Rivals, Data, Market);
	EXPECT_TRUE(Page.Whose == EHolder::Crew && Page.bTheirHome && Page.Yours == ELevel::Nobody && Page.Theirs == ELevel::Working, "the market is the crew's from the start");
	EXPECT_TRUE(BlockPage(Rivals, Data, Home).Whose == EHolder::Nobody, "your own building is nobody's yet");
	SellForDays(Rivals, Data, 14, 0.3);
	Page = BlockPage(Rivals, Data, Home);
	EXPECT_TRUE(Page.Whose == EHolder::You && Page.Yours == ELevel::Working && Page.bWalkable && !Page.bTheirHome, "two weeks of selling later it's yours");
	EXPECT_TRUE(BlockPage(Rivals, Data, Market).Whose == EHolder::Crew && BlockPage(Rivals, Data, Market).Yours == ELevel::Working, "and the market still isn't, though you work it");
	EXPECT_TRUE(BlockPage(Rivals, Data, 77).Whose == EHolder::Nobody, "a block they don't sell on has an empty page");
}

// ---------------------------------------------------------------------------
// Twelve weeks of the design's comparison
// ---------------------------------------------------------------------------

namespace
{
	enum class EPlan { StaySmall, KeepYourSide, SayNo };

	struct FTwelveWeeks
	{
		double Profit = 0.0;
		double PeakCase = 0.0;
		double Share = 0.0;
		double Moves = 0.0;
		double Notice = 0.0;
		double Warning = 0.0;
		double FirstMove = 0.0;
	};

	// The player of Tools/turf.py, on this model: a few customers to start with, a van that can
	// serve $4,000 a week, 58 cents of profit in a dollar of sales and $100 a day of costs.
	FTwelveWeeks PlayTwelveWeeks(EPlan Plan, int Games)
	{
		const FData& Data = Stage3();
		double Demand = 0.0; // dollars a week
		for (int Row = 0; Row < Data.BlockCount; ++Row)
		{
			Demand += static_cast<double>(Data.Blocks[Row].DemandPerWeek) / 100.0;
		}
		FTwelveWeeks All;
		int Noticed = 0;
		int WarnedGames = 0;
		int Moved = 0;
		for (int Game = 0; Game < Games; ++Game)
		{
			FRivals Rivals = NewRivals(Data, SeedFor(Game), 0);
			Rivals.Reliability = 0.95f;
			Rivals.DaysSelling = 1;
			for (FBlock& Each : Rivals.Blocks)
			{
				Each.Yours = static_cast<float>(1500.0 / Demand);
				Each.Theirs *= 1.f - Each.Yours;
			}
			double Case = 0.0;
			double Peak = 0.0;
			double Held = 0.0;
			bool bFirst = true;
			FEvents Events;
			for (int Day = 1; Day <= 84; ++Day)
			{
				double Sold = 0.0;
				for (int Row = 0; Row < Data.BlockCount; ++Row)
				{
					const FCents Money = static_cast<FCents>(static_cast<double>(DemandPerDay(Data, Row)) * static_cast<double>(FindBlock(Rivals, Row)->Yours));
					RecordSale(Rivals, Data, Row, Money, Money);
					Sold += static_cast<double>(Money) / 100.0;
				}
				for (int Visit = 0; Visit < 20; ++Visit)
				{
					RecordVisit(Rivals, Data, VisitBy(-1, Visit == 0 ? EVisit::Late : EVisit::Good, 0.f), Events);
				}
				All.Profit += (Sold * 0.58 - 100.0) / Games;
				Case = Case * 0.93 + 0.8 * 5.4 * Sold / (Demand / 7.0);
				Peak = std::max(Peak, Case);
				Events.clear();
				AdvanceTo(Rivals, Data, FAround(), At(Day + 1, Data.Rules.DecisionHour) - MinutesPerDay, Events);
				for (const FEvent& Event : Events)
				{
					if (Event.Type == EEvent::StepChanged && Event.Step == EStep::Notice && Noticed <= Game)
					{
						All.Notice += Day;
						Noticed = Game + 1;
					}
					else if (Event.Type == EEvent::StepChanged && Event.Step == EStep::Warning && WarnedGames <= Game)
					{
						All.Warning += Day;
						WarnedGames = Game + 1;
					}
					else if (Event.Type == EEvent::MoveMade)
					{
						All.Moves += 1.0 / Games;
						All.FirstMove += bFirst ? Day : 0;
						Moved += bFirst ? 1 : 0;
						bFirst = false;
						All.Profit -= Event.Move == EMove::LandlordWord ? 2.0 * Sold * 0.58 / Games : 0.0; // two quiet days for the inspection
					}
				}
				FCents Cost = 0;
				if (Plan == EPlan::KeepYourSide)
				{
					SignDeal(Rivals, Data, 1, 1, Cost, Events);
				}
				Held = 0.0;
				for (const FBlock& Each : Rivals.Blocks)
				{
					Held += static_cast<double>(Each.Yours) * static_cast<double>(Data.Blocks[Each.Row].DemandPerWeek) / 100.0;
				}
				TakeNewCustomers(Rivals, Data, Held < (Plan == EPlan::StaySmall ? 0.2 * Demand : 4000.0));
			}
			All.PeakCase += Peak / Games;
			All.Share += Held / Demand / Games;
		}
		All.Notice = Noticed > 0 ? All.Notice / Games : 0.0;
		All.Warning = WarnedGames > 0 ? All.Warning / Games : 0.0;
		All.FirstMove = Moved > 0 ? All.FirstMove / Moved : 0.0;
		return All;
	}
}

SIM_TEST("twelve weeks play out as the design says: staying small is quiet, and the richest way is never the quietest")
{
	const FTwelveWeeks Small = PlayTwelveWeeks(EPlan::StaySmall, 100);
	const FTwelveWeeks Side = PlayTwelveWeeks(EPlan::KeepYourSide, 100);
	const FTwelveWeeks No = PlayTwelveWeeks(EPlan::SayNo, 100);
	const std::pair<const char*, const FTwelveWeeks*> Ways[] = { { "stay small", &Small }, { "keep your side", &Side }, { "say no", &No } };
	for (const auto& [Name, Way] : Ways)
	{
		std::printf("    %-15s $%-6.0f %2.0f%% of the neighborhood, case peaks at %4.1f, %.1f moves\n", Name, Way->Profit, 100.0 * Way->Share, Way->PeakCase, Way->Moves);
	}
	std::printf("    saying no: notice on day %.0f, warning on day %.0f, first move on day %.0f\n", No.Notice, No.Warning, No.FirstMove);
	// Tools/turf.py's numbers for stage 3 ("What it does to a week" in docs/design/rivals.md).
	EXPECT_NEAR(Small.Profit, 2829.0, 500.0, "staying small earns about what the design counted on");
	EXPECT_NEAR(Side.Profit, 7767.0, 1000.0, "so does keeping to your side");
	EXPECT_NEAR(No.Profit, 11587.0, 1600.0, "and saying no");
	EXPECT_TRUE(Small.Moves <= 0.0 && Side.Moves <= 0.0 && Small.Notice <= 0.0, "nobody bothers a small seller, or one who keeps the deal");
	EXPECT_TRUE(No.Moves > 3.0 && No.Moves < 8.0, "saying no brings a small move every week or two: " + SimTest::Num(No.Moves));
	EXPECT_TRUE(Small.PeakCase < Side.PeakCase && Side.PeakCase < No.PeakCase, "the more you sell, the more the police know: the richest way is the loudest");
	EXPECT_TRUE(No.Notice > 12.0 && No.Notice < 24.0 && No.Warning >= No.Notice + 6.0 && No.FirstMove > No.Warning, "the notice comes in the third week, then the warning, then a move");
	EXPECT_NEAR(Side.Share, 0.30, 0.02, "the deal's line is where its share ends up");
}

// ---------------------------------------------------------------------------
// On the street with the other models (Rivals/RivalStreet.h)
// ---------------------------------------------------------------------------

namespace
{
	const SimTest::FEconomyData& Selling()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne", 3);
		return Loaded;
	}

	// Everyone in the selling tables lives in your building, and you know them all by name.
	FResidents Neighbors()
	{
		return FResidents(Selling().Setup.Customers.size(), FResident{ Block("Kilnside_Halcyon"), true });
	}

	// One seller, the regulars and the crew, on one clock. How long they take to answer a knock
	// is up to Wait(Customer, Minute).
	struct FStreet
	{
		EconomySim::FEconomy Economy;
		FRivals Rivals;
		FResidents Residents = Neighbors();
		EconomySim::FEvents Said;
		FEvents Happened;
		std::vector<std::pair<int, FMinute>> Doors; // orders to open for, and when

		explicit FStreet(std::uint64_t Seed)
		{
			Economy = EconomySim::NewEconomy(Selling().Setup, At(1, 7), Seed, Said);
			Rivals = NewRivals(Stage3(), Seed, At(1, 7));
		}

		void Hear(const EconomySim::FEvents& New)
		{
			FEvents Now;
			HearSales(Rivals, Stage3(), Economy, Selling().Setup, Residents, New, Now);
			AdvanceTo(Rivals, Stage3(), LookAround(Economy, Selling().Setup, Residents, 1), Economy.Minute, Now);
			TellRegulars(Economy, Selling().Setup, Now);
			Happened.insert(Happened.end(), Now.begin(), Now.end());
			Said.insert(Said.end(), New.begin(), New.end());
		}

		void PlayUntil(FMinute End, const std::function<int(int, FMinute)>& Wait, PlantSim::EGrade Grade = PlantSim::EGrade::Good)
		{
			const EconomySim::FSetup& Setup = Selling().Setup;
			while (Economy.Minute < End)
			{
				EconomySim::FEvents New;
				EconomySim::AdvanceTo(Economy, Setup, Economy.Minute + 5, New);
				const EconomySim::FEvents Heard = New;
				for (const EconomySim::FEvent& Event : Heard)
				{
					if (Event.Type == EconomySim::EEventType::OrderTexted)
					{
						EconomySim::AnswerOrder(Economy, Setup, Event.OrderId, true, New);
					}
					else if (Event.Type == EconomySim::EEventType::VisitorArrived)
					{
						Doors.push_back({ Event.OrderId, Event.Minute + Wait(Event.Customer, Event.Minute) });
					}
				}
				for (auto Door = Doors.begin(); Door != Doors.end();)
				{
					if (Door->second > Economy.Minute)
					{
						++Door;
						continue;
					}
					const int Id = Door->first;
					Door = Doors.erase(Door);
					const auto Order = std::find_if(Economy.Orders.begin(), Economy.Orders.end(), [Id](const EconomySim::FOrder& Each) { return Each.Id == Id; });
					if (Order == Economy.Orders.end() || !EconomySim::AnswerDoor(Economy, Setup, Id, New))
					{
						continue;
					}
					EconomySim::FBag Bag;
					Bag.Grams = Setup.PackageSizes[static_cast<std::size_t>(Order->Package)].Grams;
					Bag.Grade = Grade;
					if (EconomySim::OfferBag(Economy, Setup, Id, Bag, New) == EconomySim::EOfferResult::Haggling)
					{
						EconomySim::AnswerHaggle(Economy, Setup, Id, EconomySim::EHaggleAnswer::MeetInMiddle, New);
					}
				}
				Hear(New);
			}
		}
	};

	int CountSaid(const EconomySim::FEvents& Events, EconomySim::EEventType Type, int Customer, FMinute From)
	{
		return static_cast<int>(std::count_if(Events.begin(), Events.end(), [&](const EconomySim::FEvent& Event)
		{
			return Event.Type == Type && Event.Customer == Customer && Event.Minute >= From;
		}));
	}
}

SIM_TEST("on the street: a door that opens late twice sends that regular to the crew, their texts stop, and they start again")
{
	const EconomySim::FSetup& Setup = Selling().Setup;
	EXPECT_TRUE(Selling().Problems.empty(), "the selling tables load");
	const int Kai = Selling().CustomerIndex("Kai");
	const int Lenny = Selling().CustomerIndex("Lenny");
	int Left = 0;
	int Back = 0;
	for (int Game = 0; Game < 12; ++Game)
	{
		FStreet Street(SeedFor(Game));
		FMinute LeftAt = 0;
		// Kai waits long at the door until they've had enough. Everybody else gets a quick one, and so do they afterwards.
		Street.PlayUntil(At(75), [&](int Customer, FMinute Minute)
		{
			const FTie* const Tie = FindTie(Street.Rivals, Kai);
			LeftAt = LeftAt == 0 && Tie != nullptr && Tie->bAway ? Minute : LeftAt;
			return Customer == Kai && LeftAt == 0 ? Setup.Trust.Rules.OnTimeMinutes + 10 : 0;
		});
		const FEvent* const Goodbye = First(Street.Happened, EEvent::RegularLeft);
		if (Goodbye == nullptr)
		{
			continue; // somebody whose visits came too far apart
		}
		++Left;
		EXPECT_TRUE(Goodbye->Customer == Kai && !Goodbye->bByThem, "it was Kai, and nobody else");
		const FEvent* const Warned = First(Street.Happened, EEvent::RegularWarned);
		EXPECT_TRUE(Warned && Warned->Customer == Kai && Warned->Minute < Goodbye->Minute, "after saying so once");
		const FEvent* const Return = First(Street.Happened, EEvent::RegularBack);
		const FMinute Until = Return != nullptr ? Return->Minute : At(75);
		int Texts = 0;
		for (const EconomySim::FEvent& Event : Street.Said)
		{
			Texts += Event.Type == EconomySim::EEventType::OrderTexted && Event.Customer == Kai && Event.Minute > Goodbye->Minute + 5 && Event.Minute < Until ? 1 : 0;
		}
		EXPECT_TRUE(Texts == 0, "while they buy from the crew they don't text");
		if (Return != nullptr)
		{
			++Back;
			EXPECT_TRUE(Return->Minute - Goodbye->Minute >= 13 * MinutesPerDay, "they stay away two weeks");
			EXPECT_TRUE(At(75) - Until < 21 * MinutesPerDay || CountSaid(Street.Said, EconomySim::EEventType::OrderTexted, Kai, Until) > 0, "and then they text again");
		}
		EXPECT_TRUE(CountSaid(Street.Said, EconomySim::EEventType::OrderTexted, Lenny, Goodbye->Minute) > 0, "Lenny texts all along");
	}
	EXPECT_TRUE(Left >= 8 && Back >= 6, "Kai left in " + std::to_string(Left) + " of 12 games and came back in " + std::to_string(Back));
}

SIM_TEST("on the street: two bad weeks with everybody never cost you your customers for good")
{
	const EconomySim::FSetup& Setup = Selling().Setup;
	constexpr int Better = 15; // the day they start turning up on time
	constexpr int Later = 120;
	for (int Game = 0; Game < 6; ++Game)
	{
		FStreet Street(SeedFor(Game));
		Street.PlayUntil(At(Better + Later), [&](int, FMinute Minute) { return Minute < At(Better) ? Setup.Trust.Rules.OnTimeMinutes + 10 : 0; });
		int Left = 0;
		int Away = 0;
		for (const FEvent& Event : Street.Happened)
		{
			Left += Event.Type == EEvent::RegularLeft ? 1 : 0;
		}
		for (const FTie& Tie : Street.Rivals.Ties)
		{
			Away += Tie.bAway ? 1 : 0;
		}
		const auto Sales = std::count_if(Street.Said.begin(), Street.Said.end(), [](const EconomySim::FEvent& Event)
		{
			return Event.Type == EconomySim::EEventType::SaleCompleted && Event.Minute > At(Better + Later - 30);
		});
		EXPECT_TRUE(Left > 0 && Away == 0 && Sales > 0, "everybody who left tried again, and somebody buys: " + std::to_string(Left) + " left, " + std::to_string(Away)
			+ " away, " + std::to_string(Sales) + " sales in the last month");
	}
}

SIM_TEST("on the street: after loading, regulars stay away for a crew that is there and for nobody else")
{
	const EconomySim::FSetup& Setup = Selling().Setup;
	FStreet Street(3);
	FRivals& Rivals = Street.Rivals;
	FTie Gone;
	Gone.Customer = 1;
	Gone.bAway = true;
	Rivals.Ties = { Gone };
	EconomySim::SetElsewhere(Street.Economy, Setup, 0, true); // a flag nobody holds
	EXPECT_TRUE(MatchRegulars(Street.Economy, Setup, Rivals) == 2 && !Street.Economy.Regulars[0].bElsewhere && Street.Economy.Regulars[1].bElsewhere, "each one buys where the crew says");
	EXPECT_TRUE(MatchRegulars(Street.Economy, Setup, Rivals) == 0, "and doing it again changes nothing");
	const FRivals None = NewRivals(FData(), 3, 0);
	EXPECT_TRUE(MatchRegulars(Street.Economy, Setup, None) == 1 && !Street.Economy.Regulars[1].bElsewhere, "with no crew everybody texts you");
}

SIM_TEST("on the street: what regulars pay is your turf at home, at the price they paid")
{
	FStreet Street(3);
	Street.PlayUntil(At(15), [](int, FMinute) { return 0; });
	FCents Paid = 0;
	int Sales = 0;
	const FMinute From = At(1);
	for (const EconomySim::FEvent& Event : Street.Said)
	{
		if (Event.Type == EconomySim::EEventType::SaleCompleted && Event.Minute >= From)
		{
			Paid += Event.Amount;
			++Sales;
		}
	}
	const FBlock* const Home = FindBlock(Street.Rivals, Block("Kilnside_Halcyon"));
	FCents Counted = Home->SoldToday;
	for (const FCents Day : Home->Sold)
	{
		Counted += Day;
	}
	EXPECT_TRUE(Sales > 5 && Counted == Paid, "every sale is in the window: " + std::to_string(Counted) + " of " + std::to_string(Paid));
	EXPECT_TRUE(SalesShare(Street.Rivals, Stage3(), Block("Kilnside_Halcyon")) > 0.f && SalesShare(Street.Rivals, Stage3(), Block("Calder_Market")) <= 0.f, "at home and nowhere else");
	EXPECT_TRUE(Street.Rivals.Price > 0.5f && Street.Rivals.Price < 1.5f, "near the going rate: " + SimTest::Num(Street.Rivals.Price));
	EXPECT_TRUE(Street.Rivals.Reliability > 0.9f, "and always there: " + SimTest::Num(Street.Rivals.Reliability));

	// Lives elsewhere, or a table the game never filled in.
	FRivals Rivals = Fresh();
	FEvents Events;
	HearSales(Rivals, Stage3(), Street.Economy, Selling().Setup, FResidents(), Street.Said, Events);
	EXPECT_TRUE(Words(Rivals) == Words(Fresh()) && Events.empty(), "a customer from another neighborhood changes nothing here");
	HearSales(Rivals, FData(), Street.Economy, Selling().Setup, Neighbors(), Street.Said, Events);
	EXPECT_TRUE(Words(Rivals) == Words(Fresh()), "and with no crew nobody listens");
}

SIM_TEST("on the street: a bigger bag at its share of the price isn't undercutting, nor is a smaller one in its place")
{
	const EconomySim::FSetup Setup = SimTest::WhoBuyBigger(Selling().Setup, Root() + "/Data", 15);
	EconomySim::FEvents Ignored;
	EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup, At(20), 5, Ignored);
	const auto SizeOf = [&Setup](const char* Name)
	{
		return static_cast<int>(std::find_if(Setup.PackageSizes.begin(), Setup.PackageSizes.end(), [Name](const EconomySim::FPackageSize& Size) { return Size.Name == Name; })
			- Setup.PackageSizes.begin());
	};
	const auto PriceAfter = [&](const char* Sold, const char* Asked)
	{
		EconomySim::FEvent Sale;
		Sale.Type = EconomySim::EEventType::SaleCompleted;
		Sale.Minute = At(20);
		Sale.Customer = 0; // Lenny, who usually takes a quarter
		Sale.Package = SizeOf(Sold);
		Sale.AskedPackage = Asked == nullptr ? -1 : SizeOf(Asked);
		const double Share = static_cast<double>(EconomySim::PriceShareFor(Setup, 0, Asked == nullptr ? Sale.Package : Sale.AskedPackage, 20));
		Sale.Grams = Setup.PackageSizes[static_cast<size_t>(Sale.Package)].Grams;
		Sale.Amount = EconomySim::BagPrice(static_cast<FCents>(std::llround(900.0 * Share)), Sale.Grams);
		Economy.Regulars[0].LastGrade = PlantSim::EGrade::Good;
		FRivals Rivals = NewRivals(Stage3(), 3, At(20));
		FEvents Events;
		HearSales(Rivals, Stage3(), Economy, Setup, Neighbors(), { Sale }, Events);
		return Rivals.Price;
	};
	const float Usual = PriceAfter("Quarter", nullptr);
	for (const auto& [Sold, Asked] : std::vector<std::pair<const char*, const char*>>{ { "Half", nullptr }, { "Ounce", nullptr }, { "Half", "Ounce" }, { "Quarter", "Ounce" }, { "Quarter", "Half" } })
	{
		EXPECT_TRUE(std::fabs(PriceAfter(Sold, Asked) - Usual) < 0.03f, std::string(Sold) + (Asked == nullptr ? "" : std::string(" in place of ") + Asked)
			+ " looks as dear as a quarter: " + SimTest::Num(PriceAfter(Sold, Asked)) + " against " + SimTest::Num(Usual));
	}
}

SIM_TEST("on the street: the crew sees the regulars who buy from you, and never an undercover officer or a stranger")
{
	const EconomySim::FSetup& Setup = Selling().Setup;
	EconomySim::FEvents Ignored;
	EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup, At(1, 7), 5, Ignored);
	EXPECT_TRUE(LookAround(Economy, Setup, Neighbors(), 1).Regulars.empty(), "on the first morning nobody has bought yet");
	int Undercover = -1;
	for (std::size_t Index = 0; Index < Economy.Regulars.size(); ++Index)
	{
		Economy.Regulars[Index].bHasBought = true;
		Economy.Regulars[Index].bIntroduced = true;
		Economy.Regulars[Index].Trust = 60.0;
		Undercover = Setup.Customers[Index].bUndercover ? static_cast<int>(Index) : Undercover;
	}
	const std::size_t Everyone = Economy.Regulars.size();
	const auto Seen = [&](const FResidents& Residents) { return LookAround(Economy, Setup, Residents, 3); };
	const FAround Around = Seen(Neighbors());
	EXPECT_TRUE(Undercover >= 0 && Around.PlayersOnline == 3 && Around.Regulars.size() == Everyone - 1, "everybody but the officer");
	for (const FRegular& Regular : Around.Regulars)
	{
		EXPECT_TRUE(Regular.Customer != Undercover && std::fabs(Regular.Trust - 60.f) < 0.001f && std::fabs(Regular.Friends - Setup.Customers[static_cast<std::size_t>(Regular.Customer)].ReferralChancePerWeek) < 0.001f,
			"with their trust and the people they know");
	}
	Economy.Regulars[0].bElsewhere = true;
	Economy.Regulars[1].Trust = 0.0;
	EXPECT_TRUE(Seen(Neighbors()).Regulars.size() == Everyone - 3, "not somebody who left, or who stopped texting by themselves");
	FResidents Few = Neighbors();
	Few[2].bNamed = false;
	Few.resize(3);
	EXPECT_TRUE(Seen(Few).Regulars.empty(), "nor somebody you don't know by name, or who lives somewhere else");
}

SIM_TEST("on the street: a regular who left plans no orders, and one you've already heard from still comes")
{
	const EconomySim::FSetup& Setup = Selling().Setup;
	const int Lenny = Selling().CustomerIndex("Lenny");
	EconomySim::FEvents Events;
	EconomySim::FEconomy Economy = EconomySim::NewEconomy(Setup, At(1, 7), 11, Events);
	Economy.Cash = 10000000; // the rent isn't what this is about
	EXPECT_TRUE(EconomySim::SetElsewhere(Economy, Setup, Lenny, true) && !EconomySim::SetElsewhere(Economy, Setup, Lenny, true), "it changes once");
	EXPECT_TRUE(!EconomySim::SetElsewhere(Economy, Setup, 99, true) && !EconomySim::SetElsewhere(Economy, Setup, -1, true), "and only for a customer");
	EconomySim::AdvanceTo(Economy, Setup, At(22), Events);
	EXPECT_TRUE(CountSaid(Events, EconomySim::EEventType::OrderTexted, Lenny, 0) == 0, "three weeks without a text");
	EXPECT_TRUE(EconomySim::SetElsewhere(Economy, Setup, Lenny, false), "and back");
	EconomySim::AdvanceTo(Economy, Setup, At(43), Events);
	EXPECT_TRUE(CountSaid(Events, EconomySim::EEventType::OrderTexted, Lenny, At(22)) > 0, "three weeks with some");

	const SimTest::FEconomyData First = SimTest::LoadEconomyData(Root() + "/Data", "VersionOne");
	EconomySim::FEconomy Forgetful = EconomySim::NewEconomy(First.Setup, At(1, 7), 11, Events);
	EXPECT_TRUE(!EconomySim::SetElsewhere(Forgetful, First.Setup, 0, true), "in version one there is nobody else to buy from");
}

SIM_TEST("on the street: a word with the landlord puts up the same inspection notice heat does, and only one")
{
	const SimTest::FHeatDataLoad Later = SimTest::LoadHeatData(Root() + "/Data", "FullDemo");
	EXPECT_TRUE(Later.Problems.empty(), "the heat tables load");
	HeatSim::FHeat Home = HeatSim::NewHeat(Later.Data, 5);
	FEvent Word;
	Word.Type = EEvent::MoveMade;
	Word.Move = EMove::SpreadWord;
	EXPECT_TRUE(!TellLandlord(Home, Later.Data, { Word }) && !TellLandlord(Home, Later.Data, {}) && HeatSim::InspectionDay(Home) == 0, "a story isn't the landlord's business");
	Word.Move = EMove::LandlordWord;
	EXPECT_TRUE(TellLandlord(Home, Later.Data, { Word }) && HeatSim::InspectionDay(Home) == HeatSim::DayOf(Home.Minute) + Later.Data.Responses.InspectionDelayDays,
		"the notice is dated as many days out as any other");
	const FMinute When = Home.InspectionAtMinute;
	EXPECT_TRUE(!TellLandlord(Home, Later.Data, { Word }) && Home.InspectionAtMinute == When, "a second word changes nothing");
	HeatSim::FHeat FirstVersion = HeatSim::NewHeat(HeatSim::FData(), 5);
	EXPECT_TRUE(!TellLandlord(FirstVersion, HeatSim::FData(), { Word }) && HeatSim::InspectionDay(FirstVersion) == 0, "and where there are no inspections there is none to order");
}

SIM_TEST("on the street: what a regular remembers of a visit says how it went, and a price says nothing")
{
	std::set<EVisit> Said;
	for (int Index = 0; Index < EconomySim::TrustEventCount; ++Index)
	{
		EVisit How = EVisit::Count;
		const bool bSays = VisitFrom(static_cast<EconomySim::ETrustEvent>(Index), How);
		EXPECT_TRUE(bSays == (How != EVisit::Count), "it says something, or leaves it alone");
		Said.insert(How);
	}
	EXPECT_TRUE(Said == std::set<EVisit>({ EVisit::Good, EVisit::Late, EVisit::Light, EVisit::Missed, EVisit::Count }), "every way a visit can go but a no, which comes from the order itself");
	EVisit How = EVisit::Count;
	EXPECT_TRUE(!VisitFrom(EconomySim::ETrustEvent::PriceAboveUsual, How) && !VisitFrom(EconomySim::ETrustEvent::OnTime, How), "being on time is what the bag is for");
}

// ---------------------------------------------------------------------------
// The cheating neighbor (bug hunt, 23 December 2026)

SIM_TEST("a deal signed to call a move off and broken straight away calls nothing off")
{
	const FData Data = Always(EMove::LandlordWord);
	FCents Cost = 0;
	FEvents Events;
	FRivals Rivals = WarnedAndReady(Data);
	AdvanceTo(Rivals, Data, FAround(), At(1, Noon), Events);
	EXPECT_TRUE(Rivals.Pending.Move == EMove::LandlordWord, "a word with the landlord is coming");
	const FMinute Lands = Rivals.Pending.At;

	// Signed and broken the same minute: the trick that used to cancel every move they made.
	FRivals Cheat = Rivals;
	Events.clear();
	EXPECT_TRUE(SignDeal(Cheat, Data, 1, 1, Cost, Events) == EResult::Done, "they sign");
	EXPECT_TRUE(BreakDeal(Cheat, Data, Events) == EResult::Done, "and you break it the same minute");
	EXPECT_TRUE(Cheat.Pending.Move == EMove::LandlordWord && Cheat.Pending.At == Lands, "what they had planned is back on, at its hour");
	AdvanceTo(Cheat, Data, FAround(), Lands, Events);
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 1, "and it lands");

	// Put aside by a deal until after its hour, it lands as soon as you break the deal, and
	// there is no signing a second time to stop it.
	FRivals Late = Rivals;
	Events.clear();
	SignDeal(Late, Data, 1, 1, Cost, Events);
	AdvanceTo(Late, Data, FAround(), Lands + 3 * MinutesPerDay, Events);
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 0 && Late.Deal.bOn, "while the deal holds, nobody talks to the landlord");
	BreakDeal(Late, Data, Events);
	EXPECT_TRUE(SignDeal(Late, Data, 1, 1, Cost, Events) == EResult::NotNow && !Late.Deal.bOn, "too late to talk: they're on their way");
	AdvanceTo(Late, Data, FAround(), Late.Minute, Events);
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 1, "it lands at once");

	// Kept to its end, the deal does what it says: what they had planned is forgotten.
	FRivals Kept = Rivals;
	Events.clear();
	SignDeal(Kept, Data, 1, 1, Cost, Events);
	RenewDeal(Kept, Data, false);
	for (int Day = 2; Day <= 40 && Kept.Deal.bOn; ++Day)
	{
		Kept.Grudge = std::max(Kept.Grudge, 60.f); // still angry, so it doesn't just blow over
		AdvanceTo(Kept, Data, FAround(), At(Day, Noon), Events);
	}
	EXPECT_TRUE(!Kept.Deal.bOn && CountOf(Events, EEvent::DealEnded) == 1, "the deal runs out");
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 0 && (Kept.Pending.Move == EMove::Count || Kept.Pending.At > Kept.Minute),
		"and nothing lands: anything planned now is new, with its own warning");

	// Kept for a whole term and running on, which is what a deal does unless you say otherwise, it is forgotten
	// just the same: breaking the deal months later doesn't bring a move nobody was warned of.
	FRivals Renewed = Rivals;
	Events.clear();
	SignDeal(Renewed, Data, 1, 1, Cost, Events);
	const int Term = Renewed.Deal.DaysLeft;
	for (int Day = 2; Day <= Term + 3; ++Day)
	{
		Renewed.Grudge = 100.f; // as angry as they get, so nothing blows over by itself
		AdvanceTo(Renewed, Data, FAround(), At(Day, Noon), Events);
	}
	EXPECT_TRUE(Renewed.Deal.bOn && CountOf(Events, EEvent::DealEnded) == 0 && CountOf(Events, EEvent::MoveMade) == 0, "the deal runs on into its second term");
	EXPECT_TRUE(Renewed.Pending.Move == EMove::Count, "and a whole term kept is a move forgotten");
	Events.clear();
	BreakDeal(Renewed, Data, Events);
	AdvanceTo(Renewed, Data, FAround(), Renewed.Minute, Events);
	EXPECT_TRUE(CountOf(Events, EEvent::MoveMade) == 0, "so breaking it later brings no move without its warning");
}

SIM_TEST("signing and breaking a deal at every sign, for twelve weeks, stops none of their moves")
{
	const FData Data = Always(EMove::LandlordWord);
	const auto Play = [&Data](bool bCheat, int& OutSigns, int& OutMoves, int& OutDeals)
	{
		FRivals Rivals = WarnedAndReady(Data);
		FEvents Events;
		FCents Cost = 0;
		FCents Paid = 0;
		for (int Hour = 8; Hour < 84 * 24; ++Hour)
		{
			AdvanceTo(Rivals, Data, FAround(), At(1, Hour), Events);
			Rivals.Grudge = std::max(Rivals.Grudge, 60.f); // they stay angry, so they keep coming
			if (bCheat && Rivals.Pending.Move != EMove::Count && !Rivals.Deal.bOn && SignDeal(Rivals, Data, 1, 1, Cost, Events) == EResult::Done)
			{
				Paid += Cost;
				BreakDeal(Rivals, Data, Events);
			}
		}
		OutSigns = CountOf(Events, EEvent::SignShown);
		OutMoves = CountOf(Events, EEvent::MoveMade);
		OutDeals = CountOf(Events, EEvent::DealSigned);
		return Paid;
	};
	int Signs = 0;
	int Moves = 0;
	int Deals = 0;
	Play(false, Signs, Moves, Deals);
	EXPECT_TRUE(Signs >= 3 && Moves >= Signs - 1 && Deals == 0, "left alone, they make their moves: " + std::to_string(Moves) + " of " + std::to_string(Signs));
	int CheatSigns = 0;
	int CheatMoves = 0;
	int CheatDeals = 0;
	const FCents Paid = Play(true, CheatSigns, CheatMoves, CheatDeals);
	EXPECT_TRUE(CheatDeals >= 3 && Paid == 0, "the trick costs nothing, and they sign every time: " + std::to_string(CheatDeals));
	EXPECT_TRUE(CheatMoves >= CheatSigns - 1 && CheatMoves >= Moves - 1,
		"and every move still lands: " + std::to_string(CheatMoves) + " of " + std::to_string(CheatSigns) + " signs, against " + std::to_string(Moves) + " left alone");
}

SIM_TEST("rivals: what you do never changes what the crew rolls, and the crew's days never change your luck")
{
	const FData& Data = Stage3();
	const auto Planned = [](const FEvents& Events)
	{
		std::string Text;
		for (const FEvent& Event : Events)
		{
			if (Event.Type == EEvent::SignShown)
			{
				Text += std::to_string(Event.Minute) + " ";
			}
		}
		return Text;
	};
	int Moved = 0;
	int Changed = 0;
	int Signs = 0;
	int Traced = 0;
	for (int Game = 0; Game < 60; ++Game)
	{
		FRivals Rivals = Fresh(Data, SeedFor(Game));
		Rivals.Step = Data.Crew.MaxStep;
		Rivals.Grudge = 90.f;
		FRivals Told = Rivals;
		FCents Cost = 0;
		FEvents Events;
		EXPECT_TRUE(MakeMove(Told, Data, EMove::SpreadWord, -1, Cost, Events) == EResult::Done, "you spread a story");
		FEvents Quiet;
		FEvents Loud;
		AdvanceTo(Rivals, Data, FAround(), At(2, Noon), Quiet);
		AdvanceTo(Told, Data, FAround(), At(2, Noon), Loud);
		Signs += Planned(Quiet).empty() ? 0 : 1;
		Moved += Planned(Quiet) == Planned(Loud) ? 0 : 1;

		FRivals Now = Fresh(Data, SeedFor(Game));
		Now.Step = Data.Crew.MaxStep;
		Now.Grudge = 90.f; // something for the crew to roll about
		FRivals Later = Now;
		FEvents Days;
		AdvanceTo(Later, Data, FAround(), At(4, Noon), Days);
		Later.Step = Data.Crew.MaxStep;
		FEvents One;
		FEvents Two;
		const EResult First = MakeMove(Now, Data, EMove::SpreadWord, -1, Cost, One);
		const EResult Second = MakeMove(Later, Data, EMove::SpreadWord, -1, Cost, Two);
		EXPECT_TRUE(First == EResult::Done && Second == EResult::Done, "you can spread a story on either day");
		Traced += CountOf(One, EEvent::Traced);
		Changed += CountOf(One, EEvent::Traced) == CountOf(Two, EEvent::Traced) ? 0 : 1;
	}
	EXPECT_TRUE(Signs > 0 && Traced > 0, "both rolls happened: " + std::to_string(Signs) + " signs, " + std::to_string(Traced) + " traced");
	EXPECT_TRUE(Moved == 0, "a story moved the crew's plans in " + std::to_string(Moved) + " of 60 games");
	EXPECT_TRUE(Changed == 0, "waiting changed who found out in " + std::to_string(Changed) + " of 60 games");
}

SIM_TEST("rivals: a save from before there were two rows of dice opens the same every time, and saving mid-run changes nothing")
{
	const FData& Data = Stage3();
	const SaveSim::FRivalNames Names = { RivalLoad().BlockNames, {} };
	FRivals Rivals = Fresh(Data, 11);
	Rivals.Step = Data.Crew.MaxStep;
	Rivals.Grudge = 90.f;
	FCents Cost = 0;
	FEvents Events;
	MakeMove(Rivals, Data, EMove::SpreadWord, -1, Cost, Events); // your row has moved on from where it started
	AdvanceTo(Rivals, Data, FAround(), At(3, Noon), Events);

	std::string Problem;
	const SaveSim::FSection Saved = SaveSim::WriteRivals(Rivals, Names);
	FRivals Reloaded;
	EXPECT_TRUE(SaveSim::ReadRivals(Saved, Names, Reloaded, Problem), "it loads: " + Problem);
	EXPECT_TRUE(Reloaded.PlayerRandomState == Rivals.PlayerRandomState, "with your dice where you left them");

	SaveSim::FSection Old = Saved;
	Old.Payload = SimTest::WithoutField(Saved.Payload, { 29 });
	EXPECT_TRUE(Old.Payload.size() < Saved.Payload.size(), "an old save has no second row");
	FRivals One;
	FRivals Two;
	Two.PlayerRandomState = 123;
	EXPECT_TRUE(SaveSim::ReadRivals(Old, Names, One, Problem) && SaveSim::ReadRivals(Old, Names, Two, Problem), "it opens: " + Problem);
	EXPECT_TRUE(One.RandomState == Rivals.RandomState && One.PlayerRandomState == Two.PlayerRandomState && One.PlayerRandomState == FirstPlayerDice(One.RandomState),
		"the second row comes from the saved one, the same every load");

	FRivals Unbroken = Rivals;
	std::string Ends[2];
	int Number = 0;
	for (FRivals* Each : { &Unbroken, &Reloaded })
	{
		FEvents Later;
		for (int Day = 4; Day <= 40; ++Day)
		{
			SellShare(*Each, Data, 0.3);
			AdvanceTo(*Each, Data, FAround(), At(Day, Noon), Later);
			MakeMove(*Each, Data, EMove::SpreadWord, -1, Cost, Later);
			NewcomerPicksYou(*Each, Data, 0);
		}
		Ends[Number] = std::to_string(Each->RandomState) + " " + std::to_string(Each->PlayerRandomState) + " ";
		for (const FEvent& Event : Later)
		{
			Ends[Number] += std::to_string(static_cast<int>(Event.Type)) + "@" + std::to_string(Event.Minute) + " ";
		}
		++Number;
	}
	EXPECT_TRUE(Ends[0] == Ends[1], "saved and loaded mid-run, it ends the same as an unbroken one");
}

SIM_TEST("rivals: a newcomer and a story don't share a roll, and only the days move the crew's row")
{
	const FData& Data = Stage3();
	int Changed = 0;
	int Traced = 0;
	for (int Game = 0; Game < 200; ++Game)
	{
		FRivals Rivals = Fresh(Data, SeedFor(Game));
		Rivals.Step = EStep::Warning; // the first step at which you have a story to tell
		FRivals Met = Rivals;
		NewcomerPicksYou(Met, Data, 0);
		FCents Cost = 0;
		FEvents Events;
		FEvents Other;
		const std::uint64_t Luck = Rivals.PlayerRandomState;
		MakeMove(Rivals, Data, EMove::SpreadWord, 0, Cost, Events);
		MakeMove(Met, Data, EMove::SpreadWord, 0, Cost, Other);
		EXPECT_TRUE(Rivals.PlayerRandomState == Luck, "a move leaves the newcomers' row alone");
		Changed += Events.size() == Other.size() ? 0 : 1;
		Traced += static_cast<int>(std::count_if(Events.begin(), Events.end(), [](const FEvent& Event) { return Event.Type == EEvent::Traced; }));
	}
	EXPECT_TRUE(Changed == 0, "a newcomer first changed whether the story was traced in " + std::to_string(Changed) + " of 200 games");
	EXPECT_GT(Traced, 0, "some stories are traced, or this shows nothing");

	FRivals Rivals = Fresh(Data, 5);
	const std::uint64_t Start = Rivals.RandomState;
	const int Day = Rivals.DecidedDay;
	FEvents Events;
	NewcomerPicksYou(Rivals, Data, 0);
	AdvanceTo(Rivals, Data, FAround(), LaunderingSim::StartOfDay(8) + 720, Events);
	NewcomerPicksYou(Rivals, Data, 0);
	EXPECT_TRUE(Rivals.RandomState == Start + static_cast<std::uint64_t>(Rivals.DecidedDay - Day) * 0x9E3779B97F4A7C15ull, "only the days move the crew's row");
}
