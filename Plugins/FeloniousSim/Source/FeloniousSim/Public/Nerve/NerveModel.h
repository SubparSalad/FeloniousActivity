// The player's Nerve in plain C++: close calls rattle them, and a rattled player has
// shaky hands at the table. Demo version 2 (crafting idea C13, mechanic M9).
//
// Nerve runs from 0 (calm) to 100 (rattled). The player never sees the number, only
// their hands. It has two parts:
//
//   the jolt    the fresh fright. It fades in a straight line and is gone after
//               SettleMinutes, an in-game hour. A new fright adds to what is left of
//               the last one and starts the hour again.
//   what lasts  a smaller part that stays until the player sleeps.
//
// Only ordinary life brings Nerve down. Nothing the player grows, sells or uses ever
// does, and the data check refuses a table row that says otherwise (content rule 3).
//
// It gives one thing back: SteadinessAt, which goes into CraftSim::FCrafter and
// narrows the windows of hands-on steps such as trimming. Weighing is a measurement,
// so it never shakes.
//
// Not to be confused with a crew member's Nerve (CrewSim), which is how brave a worker
// is: there, high is good. Here, high is rattled.
//
// Nothing ticks. Nerve is worked out from what happened and the minute asked about, so
// asking once a day or every second gives the same answer. Runs on the server only, one
// FNerve per player. All numbers come from Data/Nerve. No Unreal headers.
//
// Until its demo version FData::bEnabled is false: nothing is felt and hands are steady.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace NerveSim
{
	using FMinute = std::int64_t; // in-game minutes since midnight at the start of day 1

	inline constexpr float MaxNerve = 100.f;

	// The Demo row of DT_NerveRules.
	struct FRules
	{
		float SettleMinutes = 0.f;  // how long a jolt takes to fade
		float FullNightHours = 0.f; // sleep this long and the night restores all it can
	};

	// One row of DT_NerveEvents: how much one game event rattles or calms the player.
	struct FEventRow
	{
		std::string Event;       // the game event's tag, such as Heat.Patrol.Slowed
		float NerveChange = 0.f; // the part that lasts until sleep; below 0 for something calming
		float Jolt = 0.f;        // the part that fades within SettleMinutes
	};

	// One row of DT_NerveBands: what Nerve does from MinNerve up to the next row.
	struct FBandRow
	{
		float MinNerve = 0.f;
		float Steadiness = 0.f;   // 1 is steady. Goes into CraftSim::FCrafter::Steadiness
		float SleepRestore = 0.f; // Nerve taken away by a full night's sleep that starts in this band
	};

	struct FData
	{
		bool bEnabled = false; // false before the tables' demo version
		FRules Rules;
		std::vector<FEventRow> Events;
		std::vector<FBandRow> Bands; // lowest MinNerve first
	};

	// One player's Nerve: plain data, for the save. All zeros is calm.
	struct FNerve
	{
		float Lasting = 0.f;    // 0 to 100
		float Jolt = 0.f;       // 0 to 100, as it was at JoltMinute
		FMinute JoltMinute = 0;

		bool operator==(const FNerve&) const = default;
	};

	// How rattled the player is at this minute, 0 to 100. Always 0 while switched off.
	float NerveAt(const FNerve& Nerve, const FData& Data, FMinute Minute);

	// How steady their hands are at this minute: exactly 1 while calm or switched off. Read it
	// once when a craft starts, and use that for the whole craft.
	float SteadinessAt(const FNerve& Nerve, const FData& Data, FMinute Minute);

	// Something happened to this player. GainTimes is what their traits multiply Nerve gains by
	// (Cool head, Jumpy); it never touches a calming event. Returns whether anything changed,
	// so the game knows to save.
	bool Feel(FNerve& Nerve, const FData& Data, const char* Event, FMinute Minute, float GainTimes = 1.f);

	// The player slept from From until To. How much it helps goes by how rattled they went to bed.
	void Sleep(FNerve& Nerve, const FData& Data, FMinute From, FMinute To);
}
