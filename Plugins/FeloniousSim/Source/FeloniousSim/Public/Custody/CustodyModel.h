// After the arrest, in plain C++: booking, bail, the week out on bail, the court
// morning and the sentence. Stage 2 of the roadmap; the design is
// docs/design/after-the-arrest.md. Before then it stays switched off: with no
// DT_CustodyRules row in use, an arrest books nobody and nothing here does anything.
//
// Like the other models, this file and CustodyModel.cpp include no Unreal headers, so
// the automated tests (Plugins/FeloniousSim/Tests) play thousands of whole arrests in
// seconds. Every balance number arrives through FData, from the tables in
// Data/Custody. Tools/caught.py works out the same sums, and the tests hold the two
// together through the results table in the design.
//
// How it goes, on the server:
//   1. The case file arrests the player (CaseSim::Arrest), and Book opens a docket with
//      its report. The booking scenes call TakePhoto, AnswerQuestion, MakeCall,
//      GuessWhy and AskAbout, in any order. None of them has to be called.
//   2. The hearing: BailSheet is the bail, line by line. RouteOffer says what each way
//      out costs and why one is closed. ChooseRoute takes one, or TakeDeal takes
//      today's deal. Waiting inside is free and never closed, so nobody is ever stuck.
//      A player with a bank pays through PayWayOut (CaughtKeeps.h), so clean bail money
//      comes back clean.
//   3. The week on bail: days 1 to BailWeekDays, day 1 being the day you get out. The
//      game clock calls AdvanceTo. Appointments go on weak spots (WorkSpot), the
//      judge's view (DoWork) and what the rules ask for (KeepDuty). A broken rule is a
//      strike when somebody notices, and StrikesToRevoke of them send you back in.
//      On the rulings day the lawyer argues the best spots you worked
//      (CaseSim::RuleOnArguments), and a case with too little left is dropped.
//   4. Court, the morning after: ArriveAtCourt, then TakeDeal, PleadGuilty or
//      ProveIt. The odds are on screen before you choose (GuiltyChance), and the
//      verdict is the only roll that decides a sentence.
//   5. The sentence: a rung of DT_SentenceLadder with every step named
//      (FSentence::Steps). A fine is paid in parts. A program, probation or house arrest
//      is served at home under rules. County is days inside: in solo the game runs
//      every clock forward to InsideUntil, and in co-op, where the world never
//      jumps, it calls EndStay when the scenes are over.
//
// The police don't stop because somebody is locked up. A warrant served then goes through Book
// like any other: before the sentence it joins the case in court, and in county it waits, so the
// player is booked again at the gate.
//
// Getting caught always costs something, and never everything. Every case ends with the
// court's costs, or day work would make a broke player's arrest pay. What's owed to the court or
// the bondsman is collected in parts, and a part nobody pays is taken from what they have. Under
// BrokeBelow in all, nobody takes any more, and there's day work until they're back on their feet.
//
// What an arrest and a stay inside take from the player is Custody/CaughtKeeps.h: each
// Takes event here says which columns of DT_CaughtCarryover apply. What helps from
// before the arrest is Custody/CustodyPast.h.
//
// Not here yet: what you said in the questions as evidence of its own, moments and
// trade inside county, winning back what was seized (stage 3), and the trial you play,
// prison and parole (Update 3). Their rows load and wait.
//
// Money is whole cents. Time is in-game minutes since midnight at the start of day 1.

#pragma once

#include "Case/CaseModel.h"

#include <cstdint>
#include <vector>

namespace CustodySim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;
	using CaseSim::EEvidence;
	using CaseSim::EvidenceCount;

	inline constexpr int HoursPerDay = CaseSim::HoursPerDay;
	inline constexpr int MinutesPerHour = CaseSim::MinutesPerHour;
	inline constexpr int MinutesPerDay = CaseSim::MinutesPerDay;
	inline constexpr int DaysPerWeek = 7;

	// ----- The names the tables use

	// The face you hold for the photo. It's this run's picture from then on.
	enum class EFace : std::uint8_t
	{
		None, // no photo yet
		Blank,
		Tired,
		Smiling,
		Sorry,
		Count
	};
	inline constexpr const char* FaceNames[static_cast<int>(EFace::Count)] = { "None", "Blank", "Tired", "Smiling", "Sorry" };

	// An answer to the detective. Asking for a lawyer ends the questions.
	enum class EAnswer : std::uint8_t
	{
		Lawyer,
		Answer,
		Dodge,
		Lie, // written down, and checked by the rulings
		Count
	};
	inline constexpr int QuestionsAtBooking = 3; // the scene has three

	// The Effect column of DT_PhoneCalls.
	enum class ECallEffect : std::uint8_t
	{
		LawyerEarly,    // more questions at the visit
		BondReady,      // EffectAmount percent off the bondsman's first payment
		HomeKept,       // the game: somebody looks after the room and tells the regulars
		MoneyOffer,     // EffectAmount dollars, if you take them
		ExtraQuestions,
		RentWaits,      // EffectAmount more days to pay the rent (CaughtKeeps.h)
		FriendHelps,    // the game: a friend's phone rings
		CrewRunsThings, // the game: the manager takes over at once
		Comfort,
		Nothing,
		Count
	};
	inline constexpr int CallEffectCount = static_cast<int>(ECallEffect::Count);
	inline constexpr const char* CallEffectNames[CallEffectCount] = {
		"LawyerEarly", "BondReady", "HomeKept", "MoneyOffer", "ExtraQuestions", "RentWaits", "FriendHelps",
		"CrewRunsThings", "Comfort", "Nothing",
	};

	// The Needs column of DT_ReleaseRoutes: who a way out depends on.
	enum class ENeeds : std::uint8_t
	{
		Nothing,
		Friend,
		SafetyNet,
		Crew,
		Count
	};
	inline constexpr int NeedsCount = static_cast<int>(ENeeds::Count);
	inline constexpr const char* NeedsNames[NeedsCount] = { "Nothing", "Friend", "SafetyNet", "Crew" };

	// Who is there to help this player. The game knows.
	struct FHelpers
	{
		bool bFriend = false;    // somebody else in the co-op game
		bool bSafetyNet = false; // a family that pays (stage 4 backgrounds)
		bool bCrew = false;      // a crew with a manager
	};

	// Whose rules you live under: the yes/no columns of DT_Conditions, in order.
	enum class ERuleSet : std::uint8_t
	{
		PaidInFull,
		Bond,
		Supervised,
		Program,
		Probation,
		HouseArrest,
		Parole,
		Count
	};
	inline constexpr int RuleSetCount = static_cast<int>(ERuleSet::Count);
	inline constexpr const char* RuleSetColumns[RuleSetCount] = {
		"bPaidInFull", "bBond", "bSupervised", "bProgram", "bProbation", "bHouseArrest", "bParole",
	};

	// The rows of DT_Conditions. How each one is kept or broken is code, so a new row needs a name here.
	enum class ERule : std::uint8_t
	{
		NoNewArrests, // Book, while you're on bail or serving at home
		ShowUp,       // ArriveAtCourt, on time
		StayAway,     // BreakRule
		BondCalls,    // the BondCall event: AnswerBondCall within the hour
		CheckIn,      // KeepDuty
		Curfew,       // BreakRule, between its hours
		DeputyVisits, // the DeputyVisit event. What they find is a new arrest, not a strike
		Classes,      // KeepDuty
		AnkleMonitor, // KeepDuty, once a day, after two hours by the socket
		StayHome,     // BreakRule
		HoldAJob,     // parole (Update 3)
		Count
	};
	inline constexpr int RuleCount = static_cast<int>(ERule::Count);
	inline constexpr const char* RuleNames[RuleCount] = {
		"NoNewArrests", "ShowUp", "StayAway", "BondCalls", "CheckIn", "Curfew", "DeputyVisits", "Classes",
		"AnkleMonitor", "StayHome", "HoldAJob",
	};

	// What helps a weak spot, if it was so before the arrest: the HelpedByEvent and
	// HelpedByItem columns of DT_WeakSpots (CustodyPast.h finds them out).
	enum class EHelp : std::uint8_t
	{
		None,
		DoreenFriendly,
		PipeBurst,
		PowerOutage,
		CustomerOwes,
		BlackoutCurtains,
		Count
	};
	inline constexpr int HelpCount = static_cast<int>(EHelp::Count);
	inline constexpr const char* HelpNames[HelpCount] = {
		"None", "Story.Doreen.Friendly", "Room.Pipe.Burst", "Power.Outage", "Story.Lenny.Fronted", "Curtains_Blackout",
	};

	// The Noticed rows of DT_DefenseWork: what the judge sees without being told.
	enum class ENoticed : std::uint8_t
	{
		RentPaid,    // RentWasPaid, during the week
		SteadyWork,  // after enough shifts of its AfterWork row
		NoStrikes,   // rules to keep, and all of them kept
		Strike,
		CaughtLying,
		SeenAgain,   // new complaints, tips or sightings during the week
		Count
	};
	inline constexpr int NoticedCount = static_cast<int>(ENoticed::Count);
	inline constexpr const char* NoticedNames[NoticedCount] = {
		"RentPaid", "SteadyWork", "NoStrikes", "Strike", "CaughtLying", "SeenAgain",
	};

	// The rows of DT_Deals.
	enum class EDeal : std::uint8_t
	{
		Today,
		Midweek,
		CourthouseSteps,
		Cooperate, // Update 3: not built
		Count
	};
	inline constexpr int DealCount = static_cast<int>(EDeal::Count);
	inline constexpr const char* DealNames[DealCount] = { "Today", "Midweek", "CourthouseSteps", "Cooperate" };

	// The Kind column of DT_SentenceLadder.
	enum class ESentence : std::uint8_t
	{
		Free,
		Program,
		Fine,
		Probation,
		HouseArrest,
		County,
		Prison, // Update 3: not built, so the ladder stops below it
		Count
	};
	inline constexpr int SentenceKindCount = static_cast<int>(ESentence::Count);
	inline constexpr const char* SentenceKindNames[SentenceKindCount] = {
		"Free", "Program", "Fine", "Probation", "HouseArrest", "County", "Prison",
	};

	// The rows of DT_SentenceFactors.
	enum class EFactor : std::uint8_t
	{
		Severity1,
		Severity2,
		Severity3,
		Severity4,
		Severity5,
		MoreCharges,
		Prior,
		ArrestedOnBail,
		GoodView,
		BadView,
		LostInCourt,
		Count
	};
	inline constexpr int FactorCount = static_cast<int>(EFactor::Count);
	inline constexpr const char* FactorNames[FactorCount] = {
		"Severity1", "Severity2", "Severity3", "Severity4", "Severity5", "MoreCharges", "Prior", "ArrestedOnBail",
		"GoodView", "BadView", "LostInCourt",
	};
	inline constexpr int SeverityCount = 5;

	// The rows of DT_CustodyEvents that this code acts on by itself.
	enum class ECalendar : std::uint8_t
	{
		TheOffer,
		RulingsCall,
		CourtDay,
		HomeAgain, // whenever you get there: the first time home since the arrest
		Count
	};
	inline constexpr int CalendarCount = static_cast<int>(ECalendar::Count);
	inline constexpr const char* CalendarNames[CalendarCount] = { "TheOffer", "RulingsCall", "CourtDay", "HomeAgain" };

	// ----- The numbers

	// One row of DT_CustodyRules, named like the DT_CaseRules row in play.
	struct FRules
	{
		bool bEnabled = false; // false with no rules row: an arrest books nobody
		int BailWeekDays = 0;
		int AppointmentsPerDay = 0;
		int AppointmentHours = 0;       // in-game hours each one takes, there and back
		int FirstDayAppointments = 0;
		int GuessAppointments = 0;      // more on the first day, for guessing right what gave you away
		int SmallEventsPerWeek = 0;
		float BailPerPriorPercent = 0.f;
		float BailMissedCourtPercent = 0.f;
		float BailPerTiePercent = 0.f;
		float BailMaxTiesPercent = 0.f;
		float GuiltyAtProbableCausePercent = 0.f;
		float GuiltyAtBeyondDoubtPercent = 0.f;
		float GuiltyMinPercent = 0.f;
		float GuiltyMaxPercent = 0.f;
		int ViewPointsPerRung = 1;
		int ViewMaxRungsDown = 0;
		int ViewRungUpBelow = 0;
		int StrikesToRevoke = 1;
		int FirstArrestMaxRung = 0;
		int GraceDaysAfterRelease = 0;
		int RentWeeksOwedAfterStay = 0; // 0 or 1: the rent book holds one week at a time
		int FineParts = 1;
		int DaysPerFinePart = 1;
		FCents CourtCosts = 0;          // for any case that reached a judge, dropped or not: the prints, the photo, the bus
		float FineLateFeePercent = 0.f; // added to a part nobody paid
		FCents BrokeBelow = 0;          // less than this in all is broke: there's day work, and no collector
		int DayWorkPerWeek = 0;         // shifts of it, for anybody who's broke, arrested or not
		int RegularBackDays = 0;        // a regular an arrest scared off comes back, one every so many days. 0: never
		float RegularBackTrustPercent = 0.f; // and trusts you this much of what they did when you met
	};

	inline constexpr int MaxCalls = 16;
	struct FCallRow
	{
		bool bActive = false;
		ECallEffect Effect = ECallEffect::Nothing;
		float EffectAmount = 0.f;
	};

	inline constexpr int MaxRoutes = 8;
	struct FRouteRow
	{
		bool bActive = false;
		ENeeds Needs = ENeeds::Nothing;
		ERuleSet Rules = ERuleSet::PaidInFull; // the rules that come with it (RouteRules)
		float PayNowPercent = 0.f;
		float PayLaterPercent = 0.f;
		int PayLaterByDay = 0; // the last day of the week to pay it
		float ReturnedPercent = 0.f;
		int MaxSeverity = 5;
		int MaxPriors = 99;    // earlier arrests
		bool bGetsYouOut = false;
	};

	struct FRuleRow
	{
		bool bActive = false;
		std::uint32_t Sets = 0;  // a bit for each ERuleSet it belongs to
		int TimesPerWeek = 0;
		int Appointments = 0;    // each time
		int FromHour = 0;
		int ToHour = 0;
		float NoticedPercent = 100.f;
		int MissesPerStrike = 1;
		int StrikesIfBroken = 1;
	};

	struct FSpotRow
	{
		bool bActive = false;
		int Appointments = 0;    // 0: no weak spot, and the file says so
		FCents Cost = 0;
		float KeepsShare = 1.f;
		float KeepsShareHelped = 1.f;
		EHelp HelpedByEvent = EHelp::None;
		EHelp HelpedByItem = EHelp::None;
	};

	inline constexpr int MaxWork = 16;
	struct FWorkRow
	{
		bool bActive = false;
		bool bNoticed = false;   // the judge sees it by itself (Noticed says what)
		ENoticed Noticed = ENoticed::Count;
		bool bAsksSomeone = false; // needs somebody who'd say yes (AskForALetter)
		int Appointments = 0;
		FCents Cost = 0;
		FCents Pays = 0;
		int ViewPoints = 0;
		int MaxTimes = 1;
		int AfterWork = -1;      // index of the row that has to be done first, or -1
		int AfterTimes = 0;
	};

	inline constexpr int MaxLawyers = 4;
	struct FLawyerRow
	{
		bool bActive = false;
		int QuestionsAtVisit = 0;
		int SpotsArgued = 0;
		float GuiltyCutPercent = 0.f;
	};

	struct FDealRow
	{
		bool bActive = false;
		int OfferDay = 0;
		int ExpiresDay = 0;
		int RungsDownWeak = 0;   // the case is under beyond a reasonable doubt
		int RungsDownStrong = 0;
		int MaxSeverity = 5;
	};

	inline constexpr int MaxLadder = 16;
	inline constexpr int AnyPriors = 99; // MaxPriors 99 takes anyone
	struct FLadderRow
	{
		bool bActive = false;    // never for Prison, until it's built
		int Newest = 0;          // its release, as a number: of two rows that fit, the newer one is used
		int Rung = 0;
		ESentence Kind = ESentence::Free;
		int MaxPriors = AnyPriors; // earlier convictions
		bool bConviction = false;
		FCents Fine = 0;
		int Days = 0;
	};

	struct FFactorRow
	{
		bool bActive = false;
		int Rungs = 0;
		int MaxTimes = 1;
	};

	inline constexpr int MaxEvents = 32;
	struct FEventRow // the BailWeek rows only: county's are the game's
	{
		bool bActive = false;
		int Day = 0;             // 0: picked by Weight
		int Hour = 0;
		float Weight = 0.f;
		ERule OnlyWithRule = ERule::Count;                 // only happens under this rule...
		EEvidence OnlyWithEvidence = CaseSim::NoEvidence;  // ...or with this in the file
	};

	struct FData
	{
		FRules Rules;
		FCallRow Calls[MaxCalls];
		int CallCount = 0;
		FRouteRow Routes[MaxRoutes];
		int RouteCount = 0;
		FRuleRow RuleRows[RuleCount];
		FSpotRow Spots[EvidenceCount];
		FWorkRow Work[MaxWork];
		int WorkCount = 0;
		FLawyerRow Lawyers[MaxLawyers]; // the first is the one everybody gets
		int LawyerCount = 0;
		FDealRow Deals[DealCount];
		FLadderRow Ladder[MaxLadder];
		int LadderCount = 0;
		FFactorRow Factors[FactorCount];
		FEventRow Events[MaxEvents];
		int EventCount = 0;
		int Calendar[CalendarCount] = { -1, -1, -1, -1 }; // index into Events, -1 for a row that is missing
	};

	// ----- The state

	enum class EPhase : std::uint8_t
	{
		Free,          // nothing in court
		Booked,        // from the cuffs to the choice of a way out
		OnBail,
		WaitingInside, // for court
		InCourt,
		ServingAtHome, // a program, probation or house arrest
		InsideCounty,
		Count
	};
	inline constexpr const char* PhaseNames[static_cast<int>(EPhase::Count)] = {
		"Free", "Booked", "OnBail", "WaitingInside", "InCourt", "ServingAtHome", "InsideCounty",
	};

	// What helps from before the arrest. Taken once, at Book: curtains hung afterwards don't count.
	struct FPast
	{
		bool bHelps[HelpCount] = {};
		int Ties = 0;     // rent paid on time, a job, someone who'd speak for you
		int Speakers = 0; // people who'd say yes to AskForALetter
	};

	// The rules you live under, on bail or on a sentence served at home.
	struct FTerms
	{
		std::uint32_t Sets = 0;  // a bit for each ERuleSet
		int FirstDay = 0;        // the in-game day that is day 1
		int Days = 0;
		int Strikes = 0;
		int LastKept[RuleCount] = {};      // of a duty: the last time that was kept, 1 and up
		int Breaks[RuleCount] = {};        // times missed or noticed so far
		int NoticedOnDay[RuleCount] = {};  // the in-game day one was last noticed: once a day is enough
		bool bCallRinging = false;
		FMinute CallAt = 0;      // when the bondsman calls next, 0 for not today
		FMinute VisitAt = 0;     // when the deputies come next, 0 for none planned
		int VisitsPlanned = 0;
	};

	inline constexpr int MaxSmallEvents = 6;

	// One case in court, from the arrest to the sentence.
	struct FDocket
	{
		int CaseNumber = 0;      // in the case file. A second arrest on bail joins the first one's number
		int PriorArrests = 0;    // before this one
		FMinute ArrestedAt = 0;
		EEvidence GaveAway = CaseSim::NoEvidence; // what counted most of what the week can do something about: the right answer to the guess
		FCents ChargesBail = 0;  // the charges' bail, before the judge looks at you
		int WorstCharge = 0;     // its severity, 1 to 5
		FPast Past;
		// Booking.
		bool bGuessed = false;
		bool bGuessedRight = false;
		int Answered = 0;        // questions answered some other way than "I want a lawyer"
		bool bAskedForLawyer = false;
		bool bLied = false;
		int Call = -1;           // the one call, or -1
		std::uint32_t Explained = 0; // a bit for each kind of evidence the lawyer went through
		// The way out.
		int Route = -1;
		FCents Bail = 0;
		FCents Paid = 0;
		FCents StillToPay = 0;
		FCents FromBank = 0;     // the part of Paid that was clean money (PayWayOut in CaughtKeeps.h)
		int FirstDay = 0;        // the in-game day of day 1
		int CourtDay = 0;        // the in-game day of court
		bool bWentInside = false; // waited inside, or was sent back
		bool bArrestedOnBail = false;
		bool bMissedCourt = false;
		// The week.
		int SpotSessions[EvidenceCount] = {};
		int WorkDone[MaxWork] = {};
		bool bRentPaid = false;
		int SeenAgain = 0;
		bool bLieFound = false;
		bool bRuled = false;
		int SmallEvent[MaxSmallEvents] = {};    // index into FData::Events
		int SmallEventDay[MaxSmallEvents] = {}; // day of the week it happens on, 0 for none
	};

	// Everything this keeps about one player. Lives on the server only.
	struct FCustody
	{
		FMinute Minute = 0;
		std::uint64_t RandomState = 0;
		EPhase Phase = EPhase::Free;
		// The record, for the whole run.
		int Convictions = 0;
		bool bEverMissedCourt = false;
		EFace Photo = EFace::None;
		int Lawyer = 0;          // index into FData::Lawyers
		// The case in court now.
		FDocket Docket;
		FTerms Terms;
		CaseSim::ECaught Took = CaseSim::ECaught::None; // the last column of DT_CaughtCarryover that was applied: Bail or Jail
		// Appointments used, and the odd jobs done in one week.
		int SlotsOnDay = 0;
		int SlotsUsed = 0;
		int DayWorkWeek = 0;     // the week the shifts below were in. The first is 1
		int DayWorkShifts = 0;
		int RentWaitDays = 0;    // the landlord was the one call: more days for the rent, each time you come home
		bool bBeenHome = false;  // since the arrest: HomeAgain has been
		FCents ToBank = 0;       // clean bail money that just came back: Settle puts it in the bank
		FCents Collected = 0;    // taken for a late part just now: Settle leaves the jar for last, because the rent is in it
		// The sentence.
		int Sentence = -1;       // the DT_SentenceLadder row being served, or -1
		FMinute InsideUntil = 0; // solo: when county ends
		// What the court collects in parts: its costs, a fine, and what was left of a bond.
		FCents FineOwed = 0;
		FCents FineLate = 0;     // of that, the parts nobody paid, with their fees
		FCents FinePart = 0;
		FCents FinePaid = 0;     // since the last part was due
		FMinute FineDueAt = 0;
	};

	// The case file the arrest came from, and its numbers.
	struct FFile
	{
		CaseSim::FCase& Case;
		const CaseSim::FData& Data;
	};

	// ----- What happened

	enum class EEventType : std::uint8_t
	{
		Booked,
		LetGo,          // there was nothing to charge you with
		Takes,          // the player loses what DT_CaughtCarryover says: From and To (CaughtKeeps.h)
		OnBail,         // Index: the route
		ChargesAdded,   // a warrant was served while you were locked up. Number: charges now. In county, a new case for the gate
		WentInside,     // Number: days until the game runs the clock on. 0 while waiting for court. Index: the in-game day you're expected home
		CameHome,       // from a stay inside. Index: the in-game day you were expected
		Calendar,       // Index: a row of DT_CustodyEvents. HomeAgain comes when you do, and so does whatever that day already held
		BondCall,       // the phone rings: AnswerBondCall within the hour
		DeputyVisit,
		RuleBroken,     // Rule: missed, or noticed. Number: how often so far
		Strike,         // Rule. Number: strikes now
		Revoked,        // too many strikes: back inside until court. Rule: the last one, NoNewArrests or ShowUp when that alone did it
		PaymentMissed,  // the bondsman's second payment
		PaperworkGap,   // Kind: thrown out for a break in its chain of custody
		Argued,         // Kind: the judge's answer, from Before to After. bHelped: the past did
		SearchFell,     // and everything it found
		CaseDropped,    // too little left. Before and After: the case's strength
		LieFound,       // on the rulings day, unless the case was dropped
		CourtOpens,
		LateForCourt,
		MissedCourt,
		BroughtToCourt, // the morning after a missed court day
		Verdict,        // bGuilty. Before: the odds it was rolled at, in percent
		Sentenced,      // Index: a row of DT_SentenceLadder
		BailReturned,   // Amount, to whoever paid. Index: the route. Cash only grew if that was you
		BailLost,       // Amount. Index: the route
		CourtCosts,     // Amount: owed when any case ends, even a dropped one, and paid like a fine
		BondOwed,       // Amount: what the bondsman never got. The court collects it, like a fine
		FineCall,       // a part of the fine is late. Amount: all that's late, with the fee. A phone call, never an arrest
		FineCollected,  // a week later: Amount was taken at the door
		FinePaid,       // the last of it
		SentenceServed,
		SentenceBroken, // Rule: the last strike's, or NoNewArrests: then the booking comes next
		Count
	};

	struct FEvent
	{
		EEventType Type = EEventType::Booked;
		FMinute Minute = 0;
		int Index = -1;
		int Number = 0;
		ERule Rule = ERule::Count;
		EEvidence Kind = CaseSim::NoEvidence;
		FCents Amount = 0;
		float Before = 0.f;
		float After = 0.f;
		bool bHelped = false;
		bool bGuilty = false;
		CaseSim::ECaught From = CaseSim::ECaught::None;
		CaseSim::ECaught To = CaseSim::ECaught::None;
	};
	using FEvents = std::vector<FEvent>;

	// Why something didn't happen. Anything but Done changes nothing.
	enum class EResult : std::uint8_t
	{
		Done,
		Off,            // this stage has no custody rules
		NotNow,         // the wrong part of the arrest, or the wrong day
		NoSuchThing,    // no such row, or it belongs to a later release
		AlreadyDone,
		NothingToCharge, // Book: the evidence is there, but no crime it proves
		TooSerious,     // the way out or the deal doesn't take this charge
		TooManyArrests,
		NobodyToHelp,   // it needs a friend, a family, a crew or somebody who'd speak
		NotEnoughMoney,
		NoAppointments, // none left today
		NotInFile,      // police don't have that
		NoWeakSpot,
		NoOffer,
		NotYourRule,    // nobody asked that of you
		NotFirst        // something else has to be done before it
	};

	// ----- Booking

	// A new record, with a random stream of its own worked out from the run's one seed.
	FCustody NewCustody(std::uint64_t Seed, FMinute Minute);

	// Opens a docket for an arrest. Report comes straight from CaseSim::Arrest. While you're on
	// bail, the new case joins the old one, bail ends and you wait inside for the same court day.
	// Already locked up, it joins the case in court; in county it waits for you at the gate. Either
	// way the answer is Done with a ChargesAdded event, and call it every time: nothing is let off.
	// Off, or a report with bHeld false, books nobody.
	EResult Book(FCustody& Custody, const FFile& File, const FData& Data, const CaseSim::FArrestReport& Report,
		const FPast& Past, FEvents& OutEvents);

	EResult TakePhoto(FCustody& Custody, EFace Face);
	EResult AnswerQuestion(FCustody& Custody, EAnswer Answer);

	// The one phone call. Cash gets the money somebody offers, if bTakeMoney.
	EResult MakeCall(FCustody& Custody, const FData& Data, int Call, const FHelpers& Helpers, bool bTakeMoney, FCents& Cash);

	// The one guess at what gave you away. Right, and there's more time on the first day out.
	EResult GuessWhy(FCustody& Custody, EEvidence Kind);

	// The lawyer goes through one line of the file with you, while there's time. The whole file
	// goes home with you either way.
	int QuestionsLeft(const FCustody& Custody, const FData& Data);
	EResult AskAbout(FCustody& Custody, const FFile& File, const FData& Data, EEvidence Kind);

	// The player has this lawyer now: DT_Unlocks sells them, before or during a case.
	EResult HireLawyer(FCustody& Custody, const FData& Data, int Lawyer);

	// ----- The hearing

	// The bail, one line at a time, in the order it's added up. Before the way out is chosen;
	// afterwards the total is FDocket::Bail.
	struct FBailSheet
	{
		FCents Charges = 0;
		FCents ForPriors = 0;
		FCents ForMissedCourt = 0;
		FCents OffForTies = 0;
		FCents Total = 0;
	};
	FBailSheet BailSheet(const FCustody& Custody, const FData& Data);

	struct FRouteOffer
	{
		EResult Why = EResult::NoSuchThing; // Done when it's open
		FCents Now = 0;
		FCents Later = 0;
		FCents Back = 0;                    // if you show up
	};
	FRouteOffer RouteOffer(const FCustody& Custody, const FData& Data, int Route, const FHelpers& Helpers, FCents Cash);

	// Takes a way out and pays for it. Cash is whoever's money it is: a friend's, for FriendsPay.
	// What comes back later goes to them too, so the game follows the BailReturned event.
	EResult ChooseRoute(FCustody& Custody, const FFile& File, const FData& Data, int Route, const FHelpers& Helpers, FCents& Cash, FEvents& OutEvents);

	// ----- The clock

	// Runs the clock forward to Minute, hour by hour. Cash gets bail money back here, and pays the
	// parts of a fine that were late for a week, down to BrokeBelow.
	void AdvanceTo(FCustody& Custody, const FFile& File, const FData& Data, FMinute Minute, FCents& Cash, FEvents& OutEvents);

	// The day of the week on bail or of the sentence at home, from 1. 0 for neither.
	int DayOfTerms(const FCustody& Custody);

	// Home from a stay inside on this day, the last one before the rent is late.
	int LastDayOfGrace(const FData& Data, int HomeDay);

	// The scenes inside are over: out of county, or on to court. In solo the clock does this by itself.
	EResult EndStay(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents);

	// ----- The week

	int AppointmentsLeft(const FCustody& Custody, const FData& Data);
	// When you're home again if you leave now for something that takes this many appointments. The game
	// moves its clock there an hour at a time, so the bondsman's call rings in your pocket on the way.
	FMinute BackAt(const FCustody& Custody, const FData& Data, int Appointments = 1);

	// One session on a weak spot in the file. The first one pays its cost.
	EResult WorkSpot(FCustody& Custody, const FFile& File, const FData& Data, EEvidence Kind, FCents& Cash);
	bool SpotReady(const FCustody& Custody, const FData& Data, EEvidence Kind);
	// Something from before the arrest helps this spot.
	bool SpotHelped(const FCustody& Custody, const FData& Data, EEvidence Kind);

	// Day work, a class, a letter: an Appointment row of DT_DefenseWork. Off bail
	// there's only day work: DayWorkPerWeek shifts for anybody with less than BrokeBelow in all,
	// whether they were ever arrested or not. If only an arrest brought it, somebody broke would do
	// better by getting caught. Not while you may not leave the house.
	EResult DoWork(FCustody& Custody, const FData& Data, int Work, FCents& Cash);

	bool RuleApplies(const FCustody& Custody, const FData& Data, ERule Rule);
	// How many times a duty comes up in all these days, and the last day for time number Which.
	int DutyTimes(const FCustody& Custody, const FData& Data, ERule Rule);
	int DutyDeadline(const FCustody& Custody, const FData& Data, ERule Rule, int Which);
	// Keeps a duty that is due now: a check-in, a class, the ankle monitor's charge.
	EResult KeepDuty(FCustody& Custody, const FData& Data, ERule Rule);
	EResult AnswerBondCall(FCustody& Custody);

	// The player broke a rule: a late visitor, a name on the list. Somebody notices, or doesn't: the
	// answer is Done either way, and only a RuleBroken event says it was noticed.
	EResult BreakRule(FCustody& Custody, const FData& Data, ERule Rule, FEvents& OutEvents);

	// The bondsman's second payment, all of it. What he never gets, the court collects afterwards.
	EResult PayBond(FCustody& Custody, FCents& Cash);

	// The landlord got the rent (EconomySim's BillPaid).
	void RentWasPaid(FCustody& Custody);

	// The judge's view: the sheet with your name on it.
	struct FView
	{
		int Times[MaxWork] = {}; // how often each row of DT_DefenseWork counts
		int Points = 0;
	};
	FView JudgesView(const FCustody& Custody, const FData& Data);

	// ----- Court

	// One step on the ladder.
	struct FStep
	{
		EFactor Factor = EFactor::Count; // Count: the deal
		int Rungs = 0;
	};
	inline constexpr int MaxSteps = 8;

	struct FSentence
	{
		FStep Steps[MaxSteps] = {};
		int StepCount = 0;
		int AddsUpTo = 0;        // all the steps together
		int Rung = 0;            // held to the ladder: at least 1 with a charge left, and never above the top
		int Row = -1;            // index into FData::Ladder
	};

	// Everything a sentence is worked out from.
	struct FSentenceAsk
	{
		int WorstCharge = 0;     // severity, 0 for no charge left
		int Charges = 0;
		int Convictions = 0;
		int ViewPoints = 0;
		int DealRungs = 0;       // rungs off
		bool bArrestedOnBail = false;
		bool bLostInCourt = false;
	};
	FSentence WorkOutSentence(const FData& Data, const FSentenceAsk& Ask);

	// The chance of losing at the end, in percent, for a case this strong.
	float GuiltyChance(const FData& Data, const CaseSim::FData& CaseData, float Strength, int Lawyer);
	float GuiltyChance(const FCustody& Custody, const FFile& File, const FData& Data);

	struct FDealOffer
	{
		EResult Why = EResult::NoOffer; // Done when it's on the table
		int RungsDown = 0;
		FSentence Sentence;
	};
	FDealOffer DealOffer(const FCustody& Custody, const FFile& File, const FData& Data, EDeal Deal);

	// What pleading guilty with no deal gives, and what losing gives.
	FSentence SentenceIf(const FCustody& Custody, const FFile& File, const FData& Data, bool bLostInCourt);

	EResult ArriveAtCourt(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents);
	EResult TakeDeal(FCustody& Custody, const FFile& File, const FData& Data, EDeal Deal, FCents& Cash, FEvents& OutEvents);
	EResult PleadGuilty(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents);
	EResult ProveIt(FCustody& Custody, const FFile& File, const FData& Data, FCents& Cash, FEvents& OutEvents);

	// Pays some of a fine, whenever you like: what's late first. Never more than is owed.
	EResult PayFine(FCustody& Custody, FCents Amount, FCents& Cash, FEvents& OutEvents);

	// ----- Checks

	// Mistakes in the data that the CSV check can't see. Report(Where, Problem) is called once
	// per problem. Returns how many there were.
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
		const FRules& Rules = Data.Rules;
		if (!Rules.bEnabled)
		{
			return Problems;
		}
		// Written so that a NaN fails too.
		const auto Percent = [](float Value) { return Value >= 0.f && Value <= 100.f; };
		const auto Range = [](int Value, int Low, int High) { return Value >= Low && Value <= High; };
		const auto Counted = [](int Count, int Max) { return Count < 0 ? 0 : (Count > Max ? Max : Count); };
		const char* const Table = "DT_CustodyRules";
		Require(Range(Rules.BailWeekDays, 1, 31), Table, "BailWeekDays must be 1 to 31");
		Require(Range(Rules.AppointmentsPerDay, 1, 6) && Range(Rules.FirstDayAppointments, 0, 6) && Range(Rules.GuessAppointments, 0, 6),
			Table, "appointments must be 1 to 6 a day, and 0 to 6 on the first day");
		Require(Range(Rules.AppointmentHours, 1, 12), Table, "AppointmentHours must be 1 to 12");
		Require(Range(Rules.SmallEventsPerWeek, 0, MaxSmallEvents), Table, "SmallEventsPerWeek must be 0 to 6");
		Require(Rules.BailPerPriorPercent >= 0.f && Rules.BailPerPriorPercent <= 1000.f && Rules.BailMissedCourtPercent >= 0.f
			&& Rules.BailMissedCourtPercent <= 1000.f, Table, "what bail goes up by must be 0 to 1000 percent");
		Require(Percent(Rules.BailPerTiePercent) && Percent(Rules.BailMaxTiesPercent), Table, "what ties take off bail must be 0 to 100 percent");
		Require(Rules.GuiltyMinPercent >= 0.f && Rules.GuiltyMinPercent <= Rules.GuiltyAtProbableCausePercent
			&& Rules.GuiltyAtProbableCausePercent < Rules.GuiltyAtBeyondDoubtPercent && Rules.GuiltyAtBeyondDoubtPercent <= Rules.GuiltyMaxPercent
			&& Rules.GuiltyMaxPercent <= 100.f, Table, "the odds must rise from GuiltyMinPercent to GuiltyMaxPercent");
		Require(Range(Rules.ViewPointsPerRung, 1, 20) && Range(Rules.ViewMaxRungsDown, 0, 5) && Range(Rules.ViewRungUpBelow, -20, 0),
			Table, "the judge's view must take 1 to 20 points a rung, 0 to 5 rungs down, and turn bad at 0 or below");
		Require(Range(Rules.StrikesToRevoke, 1, 10), Table, "StrikesToRevoke must be 1 to 10");
		Require(Range(Rules.FirstArrestMaxRung, 1, 10), Table, "FirstArrestMaxRung must be 1 to 10");
		Require(Range(Rules.GraceDaysAfterRelease, 0, 30) && Range(Rules.RentWeeksOwedAfterStay, 0, 1), Table,
			"GraceDaysAfterRelease must be 0 to 30, and RentWeeksOwedAfterStay 0 or 1");
		Require(Range(Rules.FineParts, 1, 20) && Range(Rules.DaysPerFinePart, 1, 31), Table, "FineParts must be 1 to 20, and DaysPerFinePart 1 to 31");
		Require(Rules.CourtCosts >= 0 && Percent(Rules.FineLateFeePercent) && Rules.BrokeBelow >= 0 && Range(Rules.DayWorkPerWeek, 0, 14), Table,
			"CourtCostsUSD and BrokeBelowUSD must be 0 or more, FineLateFeePercent 0 to 100, and DayWorkPerWeek 0 to 14");
		Require(Range(Rules.RegularBackDays, 0, 100) && Percent(Rules.RegularBackTrustPercent), Table,
			"RegularBackDays must be 0 to 100, and RegularBackTrustPercent 0 to 100");

		for (int Index = 0; Index < Counted(Data.CallCount, MaxCalls); ++Index)
		{
			const FCallRow& Row = Data.Calls[Index];
			Require(!Row.bActive || (Row.EffectAmount >= 0.f && Row.EffectAmount <= 100000.f), "DT_PhoneCalls", "EffectAmount must be 0 to 100000");
			Require(!Row.bActive || Row.Effect != ECallEffect::BondReady || Row.EffectAmount <= 100.f, "DT_PhoneCalls", "BondReady takes at most 100 percent off");
		}
		bool bAlwaysOpen = false;
		for (int Index = 0; Index < Counted(Data.RouteCount, MaxRoutes); ++Index)
		{
			const FRouteRow& Row = Data.Routes[Index];
			if (!Row.bActive)
			{
				continue;
			}
			Require(Percent(Row.PayNowPercent) && Percent(Row.PayLaterPercent) && Percent(Row.ReturnedPercent)
				&& Row.PayNowPercent + Row.PayLaterPercent <= 100.f && Row.ReturnedPercent <= Row.PayNowPercent + Row.PayLaterPercent,
				"DT_ReleaseRoutes", "can't ask for more than the whole bail, or give back more than was paid");
			Require((Row.PayLaterPercent > 0.f) == (Row.PayLaterByDay > 0) && Range(Row.PayLaterByDay, 0, Rules.BailWeekDays),
				"DT_ReleaseRoutes", "PayLaterPercent and PayLaterByDay go together, on a day of the week on bail");
			bAlwaysOpen = bAlwaysOpen || (Row.Needs == ENeeds::Nothing && !(Row.PayNowPercent > 0.f) && !(Row.PayLaterPercent > 0.f)
				&& Row.MaxSeverity >= SeverityCount && Row.MaxPriors >= AnyPriors);
		}
		Require(bAlwaysOpen, "DT_ReleaseRoutes", "needs one way out that is free and never closed");

		for (int Index = 0; Index < RuleCount; ++Index)
		{
			const FRuleRow& Row = Data.RuleRows[Index];
			const char* Where = RuleNames[Index];
			Require(!Row.bActive || (Percent(Row.NoticedPercent) && Range(Row.TimesPerWeek, 0, 14) && Range(Row.Appointments, 0, 6)
				&& Range(Row.FromHour, 0, HoursPerDay - 1) && Range(Row.ToHour, 0, HoursPerDay - 1) && Range(Row.MissesPerStrike, 1, 14)
				&& Range(Row.StrikesIfBroken, 0, 10)), Where, "has a number out of range");
		}
		const FRuleRow& Calls = Data.RuleRows[static_cast<int>(ERule::BondCalls)];
		const FRuleRow& Visits = Data.RuleRows[static_cast<int>(ERule::DeputyVisits)];
		Require(!Calls.bActive || Calls.FromHour < Calls.ToHour, "BondCalls", "FromHour must be before ToHour on the same day");
		Require(!Visits.bActive || Visits.FromHour < Visits.ToHour, "DeputyVisits", "FromHour must be before ToHour on the same day");
		Require(Data.RuleRows[static_cast<int>(ERule::ShowUp)].bActive, "ShowUp", "must be in use: it holds the hour court opens");

		for (int Kind = 0; Kind < EvidenceCount; ++Kind)
		{
			const FSpotRow& Row = Data.Spots[Kind];
			Require(!Row.bActive || (Range(Row.Appointments, 0, 6) && Row.Cost >= 0 && Row.KeepsShare >= 0.f && Row.KeepsShare <= 1.f
				&& Row.KeepsShareHelped >= 0.f && Row.KeepsShareHelped <= Row.KeepsShare), CaseSim::EvidenceNames[Kind],
				"a weak spot's shares must be 0 to 1, and help never makes evidence stronger");
		}
		const int WorkRows = Counted(Data.WorkCount, MaxWork);
		for (int Index = 0; Index < WorkRows; ++Index)
		{
			const FWorkRow& Row = Data.Work[Index];
			Require(!Row.bActive || (Range(Row.Appointments, 0, 6) && Row.Cost >= 0 && Row.Pays >= 0 && Range(Row.ViewPoints, -10, 10)
				&& Range(Row.MaxTimes, 1, 100) && Row.AfterWork < WorkRows && Row.AfterWork != Index), "DT_DefenseWork", "has a number out of range");
			Require(!Row.bActive || Row.bNoticed || Row.Appointments > 0, "DT_DefenseWork", "an appointment takes at least 1");
		}
		Require(Data.LawyerCount > 0 && Data.Lawyers[0].bActive, "DT_Lawyers", "the first row must be the lawyer everybody gets");
		for (int Index = 0; Index < Counted(Data.LawyerCount, MaxLawyers); ++Index)
		{
			const FLawyerRow& Row = Data.Lawyers[Index];
			Require(!Row.bActive || (Range(Row.QuestionsAtVisit, 0, 99) && Range(Row.SpotsArgued, 0, 20) && Percent(Row.GuiltyCutPercent)),
				"DT_Lawyers", "has a number out of range");
		}
		for (int Index = 0; Index < DealCount; ++Index)
		{
			const FDealRow& Row = Data.Deals[Index];
			Require(!Row.bActive || (Row.OfferDay <= Row.ExpiresDay && Range(Row.OfferDay, 0, Rules.BailWeekDays + 1)
				&& Range(Row.ExpiresDay, 0, Rules.BailWeekDays + 1) && Range(Row.RungsDownWeak, 0, 10) && Range(Row.RungsDownStrong, 0, 10)),
				DealNames[Index], "an offer must end on or after the day it's made, by the court day");
		}

		// The ladder: a row for anybody on every rung up to the top.
		int Top = -1;
		bool bCounty = false;
		for (int Index = 0; Index < Counted(Data.LadderCount, MaxLadder); ++Index)
		{
			const FLadderRow& Row = Data.Ladder[Index];
			if (!Row.bActive)
			{
				continue;
			}
			Top = Row.Rung > Top ? Row.Rung : Top;
			bCounty = bCounty || (Row.Kind == ESentence::County && Row.Days > 0);
			const bool bAtHome = Row.Kind == ESentence::Program || Row.Kind == ESentence::Probation || Row.Kind == ESentence::HouseArrest;
			Require(Range(Row.Rung, 0, 10) && Range(Row.Days, 0, 10000) && Row.Fine >= 0, "DT_SentenceLadder", "has a number out of range");
			Require((Row.Days > 0) == (bAtHome || Row.Kind == ESentence::County), "DT_SentenceLadder", "a sentence at home or in county needs its days, and no other has any");
			Require(Row.Kind != ESentence::Prison, "DT_SentenceLadder", "prison isn't built yet, so its rows must stay switched off");
		}
		Require(Top >= 1 && bCounty, "DT_SentenceLadder", "needs a rung above 0, and a county row for a broken sentence");
		for (int Rung = 0; Rung <= Top; ++Rung)
		{
			bool bAnybody = false;
			for (int Index = 0; Index < Counted(Data.LadderCount, MaxLadder); ++Index)
			{
				const FLadderRow& Row = Data.Ladder[Index];
				bAnybody = bAnybody || (Row.bActive && Row.Rung == Rung && Row.MaxPriors >= AnyPriors);
			}
			Require(bAnybody, "DT_SentenceLadder", "every rung needs a row that takes anyone");
		}
		for (int Index = 0; Index < FactorCount; ++Index)
		{
			const FFactorRow& Row = Data.Factors[Index];
			Require(!Row.bActive || (Range(Row.Rungs, -10, 10) && Range(Row.MaxTimes, 1, 10)), FactorNames[Index], "must be -10 to 10 rungs, 1 to 10 times");
		}
		for (int Index = 0; Index < Counted(Data.EventCount, MaxEvents); ++Index)
		{
			const FEventRow& Row = Data.Events[Index];
			Require(!Row.bActive || (Range(Row.Day, 0, Rules.BailWeekDays + 1) && Range(Row.Hour, 0, HoursPerDay - 1) && Row.Weight >= 0.f
				&& (Row.Day > 0) != (Row.Weight > 0.f)), "DT_CustodyEvents", "an event has either a fixed Day or a Weight to be picked by");
		}
		int Days[CalendarCount] = {};
		for (int Index = 0; Index < CalendarCount; ++Index)
		{
			const int At = Data.Calendar[Index];
			const bool bThere = At >= 0 && At < Counted(Data.EventCount, MaxEvents) && Data.Events[At].bActive;
			Require(bThere, CalendarNames[Index], "must be in DT_CustodyEvents: the week turns on it");
			Days[Index] = bThere ? Data.Events[At].Day : 0;
		}
		Require(Days[0] < Days[1] && Days[1] < Days[2] && Days[2] == Rules.BailWeekDays + 1, "DT_CustodyEvents",
			"the offer comes before the rulings, the rulings before court, and court on the morning after BailWeekDays");
		return Problems;
	}
}
