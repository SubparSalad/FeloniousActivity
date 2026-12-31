// The selling and money model, in plain C++: regulars who text orders, the
// knock at the door, your price and one round of haggling, the cash jar,
// weekly rent and the day's money for the summary. Demo version one,
// features 11 to 16 of docs/demo/one-room-demo.md.
//
// Like the plant model, this file and EconomyModel.cpp include no Unreal
// headers, so the automated tests (Plugins/FeloniousSim/Tests) run weeks of
// selling in milliseconds. Every balance number arrives through FSetup, which
// the game fills from the data tables DT_GameRules, DT_Customers,
// DT_PackageSizes, DT_GradePrices and DT_Bills. Nothing here is a tuning value.
//
// Money is whole cents in an int64 (FCents), so it never drifts by fractions
// of a cent. Time is whole in-game minutes in an int64: minute 0 is midnight
// at the start of day 1, so a run starts at minute WakeUpHour x 60. The save
// system and the heat system count time the same way.
//
// The model lives on the server only. Players ask (accept an order, hand over
// a bag); the server calls these functions and sends players what they may see.
//
// How it's driven:
//   - The game clock calls AdvanceTo with the current minute, as often as it
//     likes (every in-game hour is plenty). A night's sleep is one call.
//   - Player choices call SetPricePerGram, AnswerOrder, AnswerDoor, OfferBag,
//     AnswerHaggle and SendAway.
//   - Every call appends what happened to an event list (FEvent). The game
//     turns each event into a phone buzz, a knock, a line of dialogue (the
//     Line field names the situation in Data/Story/DT_Barks.csv) or a sound,
//     and passes it on to other systems such as heat.
//
// From demo version 3, regulars remember what you did (RegularsModel.h): trust
// and memories change how often they text, what they pay, whether they tip, ask
// for credit or send a friend, and which line they say. It is switched on by the
// data (FSetup::Trust), and with it off every function here plays exactly as in
// versions 1 and 2. Fields and events marked "version 3" stay at their defaults
// until then.

#pragma once

#include "Crafting/CraftModel.h"
#include "Economy/Haggle.h"
#include "Economy/RegularsModel.h"
#include "Growing/PlantModel.h"

#include <cstdint>
#include <string>
#include <vector>

#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace EconomySim
{
	using FCents = std::int64_t;
	using FMinute = std::int64_t;

	// Units, not balance numbers.
	inline constexpr FCents CentsPerDollar = 100;

	// The most dollars any amount can be: a safety limit far above anything in the game,
	// not a balance number. It keeps every amount well inside 64-bit cents.
	inline constexpr double MaxDollars = 1e12;

	// A bag heavier than this (a ton) is not a bag but a broken number, and would break
	// the day's totals and the save after it. A check, not a balance number.
	inline constexpr float MaxBagGrams = 1e6f;
	inline constexpr float MostScale = 100.f; // far above anything bud is ever worth against Good (QualityPriceScale)
	inline constexpr FMinute MinutesPerHour = 60;
	inline constexpr FMinute MinutesPerDay = 24 * MinutesPerHour;
	inline constexpr int DaysPerWeek = 7;
	inline constexpr int GradeCount = 5; // PlantSim::EGrade, Shake to Exotic

	enum class EWeekday : std::uint8_t
	{
		Monday,
		Tuesday,
		Wednesday,
		Thursday,
		Friday,
		Saturday,
		Sunday
	};

	// The selling part of one row of DT_GameRules.
	struct FRules
	{
		EWeekday StartDayOfWeek = EWeekday::Monday; // weekday of day 1
		int WakeUpHour = 0;                         // the run starts at this hour of day 1; the rent reminder comes at it
		int NightStartHour = 0;                     // visitors are all gone before this hour
		FCents StartingCash = 0;                    // in the jar on day 1
		FCents StartingPricePerGram = 0;            // the phone's price on day 1
		FCents PlayerMinPricePerGram = 0;           // the lowest price the phone lets you set
		FCents PlayerMaxPricePerGram = 0;           // the highest
		int EvictionDaysLate = 0;                   // 0: evicted the night rent can't be paid
		int OrderTextFirstHour = 0;                 // order texts arrive from this hour...
		int VisitFirstHour = 0;                     // ...until this one, when the knocks begin (until NightStartHour)
		int FirstTextBeforeHour = 0;                // a regular's very first text comes before this hour (0: any time in that window)
		int DoorWaitMinutes = 0;                    // how long a customer waits at the door before giving up
		int FirstVisitHoursAfterText = 0;           // the run's very first visit comes this long after its text (0: like every other)
		bool bDiscountTries = false;                // customers push for a discount now and then (Economy/Haggle.h)
		bool bCanOfferLess = false;                 // you can text back a smaller bag than they asked for (OfferLess below)
		int BiggerBagsFromDay = 0;                  // regulars order bigger bags (Economy/BiggerBags.h) from this day on...
		int BagsToStepUp = 0;                       // ...after this many fair bags in a row (0: never, the whole rule is off)...
		int BagsAWeekCovered = 0;                   // ...and their week's money covers this many bags of the size they're on
		bool bPriceFollowsScore = false;            // what they'll pay moves with the harvest's score, point by point, not by grade
		float RefuseBelowSafety = 0.f;              // a bag with less FBag::Safety than this is refused at the door (0: never)
		float BranchGrams = 0.f;                    // Plumber's branch: its weight once dry (0: no branch)...
		float BranchQuality = 0.f;                  // ...and how well it was grown, 0 to 1. Both go to PlantSim::GiftBranch
	};

	// One row of DT_PackageSizes: a bag size customers order.
	struct FPackageSize
	{
		std::string Name;   // row name, such as Eighth
		float Grams = 0.f;
		FCents StreetPrice = 0; // the going rate, shown on the phone as a hint
		float PriceShare = 1.f; // where regulars order bigger bags: the share of the usual price a gram it goes at, above their usual size
	};

	// One row of DT_Customers: a regular.
	struct FCustomer
	{
		std::string Name;                    // row name, such as Lenny
		int UsualOrder = -1;                 // index into FSetup::PackageSizes
		float OrdersPerWeek = 0.f;           // how often they want to buy, while they have money
		int FirstDay = 1;                    // the day of their first text
		FCents PaysPerGram = 0;              // they pay up to this without haggling (for Good product)
		FCents HaggleLimitPerGram = 0;       // above this they walk; between the two they haggle once
		float LightBagToleranceGrams = 0.f;  // a bag this much off (light or heavy) gets a remark
		FCents WeeklyBudget = 0;             // refilled on PayDay; they don't text if it can't cover their usual
		EWeekday PayDay = EWeekday::Friday;
		float WalkAwayChanceAtLimit = 0.f;   // 0 to 1: chance they walk if you hold your price at their limit
		// Version 3: what memory reads.
		float StartingTrust = 50.f;          // 0 to 100: trust in you before the first visit
		float ReferralChancePerWeek = 0.f;   // chance a week they send a friend, at their starting trust
		float AsksForCreditChance = 0.f;     // chance they ask to pay later when their budget can't cover their usual
		int ReferredBy = -1;                 // index into FSetup::Customers of whoever sends them, or -1
		bool bUndercover = false;            // a police officer: his bag goes into an evidence bag, so it never makes him sick
		float TakesHalfChance = 0.f;         // where bCanOfferLess is on: chance they accept half of what they asked for (Economy/OfferLess.h)
		int TopOrder = -1;                   // where regulars order bigger bags: the biggest they ever ask for, or -1 for their usual
	};

	// One row of DT_Bills. Version one has one bill, rent, at a fixed amount.
	struct FBill
	{
		std::string Name; // row name, such as Rent
		FCents Amount = 0;
		int IntervalDays = 7;
		int FirstDueDay = 7;
	};

	// Everything the model reads from the data tables for one preset.
	struct FSetup
	{
		FRules Rules;
		std::vector<FPackageSize> PackageSizes;
		std::vector<FCustomer> Customers;
		std::vector<FBill> Bills;
		// DT_GradePrices, by PlantSim::EGrade. A grade whose row isn't loaded (version one
		// loads only Good) counts as 1, so version one ignores grades.
		float GradeMultiplier[GradeCount] = { 1.f, 1.f, 1.f, 1.f, 1.f };
		// DT_GradePrices' AtScore, by the same grades: where the price follows the score, the score
		// at which that grade's multiplier is paid exactly. Below 0: no point.
		float GradeAtScore[GradeCount] = { -1.f, -1.f, -1.f, -1.f, -1.f };
		// DT_TrustRules and DT_TrustEvents: regulars who remember. Off before version 3.
		FTrust Trust;
		// DT_HaggleRules, DT_HaggleReasons and five columns of DT_Customers. Only read where bDiscountTries is on.
		HaggleSim::FData Haggle;
	};

	// A sealed bag, as the scale and the bag system know it.
	struct FBag
	{
		float Grams = 0.f; // what it really weighs
		PlantSim::EGrade Grade = PlantSim::EGrade::Good;
		float Safety = 100.f; // PlantSim::FQuality::Safety: 0 to 100. Mold and leaf spray lower it. From version 3 a low one makes the buyer sick
		float Score = -1.f;   // PlantSim::FQuality::Overall: 0 to 100. Below 0: not known, so the price goes by grade
		float ShownGrams = 0.f; // what the scale read when it was sealed. 0: the same as Grams
	};

	enum class EOrderStatus : std::uint8_t
	{
		Planned,  // the customer will text at TextMinute
		Texted,   // the phone buzzed; waiting for accept or decline
		Accepted, // they'll knock at VisitMinute
		AtDoor,   // knocking, waiting until LeaveMinute
		Haggling, // they made a counter-offer; waiting for your answer
		PushedByText, // they want a discount by text, and wait for your answer. Nothing makes one before step 9 of haggling
		Offered       // you offered them a smaller bag by text, and they're thinking about it
	};

	// What an order remembers about being offered less. All at its defaults on an order that never was.
	struct FOrderOffer
	{
		int Asked = -1;           // the size they first asked for: an index into FSetup::PackageSizes. It stays once they've taken less
		// While they're thinking (Offered), and back at the defaults after.
		int Offered = -1;         // the smaller size
		FMinute AnswerMinute = 0; // when their answer comes
		FCents Price = 0;         // what the smaller bag costs, as you told them
	};

	// An open order. Orders leave the list once they end; the events say how.
	struct FOrder
	{
		int Id = 0;
		int Customer = -1;            // index into FSetup::Customers
		int Package = -1;             // index into FSetup::PackageSizes
		EOrderStatus Status = EOrderStatus::Planned;
		bool bFirstOrder = false;     // the customer's first text ever
		FMinute TextMinute = 0;       // when the phone buzzes
		FMinute VisitMinute = 0;      // "around {Time}": when they knock
		FMinute LeaveMinute = 0;      // at the door: when they give up
		// While haggling: the bag on offer and the three prices. AskPrice is set earlier, when you say yes.
		FBag Bag;
		FCents AskPrice = 0;          // your price for the size they ordered, as it was when you said yes
		FCents OfferPrice = 0;        // their counter-offer
		FCents MiddlePrice = 0;       // half way between
		// Version 3.
		FMinute KnockMinute = 0;      // when they started knocking
		bool bOnCredit = false;       // they asked to pay later: the bag goes on the book, not in the jar
		bool bWaitingSent = false;    // they've texted that they're outside
		// Every version.
		bool bDoorAnswered = false;   // you've opened the door to them, so they know you're in
		// "Bring it" (Road/RoadSales.h): they stay home and you go to them. Accepted until you
		// arrive or LeaveMinute, when they give up; AtDoor then means you're at theirs.
		bool bBringIt = false;
		// Version 4.
		int PreRolls = 0;             // pre-rolls they've bought on this visit (PreRolls.h)
		HaggleSim::FOrderHaggle Haggle; // where bDiscountTries is on
		FOrderOffer Offer;            // where bCanOfferLess is on
	};

	// How far a regular has come with bigger bags (Economy/BiggerBags.h). As it starts out: on their
	// usual size, none counted.
	struct FBiggerBag
	{
		int Package = -1;      // the size they're on, or -1 for their usual. Saved by the size's name, never the index
		int FairBags = 0;      // fair bags in a row on the way to the next size
		float LastScale = 0.f; // what the bud in their last bag was worth to them (QualityPriceScale), or 0: not known
		bool bToSay = false;   // they've gone up a size, and their next text for it says so
		bool bBought = false;  // they've paid for a bag since their last payday
	};

	// What the model remembers about a regular.
	struct FCustomerState
	{
		double Urge = 0.0;       // 0 to 2: each whole 1 is an order they want. Grows at OrdersPerWeek; a sale or walk-out uses 1
		FCents BudgetLeft = 0;   // spending money left until payday
		bool bHasTexted = false; // their first order text has been sent
		int Visits = 0;          // knocks at the door so far
		HaggleSim::FCustomerHaggle Haggle; // where bDiscountTries is on
		FBiggerBag Bigger;                 // where BagsToStepUp is above 0
	};

	struct FBillState
	{
		int NextDueDay = 0; // the day it is due; paid when that day ends
		int DaysLate = 0;   // nights it has gone unpaid
	};

	// One day's money, for the end-of-day summary.
	struct FDayLedger
	{
		int Day = 0;
		FCents MoneyIn = 0;  // sales
		FCents MoneyOut = 0; // bills
		int BagsSold = 0;
		float GramsSold = 0.f;
		int OrdersTexted = 0;
		int CustomersLost = 0; // walked out at the door, or gave up knocking
		FCents CashAtEnd = 0;  // in the jar when the day ended
		// Version 3. MoneyIn already counts tips and repayments.
		FCents Tips = 0;          // tips on top of the price
		FCents CreditGiven = 0;   // bags handed over on credit, at their price
		FCents CreditRepaid = 0;  // credit paid back
		int CustomersSick = 0;    // regulars a bag of yours made sick today
		// Version 4. MoneyIn already counts what they sold for.
		int PreRollsSold = 0;
	};

	// The whole selling side of a run. Server only.
	struct FEconomy
	{
		FMinute Minute = 0;
		FCents Cash = 0;
		FCents PricePerGram = 0;
		std::vector<FCustomerState> Customers; // same order as FSetup::Customers
		std::vector<FOrder> Orders;            // open orders, oldest first
		std::vector<FBillState> Bills;         // same order as FSetup::Bills
		FDayLedger Today;
		FDayLedger Yesterday; // the last finished day: what the summary shows
		int NextOrderId = 1;
		std::uint64_t RandomState = 0; // one random stream for the whole economy; saved, so a reload can't re-roll
		bool bEvicted = false;         // the run is over
		// Version 3: the regulars' own random stream (tips, credit asks, referrals), so memory
		// never moves the dice of the rest of the economy. Saved with the regulars.
		std::uint64_t RegularsRandomState = 0;
		std::vector<FRegular> Regulars;        // version 3: trust, memories and what they owe; same order as FSetup::Customers
		// The answers to offers of less have a stream of their own too. 0 until the first answer, which starts it
		// from RandomState without moving that one, so a run where nobody is offered less stays as it was.
		std::uint64_t OffersRandomState = 0;
	};

	// The situations in Data/Story/DT_Barks.csv, so the game can pick a line.
	enum class ELine : std::uint8_t
	{
		None,
		FirstOrder,
		Order,
		Declined,
		DoorHello,
		Haggle,       // {OfferPrice}
		MetInMiddle,  // {MiddlePrice}
		HeldPays,
		HeldLeaves,
		TooExpensive, // {Price}
		Thanks,
		LightBag,     // {Weight}, {BagWeight}
		HeavyBag,
		RentReminder, // {Rent}
		RentTaken,
		EvictedPlain,
		// Version 3.
		Waiting,       // they're outside, knocking
		GaveUp,        // they waited and went home
		AsksCredit,    // an order text asking to pay later
		CreditRefused, // you said no to credit
		Referral,      // they're sending a friend
		Tip,           // a tip on top of the price
		StopsTexting,  // their trust fell too low: a last text before they go quiet
		// Every version. Below here each new line goes last, so the values above keep the numbers they had.
		NoAnswer,      // nobody opened the door, so they text (version 3 says GaveUp instead)
		BadBatch,      // version 3: the bag made them sick
		ThinBag,       // haggling: the bag shows it's thin. {OfferPrice} is what it's worth
		GotDiscount,   // haggling: you let them have it
		OfferTakes,    // offered less: the smaller bag will do
		OfferWaits,    // offered less: they'd rather wait for the whole one
		NoExtra        // haggling: you asked money for the extra in a fat bag, and they'd rather not
	};

	enum class EEventType : std::uint8_t
	{
		OrderTexted,    // the phone buzzes with an order (Line: FirstOrder or Order)
		OrderDeclined,  // you said no (Line: Declined)
		OrderExpired,   // nobody answered by the visit time
		VisitorArrived, // a knock (Line: DoorHello; bFirstVisit on their first ever visit)
		VisitorLeft,    // gave up knocking (Line: NoAnswer, or GaveUp in version 3), or saw you and left with nothing (no Line)
		HaggleStarted,  // a counter-offer (Line: Haggle; Amount is the offer)
		SaleCompleted,  // cash for a bag (Line: Thanks, MetInMiddle or HeldPays; BagLine: LightBag or HeavyBag)
		WalkedAway,     // no sale (Line: TooExpensive or HeldLeaves)
		RentReminder,   // the day before a bill is due (Line: RentReminder)
		BillPaid,       // a bill came out of the jar (Line: RentTaken)
		BillMissed,     // the jar was short on the night a bill was due
		Evicted,        // the run is over (Line: EvictedPlain)
		DayEnded,       // midnight: FEconomy::Yesterday holds the day's summary
		// Version 3.
		WaitingAtDoor,  // left knocking a while, they text that they're outside (Line: Waiting)
		Tipped,         // a tip on top of the price (Line: Tip; Amount is the tip)
		CreditRepaid,   // they paid back what they owed (Amount)
		Referred,       // they're sending a friend (Line: Referral; Friend is who)
		Remembered,     // a regular will remember this (TrustEvent, TrustChange): for the notebook, the story and debugging
		StoppedTexting, // their trust just fell below StopsOrderingBelowTrust: they won't text again unless it recovers (Line: StopsTexting)
		GotSick,        // a bag you sold them made them sick, and they text about it (Line: BadBatch; OrderId is tonight's order, now off, or 0)
		// Version 4.
		PreRollsSold,   // pre-rolls sold at the door on top of the order, which is still open (Count, and Amount for all of them)
		// Every version. New kinds go last.
		OfferedLess,    // you texted them a smaller bag (Package is that one, AskedPackage what they asked for, Amount its price)
		OfferAnswered,  // their answer, with the same numbers. Line OfferTakes: the order is now the smaller bag. OfferWaits: the order is off
		ExtraTurnedDown, // they won't pay for the extra in a fat bag (Line: NoExtra; Amount is what you asked). It's still in your hand
		PushSettled     // you answered a push by text and they're still coming (Amount is the price now; Line: HeldPays, MetInMiddle or GotDiscount)
	};

	struct FEvent
	{
		EEventType Type = EEventType::DayEnded;
		FMinute Minute = 0;
		int OrderId = 0;
		int Customer = -1; // index into FSetup::Customers
		int Package = -1;  // index into FSetup::PackageSizes
		int Bill = -1;     // index into FSetup::Bills
		FCents Amount = 0; // cash paid, the offer, or the bill
		FCents Asked = 0;  // on an order's own events: the price you agreed on, or 0 before your yes
		float Grams = 0.f; // the bag's true weight
		FMinute VisitMinute = 0;
		bool bFirstVisit = false;
		ELine Line = ELine::None;
		ELine BagLine = ELine::None;
		// Version 3.
		std::string MemoryLine;  // a DT_Barks situation to use instead of Line when it has a line for this speaker, such as OrderAfterLightBag
		ETrustEvent TrustEvent = ETrustEvent::None; // Remembered: what; on a line: the memory behind MemoryLine
		double TrustChange = 0.0; // Remembered: how much trust it cost or gained
		int Friend = -1;          // Referred: index into FSetup::Customers of the friend
		bool bOnCredit = false;   // OrderTexted and SaleCompleted: on credit (Amount is then owed, not paid)
		ETrustLevel TrustLevel = ETrustLevel::None; // on a customer's Line or MemoryLine: how they feel about you as they say it
		float MemoryDetail = 0.f; // beside MemoryLine: the memory's number (FMemory::Detail), such as the bag's grams or minutes waited
		// Version 4.
		int Count = 0;            // PreRollsSold: how many
		// On an order's own events: it was a "bring it" order, so it happened at their door,
		// not yours. Home heat and the hallway skip these.
		bool bAway = false;
		// HaggleStarted and SaleCompleted, where bDiscountTries is on: which kind of offer. HaggleStarted
		// only: the reason they give
		// (an index into FSetup::Haggle.Reasons, or -1). Whether it's true is never told.
		HaggleSim::EOpenOffer Offer = HaggleSim::EOpenOffer::None;
		int Reason = -1;
		// Haggling. bByText: this HaggleStarted, or this answer to it, was on the phone, right after your yes.
		bool bByText = false;
		// SaleCompleted: the bag didn't show it was thin, and they weighed it at home and found out.
		bool bFoundAtHome = false;
		// OfferedLess and OfferAnswered: the size they first asked for, an index into FSetup::PackageSizes.
		int AskedPackage = -1;
	};

	using FEvents = std::vector<FEvent>;

	enum class EOfferResult : std::uint8_t
	{
		NotAtDoor,   // no such order at the door right now: nothing changes
		BagTooLight, // the bag is closer to a smaller size than the one ordered, or its weight is a broken number: refused, nothing changes
		Sold,
		Haggling,    // they countered; answer with AnswerHaggle
		WalkedAway,
		AnswerFirst, // another customer is waiting on your answer to their offer: answer that first, nothing changes
		BagMoldy,    // the bag's Safety is under RefuseBelowSafety (mold or leaf spray): refused, nothing changes
		TurnedDownExtra, // you asked money for the extra and they said no: the bag stays yours and they're still at the door
		Agreed       // a push by text is answered and they're still coming. New answers go last
	};

	enum class EHaggleAnswer : std::uint8_t
	{
		Hold,
		MeetInMiddle,
		LetThemHaveIt // their price. Only where bDiscountTries is on
	};

	// What you ask for a bag that isn't the size they ordered, by your scale. Only where bDiscountTries is on.
	enum class EBagPrice : std::uint8_t
	{
		Agreed,  // the price you said yes at, whatever is in the bag
		ByWeight // that price for what the scale says is in it
	};

	enum class ESampleResult : std::uint8_t
	{
		Off,       // before version 3 nobody takes samples: nothing changes
		NotAtDoor, // nobody is at the door for this order: nothing changes
		TooSmall,  // lighter than SampleMinGrams, or its weight is a broken number: you keep it
		TooSoon,   // they have your last sample or remember it, or a bad one of yours is about to make them sick or did: you keep it
		Taken      // it's theirs, for nothing. They try it at home SampleAfterHours later
	};

	// Mistakes in the data that would break selling, in plain words. Empty when the setup is fine.
	// The ranges only catch typing mistakes, such as a visit hour after night falls; balance is
	// up to the data tables.
	std::vector<std::string> ValidateSetup(const FSetup& Setup);

	// A fresh run at StartMinute (normally WakeUpHour x 60 on day 1), with the starting
	// cash and price, and the day's orders planned. Seed starts the random stream.
	FEconomy NewEconomy(const FSetup& Setup, FMinute StartMinute, std::uint64_t Seed, FEvents& OutEvents);

	// Runs the economy forward to Minute: texts, knocks, customers giving up, paydays,
	// bills and the end of each day, in order. Once evicted, only the clock moves.
	void AdvanceTo(FEconomy& Economy, const FSetup& Setup, FMinute Minute, FEvents& OutEvents);

	// Sets your price per gram, clamped to the rules' limits. Returns the price set. It counts from
	// your next yes: an order you've already said yes to keeps the price it had then.
	FCents SetPricePerGram(FEconomy& Economy, const FSetup& Setup, FCents PricePerGram);

	// Sends today's next planned order text now instead of at its hour, for a player who comes
	// back after a real day away (the browser game). It moves a text that was coming anyway and
	// never makes one, so nobody buys more for it. The knock keeps its hour. Returns false when
	// no text is planned for the rest of today.
	bool TextAhead(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents);

	// Whether this regular has written before, still would today and has no order open, so they
	// might just say hello.
	bool KeepsInTouch(const FEconomy& Economy, const FSetup& Setup, int Customer);

	// Accepts or declines a texted order. A yes fixes its price: your price per gram now, times the
	// size they asked for. Returns false if there is no such order waiting.
	bool AnswerOrder(FEconomy& Economy, const FSetup& Setup, int OrderId, bool bAccept, FEvents& OutEvents);

	// Texts back a smaller bag than they asked for (Economy/OfferLess.h has the rules). Package is one of
	// the sizes OfferLessSim::SizesToOffer gives for SpareGrams, the bud you hold that isn't promised to
	// anybody. ReplyMinutes is how long they take to answer (DT_PhoneContacts); never past their knock.
	// The answer comes out of AdvanceTo as OfferAnswered, or right here when it can't wait. One offer an
	// order. Returns false, and changes nothing, where the switch is off, the order isn't waiting for your
	// answer, or the size isn't one to offer.
	bool OfferLess(FEconomy& Economy, const FSetup& Setup, int OrderId, int Package, float SpareGrams, int ReplyMinutes, FEvents& OutEvents);

	// What the seller's Charm does at the door (SkillSim::CharmFor). All 0, as in version one,
	// is a seller with no such skill.
	struct FCharm
	{
		float BetterPriceShare = 0.f; // meeting in the middle ends this share higher, never above your price
		float ReferralBonus = 0.f;    // regulars send friends this much more often (version 3)
	};

	// Opens the door to the customer knocking for this order. From here on they know you're in: if they
	// leave, it isn't because nobody answered. Version 3 remembers whether you came on time. Offering a
	// bag answers the door by itself, if this wasn't called first. Returns false, changing nothing, if
	// nobody is knocking for this order or the door was already answered.
	bool AnswerDoor(FEconomy& Economy, const FSetup& Setup, int OrderId, FEvents& OutEvents);

	// Hands a bag through the chain to the customer at the door for this order.
	// Where bDiscountTries is on and the scale says the bag is off, you pick the price (Price). Asking
	// for the extra in a fat bag, they can turn it down: TurnedDownExtra, and you hand it over at the
	// agreed price or go and fill another.
	// Who has the bag afterwards: on Sold it's theirs; on NotAtDoor, BagTooLight, BagMoldy, AnswerFirst,
	// TurnedDownExtra and WalkedAway it never left your hands. On Haggling it is on the order (FOrder::Bag) while they wait for your
	// answer: whoever handed it over keeps it out of the player's hands until the order ends, so it
	// can't be shown to a second customer meanwhile, and no other bag is taken for this order. The
	// order then ends with exactly one event that carries its id: SaleCompleted (the bag is theirs),
	// or WalkedAway or VisitorLeft (they went without it: the bag goes back to the player). Getting
	// sick never ends a visit, and an eviction ends the run with the order still open.
	EOfferResult OfferBag(FEconomy& Economy, const FSetup& Setup, int OrderId, const FBag& Bag, FEvents& OutEvents,
		const FCharm& Charm = FCharm(), EBagPrice Price = EBagPrice::Agreed);

	// The price being argued over for this order: what you agreed, or that for what the bag on it holds
	// when you're asking by weight.
	FELONIOUSSIM_API FCents PriceAsked(const FSetup& Setup, const FOrder& Order);

	// What this regular pays for the size they ordered without a word, for bud worth what's in this
	// bag. Ask it before the bag changes hands, which moves their trust. 0 for no such order.
	FCents PaysWithoutAWord(const FEconomy& Economy, const FSetup& Setup, int OrderId, const FBag& Bag);

	// Answers a counter-offer: hold your price (they may walk), meet in the middle or let them have it
	// (they pay). A last offer and a bag that shows it's thin have no middle, so that's their price too.
	// Where bDiscountTries is on, no answer by the time they'd leave is holding: the order can then end
	// with SaleCompleted or WalkedAway out of AdvanceTo.
	// The same call answers a push by text (an order that is PushedByText): meeting in the middle or
	// letting them have it changes the price you agreed (Agreed); holding, they come at it (Agreed) or
	// call it off (WalkedAway). No answer by the hour they come is holding.
	EOfferResult AnswerHaggle(FEconomy& Economy, const FSetup& Setup, int OrderId, EHaggleAnswer Answer, FEvents& OutEvents,
		const FCharm& Charm = FCharm());

	// Version 3: hands a free sample to the customer at the door for this order, before or while they
	// decide about the bag they came for (the order stays open). The caller takes the sample away from
	// the player only when it was Taken. Nobody says anything there and then: they try it at home, off
	// screen, and a Remembered event tells you what they made of it, LikedSample if it was at least as
	// good as the last bag they bought. While they remember one they liked, they're more likely to send
	// a friend (WordOfMouth in DT_TrustEvents). One that isn't safe makes them sick, like a bag would.
	// The undercover buyer takes as many as you like and never tries one, which is one of his tells.
	ESampleResult GiveSample(FEconomy& Economy, const FSetup& Setup, int OrderId, const FBag& Sample, FEvents& OutEvents);

	// Closes the door on a customer without selling. Returns false if nobody is there for this order.
	bool SendAway(FEconomy& Economy, const FSetup& Setup, int OrderId, FEvents& OutEvents);

	// A price for a bag: per gram times grams, in whole dollars, as cash changes hands.
	// Grams that aren't a real number, or a price too big for any jar, give 0.
	FCents BagPrice(FCents PricePerGram, float Grams);

	// What a bag of this size of Good bud goes for, to set beside yours. StreetPriceUSD, except where
	// regulars order bigger bags: a size with a share then goes at that share of the starting price a
	// gram, which is what a regular pays for it. StreetShare is that share, 1 for every other size.
	float StreetShare(const FSetup& Setup, int Package);
	FCents StreetBagPrice(const FSetup& Setup, int Package);

	// The share of the usual price a gram this size goes at for this customer on this day: 1, except for a
	// bag above their usual size once regulars order bigger bags (Economy/BiggerBags.h). It counts for your
	// price and for theirs, so the phone keeps its one price a gram.
	float PriceShareFor(const FSetup& Setup, int Customer, int Package, int Day);

	// Your price for a bag of this size to this customer today, in whole dollars. 0 when there's no such size.
	FCents AskingPriceFor(const FEconomy& Economy, const FSetup& Setup, int Customer, int Package);

	// What the customer of this order has left once this week's bags are paid for: too little for another.
	// An extra sold for it doesn't cost you a bag, unless this bag's bud or their trust makes the next one
	// dearer than the last. What they owe you still comes off it.
	FCents MoneyToSpare(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order);

	// The selling side of a "bring it" order. Call these through Road/RoadSales.h, which
	// keeps the road's delivery in step. Each returns false, changing nothing, when the
	// order isn't in the state it needs.
	// Accepts a text, to be brought to them; they give up at GiveUpMinute.
	bool AcceptToBring(FEconomy& Economy, const FSetup& Setup, int OrderId, FMinute GiveUpMinute, FEvents& OutEvents);
	// You're at their door. From here OfferBag, haggling and SendAway work as at yours.
	// MinutesLate: how long after their window closed, 0 for on time.
	bool ArrivedAtTheirs(FEconomy& Economy, const FSetup& Setup, int OrderId, FMinute MinutesLate, FEvents& OutEvents);
	// You text that you aren't coming. bTheyWereWaiting: their window had opened.
	bool CallOffBringing(FEconomy& Economy, const FSetup& Setup, int OrderId, bool bTheyWereWaiting, FEvents& OutEvents);

	// The bag to offer for a sealed bag the server holds: what is really in it, and the grade
	// score and safety it was sealed with, never what the scale showed or what a player's game says.
	// The handover always goes through this, so a client can't sell a gram as an eighth.
	FELONIOUSSIM_API FBag BagForSale(const CraftSim::FBag& Sealed);

	// Whether an offer made for one of these bags still holds for the other: the same in everything a price goes by.
	FELONIOUSSIM_API bool SameBag(const FBag& One, const FBag& Other);

	// What the smallest bag anybody orders here should weigh, and the lightest bag they'd still take
	// for it. Buds that don't fill the first, and a bag under the second, are leftovers. 0 without customers.
	float SmallestOrderGrams(const FSetup& Setup);
	float LightestBagTaken(const FSetup& Setup);

	// What this bag is worth to a regular, as a multiplier on what they pay for their usual.
	// By grade, unless the rules say the price follows the score: then it moves in a straight
	// line between the points of DT_GradePrices, and stays level beyond the first and last.
	float QualityPriceScale(const FSetup& Setup, const FBag& Bag);

	// Whether the counter-offer on this order is their only one: the price asked is over what
	// this bud is worth to them, so meeting them takes their price and holding loses the sale.
	bool IsFinalOffer(const FEconomy& Economy, const FSetup& Setup, int OrderId);

	// Dollars (from a data table or the phone) to whole cents, to the nearest cent. Returns
	// false, and leaves OutCents alone, for a number that isn't real or is above MaxDollars.
	bool DollarsToCents(double Dollars, FCents& OutCents);

	// The open order with this id, or null.
	FELONIOUSSIM_API const FOrder* FindOrder(const FEconomy& Economy, int OrderId);

	// Who is at the door right now, knocking or haggling, first come first: for each of them the
	// VisitorArrived event of their knock, the same in every field as when it was sent. The event
	// itself comes only once, so this is how a hallway knows who stands there after a save is
	// loaded, or whenever else it starts late. It works everything out from what is saved, changes
	// nothing and rolls no dice. Three things it may not know any more, all harmless: a save
	// from before knocks were counted in minutes gives the visit's minute, and a regular whose
	// memories were full may have dropped the one they brought up, and then says the usual hello.
	// And if their trust hit 0 or 100 while they stood there (only a story or a debug command can do
	// that), they may seem in a better or worse mood than when they knocked.
	// Somebody you brought an order to is at their own door, so they aren't in it.
	FELONIOUSSIM_API FEvents VisitorsAtDoor(const FEconomy& Economy, const FSetup& Setup);

	// Version 3: tells a regular about something another system saw. Does nothing while
	// memory is off. Returns the trust change. (A bag that isn't safe needs no help: whoever
	// buys it gets sick and remembers SoldBadBatch by itself.)
	double RecordTrustEvent(FEconomy& Economy, const FSetup& Setup, int Customer, ETrustEvent Event, float Detail, FEvents& OutEvents);

	// Version 3: how this regular feels about you right now (see ETrustLevel). None while
	// memory is off, and for anyone who isn't a customer.
	ETrustLevel TrustLevelOf(const FEconomy& Economy, const FSetup& Setup, int Customer);

	// Version 3: their friend (the customer whose ReferredBy they are) is introduced now, as
	// if the referral roll had come up, for a story scene that brings the friend in. A
	// Referred event with no line goes into OutEvents (the scene has its own words). The
	// friend's first text still comes from a later day. Returns false, changing nothing,
	// while memory is off, for a customer with no ReferredBy, or one already introduced.
	bool IntroduceFriend(FEconomy& Economy, const FSetup& Setup, int Friend, FEvents& OutEvents);

	// Version 3: a regular starts buying from somebody else, or comes back. While they're
	// elsewhere they plan no orders and a text that was still to come isn't sent; an order
	// you've already heard about goes on. Returns false, changing nothing, while memory is
	// off, for anyone who isn't a customer, or when that is how it was already.
	bool SetElsewhere(FEconomy& Economy, const FSetup& Setup, int Customer, bool bElsewhere);

	// The day a bill is first due for somebody who starts on Today with that bill not on the books yet: its
	// FirstDueDay, or once that is today or past, the next of its days after today. So nobody loses their home on
	// their first night over a bill they never heard of.
	int FirstDueDayAfter(const FBill& Bill, int Today);

	// Days until a bill is due: 0 on the day itself. -1 for no such bill.
	int DaysUntilDue(const FEconomy& Economy, int Bill);

	// Clock helpers. Day 1 starts at minute 0.
	int DayOf(FMinute Minute);
	int HourOf(FMinute Minute);
	FMinute StartOfDay(int Day);
	EWeekday WeekdayOf(const FRules& Rules, int Day);
}
