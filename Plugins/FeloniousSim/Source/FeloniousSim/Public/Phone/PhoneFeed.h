// What the phone hears of the selling model: each thing that happens becomes the card of an order
// (Phone/PhoneLog.h) and, where somebody has words for it on the phone, a text from them.
//
// The words come from DT_Barks through the line picker (Story/LinePicker.h), and only its Text
// rows: what's said at the door stays at the door. The browser prototype (Tools/prototype/core/
// Game.cpp, HandleOne) had these rules first.
//
// Everything here is plain C++, so the tests run without Unreal. Nothing here is random: the
// caller hands in the dice.

#pragma once

#include "Phone/PhoneLog.h"
#include "Story/LinePicker.h"

#include <functional>
#include <string>

namespace PhoneSim
{
	// The DT_Characters row whose thread holds what isn't from a customer: rent and other bills.
	inline constexpr const char* LandlordThread = "Pruitt";

	// The DT_Barks situation for a line the selling model asks for. Empty for None.
	const char* SituationOf(EconomySim::ELine Line);

	// What the feed is told besides the events. Lives for one call of Hear.
	struct FFeed
	{
		const EconomySim::FEconomy& Economy; // as it is after the events
		const EconomySim::FSetup& Setup;
		StorySim::FLineBook& Lines;
		std::string ProductName;             // the strain on sale, for {ProductName}
		FMinute BagTextDelay = 0;            // BagTextDelayGameMinutes in DT_GameRules
		std::function<double()> Roll;        // 0 up to (not including) 1
	};

	// Hears the events of one call of the selling model, in order. Returns how many texts arrived
	// that nobody has seen yet: the phone buzzes for each (DaySim::TextArrived). A text on its way,
	// such as what somebody thinks of the bag, is counted by Arrive when it lands.
	int Hear(FLog& Log, const EconomySim::FEvents& Events, const FFeed& Feed);

	// What the customer of this event says out loud at your door for its Line or its BagLine, from the
	// Door rows. No Row when they have no words for it there: then it's a text, or nothing.
	FELONIOUSSIM_API StorySim::FSaid SayAtDoor(const EconomySim::FEvent& Event, EconomySim::ELine Line, const FFeed& Feed);
}
