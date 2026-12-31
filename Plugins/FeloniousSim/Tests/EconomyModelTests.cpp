// Automated tests for the selling and money model. They read the real data
// tables in Data/, so they also check that the tuned numbers still make a
// playable first week. Run them with: bash Tools/test-sim.sh
//
// Like the plant tests, most compare situations (a fair price against a silly
// one, a full bag against a light one) rather than exact amounts, so retuning a
// table only breaks a test if the rules stop making sense.

#include "DoorWatch.h"
#include "EconomyData.h"
#include "Core/PresetRows.h"
#include "PlantData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"
#include "Saving/EconomySaveSections.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <limits>
#include <map>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

using namespace EconomySim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FEconomyData& Data()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne");
		return Loaded;
	}

	const FSetup& Setup()
	{
		return Data().Setup;
	}

	const SimTest::FPlantData& PlantData()
	{
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(RepoRoot() + "/Data/Growing");
		return Loaded;
	}

	int Customer(const char* Name)
	{
		const int Index = Data().CustomerIndex(Name);
		EXPECT_TRUE(Index >= 0, std::string("customer row missing: ") + Name);
		return Index;
	}

	const FCustomer& CustomerRow(const char* Name)
	{
		static const FCustomer Missing{};
		const int Index = Customer(Name);
		return Index >= 0 ? Setup().Customers[static_cast<size_t>(Index)] : Missing;
	}

	float UsualGrams(int CustomerIndex)
	{
		return Setup().PackageSizes[static_cast<size_t>(Setup().Customers[static_cast<size_t>(CustomerIndex)].UsualOrder)].Grams;
	}

	FCents Dollars(double Amount)
	{
		return static_cast<FCents>(std::llround(Amount * 100.0));
	}

	std::string Money(FCents Cents)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "$%.2f", static_cast<double>(Cents) / 100.0);
		return Buffer;
	}

	FMinute At(int Day, int Hour, int Minute = 0)
	{
		return StartOfDay(Day) + Hour * MinutesPerHour + Minute;
	}

	FMinute RunStart()
	{
		return At(1, Setup().Rules.WakeUpHour);
	}

	FEconomy Fresh(std::uint64_t Seed = 1)
	{
		FEvents Ignored;
		return NewEconomy(Setup(), RunStart(), Seed, Ignored);
	}

	// A fresh economy with one customer already knocking, for the door tests.
	FEconomy WithCustomerAtDoor(int CustomerIndex, FCents PricePerGram, std::uint64_t Seed, int& OutOrderId)
	{
		FEconomy Economy = Fresh(Seed);
		Economy.Orders.clear();
		SetPricePerGram(Economy, Setup(), PricePerGram);
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = CustomerIndex;
		Order.Package = Setup().Customers[static_cast<size_t>(CustomerIndex)].UsualOrder;
		Order.Status = EOrderStatus::AtDoor;
		Order.VisitMinute = Economy.Minute;
		Order.LeaveMinute = Economy.Minute + Setup().Rules.DoorWaitMinutes;
		Economy.Orders.push_back(Order);
		OutOrderId = Order.Id;
		return Economy;
	}

	FBag Bag(float Grams)
	{
		FBag Out;
		Out.Grams = Grams;
		return Out;
	}

	std::vector<FEvent> OfType(const FEvents& Events, EEventType Type)
	{
		std::vector<FEvent> Out;
		for (const FEvent& Event : Events)
		{
			if (Event.Type == Type)
			{
				Out.push_back(Event);
			}
		}
		return Out;
	}

	bool SameEvents(const FEvents& A, const FEvents& B)
	{
		if (A.size() != B.size())
		{
			return false;
		}
		for (size_t Index = 0; Index < A.size(); ++Index)
		{
			const FEvent& X = A[Index];
			const FEvent& Y = B[Index];
			if (X.Type != Y.Type || X.Minute != Y.Minute || X.OrderId != Y.OrderId || X.Customer != Y.Customer
				|| X.Amount != Y.Amount || X.VisitMinute != Y.VisitMinute || X.Line != Y.Line || X.BagLine != Y.BagLine)
			{
				return false;
			}
		}
		return true;
	}

	std::string ReadFile(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}

	// -----------------------------------------------------------------------
	// A scripted player for whole-week runs: sleeps from NightStartHour to
	// WakeUpHour, accepts an order only when there's product to fill it, bags
	// the exact weight and answers every haggle the same way.

	struct FSeller
	{
		float Stock = 0.f;                // grams on hand and not promised
		std::map<int, float> Promised;    // order id to grams set aside
		EHaggleAnswer HaggleAnswer = EHaggleAnswer::MeetInMiddle;
		float BagError = 0.f;             // grams added to every bag (negative: light bags)
		int Sales = 0;
		float GramsSold = 0.f;
		FMinute FirstSaleMinute = -1;
	};

	// Answers what just happened. Returns the new events that the answers caused (sales, walk-outs).
	FEvents React(FEconomy& Economy, FSeller& Seller, const FEvents& Events)
	{
		FEvents Queue = Events;
		for (size_t Next = 0; Next < Queue.size(); ++Next)
		{
			const FEvent Event = Queue[Next];
			FEvents More;
			switch (Event.Type)
			{
			case EEventType::OrderTexted:
			{
				const float Grams = Setup().PackageSizes[static_cast<size_t>(Event.Package)].Grams;
				const bool bCanFill = Seller.Stock >= Grams;
				if (bCanFill)
				{
					Seller.Stock -= Grams;
					Seller.Promised[Event.OrderId] = Grams;
				}
				AnswerOrder(Economy, Setup(), Event.OrderId, bCanFill, More);
				break;
			}
			case EEventType::VisitorArrived:
			{
				const auto Found = Seller.Promised.find(Event.OrderId);
				if (Found == Seller.Promised.end())
				{
					SendAway(Economy, Setup(), Event.OrderId, More);
					break;
				}
				const EOfferResult Result = OfferBag(Economy, Setup(), Event.OrderId, Bag(Found->second + Seller.BagError), More);
				if (Result == EOfferResult::Haggling)
				{
					AnswerHaggle(Economy, Setup(), Event.OrderId, Seller.HaggleAnswer, More);
				}
				break;
			}
			case EEventType::SaleCompleted:
				Seller.Promised.erase(Event.OrderId);
				Seller.Sales += 1;
				Seller.GramsSold += Event.Grams;
				if (Seller.FirstSaleMinute < 0)
				{
					Seller.FirstSaleMinute = Event.Minute;
				}
				break;
			case EEventType::WalkedAway:
			case EEventType::VisitorLeft:
			case EEventType::OrderExpired:
			{
				const auto Found = Seller.Promised.find(Event.OrderId);
				if (Found != Seller.Promised.end())
				{
					Seller.Stock += Found->second;
					Seller.Promised.erase(Found);
				}
				break;
			}
			default:
				break;
			}
			Queue.insert(Queue.end(), More.begin(), More.end());
		}
		return FEvents(Queue.begin() + static_cast<std::ptrdiff_t>(Events.size()), Queue.end());
	}

	// Runs the economy to the end of a day with the scripted player awake in 10-minute steps,
	// then sleeps through the night. OnHour runs at the top of every waking hour (for the plant).
	void PlayDay(FEconomy& Economy, FSeller& Seller, FEvents& AllEvents, const std::function<void(FMinute)>& OnHour)
	{
		const int Day = DayOf(Economy.Minute);
		const FMinute Bedtime = At(Day, Setup().Rules.NightStartHour);
		while (Economy.Minute < Bedtime && !Economy.bEvicted)
		{
			if (Economy.Minute % MinutesPerHour == 0 && OnHour)
			{
				OnHour(Economy.Minute);
			}
			FEvents Events;
			AdvanceTo(Economy, Setup(), std::min(Bedtime, Economy.Minute + 10), Events);
			const FEvents Caused = React(Economy, Seller, Events);
			AllEvents.insert(AllEvents.end(), Events.begin(), Events.end());
			AllEvents.insert(AllEvents.end(), Caused.begin(), Caused.end());
		}
		FEvents Night;
		AdvanceTo(Economy, Setup(), At(Day + 1, Setup().Rules.WakeUpHour), Night);
		const FEvents Caused = React(Economy, Seller, Night);
		AllEvents.insert(AllEvents.end(), Night.begin(), Night.end());
		AllEvents.insert(AllEvents.end(), Caused.begin(), Caused.end());
	}

	// How a test grower looks after version one's single plant.
	struct FGrowerStyle
	{
		const char* Name;
		float WaterBelow;          // waters when the pot drops below this
		bool bLampFollowsPlant;    // keeps the lamp at its best distance above the plant...
		float LampHeightCm;        // ...or leaves it hanging at this height above the soil
	};

	const FGrowerStyle WellKept{ "well kept", 0.35f, true, 0.f };
	const FGrowerStyle Careless{ "careless", 0.2f, false, 70.f };
	const FGrowerStyle Neglected{ "neglected", 0.12f, false, 90.f };

	// The starter lamp's row in DT_Equipment (Lamp_GC75).
	const PlantSim::FLamp StarterLamp{ 0.35f, 40.f, 25.f };

	struct FWeekResult
	{
		bool bPaidRent = false;
		FCents CashAfterRent = 0;
		float HarvestGrams = 0.f;
		int Sales = 0;
		float GramsSold = 0.f;
		int FirstSaleDay = 0;
		FEvents Events;
	};

	// Seed to the first rent: plants Short Notice at 8 a.m. on day 1, tends it, harvests it
	// the first waking hour it is ripe (version one's harvest comes off dry, ready to bag),
	// and sells to whoever texts, until the morning after rent day.
	FWeekResult PlayFirstWeek(const FGrowerStyle& Style, std::uint64_t Seed, FSeller Seller = FSeller())
	{
		const PlantSim::FStrain& Strain = PlantData().Strain("ShortNotice");
		const PlantSim::FRules& Rules = PlantData().RulesRow("VersionOne");
		PlantSim::FPlant Plant = PlantSim::NewPlant(Rules);
		bool bPlanted = false;
		bool bHarvested = false;
		FMinute PlantClock = 0;

		FWeekResult Result;
		FEconomy Economy = Fresh(Seed);
		const int RentDay = Setup().Bills.empty() ? 7 : Setup().Bills[0].FirstDueDay;

		const auto TendTo = [&](FMinute Now)
		{
			// The plant runs every in-game hour, asleep or awake.
			while (bPlanted && PlantClock + MinutesPerHour <= Now)
			{
				if (Plant.Water < Style.WaterBelow && HourOf(PlantClock) >= Setup().Rules.WakeUpHour
					&& HourOf(PlantClock) < Setup().Rules.NightStartHour)
				{
					PlantSim::Water(Plant, Rules, 0.8f);
				}
				const float Height = PlantSim::HeightCm(Plant, Strain, Rules);
				const float Lamp = Style.bLampFollowsPlant ? Height + StarterLamp.BestDistanceCm : Style.LampHeightCm;
				PlantSim::AdvanceGameHour(Plant, Strain, Rules, PlantSim::LightAtCanopy(StarterLamp, true, Lamp - Height));
				PlantClock += MinutesPerHour;
			}
		};
		const auto OnHour = [&](FMinute Now)
		{
			if (!bPlanted && Now >= At(1, 8))
			{
				bPlanted = true;
				PlantClock = Now;
			}
			TendTo(Now);
			if (bPlanted && !bHarvested && (Plant.Stage == PlantSim::EStage::Ripe || Plant.Stage == PlantSim::EStage::Overripe))
			{
				PlantSim::FBatch Batch;
				if (PlantSim::Harvest(Plant, Strain, Rules, Rules.DefaultTrimQuality, Batch))
				{
					bHarvested = true;
					Result.HarvestGrams = PlantSim::GradeBatch(Batch, Rules).WeightGrams;
					Seller.Stock += Result.HarvestGrams;
				}
			}
		};

		while (DayOf(Economy.Minute) <= RentDay && !Economy.bEvicted)
		{
			PlayDay(Economy, Seller, Result.Events, OnHour);
			TendTo(Economy.Minute);
		}
		Result.bPaidRent = !Economy.bEvicted;
		Result.CashAfterRent = Economy.Cash;
		Result.Sales = Seller.Sales;
		Result.GramsSold = Seller.GramsSold;
		Result.FirstSaleDay = Seller.FirstSaleMinute >= 0 ? DayOf(Seller.FirstSaleMinute) : 0;
		return Result;
	}

	FCents Median(std::vector<FCents> Values)
	{
		if (Values.empty())
		{
			return 0;
		}
		std::sort(Values.begin(), Values.end());
		return Values[Values.size() / 2];
	}
}

// ---------------------------------------------------------------------------
// The data tables

SIM_TEST("the economy data tables load with every column the model reads, spelled right and in range")
{
	for (const std::string& Problem : Data().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(Data().DemoVersion == 1, "VersionOne is demo version 1");
	EXPECT_TRUE(Setup().Customers.size() == 3, "version one has three regulars");
	EXPECT_TRUE(Customer("Lenny") >= 0 && Customer("Kai") >= 0 && Customer("Nadia") >= 0, "the three regulars are Lenny, Kai and Nadia");
	EXPECT_TRUE(Setup().PackageSizes.size() == 3, "version one has three bag sizes");
	EXPECT_TRUE(Setup().Bills.size() == 1 && Data().BillIndex("Rent") == 0, "version one has one bill, rent");
	for (float Multiplier : Setup().GradeMultiplier)
	{
		EXPECT_NEAR(Multiplier, 1.f, 1e-6f, "version one loads only the Good grade, so every grade sells at 1x");
	}
}

SIM_TEST("the Unreal row structs have every column the economy model reads, and the game copies each one")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Rules = ReadFile(Folder + "/Public/Core/GameRulesRow.h");
	const std::string Rows = ReadFile(Folder + "/Public/Economy/EconomyDataRows.h");
	const std::string Copy = ReadFile(Folder + "/Private/Economy/EconomyDataRows.cpp");
	EXPECT_TRUE(!Rules.empty(), "Public/Core/GameRulesRow.h can be read");
	EXPECT_TRUE(!Rows.empty(), "Public/Economy/EconomyDataRows.h can be read");
	EXPECT_TRUE(!Copy.empty(), "Private/Economy/EconomyDataRows.cpp can be read");
	const auto Check = [&Copy](const std::string& Header, const char* Struct, std::initializer_list<const char*> Columns)
	{
		const size_t Start = Header.find(std::string("struct FELONIOUSSIM_API ") + Struct);
		const size_t End = Header.find("};", Start);
		const std::string Body = Start == std::string::npos ? std::string() : Header.substr(Start, End - Start);
		for (const char* Column : Columns)
		{
			// UPROPERTY(...) with one level of brackets inside, such as meta = (ClampMin = 0), then the type and the name.
			const std::regex Property(std::string(R"(UPROPERTY\((?:[^()]|\([^()]*\))*\)\s*\w+\s+)") + Column + R"(\s*[=;])");
			EXPECT_TRUE(std::regex_search(Body, Property), std::string(Struct) + " has no property " + Column);
			const std::regex Read(std::string(R"((\.|->))") + Column + R"(\b)");
			EXPECT_TRUE(std::regex_search(Copy, Read), std::string("EconomyDataRows.cpp never copies ") + Struct + "::" + Column + " into the model");
		}
	};
	Check(Rules, "FGameRulesRow", { "DemoVersion", "StartDayOfWeek", "WakeUpHour", "NightStartHour", "StartingCashUSD",
		"StartingPricePerGramUSD", "PlayerMinPricePerGramUSD", "PlayerMaxPricePerGramUSD", "EvictionDaysLate",
		"OrderTextFirstHour", "FirstTextBeforeHour", "VisitFirstHour", "DoorWaitMinutes", "FirstVisitHoursAfterText", "Slices", "bPriceFollowsScore", "bDiscountTries", "bCanOfferLess",
		"RefuseBelowSafety", "BranchGrams", "BranchQuality" });
	Check(Rows, "FCustomerRow", { "Version", "UsualOrder", "OrdersPerWeek", "FirstDay", "PaysPerGramUSD", "HaggleLimitPerGramUSD",
		"WalkAwayChanceAtLimit", "LightBagToleranceGrams", "WeeklyBudgetUSD", "PayDay" });
	Check(Rows, "FPackageSizeRow", { "Version", "Grams", "StreetPriceUSD" });
	Check(Rows, "FGradePriceRow", { "Version", "Slice", "AtScore", "PriceMultiplier" });
	Check(Rows, "FBillRow", { "Version", "FixedAmountUSD", "PricePerUnitUSD", "IntervalDays", "FirstDueDay" });
}

SIM_TEST("every column of the game rules and economy tables has a property in its Unreal row struct, so none is dropped on import")
{
	const std::string Data = RepoRoot() + "/Data/";
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim/Public";
	const std::string Rules = ReadFile(Folder + "/Core/GameRulesRow.h");
	const std::string Rows = ReadFile(Folder + "/Economy/EconomyDataRows.h");
	const struct
	{
		const char* Csv;
		const std::string* Header;
		const char* Struct;
	} Tables[] = {
		{ "Core/DT_GameRules.csv", &Rules, "FGameRulesRow" },
		{ "Economy/DT_Customers.csv", &Rows, "FCustomerRow" },
		{ "Economy/DT_PackageSizes.csv", &Rows, "FPackageSizeRow" },
		{ "Economy/DT_GradePrices.csv", &Rows, "FGradePriceRow" },
		{ "Economy/DT_Seeds.csv", &Rows, "FSeedRow" },
		{ "Economy/DT_Bills.csv", &Rows, "FBillRow" },
		{ "Economy/DT_TrustEvents.csv", &Rows, "FTrustEventRow" },
	};
	for (const auto& Table : Tables)
	{
		const SimTest::FCsvTable Csv = SimTest::ReadCsv(Data + Table.Csv);
		EXPECT_TRUE(Csv.Problems.empty() && Csv.Header.size() > 1, std::string(Table.Csv) + " can be read");
		const size_t Start = Table.Header->find(std::string("struct FELONIOUSSIM_API ") + Table.Struct);
		const size_t End = Table.Header->find("};", Start);
		const std::string Body = Start == std::string::npos ? std::string() : Table.Header->substr(Start, End - Start);
		for (size_t Column = 1; Column < Csv.Header.size(); ++Column) // column 0 is the row name
		{
			const std::regex Property(std::string(R"(UPROPERTY\((?:[^()]|\([^()]*\))*\)\s*\w+\s+)") + Csv.Header[Column] + R"(\s*[=;])");
			EXPECT_TRUE(std::regex_search(Body, Property),
				std::string(Table.Struct) + " has no property " + Csv.Header[Column] + ", so Unreal would drop that column of " + Table.Csv);
		}
	}
}

// ---------------------------------------------------------------------------
// The phone: orders by text

SIM_TEST("nobody texts before their first day; each regular's first order comes on that day, and the knock is that evening")
{
	FEconomy Economy = Fresh(7);
	FEvents Events;
	AdvanceTo(Economy, Setup(), At(5, 0), Events); // nobody answers, so every order expires
	std::map<int, FEvent> First;
	for (const FEvent& Event : OfType(Events, EEventType::OrderTexted))
	{
		const FRules& Rules = Setup().Rules;
		const std::string Who = Setup().Customers[static_cast<size_t>(Event.Customer)].Name;
		EXPECT_GE(HourOf(Event.Minute), Rules.OrderTextFirstHour, Who + "'s text hour");
		EXPECT_LT(HourOf(Event.Minute), Rules.VisitFirstHour, Who + "'s text hour");
		EXPECT_GE(HourOf(Event.VisitMinute), Rules.VisitFirstHour, Who + "'s visit hour");
		EXPECT_LT(HourOf(Event.VisitMinute), Rules.NightStartHour, Who + "'s visit hour");
		EXPECT_TRUE(DayOf(Event.VisitMinute) == DayOf(Event.Minute), Who + " knocks the same evening");
		EXPECT_GE(static_cast<double>(Event.VisitMinute - Event.Minute), 60.0, Who + ": minutes from the text to the knock");
		EXPECT_TRUE(Event.VisitMinute % MinutesPerHour == 0, Who + "'s visit is on the hour, \"around {Time}\"");
		if (First.count(Event.Customer) == 0)
		{
			First[Event.Customer] = Event;
		}
		else
		{
			EXPECT_TRUE(Event.Line == ELine::Order, Who + "'s later texts use the Order lines");
		}
	}
	for (size_t Index = 0; Index < Setup().Customers.size(); ++Index)
	{
		const FCustomer& Row = Setup().Customers[Index];
		const auto Found = First.find(static_cast<int>(Index));
		EXPECT_TRUE(Found != First.end(), Row.Name + " texted in the first four days");
		if (Found != First.end())
		{
			EXPECT_TRUE(DayOf(Found->second.Minute) == Row.FirstDay, Row.Name + "'s first text is on FirstDay " + std::to_string(Row.FirstDay));
			EXPECT_TRUE(Found->second.Line == ELine::FirstOrder, Row.Name + "'s first text uses the FirstOrder lines");
		}
	}
}

SIM_TEST("a regular's first text ever comes before FirstTextBeforeHour; later texts keep the whole window, and a knock only moves where the first text used to come late")
{
	// The same 200 weeks with the rule at noon and with it off, nobody answering.
	FSetup Noon = Setup();
	Noon.Rules.FirstTextBeforeHour = 12;
	FSetup Off = Setup();
	Off.Rules.FirstTextBeforeHour = 0;
	int LatestFirst = 0, LatestFirstOff = 0, LatestLater = 0; // hours
	int KnocksCompared = 0, KnocksMoved = 0;
	for (std::uint64_t Seed = 1; Seed <= 200; ++Seed)
	{
		std::uint64_t DiceAfter[2] = {};
		const auto TextsWith = [Seed](const FSetup& Rules, std::uint64_t& OutDice)
		{
			FEvents Ignored, Events;
			FEconomy Economy = NewEconomy(Rules, RunStart(), Seed, Ignored);
			AdvanceTo(Economy, Rules, At(8, 0), Events);
			OutDice = Economy.RandomState;
			return OfType(Events, EEventType::OrderTexted);
		};
		const std::vector<FEvent> With = TextsWith(Noon, DiceAfter[0]);
		const std::vector<FEvent> Without = TextsWith(Off, DiceAfter[1]);
		EXPECT_TRUE(DiceAfter[0] == DiceAfter[1], "as many dice rolled in the week either way, in run " + std::to_string(Seed));
		for (const FEvent& Text : With)
		{
			EXPECT_GE(HourOf(Text.Minute), Noon.Rules.OrderTextFirstHour, "no text comes before OrderTextFirstHour, first or later");
			int& Latest = Text.Line == ELine::FirstOrder ? LatestFirst : LatestLater;
			Latest = std::max(Latest, HourOf(Text.Minute));
		}
		bool bLateFirstText = false; // less than an hour before the first knocks, which left that evening's knock fewer hours to pick from
		for (const FEvent& Text : Without)
		{
			if (Text.Line == ELine::FirstOrder)
			{
				LatestFirstOff = std::max(LatestFirstOff, HourOf(Text.Minute));
				bLateFirstText = bLateFirstText || HourOf(Text.Minute) >= Off.Rules.VisitFirstHour - 1;
			}
		}
		if (bLateFirstText)
		{
			continue;
		}
		EXPECT_TRUE(With.size() == Without.size(), "as many texts in the week either way");
		for (const FEvent& Text : Without)
		{
			const auto Same = std::find_if(With.begin(), With.end(), [&Text](const FEvent& Other) { return Other.OrderId == Text.OrderId; });
			++KnocksCompared;
			KnocksMoved += Same == With.end() || Same->Customer != Text.Customer || Same->VisitMinute != Text.VisitMinute ? 1 : 0;
		}
	}
	EXPECT_LT(LatestFirst, 12, "the latest first text's hour, with the rule at noon");
	EXPECT_GT(LatestLater, 15, "later texts still come all afternoon");
	EXPECT_GT(LatestFirstOff, 15, "0 means the rule isn't used: a first text can come all afternoon too");
	EXPECT_GT(KnocksCompared, 1000, "knocks compared");
	EXPECT_TRUE(KnocksMoved == 0, "with no late first text, the rule moves the first text and nothing else: " + std::to_string(KnocksMoved) + " knocks moved");
}

SIM_TEST("an order nobody answers expires at its visit time, and nobody knocks without an accepted order")
{
	FEconomy Economy = Fresh(3);
	FEvents Events;
	AdvanceTo(Economy, Setup(), At(7, 23), Events);
	const auto Texts = OfType(Events, EEventType::OrderTexted);
	const auto Expired = OfType(Events, EEventType::OrderExpired);
	EXPECT_GT(static_cast<double>(Texts.size()), 5.0, "order texts in a week");
	EXPECT_TRUE(Expired.size() == Texts.size(), "every unanswered order expired");
	for (const FEvent& Event : Expired)
	{
		EXPECT_TRUE(Event.Minute == Event.VisitMinute, "an unanswered order expires at its visit time");
	}
	EXPECT_TRUE(OfType(Events, EEventType::VisitorArrived).empty(), "nobody knocked");
}

SIM_TEST("FirstVisitHoursAfterText brings only the run's first knock forward, to a quarter hour that many hours after their text")
{
	FSetup Early = Setup();
	Early.Rules.FirstVisitHoursAfterText = 2;
	EXPECT_TRUE(ValidateSetup(Early).empty(), "two hours is a fine rule");
	for (std::uint64_t Seed = 1; Seed <= 50; ++Seed)
	{
		FEvents Ignored, Events;
		FEconomy Economy = NewEconomy(Early, RunStart(), Seed, Ignored);
		for (int Step = 0; Step < 7 * 24 * 4; ++Step) // every text answered within a quarter hour, for a week
		{
			FEvents New;
			AdvanceTo(Economy, Early, Economy.Minute + 15, New);
			for (const FEvent& Text : OfType(New, EEventType::OrderTexted))
			{
				AnswerOrder(Economy, Early, Text.OrderId, true, Events);
				const std::string Who = "order " + std::to_string(Text.OrderId) + " of run " + std::to_string(Seed);
				if (Text.OrderId == 1)
				{
					EXPECT_TRUE(Text.VisitMinute % 15 == 0 && Text.VisitMinute >= Text.Minute + 105 && Text.VisitMinute <= Text.Minute + 120,
						Who + " knocks on a quarter hour, about two hours after the text");
					EXPECT_TRUE(FindOrder(Economy, 1)->VisitMinute == Text.VisitMinute, Who + " keeps its time when answered in good time");
				}
				else
				{
					EXPECT_GE(HourOf(Text.VisitMinute), Early.Rules.VisitFirstHour, Who + " still knocks in the evening");
				}
			}
		}
	}
}

SIM_TEST("the run's first text waits for an answer until the evening, and a late yes gets an hour's notice")
{
	FSetup Early = Setup();
	Early.Rules.FirstVisitHoursAfterText = 2;
	FEvents Ignored, Texts;
	FEconomy Economy = NewEconomy(Early, RunStart(), 3, Ignored);
	while (OfType(Texts, EEventType::OrderTexted).empty())
	{
		AdvanceTo(Economy, Early, Economy.Minute + 5, Texts);
	}
	const FEvent Text = OfType(Texts, EEventType::OrderTexted).front();
	const int Day = DayOf(Text.Minute);

	// Nobody answers: past its knock time it is still waiting, nobody knocks, and it runs out at the evening.
	FEconomy Waiting = Economy;
	FEvents Later;
	AdvanceTo(Waiting, Early, At(Day, Early.Rules.VisitFirstHour) - 1, Later);
	EXPECT_TRUE(OfType(Later, EEventType::OrderExpired).empty(), "it still waits a minute before the evening");
	EXPECT_TRUE(OfType(Later, EEventType::VisitorArrived).empty(), "nobody knocks without a yes");
	AdvanceTo(Waiting, Early, At(Day, Early.Rules.VisitFirstHour), Later);
	EXPECT_TRUE(OfType(Later, EEventType::OrderExpired).size() == 1, "and runs out then");

	// A yes three hours after the text: the knock moves to an hour or so from now, on a quarter hour.
	FEvents Answered;
	AdvanceTo(Economy, Early, Text.Minute + 3 * MinutesPerHour, Answered);
	const FMinute Yes = Economy.Minute;
	EXPECT_TRUE(AnswerOrder(Economy, Early, Text.OrderId, true, Answered), "a late yes is still a yes");
	const FMinute Knock = FindOrder(Economy, Text.OrderId)->VisitMinute;
	EXPECT_TRUE(Knock % 15 == 0 && Knock >= Yes + MinutesPerHour && Knock < Yes + MinutesPerHour + 15, "an hour's notice, on a quarter hour");
	AdvanceTo(Economy, Early, Knock, Answered);
	const auto Knocks = OfType(Answered, EEventType::VisitorArrived);
	EXPECT_TRUE(Knocks.size() == 1 && Knocks.front().Minute == Knock, "they knock at the time they now say");
}

SIM_TEST("an accepted order brings a knock at the visit time; a customer nobody answers gives up after the door wait")
{
	FEconomy Economy = Fresh(5);
	FEvents Events;
	int Accepted = 0;
	for (int Step = 0; Step < 3 * 24 * 6; ++Step)
	{
		FEvents New;
		AdvanceTo(Economy, Setup(), Economy.Minute + 10, New);
		for (const FEvent& Event : New)
		{
			if (Event.Type == EEventType::OrderTexted)
			{
				EXPECT_TRUE(AnswerOrder(Economy, Setup(), Event.OrderId, true, Events), "accepting a texted order works");
				++Accepted;
			}
		}
		Events.insert(Events.end(), New.begin(), New.end());
	}
	const auto Knocks = OfType(Events, EEventType::VisitorArrived);
	const auto Left = OfType(Events, EEventType::VisitorLeft);
	EXPECT_TRUE(static_cast<int>(Knocks.size()) == Accepted, "one knock per accepted order");
	EXPECT_TRUE(Left.size() == Knocks.size(), "everyone nobody let in gave up");
	std::map<int, int> Visits;
	for (const FEvent& Knock : Knocks)
	{
		EXPECT_TRUE(Knock.Minute == Knock.VisitMinute, "the knock comes at the visit time");
		EXPECT_TRUE(Knock.bFirstVisit == (Visits[Knock.Customer]++ == 0), "only a customer's first knock counts as a first visit");
		EXPECT_TRUE(Knock.Line == ELine::DoorHello, "a knock uses the DoorHello lines");
		for (const FEvent& Leave : Left)
		{
			if (Leave.OrderId == Knock.OrderId)
			{
				EXPECT_TRUE(Leave.Minute == Knock.Minute + Setup().Rules.DoorWaitMinutes, "they wait DoorWaitMinutes, then go");
			}
		}
	}
	EXPECT_TRUE(!AnswerOrder(Economy, Setup(), 9999, true, Events), "answering an order that doesn't exist does nothing");
}

SIM_TEST("a customer whose knock nobody answers sends the NoAnswer text; one you send away or leave waiting on a haggle sends nothing")
{
	const std::string Barks = ReadFile(RepoRoot() + "/Data/Story/DT_Barks.csv");
	for (size_t Index = 0; Index < Setup().Customers.size(); ++Index)
	{
		const std::string& Name = Setup().Customers[Index].Name;
		EXPECT_TRUE(Barks.find("," + Name + ",NoAnswer,") != std::string::npos, "DT_Barks has a NoAnswer text for " + Name);

		int Order = 0;
		FEvents Events;
		FEconomy Ignored = WithCustomerAtDoor(static_cast<int>(Index), Setup().Customers[Index].PaysPerGram, 1, Order);
		AdvanceTo(Ignored, Setup(), Ignored.Minute + Setup().Rules.DoorWaitMinutes, Events);
		const auto Left = OfType(Events, EEventType::VisitorLeft);
		EXPECT_TRUE(Left.size() == 1 && Left[0].Line == ELine::NoAnswer, Name + " knocks, nobody opens, and they text about it");
	}

	const int Kai = Customer("Kai");
	int Order = 0;
	FEvents Events;
	FEconomy SentAway = WithCustomerAtDoor(Kai, CustomerRow("Kai").PaysPerGram, 1, Order);
	EXPECT_TRUE(SendAway(SentAway, Setup(), Order, Events), "you can send a customer away");
	auto Left = OfType(Events, EEventType::VisitorLeft);
	EXPECT_TRUE(Left.size() == 1 && Left[0].Line == ELine::None, "someone you sent away saw you, so no text");

	Events.clear();
	const FCents High = (CustomerRow("Kai").PaysPerGram + CustomerRow("Kai").HaggleLimitPerGram) / 2;
	FEconomy Haggle = WithCustomerAtDoor(Kai, High, 1, Order);
	EXPECT_TRUE(OfferBag(Haggle, Setup(), Order, Bag(UsualGrams(Kai)), Events) == EOfferResult::Haggling, "a high price starts a haggle");
	AdvanceTo(Haggle, Setup(), Haggle.Minute + Setup().Rules.DoorWaitMinutes, Events);
	Left = OfType(Events, EEventType::VisitorLeft);
	EXPECT_TRUE(Left.size() == 1 && Left[0].Line == ELine::None, "someone who left mid-haggle saw you too, so no text");
}

SIM_TEST("once you've opened the door they know you're there: a customer who then leaves with nothing sends no NoAnswer text")
{
	const int Kai = Customer("Kai");
	int Order = 0;
	FEvents Events;
	const auto LeavesSaying = [&Events](FEconomy& Economy)
	{
		Events.clear();
		AdvanceTo(Economy, Setup(), Economy.Minute + Setup().Rules.DoorWaitMinutes, Events);
		const auto Left = OfType(Events, EEventType::VisitorLeft);
		EXPECT_TRUE(Left.size() == 1, "they leave when their patience runs out");
		EXPECT_TRUE(Economy.Today.CustomersLost == 1, "and count as a lost customer");
		return Left.empty() ? ELine::Order : Left[0].Line;
	};

	FEconomy Opened = WithCustomerAtDoor(Kai, CustomerRow("Kai").PaysPerGram, 1, Order);
	EXPECT_TRUE(!AnswerDoor(Opened, Setup(), Order + 1, Events), "nobody is knocking for another order");
	EXPECT_TRUE(AnswerDoor(Opened, Setup(), Order, Events), "you can open the door to a knock");
	EXPECT_TRUE(!AnswerDoor(Opened, Setup(), Order, Events), "a door already answered can't be answered again");
	EXPECT_TRUE(Events.empty(), "in version one, opening the door by itself makes nothing happen");
	EXPECT_TRUE(LeavesSaying(Opened) == ELine::None, "you opened and sold nothing: they saw you, so no text");

	FEconomy Sold = WithCustomerAtDoor(Kai, CustomerRow("Kai").PaysPerGram, 1, Order);
	EXPECT_TRUE(AnswerDoor(Sold, Setup(), Order, Events), "open the door...");
	EXPECT_TRUE(OfferBag(Sold, Setup(), Order, Bag(UsualGrams(Kai)), Events) == EOfferResult::Sold, "...and the sale goes on as ever");

	FEconomy TooLight = WithCustomerAtDoor(Kai, CustomerRow("Kai").PaysPerGram, 1, Order);
	EXPECT_TRUE(OfferBag(TooLight, Setup(), Order, Bag(0.1f), Events) == EOfferResult::BagTooLight, "a crumb in a bag is handed back");
	EXPECT_TRUE(!AnswerDoor(TooLight, Setup(), Order, Events), "holding out a bag already answered the door");
	EXPECT_TRUE(LeavesSaying(TooLight) == ELine::None, "they saw you, so no text either");

	FEconomy OnTheWay = WithCustomerAtDoor(Kai, CustomerRow("Kai").PaysPerGram, 1, Order);
	OnTheWay.Orders[0].Status = EOrderStatus::Accepted;
	OnTheWay.Orders[0].VisitMinute = OnTheWay.Minute + 60;
	EXPECT_TRUE(!AnswerDoor(OnTheWay, Setup(), Order, Events), "nobody to open to before the knock");
}

// ---------------------------------------------------------------------------
// Who is at the door, asked at any moment: the knock is sent only once, and a game that loads
// a save, or a hallway that starts late, has missed it

SIM_TEST("whoever is at the door can be asked for at any moment: nobody before the knock, the same knock again while they wait, see you or haggle, nobody once they've gone")
{
	const int Lenny = Customer("Lenny");
	const int Kai = Customer("Kai");
	FEconomy Economy = Fresh();
	Economy.Orders.clear();
	const auto Coming = [&Economy](int Who, FMinute Visit)
	{
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = Who;
		Order.Package = Setup().Customers[static_cast<size_t>(Who)].UsualOrder;
		Order.Status = EOrderStatus::Accepted;
		Order.VisitMinute = Visit;
		Economy.Orders.push_back(Order);
		return Order.Id;
	};
	const auto There = [&Economy] { return SimTest::EventTexts(VisitorsAtDoor(Economy, Setup())); };

	// Kai ordered first, and Lenny comes first.
	const int KaisOrder = Coming(Kai, At(1, 19));
	const int LennysOrder = Coming(Lenny, At(1, 18));
	FEvents Events;
	AdvanceTo(Economy, Setup(), At(1, 17, 59), Events);
	EXPECT_TRUE(There() == "nobody", "a minute before the visit nobody is there, although both are on their way: " + There());

	AdvanceTo(Economy, Setup(), At(1, 18), Events);
	auto Knocks = OfType(Events, EEventType::VisitorArrived);
	EXPECT_TRUE(Knocks.size() == 1 && Knocks[0].OrderId == LennysOrder && Knocks[0].bFirstVisit, "Lenny knocks, for the first time ever");
	EXPECT_TRUE(There() == SimTest::EventTexts(Knocks), "asked in that same minute, the answer is his knock:\n      " + There());
	AdvanceTo(Economy, Setup(), At(1, 18, 40), Events);
	EXPECT_TRUE(There() == SimTest::EventTexts(Knocks), "forty minutes later it's still his knock, and still the minute he came:\n      " + There());

	AdvanceTo(Economy, Setup(), At(1, 19, 10), Events);
	Knocks = OfType(Events, EEventType::VisitorArrived);
	EXPECT_TRUE(Knocks.size() == 2 && Knocks[1].OrderId == KaisOrder, "Kai knocks while Lenny is still waiting");
	EXPECT_TRUE(There() == SimTest::EventTexts(Knocks), "both are there, first come first, whoever ordered first:\n      " + There());

	// Seeing the door open, and haggling, change nothing about who stands there.
	EXPECT_TRUE(AnswerDoor(Economy, Setup(), LennysOrder, Events) && There() == SimTest::EventTexts(Knocks), "opening the door to Lenny keeps both there");
	SetPricePerGram(Economy, Setup(), CustomerRow("Lenny").HaggleLimitPerGram);
	EXPECT_TRUE(OfferBag(Economy, Setup(), LennysOrder, Bag(UsualGrams(Lenny)), Events) == EOfferResult::Haggling, "Lenny makes a counter-offer");
	EXPECT_TRUE(There() == SimTest::EventTexts(Knocks), "somebody who haggles is still at the door:\n      " + There());
	EXPECT_TRUE(AnswerHaggle(Economy, Setup(), LennysOrder, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::Sold, "Lenny buys");
	EXPECT_TRUE(There() == SimTest::EventText(Knocks[1]), "Lenny has gone, and Kai is still there:\n      " + There());
	EXPECT_TRUE(SendAway(Economy, Setup(), KaisOrder, Events) && There() == "nobody", "Kai is sent away, and nobody is left");

	// The next evening Lenny has been before, and nobody opens.
	Coming(Lenny, At(2, 18));
	AdvanceTo(Economy, Setup(), At(2, 18), Events);
	Knocks = OfType(Events, EEventType::VisitorArrived);
	EXPECT_TRUE(Knocks.size() == 3 && !Knocks[2].bFirstVisit && There() == SimTest::EventText(Knocks[2]), "his second visit isn't a first one:\n      " + There());
	AdvanceTo(Economy, Setup(), At(2, 18) + Setup().Rules.DoorWaitMinutes - 1, Events);
	EXPECT_TRUE(There() == SimTest::EventText(Knocks[2]), "he's there to the last minute of his patience");
	AdvanceTo(Economy, Setup(), At(2, 18) + Setup().Rules.DoorWaitMinutes, Events);
	EXPECT_TRUE(There() == "nobody", "and gone when it runs out");
}

SIM_TEST("two customers who knock in the very same minute are both there, in the order their knocks came")
{
	FEconomy Economy = Fresh();
	Economy.Orders.clear();
	for (const char* Name : { "Nadia", "Lenny" })
	{
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = Customer(Name);
		Order.Package = CustomerRow(Name).UsualOrder;
		Order.Status = EOrderStatus::Accepted;
		Order.VisitMinute = At(1, 20);
		Economy.Orders.push_back(Order);
	}
	FEvents Events;
	AdvanceTo(Economy, Setup(), At(1, 20), Events);
	const auto Knocks = OfType(Events, EEventType::VisitorArrived);
	EXPECT_TRUE(Knocks.size() == 2 && SimTest::EventTexts(VisitorsAtDoor(Economy, Setup())) == SimTest::EventTexts(Knocks),
		"two knocks, two at the door:\n      " + SimTest::EventTexts(VisitorsAtDoor(Economy, Setup())));
}

SIM_TEST("weeks of version one with somebody always looking at the door: every look gives the very knocks that were sent by who is there")
{
	SimTest::FDoorSeen Seen;
	for (std::uint64_t Seed = 1; Seed <= 60; ++Seed)
	{
		SimTest::WatchTheDoor(Setup(), Seed, 21, Seen);
	}
	SimTest::PrintDoorSeen("version 1", Seen);
	EXPECT_TRUE(Seen.Wrong == 0, std::to_string(Seen.Wrong) + " looks were wrong. The first: " + Seen.FirstWrong);
	EXPECT_TRUE(Seen.Knocks > 1000 && Seen.Looks > 10 * Seen.Knocks / 2, "there was a lot to look at");
	EXPECT_TRUE(Seen.Opened > 1000 && Seen.Haggling > 1000 && Seen.Together > 100 && Seen.FirstVisits > 100, "doors opened, haggles, two at once and first visits");
}

SIM_TEST("a save from before the minute of the knock was kept says they came at their visit time, and an order that is nobody's stands nobody at the door")
{
	int Id = 0;
	FEconomy Economy = WithCustomerAtDoor(Customer("Kai"), Dollars(10), 1, Id); // KnockMinute is 0, as such a save loads
	Economy.Orders[0].VisitMinute = At(1, 18);
	Economy.Minute = At(1, 18, 25);
	FEvents There = VisitorsAtDoor(Economy, Setup());
	EXPECT_TRUE(Economy.Orders[0].KnockMinute == 0 && There.size() == 1 && There[0].Minute == At(1, 18), "a knock always comes at the visit time, so that is when it was");
	EXPECT_TRUE(There.size() == 1 && There[0].Type == EEventType::VisitorArrived && There[0].OrderId == Id && There[0].Line == ELine::DoorHello && There[0].bFirstVisit,
		"and the rest of the knock is there: " + SimTest::EventTexts(There));

	for (const int Nobody : { -1, static_cast<int>(Setup().Customers.size()), std::numeric_limits<int>::max() })
	{
		Economy.Orders[0].Customer = Nobody;
		EXPECT_TRUE(VisitorsAtDoor(Economy, Setup()).empty(), "customer " + std::to_string(Nobody) + " isn't anybody");
	}
	Economy.Orders[0].Customer = Customer("Kai");
	Economy.Customers.clear();
	EXPECT_TRUE(VisitorsAtDoor(Economy, Setup()).empty(), "an economy that never started has nobody at the door");
	EXPECT_TRUE(VisitorsAtDoor(FEconomy(), FSetup()).empty(), "nor has an empty one");
}

SIM_TEST("a regular you turn down texts again the next day")
{
	FEconomy Economy = Fresh(11);
	const int Kai = Customer("Kai");
	std::vector<int> DaysKaiTexted;
	FEvents Events;
	for (int Step = 0; Step < 5 * 24 * 6; ++Step)
	{
		FEvents New;
		AdvanceTo(Economy, Setup(), Economy.Minute + 10, New);
		for (const FEvent& Event : New)
		{
			if (Event.Type == EEventType::OrderTexted)
			{
				if (Event.Customer == Kai)
				{
					DaysKaiTexted.push_back(DayOf(Event.Minute));
				}
				AnswerOrder(Economy, Setup(), Event.OrderId, false, Events);
			}
		}
	}
	const auto Declines = OfType(Events, EEventType::OrderDeclined);
	EXPECT_TRUE(!Declines.empty() && Declines[0].Line == ELine::Declined, "a decline uses the Declined lines");
	EXPECT_TRUE(DaysKaiTexted.size() == 4, "Kai texted on each of days 2 to 5 after being turned down");
	for (size_t Index = 0; Index < DaysKaiTexted.size(); ++Index)
	{
		EXPECT_TRUE(DaysKaiTexted[Index] == CustomerRow("Kai").FirstDay + static_cast<int>(Index), "Kai texts the day after each no");
	}
}

// ---------------------------------------------------------------------------
// The door: price, haggling and the bag

SIM_TEST("at or below a regular's usual price they pay; a little above, they haggle once; above their limit they walk")
{
	const int Kai = Customer("Kai");
	const FCustomer& Row = CustomerRow("Kai");
	const float Grams = UsualGrams(Kai);
	int Order = 0;

	FEvents Events;
	FEconomy Fair = WithCustomerAtDoor(Kai, Row.PaysPerGram, 1, Order);
	const FCents Before = Fair.Cash;
	EXPECT_TRUE(OfferBag(Fair, Setup(), Order, Bag(Grams), Events) == EOfferResult::Sold, "a fair price sells at once");
	EXPECT_TRUE(Fair.Cash - Before == BagPrice(Row.PaysPerGram, Grams), "they pay the asked price: " + Money(Fair.Cash - Before));
	EXPECT_TRUE(!Events.empty() && Events.back().Line == ELine::Thanks, "a straight sale uses the Thanks lines");

	Events.clear();
	FEconomy Cheap = WithCustomerAtDoor(Kai, Setup().Rules.PlayerMinPricePerGram, 1, Order);
	EXPECT_TRUE(OfferBag(Cheap, Setup(), Order, Bag(Grams), Events) == EOfferResult::Sold, "a cheap price sells at once");
	EXPECT_TRUE(Cheap.Cash - Before == BagPrice(Setup().Rules.PlayerMinPricePerGram, Grams), "they pay the cheap price, not their usual");

	Events.clear();
	const FCents High = (Row.PaysPerGram + Row.HaggleLimitPerGram) / 2;
	FEconomy Haggle = WithCustomerAtDoor(Kai, High, 1, Order);
	EXPECT_TRUE(OfferBag(Haggle, Setup(), Order, Bag(Grams), Events) == EOfferResult::Haggling, "a high price starts a haggle");
	const FOrder* Open = FindOrder(Haggle, Order);
	EXPECT_TRUE(Open != nullptr && Open->Status == EOrderStatus::Haggling, "the order waits for your answer");
	EXPECT_TRUE(!Events.empty() && Events.back().Line == ELine::Haggle, "a haggle uses the Haggle lines");
	EXPECT_TRUE(!Events.empty() && Events.back().Amount == BagPrice(Row.PaysPerGram, Grams), "their offer is their usual price: " + Money(Events.back().Amount));
	EXPECT_TRUE(Haggle.Cash == Before, "no cash changes hands during a haggle");
	EXPECT_TRUE(OfferBag(Haggle, Setup(), Order, Bag(Grams), Events) == EOfferResult::NotAtDoor, "only one bag can be on offer at a time");

	Events.clear();
	FEconomy Silly = WithCustomerAtDoor(Kai, Row.HaggleLimitPerGram + Dollars(2), 1, Order);
	EXPECT_TRUE(OfferBag(Silly, Setup(), Order, Bag(Grams), Events) == EOfferResult::WalkedAway, "a silly price sends them away");
	EXPECT_TRUE(Silly.Cash == Before, "no sale at a silly price");
	EXPECT_TRUE(!Events.empty() && Events.back().Line == ELine::TooExpensive, "walking off uses the TooExpensive lines");
	EXPECT_TRUE(FindOrder(Silly, Order) == nullptr, "the order is over");
}

SIM_TEST("while one customer is thinking about an offer, no bag can be offered to another, so one bag is never paid for twice")
{
	const int Kai = Customer("Kai");
	const FCents High = (CustomerRow("Kai").PaysPerGram + CustomerRow("Kai").HaggleLimitPerGram) / 2;
	int First = 0;
	FEvents Events;
	FEconomy Economy = WithCustomerAtDoor(Kai, High, 1, First);
	FOrder Second = Economy.Orders.front();
	Second.Id = Economy.NextOrderId++;
	Second.Customer = Customer("Nadia");
	Second.Package = Setup().Customers[static_cast<size_t>(Second.Customer)].UsualOrder;
	Economy.Orders.push_back(Second);
	const float Grams = std::max(UsualGrams(Kai), UsualGrams(Second.Customer));
	EXPECT_TRUE(OfferBag(Economy, Setup(), First, Bag(UsualGrams(Kai)), Events) == EOfferResult::Haggling, "the first one haggles");

	Events.clear();
	const FCents Cash = Economy.Cash;
	EXPECT_TRUE(OfferBag(Economy, Setup(), Second.Id, Bag(Grams), Events) == EOfferResult::AnswerFirst, "answer the first one first");
	const FOrder* Waiting = FindOrder(Economy, Second.Id);
	EXPECT_TRUE(Waiting != nullptr && Waiting->Status == EOrderStatus::AtDoor && !Waiting->bDoorAnswered && Events.empty() && Economy.Cash == Cash, "and nothing changes, not even the door");

	EXPECT_TRUE(AnswerHaggle(Economy, Setup(), First, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::Sold, "the first is answered");
	EXPECT_TRUE(OfferBag(Economy, Setup(), Second.Id, Bag(Grams), Events) != EOfferResult::AnswerFirst, "then the next one can be served");
}

SIM_TEST("the price sticks when you say yes: a new price only reaches the next order you say yes to")
{
	const int Index = Customer("Lenny");
	const FCustomer& Row = CustomerRow("Lenny");
	const FCents Agreed = BagPrice(Row.PaysPerGram, UsualGrams(Index));
	int OrderId = 0;
	FEconomy Economy = WithCustomerAtDoor(Index, Row.PaysPerGram, 1, OrderId);
	Economy.Orders.back().Status = EOrderStatus::Texted; // back to the text
	Economy.Orders.back().VisitMinute = Economy.Minute + MinutesPerHour;
	Economy.Orders.back().LeaveMinute = 0;
	Economy.Orders.back().bFirstOrder = false; // so the yes doesn't move the knock
	const auto Asks = [&Economy](int Id)
	{
		const FOrder* Order = FindOrder(Economy, Id);
		return Order != nullptr ? Order->AskPrice : -1;
	};
	FEvents Events;
	EXPECT_TRUE(Asks(OrderId) == 0, "no price before the yes");
	FEconomy Refused = Economy;
	AnswerOrder(Refused, Setup(), OrderId, false, Events);
	EXPECT_TRUE(FindOrder(Refused, OrderId) == nullptr, "and none after a no");

	EXPECT_TRUE(AnswerOrder(Economy, Setup(), OrderId, true, Events), "you say yes");
	EXPECT_TRUE(Asks(OrderId) == Agreed, "your price for their size, as it is now");
	const FCents Most = SetPricePerGram(Economy, Setup(), Setup().Rules.PlayerMaxPricePerGram);
	EXPECT_TRUE(Asks(OrderId) == Agreed, "raising it afterwards changes nothing for them");
	AdvanceTo(Economy, Setup(), Economy.Minute + MinutesPerHour, Events);
	const FOrder* Knocking = FindOrder(Economy, OrderId);
	EXPECT_TRUE(Knocking != nullptr && Knocking->Status == EOrderStatus::AtDoor, "they knock");
	EXPECT_TRUE(Asks(OrderId) == Agreed, "nor does the knock");
	const FCents Cash = Economy.Cash;
	EXPECT_TRUE(OfferBag(Economy, Setup(), OrderId, Bag(UsualGrams(Index)), Events) == EOfferResult::Sold, "they pay what you agreed");
	EXPECT_TRUE(Economy.Cash - Cash == Agreed, "and no more");

	// The next order they text gets the new price at its own yes.
	FOrder Next;
	Next.Id = Economy.NextOrderId++;
	Next.Customer = Index;
	Next.Package = Row.UsualOrder;
	Next.Status = EOrderStatus::Texted;
	Next.VisitMinute = Economy.Minute + MinutesPerHour;
	Economy.Orders.push_back(Next);
	AnswerOrder(Economy, Setup(), Next.Id, true, Events);
	EXPECT_TRUE(Asks(Next.Id) == BagPrice(Most, UsualGrams(Index)), "the next yes is at the new price");
}

SIM_TEST("an order that was said yes to in an older save gets its price at the knock, as it did then")
{
	const int Index = Customer("Lenny");
	const FCustomer& Row = CustomerRow("Lenny");
	int OrderId = 0;
	FEconomy Economy = WithCustomerAtDoor(Index, Row.PaysPerGram, 1, OrderId);
	Economy.Orders.back().Status = EOrderStatus::Accepted; // on their way, with no price on the order
	Economy.Orders.back().LeaveMinute = 0;
	FEvents Events;
	AdvanceTo(Economy, Setup(), Economy.Minute + 1, Events);
	const FOrder* Knocking = FindOrder(Economy, OrderId);
	EXPECT_TRUE(Knocking != nullptr && Knocking->Status == EOrderStatus::AtDoor, "they knock");
	EXPECT_TRUE(Knocking != nullptr && Knocking->AskPrice == BagPrice(Row.PaysPerGram, UsualGrams(Index)), "at the phone's price");
	SetPricePerGram(Economy, Setup(), Setup().Rules.PlayerMaxPricePerGram);
	EXPECT_TRUE(OfferBag(Economy, Setup(), OrderId, Bag(UsualGrams(Index)), Events) == EOfferResult::Sold, "and then it sticks");
}

SIM_TEST("meeting in the middle always sells, at the half-way price in whole dollars")
{
	for (const char* Name : { "Lenny", "Kai", "Nadia" })
	{
		const int Index = Customer(Name);
		const FCustomer& Row = CustomerRow(Name);
		const float Grams = UsualGrams(Index);
		for (FCents Price = Row.PaysPerGram + Dollars(0.5); Price <= Row.HaggleLimitPerGram; Price += Dollars(0.5))
		{
			for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
			{
				int Order = 0;
				FEvents Events;
				FEconomy Economy = WithCustomerAtDoor(Index, Price, Seed, Order);
				const FCents Before = Economy.Cash;
				if (OfferBag(Economy, Setup(), Order, Bag(Grams), Events) != EOfferResult::Haggling)
				{
					continue; // rounding to whole dollars can make the bag cost their usual price
				}
				const FCents Ask = BagPrice(Price, Grams);
				const FCents Usual = BagPrice(Row.PaysPerGram, Grams);
				EXPECT_TRUE(AnswerHaggle(Economy, Setup(), Order, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::Sold,
					std::string(Name) + " always takes the middle");
				const FCents Paid = Economy.Cash - Before;
				EXPECT_TRUE(Paid % 100 == 0, std::string(Name) + " pays whole dollars: " + Money(Paid));
				EXPECT_TRUE(Paid >= Usual && Paid <= Ask, std::string(Name) + " pays between their offer and your price: " + Money(Paid));
				EXPECT_TRUE(std::llabs(2 * Paid - (Ask + Usual)) <= 100, std::string(Name) + " pays half way: " + Money(Paid));
				EXPECT_TRUE(Events.back().Line == ELine::MetInMiddle, "meeting in the middle uses the MetInMiddle lines");
			}
		}
	}
}

SIM_TEST("holding your price: nearly always paid just above their usual price, a real risk at their limit, and Nadia walks more than Lenny")
{
	const int Trials = 4000;
	std::map<std::string, double> WalkAtLimit;
	for (const char* Name : { "Lenny", "Kai", "Nadia" })
	{
		const int Index = Customer(Name);
		const FCustomer& Row = CustomerRow(Name);
		const float Grams = UsualGrams(Index);
		const auto WalkShare = [&](FCents Price)
		{
			int Walks = 0;
			for (int Trial = 0; Trial < Trials; ++Trial)
			{
				int Order = 0;
				FEvents Events;
				FEconomy Economy = WithCustomerAtDoor(Index, Price, static_cast<std::uint64_t>(Trial) + 1, Order);
				OfferBag(Economy, Setup(), Order, Bag(Grams), Events);
				const FCents Before = Economy.Cash;
				const EOfferResult Result = AnswerHaggle(Economy, Setup(), Order, EHaggleAnswer::Hold, Events);
				if (Result == EOfferResult::WalkedAway)
				{
					++Walks;
					EXPECT_TRUE(Events.back().Line == ELine::HeldLeaves, "walking after a hold uses the HeldLeaves lines");
				}
				else
				{
					EXPECT_TRUE(Economy.Cash - Before == BagPrice(Price, Grams), "a held price is paid in full");
					EXPECT_TRUE(Events.back().Line == ELine::HeldPays, "paying a held price uses the HeldPays lines");
				}
			}
			return static_cast<double>(Walks) / Trials;
		};
		const double AtLimit = WalkShare(Row.HaggleLimitPerGram);
		const double JustAbove = WalkShare(Row.PaysPerGram + Dollars(0.5));
		std::printf("    %s walks %.0f%% of holds at the limit, %.0f%% just above the usual price\n", Name, AtLimit * 100, JustAbove * 100);
		EXPECT_NEAR(AtLimit, Row.WalkAwayChanceAtLimit, 0.03, std::string(Name) + "'s walk-out share at their limit");
		EXPECT_LT(JustAbove, 0.5 * Row.WalkAwayChanceAtLimit + 0.01, std::string(Name) + "'s walk-out share just above their usual price");
		WalkAtLimit[Name] = AtLimit;
	}
	EXPECT_GT(WalkAtLimit["Nadia"], WalkAtLimit["Lenny"], "Nadia walks out on a held price more than Lenny");
}

SIM_TEST("a light bag gets a grumble, a heavy one a thank-you, and a bag that looks like a smaller size is refused")
{
	const int Kai = Customer("Kai");
	const FCustomer& Row = CustomerRow("Kai");
	const float Grams = UsualGrams(Kai);
	const auto Sell = [&](float BagGrams, ELine& OutBagLine)
	{
		int Order = 0;
		FEvents Events;
		FEconomy Economy = WithCustomerAtDoor(Kai, Row.PaysPerGram, 1, Order);
		const FCents Before = Economy.Cash;
		const EOfferResult Result = OfferBag(Economy, Setup(), Order, Bag(BagGrams), Events);
		OutBagLine = Events.empty() ? ELine::None : Events.back().BagLine;
		if (Result == EOfferResult::BagTooLight)
		{
			EXPECT_TRUE(Events.empty() && Economy.Cash == Before && FindOrder(Economy, Order) != nullptr,
				"a refused bag changes nothing: the customer is still at the door");
		}
		else
		{
			EXPECT_TRUE(Economy.Cash - Before == BagPrice(Row.PaysPerGram, Grams), "the bag is paid at the agreed price, light or heavy");
		}
		return Result;
	};
	ELine Line = ELine::None;
	EXPECT_TRUE(Sell(Grams, Line) == EOfferResult::Sold && Line == ELine::None, "an exact bag: no remark");
	EXPECT_TRUE(Sell(Grams - Row.LightBagToleranceGrams, Line) == EOfferResult::Sold && Line == ELine::None,
		"short by exactly the tolerance: no remark");
	EXPECT_TRUE(Sell(Grams - Row.LightBagToleranceGrams - 0.1f, Line) == EOfferResult::Sold && Line == ELine::LightBag,
		"short by more than the tolerance: a grumble");
	EXPECT_TRUE(Sell(Grams + Row.LightBagToleranceGrams + 0.1f, Line) == EOfferResult::Sold && Line == ELine::HeavyBag,
		"a generous bag: a thank-you");
	EXPECT_TRUE(Sell(2.0f, Line) == EOfferResult::BagTooLight, "2 g handed over as an eighth looks like the wrong bag");
	EXPECT_TRUE(Sell(0.1f, Line) == EOfferResult::BagTooLight, "a pinch handed over as an eighth is refused");
	EXPECT_TRUE(Sell(1e30f, Line) == EOfferResult::BagTooLight, "a bag heavier than the building is a broken number, not a bag: refused, so the day's grams stay a number the save can hold");
}

SIM_TEST("economy: an offer holds for the bag it was made for, and for no other")
{
	CraftSim::FBag Offered;
	Offered.TrueGrams = 7.1f;
	Offered.ShownGrams = 7.f;
	Offered.Quality.Overall = 70.f;
	const auto StillHolds = [&Offered](const CraftSim::FBag& Now) { return SameBag(BagForSale(Offered), BagForSale(Now)); };
	EXPECT_TRUE(StillHolds(Offered), "untouched");
	CraftSim::FBag Now = Offered;
	Now.TrueGrams = 6.6f;
	EXPECT_TRUE(!StillHolds(Now), "a pinch taken out");
	Now = Offered;
	Now.ShownGrams = 6.9f;
	EXPECT_TRUE(!StillHolds(Now), "weighed again");
	Now = Offered;
	Now.Quality.Overall = 69.f;
	EXPECT_TRUE(!StillHolds(Now), "another score");
	Now = Offered;
	Now.Quality.Safety = Offered.Quality.Safety - 1.f;
	EXPECT_TRUE(!StillHolds(Now), "gone moldy");
	Now = Offered;
	Now.Quality.Grade = Offered.Quality.Grade == PlantSim::EGrade::Good ? PlantSim::EGrade::Loud : PlantSim::EGrade::Good;
	EXPECT_TRUE(!StillHolds(Now), "another grade");
}

SIM_TEST("a sealed bag is sold by what is really in it and the grade it was sealed with, never by what the scale showed")
{
	const int Kai = Customer("Kai");
	const FCustomer& Row = CustomerRow("Kai");
	const float Grams = UsualGrams(Kai);

	// A bag weighed on a scale that read high: it shows the order's weight but holds less.
	CraftSim::FBag Sealed;
	Sealed.TrueGrams = Grams - Row.LightBagToleranceGrams - 0.1f;
	Sealed.ShownGrams = Grams;
	Sealed.TargetGrams = Grams;
	Sealed.Quality.Grade = PlantSim::EGrade::Loud;
	Sealed.Quality.WeightGrams = Sealed.TrueGrams;
	const FBag ForSale = BagForSale(Sealed);
	EXPECT_TRUE(ForSale.Grams == Sealed.TrueGrams && ForSale.Grade == PlantSim::EGrade::Loud,
		"the economy gets the bag's true weight and its sealed grade");

	int Order = 0;
	FEvents Events;
	FEconomy Economy = WithCustomerAtDoor(Kai, Row.PaysPerGram, 1, Order);
	EXPECT_TRUE(OfferBag(Economy, Setup(), Order, BagForSale(Sealed), Events) == EOfferResult::Sold
		&& !Events.empty() && Events.back().BagLine == ELine::LightBag, "the customer notices it is light, whatever the scale said");

	// One gram sealed while the scale (or a modified client) claimed an eighth.
	CraftSim::FBag Gram = Sealed;
	Gram.TrueGrams = 1.f;
	Economy = WithCustomerAtDoor(Kai, Row.PaysPerGram, 1, Order);
	EXPECT_TRUE(OfferBag(Economy, Setup(), Order, BagForSale(Gram), Events) == EOfferResult::BagTooLight,
		"a gram can't be sold as an eighth");
}

SIM_TEST("dollars that aren't a real number, or are too many for any jar, never turn into cents")
{
	FCents Cents = 77;
	EXPECT_TRUE(DollarsToCents(12.34, Cents) && Cents == 1234, "$12.34 is 1234 cents");
	EXPECT_TRUE(DollarsToCents(-0.5, Cents) && Cents == -50, "minus 50 cents");
	EXPECT_TRUE(DollarsToCents(0.0, Cents) && Cents == 0, "nothing is 0 cents");
	const double Bad[] = { std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(),
		-std::numeric_limits<double>::infinity(), 1e30, -1e30 };
	for (double Dollars : Bad)
	{
		Cents = 77;
		EXPECT_TRUE(!DollarsToCents(Dollars, Cents) && Cents == 77, "$" + SimTest::Num(Dollars) + " is refused and changes nothing");
	}

	const float BadGrams[] = { std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
		-std::numeric_limits<float>::infinity(), 1e30f };
	for (float Grams : BadGrams)
	{
		EXPECT_TRUE(BagPrice(Dollars(10), Grams) == 0, "a bag of " + SimTest::Num(Grams) + " g has no price");
	}
	EXPECT_TRUE(BagPrice(Dollars(10), 3.5f) == Dollars(35), "a real eighth at $10 a gram is $35");
}

SIM_TEST("the price on the phone stays inside the rules' limits, and starts at the rules' starting price")
{
	FEconomy Economy = Fresh();
	EXPECT_TRUE(Economy.PricePerGram == Setup().Rules.StartingPricePerGram, "the day 1 price is StartingPricePerGramUSD");
	EXPECT_TRUE(SetPricePerGram(Economy, Setup(), Dollars(1)) == Setup().Rules.PlayerMinPricePerGram, "too low is raised to the minimum");
	EXPECT_TRUE(SetPricePerGram(Economy, Setup(), Dollars(500)) == Setup().Rules.PlayerMaxPricePerGram, "too high is cut to the maximum");
	EXPECT_TRUE(SetPricePerGram(Economy, Setup(), Dollars(11.5)) == Dollars(11.5), "a price inside the limits is kept");
}

// ---------------------------------------------------------------------------
// The cash jar, budgets and the day's summary

SIM_TEST("three sales fill the jar in steps, and the day's summary counts them")
{
	FEconomy Economy = Fresh();
	Economy.Orders.clear();
	FEvents Events;
	FCents Expected = Economy.Cash;
	FCents Last = Economy.Cash;
	float Grams = 0.f;
	for (const char* Name : { "Lenny", "Kai", "Nadia" })
	{
		const int Index = Customer(Name);
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = Index;
		Order.Package = Setup().Customers[static_cast<size_t>(Index)].UsualOrder;
		Order.Status = EOrderStatus::AtDoor;
		Order.LeaveMinute = Economy.Minute + 60;
		Economy.Orders.push_back(Order);
		SetPricePerGram(Economy, Setup(), CustomerRow(Name).PaysPerGram);
		EXPECT_TRUE(OfferBag(Economy, Setup(), Order.Id, Bag(UsualGrams(Index)), Events) == EOfferResult::Sold, std::string(Name) + " buys");
		EXPECT_GT(static_cast<double>(Economy.Cash), static_cast<double>(Last), "the jar fills with each sale");
		Expected += BagPrice(CustomerRow(Name).PaysPerGram, UsualGrams(Index));
		Grams += UsualGrams(Index);
		Last = Economy.Cash;
	}
	EXPECT_TRUE(Economy.Cash == Expected, "the jar holds the starting cash plus every sale: " + Money(Economy.Cash));
	AdvanceTo(Economy, Setup(), At(2, 0), Events);
	const auto Ended = OfType(Events, EEventType::DayEnded);
	EXPECT_TRUE(Ended.size() == 1, "day 1 ended at midnight");
	EXPECT_TRUE(Economy.Yesterday.Day == 1, "the summary is for day 1");
	EXPECT_TRUE(Economy.Yesterday.MoneyIn == Expected - Setup().Rules.StartingCash, "money in: " + Money(Economy.Yesterday.MoneyIn));
	EXPECT_TRUE(Economy.Yesterday.MoneyOut == 0, "no money out on day 1");
	EXPECT_TRUE(Economy.Yesterday.BagsSold == 3, "three bags sold");
	EXPECT_NEAR(Economy.Yesterday.GramsSold, Grams, 0.001f, "grams sold");
	EXPECT_TRUE(Economy.Yesterday.CashAtEnd == Economy.Cash, "cash at the end of the day");
	EXPECT_TRUE(Economy.Today.Day == 2 && Economy.Today.MoneyIn == 0, "day 2 starts a fresh ledger");
}

SIM_TEST("the lightest bag anybody takes: a hair less and nobody who orders can be sold it")
{
	const float Lightest = LightestBagTaken(Setup());
	float SmallestOrder = 1e9f;
	int WhoTakes = 0;
	for (int Index = 0; Index < static_cast<int>(Setup().Customers.size()); ++Index)
	{
		SmallestOrder = std::min(SmallestOrder, UsualGrams(Index));
		for (const float Grams : { Lightest, Lightest - 0.01f })
		{
			int Order = 0;
			FEconomy Economy = WithCustomerAtDoor(Index, Setup().Rules.StartingPricePerGram, 1, Order);
			FEvents Events;
			const bool bTaken = OfferBag(Economy, Setup(), Order, Bag(Grams), Events) != EOfferResult::BagTooLight;
			EXPECT_TRUE(!bTaken || Grams == Lightest, "nobody takes less than the lightest bag");
			WhoTakes += bTaken ? 1 : 0;
		}
	}
	EXPECT_GT(WhoTakes, 0, "somebody takes the lightest bag");
	EXPECT_LT(Lightest, SmallestOrder, "a little short is still taken");
	EXPECT_NEAR(SmallestOrderGrams(Setup()), SmallestOrder, 0.0001f, "the smallest bag anybody orders");
	FSetup Nobody = Setup();
	Nobody.Customers.clear();
	EXPECT_NEAR(LightestBagTaken(Nobody) + SmallestOrderGrams(Nobody), 0.f, 0.0001f, "nobody orders, so there's no such bag");
}

SIM_TEST("a regular only texts when their budget covers their usual bag, and it refills on payday")
{
	const int Lenny = Customer("Lenny");
	const FCustomer& Row = CustomerRow("Lenny");
	const FCents UsualBag = BagPrice(Row.PaysPerGram, UsualGrams(Lenny));
	const int Weeks = 4;
	const int Runs = 10;
	// Four weeks of selling to Lenny at one price. Returns the days a month he wanted to buy
	// but had too little money left before payday.
	const auto Month = [&](FCents Price, EHaggleAnswer Answer, double& OutBuysPerWeek)
	{
		int BlockedDays = 0;
		int Refills = 0;
		int Sales = 0;
		for (int Run = 1; Run <= Runs; ++Run)
		{
			FEconomy Economy = Fresh(static_cast<std::uint64_t>(Run));
			Economy.Cash = Dollars(10000); // rent is not what this test is about
			SetPricePerGram(Economy, Setup(), Price);
			FSeller Seller;
			Seller.Stock = 1000.f;
			Seller.HaggleAnswer = Answer;
			while (DayOf(Economy.Minute) <= Weeks * DaysPerWeek)
			{
				const FCustomerState Before = Economy.Customers[static_cast<size_t>(Lenny)];
				FEvents New;
				AdvanceTo(Economy, Setup(), Economy.Minute + 10, New);
				const FCustomerState After = Economy.Customers[static_cast<size_t>(Lenny)];
				const FEvents Caused = React(Economy, Seller, New);
				New.insert(New.end(), Caused.begin(), Caused.end());
				for (const FEvent& Event : New)
				{
					if (Event.Type == EEventType::OrderTexted && Event.Customer == Lenny)
					{
						EXPECT_GE(static_cast<double>(After.BudgetLeft), static_cast<double>(UsualBag), "Lenny's budget when he texts");
					}
					Sales += Event.Type == EEventType::SaleCompleted && Event.Customer == Lenny ? 1 : 0;
					if (Event.Type == EEventType::DayEnded)
					{
						if (WeekdayOf(Setup().Rules, DayOf(Economy.Minute)) == Row.PayDay)
						{
							EXPECT_TRUE(After.BudgetLeft == Row.WeeklyBudget, "Lenny's budget refills on payday");
							++Refills;
						}
						else if (Before.Urge >= 1.0 && Before.BudgetLeft < UsualBag)
						{
							++BlockedDays;
						}
					}
				}
			}
		}
		EXPECT_TRUE(Refills == Runs * Weeks, "a payday every week");
		OutBuysPerWeek = static_cast<double>(Sales) / (Runs * Weeks);
		return static_cast<double>(BlockedDays) / Runs;
	};
	double BuysAtStart = 0.0;
	double BuysAtLimit = 0.0;
	const double AtStart = Month(Setup().Rules.StartingPricePerGram, EHaggleAnswer::MeetInMiddle, BuysAtStart);
	const double AtLimit = Month(Row.HaggleLimitPerGram, EHaggleAnswer::Hold, BuysAtLimit);
	std::printf("    at the starting price Lenny buys %.1f times a week and goes %.1f days a month wanting with no money left\n", BuysAtStart, AtStart);
	std::printf("    at his limit, held, he buys %.1f times a week and goes %.1f days a month wanting with no money left\n", BuysAtLimit, AtLimit);
	EXPECT_GT(AtLimit, 0.0, "days a month Lenny wants to buy but has no money left, at his limit price");
	EXPECT_LE(BuysAtStart, static_cast<double>(Row.OrdersPerWeek) + 0.01, "Lenny's purchases a week stay at or below his OrdersPerWeek");
	EXPECT_LT(BuysAtLimit, BuysAtStart, "a pricier bag empties his budget sooner, so he buys less often");
}

// ---------------------------------------------------------------------------
// Rent

SIM_TEST("rent: a reminder the morning before, then on day 7 the rent comes out of the jar as the day ends")
{
	FEconomy Economy = Fresh();
	Economy.Cash = Dollars(500);
	FEvents Events;
	const int Rent = Data().BillIndex("Rent");
	const FBill& Bill = Setup().Bills[static_cast<size_t>(Rent)];
	EXPECT_TRUE(DaysUntilDue(Economy, Rent) == Bill.FirstDueDay - 1, "days to rent on day 1");
	AdvanceTo(Economy, Setup(), At(Bill.FirstDueDay + 1, Setup().Rules.WakeUpHour), Events);
	const auto Reminders = OfType(Events, EEventType::RentReminder);
	EXPECT_TRUE(Reminders.size() == 1, "one reminder");
	EXPECT_TRUE(!Reminders.empty() && Reminders[0].Minute == At(Bill.FirstDueDay - 1, Setup().Rules.WakeUpHour),
		"the reminder comes at wake-up the day before");
	EXPECT_TRUE(!Reminders.empty() && Reminders[0].Amount == Bill.Amount && Reminders[0].Line == ELine::RentReminder, "the reminder says how much");
	const auto Paid = OfType(Events, EEventType::BillPaid);
	EXPECT_TRUE(Paid.size() == 1 && Paid[0].Minute == At(Bill.FirstDueDay + 1, 0), "rent comes out at the end of the due day");
	EXPECT_TRUE(Economy.Cash == Dollars(500) - Bill.Amount, "the jar is down by the rent: " + Money(Economy.Cash));
	EXPECT_TRUE(Economy.Yesterday.Day == Bill.FirstDueDay && Economy.Yesterday.MoneyOut == Bill.Amount, "rent day's summary shows the rent as money out");
	EXPECT_TRUE(DaysUntilDue(Economy, Rent) == Bill.IntervalDays - 1, "the next rent is a week on");
	EXPECT_TRUE(!Economy.bEvicted, "not evicted");
}

SIM_TEST("rent due on day 2 is still reminded about: the run starts at the very minute the reminder comes")
{
	FSetup Early = Setup();
	const int Rent = Data().BillIndex("Rent");
	Early.Bills[static_cast<size_t>(Rent)].FirstDueDay = 2;
	const FMinute WakeUp = At(1, Early.Rules.WakeUpHour);
	for (const FMinute Start : { WakeUp, WakeUp + 90, WakeUp - 60 })
	{
		FEvents Events;
		FEconomy Economy = NewEconomy(Early, Start, 1, Events);
		AdvanceTo(Economy, Early, At(2, 23), Events);
		const auto Reminders = OfType(Events, EEventType::RentReminder);
		EXPECT_TRUE(Reminders.size() == 1 && Reminders[0].Bill == Rent && Reminders[0].Minute == std::max(Start, WakeUp),
			"one reminder on day 1, starting at minute " + std::to_string(Start) + ": " + std::to_string(Reminders.size()));
	}
}

SIM_TEST("a run that starts late owes no rent its first night: the first rent is at least a day ahead, on one of rent's own days")
{
	const int Rent = Data().BillIndex("Rent");
	const FBill& Bill = Setup().Bills[static_cast<size_t>(Rent)];
	for (int Day = 1; Day <= 3 * Bill.IntervalDays; ++Day)
	{
		const std::string On = "started on day " + std::to_string(Day);
		FEvents Events;
		FEconomy Economy = NewEconomy(Setup(), At(Day, 12), 1, Events);
		const int Due = Day + DaysUntilDue(Economy, Rent);
		EXPECT_TRUE(Due > Day && (Due - Bill.FirstDueDay) % Bill.IntervalDays == 0 && Due - Day <= std::max(Bill.IntervalDays, Bill.FirstDueDay),
			On + ", rent is due on day " + std::to_string(Due));
		Economy.Cash = 0;
		AdvanceTo(Economy, Setup(), At(Day + 1, 12), Events);
		EXPECT_TRUE(!Economy.bEvicted && OfType(Events, EEventType::BillMissed).empty(), On + ", the first night takes no rent");
		AdvanceTo(Economy, Setup(), At(Due + 1, 12), Events);
		EXPECT_TRUE(OfType(Events, EEventType::RentReminder).size() == 1, On + ", rent is reminded about once");
		EXPECT_TRUE(Economy.bEvicted, On + ", an empty jar on rent day still ends the run");
	}
}

SIM_TEST("too little cash on rent day ends the run with an eviction, and nothing happens after it")
{
	FEconomy Economy = Fresh(); // the starting cash can't pay the first rent without a sale
	FEvents Events;
	AdvanceTo(Economy, Setup(), At(9, 12), Events);
	const auto Evicted = OfType(Events, EEventType::Evicted);
	EXPECT_TRUE(Economy.bEvicted, "evicted");
	EXPECT_TRUE(Evicted.size() == 1 && Evicted[0].Minute == At(8, 0), "evicted as rent day ends");
	EXPECT_TRUE(!Evicted.empty() && Evicted[0].Line == ELine::EvictedPlain, "the plain eviction screen");
	EXPECT_TRUE(Economy.Cash == Setup().Rules.StartingCash, "the jar keeps what little it had");
	EXPECT_TRUE(Events.back().Type == EEventType::Evicted, "nothing happens after the eviction");
	FEvents After;
	AdvanceTo(Economy, Setup(), At(20, 0), After);
	EXPECT_TRUE(After.empty() && Economy.Orders.empty(), "the clock moving on changes nothing");
}

// ---------------------------------------------------------------------------
// Time, randomness and speed

SIM_TEST("a regular whose budget is exactly their usual bag still texts; a dollar less and they don't")
{
	for (const FCents Short : { FCents{ 0 }, Dollars(1.0) })
	{
		FSetup One = Setup();
		One.Customers = { CustomerRow("Lenny") };
		One.Customers[0].FirstDay = 1;
		One.Customers[0].WeeklyBudget = BagPrice(One.Customers[0].PaysPerGram, UsualGrams(Customer("Lenny"))) - Short;
		FEvents Events;
		const FEconomy Economy = NewEconomy(One, RunStart(), 1, Events);
		EXPECT_TRUE(Economy.Orders.size() == (Short == 0 ? 1u : 0u), Money(One.Customers[0].WeeklyBudget) + " to spend: got "
			+ std::to_string(Economy.Orders.size()) + " orders on the first day");
	}
}

SIM_TEST("open the door late and start to haggle, and they give you the whole door wait again to answer")
{
	const int Lenny = Customer("Lenny");
	const FCustomer& Row = CustomerRow("Lenny");
	const FMinute Wait = Setup().Rules.DoorWaitMinutes;
	int Id = 0;
	FEconomy Economy = WithCustomerAtDoor(Lenny, Row.HaggleLimitPerGram, 1, Id);
	FEvents Events;
	AdvanceTo(Economy, Setup(), Economy.Minute + Wait - 1, Events);
	const FMinute Opened = Economy.Minute;
	EXPECT_TRUE(OfferBag(Economy, Setup(), Id, Bag(UsualGrams(Lenny)), Events) == EOfferResult::Haggling, "they haggle at their limit");
	Events.clear();
	AdvanceTo(Economy, Setup(), Opened + Wait - 1, Events);
	EXPECT_TRUE(FindOrder(Economy, Id) != nullptr && OfType(Events, EEventType::VisitorLeft).empty(), "still there a minute before the wait is up");
	AdvanceTo(Economy, Setup(), Opened + Wait, Events);
	EXPECT_TRUE(FindOrder(Economy, Id) == nullptr && OfType(Events, EEventType::VisitorLeft).size() == 1, "then they go");
}

SIM_TEST("the server refuses a door answer that doesn't fit the order: no sale, haggle or goodbye before they knock, and no haggle nobody started")
{
	const int Lenny = Customer("Lenny");
	for (const EOrderStatus Status : { EOrderStatus::Planned, EOrderStatus::Texted, EOrderStatus::Accepted, EOrderStatus::AtDoor, EOrderStatus::Haggling })
	{
		int Id = 0;
		FEconomy Economy = WithCustomerAtDoor(Lenny, CustomerRow("Lenny").PaysPerGram, 1, Id);
		Economy.Orders[0].Status = Status;
		const FCents Cash = Economy.Cash;
		const std::string Where = "order status " + std::to_string(static_cast<int>(Status));
		FEvents Events;
		if (Status != EOrderStatus::Haggling)
		{
			for (const EHaggleAnswer Answer : { EHaggleAnswer::Hold, EHaggleAnswer::MeetInMiddle })
			{
				EXPECT_TRUE(AnswerHaggle(Economy, Setup(), Id, Answer, Events) == EOfferResult::NotAtDoor, "no haggle to answer, " + Where);
			}
		}
		if (Status != EOrderStatus::AtDoor)
		{
			EXPECT_TRUE(OfferBag(Economy, Setup(), Id, Bag(UsualGrams(Lenny)), Events) == EOfferResult::NotAtDoor, "nobody to hand a bag to, " + Where);
		}
		const bool bThere = Status == EOrderStatus::AtDoor || Status == EOrderStatus::Haggling;
		EXPECT_TRUE(Events.empty() && Economy.Cash == Cash && FindOrder(Economy, Id) != nullptr, "and nothing changed, " + Where);
		EXPECT_TRUE(SendAway(Economy, Setup(), Id, Events) == bThere, "only someone at the door can be sent away, " + Where);
		EXPECT_TRUE((FindOrder(Economy, Id) == nullptr) == bThere && Events.size() == (bThere ? 1u : 0u), "and only they leave, " + Where);
	}
}

SIM_TEST("a regular still haggling at midnight doesn't get a second order for the new day")
{
	const int Lenny = Customer("Lenny");
	int Id = 0;
	FEconomy Economy = WithCustomerAtDoor(Lenny, CustomerRow("Lenny").HaggleLimitPerGram, 1, Id);
	Economy.Minute = At(2, 23, 30);
	Economy.Today.Day = 2;
	Economy.Orders[0].LeaveMinute = At(3, 0, 30);
	Economy.Customers[static_cast<size_t>(Lenny)].Urge = 2.0; // wants another bag already
	FEvents Events;
	EXPECT_TRUE(OfferBag(Economy, Setup(), Id, Bag(UsualGrams(Lenny)), Events) == EOfferResult::Haggling, "haggling late at night");
	AdvanceTo(Economy, Setup(), At(3, 0, 1), Events);
	const auto Orders = std::count_if(Economy.Orders.begin(), Economy.Orders.end(), [Lenny](const FOrder& Order) { return Order.Customer == Lenny; });
	EXPECT_TRUE(Orders == 1 && FindOrder(Economy, Id) != nullptr, "one order, the one at the door: got " + std::to_string(Orders));
}

SIM_TEST("days of grace on the rent: it can go unpaid that many nights, paying in time starts the count again, and one night too many is an eviction")
{
	FSetup Kind = Setup();
	Kind.Rules.StartingCash = 0;
	Kind.Rules.EvictionDaysLate = 2;
	Kind.Customers.clear();
	EXPECT_TRUE(Kind.Bills.size() == 1, "version one has one bill");
	const FBill Rent = Kind.Bills[0];
	FEvents Events;
	FEconomy Economy = NewEconomy(Kind, RunStart(), 1, Events);
	AdvanceTo(Economy, Kind, At(Rent.FirstDueDay + 2, 12), Events);
	EXPECT_TRUE(!Economy.bEvicted && Economy.Bills[0].DaysLate == 2, "two nights late is forgiven");
	Economy.Cash = Rent.Amount;
	AdvanceTo(Economy, Kind, At(Rent.FirstDueDay + 3, 12), Events);
	EXPECT_TRUE(Economy.Cash == 0 && Economy.Bills[0].DaysLate == 0, "paid on the third night, and the count starts again");
	const int NextDue = Rent.FirstDueDay + Rent.IntervalDays;
	EXPECT_TRUE(Economy.Bills[0].NextDueDay == NextDue, "the next rent comes on its usual day");
	AdvanceTo(Economy, Kind, At(NextDue + 2, 12), Events);
	EXPECT_TRUE(!Economy.bEvicted, "two nights late again");
	FOrder Open;
	Open.Id = Economy.NextOrderId++;
	Open.Status = EOrderStatus::Accepted;
	Open.VisitMinute = At(NextDue + 4, 18);
	Economy.Orders.push_back(Open);
	AdvanceTo(Economy, Kind, At(NextDue + 3, 0), Events);
	EXPECT_TRUE(Economy.bEvicted && OfType(Events, EEventType::Evicted).size() == 1, "the third is one too many");
	EXPECT_TRUE(Economy.Orders.empty(), "and nobody is coming any more");
}

SIM_TEST("a night's sleep in one jump gives exactly what the clock gives ticking every minute")
{
	for (std::uint64_t Seed : { 1ull, 2ull, 99ull })
	{
		FEconomy Ticking = Fresh(Seed);
		FEconomy Hourly = Fresh(Seed);
		FEconomy Jumping = Fresh(Seed);
		FEvents A;
		FEvents B;
		FEvents C;
		const FMinute End = At(15, 9);
		while (Ticking.Minute < End)
		{
			AdvanceTo(Ticking, Setup(), Ticking.Minute + 1, A);
		}
		while (Hourly.Minute < End)
		{
			AdvanceTo(Hourly, Setup(), Hourly.Minute + 60, B);
		}
		AdvanceTo(Jumping, Setup(), End, C);
		EXPECT_TRUE(!A.empty(), "things happened");
		EXPECT_TRUE(SameEvents(A, B), "hour steps match minute steps, seed " + std::to_string(Seed));
		EXPECT_TRUE(SameEvents(A, C), "one big jump matches minute steps, seed " + std::to_string(Seed));
		EXPECT_TRUE(Ticking.RandomState == Jumping.RandomState && Ticking.Cash == Jumping.Cash, "the same state after the jump");
	}
}

SIM_TEST("three weeks of selling come out the same however often the clock ticks between the player's answers")
{
	// The game ticks the money side about once a real second and a night in one jump; a replayed
	// session jumps from one answer to the next. Lenny wants a bag every 4032 minutes exactly, so
	// adding that up in small steps must not land him a minute late and roll him another evening.
	struct FAnswer
	{
		FMinute Minute = 0;
		int OrderId = 0;
		bool bAtDoor = false;
	};
	const auto Give = [](FEconomy& Economy, const FAnswer& Answer, FEvents& Out)
	{
		const FOrder* Order = FindOrder(Economy, Answer.OrderId);
		if (Answer.bAtDoor && Order != nullptr)
		{
			FBag Bag;
			Bag.Grams = Setup().PackageSizes[static_cast<size_t>(Order->Package)].Grams;
			OfferBag(Economy, Setup(), Answer.OrderId, Bag, Out);
		}
		else
		{
			AnswerOrder(Economy, Setup(), Answer.OrderId, true, Out);
		}
	};
	int Different = 0;
	int Sales = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FEconomy Ticking = Fresh(Seed);
		Ticking.Cash = 1000000; // rent never ends the run
		FEconomy Jumping = Ticking;
		const FMinute End = At(22, 7);
		FEvents A, B;
		std::vector<FAnswer> Answers;
		for (size_t Seen = 0; Ticking.Minute < End;)
		{
			AdvanceTo(Ticking, Setup(), Ticking.Minute + 1, A);
			for (; Seen < A.size(); ++Seen)
			{
				if (A[Seen].Type == EEventType::OrderTexted || A[Seen].Type == EEventType::VisitorArrived)
				{
					Answers.push_back({ Ticking.Minute, A[Seen].OrderId, A[Seen].Type == EEventType::VisitorArrived });
					Give(Ticking, Answers.back(), A);
				}
				Sales += A[Seen].Type == EEventType::SaleCompleted ? 1 : 0;
			}
		}
		for (const FAnswer& Answer : Answers)
		{
			AdvanceTo(Jumping, Setup(), Answer.Minute, B);
			Give(Jumping, Answer, B);
		}
		AdvanceTo(Jumping, Setup(), End, B);
		Different += SameEvents(A, B) && Ticking.RandomState == Jumping.RandomState && Ticking.Cash == Jumping.Cash ? 0 : 1;
	}
	EXPECT_GT(Sales, 200, "plenty was sold");
	EXPECT_TRUE(Different == 0, std::to_string(Different) + " of 40 runs changed with the size of the clock's steps");
}

SIM_TEST("the same seed plays the same week; another seed moves the order times")
{
	const auto Week = [](std::uint64_t Seed)
	{
		const FWeekResult Result = PlayFirstWeek(WellKept, Seed);
		return Result.Events;
	};
	EXPECT_TRUE(SameEvents(Week(5), Week(5)), "seed 5 twice");
	EXPECT_TRUE(!SameEvents(Week(5), Week(6)), "seeds 5 and 6 differ");
}

SIM_TEST("seed to rent: a well-kept first plant pays the first rent; a neglected one can't")
{
	// The tuning target in docs/demo/one-room-demo.md: the first sale inside the first
	// 30 to 45 minutes of play, and a first rent that is tight but payable.
	const int Runs = 100;
	for (const FGrowerStyle* Style : { &WellKept, &Careless, &Neglected })
	{
		for (EHaggleAnswer Answer : { EHaggleAnswer::MeetInMiddle, EHaggleAnswer::Hold })
		{
			int Paid = 0;
			std::vector<FCents> Left;
			float Harvest = 0.f;
			float Sold = 0.f;
			int FirstSaleDay = 0;
			for (int Run = 0; Run < Runs; ++Run)
			{
				FSeller Seller;
				Seller.HaggleAnswer = Answer;
				const FWeekResult Result = PlayFirstWeek(*Style, static_cast<std::uint64_t>(Run) + 1, Seller);
				Harvest = Result.HarvestGrams;
				Sold += Result.GramsSold / Runs;
				FirstSaleDay = std::max(FirstSaleDay, Result.FirstSaleDay);
				if (Result.bPaidRent)
				{
					++Paid;
					Left.push_back(Result.CashAfterRent);
				}
				for (const FEvent& Event : Result.Events)
				{
					EXPECT_TRUE(Event.Type != EEventType::SaleCompleted || Event.Amount % 100 == 0, "every sale is whole dollars");
				}
			}
			std::printf("    %-10s plant, %-14s: %4.1f g harvested, %4.1f g sold, first sale by day %d, rent paid in %3d of %d runs, median %s left\n",
				Style->Name, Answer == EHaggleAnswer::Hold ? "holds price" : "meets halfway", Harvest, Sold, FirstSaleDay, Paid, Runs,
				Money(Median(Left)).c_str());
			if (Style == &WellKept)
			{
				EXPECT_GE(static_cast<double>(Paid), 0.8 * Runs, "runs where a well-kept plant pays the first rent");
				EXPECT_LE(static_cast<double>(Median(Left)), static_cast<double>(Dollars(120)), "the first rent stays tight: median cash left after it");
				EXPECT_TRUE(FirstSaleDay >= 4 && FirstSaleDay <= 5, "the first sale comes on day 4 or 5, 30 to 45 minutes into play");
			}
			if (Style == &Neglected)
			{
				EXPECT_LE(static_cast<double>(Paid), 0.2 * Runs, "runs where a neglected plant pays the first rent");
			}
		}
	}
}

SIM_TEST("100 first weeks of selling run in well under a second, money stays in whole cents and the jar never goes negative")
{
	const auto Start = std::chrono::steady_clock::now();
	for (std::uint64_t Seed = 1; Seed <= 100; ++Seed)
	{
		FEconomy Economy = Fresh(Seed);
		FSeller Seller;
		Seller.Stock = 30.f;
		FEvents Events;
		while (DayOf(Economy.Minute) <= 7 && !Economy.bEvicted)
		{
			PlayDay(Economy, Seller, Events, nullptr);
			EXPECT_GE(static_cast<double>(Economy.Cash), 0.0, "cash in the jar");
		}
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("    100 weeks in %.3f s\n", Seconds);
	EXPECT_SECONDS(Seconds, 1.0, "seconds for 100 weeks");
}

SIM_TEST("empty or nonsense data can't crash the model, and the setup check names the mistakes")
{
	FSetup Empty;
	FEvents Events;
	FEconomy Economy = NewEconomy(Empty, 0, 1, Events);
	AdvanceTo(Economy, Empty, At(30, 0), Events);
	EXPECT_TRUE(Economy.Cash == 0, "an empty setup runs without crashing");
	EXPECT_TRUE(OfferBag(Economy, Empty, 1, Bag(3.5f), Events) == EOfferResult::NotAtDoor, "offering to nobody does nothing");
	EXPECT_TRUE(!ValidateSetup(Empty).empty(), "an empty setup is reported");

	int Order = 0;
	FEconomy AtDoor = WithCustomerAtDoor(Customer("Kai"), Dollars(10), 1, Order);
	EXPECT_TRUE(OfferBag(AtDoor, Setup(), Order, Bag(std::nanf("")), Events) == EOfferResult::BagTooLight, "a broken bag weight is refused");
	EXPECT_TRUE(OfferBag(AtDoor, Setup(), Order, Bag(-3.f), Events) == EOfferResult::BagTooLight, "a negative bag weight is refused");

	FSetup Broken = Setup();
	Broken.Rules.VisitFirstHour = Broken.Rules.NightStartHour + 1;
	Broken.Customers[0].HaggleLimitPerGram = Broken.Customers[0].PaysPerGram - 1;
	Broken.Customers[1].WalkAwayChanceAtLimit = 1.5f;
	Broken.Rules.StartingPricePerGram = Broken.Rules.PlayerMaxPricePerGram + 100;
	const std::vector<std::string> Problems = ValidateSetup(Broken);
	for (const std::string& Problem : Problems)
	{
		std::printf("    caught: %s\n", Problem.c_str());
	}
	EXPECT_TRUE(Problems.size() == 4, "the setup check catches visits after night, a limit below the usual price, "
		"a walk-out chance above 1 and a starting price above the maximum");
	FEconomy Odd = NewEconomy(Broken, RunStart(), 1, Events);
	AdvanceTo(Odd, Broken, At(10, 0), Events);
	EXPECT_TRUE(Odd.Minute == At(10, 0), "even broken data runs to the end without hanging");
}

SIM_TEST("the setup check names a FirstTextBeforeHour that leaves no time for the first text, and the model still runs with one")
{
	const FRules& Rules = Setup().Rules;
	for (const int Hour : { 0, Rules.OrderTextFirstHour + 1, Rules.VisitFirstHour })
	{
		FSetup Fine = Setup();
		Fine.Rules.FirstTextBeforeHour = Hour;
		EXPECT_TRUE(ValidateSetup(Fine).empty(), "FirstTextBeforeHour " + std::to_string(Hour) + " is fine");
	}
	for (const int Hour : { -1, 1, Rules.OrderTextFirstHour, Rules.VisitFirstHour + 1, 99 })
	{
		FSetup Broken = Setup();
		Broken.Rules.FirstTextBeforeHour = Hour;
		const std::vector<std::string> Problems = ValidateSetup(Broken);
		EXPECT_TRUE(Problems.size() == 1 && Problems[0].find("FirstTextBeforeHour") != std::string::npos,
			"FirstTextBeforeHour " + std::to_string(Hour) + " is named as the one mistake");
		FEvents Ignored, Events;
		FEconomy Economy = NewEconomy(Broken, RunStart(), 1, Ignored);
		AdvanceTo(Economy, Broken, At(4, 0), Events);
		for (const FEvent& Text : OfType(Events, EEventType::OrderTexted))
		{
			EXPECT_TRUE(HourOf(Text.Minute) >= Rules.OrderTextFirstHour && HourOf(Text.Minute) < Rules.VisitFirstHour,
				"even then, texts keep to their window");
		}
	}
}

SIM_TEST("a bag handed over for a counter-offer is on the order until one event ends it: paid for, or they went without it")
{
	// What the bag system goes by (the comment above OfferBag): from Haggling until the order's one ending,
	// the bag is neither the player's to sell again nor the customer's.
	const int Lenny = Customer("Lenny");
	const FCents AtTheirLimit = CustomerRow("Lenny").HaggleLimitPerGram;
	const float Grams = UsualGrams(Lenny);
	const auto Endings = [Lenny](const FEvents& Events, int Id, EEventType& OutHow)
	{
		int Count = 0;
		for (const FEvent& Event : Events)
		{
			if (Event.OrderId == Id && Event.Customer == Lenny
				&& (Event.Type == EEventType::SaleCompleted || Event.Type == EEventType::WalkedAway || Event.Type == EEventType::VisitorLeft))
			{
				OutHow = Event.Type;
				++Count;
			}
		}
		return Count;
	};
	enum class EHow { Middle, Hold, SendAway, LeftStanding };
	bool bHeldPaid = false;
	bool bHeldWalked = false;
	for (const EHow How : { EHow::Middle, EHow::SendAway, EHow::LeftStanding, EHow::Hold })
	{
		for (std::uint64_t Seed = 1; Seed <= (How == EHow::Hold ? 40u : 1u); ++Seed)
		{
			int Id = 0;
			FEconomy Economy = WithCustomerAtDoor(Lenny, AtTheirLimit, Seed, Id);
			FEvents Events;
			EXPECT_TRUE(OfferBag(Economy, Setup(), Id, Bag(Grams), Events) == EOfferResult::Haggling, "they counter");
			const FOrder* Open = FindOrder(Economy, Id);
			EXPECT_TRUE(Open != nullptr && Open->Status == EOrderStatus::Haggling && Open->Bag.Grams == Grams, "the bag is on the order");
			EEventType Ending = EEventType::DayEnded;
			EXPECT_TRUE(Endings(Events, Id, Ending) == 0, "and nothing has ended yet");

			// A second bag for the same order isn't taken while the first is on it.
			FEvents Second;
			const FCents Jar = Economy.Cash;
			EXPECT_TRUE(OfferBag(Economy, Setup(), Id, Bag(Grams + 1.f), Second) == EOfferResult::NotAtDoor && Second.empty()
				&& FindOrder(Economy, Id) != nullptr && FindOrder(Economy, Id)->Bag.Grams == Grams, "no second bag for this order");

			Events.clear();
			switch (How)
			{
			case EHow::Middle: AnswerHaggle(Economy, Setup(), Id, EHaggleAnswer::MeetInMiddle, Events); break;
			case EHow::Hold: AnswerHaggle(Economy, Setup(), Id, EHaggleAnswer::Hold, Events); break;
			case EHow::SendAway: SendAway(Economy, Setup(), Id, Events); break;
			case EHow::LeftStanding: AdvanceTo(Economy, Setup(), Economy.Minute + 2 * Setup().Rules.DoorWaitMinutes + 1, Events); break;
			}
			EXPECT_TRUE(Endings(Events, Id, Ending) == 1 && FindOrder(Economy, Id) == nullptr, "one event ends it, and the order is gone");
			const bool bPaid = Ending == EEventType::SaleCompleted;
			EXPECT_TRUE(bPaid == (Economy.Cash > Jar), "the bag is theirs exactly when they paid");
			EXPECT_TRUE(How == EHow::Hold || bPaid == (How == EHow::Middle), "meeting in the middle sells it; sent away or left standing, they go without it");
			EXPECT_TRUE(How != EHow::SendAway && How != EHow::LeftStanding ? true : Ending == EEventType::VisitorLeft, "and going home empty-handed is VisitorLeft");
			bHeldPaid = bHeldPaid || (How == EHow::Hold && bPaid);
			bHeldWalked = bHeldWalked || (How == EHow::Hold && Ending == EEventType::WalkedAway);

			// Once it has ended, the order takes nothing and pays nothing more.
			const FCents After = Economy.Cash;
			Events.clear();
			EXPECT_TRUE(AnswerHaggle(Economy, Setup(), Id, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::NotAtDoor
				&& OfferBag(Economy, Setup(), Id, Bag(Grams), Events) == EOfferResult::NotAtDoor && !SendAway(Economy, Setup(), Id, Events)
				&& Events.empty() && Economy.Cash == After, "an order that is over can't be paid twice");
		}
	}
	EXPECT_TRUE(bHeldPaid && bHeldWalked, "holding your price ends both ways, each with its one event");
}

SIM_TEST("a text sent ahead for a player who was away moves one order and adds none, and the knock keeps its hour")
{
	int Moved = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		FEconomy Plain = Fresh(Seed);
		FEconomy Ahead = Fresh(Seed);
		FEvents PlainEvents;
		FEvents AheadEvents;
		for (int Day = 1; Day <= 7; ++Day)
		{
			AdvanceTo(Plain, Setup(), At(Day, Setup().Rules.WakeUpHour), PlainEvents);
			AdvanceTo(Ahead, Setup(), At(Day, Setup().Rules.WakeUpHour), AheadEvents);
			const size_t Before = OfType(AheadEvents, EEventType::OrderTexted).size();
			const bool bSent = TextAhead(Ahead, Setup(), AheadEvents);
			const auto Texts = OfType(AheadEvents, EEventType::OrderTexted);
			EXPECT_TRUE(Texts.size() == Before + (bSent ? 1 : 0), "one text at most, and only when it says so");
			if (bSent)
			{
				++Moved;
				EXPECT_TRUE(Texts.back().Minute == Ahead.Minute, "it arrives now");
				EXPECT_TRUE(!KeepsInTouch(Ahead, Setup(), Texts.back().Customer), "nobody says hello while their order is open");
			}
		}
		AdvanceTo(Plain, Setup(), At(8, Setup().Rules.WakeUpHour), PlainEvents);
		AdvanceTo(Ahead, Setup(), At(8, Setup().Rules.WakeUpHour), AheadEvents);
		const auto First = OfType(PlainEvents, EEventType::OrderTexted);
		const auto Second = OfType(AheadEvents, EEventType::OrderTexted);
		EXPECT_TRUE(First.size() == Second.size(), "nobody who was away hears from more regulars");
		std::vector<std::pair<FMinute, int>> FirstKnocks;
		std::vector<std::pair<FMinute, int>> SecondKnocks;
		for (const FEvent& Event : First)
		{
			FirstKnocks.emplace_back(Event.VisitMinute, Event.Customer);
		}
		for (const FEvent& Event : Second)
		{
			SecondKnocks.emplace_back(Event.VisitMinute, Event.Customer);
		}
		std::sort(FirstKnocks.begin(), FirstKnocks.end());
		std::sort(SecondKnocks.begin(), SecondKnocks.end());
		EXPECT_TRUE(FirstKnocks == SecondKnocks, "the same knocks at the same hours, seed " + std::to_string(Seed));
	}
	EXPECT_GT(static_cast<double>(Moved), 60.0, "texts sent ahead over 40 weeks");
}

// ---- The grower's cut: what a regular pays moves with the harvest's score (docs/proposals/perfect-weed-simulator.md)

namespace
{
	const SimTest::FEconomyData& CutData()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "GrowersCut");
		return Loaded;
	}

	const FSetup& Cut()
	{
		return CutData().Setup;
	}

	// A bag of a regular's usual size whose bud scores this much.
	FBag Scored(int CustomerIndex, float Score)
	{
		FBag Out = Bag(UsualGrams(CustomerIndex));
		Out.Score = Score;
		return Out;
	}

	float ScoreAt(PlantSim::EGrade Grade)
	{
		return Cut().GradeAtScore[static_cast<int>(Grade)];
	}
}

SIM_TEST("a preset plays the rows of its version and of the slices it lists, and no others")
{
	EXPECT_TRUE(PresetRows::Lists("GrowersCut", "GrowersCut") && PresetRows::Lists("Other + GrowersCut", "GrowersCut")
		&& PresetRows::Lists("Other+GrowersCut ", "Other"), "a list is names with + between them");
	EXPECT_TRUE(!PresetRows::Lists("", "") && !PresetRows::Lists("GrowersCut", "") && !PresetRows::Lists("GrowersCut", "Grower")
		&& !PresetRows::Lists("", "GrowersCut"), "an empty name or part of a name is in no list");
	EXPECT_TRUE(PresetRows::InPlay(1, "", 1, ""), "a version one row");
	EXPECT_TRUE(!PresetRows::InPlay(4, "", 1, "GrowersCut") && !PresetRows::InPlay(4, "GrowersCut", 1, ""), "a later row with no listed slice");
	EXPECT_TRUE(PresetRows::InPlay(4, "GrowersCut", 1, "GrowersCut"), "a later row whose slice is listed");
}

SIM_TEST("the grower's cut brings every grade price and the price that follows the score; version one has neither")
{
	for (const std::string& Problem : CutData().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	EXPECT_TRUE(ValidateSetup(Cut()).empty(), "the grower's cut's selling numbers make sense");
	EXPECT_TRUE(Cut().Rules.bPriceFollowsScore && !Setup().Rules.bPriceFollowsScore, "only the cut's preset switches it on");
	float Last = -1.f;
	for (int Grade = 0; Grade < GradeCount; ++Grade)
	{
		EXPECT_TRUE(Cut().GradeAtScore[Grade] > Last, "each better grade is paid at a higher score");
		Last = Cut().GradeAtScore[Grade];
		EXPECT_TRUE(Setup().GradeMultiplier[Grade] == 1.f, "version one still prices every grade alike");
	}
}

SIM_TEST("what a bag is worth moves point by point with its score, level past the ends, and goes by grade elsewhere")
{
	const int Lenny = Customer("Lenny");
	const float Good = ScoreAt(PlantSim::EGrade::Good);
	const float Loud = ScoreAt(PlantSim::EGrade::Loud);
	EXPECT_NEAR(QualityPriceScale(Cut(), Scored(Lenny, Good)), 1.0, 1e-6, "the usual bud is worth the usual price");
	EXPECT_NEAR(QualityPriceScale(Cut(), Scored(Lenny, Loud)), Cut().GradeMultiplier[static_cast<int>(PlantSim::EGrade::Loud)], 1e-6,
		"a grade's own point pays its own multiplier");
	EXPECT_NEAR(QualityPriceScale(Cut(), Scored(Lenny, 0.5f * (Good + Loud))),
		0.5f * (1.f + Cut().GradeMultiplier[static_cast<int>(PlantSim::EGrade::Loud)]), 1e-6, "half way between two points, half way between their prices");
	float Before = 0.f;
	for (int Score = 0; Score <= 100; ++Score)
	{
		const float Scale = QualityPriceScale(Cut(), Scored(Lenny, static_cast<float>(Score)));
		EXPECT_TRUE(Scale >= Before, "a better bud is never worth less");
		if (static_cast<float>(Score) > ScoreAt(PlantSim::EGrade::Shake) && static_cast<float>(Score) <= ScoreAt(PlantSim::EGrade::Exotic))
		{
			EXPECT_TRUE(Scale > Before, "every point counts between the first and last");
		}
		Before = Scale;
	}
	EXPECT_NEAR(QualityPriceScale(Cut(), Scored(Lenny, 0.f)), Cut().GradeMultiplier[0], 1e-6, "level under the first point");
	EXPECT_NEAR(QualityPriceScale(Cut(), Scored(Lenny, 100.f)), Cut().GradeMultiplier[GradeCount - 1], 1e-6, "level over the last");
	EXPECT_NEAR(QualityPriceScale(Setup(), Scored(Lenny, Loud)), 1.0, 1e-6, "version one pays by grade whatever the score");
	EXPECT_NEAR(QualityPriceScale(Cut(), Bag(1.f)), 1.0, 1e-6, "a bag with no score goes by its grade");
}

SIM_TEST("at the same asking price, a better bud sells where a worse one is haggled over")
{
	const int Lenny = Customer("Lenny");
	const FCents Ask = Dollars(10.0);
	FEvents Events;
	int Order = 0;
	FEconomy Good = WithCustomerAtDoor(Lenny, Ask, 1, Order);
	EXPECT_TRUE(OfferBag(Good, Cut(), Order, Scored(Lenny, ScoreAt(PlantSim::EGrade::Loud)), Events) == EOfferResult::Sold,
		"a well grown bud sells at once at a price over their usual");
	FEconomy Plain = WithCustomerAtDoor(Lenny, Ask, 1, Order);
	EXPECT_TRUE(OfferBag(Plain, Cut(), Order, Scored(Lenny, ScoreAt(PlantSim::EGrade::Good)), Events) == EOfferResult::Haggling,
		"the usual bud at the same price is haggled over, as in version one");
	EXPECT_TRUE(!IsFinalOffer(Plain, Cut(), Order), "that haggle can still go either way");
}

SIM_TEST("a regular who finds the bud worse than its price names theirs once: take it, or lose the sale")
{
	const int Lenny = Customer("Lenny");
	const FCents Ask = Dollars(10.0); // fine for the usual bud: under their limit
	const FBag Weak = Scored(Lenny, ScoreAt(PlantSim::EGrade::Mids));
	const FCents Worth = BagPrice(static_cast<FCents>(std::llround(static_cast<double>(CustomerRow("Lenny").PaysPerGram)
		* static_cast<double>(QualityPriceScale(Cut(), Weak)))), UsualGrams(Lenny));
	for (const EHaggleAnswer Answer : { EHaggleAnswer::MeetInMiddle, EHaggleAnswer::Hold })
	{
		for (std::uint64_t Seed = 1; Seed <= 50; ++Seed)
		{
			FEvents Events;
			int Order = 0;
			FEconomy Economy = WithCustomerAtDoor(Lenny, Ask, Seed, Order);
			const FCents Cash = Economy.Cash;
			EXPECT_TRUE(OfferBag(Economy, Cut(), Order, Weak, Events) == EOfferResult::Haggling, "they name their price instead of leaving");
			const FOrder* Open = FindOrder(Economy, Order);
			EXPECT_TRUE(Open != nullptr && Open->OfferPrice == Worth && Open->MiddlePrice == Worth, "their price is what this bud is worth to them");
			EXPECT_TRUE(IsFinalOffer(Economy, Cut(), Order), "and it is the only one");
			const EOfferResult Result = AnswerHaggle(Economy, Cut(), Order, Answer, Events);
			if (Answer == EHaggleAnswer::MeetInMiddle)
			{
				EXPECT_TRUE(Result == EOfferResult::Sold && Economy.Cash == Cash + Worth, "taking their price sells at it");
			}
			else
			{
				EXPECT_TRUE(Result == EOfferResult::WalkedAway && Economy.Cash == Cash, "holding out loses the sale every time");
			}
		}
	}
	FEvents Events;
	int Order = 0;
	FEconomy Greedy = WithCustomerAtDoor(Lenny, Dollars(23.0), 1, Order);
	EXPECT_TRUE(OfferBag(Greedy, Cut(), Order, Weak, Events) == EOfferResult::WalkedAway, "more than double their most sends them off");
	FEconomy Old = WithCustomerAtDoor(Lenny, Dollars(20.0), 1, Order);
	EXPECT_TRUE(OfferBag(Old, Setup(), Order, Weak, Events) == EOfferResult::WalkedAway, "version one is as it was");
}

SIM_TEST("a regular asked more than their most names a price under their usual once, however good the bud, until the ask is silly")
{
	const int Lenny = Customer("Lenny");
	const FBag Good = Scored(Lenny, ScoreAt(PlantSim::EGrade::Good));
	const FCents Usual = BagPrice(CustomerRow("Lenny").PaysPerGram, UsualGrams(Lenny));
	const FCents Named = (Usual * 9 / 10) / 100 * 100; // nine tenths of it, down to a whole dollar
	// The trap this closes: $12 a gram is over Lenny's $11, and he used to leave every single time.
	for (const double Asked : { 12.0, 16.0, 22.0 })
	{
		FEvents Events;
		int Order = 0;
		FEconomy Economy = WithCustomerAtDoor(Lenny, Dollars(Asked), 1, Order);
		const FCents Cash = Economy.Cash;
		EXPECT_TRUE(OfferBag(Economy, Cut(), Order, Good, Events) == EOfferResult::Haggling, "they name a price instead of leaving");
		EXPECT_TRUE(IsFinalOffer(Economy, Cut(), Order), "it is their only one");
		EXPECT_TRUE(!Events.empty() && Events.back().MemoryLine == "AskedTooMuch" && Events.back().Amount == Named,
			"they say it's the price, and name a price under their usual");
		EXPECT_TRUE(AnswerHaggle(Economy, Cut(), Order, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::Sold
			&& Economy.Cash == Cash + Named && Named < Usual, "taking it sells at it: less than asking their usual gets");
	}
	FEvents Events;
	int Order = 0;
	FEconomy Silly = WithCustomerAtDoor(Lenny, Dollars(22.25), 1, Order);
	EXPECT_TRUE(OfferBag(Silly, Cut(), Order, Good, Events) == EOfferResult::WalkedAway, "over double their most, they leave");
	FSetup Off = Cut();
	Off.Haggle.Rules.NamesPriceUpToShare = 0.f;
	FEconomy Economy = WithCustomerAtDoor(Lenny, Dollars(12.0), 1, Order);
	EXPECT_TRUE(OfferBag(Economy, Off, Order, Good, Events) == EOfferResult::WalkedAway, "at 0 in the table they leave, as before");
}

SIM_TEST("asking too much doesn't buy a thin bag: a bag that shows short comes off the price they name")
{
	const int Lenny = Customer("Lenny");
	const float Score = ScoreAt(PlantSim::EGrade::Good);
	FBag Thin = Scored(Lenny, Score);
	Thin.Grams = 0.78f * UsualGrams(Lenny); // short enough to see, not so short it is the wrong bag
	const FCents Usual = BagPrice(CustomerRow("Lenny").PaysPerGram, UsualGrams(Lenny));
	FEvents Events;
	int Order = 0;
	FEconomy Economy = WithCustomerAtDoor(Lenny, Dollars(12.0), 1, Order);
	Economy.Orders.back().Haggle.Dice = 1; // a real order rolls its dice when it's placed
	const EOfferResult Result = OfferBag(Economy, Cut(), Order, Thin, Events);
	const FOrder* Open = FindOrder(Economy, Order);
	EXPECT_TRUE(Result == EOfferResult::Haggling && Open != nullptr && Open->OfferPrice < (Usual * 9 / 10) / 100 * 100,
		"they pay less for it than for a full bag asked too high");
	// Weak bud at a fair price is the other final offer, and a short bag comes off that one too.
	FBag Weak = Scored(Lenny, ScoreAt(PlantSim::EGrade::Mids));
	FEconomy Full = WithCustomerAtDoor(Lenny, Dollars(10.0), 1, Order);
	Full.Orders.back().Haggle.Dice = 1;
	OfferBag(Full, Cut(), Order, Weak, Events);
	const FCents ForFull = FindOrder(Full, Order) != nullptr ? FindOrder(Full, Order)->OfferPrice : 0;
	Weak.Grams = 0.78f * UsualGrams(Lenny);
	FEconomy Short = WithCustomerAtDoor(Lenny, Dollars(10.0), 1, Order);
	Short.Orders.back().Haggle.Dice = 1;
	OfferBag(Short, Cut(), Order, Weak, Events);
	EXPECT_TRUE(FindOrder(Short, Order) != nullptr && FindOrder(Short, Order)->OfferPrice < ForFull, "a short bag of weak bud is paid for by weight");
}

// ---- The grower's cut: a moldy bag at the door, and the Plumber's branch (same design page)

SIM_TEST("in the grower's cut a moldy bag is refused at the door and stays yours; version one takes it as before")
{
	const int Lenny = Customer("Lenny");
	const FCents Price = CustomerRow("Lenny").PaysPerGram; // a price they pay without a word
	// The page's half turns the line on: it has to have words for a refusal first.
	FSetup Strict = Cut();
	Strict.Rules.RefuseBelowSafety = 70.f;
	const float Line = Strict.Rules.RefuseBelowSafety;
	EXPECT_TRUE(Setup().Rules.RefuseBelowSafety == 0.f, "version one has no line");
	FBag Moldy = Bag(UsualGrams(Lenny));
	Moldy.Safety = Line - 1.f;

	FEvents Events;
	int Order = 0;
	FEconomy Economy = WithCustomerAtDoor(Lenny, Price, 1, Order);
	const FCents Cash = Economy.Cash;
	EXPECT_TRUE(OfferBag(Economy, Strict, Order, Moldy, Events) == EOfferResult::BagMoldy, "a moldy bag is refused");
	const FOrder* Open = FindOrder(Economy, Order);
	EXPECT_TRUE(Events.empty() && Economy.Cash == Cash && Economy.Today.BagsSold == 0 && Open != nullptr
		&& Open->Status == EOrderStatus::AtDoor && Open->Bag.Grams == 0.f, "nothing changes: they're still at the door");
	Moldy.Safety = std::nanf("");
	EXPECT_TRUE(OfferBag(Economy, Strict, Order, Moldy, Events) == EOfferResult::BagMoldy, "a safety that isn't a number is refused too");
	Moldy.Safety = Line;
	EXPECT_TRUE(OfferBag(Economy, Strict, Order, Moldy, Events) == EOfferResult::Sold, "a bag right on the line sells");

	FBag Crumb = Bag(0.1f);
	Crumb.Safety = 0.f;
	Economy = WithCustomerAtDoor(Lenny, Price, 1, Order);
	EXPECT_TRUE(OfferBag(Economy, Strict, Order, Crumb, Events) == EOfferResult::BagTooLight, "the weight is looked at first");
	Moldy.Safety = 0.f;
	EXPECT_TRUE(OfferBag(Economy, Setup(), Order, Moldy, Events) == EOfferResult::Sold, "version one is as it was");
}

SIM_TEST("the grower's cut comes with a branch from the Plumber, about an eighth once dry; version one with none")
{
	const FRules& Rules = Cut().Rules;
	const int Eighth = CutData().PackageIndex("Eighth");
	EXPECT_TRUE(Eighth >= 0, "the cut sells eighths");
	EXPECT_NEAR(Rules.BranchGrams, Eighth >= 0 ? Cut().PackageSizes[static_cast<size_t>(Eighth)].Grams : 0.f, 0.5, "about an eighth once dry");

	const PlantSim::FStrain& Strain = PlantData().Strain("ShortNotice");
	PlantSim::FRules Plants = PlantData().RulesRow("GrowersCut");
	Plants.WetMoisture = 0.75f; // the page's half turns cutting wet on
	PlantSim::FBatch Branch;
	EXPECT_TRUE(PlantSim::GiftBranch(Strain, Plants, Rules.BranchGrams, Rules.BranchQuality, Branch), "a page can hang it");
	EXPECT_NEAR(Branch.DryGrams / (1.f - Plants.DryMoisture), Rules.BranchGrams, 1e-4, "it dries to the preset's weight");
	EXPECT_GT(PlantSim::WeightGrams(Branch), Rules.BranchGrams, "it comes fresh cut, so it weighs more today");
	EXPECT_TRUE(!PlantSim::GiftBranch(Strain, Plants, Setup().Rules.BranchGrams, Setup().Rules.BranchQuality, Branch), "version one gives no branch");

	FSetup Odd = Cut();
	Odd.Rules.BranchQuality = 0.f;
	Odd.Rules.RefuseBelowSafety = 170.f;
	EXPECT_TRUE(ValidateSetup(Odd).size() == 2, "the setup check names a branch with no quality and a line above any score");
}

SIM_TEST("a final offer is still final after quitting and starting again")
{
	const int Lenny = Customer("Lenny");
	FEvents Events;
	int Order = 0;
	FEconomy Economy = WithCustomerAtDoor(Lenny, Dollars(10.0), 1, Order);
	EXPECT_TRUE(OfferBag(Economy, Cut(), Order, Scored(Lenny, ScoreAt(PlantSim::EGrade::Mids)), Events) == EOfferResult::Haggling, "a weak bud gets their one price");

	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, Cut());
	FSetup Retuned = Cut(); // a later build, where this customer would now go far higher
	Retuned.Customers[static_cast<size_t>(Lenny)].HaggleLimitPerGram = Dollars(30.0);
	FEconomy Loaded = Fresh(999);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, Retuned, Loaded, Notes, Problem), "it loads: " + Problem);
	EXPECT_TRUE(IsFinalOffer(Loaded, Retuned, Order), "the price named is still their only one");
	EXPECT_TRUE(AnswerHaggle(Loaded, Retuned, Order, EHaggleAnswer::Hold, Events) == EOfferResult::WalkedAway, "and holding out still loses the sale");
}
