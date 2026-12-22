// Joins the first rival crew to the rest of the street: what your customers' visits do to
// your name, which regulars stop texting, and the inspection a word with the landlord
// brings.
//
// Nothing here decides anything. It turns the selling model's events into what the rival
// model wants to hear, and the rival model's events into what the selling and heat models
// can do. How the game uses it, on the server, every time the clock moves:
//   1. The selling model plays (AdvanceTo, and the calls for the player's answers).
//   2. HearSales with its events, before the rivals' clock passes them.
//   3. AdvanceTo for the rivals, with LookAround.
//   4. TellRegulars and TellLandlord with the rivals' events, from step 3 and from step 2.
// A delivery needs nothing extra: whether you were late reaches the regulars' memory
// (RoadSim::TrustEventName), and HearSales hears it from there.
//
// After loading: MatchRegulars, then AfterLoading.
//
// Somebody who leaves while they owe you money pays when they're back: debts are paid at a sale.
//
// The case file needs nothing extra either. An inspector who smells or sees the grow adds
// LandlordSmellsGrow heat, and the case file already makes a witness statement of that
// (DT_CaseFeeds). A boring apartment gives them nothing, whoever sent them.

#pragma once

#include "Economy/EconomyModel.h"
#include "Heat/HeatModel.h"
#include "Rivals/RivalModel.h"

#include <vector>

namespace RivalSim
{
	// Where one of the selling model's customers lives, and whether the player knows them by
	// name. The game fills one in per customer, in the order of FSetup::Customers.
	struct FResident
	{
		int Block = -1;      // a row of FData::Blocks, or -1 for somewhere the crew doesn't sell
		bool bNamed = false; // Lenny, Kai, Nadia: someone with a story, who decides by trust and not by dice
	};
	using FResidents = std::vector<FResident>;

	// The named regulars who buy from you now, for the crew to look at.
	FAround LookAround(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FResidents& Residents, int PlayersOnline);

	// What the selling model's events mean for your name on the street: every sale counts
	// towards your turf, and every visit towards how reliable people take you for. Needs the
	// regulars' memory (demo version 3), which is where late, light and missed come from.
	void HearSales(FRivals& Rivals, const FData& Data, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const FResidents& Residents, const EconomySim::FEvents& Happened, FEvents& OutEvents);

	// How a visit went, from what a regular remembers of it. False for a memory that says
	// nothing about turning up with the right bag, such as a price. A visit can be two things:
	// late with a fair bag is one of each, so it counts for half.
	bool VisitFrom(EconomySim::ETrustEvent Memory, EVisit& OutHow);

	// Regulars who left stop texting, and those who are back start again. Returns how many changed.
	int TellRegulars(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FEvents& Happened);

	// Call it once after loading, with the crew as the save has it, or as a new one if it has
	// none: whoever buys from the crew stops texting and everybody else may. So a regular never
	// stays away because of a crew that isn't there. Returns how many changed.
	int MatchRegulars(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const FRivals& Rivals);

	// The crew had a word with your landlord. True if that put an inspection notice on your
	// door: one that is already up stays as it was, and the word was wasted.
	// Give it a home the player rents. From Update 2 they can own one, and an owner has no
	// landlord: without a rented home, don't call it.
	bool TellLandlord(HeatSim::FHeat& Home, const HeatSim::FData& HeatData, const FEvents& Happened);
}
