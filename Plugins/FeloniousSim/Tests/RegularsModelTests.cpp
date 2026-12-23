// Automated tests for regulars who remember (demo version 3): trust, memories
// and what they change. They read the real data tables in Data/, played as
// version 3: VersionOne's rules with the customers, bag sizes and trust tables
// of version 3 (see LoadEconomyData). Run them with: bash Tools/test-sim.sh
//
// Like the selling tests, most compare two situations that differ in one thing
// (a light bag against an exact one, a trusted regular against a wary one), so
// retuning a table only breaks a test if memory stops making sense.

#include "DoorWatch.h"
#include "EconomyData.h"
#include "EconomyFingerprint.h"
#include "PreRollData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Economy/RegularsModel.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/SaveSections.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <map>
#include <regex>
#include <set>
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

	const SimTest::FEconomyData& V1Data()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne");
		return Loaded;
	}

	// Version one's selling tables as they were when the memory code was written, so the
	// "unchanged" test is about the code, not today's balance (see Tests/Fixtures/EconomyVersion1).
	const SimTest::FEconomyData& FrozenV1Data()
	{
		static const SimTest::FEconomyData Loaded =
			SimTest::LoadEconomyData(RepoRoot() + "/Plugins/FeloniousSim/Tests/Fixtures/EconomyVersion1", "VersionOne");
		return Loaded;
	}

	const SimTest::FEconomyData& V2Data()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 2);
		return Loaded;
	}

	const SimTest::FEconomyData& V3Data()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 3);
		return Loaded;
	}

	const FSetup& V3()
	{
		return V3Data().Setup;
	}

	const FTrustRules& Rules()
	{
		return V3().Trust.Rules;
	}

	const FTrustEventRule& Rule(ETrustEvent Event)
	{
		return V3().Trust.Rule(Event);
	}

	int Who(const char* Name)
	{
		const int Index = V3Data().CustomerIndex(Name);
		EXPECT_TRUE(Index >= 0, std::string("customer row missing: ") + Name);
		return Index;
	}

	FMinute At(int Day, int Hour, int Minute = 0)
	{
		return StartOfDay(Day) + Hour * MinutesPerHour + Minute;
	}

	FEconomy Fresh(std::uint64_t Seed, const FSetup& Setup = V3())
	{
		FEvents Ignored;
		return NewEconomy(Setup, At(1, Setup.Rules.WakeUpHour), Seed, Ignored);
	}

	float Usual(int Customer)
	{
		return V3().PackageSizes[static_cast<size_t>(V3().Customers[static_cast<size_t>(Customer)].UsualOrder)].Grams;
	}

	FBag Bag(float Grams, PlantSim::EGrade Grade = PlantSim::EGrade::Good)
	{
		FBag Out;
		Out.Grams = Grams;
		Out.Grade = Grade;
		return Out;
	}

	FRegular& RegularOf(FEconomy& Economy, int Customer)
	{
		return Economy.Regulars[static_cast<size_t>(Customer)];
	}

	std::vector<FEvent> Of(const FEvents& Events, EEventType Type, int Customer = -1)
	{
		std::vector<FEvent> Out;
		for (const FEvent& Event : Events)
		{
			if (Event.Type == Type && (Customer < 0 || Event.Customer == Customer))
			{
				Out.push_back(Event);
			}
		}
		return Out;
	}

	// The first event of this type from this customer at or after From, or null.
	const FEvent* FirstFrom(const FEvents& Events, EEventType Type, int Customer, FMinute From)
	{
		for (const FEvent& Event : Events)
		{
			if (Event.Type == Type && Event.Customer == Customer && Event.Minute >= From)
			{
				return &Event;
			}
		}
		return nullptr;
	}

	bool RemembersAt(const FEvents& Events, int Customer, ETrustEvent What, FMinute From, FMinute To)
	{
		for (const FEvent& Event : Events)
		{
			if (Event.Type == EEventType::Remembered && Event.Customer == Customer && Event.TrustEvent == What
				&& Event.Minute >= From && Event.Minute <= To)
			{
				return true;
			}
		}
		return false;
	}

	double TrustChangeBetween(const FEvents& Events, int Customer, FMinute From, FMinute To)
	{
		double Sum = 0.0;
		for (const FEvent& Event : Events)
		{
			if (Event.Type == EEventType::Remembered && Event.Customer == Customer && Event.Minute >= From && Event.Minute <= To)
			{
				Sum += Event.TrustChange;
			}
		}
		return Sum;
	}

	std::string Money(FCents Cents)
	{
		char Buffer[32];
		std::snprintf(Buffer, sizeof(Buffer), "$%.2f", static_cast<double>(Cents) / 100.0);
		return Buffer;
	}

	// Puts an order from this customer on the phone: they text at TextMinute and will
	// knock at VisitMinute if you accept. Any open order of theirs is dropped first.
	int PlaceOrder(FEconomy& Economy, int Customer, FMinute TextMinute, FMinute VisitMinute,
		EOrderStatus Status = EOrderStatus::Planned, bool bOnCredit = false)
	{
		Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
			[Customer](const FOrder& Order) { return Order.Customer == Customer; }), Economy.Orders.end());
		FOrder Order;
		Order.Id = Economy.NextOrderId++;
		Order.Customer = Customer;
		Order.Package = V3().Customers[static_cast<size_t>(Customer)].UsualOrder;
		Order.Status = Status;
		Order.bFirstOrder = !Economy.Customers[static_cast<size_t>(Customer)].bHasTexted;
		Order.bOnCredit = bOnCredit;
		Order.TextMinute = TextMinute;
		Order.VisitMinute = VisitMinute;
		Economy.Orders.push_back(Order);
		return Order.Id;
	}

	// Brings this customer to the door right now (an order already accepted), and returns its id.
	int KnockNow(FEconomy& Economy, int Customer, FEvents& All)
	{
		const int Id = PlaceOrder(Economy, Customer, Economy.Minute, Economy.Minute, EOrderStatus::Accepted);
		AdvanceTo(Economy, V3(), Economy.Minute, All);
		return Id;
	}

	// Hands over a bag and meets any haggle in the middle.
	EOfferResult Serve(FEconomy& Economy, int OrderId, const FBag& Offered, FEvents& All)
	{
		EOfferResult Result = OfferBag(Economy, V3(), OrderId, Offered, All);
		if (Result == EOfferResult::Haggling)
		{
			Result = AnswerHaggle(Economy, V3(), OrderId, EHaggleAnswer::MeetInMiddle, All);
		}
		return Result;
	}

	// -----------------------------------------------------------------------
	// A steady player for whole-week runs: answers every text and opens the door after
	// set delays, bags each order as a policy says, and meets every haggle halfway.

	struct FSteady
	{
		std::function<float(int Customer, int Day)> BagGrams; // empty: the exact weight ordered
		std::function<PlantSim::EGrade(int Customer, int Day)> BagGrade; // empty: Good
		std::function<float(int Customer, int Day)> BagSafety; // empty: 100, a clean bag
		FMinute ReplyAfter = 0;    // minutes from the buzz to the answer
		FMinute OpenAfter = 0;     // minutes from the knock to opening the door
		bool bAcceptCredit = true; // say yes to "can I pay later?"
		bool bGivesSamples = false; // hand everybody a free half gram whenever they'll take one
		int* Given = nullptr;       // counts the samples taken, if set
	};

	void Play(FEconomy& Economy, const FSetup& Setup, const FSteady& Player, FMinute Until, FEvents& All)
	{
		std::map<int, FMinute> Replies;
		std::map<int, bool> Accept;
		std::map<int, FMinute> Doors;
		for (FMinute Minute = Economy.Minute; Minute <= Until; ++Minute)
		{
			FEvents Events;
			AdvanceTo(Economy, Setup, Minute, Events);
			size_t Seen = 0;
			bool bActed = true;
			while (bActed)
			{
				for (; Seen < Events.size(); ++Seen)
				{
					const FEvent Event = Events[Seen];
					if (Event.Type == EEventType::OrderTexted)
					{
						Replies[Event.OrderId] = Minute + Player.ReplyAfter;
						Accept[Event.OrderId] = !Event.bOnCredit || Player.bAcceptCredit;
					}
					else if (Event.Type == EEventType::VisitorArrived)
					{
						Doors[Event.OrderId] = Minute + Player.OpenAfter;
					}
				}
				bActed = false;
				for (auto It = Replies.begin(); It != Replies.end();)
				{
					if (It->second <= Minute)
					{
						AnswerOrder(Economy, Setup, It->first, Accept[It->first], Events);
						It = Replies.erase(It);
						bActed = true;
					}
					else
					{
						++It;
					}
				}
				for (auto It = Doors.begin(); It != Doors.end();)
				{
					if (It->second > Minute)
					{
						++It;
						continue;
					}
					const int OrderId = It->first;
					It = Doors.erase(It);
					bActed = true;
					const FOrder* Order = FindOrder(Economy, OrderId);
					if (Order == nullptr || Order->Status != EOrderStatus::AtDoor)
					{
						continue;
					}
					const int Day = DayOf(Minute);
					const float Ordered = Setup.PackageSizes[static_cast<size_t>(Order->Package)].Grams;
					FBag Offered;
					Offered.Grams = Player.BagGrams ? Player.BagGrams(Order->Customer, Day) : Ordered;
					Offered.Grade = Player.BagGrade ? Player.BagGrade(Order->Customer, Day) : PlantSim::EGrade::Good;
					Offered.Safety = Player.BagSafety ? Player.BagSafety(Order->Customer, Day) : 100.f;
					if (Player.bGivesSamples)
					{
						FBag Free = Offered;
						Free.Grams = 0.5f;
						const bool bTaken = GiveSample(Economy, Setup, OrderId, Free, Events) == ESampleResult::Taken;
						if (Player.Given != nullptr)
						{
							*Player.Given += bTaken ? 1 : 0;
						}
					}
					if (OfferBag(Economy, Setup, OrderId, Offered, Events) == EOfferResult::Haggling)
					{
						AnswerHaggle(Economy, Setup, OrderId, EHaggleAnswer::MeetInMiddle, Events);
					}
				}
			}
			All.insert(All.end(), Events.begin(), Events.end());
		}
	}

	std::string ReadFile(const std::string& Path)
	{
		std::ifstream File(Path);
		std::stringstream Text;
		Text << File.rdbuf();
		return Text.str();
	}

	bool SameEvent(const FEvent& X, const FEvent& Y)
	{
		return X.Type == Y.Type && X.Minute == Y.Minute && X.OrderId == Y.OrderId && X.Customer == Y.Customer
			&& X.Package == Y.Package && X.Bill == Y.Bill && X.Amount == Y.Amount && X.Grams == Y.Grams
			&& X.VisitMinute == Y.VisitMinute && X.bFirstVisit == Y.bFirstVisit && X.Line == Y.Line && X.BagLine == Y.BagLine
			&& X.MemoryLine == Y.MemoryLine && X.TrustEvent == Y.TrustEvent && X.TrustChange == Y.TrustChange
			&& X.Friend == Y.Friend && X.bOnCredit == Y.bOnCredit;
	}

	bool SameRegular(const FRegular& A, const FRegular& B)
	{
		if (A.Trust != B.Trust || A.bHasBought != B.bHasBought || A.LastPaidPerGram != B.LastPaidPerGram || A.LastGrade != B.LastGrade
			|| A.Owed != B.Owed || A.bAskedCreditThisWeek != B.bAskedCreditThisWeek || A.bIntroduced != B.bIntroduced
			|| A.IntroducedDay != B.IntroducedDay || A.SickMinute != B.SickMinute || A.WellDay != B.WellDay
			|| A.SampleMinute != B.SampleMinute || A.SampleGrade != B.SampleGrade
			|| A.Memories.size() != B.Memories.size())
		{
			return false;
		}
		for (size_t Index = 0; Index < A.Memories.size(); ++Index)
		{
			const FMemory& X = A.Memories[Index];
			const FMemory& Y = B.Memories[Index];
			if (X.Event != Y.Event || X.Minute != Y.Minute || X.Strength != Y.Strength || X.Detail != Y.Detail
				|| X.LastSaidInTextDay != Y.LastSaidInTextDay || X.LastSaidAtDoorDay != Y.LastSaidAtDoorDay)
			{
				return false;
			}
		}
		return true;
	}

	// A day-2 visit from Lenny, then a steady week. Short is how many grams light his day-2 bag is.
	FEconomy LennyWeek(float Short, FEvents& All)
	{
		const int Lenny = Who("Lenny");
		FEconomy Economy = Fresh(3);
		PlaceOrder(Economy, Lenny, At(2, 14), At(2, 19));
		FSteady Player;
		Player.BagGrams = [Lenny, Short](int Customer, int Day)
		{
			return Customer == Lenny && Day == 2 ? Usual(Lenny) - Short : Usual(Customer);
		};
		Play(Economy, V3(), Player, At(10, 0), All);
		return Economy;
	}
}

// ---------------------------------------------------------------------------
// Off before version 3

SIM_TEST("versions 1 and 2 play exactly as they did before regulars could remember")
{
	for (const SimTest::FEconomyData* Data : { &FrozenV1Data(), &V1Data(), &V2Data() })
	{
		for (const std::string& Problem : Data->Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
	}
	EXPECT_TRUE(!V1Data().Setup.Trust.bEnabled, "memory is off in version 1: DT_TrustRules has no row for it");
	EXPECT_TRUE(!V2Data().Setup.Trust.bEnabled, "memory is off in version 2");
	EXPECT_TRUE(V3().Trust.bEnabled, "memory is on in version 3");

	// The fingerprint of 40 runs of 21 days of version one with a scripted player who walks
	// nearly every path (EconomyFingerprint.h), taken from the selling model before the
	// memory code existed, on version one's tables of that day (Tests/Fixtures/EconomyVersion1).
	// Every event, day summary and final state goes into it.
	constexpr std::uint64_t BeforeMemory = 6889498633790722191ull;
	const std::uint64_t Now = SimTest::FingerprintRuns(FrozenV1Data().Setup, 40, 21);
	EXPECT_TRUE(Now == BeforeMemory, "version one's selling is unchanged, event for event (fingerprint " + std::to_string(Now) + ")");

	// The switch alone decides: version 3's memory data attached but switched off plays the same.
	FSetup Attached = FrozenV1Data().Setup;
	Attached.Trust = V3().Trust;
	Attached.Trust.bEnabled = false;
	EXPECT_TRUE(SimTest::FingerprintRuns(Attached, 40, 21) == BeforeMemory, "memory data that is switched off changes nothing");
	EXPECT_TRUE(SimTest::FingerprintRuns(Attached, 40, 21, nullptr, 0.f) == BeforeMemory,
		"and a bag full of mold sells like any other: nobody gets sick before version 3");

	// And on today's tables too, whatever their numbers.
	FSetup Today = V1Data().Setup;
	Today.Trust = V3().Trust;
	Today.Trust.bEnabled = false;
	EXPECT_TRUE(SimTest::FingerprintRuns(Today, 40, 21) == SimTest::FingerprintRuns(V1Data().Setup, 40, 21),
		"today's version one plays the same with version 3's memory data attached and switched off");

	// Version 2's rows (the undercover buyer and the half bag) play with no trace of memory.
	std::map<int, int> Counts;
	for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
	{
		FEconomy End;
		SimTest::FingerprintRun(V2Data().Setup, Seed, 21, &Counts, &End);
		EXPECT_TRUE(End.Regulars.size() == End.Customers.size(), "one diary per regular");
		for (const FRegular& Regular : End.Regulars)
		{
			EXPECT_TRUE(Regular.Memories.empty() && Regular.Owed == 0 && !Regular.bHasBought,
				"in version 2 nobody remembers, owes or keeps a buying history");
		}
	}
	EXPECT_TRUE(SimTest::FingerprintRuns(V2Data().Setup, 20, 21, &Counts, 0.f) == SimTest::FingerprintRuns(V2Data().Setup, 20, 21),
		"version 2 sells a bag full of mold like any other too");
	for (EEventType Type : { EEventType::WaitingAtDoor, EEventType::Tipped, EEventType::CreditRepaid, EEventType::Referred, EEventType::Remembered,
		EEventType::GotSick })
	{
		EXPECT_TRUE(Counts[static_cast<int>(Type)] == 0, "version 2 has no version 3 events");
	}
	EXPECT_TRUE(Counts[static_cast<int>(EEventType::SaleCompleted)] > 0, "version 2 still sells");
}

// ---------------------------------------------------------------------------
// The data

SIM_TEST("the memory tables load at version 3, and every row is something the regulars remember")
{
	for (const std::string& Problem : V3Data().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	for (int Index = 0; Index < TrustEventCount; ++Index)
	{
		EXPECT_TRUE(V3().Trust.Events[Index].bLoaded, std::string("DT_TrustEvents has a version 3 row ") + TrustEventName(static_cast<ETrustEvent>(Index)));
		ETrustEvent Found = ETrustEvent::None;
		EXPECT_TRUE(FindTrustEvent(TrustEventName(static_cast<ETrustEvent>(Index)), Found) && Found == static_cast<ETrustEvent>(Index),
			"every event's row name finds the event again");
	}
	EXPECT_TRUE(Who("Stranger") >= 0 && V3().Customers[static_cast<size_t>(Who("Stranger"))].ReferredBy == Who("Kai"), "Kai sends Tobes (Stranger)");
	EXPECT_TRUE(Who("Referral") >= 0 && V3().Customers[static_cast<size_t>(Who("Referral"))].ReferredBy == Who("Nadia"), "Nadia sends Wren (Referral)");
	EXPECT_TRUE(Rules().OnTimeMinutes < Rules().WaitingTextMinutes && Rules().WaitingTextMinutes < V3().Rules.DoorWaitMinutes,
		"on time, then the waiting text, then giving up: the door tests rely on this order");

	// Every line situation a memory can pick has lines to pick from.
	const std::string Barks = ReadFile(RepoRoot() + "/Data/Story/DT_Barks.csv");
	for (int Index = 0; Index < TrustEventCount; ++Index)
	{
		for (const std::string& Line : { V3().Trust.Events[Index].OrderLine, V3().Trust.Events[Index].DoorLine })
		{
			if (Line != "None")
			{
				EXPECT_TRUE(Barks.find("," + Line + ",") != std::string::npos, "DT_Barks has lines for the situation " + Line);
			}
		}
	}
	for (const char* Situation : { "Waiting", "GaveUp", "AsksCredit", "CreditRefused", "Referral", "Tip", "BadBatch" })
	{
		EXPECT_TRUE(Barks.find(std::string(",") + Situation + ",") != std::string::npos, std::string("DT_Barks has lines for ") + Situation);
	}
}

SIM_TEST("the data check (Tools/check-data.py) knows the same trust events as the regulars' memory")
{
	const std::string Script = ReadFile(RepoRoot() + "/Tools/check-data.py");
	const size_t Start = Script.find("TRUST_EVENTS = [");
	const size_t End = Script.find(']', Start);
	EXPECT_TRUE(Start != std::string::npos && End != std::string::npos, "check-data.py lists TRUST_EVENTS");
	const std::string List = Start == std::string::npos ? std::string() : Script.substr(Start, End - Start);
	std::set<std::string> InScript;
	const std::regex Quoted("\"(\\w+)\"");
	for (auto It = std::sregex_iterator(List.begin(), List.end(), Quoted); It != std::sregex_iterator(); ++It)
	{
		InScript.insert((*It)[1]);
	}
	std::set<std::string> InModel;
	for (int Index = 0; Index < TrustEventCount; ++Index)
	{
		InModel.insert(TrustEventName(static_cast<ETrustEvent>(Index)));
	}
	EXPECT_TRUE(InScript == InModel, "TRUST_EVENTS in check-data.py matches ETrustEvent in RegularsModel.h");
}

SIM_TEST("the Unreal row structs have every memory column, and the game copies each one")
{
	const std::string Folder = RepoRoot() + "/Plugins/FeloniousSim/Source/FeloniousSim";
	const std::string Rows = ReadFile(Folder + "/Public/Economy/EconomyDataRows.h");
	const std::string Copy = ReadFile(Folder + "/Private/Economy/EconomyDataRows.cpp");
	EXPECT_TRUE(!Rows.empty() && !Copy.empty(), "the economy row files can be read");
	const auto Check = [&Rows, &Copy](const char* Struct, std::initializer_list<const char*> Columns)
	{
		const size_t Start = Rows.find(std::string("struct FELONIOUSSIM_API ") + Struct);
		const size_t End = Rows.find("};", Start);
		const std::string Body = Start == std::string::npos ? std::string() : Rows.substr(Start, End - Start);
		EXPECT_TRUE(!Body.empty(), std::string("EconomyDataRows.h declares ") + Struct);
		for (const char* Column : Columns)
		{
			const std::regex Property(std::string(R"(UPROPERTY\((?:[^()]|\([^()]*\))*\)\s*\w+\s+)") + Column + R"(\s*[=;])");
			EXPECT_TRUE(std::regex_search(Body, Property), std::string(Struct) + " has no property " + Column);
			const std::regex Read(std::string(R"((\.|->))") + Column + R"(\b)");
			EXPECT_TRUE(std::regex_search(Copy, Read), std::string("EconomyDataRows.cpp never copies ") + Struct + "::" + Column + " into the model");
		}
	};
	Check("FCustomerRow", { "StartingTrust", "ReferralChancePerWeek", "AsksForCreditChance", "ReferredBy", "bIsUndercover" });
	Check("FTrustEventRow", { "Version", "TrustChange", "WordOfMouth", "HalfLifeDays", "OrderLine", "DoorLine" });
	Check("FTrustRulesRow", { "Version", "MaxMemories", "ForgetBelow", "LineMinStrength", "LineCooldownDays", "OnTimeMinutes",
		"WaitingTextMinutes", "ReplyWithinMinutes", "OrdersAtZeroTrust", "OrdersAtFullTrust", "StopsOrderingBelowTrust",
		"PayAtZeroTrust", "PayAtFullTrust", "WalkAwayAtZeroTrust", "WalkAwayAtFullTrust", "TipFromTrust", "TipChanceAtFullTrust",
		"TipPercent", "ReferralFromTrust", "ReferralAtFullTrust", "ReferralTrustShare", "CreditFromTrust", "WaryBelowStart", "LoyalAboveStart",
		"SickBelowSafety", "SickAfterHours", "SickDays", "SampleMinGrams", "SampleAfterHours" });

	// The CSV headers match the struct, so a new column can't be forgotten in one place.
	const std::string TrustRules = ReadFile(RepoRoot() + "/Data/Economy/DT_TrustRules.csv");
	const std::string Header = TrustRules.substr(0, TrustRules.find('\n'));
	std::stringstream Cells(Header);
	std::string Cell;
	std::getline(Cells, Cell, ','); // Name
	while (std::getline(Cells, Cell, ','))
	{
		if (Cell != "Notes")
		{
			EXPECT_TRUE(Rows.find(" " + Cell + " ") != std::string::npos || Rows.find(" " + Cell + ";") != std::string::npos,
				"FTrustRulesRow has the CSV column " + Cell);
		}
	}
}

// ---------------------------------------------------------------------------
// What they remember, and what they say about it

SIM_TEST("a light bag stays on Lenny's mind: his next text and his next hello at the door bring it up, and it costs trust; an exact bag doesn't")
{
	const int Lenny = Who("Lenny");
	FEvents Light;
	FEvents Exact;
	LennyWeek(1.0f, Light);
	LennyWeek(0.0f, Exact);

	EXPECT_TRUE(RemembersAt(Light, Lenny, ETrustEvent::LightBag, At(2, 0), At(3, 0)), "Lenny remembers the light bag on day 2");
	EXPECT_TRUE(RemembersAt(Exact, Lenny, ETrustEvent::FairWeight, At(2, 0), At(3, 0)), "and a fair weight when it's exact");
	EXPECT_TRUE(!RemembersAt(Exact, Lenny, ETrustEvent::LightBag, At(1, 0), At(10, 0)), "nobody shorted him in the exact run");
	EXPECT_LT(TrustChangeBetween(Light, Lenny, At(2, 0), At(3, 0)), TrustChangeBetween(Exact, Lenny, At(2, 0), At(3, 0)),
		"trust gained on day 2: light bag against exact");

	const FEvent* LightText = FirstFrom(Light, EEventType::OrderTexted, Lenny, At(3, 0));
	const FEvent* ExactText = FirstFrom(Exact, EEventType::OrderTexted, Lenny, At(3, 0));
	EXPECT_TRUE(LightText != nullptr && ExactText != nullptr, "Lenny texts again within the week in both runs");
	if (LightText != nullptr && ExactText != nullptr)
	{
		std::printf("    Lenny's next text: day %d, '%s' after the light bag; day %d, '%s' after the exact one\n",
			DayOf(LightText->Minute), LightText->MemoryLine.c_str(), DayOf(ExactText->Minute), ExactText->MemoryLine.c_str());
		EXPECT_TRUE(LightText->MemoryLine == Rule(ETrustEvent::LightBag).OrderLine && LightText->TrustEvent == ETrustEvent::LightBag,
			"after the light bag his next text comes from " + Rule(ETrustEvent::LightBag).OrderLine);
		EXPECT_TRUE(LightText->Line == ELine::Order, "the usual line stays on the event, for when no memory line exists");
		EXPECT_TRUE(ExactText->MemoryLine.empty(), "after an exact bag his next text is a usual one");
	}
	const FEvent* LightKnock = FirstFrom(Light, EEventType::VisitorArrived, Lenny, At(3, 0));
	const FEvent* ExactKnock = FirstFrom(Exact, EEventType::VisitorArrived, Lenny, At(3, 0));
	EXPECT_TRUE(LightKnock != nullptr && ExactKnock != nullptr, "Lenny knocks again within the week in both runs");
	if (LightKnock != nullptr && ExactKnock != nullptr)
	{
		EXPECT_TRUE(LightKnock->MemoryLine == Rule(ETrustEvent::LightBag).DoorLine, "at the door he brings it up again: " + Rule(ETrustEvent::LightBag).DoorLine);
		EXPECT_TRUE(ExactKnock->MemoryLine.empty(), "after an exact bag his hello is a usual one");
	}
}

SIM_TEST("version 3's test: two runs that differ only in one bag on day 2 play differently for that regular by day 5")
{
	const int Lenny = Who("Lenny");
	FEvents Light;
	FEvents Exact;
	LennyWeek(1.0f, Light);
	LennyWeek(0.0f, Exact);
	const auto Lennys = [Lenny](const FEvents& All, FMinute From, FMinute To)
	{
		FEvents Out;
		for (const FEvent& Event : All)
		{
			if (Event.Customer == Lenny && Event.Minute >= From && Event.Minute < To)
			{
				Out.push_back(Event);
			}
		}
		return Out;
	};
	const FEvents Before = Lennys(Light, 0, At(2, 19));
	const FEvents BeforeExact = Lennys(Exact, 0, At(2, 19));
	bool bSameBefore = Before.size() == BeforeExact.size();
	for (size_t Index = 0; bSameBefore && Index < Before.size(); ++Index)
	{
		bSameBefore = SameEvent(Before[Index], BeforeExact[Index]);
	}
	EXPECT_TRUE(bSameBefore, "the two runs are the same until the day-2 bag");

	const FEvents After = Lennys(Light, At(3, 0), At(6, 0));
	const FEvents AfterExact = Lennys(Exact, At(3, 0), At(6, 0));
	bool bSameAfter = After.size() == AfterExact.size();
	for (size_t Index = 0; bSameAfter && Index < After.size(); ++Index)
	{
		bSameAfter = SameEvent(After[Index], AfterExact[Index]);
	}
	EXPECT_TRUE(!bSameAfter, "from day 3 to the end of day 5, Lenny acts differently because of day 2");
}

SIM_TEST("memories fade: a light bag colors their lines while it's vivid, at most once per cooldown on each channel, and is forgotten later")
{
	const FTrust& Trust = V3().Trust;
	FRegular Nadia;
	Nadia.Trust = 40.0;
	const FMinute Day2 = At(2, 19);
	const double Change = Remember(Nadia, Trust, ETrustEvent::LightBag, Day2, 3.1f);
	EXPECT_NEAR(Change, static_cast<double>(Rule(ETrustEvent::LightBag).TrustChange), 1e-9, "trust drops by the event's TrustChange");
	EXPECT_NEAR(Nadia.Trust, 40.0 + static_cast<double>(Rule(ETrustEvent::LightBag).TrustChange), 1e-9, "her trust");
	EXPECT_TRUE(Nadia.Memories.size() == 1 && Nadia.Memories[0].Detail == 3.1f, "she remembers the bag's weight");

	const double HalfLife = static_cast<double>(Rule(ETrustEvent::LightBag).HalfLifeDays);
	EXPECT_NEAR(MemoryStrength(Trust, Nadia.Memories[0], Day2 + static_cast<FMinute>(HalfLife * MinutesPerDay)),
		Nadia.Memories[0].Strength / 2.0, 1e-9, "after one half-life it is half as vivid");

	FMemory* Next = LineMemory(Nadia, Trust, At(3, 12), false);
	EXPECT_TRUE(Next != nullptr && Next->Event == ETrustEvent::LightBag, "the next day, her text brings it up");
	if (Next != nullptr)
	{
		Next->LastSaidInTextDay = 3;
	}
	EXPECT_TRUE(LineMemory(Nadia, Trust, At(3 + Rules().LineCooldownDays - 1, 12), false) == nullptr,
		"within the cooldown her texts are the usual ones again");
	EXPECT_TRUE(LineMemory(Nadia, Trust, At(3, 12), true) != nullptr, "the door is its own channel: her hello can still bring it up");
	EXPECT_TRUE(LineMemory(Nadia, Trust, At(3 + Rules().LineCooldownDays, 12), false) != nullptr, "after the cooldown it comes up again while vivid");

	// When does it stop coloring lines, and when is it forgotten?
	const double Vivid = Nadia.Memories[0].Strength;
	const double LineDays = HalfLife * std::log2(Vivid / static_cast<double>(Rules().LineMinStrength));
	const double ForgetDays = HalfLife * std::log2(Vivid / static_cast<double>(Rules().ForgetBelow));
	const FMinute Faded = Day2 + static_cast<FMinute>(std::ceil(LineDays * MinutesPerDay)) + 1;
	EXPECT_TRUE(LineMemory(Nadia, Trust, Faded, false) == nullptr && LineMemory(Nadia, Trust, Faded, true) == nullptr,
		"once fainter than LineMinStrength it colors no line");
	std::printf("    a light bag colors lines for %.1f days and is forgotten after %.1f\n", LineDays, ForgetDays);
	ForgetFaded(Nadia, Trust, Day2 + static_cast<FMinute>(std::floor(ForgetDays * MinutesPerDay)) - 1);
	EXPECT_TRUE(Nadia.Memories.size() == 1, "still remembered just before it fades below ForgetBelow");
	ForgetFaded(Nadia, Trust, Day2 + static_cast<FMinute>(std::ceil(ForgetDays * MinutesPerDay)) + 1);
	EXPECT_TRUE(Nadia.Memories.empty(), "and forgotten after");
	EXPECT_NEAR(Nadia.Trust, 40.0 + static_cast<double>(Rule(ETrustEvent::LightBag).TrustChange), 1e-9,
		"forgetting the why doesn't give the trust back");

	// Bad news is remembered longer than good news of the same kind.
	EXPECT_GT(Rule(ETrustEvent::LightBag).HalfLifeDays, Rule(ETrustEvent::FairWeight).HalfLifeDays, "a light bag fades more slowly than a fair one");
	EXPECT_GT(Rule(ETrustEvent::MissedMeeting).HalfLifeDays, Rule(ETrustEvent::OnTime).HalfLifeDays, "a missed meeting fades more slowly than an on-time one");
}

SIM_TEST("a regular's diary holds at most MaxMemories, and the faintest goes first")
{
	const FTrust& Trust = V3().Trust;
	FRegular Kai;
	Kai.Trust = 55.0;
	FMinute Minute = At(1, 12);
	Remember(Kai, Trust, ETrustEvent::FairWeight, Minute, 3.5f); // the faintest: small, and the oldest
	for (int Index = 1; Index < Rules().MaxMemories; ++Index)
	{
		Minute += 10;
		Remember(Kai, Trust, Index % 2 == 0 ? ETrustEvent::LightBag : ETrustEvent::MissedMeeting, Minute, 0.f);
	}
	EXPECT_TRUE(static_cast<int>(Kai.Memories.size()) == Rules().MaxMemories, "the diary is full");
	Remember(Kai, Trust, ETrustEvent::GaveCredit, Minute + 10, 35.f);
	EXPECT_TRUE(static_cast<int>(Kai.Memories.size()) == Rules().MaxMemories, "it never holds more than MaxMemories");
	EXPECT_TRUE(Kai.Memories.front().Event != ETrustEvent::FairWeight, "the faint fair weight went to make room");
	EXPECT_TRUE(Kai.Memories.back().Event == ETrustEvent::GaveCredit, "the new memory is kept");
	EXPECT_TRUE(Kai.Trust >= 0.0 && Kai.Trust <= 100.0, "trust stays from 0 to 100 however much happens");
	const FMemory* Strongest = StrongestMemory(Kai, Trust, Minute + 10);
	EXPECT_TRUE(Strongest != nullptr && Strongest->Event == ETrustEvent::MissedMeeting, "the most vivid memory is the newest missed meeting");
}

SIM_TEST("at the door: open soon after the knock and they remember you were on time; keep them knocking and they text from outside and remember you were late; never open and they give up")
{
	const int Kai = Who("Kai");
	struct FVisit
	{
		FEvents Events;
		double Trust = 0.0;
	};
	const auto Visit = [Kai](int OpenAfter) // minutes after the knock, or -1 for never
	{
		FVisit Out;
		FEconomy Economy = Fresh(5);
		Economy.Orders.clear();
		AdvanceTo(Economy, V3(), At(1, 18), Out.Events);
		const int Id = KnockNow(Economy, Kai, Out.Events);
		if (OpenAfter >= 0)
		{
			AdvanceTo(Economy, V3(), At(1, 18, OpenAfter), Out.Events);
			EXPECT_TRUE(Serve(Economy, Id, Bag(Usual(Kai)), Out.Events) == EOfferResult::Sold, "Kai buys");
		}
		else
		{
			AdvanceTo(Economy, V3(), At(1, 18) + V3().Rules.DoorWaitMinutes + 1, Out.Events);
		}
		Out.Trust = RegularOf(Economy, Kai).Trust;
		return Out;
	};
	const FVisit OnTime = Visit(0);
	const FVisit Late = Visit(Rules().OnTimeMinutes + 5);
	const FVisit Later = Visit(Rules().WaitingTextMinutes + 5);
	const FVisit Never = Visit(-1);

	EXPECT_TRUE(Of(OnTime.Events, EEventType::VisitorArrived, Kai).size() == 1, "Kai knocks");
	EXPECT_TRUE(RemembersAt(OnTime.Events, Kai, ETrustEvent::OnTime, 0, At(2, 0)), "opened at the knock: on time");
	EXPECT_TRUE(Of(OnTime.Events, EEventType::WaitingAtDoor).empty(), "no waiting text when you open straight away");
	EXPECT_TRUE(RemembersAt(Late.Events, Kai, ETrustEvent::Late, 0, At(2, 0)) && !RemembersAt(Late.Events, Kai, ETrustEvent::OnTime, 0, At(2, 0)),
		"opened after OnTimeMinutes: late");
	EXPECT_TRUE(Of(Late.Events, EEventType::WaitingAtDoor).empty(), "not long enough for a waiting text");

	const std::vector<FEvent> Waiting = Of(Later.Events, EEventType::WaitingAtDoor, Kai);
	EXPECT_TRUE(Waiting.size() == 1 && Waiting[0].Line == ELine::Waiting && Waiting[0].Minute == At(1, 18) + Rules().WaitingTextMinutes,
		"after WaitingTextMinutes of knocking, one text from outside");
	EXPECT_TRUE(RemembersAt(Later.Events, Kai, ETrustEvent::Late, 0, At(2, 0)), "and when you open, you were late");

	const std::vector<FEvent> Left = Of(Never.Events, EEventType::VisitorLeft, Kai);
	EXPECT_TRUE(Of(Never.Events, EEventType::WaitingAtDoor, Kai).size() == 1, "nobody opens: the waiting text first");
	EXPECT_TRUE(Left.size() == 1 && Left[0].Line == ELine::GaveUp, "then they give up, with a GaveUp text");
	EXPECT_TRUE(RemembersAt(Never.Events, Kai, ETrustEvent::MissedMeeting, 0, At(2, 0)), "and remember the missed meeting");
	EXPECT_GT(OnTime.Trust, Late.Trust, "trust: on time against late");
	EXPECT_GT(Late.Trust, Never.Trust, "trust: late against never");

	// Sending someone away is remembered too, and opening the door for that isn't "on time".
	FEconomy Economy = Fresh(5);
	FEvents Events;
	Economy.Orders.clear();
	AdvanceTo(Economy, V3(), At(1, 18), Events);
	const int Id = KnockNow(Economy, Kai, Events);
	EXPECT_TRUE(SendAway(Economy, V3(), Id, Events), "you can send Kai away");
	EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::SentAway, 0, At(2, 0)), "he remembers being sent away");
	EXPECT_TRUE(Of(Events, EEventType::VisitorLeft, Kai).size() == 1 && Of(Events, EEventType::VisitorLeft, Kai)[0].Line == ELine::None,
		"being sent away isn't giving up: no GaveUp text");
}

SIM_TEST("at the door: opening it is what counts as answering, however long the bag takes, and left standing there is being sent away")
{
	const int Kai = Who("Kai");
	const auto Knocked = [Kai](FEvents& Events, int& OutId)
	{
		FEconomy Economy = Fresh(5);
		Economy.Orders.clear();
		AdvanceTo(Economy, V3(), At(1, 18), Events);
		OutId = KnockNow(Economy, Kai, Events);
		EXPECT_TRUE(AnswerDoor(Economy, V3(), OutId, Events), "the door opens at the knock");
		return Economy;
	};
	int Id = 0;

	FEvents Slow;
	FEconomy Economy = Knocked(Slow, Id);
	EXPECT_TRUE(RemembersAt(Slow, Kai, ETrustEvent::OnTime, 0, At(2, 0)), "opened at the knock: on time, before any bag");
	AdvanceTo(Economy, V3(), At(1, 18) + Rules().WaitingTextMinutes + 5, Slow);
	EXPECT_TRUE(Of(Slow, EEventType::WaitingAtDoor).empty(), "nobody texts that they're outside a door you've opened");
	EXPECT_TRUE(Serve(Economy, Id, Bag(Usual(Kai)), Slow) == EOfferResult::Sold, "the bag took a while to weigh, and Kai buys");
	EXPECT_TRUE(!RemembersAt(Slow, Kai, ETrustEvent::Late, 0, At(2, 0)), "and it still isn't late");

	FEvents Standing;
	Economy = Knocked(Standing, Id);
	AdvanceTo(Economy, V3(), At(1, 18) + V3().Rules.DoorWaitMinutes + 1, Standing);
	const std::vector<FEvent> Left = Of(Standing, EEventType::VisitorLeft, Kai);
	EXPECT_TRUE(Left.size() == 1 && Left[0].Line == ELine::None, "left standing at an open door, Kai goes without a GaveUp text");
	EXPECT_TRUE(!RemembersAt(Standing, Kai, ETrustEvent::MissedMeeting, 0, At(2, 0)), "it wasn't a missed meeting");
	EXPECT_TRUE(RemembersAt(Standing, Kai, ETrustEvent::SentAway, 0, At(2, 0)), "he remembers leaving with nothing, as when you send him away");
}

SIM_TEST("order texts: answer inside the reply window and nothing is held against you; answer late and it's a slow reply; never answer and they remember that")
{
	const int Nadia = Who("Nadia");
	const auto Text = [Nadia](FMinute AnswerAfter, FEvents& Events) // -1: never
	{
		FEconomy Economy = Fresh(9);
		Economy.Orders.clear();
		const int Id = PlaceOrder(Economy, Nadia, At(1, 11), At(1, 19));
		AdvanceTo(Economy, V3(), At(1, 11), Events);
		if (AnswerAfter >= 0)
		{
			AdvanceTo(Economy, V3(), At(1, 11) + AnswerAfter, Events);
			EXPECT_TRUE(AnswerOrder(Economy, V3(), Id, true, Events), "the order can be accepted");
		}
		AdvanceTo(Economy, V3(), At(1, 20), Events);
		return RegularOf(Economy, Nadia).Trust;
	};
	FEvents Quick;
	FEvents Slow;
	FEvents Never;
	Text(Rules().ReplyWithinMinutes, Quick);
	Text(Rules().ReplyWithinMinutes + 1, Slow);
	Text(-1, Never);
	EXPECT_TRUE(!RemembersAt(Quick, Nadia, ETrustEvent::SlowReply, 0, At(2, 0)), "an answer inside ReplyWithinMinutes isn't slow");
	EXPECT_TRUE(RemembersAt(Slow, Nadia, ETrustEvent::SlowReply, 0, At(2, 0)), "one minute later it is");
	EXPECT_TRUE(Of(Never, EEventType::OrderExpired, Nadia).size() == 1 && RemembersAt(Never, Nadia, ETrustEvent::NoReply, 0, At(2, 0)),
		"a text never answered expires, and she remembers it");
}

SIM_TEST("price and grade against last time: paying less, or getting better, is remembered kindly; paying more, or getting worse, is held against you")
{
	const int Kai = Who("Kai");
	FEconomy Economy = Fresh(11);
	Economy.Orders.clear();
	FEvents Events;
	AdvanceTo(Economy, V3(), At(1, 18), Events);
	const auto Sale = [&](int Day, FCents PricePerGram, PlantSim::EGrade Grade)
	{
		AdvanceTo(Economy, V3(), At(Day, 18), Events);
		SetPricePerGram(Economy, V3(), PricePerGram);
		const int Id = KnockNow(Economy, Kai, Events);
		EXPECT_TRUE(Serve(Economy, Id, Bag(Usual(Kai), Grade), Events) == EOfferResult::Sold, "Kai buys");
	};
	Sale(1, 1000, PlantSim::EGrade::Good);
	EXPECT_TRUE(!RemembersAt(Events, Kai, ETrustEvent::PriceBelowUsual, 0, At(2, 0)) && !RemembersAt(Events, Kai, ETrustEvent::BetterThanUsual, 0, At(2, 0)),
		"the first sale sets what's usual: nothing to compare yet");
	Sale(2, 900, PlantSim::EGrade::Loud);
	EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::PriceBelowUsual, At(2, 0), At(3, 0)), "cheaper than last time");
	EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::BetterThanUsual, At(2, 0), At(3, 0)), "better than last time");
	Sale(3, 1100, PlantSim::EGrade::Mids);
	EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::PriceAboveUsual, At(3, 0), At(4, 0)), "dearer than last time, after haggling");
	EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::WorseThanUsual, At(3, 0), At(4, 0)), "worse than last time");
	Sale(4, 1100, PlantSim::EGrade::Mids);
	EXPECT_TRUE(!RemembersAt(Events, Kai, ETrustEvent::PriceAboveUsual, At(4, 0), At(5, 0)) && !RemembersAt(Events, Kai, ETrustEvent::WorseThanUsual, At(4, 0), At(5, 0)),
		"the same price and grade as last time is just usual");
}

// ---------------------------------------------------------------------------
// What trust changes

SIM_TEST("trust changes how often a regular orders: a trusted Nadia texts more than a wary one, and below the floor she stops")
{
	const int Nadia = Who("Nadia");
	const auto Texts = [Nadia](double Trust)
	{
		int Count = 0;
		for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
		{
			FEconomy Economy = Fresh(Seed);
			RegularOf(Economy, Nadia).Trust = Trust;
			FEvents Events;
			Play(Economy, V3(), FSteady(), At(29, 0), Events);
			Count += static_cast<int>(Of(Events, EEventType::OrderTexted, Nadia).size());
		}
		return Count;
	};
	const double Start = static_cast<double>(V3().Customers[static_cast<size_t>(Nadia)].StartingTrust);
	const int Trusted = Texts(90.0);
	const int Usual = Texts(Start);
	const int Wary = Texts(15.0);
	const int Gone = Texts(static_cast<double>(Rules().StopsOrderingBelowTrust) - 1.0);
	std::printf("    Nadia's texts over 10 runs of 4 weeks: %d at trust 90, %d at her starting %.0f, %d at 15, %d below the floor\n",
		Trusted, Usual, Start, Wary, Gone);
	EXPECT_GT(Trusted, Usual, "texts: trusted against her starting trust");
	EXPECT_GT(Usual, Wary, "texts: starting trust against wary");
	EXPECT_TRUE(Gone == 0, "below StopsOrderingBelowTrust she stops texting");
}

SIM_TEST("trust changes what they pay: a trusted Nadia pays a little more before haggling and walks away less often")
{
	const int Nadia = Who("Nadia");
	const auto Offer = [Nadia](double Trust, FCents PricePerGram, std::uint64_t Seed, bool bHold)
	{
		FEconomy Economy = Fresh(Seed);
		Economy.Orders.clear();
		RegularOf(Economy, Nadia).Trust = Trust;
		SetPricePerGram(Economy, V3(), PricePerGram);
		FEvents Events;
		AdvanceTo(Economy, V3(), At(1, 18), Events);
		const int Id = KnockNow(Economy, Nadia, Events);
		EOfferResult Result = OfferBag(Economy, V3(), Id, Bag(Usual(Nadia)), Events);
		if (Result == EOfferResult::Haggling && bHold)
		{
			Result = AnswerHaggle(Economy, V3(), Id, EHaggleAnswer::Hold, Events);
		}
		return Result;
	};
	EXPECT_TRUE(Offer(90.0, 1200, 1, false) == EOfferResult::Sold, "trusting you, she pays $12 a gram without a word");
	EXPECT_TRUE(Offer(20.0, 1200, 1, false) == EOfferResult::Haggling, "wary, she haggles at $12");
	int TrustedWalks = 0;
	int WaryWalks = 0;
	for (std::uint64_t Seed = 1; Seed <= 300; ++Seed)
	{
		TrustedWalks += Offer(90.0, 1300, Seed, true) == EOfferResult::WalkedAway ? 1 : 0;
		WaryWalks += Offer(20.0, 1300, Seed, true) == EOfferResult::WalkedAway ? 1 : 0;
	}
	std::printf("    holding $13 a gram, 300 times: Nadia walks %d times trusting you, %d times wary\n", TrustedWalks, WaryWalks);
	EXPECT_LT(TrustedWalks, WaryWalks, "walk-outs when you hold: trusted against wary");
}

SIM_TEST("trusted regulars sometimes tip, in whole dollars and never more than they have left; below TipFromTrust nobody tips")
{
	const int Kai = Who("Kai");
	int Tips = 0;
	FCents Total = 0;
	for (std::uint64_t Seed = 1; Seed <= 300; ++Seed)
	{
		// Well below TipFromTrust, so this sale's own good memories can't lift Kai over it.
		for (double Trust : { 100.0, static_cast<double>(Rules().TipFromTrust) - 10.0 })
		{
			FEconomy Economy = Fresh(Seed);
			Economy.Orders.clear();
			RegularOf(Economy, Kai).Trust = Trust;
			FEvents Events;
			AdvanceTo(Economy, V3(), At(1, 18), Events);
			const FCents CashBefore = Economy.Cash;
			const int Id = KnockNow(Economy, Kai, Events);
			EXPECT_TRUE(Serve(Economy, Id, Bag(Usual(Kai)), Events) == EOfferResult::Sold, "Kai buys");
			const std::vector<FEvent> Sold = Of(Events, EEventType::SaleCompleted, Kai);
			const std::vector<FEvent> Tipped = Of(Events, EEventType::Tipped, Kai);
			const FCents Tip = Tipped.empty() ? 0 : Tipped[0].Amount;
			EXPECT_TRUE(Sold.size() == 1 && Economy.Cash == CashBefore + Sold[0].Amount + Tip, "the jar gets the price plus any tip");
			EXPECT_TRUE(Economy.Today.Tips == Tip && Economy.Today.MoneyIn == Sold[0].Amount + Tip, "the day's summary counts the tip as money in");
			EXPECT_TRUE(Economy.Customers[static_cast<size_t>(Kai)].BudgetLeft >= 0, "nobody tips money they don't have");
			if (Trust < static_cast<double>(Rules().TipFromTrust))
			{
				EXPECT_LT(RegularOf(Economy, Kai).Trust, static_cast<double>(Rules().TipFromTrust), "Kai's trust after the sale");
				EXPECT_TRUE(Tipped.empty(), "below TipFromTrust there is never a tip");
				continue;
			}
			if (!Tipped.empty())
			{
				++Tips;
				Total += Tip;
				EXPECT_TRUE(Tip >= CentsPerDollar && Tip % CentsPerDollar == 0, "a tip is whole dollars, at least $1: " + Money(Tip));
				EXPECT_TRUE(Tipped[0].Line == ELine::Tip, "with a Tip line");
			}
		}
	}
	std::printf("    Kai at full trust tipped %d times in 300 sales, %s in all\n", Tips, Money(Total).c_str());
	EXPECT_TRUE(Tips > 30 && Tips < 270, "at full trust a tip is a sometimes thing, not every sale");
}

SIM_TEST("a regular who trusts you sends their friend, who texts from a later day and starts warmer; a wary one never does, and nobody texts before being sent")
{
	const int Nadia = Who("Nadia");
	const int Wren = Who("Referral");
	const auto SellUntilReferral = [&](double PinnedTrust, int MaxSales, FEconomy& Economy, FEvents& Events) -> int
	{
		Economy = Fresh(21);
		Economy.Orders.clear();
		for (int Sale = 0; Sale < MaxSales; ++Sale)
		{
			RegularOf(Economy, Nadia).Trust = PinnedTrust;
			AdvanceTo(Economy, V3(), std::max(Economy.Minute, At(1, 18)) + 1, Events);
			const int Id = KnockNow(Economy, Nadia, Events);
			Serve(Economy, Id, Bag(Usual(Nadia)), Events);
			if (!Of(Events, EEventType::Referred, Nadia).empty())
			{
				return Sale + 1;
			}
		}
		return 0;
	};
	FEconomy Trusting;
	FEvents Events;
	const int Sales = SellUntilReferral(100.0, 40, Trusting, Events);
	EXPECT_TRUE(Sales > 0, "a Nadia who trusts you sends a friend within 40 sales");
	const std::vector<FEvent> Referred = Of(Events, EEventType::Referred, Nadia);
	if (!Referred.empty())
	{
		std::printf("    Nadia sent Wren after %d sales\n", Sales);
		EXPECT_TRUE(Referred[0].Friend == Wren && Referred[0].Line == ELine::Referral, "the friend is Wren, with a Referral text");
		const FRegular& Friend = RegularOf(Trusting, Wren);
		EXPECT_TRUE(Friend.bIntroduced && Friend.IntroducedDay > DayOf(Referred[0].Minute), "Wren can text from a later day");
		EXPECT_GT(Friend.Trust, static_cast<double>(V3().Customers[static_cast<size_t>(Wren)].StartingTrust), "a trusting friend's friend starts warmer");
		FEvents Later;
		Play(Trusting, V3(), FSteady(), At(Friend.IntroducedDay + 14, 0), Later);
		const FEvent* First = FirstFrom(Later, EEventType::OrderTexted, Wren, 0);
		EXPECT_TRUE(First != nullptr && DayOf(First->Minute) >= Friend.IntroducedDay && First->Line == ELine::FirstOrder,
			"Wren's first order comes on or after that day, with a first-order text");
	}

	FEconomy Wary;
	FEvents WaryEvents;
	// Well below ReferralFromTrust, so a sale's own good memories can't lift her over it.
	EXPECT_TRUE(SellUntilReferral(static_cast<double>(Rules().ReferralFromTrust) - 10.0, 40, Wary, WaryEvents) == 0,
		"below ReferralFromTrust Nadia never sends anyone, however often she buys");

	// In steady play, a friend never texts before the day after being sent.
	for (std::uint64_t Seed = 1; Seed <= 10; ++Seed)
	{
		FEconomy Economy = Fresh(Seed);
		FEvents All;
		Play(Economy, V3(), FSteady(), At(22, 0), All);
		for (const char* FriendName : { "Referral", "Stranger" })
		{
			const int Friend = Who(FriendName);
			const FEvent* Sent = nullptr;
			for (const FEvent& Event : All)
			{
				if (Event.Type == EEventType::Referred && Event.Friend == Friend)
				{
					Sent = &Event;
				}
			}
			const FEvent* Text = FirstFrom(All, EEventType::OrderTexted, Friend, 0);
			EXPECT_TRUE(Text == nullptr || (Sent != nullptr && DayOf(Text->Minute) > DayOf(Sent->Minute)),
				std::string(FriendName) + " only texts after someone sends them");
		}
	}
}

SIM_TEST("credit: Lenny, short of money, asks to pay later; the bag goes on the book, he brings up the favor, and pays it back from his next pay")
{
	const int Lenny = Who("Lenny");
	// Find a run where broke Lenny asks for credit on day 2 (he asks with AsksForCreditChance).
	FEconomy Economy;
	FEvents Events;
	int CreditOrder = 0;
	for (std::uint64_t Seed = 1; Seed <= 200 && CreditOrder == 0; ++Seed)
	{
		Economy = Fresh(Seed);
		Economy.Orders.clear();
		Economy.Customers[static_cast<size_t>(Lenny)].BudgetLeft = 0;
		Economy.Customers[static_cast<size_t>(Lenny)].Urge = 1.5;
		Events.clear();
		AdvanceTo(Economy, V3(), At(2, 0), Events);
		for (const FOrder& Order : Economy.Orders)
		{
			if (Order.Customer == Lenny && Order.bOnCredit)
			{
				CreditOrder = Order.Id;
			}
		}
	}
	EXPECT_TRUE(CreditOrder != 0, "broke Lenny asks for credit in some runs");
	if (CreditOrder == 0)
	{
		return;
	}
	FEconomy Refusing = Economy;

	// Say yes, and play on.
	FEvents All = Events;
	Play(Economy, V3(), FSteady(), At(2, 23), All);
	const FEvent* FirstText = FirstFrom(All, EEventType::OrderTexted, Lenny, 0);
	EXPECT_TRUE(FirstText != nullptr && FirstText->bOnCredit && FirstText->Line == ELine::AsksCredit, "his text asks to pay later (AsksCredit)");
	if (FirstText == nullptr)
	{
		return;
	}
	const FEvent Ask = *FirstText; // a copy: All grows below
	const std::vector<FEvent> OnBook = Of(All, EEventType::SaleCompleted, Lenny);
	EXPECT_TRUE(OnBook.size() == 1 && OnBook[0].bOnCredit, "the sale goes on the book");
	const FCents Owed = OnBook.empty() ? 0 : OnBook[0].Amount;
	EXPECT_TRUE(Owed > 0 && RegularOf(Economy, Lenny).Owed == Owed, "he owes the price: " + Money(Owed));
	FCents CashToday = 0;
	for (const FEvent& Event : All)
	{
		if (DayOf(Event.Minute) == 2 && ((Event.Type == EEventType::SaleCompleted && !Event.bOnCredit) || Event.Type == EEventType::Tipped))
		{
			CashToday += Event.Amount;
		}
	}
	EXPECT_TRUE(Economy.Today.CreditGiven == Owed && Economy.Today.MoneyIn == CashToday,
		"no cash came in for his bag: the day's summary shows it as credit, and money in is the others' cash");
	EXPECT_TRUE(RemembersAt(All, Lenny, ETrustEvent::GaveCredit, At(2, 0), At(3, 0)), "he remembers the favor");

	// No second ask while he owes; after payday he buys again, brings it up, and pays it back.
	Play(Economy, V3(), FSteady(), At(16, 0), All);
	const std::vector<FEvent> Repaid = Of(All, EEventType::CreditRepaid, Lenny);
	const FMinute PaidBack = Repaid.empty() ? At(16, 0) : Repaid[0].Minute;
	const std::vector<FEvent> Texts = Of(All, EEventType::OrderTexted, Lenny);
	const FEvent* Next = nullptr;
	for (const FEvent& Event : Texts)
	{
		EXPECT_TRUE(!(Event.bOnCredit && Event.Minute > Ask.Minute && Event.Minute < PaidBack), "he doesn't ask again while he owes");
		if (Event.Minute > Ask.Minute && Next == nullptr)
		{
			Next = &Event;
		}
	}
	EXPECT_TRUE(Next != nullptr && !Next->bOnCredit && Next->MemoryLine == Rule(ETrustEvent::GaveCredit).OrderLine,
		"his next text, once paid, brings up the favor: " + Rule(ETrustEvent::GaveCredit).OrderLine);
	EXPECT_TRUE(!Repaid.empty() && Repaid[0].Amount == Owed && Repaid[0].Minute < At(8, 0),
		"he pays back all he owed from his next pay, that week: " + Money(Repaid.empty() ? 0 : Repaid[0].Amount));
	if (Next != nullptr)
	{
		std::printf("    Lenny asked on day %d; his next text, on day %d, was '%s'; he paid %s back on day %d\n", DayOf(Ask.Minute),
			DayOf(Next->Minute), Next->MemoryLine.c_str(), Money(Owed).c_str(), DayOf(PaidBack));
	}
	// The favor only comes up while he owes it: never once he's paid it back.
	bool bOwing = false;
	for (const FEvent& Event : All)
	{
		if (Event.Customer != Lenny)
		{
			continue;
		}
		bOwing = (Event.Type == EEventType::SaleCompleted && Event.bOnCredit) || (bOwing && Event.Type != EEventType::CreditRepaid);
		if (Event.MemoryLine == Rule(ETrustEvent::GaveCredit).OrderLine || Event.MemoryLine == Rule(ETrustEvent::GaveCredit).DoorLine)
		{
			EXPECT_TRUE(bOwing, "he brings up the credit only while he owes it (day " + std::to_string(DayOf(Event.Minute)) + ")");
		}
	}

	// Say no instead.
	FEvents Refused = Events;
	FSteady No;
	No.bAcceptCredit = false;
	const double TrustBefore = RegularOf(Refusing, Lenny).Trust;
	Play(Refusing, V3(), No, At(3, 0), Refused);
	const std::vector<FEvent> Declined = Of(Refused, EEventType::OrderDeclined, Lenny);
	EXPECT_TRUE(Declined.size() == 1 && Declined[0].Line == ELine::CreditRefused, "refusing gets his CreditRefused text");
	EXPECT_TRUE(RemembersAt(Refused, Lenny, ETrustEvent::RefusedCredit, 0, At(3, 0)), "and he remembers it");
	EXPECT_LT(RegularOf(Refusing, Lenny).Trust, TrustBefore, "trust: after refusing");
	EXPECT_TRUE(RegularOf(Refusing, Lenny).Owed == 0, "nothing on the book");
}

// ---------------------------------------------------------------------------
// A bad bag: whoever buys it gets sick the next day

namespace
{
	// An exact bag of what this customer usually buys, with this Safety score. Nobody can tell at the door.
	FBag BagOfSafety(int Customer, float Safety)
	{
		FBag Out = Bag(Usual(Customer));
		Out.Safety = Safety;
		return Out;
	}

	float MoldySafety()
	{
		return Rules().SickBelowSafety - 1.f;
	}

	FMinute SickAfter(const FSetup& Setup = V3())
	{
		return Setup.Trust.Rules.SickAfterHours * MinutesPerHour;
	}

	// This customer knocks now and buys the bag, haggling met in the middle.
	void SellNow(FEconomy& Economy, const FSetup& Setup, int Customer, const FBag& Offered, FEvents& All)
	{
		const int Id = PlaceOrder(Economy, Customer, Economy.Minute, Economy.Minute, EOrderStatus::Accepted);
		AdvanceTo(Economy, Setup, Economy.Minute, All);
		EOfferResult Result = OfferBag(Economy, Setup, Id, Offered, All);
		if (Result == EOfferResult::Haggling)
		{
			Result = AnswerHaggle(Economy, Setup, Id, EHaggleAnswer::MeetInMiddle, All);
		}
		EXPECT_TRUE(Result == EOfferResult::Sold, "the bag is sold");
	}

	// A run in which this customer bought a bag of this Safety on day 2, at seven in the evening.
	FEconomy SoldOnDayTwo(int Customer, float Safety, FEvents& All, const FSetup& Setup = V3(), std::uint64_t Seed = 5)
	{
		FEconomy Economy = Fresh(Seed, Setup);
		AdvanceTo(Economy, Setup, At(2, 19), All);
		SellNow(Economy, Setup, Customer, BagOfSafety(Customer, Safety), All);
		return Economy;
	}

	bool SameEvents(const FEvents& A, const FEvents& B)
	{
		bool bSame = A.size() == B.size();
		for (size_t Index = 0; bSame && Index < A.size(); ++Index)
		{
			bSame = SameEvent(A[Index], B[Index]);
		}
		return bSame;
	}
}

SIM_TEST("a moldy bag sells like any other, and the next morning they text that it made them sick, and remember it")
{
	const int Lenny = Who("Lenny");
	FEvents Clean;
	FEvents Moldy;
	FEconomy Good = SoldOnDayTwo(Lenny, 100.f, Clean);
	FEconomy Bad = SoldOnDayTwo(Lenny, MoldySafety(), Moldy);
	EXPECT_TRUE(SameEvents(Clean, Moldy) && Good.Cash == Bad.Cash && RegularOf(Good, Lenny).Trust == RegularOf(Bad, Lenny).Trust,
		"at the door nobody can tell: the same lines, the same money, the same trust");

	const FMinute SickAt = At(2, 19) + SickAfter();
	EXPECT_TRUE(DayOf(SickAt) == 3 && HourOf(SickAt) >= 6 && HourOf(SickAt) <= 12, "the text comes the next morning");
	AdvanceTo(Bad, V3(), SickAt - 1, Moldy);
	EXPECT_TRUE(Of(Moldy, EEventType::GotSick).empty() && Bad.Today.CustomersSick == 0, "nothing until then");

	const double Before = RegularOf(Bad, Lenny).Trust;
	AdvanceTo(Bad, V3(), SickAt, Moldy);
	const std::vector<FEvent> Sick = Of(Moldy, EEventType::GotSick);
	EXPECT_TRUE(Sick.size() == 1 && Sick[0].Customer == Lenny && Sick[0].Minute == SickAt && Sick[0].Line == ELine::BadBatch,
		"Lenny texts that the bag made him sick");
	EXPECT_TRUE(RemembersAt(Moldy, Lenny, ETrustEvent::SoldBadBatch, SickAt, SickAt), "he remembers it from that moment");
	EXPECT_NEAR(RegularOf(Bad, Lenny).Trust - Before, Rule(ETrustEvent::SoldBadBatch).TrustChange, 1e-9, "it costs the trust in DT_TrustEvents");
	EXPECT_TRUE(Bad.Today.CustomersSick == 1, "the day's summary counts him");
	AdvanceTo(Bad, V3(), At(4, 1), Moldy);
	EXPECT_TRUE(Bad.Yesterday.CustomersSick == 1 && Bad.Today.CustomersSick == 0, "once, on the day it happened");

	AdvanceTo(Good, V3(), At(6, 0), Clean);
	EXPECT_TRUE(Of(Clean, EEventType::GotSick).empty(), "a clean bag makes nobody sick");

	// The line between them is the number in the table.
	FEvents Edge;
	FEconomy OnTheLine = SoldOnDayTwo(Lenny, Rules().SickBelowSafety, Edge);
	AdvanceTo(OnTheLine, V3(), At(6, 0), Edge);
	EXPECT_TRUE(Of(Edge, EEventType::GotSick).empty(), "a bag right at SickBelowSafety is still fine");
}

SIM_TEST("somebody who got sick orders nothing until they're better, and then they bring it up, on the phone and at the door")
{
	const int Kai = Who("Kai");
	const FMinute SickAt = At(2, 19) + SickAfter();
	const FMinute Better = StartOfDay(DayOf(SickAt) + Rules().SickDays);
	int TextsWhenWell = 0;
	int TextsWhenSick = 0;
	int NextTexts = 0;
	int NextTextsSaySo = 0;
	int NextKnocksSaySo = 0;
	for (std::uint64_t Seed = 1; Seed <= 40; ++Seed)
	{
		for (const float Safety : { 100.f, MoldySafety() })
		{
			FEvents All;
			FEconomy Economy = SoldOnDayTwo(Kai, Safety, All, V3(), Seed);
			Economy.Customers[static_cast<size_t>(Kai)].Urge = 1.0; // he already wants the next one
			Economy.Customers[static_cast<size_t>(Kai)].BudgetLeft = 100000;
			Play(Economy, V3(), FSteady(), At(16, 0), All);
			const bool bSick = Safety < Rules().SickBelowSafety;
			for (const FEvent& Event : Of(All, EEventType::OrderTexted, Kai))
			{
				(bSick ? TextsWhenSick : TextsWhenWell) += Event.Minute > SickAt && Event.Minute < Better ? 1 : 0;
			}
			if (bSick)
			{
				const FEvent* Text = FirstFrom(All, EEventType::OrderTexted, Kai, SickAt);
				const FEvent* Knock = FirstFrom(All, EEventType::VisitorArrived, Kai, SickAt);
				NextTexts += Text != nullptr ? 1 : 0;
				NextTextsSaySo += Text != nullptr && Text->MemoryLine == Rule(ETrustEvent::SoldBadBatch).OrderLine ? 1 : 0;
				NextKnocksSaySo += Knock != nullptr && Knock->MemoryLine == Rule(ETrustEvent::SoldBadBatch).DoorLine ? 1 : 0;
			}
		}
	}
	std::printf("    while he'd be sick, Kai texts %d times in 40 healthy runs and %d in 40 sick ones; he's back within two weeks in %d\n",
		TextsWhenWell, TextsWhenSick, NextTexts);
	EXPECT_TRUE(TextsWhenWell > 0 && TextsWhenSick == 0, "no orders from bed");
	EXPECT_TRUE(NextTexts > 0 && NextTextsSaySo == NextTexts, "his next order asks for a different batch");
	EXPECT_TRUE(NextKnocksSaySo > 0, "and so does his next hello at the door");
}

SIM_TEST("somebody who gets sick isn't coming tonight: their order is off, nobody knocks, and nothing about it is held against you")
{
	const int Lenny = Who("Lenny");
	const FMinute SickAt = At(2, 19) + SickAfter();
	for (const EOrderStatus Status : { EOrderStatus::Accepted, EOrderStatus::Texted, EOrderStatus::Planned })
	{
		FEvents All;
		FEconomy Economy = SoldOnDayTwo(Lenny, MoldySafety(), All);
		const int Tonight = PlaceOrder(Economy, Lenny, Status == EOrderStatus::Planned ? SickAt + 60 : SickAt - 60, At(3, 20), Status);
		const size_t Before = All.size();
		AdvanceTo(Economy, V3(), At(4, 0), All);
		const FEvents Since(All.begin() + static_cast<std::ptrdiff_t>(Before), All.end());
		const std::vector<FEvent> Sick = Of(Since, EEventType::GotSick, Lenny);
		const bool bOnThePhone = Status != EOrderStatus::Planned;
		EXPECT_TRUE(Sick.size() == 1 && Sick[0].OrderId == (bOnThePhone ? Tonight : 0),
			"the text says which order is off, if it was on the phone at all");
		EXPECT_TRUE(FindOrder(Economy, Tonight) == nullptr, "the order is gone");
		for (const EEventType Never : { EEventType::OrderTexted, EEventType::OrderExpired, EEventType::VisitorArrived, EEventType::VisitorLeft })
		{
			EXPECT_TRUE(Of(Since, Never, Lenny).empty(), "no text, no knock, nobody left waiting");
		}
		EXPECT_TRUE(Of(Since, EEventType::Remembered, Lenny).size() == 1, "the bad bag is all he remembers of that day");
	}
}

SIM_TEST("somebody standing at your door when it hits them finishes the visit first")
{
	FSetup Slow = V3();
	Slow.Trust.Rules.SickAfterHours = 24; // seven in the evening, when people knock
	const int Lenny = Who("Lenny");
	for (const bool bOpen : { false, true })
	{
		FEvents All;
		FEconomy Economy = SoldOnDayTwo(Lenny, MoldySafety(), All, Slow);
		const int Tonight = PlaceOrder(Economy, Lenny, At(3, 12), At(3, 18, 50), EOrderStatus::Accepted);
		AdvanceTo(Economy, Slow, At(3, 19, 5), All);
		const FOrder* Order = FindOrder(Economy, Tonight);
		EXPECT_TRUE(Order != nullptr && Order->Status == EOrderStatus::AtDoor && Of(All, EEventType::GotSick).empty(), "he's at the door, and not sick yet");
		FMinute Left = Order != nullptr ? Order->LeaveMinute : 0;
		if (bOpen)
		{
			SendAway(Economy, Slow, Tonight, All);
			Left = Economy.Minute;
		}
		AdvanceTo(Economy, Slow, At(3, 23), All);
		const std::vector<FEvent> Sick = Of(All, EEventType::GotSick, Lenny);
		EXPECT_TRUE(Sick.size() == 1 && Sick[0].Minute == Left && Sick[0].OrderId == 0, "it hits him the moment he's gone");
		const FEvent* Gone = FirstFrom(All, EEventType::VisitorLeft, Lenny, At(3, 18));
		EXPECT_TRUE(Gone != nullptr && !Sick.empty() && Gone->Minute == Sick[0].Minute, "after he left the door, not before");
	}
}

SIM_TEST("two moldy bags in a row make somebody sick once, and one after they're better does it again")
{
	FSetup Slow = V3();
	Slow.Trust.Rules.SickAfterHours = 30; // long enough to buy a second bag first
	const int Lenny = Who("Lenny");
	FEvents All;
	FEconomy Economy = SoldOnDayTwo(Lenny, MoldySafety(), All, Slow);
	AdvanceTo(Economy, Slow, At(3, 19), All);
	SellNow(Economy, Slow, Lenny, BagOfSafety(Lenny, 0.f), All);
	AdvanceTo(Economy, Slow, At(8, 19), All);
	std::vector<FEvent> Sick = Of(All, EEventType::GotSick, Lenny);
	EXPECT_TRUE(Sick.size() == 1 && Sick[0].Minute == At(2, 19) + SickAfter(Slow), "once, from the first bag");
	SellNow(Economy, Slow, Lenny, BagOfSafety(Lenny, 0.f), All);
	AdvanceTo(Economy, Slow, At(12, 0), All);
	Sick = Of(All, EEventType::GotSick, Lenny);
	EXPECT_TRUE(Sick.size() == 2 && Sick[1].Minute == At(8, 19) + SickAfter(Slow), "and again, from a bag he bought after he was better");
}

SIM_TEST("the undercover buyer never gets sick: his bag goes into an evidence bag, and his silence is a tell")
{
	const int Mitch = Who("Undercover");
	EXPECT_TRUE(V3().Customers[static_cast<size_t>(Mitch)].bUndercover, "the data says who he is");
	FEvents All;
	FEconomy Economy = SoldOnDayTwo(Mitch, 0.f, All);
	AdvanceTo(Economy, V3(), At(8, 0), All);
	EXPECT_TRUE(Of(All, EEventType::GotSick).empty() && !RemembersAt(All, Mitch, ETrustEvent::SoldBadBatch, 0, At(8, 0)),
		"a bag full of mold, and not a word from Mitch");
	for (size_t Index = 0; Index < V3().Customers.size(); ++Index)
	{
		EXPECT_TRUE(V3().Customers[Index].bUndercover == (static_cast<int>(Index) == Mitch), "he's the only one");
	}
}

SIM_TEST("a moldy bag is still moldy after haggling, and after a save and load in the middle of it")
{
	const int Lenny = Who("Lenny");
	FEconomy Economy = Fresh(5);
	FEvents All;
	AdvanceTo(Economy, V3(), At(2, 19), All);
	const FCustomer& Row = V3().Customers[static_cast<size_t>(Lenny)];
	SetPricePerGram(Economy, V3(), (Row.PaysPerGram + Row.HaggleLimitPerGram) / 2);
	const int Id = KnockNow(Economy, Lenny, All);
	EXPECT_TRUE(OfferBag(Economy, V3(), Id, BagOfSafety(Lenny, 0.f), All) == EOfferResult::Haggling, "he makes a counter-offer");

	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Economy, V3());
	FEconomy Loaded = Fresh(999);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, V3(), Loaded, Notes, Problem), "it loads: " + Problem);
	EXPECT_TRUE(AnswerHaggle(Loaded, V3(), Id, EHaggleAnswer::MeetInMiddle, All) == EOfferResult::Sold, "they agree on a price");
	AdvanceTo(Loaded, V3(), At(3, 23), All);
	EXPECT_TRUE(Of(All, EEventType::GotSick, Lenny).size() == 1, "and the next day he's sick");
}

SIM_TEST("when somebody gets sick doesn't depend on how often the clock ticks")
{
	const int Nadia = Who("Nadia");
	FEvents Once;
	FEvents Often;
	FEconomy InOneGo = SoldOnDayTwo(Nadia, 0.f, Once);
	FEconomy MinuteByMinute = SoldOnDayTwo(Nadia, 0.f, Often);
	AdvanceTo(InOneGo, V3(), At(9, 0), Once);
	while (MinuteByMinute.Minute < At(9, 0))
	{
		AdvanceTo(MinuteByMinute, V3(), MinuteByMinute.Minute + 1, Often);
	}
	EXPECT_TRUE(Of(Once, EEventType::GotSick).size() == 1 && SameEvents(Once, Often), "a week in one step and minute by minute are the same week");
}

SIM_TEST("a jar full of mold: 100 chaotic four-week runs, every sick customer bought a bag first, nobody orders or knocks from bed, and business suffers")
{
	const FTrustRules& R = Rules();
	int Sick = 0;
	int Unexplained = 0;
	int FromBed = 0;
	int Miscounted = 0;
	FCents CleanMoney = 0;
	FCents MoldyMoney = 0;
	for (std::uint64_t Seed = 1; Seed <= 100; ++Seed)
	{
		FEvents Clean;
		SimTest::FingerprintRun(V3(), Seed, 28, nullptr, nullptr, &Clean);
		for (const FEvent& Event : Of(Clean, EEventType::SaleCompleted))
		{
			CleanMoney += Event.Amount;
		}

		FEvents All;
		FEconomy End;
		SimTest::FingerprintRun(V3(), Seed, 28, nullptr, &End, &All, 0.f);
		std::map<int, FMinute> SickFrom;  // the first bag since they were last sick
		std::map<int, FMinute> BetterAt;
		int SickInRun = 0;
		for (const FEvent& Event : All)
		{
			switch (Event.Type)
			{
			case EEventType::SaleCompleted:
				MoldyMoney += Event.Amount;
				SickFrom.emplace(Event.Customer, Event.Minute + R.SickAfterHours * MinutesPerHour);
				break;
			case EEventType::GotSick:
			{
				const auto From = SickFrom.find(Event.Customer);
				Unexplained += From == SickFrom.end() || Event.Minute != From->second ? 1 : 0;
				SickFrom.erase(Event.Customer);
				BetterAt[Event.Customer] = StartOfDay(DayOf(Event.Minute) + R.SickDays);
				++SickInRun;
				break;
			}
			case EEventType::OrderTexted:
			case EEventType::VisitorArrived:
				FromBed += Event.Minute < BetterAt[Event.Customer] ? 1 : 0;
				break;
			default:
				break;
			}
		}
		const int Mitch = Who("Undercover");
		for (const auto& [Customer, When] : SickFrom)
		{
			Unexplained += Customer != Mitch && When < End.Minute && !End.bEvicted ? 1 : 0; // a sickness that never came
		}
		Sick += SickInRun;
		Miscounted += End.Today.CustomersSick > SickInRun ? 1 : 0;
	}
	std::printf("    %d customers got sick; sales in 100 four-week runs: %s with clean bags, %s with moldy ones\n", Sick,
		Money(CleanMoney).c_str(), Money(MoldyMoney).c_str());
	EXPECT_GT(Sick, 200, "it happens again and again: at least twice in a chaotic run");
	EXPECT_TRUE(Unexplained == 0, "each one bought a moldy bag exactly SickAfterHours before, and nobody who did is missed");
	EXPECT_TRUE(FromBed == 0, "nobody orders or knocks while they're sick");
	EXPECT_TRUE(Miscounted == 0, "the day's count never runs ahead");
	EXPECT_TRUE(static_cast<double>(MoldyMoney) < 0.75 * static_cast<double>(CleanMoney), "selling mold costs at least a quarter of the sales");
}

// ---------------------------------------------------------------------------
// Saving

SIM_TEST("what the regulars remember saves and loads exactly, and a reloaded run plays on as if it never stopped")
{
	FEconomy Economy = Fresh(4);
	FEvents Events;
	FSteady Player;
	Player.OpenAfter = 15; // late now and then, for some bad memories
	Player.BagGrams = [](int Customer, int Day) { return Usual(Customer) - (Day % 3 == 0 ? 0.8f : 0.f); };
	Play(Economy, V3(), Player, At(9, 12), Events);
	int Memories = 0;
	for (const FRegular& Regular : Economy.Regulars)
	{
		Memories += static_cast<int>(Regular.Memories.size());
	}
	EXPECT_GT(Memories, 5, "after a week the regulars remember plenty");

	const SaveSim::FSection Section = SaveSim::WriteRegulars(SaveSim::CaptureRegulars(Economy, V3()));
	EXPECT_TRUE(Section.Version == SaveSim::RegularsVersion && SaveSim::CurrentVersionOf(SaveSim::Section::Regulars) == SaveSim::RegularsVersion,
		"section 33 is known to the save, at its current version");
	SaveSim::FRegularsSave Loaded;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadRegulars(Section, Loaded, Problem), "the section reads back: " + Problem);

	FEconomy Reloaded = Economy;
	for (FRegular& Regular : Reloaded.Regulars)
	{
		Regular = FRegular(); // as if the game had just started up
	}
	Reloaded.RegularsRandomState = 0;
	EXPECT_TRUE(SaveSim::RestoreRegulars(Loaded, V3(), Reloaded) == 0, "every saved regular is in the data tables");
	EXPECT_TRUE(Reloaded.RegularsRandomState == Economy.RegularsRandomState, "the regulars' random stream comes back");
	for (size_t Index = 0; Index < Economy.Customers.size(); ++Index)
	{
		EXPECT_TRUE(SameRegular(Economy.Regulars[Index], Reloaded.Regulars[Index]),
			V3().Customers[Index].Name + " is restored exactly");
	}

	FEvents Original;
	FEvents AfterLoad;
	Play(Economy, V3(), Player, At(16, 0), Original);
	Play(Reloaded, V3(), Player, At(16, 0), AfterLoad);
	bool bSame = Original.size() == AfterLoad.size();
	for (size_t Index = 0; bSame && Index < Original.size(); ++Index)
	{
		bSame = SameEvent(Original[Index], AfterLoad[Index]);
	}
	EXPECT_TRUE(bSame && !Original.empty(), "the next week plays event for event the same after the reload");
}

SIM_TEST("a version 3 run saved and loaded with the whole money side every five hours plays exactly like one that never was")
{
	const FSetup& V1 = V1Data().Setup;
	const SaveSim::FEconomySave Before = SaveSim::WriteEconomy(Fresh(1, V1), V1);
	EXPECT_TRUE(!Before.bHasRegulars && SaveSim::EconomyChanges(Before).size() == 3,
		"before version 3 the save has no regulars section, so earlier saves are unchanged");

	FSteady Player;
	Player.ReplyAfter = 40; // slow now and then, for late-reply memories
	Player.OpenAfter = 25;  // long enough for "I'm outside" texts
	Player.BagGrams = [](int Customer, int Day) { return Usual(Customer) + (Day % 4 == 0 ? -0.8f : Day % 5 == 0 ? 0.6f : 0.f); };
	Player.BagSafety = [](int, int Day) { return Day % 6 == 3 ? 0.f : 100.f; }; // a moldy jar now and then
	Player.bGivesSamples = true;
	for (std::uint64_t Seed : { 2u, 9u, 31u })
	{
		FEconomy Straight = Fresh(Seed);
		FEconomy Reloaded = Fresh(Seed);
		FEvents StraightEvents;
		FEvents ReloadedEvents;
		int Loads = 0;
		bool bLoaded = true;
		// Both runs play in the same five-hour pieces, so the only difference is the save.
		for (FMinute Until = At(1, 12); bLoaded && Until <= At(22, 0); Until += 5 * MinutesPerHour)
		{
			Play(Straight, V3(), Player, Until, StraightEvents);
			Play(Reloaded, V3(), Player, Until, ReloadedEvents);
			const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(Reloaded, V3());
			bLoaded = Saved.bHasRegulars && SaveSim::EconomyChanges(Saved).size() == 4;
			FEconomy Loaded = Fresh(999); // a different seed: the regulars' dice too must come from the save
			std::vector<std::string> Notes;
			std::string Problem;
			bLoaded = bLoaded && SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, V3(), Loaded, Notes, Problem) && Notes.empty();
			EXPECT_TRUE(bLoaded, "the money side and the regulars save as one action and load: " + Problem);
			Reloaded = Loaded;
			++Loads;
		}
		const std::string Run = ", seed " + std::to_string(Seed);
		EXPECT_GT(Loads, 90, "the run was saved and loaded many times" + Run);
		bool bSame = StraightEvents.size() == ReloadedEvents.size();
		for (size_t Index = 0; bSame && Index < StraightEvents.size(); ++Index)
		{
			bSame = SameEvent(StraightEvents[Index], ReloadedEvents[Index]);
		}
		EXPECT_TRUE(bSame, "every text, knock, memory, tip, credit and referral comes at the same minute" + Run);
		bool bSameState = Straight.Cash == Reloaded.Cash && Straight.RegularsRandomState == Reloaded.RegularsRandomState
			&& Straight.Today.Tips == Reloaded.Today.Tips && Straight.Today.CreditGiven == Reloaded.Today.CreditGiven
			&& Straight.Today.CreditRepaid == Reloaded.Today.CreditRepaid && Straight.Today.CustomersSick == Reloaded.Today.CustomersSick
			&& Straight.Orders.size() == Reloaded.Orders.size()
			&& Straight.Regulars.size() == Reloaded.Regulars.size();
		for (size_t Index = 0; bSameState && Index < Straight.Regulars.size(); ++Index)
		{
			bSameState = SameRegular(Straight.Regulars[Index], Reloaded.Regulars[Index]);
		}
		for (size_t Index = 0; bSameState && Index < Straight.Orders.size(); ++Index)
		{
			const FOrder& X = Straight.Orders[Index];
			const FOrder& Y = Reloaded.Orders[Index];
			bSameState = X.Id == Y.Id && X.bOnCredit == Y.bOnCredit && X.KnockMinute == Y.KnockMinute
				&& X.bWaitingSent == Y.bWaitingSent && X.bDoorAnswered == Y.bDoorAnswered;
		}
		EXPECT_TRUE(bSameState, "the two runs end with the same jar, diaries, debts, open orders and dice" + Run);
		int Remembered = 0;
		int Waiting = 0;
		int Sick = 0;
		for (const FEvent& Event : StraightEvents)
		{
			Remembered += Event.Type == EEventType::Remembered ? 1 : 0;
			Waiting += Event.Type == EEventType::WaitingAtDoor ? 1 : 0;
			Sick += Event.Type == EEventType::GotSick ? 1 : 0;
		}
		EXPECT_TRUE(Remembered > 20 && Waiting > 0 && Sick > 0, "the run really made memories (" + std::to_string(Remembered)
			+ "), waiting texts and sick customers (" + std::to_string(Sick) + ")" + Run);
	}
}

SIM_TEST("a save of regulars loads what it can: an unknown regular or memory is dropped, and damaged numbers are refused")
{
	using namespace SaveSim;
	FRegularsSave Saved;
	Saved.RandomState = 77;
	FRegularSave Nadia;
	Nadia.CustomerRow = "Nadia";
	Nadia.Regular.Trust = 61.5;
	Nadia.Regular.Owed = 3500;
	Nadia.Regular.bHasBought = true;
	Nadia.Regular.LastPaidPerGram = 1150.0;
	Nadia.Regular.LastGrade = PlantSim::EGrade::Loud;
	Nadia.Regular.bAskedCreditThisWeek = true;
	Nadia.Regular.bIntroduced = true;
	Nadia.Regular.IntroducedDay = 4;
	Nadia.Regular.SickMinute = At(5, 9);
	Nadia.Regular.WellDay = 7;
	Nadia.Regular.SampleMinute = At(5, 10);
	Nadia.Regular.SampleGrade = PlantSim::EGrade::Exotic;
	FMemory Memory;
	Memory.Event = ETrustEvent::LightBag;
	Memory.Minute = At(2, 19);
	Memory.Strength = 8.0;
	Memory.Detail = 3.1f;
	Memory.LastSaidInTextDay = 3;
	Memory.LastSaidAtDoorDay = 4;
	Nadia.Regular.Memories.push_back(Memory);
	FRegularSave Ghost;
	Ghost.CustomerRow = "Ghost"; // a regular the data tables no longer have
	Saved.Regulars = { Nadia, Ghost };

	// Kai, written by hand with a memory of an event a later game no longer has. A section
	// is a run of tagged fields, so his object can simply follow the saved regulars.
	FSection Section = WriteRegulars(Saved);
	{
		FFieldWriter Forgotten;
		Forgotten.WriteString(1, "ToldAJoke");
		Forgotten.WriteInt64(2, 100);
		FFieldWriter Kai;
		Kai.WriteString(1, "Kai");
		Kai.WriteDouble(2, 50.0);
		Kai.WriteObject(3, Forgotten);
		FFieldWriter Extra;
		Extra.WriteObject(2, Kai);
		Section.Payload.insert(Section.Payload.end(), Extra.Bytes().begin(), Extra.Bytes().end());
	}

	FRegularsSave Loaded;
	std::string Problem;
	EXPECT_TRUE(ReadRegulars(Section, Loaded, Problem), "it loads: " + Problem);
	const FRegularSave* LoadedNadia = nullptr;
	const FRegularSave* LoadedKai = nullptr;
	for (const FRegularSave& One : Loaded.Regulars)
	{
		LoadedNadia = One.CustomerRow == "Nadia" ? &One : LoadedNadia;
		LoadedKai = One.CustomerRow == "Kai" ? &One : LoadedKai;
	}
	EXPECT_TRUE(LoadedNadia != nullptr && SameRegular(LoadedNadia->Regular, Nadia.Regular), "every one of Nadia's fields comes back");
	EXPECT_TRUE(LoadedKai != nullptr && LoadedKai->Regular.SampleMinute == 0, "a save from before samples loads with none in anybody's pocket");
	EXPECT_TRUE(LoadedKai != nullptr && LoadedKai->Regular.Memories.empty(), "a memory the game no longer knows is dropped, not refused");

	FEconomy Economy = Fresh(1);
	EXPECT_TRUE(RestoreRegulars(Loaded, V3(), Economy) == 1, "the unknown regular is skipped and counted");
	EXPECT_TRUE(RegularOf(Economy, Who("Nadia")).Trust == 61.5, "Nadia is matched by her row name");

	FRegularsSave Broken = Saved;
	Broken.Regulars[0].Regular.Trust = std::nan("");
	EXPECT_TRUE(!ReadRegulars(WriteRegulars(Broken), Loaded, Problem), "trust that isn't a number is refused");
	Broken = Saved;
	Broken.Regulars[0].Regular.Owed = -1;
	EXPECT_TRUE(!ReadRegulars(WriteRegulars(Broken), Loaded, Problem), "a negative debt is refused");
	Broken = Saved;
	Broken.Regulars[0].Regular.SickMinute = -5;
	EXPECT_TRUE(!ReadRegulars(WriteRegulars(Broken), Loaded, Problem), "getting sick before the game began is refused");
	Broken = Saved;
	Broken.Regulars[0].Regular.WellDay = -5;
	EXPECT_TRUE(!ReadRegulars(WriteRegulars(Broken), Loaded, Problem), "a day before the first is refused");
	Broken = Saved;
	Broken.Regulars[0].Regular.SampleMinute = -5;
	EXPECT_TRUE(!ReadRegulars(WriteRegulars(Broken), Loaded, Problem), "a sample from before the game began is refused");
	Broken = Saved;
	Broken.Regulars[0].Regular.SampleGrade = static_cast<PlantSim::EGrade>(99);
	EXPECT_TRUE(!ReadRegulars(WriteRegulars(Broken), Loaded, Problem), "a sample of no grade there is is refused");
	FSection Newer = WriteRegulars(Saved);
	Newer.Version = RegularsVersion + 1;
	EXPECT_TRUE(!ReadRegulars(Newer, Loaded, Problem), "a section from a newer game is refused");
	FSection Cut = WriteRegulars(Saved);
	Cut.Payload.resize(Cut.Payload.size() / 2);
	EXPECT_TRUE(!ReadRegulars(Cut, Loaded, Problem), "a cut-off section is refused");
}

// ---------------------------------------------------------------------------
// Robustness

SIM_TEST("four weeks of version 3, 100 chaotic runs and 20 steady ones: trust stays 0 to 100, diaries within the cap, money whole and never negative")
{
	const auto Check = [](const FEconomy& End)
	{
		EXPECT_TRUE(End.Cash >= 0, "the jar never goes negative");
		for (size_t Index = 0; Index < End.Customers.size(); ++Index)
		{
			const FCustomerState& State = End.Customers[Index];
			const FRegular& Regular = End.Regulars[Index];
			EXPECT_TRUE(Regular.Trust >= 0.0 && Regular.Trust <= 100.0, "trust stays from 0 to 100");
			EXPECT_TRUE(static_cast<int>(Regular.Memories.size()) <= Rules().MaxMemories, "diaries stay within MaxMemories");
			EXPECT_TRUE(Regular.Owed >= 0 && Regular.Owed % CentsPerDollar == 0, "debts are whole dollars, never negative");
			EXPECT_TRUE(State.BudgetLeft >= 0, "budgets never go negative");
		}
	};
	const auto Start = std::chrono::steady_clock::now();
	std::map<int, int> Counts;
	int Evicted = 0;
	for (std::uint64_t Seed = 1; Seed <= 100; ++Seed)
	{
		FEconomy End;
		SimTest::FingerprintRun(V3(), Seed, 28, &Counts, &End);
		Check(End);
		Evicted += End.bEvicted ? 1 : 0;
	}
	const double Seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - Start).count();
	std::printf("    chaotic: 100 runs in %.3f s (%d evicted before the end): %d memories formed, %d waiting texts, %d repayments, %d friends sent\n",
		Seconds, Evicted, Counts[static_cast<int>(EEventType::Remembered)], Counts[static_cast<int>(EEventType::WaitingAtDoor)],
		Counts[static_cast<int>(EEventType::CreditRepaid)], Counts[static_cast<int>(EEventType::Referred)]);
	EXPECT_SECONDS(Seconds, 2.0, "seconds for 100 chaotic runs");
	for (EEventType Type : { EEventType::Remembered, EEventType::WaitingAtDoor, EEventType::Referred })
	{
		EXPECT_TRUE(Counts[static_cast<int>(Type)] > 0, "the chaotic player sees each kind of memory event");
	}

	// A steady player looked at every minute for four weeks, who keeps the regulars happy.
	std::map<int, int> Steady;
	int Lasted = 0;
	for (std::uint64_t Seed = 1; Seed <= 20; ++Seed)
	{
		FEconomy Economy = Fresh(Seed);
		FEvents Events;
		Play(Economy, V3(), FSteady(), At(29, 0), Events);
		Check(Economy);
		Lasted += Economy.bEvicted ? 0 : 1;
		for (const FEvent& Event : Events)
		{
			++Steady[static_cast<int>(Event.Type)];
		}
	}
	std::printf("    steady: %d of 20 runs kept the room all four weeks: %d tips, %d credit sales paid back, %d friends sent\n", Lasted,
		Steady[static_cast<int>(EEventType::Tipped)], Steady[static_cast<int>(EEventType::CreditRepaid)], Steady[static_cast<int>(EEventType::Referred)]);
	for (EEventType Type : { EEventType::Tipped, EEventType::CreditRepaid, EEventType::Referred })
	{
		EXPECT_TRUE(Steady[static_cast<int>(Type)] > 0, "a steady player sees tips, repaid credit and friends sent");
	}
}

SIM_TEST("nonsense memory data is named by the setup check, and can't crash the model")
{
	FSetup Broken = V3();
	Broken.Trust.Rules.MaxMemories = 0;
	Broken.Trust.Rules.TipChanceAtFullTrust = 2.f;
	Broken.Trust.Events[static_cast<int>(ETrustEvent::LightBag)].HalfLifeDays = 0.f;
	Broken.Customers[0].StartingTrust = 150.f;
	Broken.Trust.Rules.SickBelowSafety = 101.f;
	Broken.Trust.Rules.SickAfterHours = -3;
	Broken.Trust.Rules.SickDays = -1;
	Broken.Trust.Rules.SampleMinGrams = -0.5f;
	Broken.Trust.Rules.SampleAfterHours = -3;
	const std::vector<std::string> Problems = ValidateSetup(Broken);
	for (const std::string& Problem : Problems)
	{
		std::printf("    caught: %s\n", Problem.c_str());
	}
	EXPECT_TRUE(Problems.size() == 9, "the check catches no room for memories, a tip chance above 1, a half-life of 0, trust above 100, "
		"a safety score above 100, getting sick before buying or for less than no days, and a sample of less than nothing tried before it's given");
	EXPECT_TRUE(ValidateSetup(V3()).empty(), "the real version 3 data is fine");

	FEvents Events;
	FEconomy Economy = NewEconomy(Broken, At(1, 7), 1, Events);
	EXPECT_TRUE(RecordTrustEvent(Economy, Broken, 0, ETrustEvent::LightBag, std::nanf(""), Events) != 0.0, "another system can report an event");
	EXPECT_TRUE(RecordTrustEvent(Economy, Broken, 99, ETrustEvent::LightBag, 1.f, Events) == 0.0, "an unknown customer is ignored");
	EXPECT_TRUE(RecordTrustEvent(Economy, V1Data().Setup, 0, ETrustEvent::LightBag, 1.f, Events) == 0.0, "nothing is recorded while memory is off");
	const FMemory* Kept = StrongestMemory(Economy.Regulars[0], Broken.Trust, Economy.Minute);
	EXPECT_TRUE(Kept == nullptr || std::isfinite(Kept->Detail), "a broken number never gets into a memory");
	SimTest::FingerprintRun(Broken, 1, 14);
	SimTest::FingerprintRun(Broken, 2, 14, nullptr, nullptr, nullptr, std::nanf(""));
	EXPECT_TRUE(true, "two weeks on broken data run to the end, with bags whose safety isn't a number too");
}

// ---------------------------------------------------------------------------
// For the version 3 dialogue: how they feel, the memory's number, a goodbye, a friend now

namespace
{
	double StartOf(int Customer)
	{
		return std::clamp(static_cast<double>(V3().Customers[static_cast<size_t>(Customer)].StartingTrust), 0.0, 100.0);
	}

	bool SaysALine(const FEvent& Event)
	{
		return Event.Customer >= 0 && (Event.Line != ELine::None || !Event.MemoryLine.empty());
	}
}

SIM_TEST("trust levels: everyone starts with their usual lines, turns wary well below their own start and loyal well above it")
{
	const FTrustRules& R = Rules();
	EXPECT_TRUE(R.WaryBelowStart > 0.f && R.LoyalAboveStart > 0.f, "DT_TrustRules sets both cut-offs");
	FEconomy Economy = Fresh(1);
	for (int Customer = 0; Customer < static_cast<int>(V3().Customers.size()); ++Customer)
	{
		const std::string Name = V3().Customers[static_cast<size_t>(Customer)].Name;
		const double Start = StartOf(Customer);
		const double WaryLine = Start - static_cast<double>(R.WaryBelowStart);
		const double LoyalLine = Start + static_cast<double>(R.LoyalAboveStart);
		EXPECT_TRUE(TrustLevelOf(Economy, V3(), Customer) == ETrustLevel::None, Name + " starts with their usual lines");
		const auto LevelAt = [&](double Trust)
		{
			RegularOf(Economy, Customer).Trust = Trust;
			return TrustLevelOf(Economy, V3(), Customer);
		};
		if (WaryLine - 0.5 >= 0.0)
		{
			EXPECT_TRUE(LevelAt(WaryLine - 0.5) == ETrustLevel::Wary, Name + " is wary more than WaryBelowStart under their start");
		}
		EXPECT_TRUE(LevelAt(WaryLine + 0.5) == ETrustLevel::None, Name + " is still usual just above that");
		EXPECT_TRUE(LevelAt(LoyalLine - 0.5) == ETrustLevel::None, Name + " is still usual just under the loyal line");
		if (LoyalLine + 0.5 <= 100.0)
		{
			EXPECT_TRUE(LevelAt(LoyalLine + 0.5) == ETrustLevel::Loyal, Name + " is loyal more than LoyalAboveStart over their start");
		}
		RegularOf(Economy, Customer).Trust = Start;
	}
	EXPECT_TRUE(TrustLevelOf(Economy, V1Data().Setup, 0) == ETrustLevel::None, "no levels before version 3");
	EXPECT_TRUE(TrustLevelOf(Economy, V3(), -1) == ETrustLevel::None && TrustLevelOf(Economy, V3(), 999) == ETrustLevel::None,
		"no level for someone who isn't a customer");
	EXPECT_TRUE(std::string(TrustLevelName(ETrustLevel::Wary)) == "Wary" && std::string(TrustLevelName(ETrustLevel::Loyal)) == "Loyal"
		&& std::string(TrustLevelName(ETrustLevel::None)).empty(), "the level names are the DT_Barks suffixes");
}

SIM_TEST("every line carries the trust level its speaker had as they said it, and a goodbye follows each fall below StopsOrderingBelowTrust; 30 chaotic runs")
{
	const FTrustRules& R = Rules();
	const double Stops = static_cast<double>(R.StopsOrderingBelowTrust);
	int Lines = 0;
	int Checked = 0;
	int Wrong = 0;
	int Unstamped = 0;
	int Wary = 0;
	int Loyal = 0;
	int Falls = 0;
	int Goodbyes = 0;
	int MissedGoodbyes = 0;
	int ExtraGoodbyes = 0;
	for (std::uint64_t Seed = 1; Seed <= 30; ++Seed)
	{
		FEvents All;
		SimTest::FingerprintRun(V3(), Seed, 28, nullptr, nullptr, &All);
		// Replay each regular's trust from the event list alone.
		std::vector<double> Trust(V3().Customers.size());
		for (size_t Customer = 0; Customer < Trust.size(); ++Customer)
		{
			Trust[Customer] = StartOf(static_cast<int>(Customer));
		}
		for (size_t Index = 0; Index < All.size(); ++Index)
		{
			const FEvent& Event = All[Index];
			if (Event.Type == EEventType::Remembered)
			{
				const double Before = Trust[static_cast<size_t>(Event.Customer)];
				const double After = Before + Event.TrustChange;
				Trust[static_cast<size_t>(Event.Customer)] = After;
				// Trust changes are small whole and half points, so the replay is exact.
				const bool bNext = Index + 1 < All.size() && All[Index + 1].Type == EEventType::StoppedTexting && All[Index + 1].Customer == Event.Customer;
				if (Before >= Stops && After < Stops)
				{
					++Falls;
					MissedGoodbyes += bNext ? 0 : 1;
				}
				else
				{
					ExtraGoodbyes += bNext ? 1 : 0;
				}
				continue;
			}
			if (Event.Type == EEventType::StoppedTexting)
			{
				++Goodbyes;
				EXPECT_TRUE(Event.Line == ELine::StopsTexting, "a goodbye has the StopsTexting line");
			}
			if (!SaysALine(Event))
			{
				Unstamped += Event.TrustLevel == ETrustLevel::None ? 0 : 1;
			}
			else
			{
				++Lines;
				const size_t Customer = static_cast<size_t>(Event.Customer);
				const double ToWary = Trust[Customer] - (StartOf(Event.Customer) - static_cast<double>(R.WaryBelowStart));
				const double ToLoyal = Trust[Customer] - (StartOf(Event.Customer) + static_cast<double>(R.LoyalAboveStart));
				if (std::fabs(ToWary) > 1e-6 && std::fabs(ToLoyal) > 1e-6) // right on a cut-off, rounding could go either way
				{
					++Checked;
					const ETrustLevel Expected = ToWary < 0.0 ? ETrustLevel::Wary : ToLoyal > 0.0 ? ETrustLevel::Loyal : ETrustLevel::None;
					Wrong += Event.TrustLevel == Expected ? 0 : 1;
				}
				Wary += Event.TrustLevel == ETrustLevel::Wary ? 1 : 0;
				Loyal += Event.TrustLevel == ETrustLevel::Loyal ? 1 : 0;
			}
			if (Event.Type == EEventType::Referred && Event.Friend >= 0)
			{
				const size_t Friend = static_cast<size_t>(Event.Friend);
				Trust[Friend] = std::clamp(StartOf(Event.Friend) + static_cast<double>(R.ReferralTrustShare)
					* (Trust[static_cast<size_t>(Event.Customer)] - StartOf(Event.Customer)), 0.0, 100.0);
			}
		}
	}
	std::printf("    %d lines: %d wary, %d loyal; %d falls below StopsOrderingBelowTrust, %d goodbyes\n", Lines, Wary, Loyal, Falls, Goodbyes);
	EXPECT_GT(Checked, 1000, "lines checked against the replayed trust");
	EXPECT_TRUE(Wrong == 0, "every line's level matches its speaker's trust at that moment (" + std::to_string(Wrong) + " wrong)");
	EXPECT_TRUE(Unstamped == 0, "events without a line carry no level");
	EXPECT_TRUE(Wary > 0, "the chaotic player makes some regulars wary");
	EXPECT_TRUE(Falls > 0 && Goodbyes == Falls && MissedGoodbyes == 0 && ExtraGoodbyes == 0,
		"one goodbye right after each fall (" + std::to_string(MissedGoodbyes) + " missing), and none without one (" + std::to_string(ExtraGoodbyes) + ")");

	FEvents V1Events;
	SimTest::FingerprintRun(V1Data().Setup, 1, 21, nullptr, nullptr, &V1Events);
	bool bPlain = !V1Events.empty();
	for (const FEvent& Event : V1Events)
	{
		bPlain = bPlain && Event.TrustLevel == ETrustLevel::None && Event.MemoryDetail == 0.f && Event.Type != EEventType::StoppedTexting;
	}
	EXPECT_TRUE(bPlain, "version 1 has no levels, no memory numbers and no goodbyes");
}

SIM_TEST("a steady player earns Kai's loyal lines within two weeks and once-a-week Nadia's within three, and a newcomer like Tobes starts with usual lines")
{
	const int Kai = Who("Kai");
	const int Nadia = Who("Nadia");
	const int Tobes = Who("Stranger");
	int KaiLoyal = 0;
	int NadiaLoyal = 0;
	int KaiDay = 0;
	int NadiaDay = 0;
	int TobesFirst = 0;
	int TobesUsual = 0;
	const int Runs = 10;
	for (std::uint64_t Seed = 1; Seed <= static_cast<std::uint64_t>(Runs); ++Seed)
	{
		FEconomy Economy = Fresh(Seed);
		FEvents All;
		Play(Economy, V3(), FSteady(), At(22, 0), All);
		bool bKai = false;
		bool bNadia = false;
		for (const FEvent& Event : All)
		{
			const bool bLoyal = SaysALine(Event) && Event.TrustLevel == ETrustLevel::Loyal;
			if (bLoyal && Event.Customer == Kai && !bKai)
			{
				bKai = true;
				KaiDay = std::max(KaiDay, DayOf(Event.Minute));
			}
			if (bLoyal && Event.Customer == Nadia && !bNadia)
			{
				bNadia = true;
				NadiaDay = std::max(NadiaDay, DayOf(Event.Minute));
			}
		}
		bKai = bKai && KaiDay <= 14;
		KaiLoyal += bKai ? 1 : 0;
		NadiaLoyal += bNadia ? 1 : 0;
		FEconomy Introduced = Fresh(Seed);
		FEvents Scene;
		IntroduceFriend(Introduced, V3(), Tobes, Scene);
		FEvents Later;
		Play(Introduced, V3(), FSteady(), At(15, 0), Later);
		const FEvent* First = FirstFrom(Later, EEventType::OrderTexted, Tobes, 0);
		if (First != nullptr)
		{
			++TobesFirst;
			TobesUsual += First->TrustLevel == ETrustLevel::None ? 1 : 0;
		}
	}
	std::printf("    steady play: Kai loyal by day %d in %d of %d runs, Nadia by day %d in %d; Tobes' first text usual in %d of %d\n",
		KaiDay, KaiLoyal, Runs, NadiaDay, NadiaLoyal, TobesUsual, TobesFirst);
	EXPECT_TRUE(KaiLoyal >= Runs * 8 / 10, "a steady player sees Kai loyal within two weeks in most runs");
	EXPECT_TRUE(NadiaLoyal >= Runs * 8 / 10, "and Nadia, who buys about once a week, within three");
	EXPECT_TRUE(TobesFirst > 0 && TobesUsual == TobesFirst, "Tobes starts with his usual lines, not wary ones");
}

SIM_TEST("a memory line carries the memory's number: Lenny's light bag in grams, and each kind of memory in the units a line would say")
{
	const int Lenny = Who("Lenny");
	FEvents Light;
	LennyWeek(1.0f, Light);
	const FEvent* Text = FirstFrom(Light, EEventType::OrderTexted, Lenny, At(3, 0));
	EXPECT_TRUE(Text != nullptr && Text->TrustEvent == ETrustEvent::LightBag, "Lenny's next text is about the light bag");
	if (Text != nullptr)
	{
		std::printf("    Lenny's text says the bag was %.1f g\n", MemoryDetailInPlainUnits(Text->TrustEvent, Text->MemoryDetail));
		EXPECT_TRUE(std::fabs(Text->MemoryDetail - (Usual(Lenny) - 1.0f)) < 1e-4f, "the number is the light bag's true weight");
	}
	const FEvent* Knock = FirstFrom(Light, EEventType::VisitorArrived, Lenny, At(3, 0));
	EXPECT_TRUE(Knock != nullptr && Knock->MemoryDetail == (Text != nullptr ? Text->MemoryDetail : -1.f), "and the same number at the door");
	for (const FEvent& Event : Light)
	{
		EXPECT_TRUE(!Event.MemoryLine.empty() || Event.MemoryDetail == 0.f, "no number without a memory line");
	}

	EXPECT_TRUE(MemoryDetailInPlainUnits(ETrustEvent::LightBag, 6.25f) == 6.25, "grams stay grams");
	EXPECT_TRUE(MemoryDetailInPlainUnits(ETrustEvent::Late, 35.f) == 35.0, "minutes stay minutes");
	EXPECT_TRUE(std::fabs(MemoryDetailInPlainUnits(ETrustEvent::PriceAboveUsual, 1250.f) - 12.5) < 1e-9, "cents per gram become dollars per gram");
	EXPECT_TRUE(std::fabs(MemoryDetailInPlainUnits(ETrustEvent::GaveCredit, 7000.f) - 70.0) < 1e-9, "cents owed become dollars");
	EXPECT_TRUE(MemoryDetailInPlainUnits(ETrustEvent::NoReply, 5.f) == 0.0, "no number for an unanswered text");
	EXPECT_TRUE(MemoryDetailInPlainUnits(ETrustEvent::LightBag, std::nanf("")) == 0.0, "a number that isn't real says 0");
}

SIM_TEST("a goodbye: when trust falls below StopsOrderingBelowTrust they text once and go quiet, and only a second fall brings a second goodbye")
{
	const int Lenny = Who("Lenny");
	const double Stops = static_cast<double>(Rules().StopsOrderingBelowTrust);
	const auto Goodbyes = [Lenny](const FEvents& Events) { return static_cast<int>(Of(Events, EEventType::StoppedTexting, Lenny).size()); };
	FEconomy Economy = Fresh(5);
	FEvents Events;
	RegularOf(Economy, Lenny).Trust = Stops + 2.0;
	const double Change = RecordTrustEvent(Economy, V3(), Lenny, ETrustEvent::MissedMeeting, 60.f, Events);
	EXPECT_TRUE(Change == static_cast<double>(Rule(ETrustEvent::MissedMeeting).TrustChange), "RecordTrustEvent still returns the trust change");
	EXPECT_TRUE(Goodbyes(Events) == 1 && Events.back().Type == EEventType::StoppedTexting, "one goodbye, right after the memory that did it");
	if (!Events.empty())
	{
		const FEvent& Goodbye = Events.back();
		EXPECT_TRUE(Goodbye.Line == ELine::StopsTexting && Goodbye.TrustLevel == ETrustLevel::Wary && Goodbye.Minute == Economy.Minute,
			"its line is StopsTexting, said warily, at that minute");
	}
	RecordTrustEvent(Economy, V3(), Lenny, ETrustEvent::SentAway, 0.f, Events);
	EXPECT_TRUE(Goodbyes(Events) == 1, "falling further doesn't say goodbye again");
	FEvents Quiet;
	Play(Economy, V3(), FSteady(), At(15, 0), Quiet);
	EXPECT_TRUE(Of(Quiet, EEventType::OrderTexted, Lenny).empty(), "after his goodbye Lenny doesn't text for two weeks");

	RegularOf(Economy, Lenny).Trust = Stops + 2.0; // as if something won him back
	FEvents Again;
	RecordTrustEvent(Economy, V3(), Lenny, ETrustEvent::MissedMeeting, 60.f, Again);
	EXPECT_TRUE(Goodbyes(Again) == 1, "a second fall brings a second goodbye");

	FEvents Off;
	FEconomy Plain = Fresh(5, V1Data().Setup);
	RecordTrustEvent(Plain, V1Data().Setup, Lenny, ETrustEvent::MissedMeeting, 60.f, Off);
	EXPECT_TRUE(Off.empty(), "no goodbyes before version 3");
}

SIM_TEST("a story scene can bring Tobes in now: Kai sends him at once, once only, and he texts from a later day")
{
	const int Kai = Who("Kai");
	const int Tobes = Who("Stranger");
	const int Lenny = Who("Lenny");
	FEconomy Economy = Fresh(8);
	FEvents Before;
	AdvanceTo(Economy, V3(), At(5, 21), Before);
	FEvents Events;
	EXPECT_TRUE(!RegularOf(Economy, Tobes).bIntroduced, "nobody has sent Tobes yet");
	const double KaiTrust = RegularOf(Economy, Kai).Trust;
	EXPECT_TRUE(IntroduceFriend(Economy, V3(), Tobes, Events), "the scene introduces Tobes");
	const std::vector<FEvent> Referred = Of(Events, EEventType::Referred, Kai);
	EXPECT_TRUE(Events.size() == 1 && Referred.size() == 1 && Referred[0].Friend == Tobes && Referred[0].Line == ELine::None,
		"one Referred event from Kai for Tobes, with no line: the scene has its own words");
	const FRegular& Sent = RegularOf(Economy, Tobes);
	EXPECT_TRUE(Sent.bIntroduced && Sent.IntroducedDay == std::max(6, V3().Customers[static_cast<size_t>(Tobes)].FirstDay),
		"Tobes can text from tomorrow");
	const double Expected = std::clamp(StartOf(Tobes) + static_cast<double>(Rules().ReferralTrustShare) * (KaiTrust - StartOf(Kai)), 0.0, 100.0);
	EXPECT_TRUE(std::fabs(Sent.Trust - Expected) < 1e-9, "he starts as warm as Kai's trust in you makes him, as with a rolled referral");
	FEvents Twice;
	EXPECT_TRUE(!IntroduceFriend(Economy, V3(), Tobes, Twice) && Twice.empty(), "a second call does nothing");
	EXPECT_TRUE(!IntroduceFriend(Economy, V3(), Lenny, Twice) && Twice.empty(), "Lenny has nobody to be sent by");
	EXPECT_TRUE(!IntroduceFriend(Economy, V3(), -1, Twice) && !IntroduceFriend(Economy, V3(), 999, Twice), "nonsense customers are ignored");
	FEconomy Plain = Fresh(8, V1Data().Setup);
	EXPECT_TRUE(!IntroduceFriend(Plain, V1Data().Setup, Tobes, Twice) && Twice.empty(), "nothing before version 3");

	FEvents Later;
	Play(Economy, V3(), FSteady(), At(20, 0), Later);
	const FEvent* First = FirstFrom(Later, EEventType::OrderTexted, Tobes, 0);
	EXPECT_TRUE(First != nullptr && DayOf(First->Minute) >= Sent.IntroducedDay && First->Line == ELine::FirstOrder,
		"his first order text comes on or after that day");
	if (First != nullptr)
	{
		std::printf("    Tobes, brought in on day 5, first texts on day %d\n", DayOf(First->Minute));
	}
}

// ---------------------------------------------------------------------------
// Free samples (C21): product you give away, tried at home, that can bring a friend

namespace
{
	FBag Sample(PlantSim::EGrade Grade = PlantSim::EGrade::Good, float Safety = 100.f)
	{
		FBag Out;
		Out.Grams = 0.5f;
		Out.Grade = Grade;
		Out.Safety = Safety;
		return Out;
	}

	// This customer knocks now, gets a free sample and, if Bought is given, buys that bag as well.
	ESampleResult VisitWithSample(FEconomy& Economy, int Customer, const FBag& Free, const FBag* Bought, FEvents& All)
	{
		const int Id = KnockNow(Economy, Customer, All);
		const ESampleResult Result = GiveSample(Economy, V3(), Id, Free, All);
		if (Bought != nullptr)
		{
			EXPECT_TRUE(Serve(Economy, Id, *Bought, All) == EOfferResult::Sold, "the visit goes on and the bag is sold");
		}
		else
		{
			SendAway(Economy, V3(), Id, All);
		}
		return Result;
	}

	FMinute TriesAfter()
	{
		return Rules().SampleAfterHours * MinutesPerHour;
	}

	// What they remember about samples, or None.
	ETrustEvent Verdict(const FEconomy& Economy, int Customer)
	{
		for (const FMemory& Memory : Economy.Regulars[static_cast<size_t>(Customer)].Memories)
		{
			if (Memory.Event == ETrustEvent::LikedSample || Memory.Event == ETrustEvent::DislikedSample)
			{
				return Memory.Event;
			}
		}
		return ETrustEvent::None;
	}

	bool SameState(const FEconomy& A, const FEconomy& B)
	{
		bool bSame = A.Cash == B.Cash && A.RandomState == B.RandomState && A.RegularsRandomState == B.RegularsRandomState
			&& A.Orders.size() == B.Orders.size() && A.Regulars.size() == B.Regulars.size();
		for (size_t Index = 0; bSame && Index < A.Orders.size(); ++Index)
		{
			bSame = A.Orders[Index].Id == B.Orders[Index].Id && A.Orders[Index].Status == B.Orders[Index].Status
				&& A.Orders[Index].bDoorAnswered == B.Orders[Index].bDoorAnswered;
		}
		for (size_t Index = 0; bSame && Index < A.Regulars.size(); ++Index)
		{
			bSame = SameRegular(A.Regulars[Index], B.Regulars[Index]);
		}
		return bSame;
	}
}

SIM_TEST("a free sample earns nothing at the door; they try it at home, and by the next morning they remember that they liked it")
{
	const int Kai = Who("Kai");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	AdvanceTo(Economy, V3(), At(2, 19), Events);
	const int Id = KnockNow(Economy, Kai, Events);
	AnswerDoor(Economy, V3(), Id, Events);
	const FCents Cash = Economy.Cash;
	const double Before = RegularOf(Economy, Kai).Trust;
	const std::uint64_t Dice = Economy.RandomState;
	const std::uint64_t RegularsDice = Economy.RegularsRandomState;
	const size_t Said = Events.size();
	EXPECT_TRUE(GiveSample(Economy, V3(), Id, Sample(), Events) == ESampleResult::Taken, "Kai takes it");
	EXPECT_TRUE(Economy.Cash == Cash && RegularOf(Economy, Kai).Trust == Before && Events.size() == Said, "no money, no trust and no word about it yet");
	EXPECT_TRUE(Economy.RandomState == Dice && Economy.RegularsRandomState == RegularsDice, "and no dice are rolled");
	const FOrder* Order = FindOrder(Economy, Id);
	EXPECT_TRUE(Order != nullptr && Order->Status == EOrderStatus::AtDoor, "he still wants the bag he came for");
	EXPECT_TRUE(Serve(Economy, Id, Bag(Usual(Kai)), Events) == EOfferResult::Sold, "and buys it");

	const FMinute TriesAt = At(2, 19) + TriesAfter();
	EXPECT_TRUE(DayOf(TriesAt) == 3 && HourOf(TriesAt) <= 12, "he makes up his mind by the next morning");
	AdvanceTo(Economy, V3(), TriesAt - 1, Events);
	EXPECT_TRUE(Verdict(Economy, Kai) == ETrustEvent::None, "nothing until then");
	const double Morning = RegularOf(Economy, Kai).Trust;
	AdvanceTo(Economy, V3(), TriesAt, Events);
	EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::LikedSample, TriesAt, TriesAt), "then he remembers it");
	EXPECT_NEAR(RegularOf(Economy, Kai).Trust - Morning, Rule(ETrustEvent::LikedSample).TrustChange, 1e-9, "with the trust in DT_TrustEvents");
	AdvanceTo(Economy, V3(), At(5, 0), Events);
	int Verdicts = 0;
	for (const FEvent& Event : Of(Events, EEventType::Remembered, Kai))
	{
		Verdicts += Event.TrustEvent == ETrustEvent::LikedSample ? 1 : 0;
	}
	EXPECT_TRUE(Verdicts == 1, "once");
}

SIM_TEST("a sample is judged against the last bag they bought: as good or better is liked, worse is not, and somebody who never bought has nothing to compare it with")
{
	const int Kai = Who("Kai");
	const auto VerdictOn = [Kai](PlantSim::EGrade Free, const FBag* Bought)
	{
		FEvents Events;
		FEconomy Economy = Fresh(5);
		AdvanceTo(Economy, V3(), At(2, 19), Events);
		EXPECT_TRUE(VisitWithSample(Economy, Kai, Sample(Free), Bought, Events) == ESampleResult::Taken, "he takes it either way");
		RegularOf(Economy, Kai).bHasBought = Bought != nullptr;
		AdvanceTo(Economy, V3(), Economy.Minute + TriesAfter(), Events);
		return Verdict(Economy, Kai);
	};
	const FBag GoodBag = Bag(Usual(Kai), PlantSim::EGrade::Good);
	EXPECT_TRUE(VerdictOn(PlantSim::EGrade::Loud, &GoodBag) == ETrustEvent::LikedSample, "better than his bag");
	EXPECT_TRUE(VerdictOn(PlantSim::EGrade::Good, &GoodBag) == ETrustEvent::LikedSample, "the same as his bag");
	EXPECT_TRUE(VerdictOn(PlantSim::EGrade::Mids, &GoodBag) == ETrustEvent::DislikedSample, "worse than his bag");
	EXPECT_TRUE(VerdictOn(PlantSim::EGrade::Shake, nullptr) == ETrustEvent::LikedSample, "free, and the first he's had from you");
	EXPECT_TRUE(Rule(ETrustEvent::DislikedSample).TrustChange < 0.f && Rule(ETrustEvent::DislikedSample).WordOfMouth <= 0.f,
		"handing out scraps never pays");
}

SIM_TEST("a sample they liked makes a friend more likely, only at a sale and only from somebody who trusts you")
{
	const int Kai = Who("Kai");
	// 2,000 runs that differ only in the sample: he gets one on day 2 and buys on day 4.
	const auto FriendsSent = [Kai](PlantSim::EGrade Free, bool bGive, double Trust)
	{
		int Sent = 0;
		for (std::uint64_t Seed = 1; Seed <= 2000; ++Seed)
		{
			FEvents Events;
			FEconomy Economy = Fresh(Seed);
			Economy.Minute = At(2, 19);
			Economy.Orders.clear();
			RegularOf(Economy, Kai).bHasBought = true;
			RegularOf(Economy, Kai).LastGrade = PlantSim::EGrade::Good;
			const int Id = KnockNow(Economy, Kai, Events);
			if (bGive)
			{
				GiveSample(Economy, V3(), Id, Sample(Free), Events);
			}
			SendAway(Economy, V3(), Id, Events);
			AdvanceTo(Economy, V3(), At(4, 12), Events);
			EXPECT_TRUE(Of(Events, EEventType::Referred, Kai).empty(), "nobody is sent before he buys");
			RegularOf(Economy, Kai).Trust = Trust;
			Serve(Economy, KnockNow(Economy, Kai, Events), Bag(Usual(Kai)), Events);
			Sent += Of(Events, EEventType::Referred, Kai).empty() ? 0 : 1;
		}
		return Sent;
	};
	const int Without = FriendsSent(PlantSim::EGrade::Good, false, 60.0);
	const int Liked = FriendsSent(PlantSim::EGrade::Good, true, 60.0);
	const int Disliked = FriendsSent(PlantSim::EGrade::Shake, true, 60.0);
	std::printf("    Kai sends Tobes at the next sale in %.1f%% of runs, %.1f%% after a sample he liked, %.1f%% after one he didn't\n",
		Without / 20.0, Liked / 20.0, Disliked / 20.0);
	EXPECT_TRUE(Without > 0 && 4 * Liked > 5 * Without, "a sample he liked makes it at least a quarter more likely");
	EXPECT_TRUE(Disliked <= Without, "one he didn't like never helps");
	EXPECT_TRUE(FriendsSent(PlantSim::EGrade::Good, true, static_cast<double>(Rules().ReferralFromTrust) - 10.0) == 0,
		"a sample can't buy a friend from somebody who doesn't trust you");
}

SIM_TEST("one sample at a time: they take no other until they've tried the last one and forgotten it")
{
	const int Kai = Who("Kai");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	AdvanceTo(Economy, V3(), At(2, 19), Events);
	const int Id = KnockNow(Economy, Kai, Events);
	EXPECT_TRUE(GiveSample(Economy, V3(), Id, Sample(), Events) == ESampleResult::Taken, "the first");
	const FEconomy Before = Economy;
	const size_t Said = Events.size();
	EXPECT_TRUE(GiveSample(Economy, V3(), Id, Sample(), Events) == ESampleResult::TooSoon, "not another at the same visit");
	EXPECT_TRUE(SameState(Before, Economy) && Events.size() == Said, "and asking changes nothing");
	SendAway(Economy, V3(), Id, Events);
	Economy.Cash = 10000 * CentsPerDollar; // rent for the whole month

	int Again = 0;
	for (int Day = 4; Day <= 30 && Again == 0; ++Day)
	{
		AdvanceTo(Economy, V3(), At(Day, 18), Events);
		const bool bRemembers = Verdict(Economy, Kai) != ETrustEvent::None;
		const ESampleResult Result = VisitWithSample(Economy, Kai, Sample(), nullptr, Events);
		EXPECT_TRUE(Result == (bRemembers ? ESampleResult::TooSoon : ESampleResult::Taken), "taken exactly when the last one is forgotten");
		Again = Result == ESampleResult::Taken ? Day : 0;
	}
	std::printf("    after a sample on day 2, Kai takes the next on day %d\n", Again);
	EXPECT_TRUE(Again >= 8 && Again <= 16, "about once a week or two, so samples can't be a tap you leave running");
}

SIM_TEST("a sample needs somebody at the door and enough in the bag; otherwise you keep it and nothing changes")
{
	const int Kai = Who("Kai");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	AdvanceTo(Economy, V3(), At(2, 14), Events);
	const int Later = PlaceOrder(Economy, Kai, Economy.Minute, At(2, 19), EOrderStatus::Accepted);
	FEconomy Before = Economy;
	size_t Said = Events.size();
	EXPECT_TRUE(GiveSample(Economy, V3(), Later, Sample(), Events) == ESampleResult::NotAtDoor, "he isn't here yet");
	EXPECT_TRUE(GiveSample(Economy, V3(), 9999, Sample(), Events) == ESampleResult::NotAtDoor, "no such order");
	EXPECT_TRUE(SameState(Before, Economy) && Events.size() == Said, "nothing changes");

	const int Id = KnockNow(Economy, Kai, Events);
	AnswerDoor(Economy, V3(), Id, Events);
	Before = Economy;
	Said = Events.size();
	for (const float Grams : { 0.f, -1.f, Rules().SampleMinGrams - 0.01f, std::nanf(""), INFINITY })
	{
		FBag Off = Sample();
		Off.Grams = Grams;
		EXPECT_TRUE(GiveSample(Economy, V3(), Id, Off, Events) == ESampleResult::TooSmall, "not a sample: " + std::to_string(Grams) + " g");
	}
	EXPECT_TRUE(SameState(Before, Economy) && Events.size() == Said, "nothing changes");
	FBag Least = Sample();
	Least.Grams = Rules().SampleMinGrams;
	EXPECT_TRUE(GiveSample(Economy, V3(), Id, Least, Events) == ESampleResult::Taken, "the smallest one that counts");

	// Offering one opens the door, like offering a bag does, and it can be given in the middle of a haggle.
	const int Lenny = Who("Lenny");
	const FCustomer& Row = V3().Customers[static_cast<size_t>(Lenny)];
	SetPricePerGram(Economy, V3(), (Row.PaysPerGram + Row.HaggleLimitPerGram) / 2);
	const int Haggle = KnockNow(Economy, Lenny, Events);
	EXPECT_TRUE(OfferBag(Economy, V3(), Haggle, Bag(Usual(Lenny)), Events) == EOfferResult::Haggling, "Lenny makes a counter-offer");
	EXPECT_TRUE(GiveSample(Economy, V3(), Haggle, Sample(), Events) == ESampleResult::Taken, "and takes a sample on top");
	EXPECT_TRUE(AnswerHaggle(Economy, V3(), Haggle, EHaggleAnswer::MeetInMiddle, Events) == EOfferResult::Sold, "the haggle goes on as before");
	const int Nadia = Who("Nadia");
	const int Knock = KnockNow(Economy, Nadia, Events);
	GiveSample(Economy, V3(), Knock, Sample(), Events);
	EXPECT_TRUE(FindOrder(Economy, Knock) != nullptr && FindOrder(Economy, Knock)->bDoorAnswered, "offering a sample answers the door");
}

SIM_TEST("a moldy sample makes them sick like a moldy bag does, and brings nobody")
{
	const int Kai = Who("Kai");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	AdvanceTo(Economy, V3(), At(2, 19), Events);
	const FBag Clean = Bag(Usual(Kai));
	EXPECT_TRUE(VisitWithSample(Economy, Kai, Sample(PlantSim::EGrade::Exotic, MoldySafety()), &Clean, Events) == ESampleResult::Taken,
		"nobody can tell at the door");
	AdvanceTo(Economy, V3(), At(4, 0), Events);
	EXPECT_TRUE(Of(Events, EEventType::GotSick, Kai).size() == 1, "he's sick the next day, though the bag he bought was clean");
	EXPECT_TRUE(Verdict(Economy, Kai) == ETrustEvent::None, "and has nothing good to say about the sample");
	FBag Unknown = Sample();
	Unknown.Safety = std::nanf("");
	FEconomy Second = Fresh(5);
	AdvanceTo(Second, V3(), At(2, 19), Events);
	VisitWithSample(Second, Kai, Unknown, nullptr, Events);
	AdvanceTo(Second, V3(), At(4, 0), Events);
	EXPECT_TRUE(true, "a safety score that isn't a number can't crash it");
}

SIM_TEST("the undercover buyer takes every sample you offer and never tries one")
{
	const int Mitch = Who("Undercover");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	AdvanceTo(Economy, V3(), At(4, 19), Events);
	const int Id = KnockNow(Economy, Mitch, Events);
	for (int Time = 0; Time < 3; ++Time)
	{
		EXPECT_TRUE(GiveSample(Economy, V3(), Id, Sample(PlantSim::EGrade::Good, 0.f), Events) == ESampleResult::Taken, "he'll take another");
	}
	SendAway(Economy, V3(), Id, Events);
	AdvanceTo(Economy, V3(), At(8, 0), Events);
	EXPECT_TRUE(Verdict(Economy, Mitch) == ETrustEvent::None && Of(Events, EEventType::GotSick, Mitch).empty(), "and never says what he thought of it");
}

SIM_TEST("before version 3 nobody takes a sample, and offering one changes nothing")
{
	for (const FSetup* Setup : { &V1Data().Setup, &V2Data().Setup })
	{
		FEvents Events;
		FEconomy Economy = Fresh(5, *Setup);
		AdvanceTo(Economy, *Setup, At(2, 19), Events);
		const int Id = PlaceOrder(Economy, 0, Economy.Minute, Economy.Minute, EOrderStatus::Accepted);
		AdvanceTo(Economy, *Setup, Economy.Minute, Events);
		const FEconomy Before = Economy;
		const size_t Said = Events.size();
		EXPECT_TRUE(GiveSample(Economy, *Setup, Id, Sample(), Events) == ESampleResult::Off, "samples are off");
		EXPECT_TRUE(SameState(Before, Economy) && Events.size() == Said, "not even the door opens");
	}
}

SIM_TEST("a sample's verdict doesn't depend on how often the clock ticks, and survives a save and load while it's still in their pocket")
{
	const int Kai = Who("Kai");
	FEvents Once;
	FEconomy InOneGo = Fresh(5);
	AdvanceTo(InOneGo, V3(), At(2, 19), Once);
	const FBag Bought = Bag(Usual(Kai));
	VisitWithSample(InOneGo, Kai, Sample(PlantSim::EGrade::Loud), &Bought, Once);
	FEconomy MinuteByMinute = InOneGo;
	FEvents Often = Once;

	const SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(InOneGo, V3());
	FEconomy Loaded = Fresh(999);
	std::vector<std::string> Notes;
	std::string Problem;
	EXPECT_TRUE(SaveSim::ReadEconomy(&Saved.Money, &Saved.Orders, &Saved.Bills, &Saved.Regulars, V3(), Loaded, Notes, Problem), "it loads: " + Problem);
	EXPECT_TRUE(RegularOf(Loaded, Kai).SampleMinute == At(2, 19) + TriesAfter() && RegularOf(Loaded, Kai).SampleGrade == PlantSim::EGrade::Loud,
		"the sample is still in his pocket");
	FEvents AfterLoad = Once;

	AdvanceTo(InOneGo, V3(), At(9, 0), Once);
	AdvanceTo(Loaded, V3(), At(9, 0), AfterLoad);
	while (MinuteByMinute.Minute < At(9, 0))
	{
		AdvanceTo(MinuteByMinute, V3(), MinuteByMinute.Minute + 1, Often);
	}
	EXPECT_TRUE(Verdict(InOneGo, Kai) == ETrustEvent::LikedSample, "he liked it");
	EXPECT_TRUE(SameEvents(Once, Often), "a week in one step and minute by minute are the same week");
	EXPECT_TRUE(SameEvents(Once, AfterLoad), "and so is one loaded from a save");
}

SIM_TEST("four weeks of samples for everybody, 60 runs: friends come sooner, and never more than the two there are")
{
	// The same steady player, with and without a sample for whoever will take one.
	int Mentions = 0;
	const auto Run = [&Mentions](bool bSamples, double& OutDay, int& OutGiven)
	{
		int Friends = 0;
		double Days = 0.0;
		OutGiven = 0;
		for (std::uint64_t Seed = 1; Seed <= 60; ++Seed)
		{
			FEconomy Economy = Fresh(Seed);
			FEvents Events;
			FSteady Player;
			Player.bGivesSamples = bSamples;
			Player.Given = &OutGiven;
			Play(Economy, V3(), Player, At(29, 0), Events);
			const std::vector<FEvent> Sent = Of(Events, EEventType::Referred);
			EXPECT_TRUE(Sent.size() <= 2, "there are only Tobes and Wren to send");
			for (const FEvent& Text : Of(Events, EEventType::OrderTexted))
			{
				Mentions += Text.MemoryLine == Rule(ETrustEvent::LikedSample).OrderLine ? 1 : 0;
			}
			Friends += static_cast<int>(Sent.size());
			for (int Index = 0; Index < 2; ++Index)
			{
				Days += Index < static_cast<int>(Sent.size()) ? DayOf(Sent[static_cast<size_t>(Index)].Minute) : 29;
			}
		}
		OutDay = Days / 120.0;
		return Friends;
	};
	double DayWithout = 0.0;
	double DayWith = 0.0;
	int None = 0;
	int Given = 0;
	const int Without = Run(false, DayWithout, None);
	EXPECT_TRUE(Mentions == 0, "nobody thanks you for a sample you never gave");
	const int With = Run(true, DayWith, Given);
	EXPECT_GT(Mentions, Given / 10, "and the ones who got one bring it up in a text now and then");
	std::printf("    without samples: %d of 120 friends sent, on day %.1f on average; with %.1f samples a run: %d, on day %.1f, and %.1f texts about them\n",
		Without, DayWithout, Given / 60.0, With, DayWith, Mentions / 60.0);
	EXPECT_TRUE(None == 0 && Given > 0, "only the generous player gives samples");
	EXPECT_TRUE(DayWith < DayWithout, "samples bring friends sooner");
}

// ---------------------------------------------------------------------------
// Who is at the door, asked at any moment: the knock again, with what they brought up and how
// they felt as they knocked (EconomyModelTests.cpp has version one's side of it)

namespace
{
	std::string There(const FEconomy& Economy, const FSetup& Setup = V3())
	{
		return SimTest::EventTexts(VisitorsAtDoor(Economy, Setup));
	}

	// Fills this regular's diary with fresh memories that have no line for the door.
	void FillDiary(FEconomy& Economy, int Customer)
	{
		while (static_cast<int>(RegularOf(Economy, Customer).Memories.size()) < Rules().MaxMemories)
		{
			Remember(RegularOf(Economy, Customer), V3().Trust, ETrustEvent::WorseThanUsual, Economy.Minute, 0.f);
		}
	}
}

SIM_TEST("whoever is at the door keeps what they brought up at the knock and how they felt then, although opening the door changes their trust")
{
	EXPECT_TRUE(Rule(ETrustEvent::WorseThanUsual).DoorLine.empty() || Rule(ETrustEvent::WorseThanUsual).DoorLine == "None", "a worse bag has no line at the door");
	const int Kai = Who("Kai");
	for (const bool bOnTime : { true, false })
	{
		// Only just wary, so opening in time is enough to win him back; or only just loyal, so opening late loses it.
		const ETrustLevel Then = bOnTime ? ETrustLevel::Wary : ETrustLevel::Loyal;
		const std::string Who = bOnTime ? "wary, and you open in time: " : "loyal, and you open late: ";
		FEconomy Economy = Fresh(1);
		Remember(RegularOf(Economy, Kai), V3().Trust, ETrustEvent::LightBag, Economy.Minute, 2.75f);
		FEvents Events;
		AdvanceTo(Economy, V3(), Economy.Minute + MinutesPerDay, Events);
		RegularOf(Economy, Kai).Trust = StartOf(Kai) + (bOnTime ? -static_cast<double>(Rules().WaryBelowStart) - 0.5 : static_cast<double>(Rules().LoyalAboveStart) + 0.5);

		Events.clear();
		const int Id = KnockNow(Economy, Kai, Events);
		const std::vector<FEvent> Knocks = Of(Events, EEventType::VisitorArrived, Kai);
		EXPECT_TRUE(Knocks.size() == 1 && Knocks[0].MemoryLine == Rule(ETrustEvent::LightBag).DoorLine && Knocks[0].MemoryDetail == 2.75f && Knocks[0].TrustLevel == Then,
			Who + "he knocks about the light bag, feeling as he should: " + SimTest::EventTexts(Knocks));
		EXPECT_TRUE(There(Economy) == SimTest::EventTexts(Knocks), Who + "asked at once, it's his knock:\n      " + There(Economy));

		AdvanceTo(Economy, V3(), Economy.Minute + (bOnTime ? 1 : Rules().OnTimeMinutes + 1), Events);
		EXPECT_TRUE(There(Economy) == SimTest::EventTexts(Knocks), Who + "asked while the door is shut, it's his knock:\n      " + There(Economy));
		EXPECT_TRUE(AnswerDoor(Economy, V3(), Id, Events) && TrustLevelOf(Economy, V3(), Kai) == ETrustLevel::None, Who + "opening the door changes how he feels about you now");
		EXPECT_TRUE(There(Economy) == SimTest::EventTexts(Knocks), Who + "but what he said at the knock doesn't change:\n      " + There(Economy));
	}
}

SIM_TEST("a free sample they try while they're standing at your door changes their mind, not what they said at the knock")
{
	const int Kai = Who("Kai");
	for (const FMinute After : { FMinute{ 0 }, FMinute{ 5 } }) // in the very minute of the knock, and a little later
	{
		FEconomy Economy = Fresh(1);
		RegularOf(Economy, Kai).Trust = StartOf(Kai) - static_cast<double>(Rules().WaryBelowStart) - 0.5;
		RegularOf(Economy, Kai).SampleMinute = Economy.Minute + 60 + After;
		FEvents Events;
		const int Id = PlaceOrder(Economy, Kai, Economy.Minute, Economy.Minute + 60, EOrderStatus::Accepted);
		AdvanceTo(Economy, V3(), Economy.Minute + 60 + After, Events);
		const std::vector<FEvent> Knocks = Of(Events, EEventType::VisitorArrived, Kai);
		EXPECT_TRUE(Knocks.size() == 1 && Knocks[0].OrderId == Id && Knocks[0].TrustLevel == ETrustLevel::Wary, "he knocks, wary");
		EXPECT_TRUE(RemembersAt(Events, Kai, ETrustEvent::LikedSample, Economy.Minute, Economy.Minute) && TrustLevelOf(Economy, V3(), Kai) == ETrustLevel::None,
			"with the door still shut he decides he liked your sample, and isn't wary any more");
		EXPECT_TRUE(There(Economy) == SimTest::EventTexts(Knocks), "asked who is there, he is as wary as when he knocked:\n      " + There(Economy));
	}
}

SIM_TEST("every regular, at every trust from 0 to 100, on time or late: asked who is there, they feel as they did when they knocked")
{
	int Looks = 0;
	int Changed = 0;
	for (int Customer = 0; Customer < static_cast<int>(V3().Customers.size()); ++Customer)
	{
		for (int Trust = 0; Trust <= 200; ++Trust)
		{
			for (const bool bOnTime : { true, false })
			{
				FEconomy Economy = Fresh(1);
				RegularOf(Economy, Customer).Trust = Trust / 2.0;
				FEvents Events;
				const int Id = KnockNow(Economy, Customer, Events);
				const std::string Knock = SimTest::EventTexts(Of(Events, EEventType::VisitorArrived, Customer));
				const ETrustLevel Then = TrustLevelOf(Economy, V3(), Customer);
				AdvanceTo(Economy, V3(), Economy.Minute + (bOnTime ? 0 : Rules().OnTimeMinutes + 1), Events);
				AnswerDoor(Economy, V3(), Id, Events);
				++Looks;
				Changed += TrustLevelOf(Economy, V3(), Customer) != Then ? 1 : 0;
				if (There(Economy) != Knock)
				{
					EXPECT_TRUE(false, V3().Customers[static_cast<size_t>(Customer)].Name + " at trust " + std::to_string(Trust / 2.0) + ": knocked\n      " + Knock
						+ "\n    and is given as\n      " + There(Economy));
					return;
				}
			}
		}
	}
	std::printf("    %d visits, %d of them with somebody who feels different once the door is open\n", Looks, Changed);
	EXPECT_TRUE(Changed > 20, "some of them really changed their mind");
}

SIM_TEST("a diary so full that opening the door pushes out what they said at the knock: they're still there, with the usual hello and no other memory")
{
	// Real play never got here in thousands of weeks: it takes a diary full of memories stronger than the one they brought up.
	const int Kai = Who("Kai");
	FEconomy Economy = Fresh(1);
	Remember(RegularOf(Economy, Kai), V3().Trust, ETrustEvent::HeavyBag, Economy.Minute, 3.9f);
	FEvents Events;
	AdvanceTo(Economy, V3(), Economy.Minute + 2 * MinutesPerDay, Events);
	FillDiary(Economy, Kai);
	RegularOf(Economy, Kai).Trust = StartOf(Kai) - static_cast<double>(Rules().WaryBelowStart) - 0.5;
	AdvanceTo(Economy, V3(), Economy.Minute + 1, Events);

	Events.clear();
	const int Id = KnockNow(Economy, Kai, Events);
	const std::vector<FEvent> Knocks = Of(Events, EEventType::VisitorArrived, Kai);
	EXPECT_TRUE(Knocks.size() == 1 && Knocks[0].MemoryLine == Rule(ETrustEvent::HeavyBag).DoorLine && There(Economy) == SimTest::EventTexts(Knocks),
		"he knocks about the good bag, and until the door opens that is what he is given with:\n      " + There(Economy));
	EXPECT_TRUE(AnswerDoor(Economy, V3(), Id, Events), "you open the door, which he remembers");
	const FRegular& Diary = RegularOf(Economy, Kai);
	EXPECT_TRUE(static_cast<int>(Diary.Memories.size()) == Rules().MaxMemories && Diary.Memories.back().Event == ETrustEvent::OnTime
		&& std::none_of(Diary.Memories.begin(), Diary.Memories.end(), [](const FMemory& Memory) { return Memory.Event == ETrustEvent::HeavyBag; }),
		"and that takes the place of the good bag");
	FEvent Usual = Knocks.empty() ? FEvent() : Knocks[0];
	Usual.MemoryLine.clear();
	Usual.TrustEvent = ETrustEvent::None;
	Usual.MemoryDetail = 0.f;
	EXPECT_TRUE(There(Economy) == SimTest::EventText(Usual), "he's still there, as wary as at the knock, with the usual hello:\n      " + There(Economy));
}

SIM_TEST("weeks of versions 3 and 4 with somebody always looking at the door: every look gives the very knocks that were sent, memory, number and feelings too")
{
	for (const int Version : { 3, 4 })
	{
		const SimTest::FEconomyData Data = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", Version);
		const SimTest::FPreRollDataLoad PreRolls = SimTest::LoadPreRollData(RepoRoot() + "/Data", "VersionOne", Version);
		EXPECT_TRUE(Data.Problems.empty() && PreRolls.Problems.empty() && PreRolls.Data.bEnabled == (Version >= 4), "the tables load");
		SimTest::FDoorSeen Seen;
		for (std::uint64_t Seed = 1; Seed <= 60; ++Seed)
		{
			SimTest::WatchTheDoor(Data.Setup, Seed, 28, Seen, &PreRolls.Data);
		}
		const std::string In = "version " + std::to_string(Version);
		SimTest::PrintDoorSeen(In.c_str(), Seen);
		EXPECT_TRUE(Seen.Wrong == 0, In + ": " + std::to_string(Seen.Wrong) + " looks were wrong. The first: " + Seen.FirstWrong);
		EXPECT_TRUE(Seen.Opened > 1000 && Seen.Haggling > 1000 && Seen.Together > 100 && Seen.FirstVisits > 100, In + ": doors opened, haggles, two at once and first visits");
		EXPECT_TRUE(Seen.Remembering > 1000 && Seen.Loyal > 1000 && Seen.Wary > 1000 && Seen.ChangedSince > 100, In + ": memories, loyal and wary regulars, and some who changed their mind");
		EXPECT_TRUE((Seen.PreRolls > 0) == (Version >= 4), In + ": pre-rolls on the doorstep once there are any");
	}
}

SIM_TEST("moldy samples: one is taken, and no other while it's still going to make them sick or they remember that it did")
{
	const int Kai = Who("Kai");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	AdvanceTo(Economy, V3(), At(2, 19), Events);
	const int Id = KnockNow(Economy, Kai, Events);
	FBag Moldy = Sample();
	Moldy.Safety = MoldySafety();
	EXPECT_TRUE(GiveSample(Economy, V3(), Id, Moldy, Events) == ESampleResult::Taken, "the first");
	int Taken = 0;
	for (int Again = 0; Again < 11; ++Again)
	{
		Taken += GiveSample(Economy, V3(), Id, Moldy, Events) == ESampleResult::Taken ? 1 : 0;
	}
	EXPECT_TRUE(Taken == 0, "none of the other eleven");
	EXPECT_TRUE(GiveSample(Economy, V3(), Id, Sample(), Events) == ESampleResult::TooSoon, "nor a clean one");
}

SIM_TEST("somebody a bad bag is going to make sick, or who remembers that one did, takes no sample")
{
	const int Lenny = Who("Lenny");
	FEvents Events;
	FEconomy Economy = SoldOnDayTwo(Lenny, MoldySafety(), Events);
	Economy.Cash = 10000 * CentsPerDollar; // rent for the whole month
	EXPECT_TRUE(RegularOf(Economy, Lenny).SickMinute > 0, "it's going to make him sick");
	FEconomy Waiting = Economy;
	EXPECT_TRUE(VisitWithSample(Waiting, Lenny, Sample(), nullptr, Events) == ESampleResult::TooSoon, "not while that's coming");
	AdvanceTo(Economy, V3(), RegularOf(Economy, Lenny).SickMinute, Events);
	EXPECT_TRUE(RemembersAt(Events, Lenny, ETrustEvent::SoldBadBatch, 0, Economy.Minute), "it made him sick");
	EXPECT_TRUE(VisitWithSample(Economy, Lenny, Sample(), nullptr, Events) == ESampleResult::TooSoon, "and he remembers it");
}

SIM_TEST("after eviction nobody remembers anything new")
{
	const int Kai = Who("Kai");
	FEvents Events;
	FEconomy Economy = Fresh(5);
	Economy.bEvicted = true;
	const FEconomy Before = Economy;
	EXPECT_TRUE(RecordTrustEvent(Economy, V3(), Kai, ETrustEvent::LightBag, 1.f, Events) == 0.0, "no trust change");
	EXPECT_TRUE(SameState(Before, Economy) && Events.empty(), "nothing recorded");
	EXPECT_TRUE(!SetElsewhere(Economy, V3(), Kai, true) && !RegularOf(Economy, Kai).bElsewhere, "and nobody starts buying from a rival");
}
