// What getting caught takes from the player, done to the systems that hold it: the
// percentages of DT_CaughtCarryover (Progression/Carryover.h does the sums) applied to the
// jar, the bags, the bank, the regulars and the crew. On the server, like the rest.
//
// Three things can happen, and they stack:
//   1. A search of the home (SearchHome). It takes what it finds, and what it finds goes in
//      the case file: the FSearch it fills in is ready for CaseSim::ResolveSearch. What's
//      hidden under the floor is only found if the searcher finds the floor.
//   2. The arrest, and any stay inside (TakeFor), from the Takes event of the custody code.
//      Bail and then Jail only takes what Jail takes beyond Bail.
//   3. A stay inside (WhileAway): the regulars hold off, and rent doesn't run up. It's one
//      week's rent however long you were gone, and there are days to earn it in.
// Follow does 2 and 3, and the rest of what an event of the custody code means for the other
// systems. Hand it every event.
//
// The regulars an arrest scares off come back one at a time (RegularBackDays), so a second
// arrest costs as much as the first and still leaves somebody to sell to.
//
// Skills and the secure stash are never in it: ValidateCarryover refuses a table that takes
// them. Rooms, cars, contacts, standing and turf have no model here yet, so the game reads
// their share from ShareLeft.
//
// It also holds the player's purse, for bail, lawyers and fines: the jar first, then the
// stash, then the bank.

#pragma once

#include "Crafting/CraftModel.h"
#include "Crew/CrewModel.h"
#include "Custody/CustodyModel.h"
#include "Economy/CashBricks.h"
#include "Economy/EconomyModel.h"
#include "Fronts/FrontModel.h"
#include "Laundering/LaunderingModel.h"
#include "Progression/Carryover.h"
#include "Property/PropertyModel.h"
#include "Storage/StashModel.h"

#include <cstdint>
#include <vector>

namespace CustodySim
{
	// Everything of the player's that this code can touch. Leave out (null) what this stage of
	// the game hasn't got. The economy and its setup are always there.
	struct FHoldings
	{
		EconomySim::FEconomy* Economy = nullptr;
		const EconomySim::FSetup* Setup = nullptr;
		CashSim::FBricks* JarBricks = nullptr;       // the banded part of the jar
		std::vector<CraftSim::FBag>* Bags = nullptr; // sealed bags at home, not in the stash, and not a bag a haggling customer holds (the order has that one)
		StashSim::FStash* Stash = nullptr;
		const StashSim::FData* StashData = nullptr;
		LaunderingSim::FMoney* Money = nullptr;
		const LaunderingSim::FSetup* MoneySetup = nullptr;
		CrewSim::FCrew* Crew = nullptr;
		const CrewSim::FData* CrewData = nullptr;
		PropertySim::FProperty* Property = nullptr;  // places rented and owned past the studio
		const PropertySim::FData* PropertyData = nullptr;
		FrontSim::FFronts* Fronts = nullptr;         // the businesses you run
		const FrontSim::FData* FrontData = nullptr;
		// Somebody who plays here was not arrested: the customer they're serving and today's orders that were
		// already texted stay, and those customers aren't scared off. An assumption the developer can reverse.
		bool bSomebodyStillHome = false;
	};

	// What went, for the property sheet and the end-of-day screen.
	struct FLost
	{
		FCents JarCash = 0;
		FCents StashCash = 0;
		FCents CleanMoney = 0;
		int Bags = 0;
		float Grams = 0.f;      // what was really in them
		int Regulars = 0;       // who won't text any more
		int Crew = 0;
		bool bFoundStash = false;
	};

	// What the other systems have to say about it, to go with their own events.
	struct FHeard
	{
		EconomySim::FEvents Economy; // StoppedTexting, for each regular who's gone
		CrewSim::FEvents Crew;
		PropertySim::FEvents Property; // PlaceLost, for each lease a prison sentence ends
		FrontSim::FEvents Fronts;      // VisitPutOff, when he was due while you're away
	};

	// The share of a holding still left once To applies, from 0 to 1, when From already has:
	// None if nothing has. 1 when there is nothing more to take.
	double ShareLeft(const SkillSim::FCarryover& Carryover, SkillSim::EHolding Holding, CaseSim::ECaught From, CaseSim::ECaught To);

	// A search of the home. Search comes in with what the game knows (the place, the officer's
	// reason, whether there's a grow, a scale and a phone to find) and goes out with the
	// product and the cash that were really found. Minute is now, because a stash that was just
	// built is easier to find. Random is the search's own stream.
	FLost SearchHome(const FHoldings& Has, const FData& Data, const SkillSim::FCarryover& Carryover, CaseSim::FSearch& Search, FMinute Minute, CraftSim::FRandom& Random, FHeard& OutHeard);

	// What an arrest or a stay inside takes: From and To of a Takes event.
	FLost TakeFor(const FHoldings& Has, const FData& Data, const SkillSim::FCarryover& Carryover, CaseSim::ECaught From, CaseSim::ECaught To, FHeard& OutHeard);

	// The landlord was the one call: this bill (the rent's place in the setup) waits a few more days,
	// and a late one is forgiven. Once, after MakeCall. Returns how many days, 0 if somebody else was called.
	// If the player goes inside after all, WhileAway counts the days from the one they come home.
	int RentWaits(const FHoldings& Has, const FCustody& Custody, const FData& Data, int Bill);

	// The player won't be home before HomeDay. Call it when they go inside, with the day the
	// events said, and again if a sentence makes it longer. In co-op, where the world never
	// jumps, that is today. Everybody has heard, so nobody knocks at an empty room: open orders
	// are off and nobody texts before that day. Once for each time they go in. With somebody still
	// home (bSomebodyStillHome) the customer at the door and today's orders already texted stay.
	void WhileAway(const FHoldings& Has, const FCustody& Custody, const FData& Data, int HomeDay, int RentBill);

	// The bills only: home on HomeDay, with the days of grace after it, and what was late is one
	// week's rent. An arrest does this too, or rent that was late already would end the run in a cell.
	void BillsWait(const FHoldings& Has, const FCustody& Custody, const FData& Data, int HomeDay, int RentBill);

	// Home before the day WhileAway was given: the regulars hear about it.
	void HomeEarly(const FHoldings& Has, int Expected);

	// One event of the custody code, done to everything the player has. RentBill is the rent's place
	// in the setup. Returns what it took, if anything. Landlords and the bank wait like the rent does:
	// a date on a letter never runs out in a cell. Before CameHome, bring the places up to today first.
	FLost Follow(const FHoldings& Has, const FCustody& Custody, const FData& Data, const SkillSim::FCarryover& Carryover, const FEvent& Event,
		int RentBill, FHeard& OutHeard);

	// All the money the player can put down today, and a payment out of it (or money coming
	// back, which goes in the jar). A lawyer, a court and a bail agent report big cash
	// payments, and those signals go to the case file like any other.
	FCents PurseOf(const FHoldings& Has);
	bool PayFrom(const FHoldings& Has, FCents Amount, LaunderingSim::FSignals& OutSignals);
	void PutBack(const FHoldings& Has, FCents Amount);

	// The custody code works on one sum. Hand it the purse, then settle up with what it left:
	//   FCents Purse = PurseOf(Has);
	//   PayFine(Custody, Amount, Purse, Events);
	//   Settle(Has, Custody, Purse, Signals);
	// Settle before Follow, when one call did both. Bail that was paid from the bank goes back there,
	// and a late part that was collected comes from the bank first and the jar last.
	void Settle(const FHoldings& Has, FCustody& Custody, FCents Purse, LaunderingSim::FSignals& OutSignals);

	// ChooseRoute with the player's own purse, settled, and a note of how much of it was clean.
	// A friend's or the crew's money goes through ChooseRoute itself.
	EResult PayWayOut(const FHoldings& Has, FCustody& Custody, const FFile& File, const FData& Data, int Route, const FHelpers& Helpers,
		FEvents& OutEvents, LaunderingSim::FSignals& OutSignals);
}
