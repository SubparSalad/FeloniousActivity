// Where the selling model (EconomyModel.cpp) asks the regulars' memory
// (RegularsModel.cpp) what to do. Private to the plugin: only those two files and
// PreRolls.cpp include it.
//
// Every function here gives version one's answer while memory is off
// (FSetup::Trust.bEnabled false): a scale of 1, "yes, they text", no line, no
// event, and no random number drawn. That is what keeps versions 1 and 2 playing
// exactly as before, and RegularsModelTests.cpp checks it.

#pragma once

#include "Economy/EconomyModel.h"

#include <cstdint>

namespace EconomySim::Regulars
{
	// NewEconomy: every regular's starting trust, who is waiting to be sent by a friend,
	// and the regulars' own random stream.
	void Start(FEconomy& Economy, const FSetup& Setup, std::uint64_t Seed);

	// What OrdersPerWeek is multiplied by, from their trust. 1 while memory is off.
	double OrderRateScale(const FEconomy& Economy, const FSetup& Setup, int Customer);

	// False if this regular won't text today: trust too low, sick, buying elsewhere, or a friend nobody has sent yet.
	bool WillText(const FEconomy& Economy, const FSetup& Setup, int Customer, int Day);

	// Their budget can't cover their usual bag: do they ask to pay later? Draws a random number when it could.
	bool AsksForCredit(FEconomy& Economy, const FSetup& Setup, int Customer);

	// What their usual price and haggle limit (Pay) and walk-out chance (WalkAway) are multiplied by.
	void PriceScales(const FEconomy& Economy, const FSetup& Setup, int Customer, double& OutPay, double& OutWalkAway);

	// When an at-the-door customer's next step comes: the waiting text while nobody has opened, or else leaving.
	FMinute NextDoorMinute(const FSetup& Setup, const FOrder& Order);

	// True if the waiting text is due now for this customer at the door.
	bool WaitingTextDue(const FEconomy& Economy, const FSetup& Setup, const FOrder& Order);

	// The order text just went into OutEvents: a credit ask's line, or a memory's line.
	void OnOrderTexted(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents);

	// The knock just went into OutEvents: remember when it started, and pick a memory's line.
	void OnKnock(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents);

	// Somebody who is still at the door, as they knocked: what they brought up, and how they felt
	// about you then. Knock has their customer and the minute they came. Changes nothing else.
	void RecallKnock(const FEconomy& Economy, const FSetup& Setup, FEvent& Knock);

	// Sends the "I'm outside" text.
	void SendWaitingText(FEconomy& Economy, const FSetup& Setup, FOrder& Order, FEvents& OutEvents);

	// Their text went unanswered until it expired.
	void OnNoReply(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents);

	// They gave up knocking; the VisitorLeft event just went into OutEvents.
	void OnGaveUp(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents);

	// A "bring it" order: you reached their door, MinutesLate after their window closed (0: on time).
	void OnBroughtIt(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FMinute MinutesLate, FEvents& OutEvents);

	// A "bring it" order you never brought, though they were waiting.
	void OnNeverBrought(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents);

	// You answered their text. For a decline, the OrderDeclined event just went into OutEvents.
	void OnAnswered(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, bool bAccept, FEvents& OutEvents);

	// You just opened the door to them, once per visit: on time or late.
	void OnDoorAnswered(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents);

	// You closed the door on them without selling, or left them standing there until they went.
	void OnSentAway(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FEvents& OutEvents);

	// The sale just went into OutEvents (cash or credit already counted): what they remember
	// about the bag, the price and the favor, then repayment, a tip and a friend. A bag that
	// isn't safe also sets the hour it makes them sick; nobody can tell yet. WantUsed is the share of
	// their want this bag filled: 1, or less for a smaller bag than they asked for. ReferralBonus
	// is the seller's Charm: friends come this much more often, 0 for no such skill.
	void OnSale(FEconomy& Economy, const FSetup& Setup, const FOrder& Order, FCents Price, double WantUsed, float ReferralBonus, FEvents& OutEvents);

	// They took home something with this Safety score: a bag, pre-rolls or a free sample. If it isn't safe and they're going
	// to use it, it sets the hour it makes them sick. A second one doesn't start the wait again.
	void OnProductSold(FEconomy& Economy, const FSetup& Setup, int Customer, float Safety);

	// They take a free sample home, to try SampleAfterHours from now; one that isn't safe makes them sick
	// instead. False, changing nothing, while they have or remember the last one. The undercover buyer
	// always takes it and never tries it.
	bool TakeSample(FEconomy& Economy, const FSetup& Setup, int Customer, const FBag& Sample);

	// Everyone who has tried their free sample by now remembers whether they liked it: at least as good
	// as the last bag they bought, or the first they've had from you.
	void TrySamples(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents);

	// The next minute after now that something happens to somebody at home: a bag makes them sick, or they
	// try a sample. Otherwise if that comes first or nothing will.
	FMinute NextHomeMinute(const FEconomy& Economy, FMinute Otherwise);

	// Everyone whose bag has caught up with them by now: they text that they're sick, tonight's
	// order is off, and they remember it. Somebody standing at the door finishes the visit first.
	void GetSick(FEconomy& Economy, const FSetup& Setup, FEvents& OutEvents);

	// Midnight, after the day's summary: a new week of credit asks on payday, and faded memories go.
	void OnNewDay(FEconomy& Economy, const FSetup& Setup, int NewDay);

	// Puts the regular's trust level on an event that carries a line for them, as they say it.
	// Changes nothing while memory is off.
	void StampLevel(const FEconomy& Economy, const FSetup& Setup, FEvent& Event);

	// Mistakes in the memory data. Empty while memory is off.
	std::vector<std::string> Validate(const FSetup& Setup);
}
