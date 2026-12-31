// Who stands where outside your door, from one game minute to the next: walking up in time for their
// knock, knocking again when nobody opens, waiting their turn, and walking off. The rules are in
// docs/demo/people-at-the-door.md, "Rules everyone follows". HallwayModel.h plans the times and the
// economy decides who comes, when they knock and when they give up; nothing here changes either.
//
// The game keeps one FDoorLine on the server, calls Follow every game minute and whenever the
// economy changes, and moves a body for each figure to its post. It is never saved: after loading,
// the first Follow puts everybody where they were. No Unreal headers.

#pragma once

#include "Hallway/HallwayModel.h"

#include <vector>

#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace HallwaySim
{
	// Where someone is, or is walking to.
	enum class EPost : std::uint8_t
	{
		Door,   // at your door: Spot_Visitor
		Behind, // behind whoever is there: Spot_VisitorWait, and further back for each one more
		Stairs, // out of sight: Spot_VisitorArrive
	};

	struct FFigure
	{
		int Order = 0;
		int Person = -1; // index into FSetup::People, or -1 for a customer with no row of their own
		EPost Post = EPost::Door;
		int Behind = 0;               // at Behind: 0 for the first in line
		bool bThere = false;          // they have reached their post. The game says so, with Reached
		bool bLeaving = false;        // they walk off to the stairs, and are gone once they get there
		FMinute VisitMinute = 0;
		FMinute LeaveMinute = Never;
		FMinute SteppedUp = Never;    // since when it has been their turn at the door
		FMinute KnocksPlayedTo = Never; // their knocks up to and with this minute are over
	};

	struct FDoorLine
	{
		std::vector<FFigure> Figures;
		bool bFollowed = false; // Follow has been called: whoever comes now walks in
	};

	// Brings the line up to date with the callers (CallersFromOrders, with a look ahead of
	// LongestWalk). New ones start at the stairs early enough to knock on time, whoever isn't a
	// caller any more walks off, and the others move up. On the first call, whoever is already
	// knocking or waiting stands at their post at once, and their knocks before now are over.
	FELONIOUSSIM_API void Follow(FDoorLine& Line, const FSetup& Setup, const std::vector<FCaller>& Callers, FMinute Now, double WalkCentimetres);

	// The figure's body has arrived at its post. Someone who was leaving is taken out of the line.
	FELONIOUSSIM_API void Reached(FDoorLine& Line, int Order);

	// Whose turn it is and who stands at the door, ready to knock or to talk. Null for nobody.
	FELONIOUSSIM_API const FFigure* AtDoor(const FDoorLine& Line);

	// Whether whoever stands at the door knocks now: when they step up, and again in their own time.
	// Ask every game minute and when somebody arrives. Pass bSeen once the door has been opened to
	// them, or while it stands open: then they don't knock, now or for the time that passed.
	FELONIOUSSIM_API bool KnocksNow(FDoorLine& Line, const FSetup& Setup, FMinute Now, bool bSeen);

	// The most game minutes anybody needs for this walk.
	FELONIOUSSIM_API FMinute LongestWalk(const FSetup& Setup, double Centimetres);
}
