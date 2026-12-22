// Joins the road to the case file: what police know when they look at the player
// from a patrol car, and what a stop leaves behind.
//
// Every find goes through the case file's own search rules (ResolveSearch in
// CaseModel.h), so what a judge would throw out at home is thrown out at the
// roadside too. Three rules make a stop readable for the player:
// - A stop that finds nothing never ends in an arrest, however strong the case is.
//   The detective works through a judge; an officer at a window works with what
//   they can see.
// - What a stop finds goes on file. Whether it is enough to arrest them there and
//   then depends on everything police already had. Something found because the
//   player said "go ahead" never is, unless police suspected them before it.
// - Every stop in a car writes down whose car it is.

#pragma once

#include "Case/CaseModel.h"
#include "Road/RoadModel.h"

namespace RoadSim
{
	// The case file's link for a vehicle, by its id in the road model.
	CaseSim::FLink CarLink(int Vehicle);

	// Fills in what police know about this player, whose case Case is: bSuspect, and
	// bCarKnown for the vehicle in Seen. Call it before ReasonsNow or MeetPatrol.
	void LookUp(const CaseSim::FCase& Case, const CaseSim::FData& CaseData, const FRoad& Road, int Player, FSeen& Seen);

	// What the stop did to the player's case.
	struct FStopCase
	{
		bool bArrest = false;    // enough to arrest them on the spot: CaseSim::Arrest comes next
		bool bThrownOut = false; // police had no right to look: it's gone, and it can't be used
		int Record = 0;          // the search's item in the case file, 0 with none
	};

	// Tells the case file how a stop ended. End is the one OfficerArrives or Answer
	// gave back with bOver set. A stop that found nothing adds nothing.
	FStopCase TellCase(CaseSim::FCase& Case, const CaseSim::FData& CaseData, const FStopEnd& End);
}
