// The crew signals: what the people who work for the player show or tell police,
// as plain facts for the case file.
//
// The crew model (CrewModel.h) appends one FSignal each time a crew member gives
// police something. What it's worth as evidence (how strong, how fast it fades,
// whether it waits for an open case) belongs to the case file and its tables,
// which find each signal by the row names below.
//
// No Unreal headers, so the case file, the tests and the game can all include it.

#pragma once

#include <cstdint>

namespace CrewSim
{
	enum class ESignal : std::uint8_t
	{
		SeenWithYou,  // someone who works for a player and has met them, once a week
		CrewArrested, // police picked up a crew member, with whatever they carried
		CrewTalked,   // a crew member told police what they know, or an officer in the crew reported in
		CrewTipped,   // someone let it slip, or someone you let go called the tip line
		Count
	};
	inline constexpr int SignalCount = static_cast<int>(ESignal::Count);

	// Row names the case file's tables use for each signal, in the order of ESignal.
	inline constexpr const char* SignalNames[SignalCount] = {
		"SeenWithYou", "CrewArrested", "CrewTalked", "CrewTipped",
	};

	inline constexpr int MaxPlayers = 4; // co-op's most (docs/multiplayer.md): the bits of Met

	struct FSignal
	{
		ESignal Signal = ESignal::SeenWithYou;
		std::int64_t Minute = 0; // in-game minutes since midnight at the start of day 1
		// 1 for one ordinary occurrence. For CrewTalked and CrewTipped: how much they
		// know, 0 to 1.
		float Size = 1.f;
		float Grams = 0.f;       // CrewArrested: product they were carrying
		int Worker = 0;          // the crew member's id
		std::uint32_t Post = 0;  // the place or block they work, in the game's own numbering
		std::uint8_t Met = 0;    // the players they have met, one bit each: they can only name these
		bool bInside = false;    // they work inside that place, so they can lead police to it
		bool bOnPayroll = false; // paid in clean wages, so records tie them to the player
	};
}
