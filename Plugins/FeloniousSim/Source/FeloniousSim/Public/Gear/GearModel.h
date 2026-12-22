// How gear wears out, quits and gets fixed at home, in plain C++. Demo version 5,
// and the trim scissors and the scales from version 4.
//
// One number for every piece of gear the player owns: its Condition, from 1 (as new)
// to 0 (worn out). Running it or using it wears it down. On the way it shows signs,
// so nobody who looks is caught out, and at 0 it fails the way its row says: a fan
// stops, a timer sticks. A scale never quits: it drifts, and reads too much (C19).
// The numbers are in Data/Growing/DT_GearWear.csv, one row per DT_Equipment row that
// wears. Gear with no row there never wears out.
//
// How the game uses it, on the server:
//   1. WearInVersion picks what a row means in this build. Before the row's demo
//      version the gear never wears, so earlier versions play as they always did.
//   2. NewGear when a piece is bought, or Build when the player made it (C24). Its luck is
//      rolled then and kept, so loading a save can't roll a better fan.
//   3. Run for every in-game hour it is running, Use each time it is used, or UseOn
//      with the in-game day for gear that wears by the days it is used, like a scale.
//   4. EffectShare times the row's Effect or SmellReductionPercent in DT_Equipment is
//      what it still does. OutletOn is what a timer really does with the lamp. ScaleDrift
//      goes into CraftSim::ScaleReading and SealBag.
//   5. A Repair recipe (DT_Recipes) crafted through CraftSim, then Repair with its result.
//      If it says true, send the Gear.Repaired event: that is where the practice comes from.
//
// Plain C++, no Unreal headers.

#pragma once

#include "Crafting/CraftModel.h"

#include <cstdint>

namespace GearSim
{
	// What wears it: the WearsBy column of DT_GearWear.
	enum class EWearsBy : std::uint8_t
	{
		Days,     // in-game days of running, like a fan
		Uses,     // times it is used, like scissors
		DaysUsed, // in-game days it is used on, however often that day, like a scale
		Count
	};
	inline constexpr const char* WearsByNames[static_cast<int>(EWearsBy::Count)] = { "Days", "Uses", "DaysUsed" };

	// What happens when it is worn out: the Fails column.
	enum class EFails : std::uint8_t
	{
		None,   // it never quits, it only does its job worse
		Stops,  // it does nothing any more: a dead fan
		Sticks, // it stays the way it was: a timer that no longer switches
		Count
	};
	inline constexpr const char* FailsNames[static_cast<int>(EFails::Count)] = { "None", "Stops", "Sticks" };

	// One row of DT_GearWear. The defaults are gear that never wears out.
	struct FWear
	{
		int Version = 1;           // the first demo version it wears in
		EWearsBy WearsBy = EWearsBy::Days;
		EFails Fails = EFails::None;
		float Life = 0.f;          // running days, uses or days of use until an average piece is worn out; 0 never wears
		float LifeVariation = 0.f; // how much longer or shorter one piece may last, as a share of Life
		float WornShare = 1.f;     // how much of its job it still does just before it is worn out
		float DriftGrams = 0.f;    // for a scale: how much too much it reads once it is worn out
		float SignsFrom = 0.f;     // at this Condition and below, you can see or hear it going
		float RepairsTo = 0.f;     // the Condition a perfect home repair brings it back to
	};

	// One piece of gear. Plain numbers, so a save can store them as they are.
	struct FGear
	{
		float Condition = 1.f; // 1 is as new, 0 is worn out
		float LifeScale = 1.f; // this piece's luck: its life is this many times the row's. The player never sees it.
		bool bStuckOn = false; // for a timer that stuck: whether it left the lamp on
		float Finish = 1.f;    // how well the player built it, 0 to 1 (CraftSim::FCraftResult::Finish). Gear from a shop is 1.
		int LastUsedDay = 0;   // for gear that wears by the days it is used: the last one. 0 is not since it was new, or repaired.

		bool operator==(const FGear&) const = default; // FGear{} is as good as new
	};

	// What running or using a piece set off, as bits.
	namespace Event
	{
		inline constexpr std::uint32_t ShowsSigns = 1u << 0; // it started to show signs
		inline constexpr std::uint32_t Failed = 1u << 1;     // it quit
	}

	// The row as this demo version plays it: gear that never wears out before the row's Version.
	FWear WearInVersion(const FWear& Row, int DemoVersion);

	bool WearsOut(const FWear& Wear);

	// A new piece. Gear that never wears out takes nothing from Random.
	FGear NewGear(const FWear& Wear, CraftSim::FRandom& Random);

	// A new piece the player built with a Build recipe, such as the homemade fan box. It keeps the
	// finish of the craft for good: a repair or a new pad never makes it better built. Returns
	// false, and changes nothing, if nothing came out of the craft.
	bool Build(FGear& OutGear, const FWear& Wear, const CraftSim::FCraftResult& Work, CraftSim::FRandom& Random);

	// Hours of running, for gear that wears by days. For a timer, pass one hour at a time and
	// whether its schedule has the lamp on: that is how it stays if it sticks. Returns Event bits.
	std::uint32_t Run(FGear& Gear, const FWear& Wear, float Hours, bool bScheduledOn = false);

	// Uses, for gear that wears by use. Returns Event bits.
	std::uint32_t Use(FGear& Gear, const FWear& Wear, int Times = 1);

	// Used on this in-game day, counted from 1, for gear that wears by the days it is used. Only the
	// first use of a day counts, and the first day after it was new, or repaired, is free. Returns Event bits.
	std::uint32_t UseOn(FGear& Gear, const FWear& Wear, int Day);

	// How much too much this scale reads, in grams: nothing as new, up to DriftGrams as it wears.
	float ScaleDrift(const FGear& Gear, const FWear& Wear);

	bool HasFailed(const FGear& Gear, const FWear& Wear);  // it quit
	bool ShowsSigns(const FGear& Gear, const FWear& Wear); // worn enough to notice, or quit
	bool CanRepair(const FGear& Gear, const FWear& Wear);  // there is something to fix, and a repair can fix it

	// How much of its job it does: 1 as new, down to WornShare as it wears, 0 once it has quit.
	// Gear the player built does its finish times that.
	float EffectShare(const FGear& Gear, const FWear& Wear);

	// Whether a timer has the lamp on, given what its schedule says.
	bool OutletOn(const FGear& Timer, const FWear& Wear, bool bScheduledOn);

	// Fixes a piece with the result of its Repair recipe: RepairsTo times the finish, and never
	// worse than it was. The piece keeps its luck. Returns false, and changes nothing, if there
	// was nothing to fix or the job was ruined.
	bool Repair(FGear& Gear, const FWear& Wear, const CraftSim::FCraftResult& Work);
}
