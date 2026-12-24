// Running a front business, in plain C++: who comes in, what breaks, how the place is kept, the
// Sunday page, the soap nobody used, what the seller is still owed, and the investigator who
// brings his own laundry.
//
// The first front is the laundromat, in stage 3 of the roadmap. Before then it stays switched
// off: DT_GameRules names no DT_FrontVisitRules row, so FData::bEnabled is false. Then every call
// below returns EResult::Off (or nothing) and changes nothing, except AdvanceTo, which only runs
// the books.
//
// The design is docs/design/fronts.md. In short:
// - Customers come by the hour. Each one holds a few machines for a while. Somebody who finds
//   nothing free leaves, and tells people.
// - Machines break. The attendant has a new fault fixed in a few days. The old ones wait for you.
// - The shop's name follows how it's kept: a mop and the lint help, and wear off in days.
// - On the day the books close you write the page: what really came in, and what didn't. No box
//   of soap, no lie. The boxes nobody opened pile up in the back until people take them for free.
// - The attendant's words tell you how close to the line you were. The line itself is for
//   whoever has learned to see it (PageOf).
// - What doesn't add up doesn't go to the police when the books close. It waits for the
//   investigator's visit, and goes on at the size your answers leave it.
//
// The money itself stays in the money-washing model (Laundering/LaunderingModel.h): this one
// tells it what was sold, how many machines ran and what your upgrades change, and reads what it
// says when the books close. So call this AdvanceTo in place of LaunderingSim::AdvanceTo, never
// both. A front bought with LaunderingSim::BuyFront has no shop here, and keeps working as before.
//
// Cash is physical, as it is there: take it out of the jar, then call WritePage with it.
//
// Every balance number arrives through FData, from the tables in Data/Fronts. Time is in-game
// minutes since midnight at the start of day 1, the clock the other models and the save use.
// There are two saved rows of dice, so neither can move the other. FFronts::RandomState is the
// world's: news, new faults, customers and the investigator's questions. It moves on by the clock
// alone, once an hour. FFronts::PlayerRandomState is yours: what was already broken when you buy
// (Buy) and what turns up (ClearLint, Fold, FixMachine).
// One FFronts goes with each player's FMoney, whose fronts these are. Server only, and anybody in
// the run can drop by and mop.
//
// Like the other models, this file and FrontModel.cpp include no Unreal headers, so the tests
// (Plugins/FeloniousSim/Tests) run years of business in a moment.

#pragma once

#include "Laundering/LaunderingModel.h"

#include <cstdint>
#include <vector>

namespace FrontSim
{
	using FCents = LaunderingSim::FCents;
	using FMinute = LaunderingSim::FMinute;

	inline constexpr int MinutesPerHour = 60;
	inline constexpr int HoursPerDay = 24;
	inline constexpr int DaysPerWeek = LaunderingSim::DaysPerWeek;
	inline constexpr int MaxFinds = 64;    // one bit each in FShop
	inline constexpr int MaxUpgrades = 32; // the same

	// The most boxes, weeks or bad pages a shop can count, far past anything a run can reach. It
	// isn't a balance number: the save refuses more as damaged, so the model never makes more.
	inline constexpr int MostCounted = 1'000'000;

	// The chores with numbers of their own, by row name in DT_FrontChores. The other rows are
	// calls below with their own rules, such as FixMachine and WritePage.
	enum class EChore : std::uint8_t
	{
		Mop,
		Lint,
		Fold, // a sheet, with one of the regulars
		Count
	};
	inline constexpr int ChoreCount = static_cast<int>(EChore::Count);
	inline constexpr const char* ChoreNames[ChoreCount] = { "Mop", "Lint", "Fold" };

	// Where something turns up: FoundIn in DT_FrontFinds, and FindsIn in DT_FrontChores.
	enum class EPlace : std::uint8_t
	{
		None,
		Drain,
		Dryer,
		CoinSlot,
		Pocket,
		Count
	};
	inline constexpr int PlaceCount = static_cast<int>(EPlace::Count);
	inline constexpr const char* PlaceNames[PlaceCount] = { "None", "Drain", "Dryer", "CoinSlot", "Pocket" };

	// What the investigator can count, and asks about: AsksAbout in DT_FrontQuestions.
	enum class ETopic : std::uint8_t
	{
		Hours,
		Machines,
		Supplies,
		Customers,
		Books,
		Count
	};
	inline constexpr int TopicCount = static_cast<int>(ETopic::Count);
	inline constexpr const char* TopicNames[TopicCount] = { "Hours", "Machines", "Supplies", "Customers", "Books" };

	// What the room has to look like for an answer to hold up (Data/Fronts/README.md, Conditions).
	enum class ECondition : std::uint8_t
	{
		Always,
		Never,
		LateCard,        // the door says you open past the standard hours
		AllMachinesWork,
		NoOldFaults,     // nothing is still broken from before you bought it
		NoSparePile,
		TableHasSoap,
		ChairsBusy,
		BagsOnShelf,     // last week was busy, and this is how it shows
		WeekWasBusy,
		WeekHadNews,
		Count
	};
	inline constexpr int ConditionCount = static_cast<int>(ECondition::Count);
	inline constexpr const char* ConditionNames[ConditionCount] = {
		"Always", "Never", "LateCard", "AllMachinesWork", "NoOldFaults", "NoSparePile", "TableHasSoap", "ChairsBusy", "BagsOnShelf", "WeekWasBusy", "WeekHadNews",
	};

	// ----- the tables -----

	// One row of DT_FrontRules, with its hours from DT_FrontHours and DT_Places: how one kind of front runs.
	struct FKind
	{
		bool bActive = false; // false: this kind of front has no rules yet, or not in this release
		FCents SpendPerVisit = 0;
		int MachinesPerVisit = 0;
		int HoursPerVisit = 0;
		float HourShare[DaysPerWeek][HoursPerDay] = {}; // the part of a full week's customers who come then. Monday first
		int OpenHour = 0;                  // the door opens, every day. How long for is the money model's OpenHoursPerWeek
		float StartWordPercent = 0.f;      // people who want to come, as a share of a full week
		float WordMoveShare = 0.f;         // how much of the way to what the shop deserves the talk goes in a week
		float WordUntendedPercent = 0.f;   // what it deserves with only the attendant looking after it
		float WordPerCare = 0.f;
		float WordLostPerWalkout = 0.f;    // for each percent of customers who found nothing free
		float WordPerTableBox = 0.f;       // for each free box of soap somebody took
		float AttendantCare = 0.f;         // how well kept she leaves it, 0 to 100
		float CareFadePerDay = 0.f;
		int BrokenAtStart = 0;
		float NewFaultsPerWeek = 0.f;
		int AttendantFixDays = 0;
		FCents BoxPrice = 0;
		int MostBoxesAnOrder = 0;
		int TableBoxes = 0;                // how many fit on the TAKE ONE table
		int TableTakenPerDay = 0;
		float EdgeFromShare = 0.f;         // of what the week could hide: from here she isn't easy about it
		float FarOverFromShare = 0.f;
		FCents OffPerOldMachine = 0;       // off the price, for each machine that was dead when you bought it
	};

	struct FChoreRow
	{
		float CarePoints = 0.f;
		EPlace FindsIn = EPlace::None;
		float FindPercent = 0.f; // how often something turns up while you do it
	};

	struct FFaultRow
	{
		float Weight = 0.f;
		FCents Part = 0;       // fixing it yourself
		FCents Repairman = 0;  // or having it fixed...
		int RepairmanDays = 0; // ...in this many days
		EPlace HoldsFind = EPlace::None;
	};

	struct FFindRow
	{
		bool bActive = false;
		EPlace FoundIn = EPlace::None;
		int Regular = -1;           // whose it is. -1: nobody you know
		float WordIfReturned = 0.f; // points, at once
		FCents CashIfKept = 0;
		bool bCanReturn = false;    // there's somebody to give it to, or a board to pin it on
		bool bRepeats = false;      // it can turn up again once the rest have
		bool bNeedsRivals = false;  // only once the rival crew knows your name
	};

	struct FRegularRow
	{
		bool bActive = false;
		LaunderingSim::EWeekday Day = LaunderingSim::EWeekday::Monday;
		int Hour = 0;
	};

	struct FNewsRow
	{
		bool bActive = false;
		float Weight = 0.f;
		float VisitsPercent = 100.f;
		int HeardFrom = -1; // the regular who knows it the week before. -1: it's on the radio
	};

	struct FQuestionRow
	{
		bool bActive = false;
		ETopic About = ETopic::Books;
		bool bToAttendant = false; // she only ever tells the truth
		ECondition TrueHelpsWhen = ECondition::Never;
		ECondition StoryHoldsWhen = ECondition::Never;
	};

	struct FUpgradeRow
	{
		bool bActive = false;
		FCents Price = 0; // clean money
		float VisitsPercentAdded = 0.f;
		float UncountedPointsAdded = 0.f;
		FCents WeeklyCost = 0;
	};

	// One row of DT_FrontVisitRules.
	struct FVisitRules
	{
		int FirstVisitWeek = 0;      // routine, so you learn his way round
		int RoutineEveryWeeks = 0;
		int LetterAfterDays = 0;     // after the page
		int VisitAfterLetterDays = 0;
		int LeastWeeksBetween = 0;
		int VisitHour = 0;
		int QuestionsToYou = 0;
		int QuestionsToAttendant = 0;
		float GoodAnswerShare = 0.f; // how much smaller each good answer makes what he writes down...
		float CaughtLieShare = 0.f;  // ...and how much bigger each story the room gives away
		int SparePileBoxes = 0;      // a pile this small says nothing
		int ChairsBusyFrom = 0;      // people
		float BusyWeekPercent = 0.f;
	};

	struct FData
	{
		bool bEnabled = false;    // false with no DT_FrontVisitRules row: no shop to run
		std::vector<FKind> Kinds; // in the order of LaunderingSim::FSetup::FrontTypes
		FChoreRow Chores[ChoreCount];
		std::vector<FFaultRow> Faults;
		std::vector<FFindRow> Finds;
		std::vector<FRegularRow> Regulars;
		std::vector<FNewsRow> News;
		int OrdinaryWeek = -1;    // the row of News that isn't any
		std::vector<FQuestionRow> Questions;
		std::vector<FUpgradeRow> Upgrades;
		FVisitRules Visit;
	};

	// ----- what the model remembers -----

	struct FBroken
	{
		int Machine = 0;   // which one in the room, counted from 0
		int Fault = -1;    // a row of DT_FrontFaults
		bool bOld = false; // it was dead when you bought the place
		int FixedOn = 0;   // the day it runs again without you. 0: nobody is coming
	};

	// What the attendant thinks of last week's page. She never lies, and she never says a number.
	enum class EWords : std::uint8_t
	{
		None, // no week has closed yet
		HonestQuiet,
		HonestBusy,
		Under,
		Edge,
		Over,
		FarOver, // she doesn't talk about it
		NoPage,  // you weren't in, so she wrote what was in the coin boxes
		Count
	};
	inline constexpr int WordsCount = static_cast<int>(EWords::Count);
	// The Moments they are in DT_FrontLines.
	inline constexpr const char* WordsNames[WordsCount] = { "None", "HonestQuiet", "HonestBusy", "Under", "Edge", "Over", "FarOver", "NoPage" };

	enum class EVisitStep : std::uint8_t
	{
		None,
		Planned,  // the letter hasn't come yet
		Lettered, // it has, and says which day
		Here,     // he is in the shop
		Count
	};
	inline constexpr const char* VisitStepNames[static_cast<int>(EVisitStep::Count)] = { "None", "Planned", "Lettered", "Here" };

	enum class EAnswered : std::uint8_t
	{
		Waiting,
		Nothing, // true and no help, or no answer at all
		Helped,
		Caught,  // something in the room gave you away
		Count
	};
	inline constexpr const char* AnsweredNames[static_cast<int>(EAnswered::Count)] = { "Waiting", "Nothing", "Helped", "Caught" };

	struct FAsked
	{
		int Question = -1; // a row of DT_FrontQuestions
		EAnswered Answer = EAnswered::Waiting;
	};

	struct FVisit
	{
		EVisitStep Step = EVisitStep::None;
		int LetterDay = 0;
		int Day = 0;
		std::vector<FAsked> Asked; // yours, in the order he asks. The attendant's join them when he goes.
	};

	// The last week that closed, as people remember it.
	struct FLastWeek
	{
		EWords Words = EWords::None;
		float FullPercent = 0.f; // of a full week's customers
		int News = -1;           // what kind of week it was
		int TurnedAway = 0;
	};

	struct FShop
	{
		int Front = -1;             // in LaunderingSim::FMoney::Fronts
		float WordPercent = 0.f;    // people who want to come, as a share of a full week
		float Care = 0.f;           // how well kept it is, 0 to 100. Never a bar on the screen.
		std::vector<int> InUse;     // machines busy, by the hour they come free. The next one first.
		std::vector<FBroken> Broken;
		std::uint32_t Upgrades = 0; // one bit per row of DT_FrontUpgrades

		// This week so far.
		int Served = 0;
		int TurnedAway = 0;
		int DaysSeen = 0;           // days added to the two sums below
		double CareSum = 0.0;
		int WorkingSum = 0;
		int GivenAway = 0;          // free boxes people took
		bool bPageWritten = false;
		FCents WrittenIn = 0;       // the part of the page that never came through the door
		bool bPageFits = false;     // it was within the line when you wrote it, whoever came in after
		int News = -1;              // what kind of week it is...
		int NextNews = -1;          // ...and next week...
		bool bHeardNext = false;    // ...if somebody told you

		// The soap.
		int Ordered = 0;            // on this week's page
		int OnTruck = 0;            // it comes with the first morning of the new week
		int Pile = 0;               // boxes in the back that nobody opened
		int OnTable = 0;            // the TAKE ONE table

		// Your hands.
		int MoppedOn = 0;           // the day
		int LintedOn = 0;
		int FoldedOn = 0;
		std::uint64_t FindsSeen = 0; // one bit per row of DT_FrontFinds...
		std::uint64_t FindsHeld = 0; // ...and the ones in your pocket

		// The office.
		int WeeksClosed = 0;
		int LastClosedOn = 0;       // the day
		FLastWeek LastWeek;
		float WaitingSize = 0.f;    // what hasn't added up since his last visit, as the money model sizes it
		FCents WaitingCents = 0;
		FVisit Visit;
		int LastVisitOn = 0;        // the day. 0: he has never been
		int InOrder = 0;            // visits that found nothing
	};

	struct FFronts
	{
		FMinute Minute = 0;
		std::uint64_t RandomState = 0;       // the world's dice
		std::uint64_t PlayerRandomState = 0; // yours
		std::vector<FShop> Shops;
		int AwayUntilDay = 0;      // you're locked up until this day, so he doesn't write (LockedUp)
	};

	// ----- what it tells you -----

	enum class EResult : std::uint8_t
	{
		Done,
		Off,             // no fronts to run in this preset: nothing changed
		NoSuchShop,
		NotOffered,      // not in this release, or not this kind of front
		NotEnoughMoney,  // the bank can't pay it
		BadAmount,
		NothingToDo,     // done already today, or there's nothing there
		NotNow,          // the page is written on the day the books close, while the shop is up
		NotHere,         // the regular isn't in
		NoSoap,          // more than the soap could have washed
		NoRoom,          // the books can't hold a week that big
		AlreadyYours     // you have one of this kind: nobody sells you a second on terms
	};

	enum class EEvent : std::uint8_t
	{
		CustomerLeft,  // Count people found nothing free this hour
		MachineBroke,  // Index: the machine
		MachineFixed,  // Index: the machine. bByYou
		SoapCame,      // Count boxes, as many as the bank could pay for
		FindReturned,  // Index: the find
		PageClosed,    // Cents: what was written in on top
		WeekClean,     // you wrote the page, and nothing in it stands out
		SellerPaidOff, // she gives you the keys she's been carrying
		LetterSent,    // Day: when he comes. bAudit: about a page, or only routine
		VisitStarted,
		VisitAnswered, // Count: good answers. bAudit: it was about something, so he writes Noted
		AuditPassed,   // he writes In order
		VisitPutOff,   // you're locked up on the day he said, so he'll write again
		Count
	};
	inline constexpr int EventCount = static_cast<int>(EEvent::Count);
	// The shared game events they become, in the same order.
	inline constexpr const char* EventNames[EventCount] = {
		"Front.Customer.Left", "Front.Machine.Broke", "Front.Machine.Fixed", "Front.Soap.Came", "Front.Find.Returned", "Front.Page.Closed",
		"Front.Week.Clean", "Front.Seller.PaidOff", "Front.Letter.Sent", "Front.Visit.Started", "Front.Visit.Answered", "Front.Audit.Passed",
		"Front.Visit.PutOff",
	};

	struct FEvent
	{
		EEvent Type = EEvent::CustomerLeft;
		FMinute Minute = 0;
		int Front = -1;
		int Index = -1;
		int Count = 0;
		FCents Cents = 0;
		int Day = 0;
		bool bByYou = false;
		bool bAudit = false;
	};
	using FEvents = std::vector<FEvent>;

	// The tables and the books the shops run on. It only points at them.
	struct FWorld
	{
		const FData& Data;
		LaunderingSim::FMoney& Money;
		const LaunderingSim::FSetup& Setup;
	};

	FFronts NewFronts(const FData& Data, std::uint64_t Seed, FMinute Minute);

	// Where your row of dice starts, worked out from the world's: for a new run, and for a save
	// from before there were two.
	std::uint64_t FirstPlayerDice(std::uint64_t WorldDice);

	// Takes over a front of this type on its seller's terms, with everything that is wrong with it.
	EResult Buy(FFronts& Fronts, const FWorld& World, int Type, int& OutFront);

	// Runs the shops and the books forward together, an hour at a time: call it in place of
	// LaunderingSim::AdvanceTo. One call for a week gives the same as a call an hour. OutSignals
	// gets what the money model sends, but a page that doesn't add up only once the investigator
	// has been. Tell PropertySim::RecordPay what each closed week left as pay: the books'
	// LaunderingSim::CleanPay, which takes the soap bought out of what was paid (the seller's
	// share is already out).
	void AdvanceTo(FFronts& Fronts, const FWorld& World, FMinute Minute, LaunderingSim::FSignals& OutSignals, LaunderingSim::FEvents& OutMoney, FEvents& OutEvents);

	// You won't be home before HomeDay: he doesn't write until then, and a visit that fell due while
	// you're away is put off until a new letter. One already under way goes on, so getting booked
	// takes back no answer. CameHome, when you're home before that day. CustodySim::Follow calls both.
	void LockedUp(FFronts& Fronts, const FData& Data, int HomeDay, FEvents& OutEvents);
	void CameHome(FFronts& Fronts, const FData& Data);

	// ----- your hands -----

	// Say hello: her words about last week's page, and anything the radio has said about the next.
	EResult SayHello(FFronts& Fronts, const FWorld& World, int Front, EWords& OutWords);

	// What turned up while you worked: a row of DT_FrontFinds, or -1. If it can be given back or
	// kept, it is in your pocket (FShop::FindsHeld). bRivalsKnowYou: whether the rival crew does.
	EResult Mop(FFronts& Fronts, const FWorld& World, int Front);
	EResult ClearLint(FFronts& Fronts, const FWorld& World, int Front, bool bRivalsKnowYou, int& OutFind);

	// Fixes one machine yourself, now. OutCost is the part, which you pay for in any money.
	EResult FixMachine(FFronts& Fronts, const FWorld& World, int Front, int Machine, bool bRivalsKnowYou, FCents& OutCost, int& OutFind, FEvents& OutEvents);
	// Or calls the repairman. OutCost is his bill.
	EResult CallRepairman(FFronts& Fronts, const FWorld& World, int Front, int Machine, FCents& OutCost);

	// Folds a sheet with a regular who is in. It calms you down, which is the Nerve model's to
	// do, and tells you their news if next week has any of it.
	EResult Fold(FFronts& Fronts, const FWorld& World, int Front, int Regular, bool bRivalsKnowYou, int& OutFind);

	// Fills the TAKE ONE table from the pile.
	EResult FillTable(FFronts& Fronts, const FWorld& World, int Front);

	// Gives back something you found: to its owner when they're in, or on the board.
	EResult ReturnFind(FFronts& Fronts, const FWorld& World, int Front, int Find, FEvents& OutEvents);
	// Or keeps it. OutCash is what it's worth, in cash.
	EResult KeepFind(FFronts& Fronts, const FWorld& World, int Front, int Find, FCents& OutCash);

	// Extra clean money for the seller. She won't take cash. OutPaid is how much of it was owed.
	EResult PaySeller(FFronts& Fronts, const FWorld& World, int Front, FCents Cents, FCents& OutPaid, FEvents& OutEvents);

	// Something for the shop, in clean money.
	EResult BuyUpgrade(FFronts& Fronts, const FWorld& World, int Front, int Upgrade);

	// ----- the page -----

	struct FPage
	{
		bool bCanWrite = false;  // it's the day, and it isn't written yet
		FCents InTheBoxes = 0;   // what really came in so far
		FCents SoapFor = 0;      // the most you could write in: no box, no lie
		FCents Line = -1;        // how much of it nobody would question, with room for who is still to come today. -1: you can't see it yet
		int BoxesInBack = 0;
		int MostBoxes = 0;       // the most one order brings
		FCents BoxPrice = 0;
		FCents BoxWashes = 0;    // the takings one box makes room for
		FCents SellerOwed = 0;
	};
	// bSeesLine: somebody here has learned to read the books (Bookkeeping 4). The line stays on the
	// server until then.
	FPage PageOf(const FFronts& Fronts, const FWorld& World, int Front, bool bSeesLine);

	// Closes the book for the week: Cash goes through the till on top of what came in, and Boxes
	// of soap are ordered for the next. The bank pays for them when the truck comes. Take the cash
	// out of the jar when this says Done.
	EResult WritePage(FFronts& Fronts, const FWorld& World, int Front, FCents Cash, int Boxes);

	// ----- the visit -----

	enum class EReply : std::uint8_t
	{
		Truth, // never hurts: it helps, or it does nothing
		Story, // helps if the room backs it up
		Silence
	};

	// The question he is waiting on, a row of DT_FrontQuestions, or -1.
	int QuestionNow(const FFronts& Fronts, int Front);
	// Answers it. After your last one the attendant tells him the truth, he goes, and what he
	// writes down is in OutSignals. If nobody answers, he leaves when his wash is done.
	EResult Answer(FFronts& Fronts, const FWorld& World, int Front, EReply Reply, EAnswered& OutAnswered, LaunderingSim::FSignals& OutSignals, FEvents& OutEvents);

	// ----- looking round -----

	struct FRoom
	{
		bool bOpen = false;
		int People = 0;
		int Machines = 0;
		int Working = 0;
		int Free = 0;
		int Pile = 0;
		int OnTable = 0;
		float Shine = 0.f;     // 0 to 1: how the floor looks
		bool bBagsOnShelf = false;
	};
	FRoom RoomOf(const FFronts& Fronts, const FWorld& World, int Front);

	const FShop* Find(const FFronts& Fronts, int Front);
	bool IsIn(const FFronts& Fronts, const FWorld& World, int Front, int Regular); // whether they're there now
	int NewsHeard(const FFronts& Fronts, int Front);                              // what next week brings, or -1
	bool Holds(const FFronts& Fronts, const FWorld& World, int Front, ECondition Condition);
	bool HasUpgrade(const FShop& Shop, int Upgrade);

	// Checks the data for mistakes the CSV check can't see. Report(Where, Problem) is called
	// once per problem. Returns how many there were.
	template <typename TReport>
	int ValidateData(const FData& Data, TReport&& Report)
	{
		int Problems = 0;
		const auto Require = [&Problems, &Report](bool bOk, const char* Where, const char* Problem)
		{
			if (!bOk)
			{
				Report(Where, Problem);
				++Problems;
			}
		};
		if (!Data.bEnabled)
		{
			return 0;
		}
		constexpr FCents Most = 1'000'000'000'000; // ten billion dollars: only catches typing mistakes
		const auto Money = [](FCents Value) { return Value >= 0 && Value <= Most; };
		const auto Between = [](float Value, float Low, float High) { return Value >= Low && Value <= High; }; // a NaN fails too
		const auto Whole = [](int Value, int Low, int High) { return Value >= Low && Value <= High; };

		int Active = 0;
		for (const FKind& Kind : Data.Kinds)
		{
			if (!Kind.bActive)
			{
				continue;
			}
			++Active;
			const char* const Where = "DT_FrontRules";
			Require(Kind.SpendPerVisit > 0 && Kind.SpendPerVisit <= Most, Where, "SpendPerVisitUSD must be above 0");
			Require(Whole(Kind.MachinesPerVisit, 1, 100) && Whole(Kind.HoursPerVisit, 1, HoursPerDay), Where, "a visit holds 1 to 100 machines for 1 to 24 hours");
			Require(Between(Kind.StartWordPercent, 0.f, 100.f) && Between(Kind.WordUntendedPercent, 0.f, 100.f) && Between(Kind.WordMoveShare, 0.f, 1.f), Where,
				"StartWordPercent and WordUntendedPercent must be 0 to 100, and WordMoveShare 0 to 1");
			Require(Between(Kind.WordPerCare, 0.f, 100.f) && Between(Kind.WordLostPerWalkout, 0.f, 100.f) && Between(Kind.WordPerTableBox, 0.f, 100.f), Where,
				"WordPerCare, WordLostPerWalkout and WordPerTableBox must be 0 to 100");
			Require(Between(Kind.AttendantCare, 0.f, 100.f) && Between(Kind.CareFadePerDay, 0.f, 100.f), Where, "AttendantCare and CareFadePerDay must be 0 to 100");
			Require(Whole(Kind.BrokenAtStart, 0, 10000) && Between(Kind.NewFaultsPerWeek, 0.f, 7.f) && Whole(Kind.AttendantFixDays, 1, 365), Where,
				"BrokenAtStart must be 0 or more, NewFaultsPerWeek 0 to 7 and AttendantFixDays 1 to 365");
			Require(Kind.BoxPrice > 0 && Kind.BoxPrice <= Most && Whole(Kind.MostBoxesAnOrder, 0, 10000), Where, "BoxPriceUSD must be above 0 and MostBoxesAnOrder 0 or more");
			Require(Whole(Kind.TableBoxes, 0, 10000) && Whole(Kind.TableTakenPerDay, 0, 10000), Where, "TableBoxes and TableTakenPerDay must be 0 or more");
			Require(Between(Kind.EdgeFromShare, 0.f, 1.f) && Between(Kind.FarOverFromShare, 1.f, 1000.f), Where, "EdgeFromShare must be 0 to 1 and FarOverFromShare 1 or more");
			Require(Money(Kind.OffPerOldMachine), Where, "OffPerOldMachineUSD must be 0 or more");
			Require(Whole(Kind.OpenHour, 0, HoursPerDay - 1), "DT_Places", "OpenHour must be 0 to 23");
			Require(Whole(Data.Visit.VisitHour, Kind.OpenHour, HoursPerDay - 1), "DT_FrontVisitRules", "VisitHour must be when the shop is open");
			bool bShares = true;
			for (const auto& Day : Kind.HourShare)
			{
				for (const float Share : Day)
				{
					bShares = bShares && Between(Share, 0.f, 1.f);
				}
			}
			Require(bShares, "DT_FrontHours", "every percent must be 0 to 100");
		}
		Require(Active > 0, "DT_FrontRules", "there is no front to run in this release");
		for (const FChoreRow& Chore : Data.Chores)
		{
			Require(Between(Chore.CarePoints, 0.f, 100.f) && Between(Chore.FindPercent, 0.f, 100.f), "DT_FrontChores", "CarePoints and FindPercent must be 0 to 100");
		}
		float Weights = 0.f;
		for (const FFaultRow& Fault : Data.Faults)
		{
			Weights += Fault.Weight;
			Require(Between(Fault.Weight, 0.f, 1000.f) && Money(Fault.Part) && Money(Fault.Repairman) && Whole(Fault.RepairmanDays, 1, 365), "DT_FrontFaults",
				"a weight and prices must be 0 or more, and RepairmanDays 1 to 365");
		}
		Require(Weights > 0.f, "DT_FrontFaults", "something has to be able to break");
		Require(Data.Finds.size() <= static_cast<std::size_t>(MaxFinds), "DT_FrontFinds", "there can be at most 64 finds");
		Require(Data.Upgrades.size() <= static_cast<std::size_t>(MaxUpgrades), "DT_FrontUpgrades", "there can be at most 32 upgrades");
		for (const FFindRow& Find : Data.Finds)
		{
			Require(Find.Regular >= -1 && Find.Regular < static_cast<int>(Data.Regulars.size()) && Between(Find.WordIfReturned, 0.f, 100.f) && Money(Find.CashIfKept),
				"DT_FrontFinds", "a find needs a regular that exists or None, and a word and a price of 0 or more");
		}
		for (const FRegularRow& Regular : Data.Regulars)
		{
			Require(Whole(Regular.Hour, 0, HoursPerDay - 1), "DT_FrontRegulars", "Hour must be 0 to 23");
		}
		Weights = 0.f;
		for (const FNewsRow& Row : Data.News)
		{
			Weights += Row.bActive ? Row.Weight : 0.f;
			Require(Between(Row.Weight, 0.f, 1000.f) && Between(Row.VisitsPercent, 0.f, 1000.f) && Row.HeardFrom >= -1 && Row.HeardFrom < static_cast<int>(Data.Regulars.size()),
				"DT_FrontWeeks", "Weight and VisitsPercent must be 0 to 1000, and HeardFrom a regular that exists or None");
		}
		const bool bOrdinary = Data.OrdinaryWeek >= 0 && Data.OrdinaryWeek < static_cast<int>(Data.News.size());
		Require(Weights > 0.f && bOrdinary && Data.News[static_cast<std::size_t>(Data.OrdinaryWeek)].bActive, "DT_FrontWeeks", "there has to be a row called Ordinary");
		for (const FUpgradeRow& Row : Data.Upgrades)
		{
			Require(Money(Row.Price) && Money(Row.WeeklyCost) && Between(Row.VisitsPercentAdded, 0.f, 1000.f) && Between(Row.UncountedPointsAdded, -100.f, 100.f), "DT_FrontUpgrades",
				"prices and VisitsPercentAdded must be 0 or more, and UncountedPointsAdded -100 to 100");
		}
		const FVisitRules& Visit = Data.Visit;
		const char* const Office = "DT_FrontVisitRules";
		Require(Whole(Visit.FirstVisitWeek, 1, 520) && Whole(Visit.RoutineEveryWeeks, 1, 520) && Whole(Visit.LeastWeeksBetween, 0, 520), Office, "weeks must be 1 to 520");
		Require(Whole(Visit.LetterAfterDays, 0, 365) && Whole(Visit.VisitAfterLetterDays, 1, 365), Office, "the letter always comes at least a day before he does");
		Require(Whole(Visit.QuestionsToYou, 0, 3) && Whole(Visit.QuestionsToAttendant, 0, 10), Office, "he asks you at most 3 things, about 3 different ones");
		Require(Between(Visit.GoodAnswerShare, 0.f, 1.f) && Between(Visit.CaughtLieShare, 0.f, 1.f), Office, "GoodAnswerShare and CaughtLieShare must be 0 to 1");
		Require(Whole(Visit.SparePileBoxes, 0, 10000) && Whole(Visit.ChairsBusyFrom, 0, 10000) && Between(Visit.BusyWeekPercent, 0.f, 1000.f), Office,
			"SparePileBoxes, ChairsBusyFrom and BusyWeekPercent must be 0 or more");
		int ToYou[TopicCount] = {};
		int ToHer = 0;
		for (const FQuestionRow& Row : Data.Questions)
		{
			if (Row.bActive)
			{
				++(Row.bToAttendant ? ToHer : ToYou[static_cast<int>(Row.About)]);
			}
		}
		Require(Visit.QuestionsToYou == 0 || (ToYou[static_cast<int>(ETopic::Machines)] > 0 && ToYou[static_cast<int>(ETopic::Supplies)] > 0 && ToYou[static_cast<int>(ETopic::Customers)] > 0),
			"DT_FrontQuestions", "he needs a question for you about the machines, the supplies and the customers");
		Require(Visit.QuestionsToAttendant == 0 || ToHer > 0, "DT_FrontQuestions", "he needs a question for the attendant");
		return Problems;
	}
}
