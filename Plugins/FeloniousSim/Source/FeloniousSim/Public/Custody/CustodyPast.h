// Joins the custody code to what was going on before the arrest. The week on bail goes the
// way you lived: who likes you, what's on record, whether the curtains were up. This reads
// it from the systems that already keep it, once, when the player is booked (CustodySim::Book).
//
// The story's own flags (a friendly Doreen, a burst pipe) are the game's, so it passes them
// in. The rest comes from the regulars, the bills and the money.

#pragma once

#include "Custody/CustodyModel.h"
#include "Economy/EconomyModel.h"
#include "Laundering/LaunderingModel.h"

namespace CustodySim
{
	// What only the game knows, by the names DT_WeakSpots uses (EHelp, HelpNames): the story
	// flags that are set, and whether the curtains were hanging when the police came.
	struct FKnown
	{
		bool bHelps[HelpCount] = {};
		int Talked = -1; // the customer who talked to the police (their place in the economy's setup), or -1
	};

	// The three ties a judge counts: the rent isn't late, clean pay in the last 30 days, and a
	// regular who's loyal. The people who'd say yes to a letter are the loyal regulars and
	// Lenny, who offers before you ask, unless you've lost him. Money may be null before the
	// money model is in the game. A debt only helps when it's owed by the one who talked.
	FPast PastOf(const FKnown& Known, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, const LaunderingSim::FMoney* Money);

	// Tells the judge the rent was paid, from the economy's events of the last while. Returns whether it was.
	bool HearOfRent(FCustody& Custody, const EconomySim::FEvents& Events);
}
