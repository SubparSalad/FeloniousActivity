// Random play against the selling code: a player with dice of their own does
// anything the game lets a player do, in any order, for weeks, and after every
// single call the rules that must always hold are checked. Nothing here knows
// what a good week looks like; it only knows what can never happen:
//
//   - Money never appears from nowhere. The jar changes only by a sale, a tip,
//     credit paid back or a bill, by exactly the amount the event names.
//   - The jar and a regular's spending money never go below nothing.
//   - The day's summary agrees with that day's events, and yesterday's summary
//     is the day before's, with the jar as it stood at midnight.
//   - A sale is at a price the player could set and the customer could pay.
//   - An order goes text, knock, door, in that order and on time, ends once,
//     sells at most one bag, and its number never comes back.
//   - Nobody knocks outside visiting hours.
//   - Bills come due on their day, and after an eviction nothing happens.
//   - The clock never runs backward, and one long sleep gives exactly what the
//     same time gives in many short ticks.
//   - The same seed and the same choices play the same game.
//   - A call the server should refuse (a stale order number, a haggle nobody
//     started) changes nothing at all.
//   - The hallway shows exactly the customers the selling code says are there.
//
// It plays version one's real tables, version one with the regulars' memory
// switched on (version 3), and made-up tables that pass the setup check.
// The tests at the end of the file each pin one bug this play found.
//
// To play many more seeds than the few kept here, build this file with
// -DFUZZ_SELL_SEEDS=5000 (best with -fsanitize=address,undefined).
// Run the tests with: bash Tools/test-sim.sh

#include "BiggerBagWorld.h"
#include "EconomyData.h"
#include "HallwayData.h"
#include "TestFramework.h"

#include "Economy/BiggerBags.h"
#include "Economy/EconomyModel.h"
#include "Hallway/HallwayEconomy.h"
#include "Hallway/HallwayModel.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <string>
#include <vector>

#ifndef FUZZ_SELL_SEEDS
#define FUZZ_SELL_SEEDS 0 // 0: the few seeds each test names
#endif

using namespace EconomySim;

namespace
{
	std::string RepoRoot()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	// Version one's selling tables, as the one-room demo plays them.
	const FSetup& VersionOne()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne");
		return Loaded.Setup;
	}

	// The same room and rent with the rows of version 3: regulars who remember.
	const FSetup& WithMemory()
	{
		static const SimTest::FEconomyData Loaded = SimTest::LoadEconomyData(RepoRoot() + "/Data", "VersionOne", 3);
		return Loaded.Setup;
	}

	// Either of those with customers who push for a discount, which no preset switches on yet.
	FSetup WhoPush(FSetup Setup)
	{
		Setup.Rules.bDiscountTries = true;
		return Setup;
	}

	// Either of those with a button to offer a smaller bag by text, which no preset has yet.
	FSetup WhoCanOfferLess(FSetup Setup)
	{
		Setup.Rules.bCanOfferLess = true;
		return Setup;
	}

	// Either of those with regulars who work their way up to bigger bags, which no preset has on yet.
	FSetup WhoBuyBigger(const FSetup& Setup)
	{
		return SimTest::WhoBuyBigger(Setup, RepoRoot() + "/Data", 3);
	}

	// The same tables for a player who starts with savings, so the run outlasts the rent
	// whatever they do and the later weeks get played too.
	FSetup WithSavings(FSetup Setup)
	{
		Setup.Rules.StartingCash = 2000 * CentsPerDollar;
		return Setup;
	}

	const HallwaySim::FSetup& Hallway(const char* Preset)
	{
		static std::map<std::string, SimTest::FHallwayData> Loaded;
		if (Loaded.count(Preset) == 0)
		{
			Loaded[Preset] = SimTest::LoadHallwayData(RepoRoot() + "/Data", Preset);
		}
		return Loaded[Preset].Setup;
	}

	// The player's own dice, apart from the model's random streams. Never roll twice in one
	// sum or one list of arguments: compilers may roll those in either order, and then the
	// same seed plays a different game on another machine.
	struct FDice
	{
		std::uint64_t State = 0;

		std::uint64_t Next()
		{
			State += 0x9E3779B97F4A7C15ull;
			std::uint64_t Mixed = State;
			Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
			Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
			return Mixed ^ (Mixed >> 31);
		}

		// A whole number from Low to High, both included.
		std::int64_t Between(std::int64_t Low, std::int64_t High)
		{
			return High <= Low ? Low : Low + static_cast<std::int64_t>(Next() % static_cast<std::uint64_t>(High - Low + 1));
		}

		bool Chance(int Percent)
		{
			return Between(1, 100) <= Percent;
		}

		float Unit()
		{
			return static_cast<float>(Next() >> 40) / 16777216.f;
		}
	};

	// ---- Two games compared, field by field ----

	bool SameLedger(const FDayLedger& A, const FDayLedger& B)
	{
		return A.Day == B.Day && A.MoneyIn == B.MoneyIn && A.MoneyOut == B.MoneyOut && A.BagsSold == B.BagsSold
			&& A.GramsSold == B.GramsSold && A.OrdersTexted == B.OrdersTexted && A.CustomersLost == B.CustomersLost
			&& A.CashAtEnd == B.CashAtEnd && A.Tips == B.Tips && A.CreditGiven == B.CreditGiven
			&& A.CreditRepaid == B.CreditRepaid && A.CustomersSick == B.CustomersSick && A.PreRollsSold == B.PreRollsSold;
	}

	bool SameOrder(const FOrder& A, const FOrder& B)
	{
		return A.Id == B.Id && A.Customer == B.Customer && A.Package == B.Package && A.Status == B.Status
			&& A.bFirstOrder == B.bFirstOrder && A.TextMinute == B.TextMinute && A.VisitMinute == B.VisitMinute
			&& A.LeaveMinute == B.LeaveMinute && A.Bag.Grams == B.Bag.Grams && A.Bag.Grade == B.Bag.Grade
			&& A.Bag.Safety == B.Bag.Safety && A.AskPrice == B.AskPrice && A.OfferPrice == B.OfferPrice
			&& A.MiddlePrice == B.MiddlePrice && A.KnockMinute == B.KnockMinute && A.bOnCredit == B.bOnCredit
			&& A.bWaitingSent == B.bWaitingSent && A.bDoorAnswered == B.bDoorAnswered && A.PreRolls == B.PreRolls
			&& A.Bag.ShownGrams == B.Bag.ShownGrams && A.Haggle.Dice == B.Haggle.Dice && A.Haggle.Open == B.Haggle.Open
			&& A.Haggle.Reason == B.Haggle.Reason && A.Haggle.bReasonTrue == B.Haggle.bReasonTrue && A.Haggle.Text == B.Haggle.Text
			&& A.Offer.Asked == B.Offer.Asked && A.Offer.Offered == B.Offer.Offered && A.Offer.AnswerMinute == B.Offer.AnswerMinute && A.Offer.Price == B.Offer.Price;
	}

	bool SameRegular(const FRegular& A, const FRegular& B)
	{
		bool bSame = A.Trust == B.Trust && A.Memories.size() == B.Memories.size() && A.bHasBought == B.bHasBought
			&& A.LastPaidPerGram == B.LastPaidPerGram && A.LastGrade == B.LastGrade && A.Owed == B.Owed
			&& A.bAskedCreditThisWeek == B.bAskedCreditThisWeek && A.bIntroduced == B.bIntroduced
			&& A.IntroducedDay == B.IntroducedDay && A.SickMinute == B.SickMinute && A.WellDay == B.WellDay
			&& A.SampleMinute == B.SampleMinute && A.SampleGrade == B.SampleGrade && A.bElsewhere == B.bElsewhere;
		for (size_t Index = 0; bSame && Index < A.Memories.size(); ++Index)
		{
			const FMemory& M = A.Memories[Index];
			const FMemory& N = B.Memories[Index];
			bSame = M.Event == N.Event && M.Minute == N.Minute && M.Strength == N.Strength && M.Detail == N.Detail
				&& M.LastSaidInTextDay == N.LastSaidInTextDay && M.LastSaidAtDoorDay == N.LastSaidAtDoorDay;
		}
		return bSame;
	}

	// UrgeSlack: how far apart a regular's want may be. It is added up in as many steps as
	// the clock ticks, so two ways of ticking differ in its last digits (and nowhere else).
	bool SameEconomy(const FEconomy& A, const FEconomy& B, double UrgeSlack)
	{
		bool bSame = A.Minute == B.Minute && A.Cash == B.Cash && A.PricePerGram == B.PricePerGram
			&& A.Customers.size() == B.Customers.size() && A.Orders.size() == B.Orders.size() && A.Bills.size() == B.Bills.size()
			&& SameLedger(A.Today, B.Today) && SameLedger(A.Yesterday, B.Yesterday) && A.NextOrderId == B.NextOrderId
			&& A.RandomState == B.RandomState && A.bEvicted == B.bEvicted && A.RegularsRandomState == B.RegularsRandomState
			&& A.OffersRandomState == B.OffersRandomState
			&& A.Regulars.size() == B.Regulars.size();
		for (size_t Index = 0; bSame && Index < A.Customers.size(); ++Index)
		{
			const FCustomerState& C = A.Customers[Index];
			const FCustomerState& D = B.Customers[Index];
			bSame = std::fabs(C.Urge - D.Urge) <= UrgeSlack && C.BudgetLeft == D.BudgetLeft && C.bHasTexted == D.bHasTexted
				&& C.Visits == D.Visits && C.Haggle.bRemembersThinBag == D.Haggle.bRemembersThinBag
				&& C.Haggle.LastGrade == D.Haggle.LastGrade && C.Haggle.LastScore == D.Haggle.LastScore
				&& C.Bigger.Package == D.Bigger.Package && C.Bigger.FairBags == D.Bigger.FairBags && C.Bigger.LastScale == D.Bigger.LastScale
				&& C.Bigger.bToSay == D.Bigger.bToSay;
		}
		for (size_t Index = 0; bSame && Index < A.Orders.size(); ++Index)
		{
			bSame = SameOrder(A.Orders[Index], B.Orders[Index]);
		}
		for (size_t Index = 0; bSame && Index < A.Bills.size(); ++Index)
		{
			bSame = A.Bills[Index].NextDueDay == B.Bills[Index].NextDueDay && A.Bills[Index].DaysLate == B.Bills[Index].DaysLate;
		}
		for (size_t Index = 0; bSame && Index < A.Regulars.size(); ++Index)
		{
			bSame = SameRegular(A.Regulars[Index], B.Regulars[Index]);
		}
		return bSame;
	}

	bool SameEvent(const FEvent& A, const FEvent& B)
	{
		return A.Type == B.Type && A.Minute == B.Minute && A.OrderId == B.OrderId && A.Customer == B.Customer
			&& A.Package == B.Package && A.Bill == B.Bill && A.Amount == B.Amount && A.Grams == B.Grams
			&& A.VisitMinute == B.VisitMinute && A.bFirstVisit == B.bFirstVisit && A.Line == B.Line && A.BagLine == B.BagLine
			&& A.MemoryLine == B.MemoryLine && A.TrustEvent == B.TrustEvent && A.TrustChange == B.TrustChange
			&& A.Friend == B.Friend && A.bOnCredit == B.bOnCredit && A.TrustLevel == B.TrustLevel
			&& A.MemoryDetail == B.MemoryDetail && A.Count == B.Count && A.AskedPackage == B.AskedPackage;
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

	// ---- The player and the referee ----

	// What kind of player a seed is.
	enum class EHabit
	{
		Anything, // every choice is a coin toss
		Careful,  // nearly always accepts, opens and hands over the right bag at a fair price, so the run lasts
	};

	struct FOptions
	{
		int Weeks = 3;
		EHabit Habit = EHabit::Anything;
		FMinute StartMinute = -1;   // -1: the rules' wake-up hour on day 1
		int SplitCheckPercent = 100; // how often a jump of the clock is played again in small ticks and compared
		bool bCharm = false;         // the seller has some Charm at the door (a later version's skill), sometimes a broken number
	};

	// What a run did, so a test can tell the seeds it keeps really walk the paths.
	struct FTally
	{
		long Calls = 0;
		long Refused = 0; // calls the server had to refuse
		int Texts = 0, Declined = 0, Expired = 0, Knocks = 0, Haggles = 0, Sales = 0, Walked = 0, Left = 0;
		int BillsPaid = 0, BillsMissed = 0, Evictions = 0, Days = 0, TooLight = 0;
		int Tips = 0, Repaid = 0, Sick = 0, CreditSales = 0, Referred = 0, Remembered = 0;
		// Not rules, only counted for whoever explores: both are how the model is written today.
		int OverBudget = 0;     // sales for more than the customer had left to spend
		int LeftAfterNight = 0; // customers who gave up knocking at or after NightStartHour
		int Broken = 0;   // rules broken
		int Pushes[5] = {}; // by HaggleSim::EOpenOffer, where they push
		int Silent = 0;     // pushes nobody answered, which count as holding
		int TextPushes = 0, TextSettled = 0, TurnedDown = 0;
		int OfferedLess = 0, TookLess = 0, WouldWait = 0, SoldLess = 0, Bigger = 0; // offers of a smaller bag, by text

		void Add(const FTally& Other)
		{
			Calls += Other.Calls; Refused += Other.Refused;
			Texts += Other.Texts; Declined += Other.Declined; Expired += Other.Expired; Knocks += Other.Knocks;
			Haggles += Other.Haggles; Sales += Other.Sales; Walked += Other.Walked; Left += Other.Left;
			BillsPaid += Other.BillsPaid; BillsMissed += Other.BillsMissed; Evictions += Other.Evictions; Days += Other.Days;
			Silent += Other.Silent;
			TextPushes += Other.TextPushes; TextSettled += Other.TextSettled; TurnedDown += Other.TurnedDown;
			OfferedLess += Other.OfferedLess; TookLess += Other.TookLess; WouldWait += Other.WouldWait; SoldLess += Other.SoldLess; Bigger += Other.Bigger;
			for (size_t Kind = 0; Kind < 5; ++Kind)
			{
				Pushes[Kind] += Other.Pushes[Kind];
			}
			TooLight += Other.TooLight; Tips += Other.Tips; Repaid += Other.Repaid; Sick += Other.Sick;
			CreditSales += Other.CreditSales; Referred += Other.Referred; Remembered += Other.Remembered; Broken += Other.Broken; OverBudget += Other.OverBudget; LeftAfterNight += Other.LeftAfterNight;
		}
	};

	// Plays one run and checks every rule after every call.
	class FRun
	{
	public:
		FRun(const FSetup& InSetup, const HallwaySim::FSetup& InHall, std::uint64_t InSeed, const FOptions& InOptions)
			: Setup(InSetup), Hall(InHall), Seed(InSeed), Options(InOptions), bMemory(InSetup.Trust.bEnabled), bPush(InSetup.Rules.bDiscountTries)
		{
			Dice.State = InSeed * 0x2545F4914F6CDD1Dull + 99;
		}

		void Play();

		FTally Tally;
		FEvents All;     // every event of the run, in order
		FEconomy Economy;

	private:
		enum class ECall { New, Advance, Price, AnswerOrder, OfferLess, AnswerDoor, Offer, Haggle, SendAway, Sample, Hook };
		enum class EStage { Texted, Offered, Accepted, PushedByText, AtDoor, Haggling, Ended };

		// What the referee knows about an order from the events alone.
		struct FTrack
		{
			int Customer = -1;
			int Package = -1;
			EStage Stage = EStage::Texted;
			int Asked = -1;           // the size they first asked for, once you offered less
			int Smaller = -1;         // the size you offered
			FCents SmallerPrice = 0;
			FMinute AnswerBy = 0;     // when their answer has to come
			FMinute Visit = 0;
			FMinute LeaveAt = 0;
			bool bOpened = false;
			bool bCredit = false;
			bool bSold = false;
			FCents Ask = 0;
			FCents Offer = 0;
			FCents Charged = 0;        // what the offer at the door is for: Ask, or that for what the bag weighs
			bool bByWeight = false;    // asking for what it weighs
			bool bTurnedDown = false;  // they've said no to paying for extra
			HaggleSim::EOpenOffer Open = HaggleSim::EOpenOffer::None; // what the offer is about, where they push
		};

		const FSetup& Setup;
		const HallwaySim::FSetup& Hall;
		const std::uint64_t Seed;
		const FOptions Options;
		const bool bMemory;
		const bool bPush; // customers push for a discount (bDiscountTries)
		FDice Dice;

		FEvents Events;          // of the call being checked
		FEconomy Before;         // the economy before that call
		ECall Call = ECall::New;
		int CallOrder = 0;
		FBag CallBag;
		const char* Doing = "";
		bool bAdvanced = false;  // the clock has been run at least once
		FMinute StartedAt = 0;

		// The referee's own books, kept from the events alone.
		FCents Cash = 0;
		FDayLedger Today;
		FDayLedger Yesterday;
		std::vector<FCents> Budget;
		std::vector<bool> bMoneyGrew; // a payday or a bag since the last check may have brought more money than WeeklyBudget
		std::vector<bool> bPaid;      // of those, the paydays
		std::vector<FCents> Owed;
		std::vector<int> Visits;
		std::vector<double> Bought;          // orders that ended in a sale or a walk-out: each used up one want, or a smaller bag its share of one
		std::vector<double> Thanked;         // where they push: the most a gift or a kindness can have brought their next order forward, in orders
		std::vector<bool> HasTexted;
		std::vector<FBillState> Bills;
		std::vector<bool> BillHandledTonight;
		std::vector<bool> BillReminded;      // for the due day it has now
		std::vector<FMinute> BillDueSetAt;   // when its due day was set (-1: at the start)
		bool bEvictTonight = false;
		bool bEvicted = false;
		bool bExpectEvicted = false;
		FMinute LastEventMinute = 0;
		int LastSaleOrder = 0;
		std::map<int, FTrack> Tracks;
		std::vector<bool> Touched;           // regulars something was remembered about, or who were sent or got sick, in this call

		void Broken(int Line, const std::string& What)
		{
			if (Tally.Broken++ < 3) // the first few say enough; a broken rule often breaks the ones after it
			{
				SimTest::Fail(__FILE__, Line, "seed " + std::to_string(Seed) + ", day " + std::to_string(DayOf(Economy.Minute))
					+ " minute " + std::to_string(Economy.Minute) + ", " + Doing + ": " + What);
			}
		}

#define RULE(Condition, What)                 \
	do                                        \
	{                                         \
		if (!(Condition))                     \
		{                                     \
			Broken(__LINE__, What);           \
		}                                     \
	} while (false)

		bool IsCustomer(int Index) const { return Index >= 0 && Index < static_cast<int>(Setup.Customers.size()); }
		bool IsPackage(int Index) const { return Index >= 0 && Index < static_cast<int>(Setup.PackageSizes.size()); }
		static bool WholeDollars(FCents Cents) { return Cents % CentsPerDollar == 0; }

		float OrderedGrams(int Package) const { return Setup.PackageSizes[static_cast<size_t>(Package)].Grams; }

		// Where regulars order bigger bags, a big bag's price a gram is a share of the usual one. The share itself
		// is tested in BiggerBagsTests.cpp.
		bool bBigger() const { return Setup.Rules.BagsToStepUp > 0; }
		FCents Shared(FCents PerGram, int Customer, int Package, FMinute When) const
		{
			return static_cast<FCents>(std::llround(static_cast<double>(PerGram) * static_cast<double>(PriceShareFor(Setup, Customer, Package, DayOf(When)))));
		}

		// What they pay without a word, and the most they pay, for a bag of this grade, with memory off.
		void Prices(int Customer, int Package, PlantSim::EGrade Grade, FCents& OutUsual, FCents& OutLimit) const
		{
			const FCustomer& Row = Setup.Customers[static_cast<size_t>(Customer)];
			const double Multiplier = static_cast<double>(std::max(0.f, Setup.GradeMultiplier[static_cast<int>(Grade)]))
				* static_cast<double>(PriceShareFor(Setup, Customer, Package, DayOf(Economy.Minute)));
			OutUsual = BagPrice(static_cast<FCents>(std::llround(static_cast<double>(Row.PaysPerGram) * Multiplier)), OrderedGrams(Package));
			OutLimit = std::max(OutUsual,
				BagPrice(static_cast<FCents>(std::llround(static_cast<double>(Row.HaggleLimitPerGram) * Multiplier)), OrderedGrams(Package)));
		}

		float SmallestAcceptable(int Package) const
		{
			const float Grams = OrderedGrams(Package);
			float Smaller = 0.f;
			for (const FPackageSize& Size : Setup.PackageSizes)
			{
				if (Size.Grams < Grams && Size.Grams > Smaller)
				{
					Smaller = Size.Grams;
				}
			}
			return 0.5f * (Grams + Smaller);
		}

		FMinute ReminderMinute(int DueDay) const
		{
			return StartOfDay(DueDay - 1) + Setup.Rules.WakeUpHour * MinutesPerHour;
		}

		// Runs one call of the model and checks everything after it. Then, if given, runs after
		// the call's events are read and before the economy is checked: it is where the referee
		// notes what the player's own answer changed (an accepted order, an opened door).
		template <typename FDo>
		void Do(ECall Kind, int OrderId, const char* What, FDo&& Run)
		{
			Do(Kind, OrderId, What, Run, [] {});
		}

		template <typename FDo, typename FThen>
		void Do(ECall Kind, int OrderId, const char* What, FDo&& Run, FThen&& Then)
		{
			Call = Kind;
			CallOrder = OrderId;
			Doing = What;
			Before = Economy;
			Events.clear();
			Touched.assign(Setup.Customers.size(), false);
			Run();
			++Tally.Calls;
			for (const FEvent& Event : Events)
			{
				OnEvent(Event);
			}
			Then();
			CheckState();
			All.insert(All.end(), Events.begin(), Events.end());
		}

		// A call the server must refuse leaves no mark.
		void ExpectUntouched()
		{
			++Tally.Refused;
			RULE(Events.empty(), "a refused call sent an event");
			RULE(SameEconomy(Before, Economy, 0.0), "a refused call changed the economy");
		}

		void OnEvent(const FEvent& Event);
		void OnBillEvent(const FEvent& Event);
		void CheckState();
		void CheckHallway();
		void Advance(FMinute To);
		void Act();
		void ActOnOrder(const FOrder& Order);
		void TryNonsense();
		FBag PickBag(const FOrder& Order);
		// The price for this bag: the agreed one, or that for what it weighs by your scale.
		FCents Charged(const FTrack& Track, const FBag& Bag) const;
		void Weighed(const FTrack& Track, const FBag& Bag, FCents& Usual, FCents& Limit) const;
		FCharm PickCharm();
		FCents PickPrice();
	};

	// What your scale says is in a bag. A broken reading counts as right.
	float ScaleSays(const FBag& Bag)
	{
		return std::isfinite(Bag.ShownGrams) && Bag.ShownGrams > 0.f && Bag.ShownGrams <= MaxBagGrams ? Bag.ShownGrams : Bag.Grams;
	}

	FCents FRun::Charged(const FTrack& Track, const FBag& Bag) const
	{
		const float Shown = ScaleSays(Bag);
		return Track.bByWeight
			? HaggleSim::PriceByWeight(Track.Ask, Setup.PackageSizes[static_cast<size_t>(Track.Package)].Grams, Shown) : Track.Ask;
	}

	void FRun::Weighed(const FTrack& Track, const FBag& Bag, FCents& Usual, FCents& Limit) const
	{
		if (Track.bByWeight)
		{
			const float Shown = ScaleSays(Bag);
			const float Ordered = Setup.PackageSizes[static_cast<size_t>(Track.Package)].Grams;
			Usual = HaggleSim::PriceByWeight(Usual, Ordered, Shown);
			Limit = HaggleSim::PriceByWeight(Limit, Ordered, Shown);
		}
	}

	void FRun::OnBillEvent(const FEvent& Event)
	{
		RULE(Event.Bill >= 0 && Event.Bill < static_cast<int>(Bills.size()), "an event names a bill that isn't there");
		if (Event.Bill < 0 || Event.Bill >= static_cast<int>(Bills.size()))
		{
			return;
		}
		const size_t Index = static_cast<size_t>(Event.Bill);
		const FBill& Bill = Setup.Bills[Index];
		FBillState& State = Bills[Index];
		RULE(Event.Amount == Bill.Amount, "a bill event names the wrong amount");
		if (Event.Type == EEventType::RentReminder)
		{
			RULE(Event.Line == ELine::RentReminder, "a reminder without its line");
			RULE(Event.Minute == std::max(ReminderMinute(State.NextDueDay), Before.Minute) && DayOf(Event.Minute) == State.NextDueDay - 1,
				"a reminder that isn't at wake-up time the day before the bill is due");
			RULE(!BillReminded[Index], "the same bill was reminded about twice");
			BillReminded[Index] = true;
			return;
		}
		const int EndedDay = DayOf(Event.Minute) - 1;
		RULE(Event.Minute % MinutesPerDay == 0 && Call == ECall::Advance, "a bill came out of the jar at some time other than midnight");
		RULE(State.NextDueDay <= EndedDay, "a bill came out of the jar before it was due");
		RULE(!BillHandledTonight[Index], "a bill came out of the jar twice in one night");
		BillHandledTonight[Index] = true;
		// The reminder comes the morning before, unless the due day was set after that morning had gone.
		const bool bReminderWasDue = State.NextDueDay > 1 && State.DaysLate == 0
			&& (BillDueSetAt[Index] >= 0 ? ReminderMinute(State.NextDueDay) > BillDueSetAt[Index]
				: ReminderMinute(State.NextDueDay) > StartedAt || State.NextDueDay == DayOf(StartedAt) + 1);
		RULE(!bReminderWasDue || BillReminded[Index], "a bill fell due with no reminder the day before");
		if (Event.Type == EEventType::BillPaid)
		{
			++Tally.BillsPaid;
			RULE(Cash >= Bill.Amount, "a bill was paid from a jar that didn't hold it");
			RULE(Event.Line == ELine::RentTaken, "a paid bill without its line");
			Cash -= Bill.Amount;
			Today.MoneyOut += Bill.Amount;
			State.NextDueDay += std::max(1, Bill.IntervalDays);
			State.DaysLate = 0;
			BillReminded[Index] = false;
			BillDueSetAt[Index] = Event.Minute;
		}
		else
		{
			++Tally.BillsMissed;
			RULE(Cash < Bill.Amount, "a bill was missed though the jar could pay it");
			State.DaysLate += 1; // only ever grows while it stays unpaid
			bEvictTonight = bEvictTonight || State.DaysLate > Setup.Rules.EvictionDaysLate;
		}
	}

	void FRun::OnEvent(const FEvent& Event)
	{
		RULE(!bEvicted, "something happened after the eviction");
		RULE(Event.Minute >= LastEventMinute && Event.Minute >= Before.Minute && Event.Minute <= Economy.Minute,
			"an event's time is out of order");
		RULE(Call == ECall::Advance || Call == ECall::New || Event.Minute == Economy.Minute, "a player's call sent an event at another time");
		LastEventMinute = std::max(LastEventMinute, Event.Minute);
		RULE(bExpectEvicted == (Event.Type == EEventType::Evicted), "the eviction must come straight after the day that ended it, and only then");
		bExpectEvicted = false;
		RULE(std::isfinite(Event.Grams) && std::isfinite(Event.TrustChange) && std::isfinite(Event.MemoryDetail), "an event carries a broken number");

		switch (Event.Type)
		{
		case EEventType::RentReminder:
		case EEventType::BillPaid:
		case EEventType::BillMissed:
			OnBillEvent(Event);
			return;
		case EEventType::DayEnded:
		{
			++Tally.Days;
			RULE(Call == ECall::Advance && Event.Minute % MinutesPerDay == 0, "a day ended at some time other than midnight");
			RULE(DayOf(Event.Minute) == Today.Day + 1, "a day ended twice, or a day was skipped");
			RULE(Event.Amount == Cash, "the day's closing jar isn't what the events add up to");
			for (size_t Index = 0; Index < Bills.size(); ++Index)
			{
				RULE(BillHandledTonight[Index] || Bills[Index].NextDueDay > Today.Day, "a bill that was due didn't come up at midnight");
				BillHandledTonight[Index] = false;
			}
			Today.CashAtEnd = Cash;
			Yesterday = Today;
			Today = FDayLedger();
			Today.Day = Yesterday.Day + 1;
			if (bEvictTonight)
			{
				bExpectEvicted = true;
				return;
			}
			const EWeekday Weekday = WeekdayOf(Setup.Rules, Today.Day);
			for (size_t Index = 0; Index < Budget.size(); ++Index)
			{
				if (Setup.Customers[Index].PayDay == Weekday)
				{
					Budget[Index] = Setup.Customers[Index].WeeklyBudget;
					bMoneyGrew[Index] = bBigger() && Today.Day >= Setup.Rules.BiggerBagsFromDay;
					bPaid[Index] = bMoneyGrew[Index];
				}
			}
			return;
		}
		case EEventType::Evicted:
			++Tally.Evictions;
			RULE(Event.Line == ELine::EvictedPlain, "an eviction without its line");
			bEvicted = true;
			Tracks.clear();
			return;
		case EEventType::Remembered:
			++Tally.Remembered;
			RULE(bMemory && IsCustomer(Event.Customer), "a memory with memory switched off, or of nobody");
			if (IsCustomer(Event.Customer))
			{
				Touched[static_cast<size_t>(Event.Customer)] = true;
			}
			return;
		case EEventType::Referred:
			++Tally.Referred;
			RULE(bMemory && IsCustomer(Event.Customer) && IsCustomer(Event.Friend), "a friend sent with memory switched off, or by nobody");
			if (IsCustomer(Event.Friend))
			{
				Touched[static_cast<size_t>(Event.Friend)] = true;
			}
			return;
		case EEventType::StoppedTexting:
			RULE(bMemory && IsCustomer(Event.Customer), "a goodbye with memory switched off, or from nobody");
			return;
		case EEventType::GotSick:
		{
			++Tally.Sick;
			RULE(bMemory && IsCustomer(Event.Customer) && Call == ECall::Advance, "somebody got sick with memory switched off, or outside the clock");
			Today.CustomersSick += 1;
			if (IsCustomer(Event.Customer))
			{
				Touched[static_cast<size_t>(Event.Customer)] = true;
			}
			const auto Found = Tracks.find(Event.OrderId);
			if (Event.OrderId != 0)
			{
				RULE(Found != Tracks.end() && (Found->second.Stage == EStage::Texted || Found->second.Stage == EStage::Accepted
						|| Found->second.Stage == EStage::PushedByText),
					"getting sick called off an order that wasn't waiting");
			}
			if (Found != Tracks.end())
			{
				Found->second.Stage = EStage::Ended;
			}
			return;
		}
		case EEventType::Tipped:
		case EEventType::CreditRepaid:
		{
			RULE(bMemory && IsCustomer(Event.Customer), "a tip or a repayment with memory switched off, or from nobody");
			RULE(Event.OrderId == LastSaleOrder && (Call == ECall::Offer || Call == ECall::Haggle), "a tip or a repayment that didn't come with a sale");
			if (!IsCustomer(Event.Customer))
			{
				return;
			}
			const size_t Who = static_cast<size_t>(Event.Customer);
			RULE(Event.Amount > 0 && (Event.Amount <= Budget[Who] || bMoneyGrew[Who]), "a tip or a repayment of more money than they had");
			if (Event.Type == EEventType::Tipped)
			{
				++Tally.Tips;
				RULE(WholeDollars(Event.Amount) && Owed[Who] == 0, "a tip that isn't whole dollars, or from somebody who still owes");
				Today.Tips += Event.Amount;
			}
			else
			{
				++Tally.Repaid;
				RULE(Event.Amount <= Owed[Who], "they paid back more than they owed");
				Owed[Who] -= Event.Amount;
				Today.CreditRepaid += Event.Amount;
			}
			Budget[Who] -= Event.Amount;
			Cash += Event.Amount;
			Today.MoneyIn += Event.Amount;
			return;
		}
		case EEventType::PreRollsSold:
			RULE(false, "pre-rolls sold, which this player never offers");
			return;
		default:
			break;
		}

		// Everything below is about one order.
		RULE(Event.OrderId >= 1 && Event.OrderId < Economy.NextOrderId, "an event names an order number that was never given out");
		RULE(IsCustomer(Event.Customer) && IsPackage(Event.Package), "an order event without its customer or bag size");
		if (!IsCustomer(Event.Customer) || !IsPackage(Event.Package))
		{
			return;
		}
		const size_t Who = static_cast<size_t>(Event.Customer);
		const FRules& Rules = Setup.Rules;

		if (Event.Type == EEventType::OrderTexted)
		{
			++Tally.Texts;
			RULE(Call == ECall::Advance, "a text arrived outside the clock");
			RULE(Tracks.count(Event.OrderId) == 0, "an order number came back");
			RULE(Tracks.empty() || Tracks.rbegin()->first < Event.OrderId || Event.OrderId >= Before.NextOrderId
				|| FindOrder(Before, Event.OrderId) != nullptr, "an order number came back");
			for (const auto& [Id, Other] : Tracks)
			{
				RULE(Other.Customer != Event.Customer || Other.Stage == EStage::Ended, "a regular texted while their last order was still open");
			}
			const int Day = DayOf(Event.Minute);
			const int Hour = HourOf(Event.Minute);
			if (bMemory && !Touched[Who] && Who < Before.Regulars.size())
			{
				// Nothing has happened to them since the call began, so they are as they were.
				const FRegular& Regular = Before.Regulars[Who];
				RULE(Regular.bIntroduced && Day >= Regular.IntroducedDay, "a friend texted before anybody sent them");
				RULE(!Regular.bElsewhere, "a regular who buys elsewhere texted");
				RULE(Day >= Regular.WellDay, "a regular texted while still sick");
				RULE(Regular.Trust >= static_cast<double>(Setup.Trust.Rules.StopsOrderingBelowTrust), "a regular who stopped texting texted");
			}
			RULE(Day >= Setup.Customers[Who].FirstDay, "a regular texted before their first day");
			if (!bMemory)
			{
				// Their first order is given; every one after it they had to come to want, at OrdersPerWeek,
				// from their first day on. (With memory on, trust changes the pace, so it isn't checked.)
				const FMinute Since = std::max(StartedAt, StartOfDay(Setup.Customers[Who].FirstDay));
				const double Wanted = static_cast<double>(std::max(0.f, Setup.Customers[Who].OrdersPerWeek))
					/ static_cast<double>(DaysPerWeek * MinutesPerDay) * static_cast<double>(Event.Minute - Since);
				RULE(Bought[Who] <= Wanted + Thanked[Who] + 1e-6, "a regular texted more often than their OrdersPerWeek allows");
			}
			RULE(Hour >= Rules.OrderTextFirstHour && Hour < Rules.VisitFirstHour, "a text outside the hours for texts");
			RULE(Event.Line == (HasTexted[Who] ? ELine::Order : ELine::FirstOrder) || (bMemory && Event.Line == ELine::AsksCredit),
				"the first-order line on a text that isn't their first, or the other way round");
			// (A run that starts after FirstTextBeforeHour has no earlier minute to send it in that day.)
			RULE(HasTexted[Who] || Rules.FirstTextBeforeHour <= 0 || Hour < Rules.FirstTextBeforeHour
				|| (Day == DayOf(StartedAt) && HourOf(StartedAt) >= Rules.FirstTextBeforeHour), "a first text after FirstTextBeforeHour");
			// When they'll knock: this evening, on the hour, in visiting hours, and not before the text.
			const int LastHour = std::max(Rules.VisitFirstHour, Rules.NightStartHour - 1);
			const int VisitHour = HourOf(Event.VisitMinute);
			RULE(DayOf(Event.VisitMinute) == Day && Event.VisitMinute % MinutesPerHour == 0, "a visit that isn't on the hour, the same day");
			RULE(VisitHour >= Rules.VisitFirstHour && VisitHour <= LastHour, "a visit outside visiting hours");
			RULE(Event.VisitMinute >= Event.Minute + MinutesPerHour || VisitHour == LastHour, "a visit less than an hour after its text");
			RULE(Event.VisitMinute > Event.Minute, "a visit before its text");
			const FOrder* Planned = FindOrder(Before, Event.OrderId);
			RULE(Planned == nullptr || (Planned->Status == EOrderStatus::Planned && Planned->TextMinute == Event.Minute
				&& Planned->VisitMinute == Event.VisitMinute), "a text that didn't come when it was planned");
			// They only text when their money covers their usual bag, unless (version 3) they ask for credit.
			const FCents Usual = BagPrice(Shared(Setup.Customers[Who].PaysPerGram, Event.Customer, Event.Package, Event.Minute), OrderedGrams(Event.Package));
			const int UsualSize = Setup.Customers[Who].UsualOrder;
			const int TopSize = Setup.Customers[Who].TopOrder;
			RULE(Event.Package == UsualSize || (bBigger() && !Event.bOnCredit && DayOf(Event.Minute) >= Rules.BiggerBagsFromDay && IsPackage(TopSize)
				&& OrderedGrams(Event.Package) > OrderedGrams(UsualSize) && OrderedGrams(Event.Package) <= OrderedGrams(TopSize) && Bought[Who] >= Rules.BagsToStepUp),
				"a regular asked for a size they haven't come to");
			Tally.Bigger += Event.Package != UsualSize ? 1 : 0;
			RULE(bMoneyGrew[Who] || (Event.bOnCredit ? (bMemory && Budget[Who] < Usual) : Budget[Who] >= Usual),
				"a regular texted an order their money can't cover");
			HasTexted[Who] = true;
			Today.OrdersTexted += 1;
			FTrack Track;
			Track.Customer = Event.Customer;
			Track.Package = Event.Package;
			Track.Visit = Event.VisitMinute;
			Track.bCredit = Event.bOnCredit;
			Tracks[Event.OrderId] = Track;
			return;
		}

		const auto Found = Tracks.find(Event.OrderId);
		RULE(Found != Tracks.end() && Found->second.Stage != EStage::Ended, "something happened on an order that was over, or that never texted");
		if (Found == Tracks.end() || Found->second.Stage == EStage::Ended)
		{
			return;
		}
		FTrack& Track = Found->second;
		const bool bAboutLess = Event.Type == EEventType::OfferedLess || Event.Type == EEventType::OfferAnswered; // these name both sizes
		RULE(Track.Customer == Event.Customer && Track.Package == (bAboutLess ? Event.AskedPackage : Event.Package) && Track.Visit == Event.VisitMinute,
			"an order changed its customer, bag size or visit time");
		const bool bMine = Event.OrderId == CallOrder;

		switch (Event.Type)
		{
		case EEventType::OrderDeclined:
			++Tally.Declined;
			RULE(Call == ECall::AnswerOrder && bMine && Track.Stage == EStage::Texted, "an order was declined that nobody declined");
			Track.Stage = EStage::Ended;
			break;
		case EEventType::OfferedLess:
			++Tally.OfferedLess;
			RULE(Setup.Rules.bCanOfferLess && Call == ECall::OfferLess && bMine && Track.Stage == EStage::Texted, "less was offered that nobody offered");
			RULE(OrderedGrams(Event.Package) < OrderedGrams(Track.Package), "the offer isn't a smaller bag");
			RULE(WholeDollars(Event.Amount) && Event.Amount <= BagPrice(Shared(Before.PricePerGram, Event.Customer, Track.Package, Event.Minute), OrderedGrams(Track.Package)), "a smaller bag that costs more than the bigger one");
			Track.Stage = EStage::Offered;
			Track.Asked = Track.Package;
			Track.Smaller = Event.Package;
			Track.SmallerPrice = Event.Amount;
			break;
		case EEventType::OfferAnswered:
		{
			const bool bTakes = Event.Line == ELine::OfferTakes;
			++(bTakes ? Tally.TookLess : Tally.WouldWait);
			RULE(bTakes || Event.Line == ELine::OfferWaits, "an answer to an offer that is neither a yes nor a wait");
			RULE(Track.Stage == EStage::Offered && Track.Smaller == Event.Package && Track.SmallerPrice == Event.Amount, "an answer to an offer nobody made");
			RULE(Event.Minute <= Track.Visit && (Call == ECall::OfferLess || (Call == ECall::Advance && Event.Minute == Track.AnswerBy)),
				"an answer to an offer after the knock, or at another time than their reply takes");
			if (bTakes)
			{
				Track.Stage = EStage::Accepted;
				Track.Package = Event.Package;
				Track.Ask = Event.Amount;
			}
			else
			{
				Track.Stage = EStage::Ended;
			}
			break;
		}
		case EEventType::OrderExpired:
			++Tally.Expired;
			RULE(Call == ECall::Advance && Track.Stage == EStage::Texted && Event.Minute == Track.Visit,
				"an order expired that was answered, or not at its visit time");
			Track.Stage = EStage::Ended;
			break;
		case EEventType::VisitorArrived:
			++Tally.Knocks;
			RULE(Call == ECall::Advance && Track.Stage == EStage::Accepted, "a knock without an accepted order");
			RULE(Event.Minute == Track.Visit, "a knock at another time than the text said");
			RULE(HourOf(Event.Minute) >= Rules.VisitFirstHour && HourOf(Event.Minute) < std::max(Rules.VisitFirstHour + 1, Rules.NightStartHour),
				"a knock outside visiting hours");
			RULE(Event.bFirstVisit == (Visits[Who] == 0), "first-visit flag on a visit that isn't their first, or the other way round");
			Visits[Who] += 1;
			Track.Stage = EStage::AtDoor;
			Track.LeaveAt = Event.Minute + std::max(1, Rules.DoorWaitMinutes);
			break;
		case EEventType::WaitingAtDoor:
			RULE(bMemory && Call == ECall::Advance && Track.Stage == EStage::AtDoor && !Track.bOpened, "a text from outside a door that was opened");
			break;
		case EEventType::HaggleStarted:
		{
			++Tally.Haggles;
			if (Event.bByText)
			{
				++Tally.TextPushes;
				RULE(bPush && Call == ECall::AnswerOrder && bMine && Track.Stage == EStage::Texted, "a push by text that no yes started");
				RULE(Event.Offer == HaggleSim::EOpenOffer::Discount && Event.Reason >= 0 && Event.Reason < static_cast<int>(Setup.Haggle.Reasons.size())
					&& Event.MemoryLine.size() > 4 && Event.MemoryLine.compare(Event.MemoryLine.size() - 4, 4, "Text") == 0,
					"a push by text without a reason and a line of its own");
				RULE(Event.Amount >= 0 && WholeDollars(Event.Amount) && Event.Amount < Event.Asked, "an offer by text that isn't below the asking price, in whole dollars");
				Track.Stage = EStage::PushedByText;
				Track.Offer = Event.Amount;
				Track.Ask = Event.Asked;
				break;
			}
			RULE(Call == ECall::Offer && bMine && Track.Stage == EStage::AtDoor, "a haggle that no offered bag started");
			Track.Stage = EStage::Haggling;
			Track.bOpened = true;
			Track.Offer = Event.Amount;
			Track.Open = Event.Offer;
			Track.LeaveAt = std::max(Track.LeaveAt, Event.Minute + std::max(1, Rules.DoorWaitMinutes));
			Track.Charged = Charged(Track, CallBag);
			RULE(Event.Amount >= 0 && WholeDollars(Event.Amount) && Event.Amount < Track.Charged, "a counter-offer that isn't below the asking price, in whole dollars");
			if (!bMemory)
			{
				FCents Usual = 0;
				FCents Limit = 0;
				Prices(Track.Customer, Track.Package, CallBag.Grade, Usual, Limit);
				Weighed(Track, CallBag, Usual, Limit);
				RULE(Track.Charged <= Limit && (Event.Amount == Usual || Event.Offer == HaggleSim::EOpenOffer::Discount || Event.Offer == HaggleSim::EOpenOffer::ThinBag),
					"a haggle outside what this customer pays");
				RULE(Event.Offer != HaggleSim::EOpenOffer::Discount || Track.Charged <= Usual, "a reason from the table for a price that is simply too high");
				RULE(Event.Offer != HaggleSim::EOpenOffer::ThinBag || Event.Amount <= Usual, "a thin bag that pays better than their usual price");
			}
			RULE(bPush == (Event.Offer != HaggleSim::EOpenOffer::None), "a push while haggling is switched off, or an offer by the old rules while it's on");
			RULE((Event.Offer == HaggleSim::EOpenOffer::Discount) == (Event.Reason >= 0) && Event.Reason < static_cast<int>(Setup.Haggle.Reasons.size()),
				"a push without its reason, or a reason without a push");
			RULE((Event.Offer == HaggleSim::EOpenOffer::ThinBag) == (Event.Line == ELine::ThinBag), "a word about a thin bag that isn't one, or the other way round");
			RULE(Event.Asked == Track.Charged, "the event names another price than the one you agreed on, or that for what the bag weighs");
			if (bPush)
			{
				++Tally.Pushes[static_cast<size_t>(Event.Offer)];
			}
			break;
		}
		case EEventType::ExtraTurnedDown:
			++Tally.TurnedDown;
			RULE(bPush && Call == ECall::Offer && bMine && Track.Stage == EStage::AtDoor && Track.bByWeight, "extra turned down that nobody asked money for");
			RULE(Event.Line == ELine::NoExtra && WholeDollars(Event.Amount), "a no to the extra without its line or its price");
			Track.bOpened = true;
			if (!Track.bTurnedDown)
			{
				Track.LeaveAt = std::max(Track.LeaveAt, Event.Minute + std::max(1, Rules.DoorWaitMinutes));
			}
			Track.bTurnedDown = true;
			break;
		case EEventType::PushSettled:
		{
			++Tally.TextSettled;
			RULE(bPush && bMine == (Call == ECall::Haggle) && Track.Stage == EStage::PushedByText && Event.bByText
				&& (Call == ECall::Haggle || (Call == ECall::Advance && Event.Minute == Track.Visit)), "an answer to a push by text that nobody made");
			const bool bInTheMiddle = Event.Line == ELine::MetInMiddle && Event.Amount >= Track.Offer && Event.Amount <= Track.Ask && WholeDollars(Event.Amount);
			RULE((Event.Line == ELine::HeldPays && Event.Amount == Track.Ask) || (Call == ECall::Haggle && (bInTheMiddle
				|| (Event.Line == ELine::GotDiscount && Event.Amount == Track.Offer))), "a price after a push by text that no answer gives");
			Track.Ask = Event.Amount;
			Track.Stage = EStage::Accepted;
			break;
		}
		case EEventType::SaleCompleted:
		{
			++Tally.Sales;
			const bool bAtDoor = Track.Stage == EStage::AtDoor;
			RULE((Call == ECall::Offer && bAtDoor && Event.Line == ELine::Thanks)
				|| (Call == ECall::Haggle && Track.Stage == EStage::Haggling && (Event.Line == ELine::MetInMiddle || Event.Line == ELine::HeldPays))
				|| (bPush && Call == ECall::Haggle && Track.Stage == EStage::Haggling && Event.Line == ELine::GotDiscount)
				|| (bPush && Call == ECall::Advance && Track.Stage == EStage::Haggling && Event.Line == ELine::HeldPays && Event.Minute == Track.LeaveAt),
				"a sale that no bag, haggle answer or silence made");
			Tally.Silent += Call == ECall::Advance ? 1 : 0;
			RULE((bMine || Call == ECall::Advance) && !Track.bSold, "a second bag sold on one order, or one sold to somebody else");
			const FBag& Bag = bAtDoor ? CallBag : FindOrder(Before, Event.OrderId)->Bag;
			if (bAtDoor)
			{
				Track.Charged = Charged(Track, Bag);
			}
			const FCents Ask = Track.Charged; // the agreed price, or that for what the bag weighs
			// A smaller bag than they asked for goes at the price a gram of the one they asked for, so the lowest
			// price there can be is the biggest size's.
			FCents PlayerLow = BagPrice(std::max<FCents>(1, Rules.PlayerMinPricePerGram), OrderedGrams(Track.Package));
			const FCents PlayerHigh = BagPrice(Rules.PlayerMaxPricePerGram, OrderedGrams(Track.Package));
			const bool bAtAShare = bBigger() && (Track.Asked >= 0 || OrderedGrams(Track.Package) > OrderedGrams(Setup.Customers[Who].UsualOrder));
			PlayerLow = bAtAShare ? PlayerLow / 2 - CentsPerDollar : PlayerLow;
			RULE(Event.Amount >= 0 && WholeDollars(Event.Amount), "a sale that isn't whole dollars");
			RULE(Track.Ask >= PlayerLow && Track.Ask <= PlayerHigh, "a bag asked for at a price the phone can't be set to");
			RULE(Event.Amount <= Ask, "a sale above the asking price");
			if (Event.Line == ELine::Thanks || Event.Line == ELine::HeldPays)
			{
				RULE(Event.Amount == Ask, "a sale at the asking price that isn't the asking price");
			}
			else if (Event.Line == ELine::GotDiscount || Track.Open == HaggleSim::EOpenOffer::Final || Track.Open == HaggleSim::EOpenOffer::ThinBag)
			{
				RULE(Event.Amount == Track.Offer, "you let them have it, or there was no middle, and they paid something else than their offer");
			}
			else
			{
				RULE(Event.Amount > Track.Offer || (bPush && Ask - Track.Offer <= 100), "meeting in the middle paid no more than their own offer");
			}
			if (!bMemory)
			{
				FCents Usual = 0;
				FCents Limit = 0;
				Prices(Track.Customer, Track.Package, Bag.Grade, Usual, Limit);
				Weighed(Track, Bag, Usual, Limit);
				RULE(Event.Amount <= Limit, "a sale above the most this customer pays");
				// Where they push, a price above their usual is only haggled over now and then (the more, the nearer to their limit).
				RULE(Event.Line != ELine::Thanks || Event.Amount <= Usual || bPush, "a sale without a haggle above their usual price");
				const FCents HalfWay = ((Ask + (bPush ? Track.Offer : Usual)) / 2 + 50) / 100 * 100;
				RULE(Event.Line != ELine::MetInMiddle || Track.Open == HaggleSim::EOpenOffer::ThinBag || (Options.bCharm ? Event.Amount >= HalfWay : Event.Amount == HalfWay),
					"the middle isn't half way, in whole dollars (or higher, with Charm)");
			}
			RULE(Event.Grams == Bag.Grams && Bag.Grams >= SmallestAcceptable(Track.Package) && Bag.Grams <= MaxBagGrams,
				"a sale of a bag that wasn't the one offered, or was too light to offer");
			const float Tolerance = std::max(0.f, Setup.Customers[Who].LightBagToleranceGrams);
			const float Off = Bag.Grams - OrderedGrams(Track.Package);
			RULE(Event.BagLine == ELine::None || Event.BagLine == ELine::LightBag || Event.BagLine == ELine::HeavyBag, "a bag line that isn't about the bag");
			if (bPush)
			{
				// Only what they know about: a thin bag they saw or weighed at home, and extra that was a present.
				RULE(!Event.bFoundAtHome || Event.BagLine == ELine::LightBag, "found thin at home, and not a word");
				// A final offer for a bag that shows short already takes the missing bud off: they saw it.
				const bool bSaw = Track.Open == HaggleSim::EOpenOffer::ThinBag || (Track.Open == HaggleSim::EOpenOffer::Final && !Track.bByWeight
					&& HaggleSim::ShowsThin(Setup.Haggle.Rules, Setup.Haggle.People[Who], OrderedGrams(Track.Package), Bag.Grams));
				RULE(Event.BagLine != ELine::LightBag || Event.bFoundAtHome || bSaw, "a light bag remarked on that they can't know about");
				RULE(Event.BagLine != ELine::HeavyBag || (!Track.bByWeight && !Track.bTurnedDown && Off > Tolerance - 0.01f), "thanked for extra that wasn't a present");
				RULE(Off > Tolerance + 0.01f && !Track.bByWeight && !Track.bTurnedDown && !Event.bFoundAtHome && !bSaw
					? Event.BagLine == ELine::HeavyBag : true, "no remark about a heavy bag");
			}
			else
			{
				RULE(!Event.bFoundAtHome, "a bag weighed at home with haggling switched off");
				RULE(std::fabs(Off) < Tolerance - 0.01f ? Event.BagLine == ELine::None : true, "a remark about a bag inside their tolerance");
				RULE(Off < -Tolerance - 0.01f ? Event.BagLine == ELine::LightBag : true, "no remark about a light bag");
				RULE(Off > Tolerance + 0.01f ? Event.BagLine == ELine::HeavyBag : true, "no remark about a heavy bag");
			}
			RULE(Event.bOnCredit == Track.bCredit, "a sale on credit that wasn't asked for, or the other way round");
			if (Event.bOnCredit)
			{
				++Tally.CreditSales;
				Owed[Who] += Event.Amount;
				Today.CreditGiven += Event.Amount;
			}
			else
			{
				// Not a rule: they only text when their money covers their usual bag at their usual price,
				// but a haggle can end above that, and then they pay it and are left with nothing.
				Tally.OverBudget += Event.Amount > Budget[Who] ? 1 : 0;
				Cash += Event.Amount;
				Today.MoneyIn += Event.Amount;
				Budget[Who] = std::max<FCents>(0, Budget[Who] - Event.Amount);
				bMoneyGrew[Who] = bMoneyGrew[Who] || (bBigger() && DayOf(Event.Minute) >= Rules.BiggerBagsFromDay);
			}
			Today.BagsSold += 1;
			Today.GramsSold += Event.Grams;
			Bought[Who] += Track.Asked < 0 ? 1.0 : static_cast<double>(OrderedGrams(Track.Package)) / static_cast<double>(OrderedGrams(Track.Asked));
			Thanked[Who] += bPush ? static_cast<double>(Setup.Haggle.Rules.FatBagUrge + Setup.Haggle.Rules.KindUrge) : 0.0;
			Tally.SoldLess += Track.Asked < 0 ? 0 : 1;
			Track.bSold = true;
			Track.Stage = EStage::Ended;
			LastSaleOrder = Event.OrderId;
			break;
		}
		case EEventType::WalkedAway:
			++Tally.Walked;
			RULE((bMine || Call == ECall::Advance) && ((Call == ECall::Offer && Track.Stage == EStage::AtDoor && Event.Line == ELine::TooExpensive)
				|| (Call == ECall::Haggle && Track.Stage == EStage::Haggling && Event.Line == ELine::HeldLeaves)
				|| (bPush && Call == ECall::Advance && Track.Stage == EStage::Haggling && Event.Line == ELine::HeldLeaves && Event.Minute == Track.LeaveAt)
				|| (bPush && Track.Stage == EStage::PushedByText && Event.Line == ELine::HeldLeaves && Event.bByText
					&& (Call == ECall::Haggle || (Call == ECall::Advance && Event.Minute == Track.Visit)))),
				"a customer walked away from nothing");
			Tally.Silent += Call == ECall::Advance ? 1 : 0;
			if (!bMemory && Call == ECall::Offer)
			{
				FCents Usual = 0;
				FCents Limit = 0;
				Prices(Track.Customer, Track.Package, CallBag.Grade, Usual, Limit);
				Weighed(Track, CallBag, Usual, Limit);
				RULE(Event.Amount > Limit, "a customer walked from a price inside their limit without a haggle");
			}
			Today.CustomersLost += 1;
			Bought[Who] += 1; // they've bought elsewhere
			Track.Stage = EStage::Ended;
			break;
		case EEventType::VisitorLeft:
			++Tally.Left;
			Tally.LeftAfterNight += HourOf(Event.Minute) >= Rules.NightStartHour || DayOf(Event.Minute) != DayOf(Track.Visit) ? 1 : 0;
			RULE(Track.Stage == EStage::AtDoor || Track.Stage == EStage::Haggling, "a visitor left who wasn't at the door");
			if (Call == ECall::Advance)
			{
				RULE(Event.Minute == Track.LeaveAt, "a visitor gave up at another time than the door wait says");
				RULE(!bPush || Track.Stage != EStage::Haggling, "silence at the door let somebody go who had pushed, in place of holding your price");
				const bool bNeverOpened = Track.Stage == EStage::AtDoor && !Track.bOpened;
				RULE(Event.Line == (bNeverOpened ? (bMemory ? ELine::GaveUp : ELine::NoAnswer) : ELine::None),
					"the nobody-answered text after a door that was opened, or none after one that wasn't");
			}
			else
			{
				RULE(Call == ECall::SendAway && bMine && Event.Line == ELine::None, "a visitor left on a call that doesn't send anybody away");
			}
			Today.CustomersLost += 1;
			Track.Stage = EStage::Ended;
			break;
		default:
			RULE(false, "an event this referee doesn't know");
			break;
		}
	}

	void FRun::CheckState()
	{
		// The clock.
		RULE(Economy.Minute >= Before.Minute, "the clock ran backward");
		RULE(Call == ECall::Advance || Call == ECall::New || Economy.Minute == Before.Minute, "a player's call moved the clock");

		// The money.
		RULE(Economy.Cash == Cash, "the jar isn't what it was plus the money in, minus the money out");
		RULE(Economy.Cash >= 0, "the jar went below nothing");
		RULE(SameLedger(Economy.Today, Today), "today's summary doesn't agree with today's events");
		RULE(SameLedger(Economy.Yesterday, Yesterday), "yesterday's summary isn't the day before's, closed at midnight");
		RULE(Economy.Today.Day == DayOf(Economy.Minute) || Economy.bEvicted, "today's summary is for another day");
		RULE(std::isfinite(Economy.Today.GramsSold) && Economy.Today.GramsSold >= 0.f, "the grams sold are a broken number");
		RULE(Economy.PricePerGram >= std::max<FCents>(1, Setup.Rules.PlayerMinPricePerGram)
			&& Economy.PricePerGram <= std::max(Setup.Rules.PlayerMinPricePerGram, Setup.Rules.PlayerMaxPricePerGram),
			"the phone's price is outside the rules' limits");

		// The regulars.
		RULE(Economy.Customers.size() == Setup.Customers.size() && Economy.Bills.size() == Setup.Bills.size(), "a regular or a bill went missing");
		for (size_t Index = 0; Index < Economy.Customers.size() && Index < Budget.size(); ++Index)
		{
			const FCustomerState& State = Economy.Customers[Index];
			RULE(State.BudgetLeft >= 0, "a regular's spending money went below nothing");
			if (bMoneyGrew[Index]) // the week's money for a bigger size, which BiggerBagsTests.cpp works out
			{
				const FCustomer& Person = Setup.Customers[Index];
				const auto SizeOn = [&Person](const FCustomerState& Of) { return Of.Bigger.Package >= 0 ? Of.Bigger.Package : Person.UsualOrder; };
				RULE(State.BudgetLeft == Budget[Index] || bPaid[Index]
					|| (Index < Before.Customers.size() && OrderedGrams(SizeOn(State)) > OrderedGrams(SizeOn(Before.Customers[Index]))),
					"a regular got more money without a payday or a bigger size");
				const float Pay = Setup.Trust.bEnabled ? std::max(1.f, Setup.Trust.Rules.PayAtFullTrust) : 1.f; // the most trust can add
				const FCents Week = BiggerBagSim::WeekMoney(BiggerBagSim::RulesOf(Setup.Rules), Setup.PackageSizes, { Person.UsualOrder, Person.TopOrder }, State.Bigger,
					Person.PaysPerGram, Person.WeeklyBudget, State.Bigger.LastScale * Pay, DayOf(Economy.Minute));
				RULE(State.BudgetLeft - Budget[Index] <= Week, "bigger bags brought more than a week's money");
				RULE(State.BudgetLeft >= Budget[Index], "bigger bags left a regular with less money");
				Budget[Index] = State.BudgetLeft;
				bMoneyGrew[Index] = false;
				bPaid[Index] = false;
			}
			RULE(State.BudgetLeft == Budget[Index], "a regular's spending money changed by something other than a payday or what they paid");
			// Where they push, a thin bag they noticed, or extra they paid for, can put it below nothing.
			RULE(std::isfinite(State.Urge) && State.Urge >= (bPush ? -1.0 : 0.0) && State.Urge <= 2.0, "a regular's want is outside its range");
			RULE(State.Visits == Visits[Index] && State.bHasTexted == HasTexted[Index], "a regular's visits or first text don't agree with the events");
			if (bMemory && Index < Economy.Regulars.size())
			{
				const FRegular& Regular = Economy.Regulars[Index];
				RULE(Regular.Owed == Owed[Index] && Regular.Owed >= 0, "what a regular owes isn't the credit given minus what came back");
				RULE(std::isfinite(Regular.Trust) && Regular.Trust >= 0.0 && Regular.Trust <= 100.0, "trust is outside 0 to 100");
				RULE(static_cast<int>(Regular.Memories.size()) <= std::max(0, Setup.Trust.Rules.MaxMemories), "more memories than a regular keeps");
			}
		}

		// The open orders.
		RULE(Economy.NextOrderId >= Before.NextOrderId, "order numbers went backward");
		int LastId = 0;
		std::vector<bool> HasOrder(Setup.Customers.size(), false);
		for (const FOrder& Order : Economy.Orders)
		{
			RULE(Order.Id > LastId && Order.Id < Economy.NextOrderId, "order numbers aren't unique and rising");
			LastId = Order.Id;
			RULE(Order.Id >= Before.NextOrderId || FindOrder(Before, Order.Id) != nullptr || Call == ECall::New, "an order number came back");
			RULE(IsCustomer(Order.Customer) && IsPackage(Order.Package), "an open order without its customer or bag size");
			if (!IsCustomer(Order.Customer) || !IsPackage(Order.Package))
			{
				continue;
			}
			RULE(!HasOrder[static_cast<size_t>(Order.Customer)], "two open orders for one regular");
			HasOrder[static_cast<size_t>(Order.Customer)] = true;
			RULE(Order.TextMinute < Order.VisitMinute, "an order's visit isn't after its text");
			const auto Found = Tracks.find(Order.Id);
			const bool bKnown = Found != Tracks.end();
			switch (Order.Status)
			{
			case EOrderStatus::Planned:
				RULE(!bKnown, "an order that texted went back to being planned");
				RULE(bAdvanced ? Order.TextMinute > Economy.Minute : Order.TextMinute >= Economy.Minute, "a planned text's time has gone and it didn't arrive");
				break;
			case EOrderStatus::PushedByText:
				RULE(bPush && bKnown && Found->second.Stage == EStage::PushedByText, "an order waits for an answer to a push by text that the events say wasn't made");
				RULE(Order.VisitMinute > Economy.Minute, "a push by text is still waiting after the hour they'd come");
				RULE(!bKnown || (Order.AskPrice == Found->second.Ask && Order.OfferPrice == Found->second.Offer), "the prices of a push by text changed while it waited");
				RULE(Order.Haggle.Text == HaggleSim::ETextPush::Waiting, "a push by text that isn't marked as waiting");
				break;
			case EOrderStatus::Texted:
				RULE(bKnown && Found->second.Stage == EStage::Texted, "an order is waiting for an answer that the events say it isn't");
				RULE(Order.TextMinute <= Economy.Minute && Order.VisitMinute > Economy.Minute, "an unanswered order is past its visit time");
				RULE(Order.AskPrice == 0, "an order has a price before anybody said yes to it");
				break;
			case EOrderStatus::Offered:
				RULE(bKnown && Found->second.Stage == EStage::Offered, "somebody thinks about an offer that the events say wasn't made");
				RULE(Order.Offer.AnswerMinute > Economy.Minute && Order.Offer.AnswerMinute <= Order.VisitMinute, "their answer is late, or would come after their knock");
				RULE(Order.AskPrice == 0, "an order has a price before anybody said yes to it");
				break;
			case EOrderStatus::Accepted:
				RULE(bKnown && Found->second.Stage == EStage::Accepted, "an order is accepted that the events say isn't");
				RULE(Order.VisitMinute > Economy.Minute, "an accepted order's visit time has gone with no knock");
				RULE(!bKnown || Order.AskPrice == Found->second.Ask, "an accepted order's price isn't the one from the yes");
				break;
			case EOrderStatus::AtDoor:
			case EOrderStatus::Haggling:
				RULE(bKnown && Found->second.Stage == (Order.Status == EOrderStatus::AtDoor ? EStage::AtDoor : EStage::Haggling),
					"somebody is at the door that the events say isn't");
				RULE(Order.VisitMinute <= Economy.Minute && Order.VisitMinute <= Order.LeaveMinute && Order.LeaveMinute > Economy.Minute,
					"somebody is at the door before their visit time or after they gave up");
				RULE(!bKnown || (Order.LeaveMinute == Found->second.LeaveAt && Order.bDoorAnswered == Found->second.bOpened),
					"the time they give up, or whether the door was opened, doesn't agree with what happened");
				RULE(!bKnown || Order.AskPrice == Found->second.Ask, "the asking price isn't the one from the yes");
				if (Order.Status == EOrderStatus::Haggling)
				{
					RULE(bKnown && PriceAsked(Setup, Order) == Found->second.Charged && Order.OfferPrice == Found->second.Offer, "a haggle's prices changed after it began");
					RULE(Order.Haggle.Open == HaggleSim::EOpenOffer::ThinBag || Order.Haggle.Open == HaggleSim::EOpenOffer::Final ? Order.MiddlePrice == Order.OfferPrice
						: (Order.OfferPrice < Order.MiddlePrice && Order.MiddlePrice <= PriceAsked(Setup, Order) && WholeDollars(Order.MiddlePrice)),
						"the middle price isn't between their offer and the asking price");
				}
				break;
			}
		}
		for (const auto& [Id, Track] : Tracks)
		{
			RULE(Track.Stage == EStage::Ended || FindOrder(Economy, Id) != nullptr, "an order vanished without an event to say how it ended");
		}

		// The bills.
		for (size_t Index = 0; Index < Economy.Bills.size() && Index < Bills.size(); ++Index)
		{
			RULE(Economy.Bills[Index].NextDueDay == Bills[Index].NextDueDay && Economy.Bills[Index].DaysLate == Bills[Index].DaysLate,
				"a bill's due day or nights late don't agree with the events");
			RULE(DaysUntilDue(Economy, static_cast<int>(Index)) == Bills[Index].NextDueDay - DayOf(Economy.Minute), "DaysUntilDue is wrong");
			RULE(Bills[Index].DaysLate <= Setup.Rules.EvictionDaysLate || bEvicted, "a bill is later than an eviction allows, with no eviction");
		}
		RULE(DaysUntilDue(Economy, -1) == -1 && DaysUntilDue(Economy, static_cast<int>(Economy.Bills.size())) == -1, "DaysUntilDue for no bill");

		// The end.
		RULE(Economy.bEvicted == bEvicted && !bExpectEvicted, "evicted without the event, or the event without the eviction");
		RULE(!Economy.bEvicted || Economy.Orders.empty(), "orders left open after the eviction");
	}

	// The hallway must show exactly the people the selling code says are there or on their way.
	void FRun::CheckHallway()
	{
		Doing = "the hallway";
		const FMinute LookAhead = Dice.Between(0, 90);
		const std::vector<HallwaySim::FCaller> Callers = HallwaySim::CallersFromOrders(Hall, Economy, Setup, LookAhead);
		size_t Expected = 0;
		bool bAnyoneHere = false;
		for (const FOrder& Order : Economy.Orders)
		{
			const bool bHere = Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling;
			const bool bComing = Order.Status == EOrderStatus::Accepted && Order.VisitMinute <= Economy.Minute + LookAhead;
			bAnyoneHere = bAnyoneHere || bHere;
			if (!bHere && !bComing)
			{
				continue;
			}
			++Expected;
			const auto Found = std::find_if(Callers.begin(), Callers.end(), [&Order](const HallwaySim::FCaller& Caller) { return Caller.Id == Order.Id; });
			RULE(Found != Callers.end(), "a customer at the door or on the way isn't in the hallway");
			if (Found == Callers.end())
			{
				continue;
			}
			RULE(Found->VisitMinute == Order.VisitMinute, "the hallway moved a customer's knock");
			RULE(Found->LeaveMinute == (bHere ? Order.LeaveMinute : Order.VisitMinute + Setup.Rules.DoorWaitMinutes), "the hallway moved the time a customer gives up");
			RULE(Found->Person == HallwaySim::FindPerson(Hall, Setup.Customers[static_cast<size_t>(Order.Customer)].Name), "the hallway shows somebody else");
			RULE(Found->Person >= 0, "a customer with no row in the hallway's people");

			// Their walk and their knocks, if nobody opens.
			const double WalkCm = static_cast<double>(Dice.Between(0, 3000));
			const std::vector<HallwaySim::FCue> Cues = HallwaySim::PlanKnocks(Hall, Found->Person, Found->VisitMinute, Found->LeaveMinute, WalkCm);
			RULE(Found->Person < 0 || Cues.size() >= 3, "a customer with no walk, knock and giving up");
			if (Cues.size() < 3)
			{
				continue;
			}
			RULE(Cues[0].Cue == HallwaySim::ECue::WalksIn && Cues[0].Minute <= Found->VisitMinute, "they don't walk in before they knock");
			RULE(Cues[0].Minute == Found->VisitMinute - HallwaySim::WalkMinutes(Hall, Found->Person, WalkCm), "the walk isn't as long as the walk takes");
			RULE(Cues[1].Cue == HallwaySim::ECue::Knocks && Cues[1].Minute == Found->VisitMinute, "the first knock isn't at the visit time");
			RULE(Cues.back().Cue == HallwaySim::ECue::GivesUp && Cues.back().Minute == Found->LeaveMinute, "they don't give up when the selling code says");
			const FMinute Again = Hall.People[static_cast<size_t>(Found->Person)].KnockAgainMinutes;
			RULE(Again > 0 || Cues.size() == 3, "somebody who knocks once knocked again");
			for (size_t Index = 2; Index + 1 < Cues.size(); ++Index)
			{
				RULE(Cues[Index].Cue == HallwaySim::ECue::KnocksAgain && Cues[Index].Minute == Cues[Index - 1].Minute + Again
					&& Cues[Index].Minute < Found->LeaveMinute, "a knock again that isn't KnockAgainMinutes after the last, before they give up");
			}
			RULE(Again <= 0 || Cues[Cues.size() - 2].Minute + Again >= Found->LeaveMinute, "they stopped knocking before they gave up");
		}
		RULE(Callers.size() == Expected, "somebody is in the hallway that no order put there");

		// One person at the door: whoever wanted to knock first, and only somebody who is really there.
		const int AtDoor = HallwaySim::AtTheDoor(Callers, Economy.Minute);
		RULE((AtDoor >= 0) == bAnyoneHere && AtDoor < static_cast<int>(Callers.size()), "the door is taken with nobody there, or free with somebody knocking");
		for (size_t Index = 0; AtDoor >= 0 && Index < Callers.size(); ++Index)
		{
			const HallwaySim::FCaller& First = Callers[static_cast<size_t>(AtDoor)];
			const HallwaySim::FCaller& Other = Callers[Index];
			const bool bHere = Other.VisitMinute <= Economy.Minute && Economy.Minute < Other.LeaveMinute;
			RULE(!bHere || First.VisitMinute < Other.VisitMinute || (First.VisitMinute == Other.VisitMinute && First.Id <= Other.Id),
				"somebody who came later is at the door first");
			const HallwaySim::EWait Wait = HallwaySim::WaitsWhere(Hall, Callers, static_cast<int>(Index), Economy.Minute);
			RULE(static_cast<int>(Wait) < HallwaySim::WaitCount, "somebody waits nowhere");
		}
	}

	// Runs the clock to a minute, and, often, plays the same stretch again in small ticks to compare.
	void FRun::Advance(FMinute To)
	{
		const bool bSplit = To > Economy.Minute + 1 && Dice.Chance(Options.SplitCheckPercent);
		FEconomy Twin;
		if (bSplit)
		{
			Twin = Economy;
		}
		Do(ECall::Advance, 0, "the clock", [&] { AdvanceTo(Economy, Setup, To, Events); });
		RULE(Economy.Minute == std::max(Before.Minute, To), "the clock didn't stop at the minute asked for");
		bAdvanced = true;
		if (bSplit)
		{
			Doing = "the same stretch in small ticks";
			FEvents TwinEvents;
			while (Twin.Minute < To)
			{
				const FMinute Tick = Dice.Chance(50) ? Dice.Between(1, 20) : Dice.Between(20, 600);
				AdvanceTo(Twin, Setup, std::min(To, Twin.Minute + Tick), TwinEvents);
			}
			RULE(SameEvents(Events, TwinEvents), "one jump of the clock and many small ticks gave different events");
			RULE(SameEconomy(Economy, Twin, 1e-9), "one jump of the clock and many small ticks left different economies");
		}
		CheckHallway();
	}

	FCents FRun::PickPrice()
	{
		const FRules& Rules = Setup.Rules;
		if (Options.Habit == EHabit::Careful && Dice.Chance(85))
		{
			return Dice.Between(8, 11) * CentsPerDollar; // near what regulars pay
		}
		switch (Dice.Between(0, 9))
		{
		case 0: return Dice.Between(Rules.PlayerMinPricePerGram - 500, Rules.PlayerMaxPricePerGram + 500); // odd cents, sometimes past the limits
		case 1: return Dice.Chance(50) ? std::numeric_limits<FCents>::min() : std::numeric_limits<FCents>::max();
		case 2: return Dice.Between(Rules.PlayerMinPricePerGram, Rules.PlayerMaxPricePerGram);
		default: break;
		}
		// Around what some regular pays, where haggles happen.
		const FCustomer& Someone = Setup.Customers[static_cast<size_t>(Dice.Between(0, static_cast<std::int64_t>(Setup.Customers.size()) - 1))];
		return Dice.Between(Someone.PaysPerGram - 200, Someone.HaggleLimitPerGram + 200);
	}

	FCharm FRun::PickCharm()
	{
		FCharm Charm;
		if (!Options.bCharm || Dice.Chance(40))
		{
			return Charm;
		}
		static const float Odd[] = { -1.f, 0.f, 1.f, 50.f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
			-std::numeric_limits<float>::infinity(), std::numeric_limits<float>::max() };
		Charm.BetterPriceShare = Dice.Chance(80) ? 0.6f * Dice.Unit() : Odd[Dice.Between(0, 7)];
		Charm.ReferralBonus = Dice.Chance(80) ? Dice.Unit() : Odd[Dice.Between(0, 7)];
		return Charm;
	}

	FBag FRun::PickBag(const FOrder& Order)
	{
		const float Ordered = OrderedGrams(Order.Package);
		const float Tolerance = Setup.Customers[static_cast<size_t>(Order.Customer)].LightBagToleranceGrams;
		FBag Bag;
		Bag.Grade = static_cast<PlantSim::EGrade>(Dice.Between(0, GradeCount - 1));
		Bag.Safety = bMemory && Dice.Chance(85) ? 100.f : 100.f * Dice.Unit();
		Bag.Grams = Ordered;
		if (bPush && Dice.Chance(35))
		{
			// Short enough to show, with a scale that is right, a little off, or broken.
			static const float Odd[] = { 0.f, -1.f, 1e9f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() };
			Bag.Grams = std::max(SmallestAcceptable(Order.Package), Ordered * (0.6f + 0.4f * Dice.Unit()));
			Bag.ShownGrams = Dice.Chance(20) ? Odd[Dice.Between(0, 4)] : Bag.Grams * (0.9f + 0.2f * Dice.Unit());
			return Bag;
		}
		if (Options.Habit == EHabit::Careful && Dice.Chance(85))
		{
			return Bag;
		}
		switch (Dice.Between(0, 15))
		{
		case 0: Bag.Grams = 0.f; break;
		case 1: Bag.Grams = -Ordered; break;
		case 2: Bag.Grams = std::numeric_limits<float>::quiet_NaN(); break;
		case 3: Bag.Grams = Dice.Chance(50) ? std::numeric_limits<float>::infinity() : -std::numeric_limits<float>::infinity(); break;
		case 4: Bag.Grams = Dice.Chance(50) ? MaxBagGrams : std::nextafter(MaxBagGrams, 2.f * MaxBagGrams); break;
		case 5: Bag.Grams = std::numeric_limits<float>::max(); break;
		case 6: Bag.Grams = SmallestAcceptable(Order.Package); break;                       // the lightest bag they take
		case 7: Bag.Grams = std::nextafter(SmallestAcceptable(Order.Package), 0.f); break;  // a hair lighter than that
		case 8: Bag.Grams = Ordered - Tolerance; break;                                     // exactly at their tolerance
		case 9: Bag.Grams = Ordered + Tolerance; break;
		case 10: Bag.Grams = Ordered * (0.5f + Dice.Unit()); break;                          // light or heavy
		case 11: Bag.Grams = Ordered + 3.f * Tolerance + Dice.Unit(); break;                 // heavy
		case 12: Bag.Grams = Ordered * 4.f; break;                                           // a much bigger bag
		default: break;                                                                      // exact
		}
		return Bag;
	}

	void FRun::ActOnOrder(const FOrder& Order)
	{
		const bool bCareful = Options.Habit == EHabit::Careful;
		const int Id = Order.Id;
		switch (Order.Status)
		{
		case EOrderStatus::Planned:
		case EOrderStatus::Accepted:
		case EOrderStatus::Offered:
			break; // nothing a player may do; TryNonsense tries anyway
		case EOrderStatus::PushedByText:
		{
			if (Dice.Chance(20))
			{
				break; // say nothing
			}
			const EHaggleAnswer Answer = Dice.Chance(33) ? EHaggleAnswer::LetThemHaveIt : Dice.Chance(50) ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle;
			EOfferResult Result = EOfferResult::NotAtDoor;
			Do(ECall::Haggle, Id, "answering a push by text", [&] { Result = AnswerHaggle(Economy, Setup, Id, Answer, Events, PickCharm()); });
			RULE(Result == EOfferResult::Agreed || (Result == EOfferResult::WalkedAway && Answer == EHaggleAnswer::Hold),
				"an answer by text that neither settles it nor loses them");
			RULE((Result == EOfferResult::Agreed) == (FindOrder(Economy, Id) != nullptr), "they're coming, or they aren't");
			break;
		}
		case EOrderStatus::Texted:
			if (Setup.Rules.bCanOfferLess && Dice.Chance(35))
			{
				const int Package = static_cast<int>(Dice.Between(0, static_cast<std::int64_t>(Setup.PackageSizes.size()) - 1));
				const float Spare = Dice.Unit() * 1.2f * OrderedGrams(Order.Package);
				const int Reply = static_cast<int>(Dice.Between(0, Dice.Chance(20) ? 900 : 15));
				const bool bFits = IsPackage(Package) && OrderedGrams(Package) < OrderedGrams(Order.Package) && OrderedGrams(Package) <= Spare + 0.001f
					&& OrderedGrams(Order.Package) > Spare + 0.001f;
				bool bDone = false;
				Tracks[Id].AnswerBy = Economy.Minute + Reply;
				Do(ECall::OfferLess, Id, "offering a smaller bag", [&] { bDone = OfferLess(Economy, Setup, Id, Package, Spare, Reply, Events); });
				RULE(bDone == bFits, "a smaller bag that couldn't be offered, or one that shouldn't have been");
				if (!bDone)
				{
					ExpectUntouched();
				}
				break;
			}
			if (Dice.Chance(bCareful ? 90 : 45))
			{
				const bool bAccept = Dice.Chance(bCareful ? 97 : 75);
				bool bDone = false;
				Do(ECall::AnswerOrder, Id, bAccept ? "accepting an order" : "declining an order",
					[&] { bDone = AnswerOrder(Economy, Setup, Id, bAccept, Events); },
					[&]
					{
						if (bDone && bAccept && Tracks[Id].Stage != EStage::PushedByText)
						{
							Tracks[Id].Stage = EStage::Accepted;
							Tracks[Id].Ask = BagPrice(Shared(Economy.PricePerGram, Order.Customer, Tracks[Id].Package, Economy.Minute), OrderedGrams(Tracks[Id].Package)); // fixed by the yes, whatever the phone says later
						}
					});
				RULE(bDone, "a texted order couldn't be answered");
				RULE(!bAccept || (FindOrder(Economy, Id) != nullptr && (FindOrder(Economy, Id)->Status == EOrderStatus::Accepted
					|| (bPush && FindOrder(Economy, Id)->Status == EOrderStatus::PushedByText))), "an accepted order isn't accepted");
			}
			break;
		case EOrderStatus::AtDoor:
		{
			const int Choice = static_cast<int>(Dice.Between(0, 99));
			if (Choice < (bCareful ? 5 : 20))
			{
				break; // let them knock
			}
			if (Choice < (bCareful ? 10 : 35))
			{
				bool bOpened = false;
				Do(ECall::AnswerDoor, Id, "opening the door", [&] { bOpened = AnswerDoor(Economy, Setup, Id, Events); },
					[&] { if (bOpened) { Tracks[Id].bOpened = true; } });
				RULE(bOpened != Order.bDoorAnswered, "the door opens once, and only once");
				if (!bOpened)
				{
					ExpectUntouched();
				}
				break;
			}
			if (Choice < (bCareful ? 12 : 45))
			{
				bool bGone = false;
				Do(ECall::SendAway, Id, "sending a customer away", [&] { bGone = SendAway(Economy, Setup, Id, Events); });
				RULE(bGone && FindOrder(Economy, Id) == nullptr, "a customer at the door couldn't be sent away");
				break;
			}
			if (bMemory && Choice < 55)
			{
				FBag Sample = PickBag(Order);
				Sample.Grams = Dice.Chance(70) ? 0.3f + Dice.Unit() : Sample.Grams;
				ESampleResult Result = ESampleResult::Off;
				Do(ECall::Sample, Id, "handing over a sample", [&] { Result = GiveSample(Economy, Setup, Id, Sample, Events); },
					[&] { Tracks[Id].bOpened = true; });
				RULE(Result != ESampleResult::Off && Result != ESampleResult::NotAtDoor, "a sample at an open door was refused as if nobody was there");
				break;
			}
			if (Dice.Chance(bCareful ? 10 : 30))
			{
				Do(ECall::Price, 0, "changing the price", [&] { SetPricePerGram(Economy, Setup, PickPrice()); });
			}
			CallBag = PickBag(Order);
			EOfferResult Result = EOfferResult::NotAtDoor;
			const FCharm Charm = PickCharm();
			// Somebody else at the door is waiting on an answer to their offer: this one isn't even let in.
			const bool bSomebodyHaggles = std::any_of(Economy.Orders.begin(), Economy.Orders.end(),
				[Id](const FOrder& Other) { return Other.Id != Id && Other.Status == EOrderStatus::Haggling; });
			const EBagPrice How = bPush && Dice.Chance(40) ? EBagPrice::ByWeight : EBagPrice::Agreed;
			const bool bOff = std::fabs(ScaleSays(CallBag) - OrderedGrams(Order.Package))
				> Setup.Haggle.Rules.FairBagGrams + 0.001f;
			if (!bSomebodyHaggles && Tracks.count(Id) != 0)
			{
				Tracks[Id].bByWeight = How == EBagPrice::ByWeight && bOff;
			}
			Do(ECall::Offer, Id, "offering a bag", [&] { Result = OfferBag(Economy, Setup, Id, CallBag, Events, Charm, How); },
				[&] { if (!bSomebodyHaggles && Tracks[Id].Stage != EStage::Ended) { Tracks[Id].bOpened = true; } });
			const auto Has = [this](EEventType Type) {
				return std::any_of(Events.begin(), Events.end(), [Type](const FEvent& Event) { return Event.Type == Type; });
			};
			RULE(Result != EOfferResult::NotAtDoor, "a bag offered at the door was refused as if nobody was there");
			RULE((Result == EOfferResult::AnswerFirst) == bSomebodyHaggles, "a bag was offered past somebody waiting on an answer, or refused with nobody waiting");
			if (Result == EOfferResult::AnswerFirst)
			{
				RULE(Events.empty(), "an offer that has to wait still made something happen");
				break;
			}
			RULE((Result == EOfferResult::Sold) == Has(EEventType::SaleCompleted) && (Result == EOfferResult::Haggling) == Has(EEventType::HaggleStarted)
				&& (Result == EOfferResult::WalkedAway) == Has(EEventType::WalkedAway)
				&& (Result == EOfferResult::TurnedDownExtra) == Has(EEventType::ExtraTurnedDown), "the answer to an offered bag doesn't agree with its events");
			const bool bBroken = !std::isfinite(CallBag.Grams) || CallBag.Grams > MaxBagGrams || CallBag.Grams < SmallestAcceptable(Order.Package);
			RULE((Result == EOfferResult::BagTooLight) == bBroken, "a bag was refused as too light that wasn't, or the other way round");
			if (Result == EOfferResult::BagTooLight)
			{
				++Tally.TooLight;
				// They saw you, and nothing else happened.
				FEconomy Opened = Before;
				for (FOrder& Open : Opened.Orders)
				{
					Open.bDoorAnswered = Open.bDoorAnswered || Open.Id == Id;
				}
				RULE(bMemory || (Events.empty() && SameEconomy(Opened, Economy, 0.0)), "a refused bag changed more than the open door");
				RULE(Economy.Cash == Before.Cash, "a refused bag moved money");
			}
			if (!bMemory && !bBroken && !(How == EBagPrice::ByWeight && bOff))
			{
				FCents Usual = 0;
				FCents Limit = 0;
				Prices(Order.Customer, Order.Package, CallBag.Grade, Usual, Limit);
				const FCents Ask = Order.AskPrice; // what you agreed
				const EOfferResult Should = Ask <= Usual ? EOfferResult::Sold : Ask > Limit ? EOfferResult::WalkedAway : EOfferResult::Haggling;
				// Where they push, they may do it at any price inside their limit, and may let a dear one go.
				RULE(bPush && Ask <= Limit ? Result == EOfferResult::Sold || Result == EOfferResult::Haggling : Result == Should, "at or below their usual price they pay, above their limit they walk, between they haggle");
			}
			break;
		}
		case EOrderStatus::Haggling:
		{
			const int Choice = static_cast<int>(Dice.Between(0, 99));
			if (Choice < 15)
			{
				break; // think about it
			}
			if (Choice < 25)
			{
				bool bGone = false;
				Do(ECall::SendAway, Id, "sending a haggler away", [&] { bGone = SendAway(Economy, Setup, Id, Events); });
				RULE(bGone && FindOrder(Economy, Id) == nullptr, "a haggler couldn't be sent away");
				break;
			}
			if (Choice < 35)
			{
				Do(ECall::Price, 0, "changing the price mid-haggle", [&] { SetPricePerGram(Economy, Setup, PickPrice()); });
			}
			const EHaggleAnswer Answer = bPush && Dice.Chance(33) ? EHaggleAnswer::LetThemHaveIt
				: Dice.Chance(50) ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle;
			EOfferResult Result = EOfferResult::NotAtDoor;
			Do(ECall::Haggle, Id, Answer == EHaggleAnswer::Hold ? "holding the price" : Answer == EHaggleAnswer::MeetInMiddle ? "meeting in the middle" : "letting them have it",
				[&] { Result = AnswerHaggle(Economy, Setup, Id, Answer, Events, PickCharm()); });
			RULE(Result == EOfferResult::Sold || (Result == EOfferResult::WalkedAway && Answer == EHaggleAnswer::Hold),
				"meeting in the middle and letting them have it always sell; holding sells or they walk");
			RULE(FindOrder(Economy, Id) == nullptr, "a haggle answer left the order open");
			RULE(Result != EOfferResult::Sold || Economy.Cash + (Order.bOnCredit ? 1 : 0) > Before.Cash || Order.bOnCredit, "a sale put nothing in the jar");
			break;
		}
		}
	}

	// Calls the server should refuse: stale and made-up order numbers, and answers that don't fit the order.
	void FRun::TryNonsense()
	{
		int Id = 0;
		switch (Dice.Between(0, 7))
		{
		case 0: Id = 0; break;
		case 1: Id = -static_cast<int>(Dice.Between(1, 50)); break;
		case 2: Id = Dice.Chance(50) ? INT_MAX : INT_MIN; break;
		case 3: Id = Economy.NextOrderId + static_cast<int>(Dice.Between(0, 3)); break; // not given out yet
		default: Id = static_cast<int>(Dice.Between(1, std::max(1, Economy.NextOrderId - 1))); break; // open, or long over
		}
		const FOrder* Order = FindOrder(Economy, Id);
		const bool bGone = Order == nullptr || Economy.bEvicted;
		const EOrderStatus Status = bGone ? EOrderStatus::Planned : Order->Status;
		const bool bAtDoor = !bGone && Status == EOrderStatus::AtDoor;
		const bool bHaggling = !bGone && (Status == EOrderStatus::Haggling || Status == EOrderStatus::PushedByText);
		FBag Bag;
		Bag.Grams = bGone ? 3.5f : OrderedGrams(Order->Package);
		switch (Dice.Between(0, 5))
		{
		case 0:
			if (bGone || Status != EOrderStatus::Texted)
			{
				bool bDone = true;
				Do(ECall::AnswerOrder, Id, "answering an order that isn't waiting", [&] { bDone = AnswerOrder(Economy, Setup, Id, Dice.Chance(50), Events); });
				RULE(!bDone, "an order that isn't waiting for an answer was answered");
				ExpectUntouched();
				bDone = true;
				Do(ECall::OfferLess, Id, "offering less on an order that isn't waiting", [&] { bDone = OfferLess(Economy, Setup, Id, 0, 1.f, 5, Events); });
				RULE(!bDone, "less was offered on an order that isn't waiting for an answer");
				ExpectUntouched();
			}
			break;
		case 1:
			if (!bAtDoor)
			{
				bool bDone = true;
				Do(ECall::AnswerDoor, Id, "opening the door to nobody", [&] { bDone = AnswerDoor(Economy, Setup, Id, Events); });
				RULE(!bDone, "the door opened to nobody");
				ExpectUntouched();
			}
			break;
		case 2:
			if (!bAtDoor)
			{
				EOfferResult Result = EOfferResult::Sold;
				CallBag = Bag;
				Do(ECall::Offer, Id, "offering a bag to nobody", [&] { Result = OfferBag(Economy, Setup, Id, Bag, Events); });
				RULE(Result == EOfferResult::NotAtDoor, "a bag was offered to somebody who isn't at the door");
				ExpectUntouched();
			}
			break;
		case 3:
			if (!bHaggling)
			{
				EOfferResult Result = EOfferResult::Sold;
				Do(ECall::Haggle, Id, "answering a haggle nobody started",
					[&] { Result = AnswerHaggle(Economy, Setup, Id, Dice.Chance(50) ? EHaggleAnswer::Hold : EHaggleAnswer::MeetInMiddle, Events); });
				RULE(Result == EOfferResult::NotAtDoor, "a haggle nobody started was answered");
				ExpectUntouched();
			}
			break;
		case 4:
			if (!bAtDoor && !bHaggling)
			{
				bool bDone = true;
				Do(ECall::SendAway, Id, "sending nobody away", [&] { bDone = SendAway(Economy, Setup, Id, Events); });
				RULE(!bDone, "somebody who isn't at the door was sent away");
				ExpectUntouched();
			}
			break;
		default:
			if (!bAtDoor && !bHaggling)
			{
				ESampleResult Result = ESampleResult::Taken;
				Do(ECall::Sample, Id, "a sample for nobody", [&] { Result = GiveSample(Economy, Setup, Id, Bag, Events); });
				RULE(Result == (bMemory ? ESampleResult::NotAtDoor : ESampleResult::Off), "a sample was taken by somebody who isn't at the door");
				ExpectUntouched();
			}
			break;
		}
	}

	void FRun::Act()
	{
		// Change the price, any time, to anything: it always lands inside the rules' limits.
		if (Dice.Chance(Options.Habit == EHabit::Careful ? 4 : 15))
		{
			const FCents Asked = PickPrice();
			FCents Set = 0;
			Do(ECall::Price, 0, "changing the price", [&] { Set = SetPricePerGram(Economy, Setup, Asked); });
			const FCents Low = std::max<FCents>(1, Setup.Rules.PlayerMinPricePerGram);
			const FCents High = std::max(Low, Setup.Rules.PlayerMaxPricePerGram);
			RULE(Set == std::clamp(Asked, Low, High) && Economy.PricePerGram == Set, "the price set isn't the price asked for, kept inside the limits");
			FEconomy Priced = Before;
			Priced.PricePerGram = Set;
			RULE(Events.empty() && SameEconomy(Priced, Economy, 0.0), "changing the price changed something else");
		}
		// Go through the open orders as they stood: a careful player each one in turn, anybody
		// else in any order, some of them twice and some not at all.
		const std::vector<FOrder> Open = Economy.Orders;
		for (size_t Turn = 0; Turn < Open.size() + 1; ++Turn)
		{
			if (Dice.Chance(35))
			{
				TryNonsense();
			}
			if (Turn >= Open.size())
			{
				continue;
			}
			const size_t Pick = Options.Habit == EHabit::Careful ? Turn : static_cast<size_t>(Dice.Between(0, static_cast<std::int64_t>(Open.size()) - 1));
			const FOrder* Now = FindOrder(Economy, Open[Pick].Id);
			if (Now != nullptr)
			{
				const FOrder Copy = *Now;
				ActOnOrder(Copy);
			}
		}
		// Version 3: what other systems tell the regulars.
		if (bMemory && !Economy.bEvicted && Dice.Chance(3))
		{
			const int Who = static_cast<int>(Dice.Between(-1, static_cast<std::int64_t>(Setup.Customers.size())));
			switch (Dice.Between(0, 2))
			{
			case 0:
			{
				const ETrustEvent What = static_cast<ETrustEvent>(Dice.Between(0, TrustEventCount - 1));
				const float Detail = Dice.Unit() * 10.f;
				Do(ECall::Hook, 0, "telling a regular something", [&] { RecordTrustEvent(Economy, Setup, Who, What, Detail, Events); });
				break;
			}
			case 1:
				Do(ECall::Hook, 0, "introducing a friend", [&] { IntroduceFriend(Economy, Setup, Who, Events); });
				break;
			default:
				Do(ECall::Hook, 0, "a regular buys elsewhere", [&] { SetElsewhere(Economy, Setup, Who, Dice.Chance(50)); });
				break;
			}
		}
	}

	void FRun::Play()
	{
		const FRules& Rules = Setup.Rules;
		const FMinute Start = Options.StartMinute >= 0 ? Options.StartMinute : StartOfDay(1) + Rules.WakeUpHour * MinutesPerHour;

		// The referee's books open as the rules say.
		Cash = std::max<FCents>(0, Rules.StartingCash);
		Today.Day = DayOf(Start);
		for (const FCustomer& Customer : Setup.Customers)
		{
			Budget.push_back(Customer.WeeklyBudget);
			bMoneyGrew.push_back(false);
			bPaid.push_back(false);
		}
		Owed.assign(Setup.Customers.size(), 0);
		Visits.assign(Setup.Customers.size(), 0);
		Bought.assign(Setup.Customers.size(), 0);
		Thanked.assign(Setup.Customers.size(), 0);
		HasTexted.assign(Setup.Customers.size(), false);
		for (const FBill& Bill : Setup.Bills)
		{
			int DueDay = Bill.FirstDueDay;
			while (DayOf(Start) > 1 && DueDay <= DayOf(Start)) // a run that starts late owes nothing on its first night
			{
				DueDay += std::max(1, Bill.IntervalDays);
			}
			Bills.push_back({ DueDay, 0 });
		}
		BillHandledTonight.assign(Setup.Bills.size(), false);
		BillReminded.assign(Setup.Bills.size(), false);
		BillDueSetAt.assign(Setup.Bills.size(), -1);
		LastEventMinute = Start;
		StartedAt = Start;

		Before.Minute = Start;
		Do(ECall::New, 0, "starting the run", [&] { Economy = NewEconomy(Setup, Start, Seed, Events); Before = Economy; Before.NextOrderId = 1; });
		RULE(Economy.Minute == Start && Economy.Cash == Cash && Economy.PricePerGram == Rules.StartingPricePerGram, "the run doesn't start as the rules say");

		const FMinute End = StartOfDay(Options.Weeks * DaysPerWeek + 1) + Dice.Between(0, MinutesPerDay);
		while (Economy.Minute < End)
		{
			// How long until the player looks up: a moment, a while, a night, or days away.
			FMinute Step = 0;
			const int Kind = static_cast<int>(Dice.Between(0, 99));
			const bool bBusy = !Economy.Orders.empty() && HourOf(Economy.Minute) >= Rules.OrderTextFirstHour;
			if (Options.Habit == EHabit::Careful)
			{
				// Never far from the phone and the door by day; one night's sleep in one jump.
				const bool bNight = HourOf(Economy.Minute) >= Rules.NightStartHour && Kind < 90;
				Step = bNight ? StartOfDay(DayOf(Economy.Minute) + 1) + Rules.WakeUpHour * MinutesPerHour + Dice.Between(0, 90) - Economy.Minute
					: bBusy ? Dice.Between(1, 25) : Dice.Between(1, 90);
			}
			else if (Kind < (bBusy ? 55 : 25))
			{
				Step = Dice.Between(1, 30);
			}
			else if (Kind < 85)
			{
				Step = Dice.Between(30, 180);
			}
			else if (Kind < 95)
			{
				Step = Dice.Between(3, 12) * MinutesPerHour;
				Step += Dice.Between(0, 59);
			}
			else if (Kind < 99)
			{
				Step = Dice.Between(1, 2) * MinutesPerDay;
				Step += Dice.Between(0, 59);
			}
			else
			{
				Step = Dice.Between(3, 6) * MinutesPerDay;
				Step += Dice.Between(0, MinutesPerDay);
			}
			Advance(Economy.Minute + Step);
			if (Dice.Chance(5))
			{
				// A clock asked to go back, or to stand still, doesn't move. Standing still may still
				// let somebody who was due get sick (version 3), so only the clock itself is checked.
				const FMinute Now = Economy.Minute;
				Do(ECall::Advance, 0, "a clock asked to go back", [&] { AdvanceTo(Economy, Setup, Now - Dice.Between(0, 5000), Events); });
				RULE(Economy.Minute == Now && (bMemory || Events.empty()), "a clock asked to go back did something");
			}
			Act();
		}
#undef RULE
	}

	// ---- Made-up tables ----

	// Tables nobody balanced, but which pass the setup check: odd hours, bills every night,
	// regulars with no money, bags of every size.
	FSetup MadeUpSetup(std::uint64_t Seed, HallwaySim::FSetup& OutHall)
	{
		FDice Dice{ Seed * 77 + 5 };
		FSetup Setup;
		FRules& Rules = Setup.Rules;
		Rules.StartDayOfWeek = static_cast<EWeekday>(Dice.Between(0, 6));
		Rules.WakeUpHour = static_cast<int>(Dice.Between(0, 12));
		Rules.OrderTextFirstHour = static_cast<int>(Dice.Between(0, 15));
		Rules.VisitFirstHour = Rules.OrderTextFirstHour + static_cast<int>(Dice.Between(1, 6));
		Rules.NightStartHour = static_cast<int>(Dice.Between(Rules.VisitFirstHour + 1, 23));
		Rules.FirstTextBeforeHour = Dice.Chance(50) ? 0 : static_cast<int>(Dice.Between(Rules.OrderTextFirstHour + 1, Rules.VisitFirstHour));
		Rules.DoorWaitMinutes = static_cast<int>(Dice.Chance(80) ? Dice.Between(1, 180) : Dice.Between(180, 4000));
		Rules.StartingCash = Dice.Between(0, 400) * CentsPerDollar;
		Rules.StartingCash += Dice.Chance(20) ? Dice.Between(0, 99) : 0; // sometimes odd cents
		Rules.PlayerMinPricePerGram = Dice.Between(1, 900);
		Rules.PlayerMaxPricePerGram = Rules.PlayerMinPricePerGram + Dice.Between(0, 4000);
		Rules.StartingPricePerGram = Dice.Between(Rules.PlayerMinPricePerGram, Rules.PlayerMaxPricePerGram);
		Rules.EvictionDaysLate = static_cast<int>(Dice.Between(0, 3));

		static const float Sizes[] = { 0.5f, 1.f, 2.f, 3.5f, 7.f, 14.f, 28.f };
		const int SizeCount = static_cast<int>(Dice.Between(1, 4));
		for (int Index = 0; Index < SizeCount; ++Index)
		{
			FPackageSize Size;
			Size.Name = "Size" + std::to_string(Index);
			Size.Grams = Sizes[Dice.Between(0, 6)];
			Size.StreetPrice = Dice.Between(5, 250) * CentsPerDollar;
			Setup.PackageSizes.push_back(Size);
		}
		const int CustomerCount = static_cast<int>(Dice.Between(1, 6));
		for (int Index = 0; Index < CustomerCount; ++Index)
		{
			FCustomer Customer;
			Customer.Name = "Regular" + std::to_string(Index);
			Customer.UsualOrder = static_cast<int>(Dice.Between(0, SizeCount - 1));
			Customer.OrdersPerWeek = Dice.Chance(10) ? 0.f : Dice.Chance(10) ? 1e-20f * Dice.Unit() : 0.25f * static_cast<float>(Dice.Between(1, 60));
			Customer.FirstDay = static_cast<int>(Dice.Between(1, 9));
			Customer.PaysPerGram = Dice.Between(1, 2500);
			Customer.HaggleLimitPerGram = Customer.PaysPerGram + (Dice.Chance(20) ? 0 : Dice.Between(0, 800));
			Customer.LightBagToleranceGrams = Dice.Chance(20) ? 0.f : Dice.Unit();
			Customer.WeeklyBudget = Dice.Chance(10) ? 0 : Dice.Between(0, 600) * CentsPerDollar;
			Customer.WeeklyBudget += Customer.WeeklyBudget > 0 && Dice.Chance(20) ? Dice.Between(0, 99) : 0;
			Customer.PayDay = static_cast<EWeekday>(Dice.Between(0, 6));
			Customer.WalkAwayChanceAtLimit = Dice.Chance(20) ? static_cast<float>(Dice.Between(0, 1)) : Dice.Unit();
			Setup.Customers.push_back(Customer);

			HallwaySim::FPerson Person;
			Person.Name = Customer.Name;
			Person.WalkCmPerSec = 50.f + 150.f * Dice.Unit();
			Person.KnockAgainMinutes = static_cast<int>(Dice.Chance(25) ? 0 : Dice.Between(1, 45));
			OutHall.People.push_back(Person);
		}
		const int BillCount = static_cast<int>(Dice.Between(0, 3));
		for (int Index = 0; Index < BillCount; ++Index)
		{
			FBill Bill;
			Bill.Name = "Bill" + std::to_string(Index);
			Bill.Amount = Dice.Chance(10) ? 0 : Dice.Between(1, 250) * CentsPerDollar;
			Bill.IntervalDays = static_cast<int>(Dice.Chance(30) ? 7 : Dice.Between(1, 10));
			Bill.FirstDueDay = static_cast<int>(Dice.Between(1, 10));
			Setup.Bills.push_back(Bill);
		}
		if (Dice.Chance(50))
		{
			for (float& Multiplier : Setup.GradeMultiplier)
			{
				Multiplier = Dice.Chance(10) ? 0.f : 0.25f * static_cast<float>(Dice.Between(1, 10));
			}
		}
		OutHall.StartDayOfWeek = static_cast<int>(Rules.StartDayOfWeek);
		OutHall.RealMinutesPerGameDay = 10.f + 30.f * Dice.Unit();
		return Setup;
	}

	// ---- The runs ----

	FOptions OptionsFor(std::uint64_t Seed)
	{
		FOptions Options;
		Options.Weeks = 2 + static_cast<int>(Seed % 4); // 2 to 5 weeks
		Options.Habit = Seed % 3 == 0 ? EHabit::Anything : EHabit::Careful; // careful players last past the first rent
		Options.SplitCheckPercent = FUZZ_SELL_SEEDS > 0 ? 100 : 50;
		return Options;
	}

	// The seeds a test plays: the ones it names, or, in a build for exploring, a great many.
	std::vector<std::uint64_t> Seeds(std::vector<std::uint64_t> Named)
	{
		for (std::uint64_t Seed = 1; Seed <= static_cast<std::uint64_t>(FUZZ_SELL_SEEDS); ++Seed)
		{
			Named.push_back(1000 + Seed);
		}
		return Named;
	}

	FTally PlayOne(const FSetup& Setup, const HallwaySim::FSetup& Hall, std::uint64_t Seed, const FOptions& Options, bool bTwice)
	{
		FRun Run(Setup, Hall, Seed, Options);
		Run.Play();
		if (bTwice && Run.Tally.Broken == 0)
		{
			FRun Again(Setup, Hall, Seed, Options);
			Again.Play();
			EXPECT_TRUE(SameEvents(Run.All, Again.All) && SameEconomy(Run.Economy, Again.Economy, 0.0),
				"seed " + std::to_string(Seed) + ": the same seed and the same choices played a different game");
		}
		return Run.Tally;
	}

	void Report(const char* What, const FTally& Total)
	{
		if (FUZZ_SELL_SEEDS > 0)
		{
			std::printf("    %s: %ld calls (%ld refused), %d days, %d texts, %d knocks, %d sales, %d haggles, %d walked, %d left, %d declined, %d expired, "
				"%d too light, %d bills paid, %d missed, %d evictions, %d tips, %d repaid, %d on credit, %d sick, %d referred, %d memories, %d rules broken, %d over budget, %d left at or after night start\n",
				What, Total.Calls, Total.Refused, Total.Days, Total.Texts, Total.Knocks, Total.Sales, Total.Haggles, Total.Walked, Total.Left,
				Total.Declined, Total.Expired, Total.TooLight, Total.BillsPaid, Total.BillsMissed, Total.Evictions, Total.Tips, Total.Repaid,
				Total.CreditSales, Total.Sick, Total.Referred, Total.Remembered, Total.Broken, Total.OverBudget, Total.LeftAfterNight);
		}
	}
}

SIM_TEST("random play, version one: whatever a player does for weeks, money adds up, orders run in order and on time, and a refused call changes nothing")
{
	EXPECT_TRUE(ValidateSetup(VersionOne()).empty() && !VersionOne().Trust.bEnabled, "version one's tables load, with memory off");
	const FSetup Saved = WithSavings(VersionOne());
	FTally Total;
	for (const std::uint64_t Seed : Seeds({ 1, 2, 3, 4, 5, 6 }))
	{
		Total.Add(PlayOne(Seed % 2 == 0 ? VersionOne() : Saved, Hallway("VersionOne"), Seed, OptionsFor(Seed), Seed % 2 == 0 || FUZZ_SELL_SEEDS > 0));
	}
	Report("version one", Total);
	// The few seeds kept here must still walk every path, or they prove nothing.
	EXPECT_TRUE(Total.Sales > 0 && Total.Haggles > 0 && Total.Walked > 0 && Total.Left > 0 && Total.Declined > 0 && Total.Expired > 0
		&& Total.TooLight > 0 && Total.BillsPaid > 0 && Total.BillsMissed > 0 && Total.Evictions > 0 && Total.Refused > 0,
		"the seeds played sales, haggles, walk-outs, unanswered knocks, declined and expired orders, refused bags, paid and missed rent, and an eviction");
}

SIM_TEST("random play, regulars who remember (version 3): tips, credit and bad batches never break the same rules")
{
	EXPECT_TRUE(ValidateSetup(WithMemory()).empty() && WithMemory().Trust.bEnabled, "version one's rules load with version 3's rows, memory on");
	const FSetup Saved = WithSavings(WithMemory());
	FTally Total;
	for (const std::uint64_t Seed : Seeds({ 2, 11, 24, 47 }))
	{
		Total.Add(PlayOne(Seed % 2 == 0 ? WithMemory() : Saved, Hallway("FullDemo"), Seed, OptionsFor(Seed), Seed % 2 == 0 || FUZZ_SELL_SEEDS > 0));
	}
	Report("with memory", Total);
	EXPECT_TRUE(Total.Sales > 0 && Total.Remembered > 0 && Total.Tips > 0 && Total.CreditSales > 0 && Total.Repaid > 0 && Total.Sick > 0 && Total.Referred > 0,
		"the seeds played remembered sales, a tip, a bag on credit, credit paid back, a bad batch and a friend sent");
}

SIM_TEST("random play, customers who push for a discount: every kind of push, every answer and silence, and the same rules hold")
{
	EXPECT_TRUE(ValidateSetup(WhoPush(VersionOne())).empty() && ValidateSetup(WhoPush(WithMemory())).empty(), "the tables load with bDiscountTries on");
	FTally Total;
	for (const std::uint64_t Seed : Seeds({ 5, 10, 11, 13, 14, 23, 27 })) // 10 meets silence, 23 a no to paying for extra
	{
		const FSetup& Tables = Seed % 4 < 2 ? VersionOne() : WithMemory();
		FSetup Setup = WhoPush(Seed % 2 == 0 ? Tables : WithSavings(Tables));
		// The runs with memory have the grower's cut's prices too, where a bud under its price brings their final offer.
		Setup.Rules.bPriceFollowsScore = Seed % 4 >= 2;
		if (Setup.Rules.bPriceFollowsScore)
		{
			Setup.GradeMultiplier[static_cast<int>(PlantSim::EGrade::Mids)] = 0.7f;
		}
		Total.Add(PlayOne(Setup, Hallway(Seed % 4 < 2 ? "VersionOne" : "FullDemo"), Seed, OptionsFor(Seed), Seed % 2 == 0 || FUZZ_SELL_SEEDS > 0));
	}
	Report("who push", Total);
	const auto Pushed = [&Total](HaggleSim::EOpenOffer Kind) { return Total.Pushes[static_cast<size_t>(Kind)]; };
	if (FUZZ_SELL_SEEDS > 0)
	{
		std::printf("    pushes: %d over their usual, %d final offers, %d with a reason, %d thin bags, %d nobody answered\n", Pushed(HaggleSim::EOpenOffer::OverUsual),
			Pushed(HaggleSim::EOpenOffer::Final), Pushed(HaggleSim::EOpenOffer::Discount), Pushed(HaggleSim::EOpenOffer::ThinBag), Total.Silent);
	}
	EXPECT_TRUE(Total.Sales > 0 && Total.Walked > 0 && Total.Left > 0 && Pushed(HaggleSim::EOpenOffer::OverUsual) > 0 && Pushed(HaggleSim::EOpenOffer::Final) > 0
		&& Pushed(HaggleSim::EOpenOffer::Discount) > 0 && Pushed(HaggleSim::EOpenOffer::ThinBag) > 0 && Total.Silent > 0,
		"the seeds played every kind of push, and one that nobody answered");
	EXPECT_TRUE(Total.TextPushes > 0 && Total.TextSettled > 0 && Total.TurnedDown > 0, "and pushes by text, their answers, and a no to paying for extra");
}

SIM_TEST("random play, offering less by text: every answer comes in time, a yes is the smaller bag at the price you said, and the same rules hold")
{
	FTally Total;
	for (const std::uint64_t Seed : Seeds({ 1, 2, 3, 4, 7, 8 }))
	{
		const FSetup& Tables = Seed % 4 < 2 ? VersionOne() : WithMemory();
		FSetup Setup = WhoCanOfferLess(Seed % 2 == 0 ? Tables : WithSavings(Tables));
		Setup = Seed % 3 == 0 ? WhoPush(Setup) : Setup;
		Total.Add(PlayOne(Setup, Hallway(Seed % 4 < 2 ? "VersionOne" : "FullDemo"), Seed, OptionsFor(Seed), Seed % 2 == 0 || FUZZ_SELL_SEEDS > 0));
	}
	Report("offering less", Total);
	EXPECT_TRUE(Total.OfferedLess > 0 && Total.TookLess > 0 && Total.WouldWait > 0 && Total.SoldLess > 0 && Total.Sales > Total.SoldLess,
		"the seeds played an offer, both answers, and a smaller bag sold");
}

SIM_TEST("random play, regulars who order bigger bags: nobody asks for a size they haven't come to or can't pay for, and the same rules hold")
{
	FTally Total;
	for (const std::uint64_t Seed : Seeds({ 1, 2, 3, 5, 6, 7 }))
	{
		const FSetup& Tables = Seed % 4 < 2 ? VersionOne() : WithMemory();
		FSetup Setup = WithSavings(WhoBuyBigger(Tables));
		Setup = Seed % 3 == 0 ? WhoPush(Setup) : Setup;
		Setup = Seed % 2 == 0 ? WhoCanOfferLess(Setup) : Setup;
		Total.Add(PlayOne(Setup, Hallway(Seed % 4 < 2 ? "VersionOne" : "FullDemo"), Seed, OptionsFor(Seed), true));
	}
	Report("bigger bags", Total);
	EXPECT_TRUE(Total.Bigger > 5 && Total.Sales > Total.Bigger, "the seeds played orders for bigger bags: " + std::to_string(Total.Bigger));
}

SIM_TEST("random play, made-up tables: any tables that pass the setup check keep the same rules")
{
	FTally Total;
	for (const std::uint64_t Seed : Seeds({ 1, 2, 3, 4, 5, 6 }))
	{
		HallwaySim::FSetup Hall;
		const FSetup Setup = MadeUpSetup(Seed, Hall);
		const std::vector<std::string> Problems = ValidateSetup(Setup);
		EXPECT_TRUE(Problems.empty(), "seed " + std::to_string(Seed) + ": the made-up tables pass the setup check" + (Problems.empty() ? "" : ": " + Problems[0]));
		if (!Problems.empty())
		{
			continue;
		}
		FOptions Options = OptionsFor(Seed);
		Options.Weeks = 2;
		Options.StartMinute = Seed % 2 == 0 ? -1 : static_cast<FMinute>(Seed * 7919 % (Seed % 5 == 0 ? 4 * MinutesPerDay : MinutesPerDay)); // any time on day 1, or a few days in
		Options.bCharm = Seed % 3 == 0;
		Total.Add(PlayOne(Setup, Hall, Seed, Options, FUZZ_SELL_SEEDS > 0));
	}
	Report("made-up tables", Total);
	EXPECT_TRUE(Total.Sales > 0 && Total.Haggles > 0 && Total.Walked > 0 && Total.BillsPaid > 0 && Total.BillsMissed > 0 && Total.Evictions > 0,
		"the seeds played sales, haggles, walk-outs, paid and missed bills and an eviction");
}

SIM_TEST("random numbers into the price and clock helpers: whole dollars, whole cents, and never a broken number")
{
	FDice Dice{ 2718 };
	const double Odd[] = { 0.0, -0.0, 0.005, -0.005, 0.285, 1e12, -1e12, 1.0000001e12, -1.0000001e12, 1e300, -1e300, 5e-324,
		std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity() };
	const int Rounds = FUZZ_SELL_SEEDS > 0 ? 400 * FUZZ_SELL_SEEDS : 3000;
	int Broken = 0;
	const auto Rule = [&Broken](bool bHolds, const std::string& What)
	{
		if (!bHolds && Broken++ < 3)
		{
			EXPECT_TRUE(false, What);
		}
	};
	for (int Round = 0; Round < Rounds; ++Round)
	{
		// Dollars to cents: refused exactly when it isn't a real amount, and otherwise the nearest cent.
		const double Size = std::pow(10.0, static_cast<double>(Dice.Between(-3, 14)));
		const double Dollars = Round < 15 ? Odd[Round] : (static_cast<double>(Dice.Unit()) - 0.5) * Size;
		FCents Cents = 777;
		const bool bReal = std::isfinite(Dollars) && std::fabs(Dollars) <= MaxDollars;
		Rule(DollarsToCents(Dollars, Cents) == bReal, "DollarsToCents takes real amounts up to MaxDollars and nothing else: " + SimTest::Num(Dollars));
		Rule(bReal ? std::fabs(static_cast<double>(Cents) - Dollars * 100.0) <= 0.5 + std::fabs(Dollars) * 1e-10 : Cents == 777,
			"DollarsToCents gives the nearest cent, and leaves the answer alone when it refuses: " + SimTest::Num(Dollars));

		// A bag's price: whole dollars, the nearest to price times grams, nothing for a weight or price that isn't real.
		FCents PerGram = Dice.Between(-5000, 500000);
		if (Dice.Chance(5))
		{
			PerGram = Dice.Chance(50) ? std::numeric_limits<FCents>::max() : std::numeric_limits<FCents>::min();
		}
		float Grams = 30.f * Dice.Unit();
		switch (Dice.Between(0, 19))
		{
		case 0: Grams = std::numeric_limits<float>::quiet_NaN(); break;
		case 1: Grams = Dice.Chance(50) ? std::numeric_limits<float>::infinity() : -std::numeric_limits<float>::infinity(); break;
		case 2: Grams = -Grams; break;
		case 3: Grams = std::numeric_limits<float>::max(); break;
		case 4: Grams = MaxBagGrams * Dice.Unit(); break;
		default: break;
		}
		const FCents Price = BagPrice(PerGram, Grams);
		Rule(Price % CentsPerDollar == 0, "a bag's price is whole dollars");
		if (!std::isfinite(Grams) || Grams <= 0.f)
		{
			Rule(Price == 0, "a bag that weighs nothing, or whose weight isn't a real number, costs nothing");
		}
		else
		{
			const double Exact = static_cast<double>(PerGram) * static_cast<double>(Grams);
			Rule(std::fabs(Exact) > MaxDollars * 99.0 ? Price == 0 || std::fabs(static_cast<double>(Price) - Exact) <= 51.0 + std::fabs(Exact) * 1e-9
				: std::fabs(static_cast<double>(Price) - Exact) <= 51.0 + std::fabs(Exact) * 1e-9,
				"a bag's price is price times grams to the nearest dollar, or nothing when that is too big for any jar");
			if (PerGram >= 0 && PerGram <= 500000 && Grams <= MaxBagGrams)
			{
				Rule(Price >= 0 && BagPrice(PerGram, Grams * 1.5f) >= Price && BagPrice(PerGram + 100, Grams) >= Price,
					"a heavier bag or a higher price never costs less");
			}
		}

		// The clock: every minute is inside its day and its hour, and weekdays go round in sevens.
		const FMinute Minute = Dice.Between(-3 * MinutesPerDay, 4000 * MinutesPerDay);
		const int Day = DayOf(Minute);
		Rule(Day >= 1 && HourOf(Minute) >= 0 && HourOf(Minute) <= 23, "a day before day 1, or an hour that isn't on the clock");
		Rule(Minute < 0 ? Day == 1 && HourOf(Minute) == 0
			: StartOfDay(Day) <= Minute && Minute < StartOfDay(Day + 1) && StartOfDay(Day) + HourOf(Minute) * MinutesPerHour <= Minute
				&& Minute < StartOfDay(Day) + (HourOf(Minute) + 1) * MinutesPerHour, "a minute outside its own day or hour");
		Rule(StartOfDay(Day + 1) - StartOfDay(Day) == MinutesPerDay && StartOfDay(static_cast<int>(Dice.Between(-5, 1))) == 0, "a day that isn't 24 hours, or a day before day 1");
		FRules Rules;
		Rules.StartDayOfWeek = static_cast<EWeekday>(Dice.Between(0, 6));
		Rule(WeekdayOf(Rules, 1) == Rules.StartDayOfWeek && WeekdayOf(Rules, Day) == WeekdayOf(Rules, Day + DaysPerWeek)
			&& WeekdayOf(Rules, Day) != WeekdayOf(Rules, Day + 1) && static_cast<int>(WeekdayOf(Rules, Day)) < DaysPerWeek, "weekdays don't go round in sevens from the rules' first day");
	}
}

SIM_TEST("random days in the hallway: routines and visits stay inside their hours, one person is never in two places, and the same day always plans the same way")
{
	using namespace HallwaySim;
	const HallwaySim::FSetup& Hall = Hallway("FullDemo");
	EXPECT_TRUE(HallwaySim::ValidateSetup(Hall).empty() && !Hall.Routines.empty() && !Hall.Visits.empty(), "the full demo's hallway tables load");
	FDice Dice{ 1618 };
	const int Rounds = FUZZ_SELL_SEEDS > 0 ? 100 * FUZZ_SELL_SEEDS : 400;
	int Broken = 0;
	const auto Rule = [&Broken](bool bHolds, const std::string& What)
	{
		if (!bHolds && Broken++ < 3)
		{
			EXPECT_TRUE(false, What);
		}
	};
	const int People = static_cast<int>(Hall.People.size());
	for (int Round = 0; Round < Rounds && !Hall.Routines.empty() && !Hall.Visits.empty(); ++Round)
	{
		const std::uint64_t Seed = Dice.Next();
		const int Day = static_cast<int>(Dice.Between(1, 400));
		const int Heat = static_cast<int>(Dice.Between(0, 6));

		// The day's routines.
		const std::vector<FStay> Stays = PlanDay(Hall, Day, Heat, Seed);
		const std::vector<FStay> Again = PlanDay(Hall, Day, Heat, Seed);
		Rule(Stays.size() == Again.size(), "the same day planned twice has a different number of routines");
		const HallwaySim::FMinute Midnight = HallwaySim::StartOfDay(Day);
		for (size_t Index = 0; Index < Stays.size(); ++Index)
		{
			const FStay& Stay = Stays[Index];
			Rule(Index < Again.size() && Again[Index].Routine == Stay.Routine && Again[Index].From == Stay.From && Again[Index].To == Stay.To,
				"the same day planned twice came out differently");
			Rule(Stay.Routine >= 0 && Stay.Routine < static_cast<int>(Hall.Routines.size()), "a stay with no routine");
			const FRoutine& Row = Hall.Routines[static_cast<size_t>(Stay.Routine)];
			Rule(Index == 0 || Stays[Index - 1].From <= Stay.From, "the day's routines aren't earliest first");
			Rule(Midnight <= Stay.From && Stay.From < Stay.To && Stay.To <= Midnight + HallwaySim::MinutesPerDay, "a routine outside its own day");
			Rule(Stay.To - Stay.From == Row.ToMinute - Row.FromMinute && std::llabs(Stay.From - Midnight - Row.FromMinute) <= Row.VaryMinutes,
				"a routine moved further than VaryMinutes, or changed its length");
			Rule(Heat >= Row.FromHeat, "a routine below the heat it starts at");
			for (size_t Other = 0; Other < Index; ++Other)
			{
				const bool bSamePerson = Hall.Routines[static_cast<size_t>(Stays[Other].Routine)].Person == Row.Person;
				Rule(!bSamePerson || Stays[Other].To <= Stay.From || Stay.To <= Stays[Other].From, "one person in two places at once");
			}
		}
		// Where everybody is at some minute of that day agrees with the day's plan.
		const HallwaySim::FMinute Minute = Midnight + Dice.Between(0, HallwaySim::MinutesPerDay - 1);
		for (int Person = -1; Person <= People; ++Person)
		{
			int Routine = -2;
			const EPlace Place = WhereIs(Hall, Person, Minute, Heat, Seed, &Routine);
			int Expected = -1;
			for (const FStay& Stay : Stays)
			{
				if (Hall.Routines[static_cast<size_t>(Stay.Routine)].Person == Person && Stay.From <= Minute && Minute < Stay.To)
				{
					Expected = Stay.Routine;
				}
			}
			Rule(Routine == Expected, "where somebody is doesn't agree with the day's plan");
			const bool bLivesHere = Person >= 0 && Person < People && Hall.People[static_cast<size_t>(Person)].ComesFrom == EFrom::Unit4A;
			Rule(Place == (Expected >= 0 ? Hall.Routines[static_cast<size_t>(Expected)].Place : bLivesHere ? EPlace::Home : EPlace::Out),
				"between routines a neighbor is home and everybody else is out");
		}

		// A visit: inside its window, never sooner than AfterMinutes after its cause, on the first day with room.
		// Inspection papers are the one exception: after today's window they come that day, on the minute.
		const int Visit = static_cast<int>(Dice.Between(0, static_cast<std::int64_t>(Hall.Visits.size()) - 1));
		const FVisit& Row = Hall.Visits[static_cast<size_t>(Visit)];
		const HallwaySim::FMinute Cause = Dice.Between(0, 400 * HallwaySim::MinutesPerDay);
		const HallwaySim::FMinute Soonest = Cause + Row.AfterMinutes;
		const HallwaySim::FMinute When = PlanVisit(Hall, Visit, Cause, Seed);
		Rule(When == PlanVisit(Hall, Visit, Cause, Seed), "the same visit planned twice came at different times");
		if (Row.Cause == ECause::InspectionNotice && Soonest > HallwaySim::StartOfDay(HallwaySim::DayOf(Cause)) + Row.ToMinute)
		{
			Rule(When == Soonest, "inspection papers ordered after their window didn't come that day");
		}
		else if (When == Never)
		{
			Rule(Row.bTodayOnly && Soonest > HallwaySim::StartOfDay(HallwaySim::DayOf(Cause)) + Row.ToMinute, "a visit that had room today didn't happen");
		}
		else
		{
			const int VisitDay = HallwaySim::DayOf(When);
			const HallwaySim::FMinute InDay = When - HallwaySim::StartOfDay(VisitDay);
			Rule(When >= Soonest && InDay >= Row.FromMinute && InDay <= Row.ToMinute, "a visit outside its window, or too soon after its cause");
			Rule(VisitDay == HallwaySim::DayOf(Cause) || (!Row.bTodayOnly && Soonest > HallwaySim::StartOfDay(VisitDay - 1) + Row.ToMinute),
				"a visit put off to a later day though an earlier one had room");
		}
		Rule(PlanVisit(Hall, -1, Cause, Seed) == Never && PlanVisit(Hall, static_cast<int>(Hall.Visits.size()), Cause, Seed) == Never, "a visit that isn't in the table happened");
		const ECause Why = static_cast<ECause>(Dice.Between(0, CauseCount - 1));
		const EMood Mood = Dice.Chance(50) ? EMood::Friendly : EMood::NotFriendly;
		const std::vector<FPlannedVisit> Planned = PlanVisits(Hall, Why, Cause, Mood, Seed);
		for (size_t Index = 0; Index < Planned.size(); ++Index)
		{
			const FVisit& Other = Hall.Visits[static_cast<size_t>(Planned[Index].Visit)];
			Rule(Other.Cause == Why && (Other.Mood == EMood::Any || Other.Mood == Mood) && (Why != ECause::StoryDay || Other.Day == HallwaySim::DayOf(Cause)),
				"a visit answered a cause, a mood or a day that isn't its own");
			Rule(Planned[Index].Minute == PlanVisit(Hall, Planned[Index].Visit, Cause, Seed) && Planned[Index].Minute != Never
				&& (Index == 0 || Planned[Index - 1].Minute <= Planned[Index].Minute), "the visits a cause sets off aren't each at their own time, earliest first");
		}

		// Whoever wants the door: the first who is there gets it, and nobody who isn't.
		std::vector<FCaller> Callers(static_cast<size_t>(Dice.Between(0, 5)));
		const HallwaySim::FMinute Now = Dice.Between(0, 300);
		for (FCaller& Caller : Callers)
		{
			Caller.Id = static_cast<int>(Dice.Between(1, 6));
			Caller.Person = static_cast<int>(Dice.Between(-1, People));
			Caller.VisitMinute = Dice.Between(0, 300);
			Caller.LeaveMinute = Dice.Chance(20) ? Never : Caller.VisitMinute + Dice.Between(-10, 200);
		}
		const int First = AtTheDoor(Callers, Now);
		const auto IsHere = [Now](const FCaller& Caller) { return Caller.VisitMinute <= Now && (Caller.LeaveMinute == Never || Now < Caller.LeaveMinute); };
		Rule(First >= -1 && First < static_cast<int>(Callers.size()) && (First < 0 || IsHere(Callers[static_cast<size_t>(First)])), "somebody who isn't there is at the door");
		for (size_t Index = 0; Index < Callers.size(); ++Index)
		{
			const FCaller& Other = Callers[Index];
			Rule(!IsHere(Other) || (First >= 0 && (Callers[static_cast<size_t>(First)].VisitMinute < Other.VisitMinute
				|| (Callers[static_cast<size_t>(First)].VisitMinute == Other.VisitMinute && Callers[static_cast<size_t>(First)].Id <= Other.Id))),
				"somebody who came later is at the door first, or nobody is while somebody waits");
			Rule(static_cast<int>(WaitsWhere(Hall, Callers, static_cast<int>(Index), Now)) < WaitCount, "somebody waits nowhere");
		}
		Rule(WaitsWhere(Hall, Callers, -1, Now) == EWait::Stairs && WaitsWhere(Hall, Callers, static_cast<int>(Callers.size()), Now) == EWait::Stairs,
			"a caller who isn't on the list waits somewhere other than out of sight");

		// The walk to the door: longer for a longer way, never backward, and knocks in order whatever the times.
		const int Person = static_cast<int>(Dice.Between(0, People - 1));
		// (Now and then the way isn't a real distance at all: then there is no walk.)
		const double NotAWay[] = { static_cast<double>(std::numeric_limits<float>::max()), std::numeric_limits<double>::infinity(),
			std::numeric_limits<double>::quiet_NaN(), 1e300 };
		const bool bRealWay = !Dice.Chance(10);
		const double Way = bRealWay ? 4000.0 * static_cast<double>(Dice.Unit()) : NotAWay[Dice.Between(0, 3)];
		Rule(bRealWay || WalkMinutes(Hall, Person, Way) == 0, "a way that isn't a real distance took time to walk");
		Rule(WalkMinutes(Hall, Person, Way) >= 0 && WalkMinutes(Hall, Person, Way + 500.0) >= WalkMinutes(Hall, Person, Way)
			&& WalkMinutes(Hall, Person, 0.0) == 0 && WalkMinutes(Hall, Person, -Way) == 0 && WalkMinutes(Hall, -1, Way) == 0 && WalkMinutes(Hall, People, Way) == 0,
			"a walk that takes less than no time, or a longer way that takes less");
		const HallwaySim::FMinute Knock = Dice.Between(0, 5000);
		const HallwaySim::FMinute Leave = Dice.Chance(10) ? Never : Knock + Dice.Between(-30, 400);
		const std::vector<FCue> Cues = PlanKnocks(Hall, Person, Knock, Leave, Way);
		Rule(Cues.size() >= 2 && Cues[0].Cue == ECue::WalksIn && Cues[1].Cue == ECue::Knocks && Cues[1].Minute == Knock, "a caller who doesn't walk in and knock at their time");
		// (Never: a planned visit still on its way. Its wait hasn't started, so there is nothing after the first knock yet.)
		Rule(Leave == Never ? Cues.size() == 2 : Cues.size() >= 3 && Cues.back().Cue == ECue::GivesUp && Cues.back().Minute == std::max(Knock, Leave),
			"a caller who doesn't give up at their time, or who gives up before their wait has started");
		for (size_t Index = 1; Index < Cues.size(); ++Index)
		{
			Rule(Cues[Index - 1].Minute <= Cues[Index].Minute && (Index < 2 || Index + 1 == Cues.size() || Cues[Index].Cue == ECue::KnocksAgain),
				"a caller's walk, knocks and giving up aren't in order");
		}
		Rule(PlanKnocks(Hall, -1, Knock, Leave, Way).empty() && PlanKnocks(Hall, People, Knock, Leave, Way).empty(), "somebody who isn't in the table knocked");
	}
}

// ---- One test for each bug the random play found ----

// Found by the made-up tables: a regular whose OrdersPerWeek is tiny but not 0. The minutes until
// they want another bag were too many for a whole number, and turning them into one anyway came
// out as "long ago", so they texted again the very next day, and every day their money allowed.
SIM_TEST("a regular who almost never orders texts once, on their first day, and not again the next day")
{
	FSetup Setup = VersionOne();
	Setup.Customers.resize(1); // Lenny
	Setup.Customers[0].OrdersPerWeek = 1e-20f;
	Setup.Rules.StartingCash = 2000 * CentsPerDollar; // the rent is paid, so the run goes on
	EXPECT_TRUE(ValidateSetup(Setup).empty(), "an OrdersPerWeek close to nothing passes the setup check");

	FEvents Events;
	FEconomy Economy = NewEconomy(Setup, StartOfDay(1) + Setup.Rules.WakeUpHour * MinutesPerHour, 7, Events);
	SetPricePerGram(Economy, Setup, Setup.Customers[0].PaysPerGram);
	int Texts = 0;
	int Sales = 0;
	for (FMinute Minute = Economy.Minute; Minute < StartOfDay(15); Minute += 30)
	{
		Events.clear();
		AdvanceTo(Economy, Setup, Minute, Events);
		for (const FOrder& Order : std::vector<FOrder>(Economy.Orders))
		{
			if (Order.Status == EOrderStatus::Texted)
			{
				++Texts;
				AnswerOrder(Economy, Setup, Order.Id, true, Events);
			}
			else if (Order.Status == EOrderStatus::AtDoor)
			{
				FBag Bag;
				Bag.Grams = Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams;
				Sales += OfferBag(Economy, Setup, Order.Id, Bag, Events) == EOfferResult::Sold ? 1 : 0;
			}
		}
	}
	EXPECT_TRUE(Texts == 1 && Sales == 1, "one text and one sale in two weeks, not " + std::to_string(Texts) + " and " + std::to_string(Sales));
}

// Found by the hallway's random days, once they tried odd distances: a way to the door that isn't a real distance (Unreal gives
// the biggest number there is when there is no path). The walk was more minutes than a whole
// number holds, and turning it into one anyway put the walk-in at a time that means nothing.
SIM_TEST("a way to the door that isn't a real distance is no walk at all, and the knocks stay in order")
{
	using namespace HallwaySim;
	const HallwaySim::FSetup& Hall = Hallway("VersionOne");
	EXPECT_TRUE(!Hall.People.empty(), "version one's regulars are in the hallway table");
	const double NotAWay[] = { static_cast<double>(std::numeric_limits<float>::max()), std::numeric_limits<double>::max(),
		std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), 1e300 };
	for (const double Way : NotAWay)
	{
		for (int Person = 0; Person < static_cast<int>(Hall.People.size()); ++Person)
		{
			EXPECT_TRUE(WalkMinutes(Hall, Person, Way) == 0, "no walk for a way of " + SimTest::Num(Way));
			const std::vector<FCue> Cues = PlanKnocks(Hall, Person, 1000, 1120, Way);
			EXPECT_TRUE(Cues.size() >= 3 && Cues[0].Cue == ECue::WalksIn && Cues[0].Minute == 1000 && Cues[1].Minute == 1000,
				"they are at the door when they knock, for a way of " + SimTest::Num(Way));
		}
	}
	// A long way that is a real distance is still walked.
	EXPECT_TRUE(!Hall.People.empty() && WalkMinutes(Hall, 0, 100000.0) > 0, "a kilometre of hallway takes a while");
}
