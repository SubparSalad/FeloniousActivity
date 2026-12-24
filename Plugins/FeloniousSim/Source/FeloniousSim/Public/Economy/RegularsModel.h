// Regulars who remember: each regular's trust in you and a short list of
// specific things you did (a light bag, a late answer at the door, credit when
// they were short), how those memories fade, and how they color what the regular
// says. Demo version three, whose test is "a regular acts differently on day 5
// because of day 2" (docs/demo/one-room-demo.md).
//
// This file holds the memory itself: plain C++ with no Unreal headers, like the
// plant and selling models, so the automated tests run weeks of it in
// milliseconds. The selling model (EconomyModel.h) keeps one FRegular per
// regular, calls these functions when something worth remembering happens, and
// reads trust back when it decides how often a regular texts, what they pay,
// whether they tip, ask for credit or send a friend.
//
// Every balance number arrives through FTrust, which the game fills from
// DT_TrustRules (one row) and DT_TrustEvents (one row per thing you can do).
// Both tables' rows are demo version 3, so before version three nothing loads,
// FTrust::bEnabled stays false, and the selling model plays exactly as it did.

#pragma once

#include "Growing/PlantModel.h"

#include <cstdint>
#include <string>
#include <vector>

namespace EconomySim
{
	using FCents = std::int64_t;  // the same units as the selling model
	using FMinute = std::int64_t;

	// The things a regular can remember, one per row of DT_TrustEvents, by row name.
	// Saves store the row name, never this number, so the list can grow in any order.
	enum class ETrustEvent : std::uint8_t
	{
		FairWeight,      // the bag weighed what was asked
		LightBag,        // short by more than their tolerance
		HeavyBag,        // over by more than their tolerance: a little extra
		OnTime,          // you opened the door soon after the knock
		Late,            // you left them knocking a while, then opened
		MissedMeeting,   // nobody opened; they gave up
		BetterThanUsual, // a better grade than they got from you last time
		WorseThanUsual,  // a worse grade than last time
		PriceBelowUsual, // they paid less per gram than last time
		PriceAboveUsual, // they paid more per gram than last time
		GaveCredit,      // you let them pay later
		RefusedCredit,   // you said no to credit
		SoldBadBatch,    // product that made them sick (SickBelowSafety)
		SlowReply,       // you answered their text long after it came
		NoReply,         // you never answered their text
		SentAway,        // you closed the door on them without selling, or left them standing there until they went
		LikedSample,     // they tried a free sample and it was at least as good as their last bag
		DislikedSample,  // they tried a free sample and it was worse than their last bag
		BroughtLate,     // "bring it" (Road/RoadSales.h): you came after their window closed
		NeverBrought,    // "bring it": they waited at home and you never came
		LeftTheirDoor,   // "bring it": you came, and left without selling
		None             // no event: also the number of events
	};

	inline constexpr int TrustEventCount = static_cast<int>(ETrustEvent::None);

	// The row name in DT_TrustEvents, such as "LightBag". "None" for ETrustEvent::None.
	const char* TrustEventName(ETrustEvent Event);

	// The event with this row name. False if the model knows no such event.
	bool FindTrustEvent(const std::string& Name, ETrustEvent& OutEvent);

	// One row of DT_TrustEvents.
	struct FTrustEventRule
	{
		bool bLoaded = false;         // false: its row isn't in this demo version, so it does nothing
		float TrustChange = 0.f;      // points added to trust (0 to 100); negative takes trust away
		float WordOfMouth = 0.f;      // -1 to 1: added to their weekly chance of sending a friend while it's remembered
		float HalfLifeDays = 1.f;     // in-game days for the memory to fade to half as vivid
		std::string OrderLine;        // DT_Barks situation for their order texts while it's vivid, or empty
		std::string DoorLine;         // DT_Barks situation for their hello at the door while it's vivid, or empty
	};

	// The one row of DT_TrustRules: how memory works, and how trust changes what regulars do.
	// Every "AtZeroTrust" and "AtFullTrust" number is a multiplier on a column of the
	// regular's DT_Customers row: 1 at their StartingTrust, this at trust 0 or 100,
	// in a straight line between. So at their starting trust a regular behaves exactly
	// as their row says.
	struct FTrustRules
	{
		int MaxMemories = 0;              // memories each regular keeps; when full, the faintest goes
		float ForgetBelow = 0.f;          // a memory fainter than this (in trust points) is forgotten
		float LineMinStrength = 0.f;      // a memory at least this vivid colors their lines
		int LineCooldownDays = 0;         // the same memory is mentioned on the phone, or at the door, at most once in this many days
		int OnTimeMinutes = 0;            // open the door within this many minutes of the knock and you're on time
		int WaitingTextMinutes = 0;       // left knocking this long, they text that they're outside
		int ReplyWithinMinutes = 0;       // answer an order text later than this and it's a slow reply
		float OrdersAtZeroTrust = 1.f;    // multiplies OrdersPerWeek
		float OrdersAtFullTrust = 1.f;
		float StopsOrderingBelowTrust = 0.f; // below this they stop texting you
		float PayAtZeroTrust = 1.f;       // multiplies PaysPerGramUSD and HaggleLimitPerGramUSD
		float PayAtFullTrust = 1.f;
		float WalkAwayAtZeroTrust = 1.f;  // multiplies WalkAwayChanceAtLimit
		float WalkAwayAtFullTrust = 1.f;
		float TipFromTrust = 100.f;       // they start tipping at this trust...
		float TipChanceAtFullTrust = 0.f; // ...with a chance per sale rising in a straight line to this at 100
		float TipPercent = 0.f;           // a tip is this percent of the bag's price, in whole dollars, at least $1
		float ReferralFromTrust = 100.f;  // they only send a friend at this trust or above
		float ReferralAtFullTrust = 1.f;  // multiplies ReferralChancePerWeek (0 at trust 0)
		float ReferralTrustShare = 0.f;   // 0 to 1: the share of the referrer's trust gained or lost that the friend starts with
		float CreditFromTrust = 100.f;    // they only ask for credit at this trust or above
		float WaryBelowStart = 100.f;     // their lines turn wary this far below their StartingTrust...
		float LoyalAboveStart = 100.f;    // ...and loyal this far above it (100: never)
		float SickBelowSafety = 0.f;      // a bag with a Safety score below this makes whoever buys it sick (0: never)...
		int SickAfterHours = 0;           // ...this many hours after the sale. They text about it...
		int SickDays = 0;                 // ...and order nothing until this many days later
		float SampleMinGrams = 0.f;       // a free sample lighter than this isn't enough to try: they won't take it
		int SampleAfterHours = 0;         // game hours after you hand over a sample that they try it at home and make up their mind
	};

	// How a regular feels about you, for their lines: Wary well below the trust they
	// started with, Loyal well above it, None in between (their usual lines). The game
	// looks for DT_Barks situation "<Situation>_Wary" or "<Situation>_Loyal" first.
	enum class ETrustLevel : std::uint8_t
	{
		None,
		Wary,
		Loyal
	};

	// "Wary", "Loyal", or "" for None.
	const char* TrustLevelName(ETrustLevel Level);

	// A memory's Detail in the units a line would say it in: grams of the bag for
	// FairWeight, LightBag and HeavyBag; minutes waited for OnTime, Late and
	// MissedMeeting, minutes past their window for BroughtLate, minutes since it opened for
	// NeverBrought, and minutes to reply for SlowReply; dollars per gram for
	// PriceBelowUsual and PriceAboveUsual; dollars owed for GaveCredit; the grade's
	// number for BetterThanUsual, WorseThanUsual, LikedSample and DislikedSample. 0 for the others, and for
	// anything that isn't a real number.
	double MemoryDetailInPlainUnits(ETrustEvent Event, float Detail);

	// Everything memory reads from the data tables. Off unless DT_TrustRules has a row for this demo version.
	struct FTrust
	{
		bool bEnabled = false;
		FTrustRules Rules;
		FTrustEventRule Events[TrustEventCount];

		const FTrustEventRule& Rule(ETrustEvent Event) const;
	};

	// One thing a regular remembers.
	struct FMemory
	{
		ETrustEvent Event = ETrustEvent::None;
		FMinute Minute = 0;       // when it happened
		double Strength = 0.0;    // how vivid it was then, in trust points; it fades from here
		float Detail = 0.f;       // what it was about: the bag's grams, minutes kept waiting, price per gram paid
		int LastSaidInTextDay = 0; // the day a text last mentioned it (0: never)
		int LastSaidAtDoorDay = 0; // the day a hello at the door last mentioned it (0: never)
	};

	// What a regular knows about you. Kept for every regular from the start, used only when memory is on.
	struct FRegular
	{
		double Trust = 0.0;              // 0 to 100; starts at their row's StartingTrust
		std::vector<FMemory> Memories;   // oldest first, at most MaxMemories
		bool bHasBought = false;         // they've bought from you before (so "usual" means something)
		double LastPaidPerGram = 0.0;    // cents per gram they paid last time
		PlantSim::EGrade LastGrade = PlantSim::EGrade::Good; // the grade of their last bag
		FCents Owed = 0;                 // what they owe you for bags on credit
		bool bAskedCreditThisWeek = false; // they ask for credit at most once between paydays
		bool bIntroduced = true;         // false for a friend nobody has sent yet
		int IntroducedDay = 0;           // a sent friend's first text comes on this day or later
		FMinute SickMinute = 0;          // when a bag you sold them is going to make them sick (0: none will)
		int WellDay = 0;                 // they got sick: no orders before this day
		FMinute SampleMinute = 0;        // when they'll try the free sample they took home (0: they have none)
		PlantSim::EGrade SampleGrade = PlantSim::EGrade::Good; // the grade of that sample
		bool bElsewhere = false;         // they buy from somebody else for now, such as a rival crew: no texts until they're back (SetElsewhere)
	};

	// How vivid a memory is now: Strength halving every HalfLifeDays.
	double MemoryStrength(const FTrust& Trust, const FMemory& Memory, FMinute Now);

	// Adds a memory and changes trust by the event's TrustChange. A full diary loses its
	// faintest memory first. Returns the trust change (0 if the event isn't loaded).
	double Remember(FRegular& Regular, const FTrust& Trust, ETrustEvent Event, FMinute Now, float Detail);

	// Drops memories fainter than ForgetBelow.
	void ForgetFaded(FRegular& Regular, const FTrust& Trust, FMinute Now);

	// The memory that colors a line now: the most vivid one whose event has a line for this
	// channel, at least LineMinStrength, not mentioned on this channel in the last
	// LineCooldownDays. Credit they were given only comes up while they still owe it.
	// Null for none: then the usual line plays.
	FMemory* LineMemory(FRegular& Regular, const FTrust& Trust, FMinute Now, bool bAtDoor);

	// The most vivid memory of any kind, or null. For the debug view and the notebook.
	const FMemory* StrongestMemory(const FRegular& Regular, const FTrust& Trust, FMinute Now);

	// The sum of WordOfMouth over what they remember, each weighted by how vivid it still is.
	double WordOfMouth(const FRegular& Regular, const FTrust& Trust, FMinute Now);

	// 1 at Starting trust, AtZero at trust 0, AtFull at trust 100, in straight lines between.
	double TrustScale(double Trust, double Starting, double AtZero, double AtFull);

	// Mistakes in the trust data, in plain words. Empty when it's fine or memory is off.
	std::vector<std::string> ValidateTrust(const FTrust& Trust);
}
