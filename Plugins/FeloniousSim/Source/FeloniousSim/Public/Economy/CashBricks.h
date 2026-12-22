// Cash banded into bricks, in plain C++: loose notes squared up on the table with a rubber
// band around them. Demo version 3, crafting idea C20, next to counting cash (#69).
//
// A pile of cash, such as the jar or the stash under the floor, stays one number of cents,
// and that number counts the bricks in it. FBricks only says which part of the pile is
// banded. So banding can't make or lose a cent, and whatever reads or spends the pile
// doesn't have to know about bricks.
//
// What a brick is good for: it takes less room than the same cash loose, and it's counted
// at a glance instead of note by note. Both go by its finish, so a messy brick bulges and
// has to be checked. What it costs: a rubber band and a few minutes at the table, gone the
// moment the brick is opened to pay for something. So band what you're keeping, and leave
// the rent loose.
//
// How the game uses it, on the server:
//   1. The Band_Cash recipe through CraftSim, then Band with its result.
//   2. Whenever cash leaves a pile, whatever it was spent on, OpenToPay. Cash that comes in
//      is loose, so that needs nothing.
//   3. CountMinutes is what counting a pile by hand takes.
//   4. StashSim reads BrickLiters for the room, and moves whole bricks between the piles.
//
// The numbers are in Data/Economy/DT_CashRules.csv. No Unreal headers, like the other models.

#pragma once

#include "Crafting/CraftModel.h"

#include <cstdint>
#include <vector>

namespace CashSim
{
	using FCents = std::int64_t; // whole cents, the way the cash jar counts

	// A unit, not a balance number.
	inline constexpr double CentsPer1000USD = 100000.0;

	// One row of DT_CashRules.
	struct FRules
	{
		float BrickLitersPer1000USD = 0.f;  // the room cash takes in perfect bricks
		float CountMinutesPer1000USD = 0.f; // in-game minutes to count loose cash, note by note
		float CountMinutesPerBrick = 0.f;   // in-game minutes to count a perfect brick: a glance
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		bool bEnabled = false; // on when the rules and the recipe have a Version this build's demo has reached
		FRules Rules;
		FCents BrickCash = 0;  // the cash one brick takes: Input1Amount of the Band_Cash recipe
	};

	// Notes with a band around them.
	struct FBrick
	{
		FCents Cash = 0;
		float Finish = 0.f; // how neat it is, 0 to 1: CraftSim::FCraftResult::Finish
	};

	// The banded part of one pile. The last one is on top.
	using FBricks = std::vector<FBrick>;

	enum class EResult : std::uint8_t
	{
		Done,
		Off,         // this demo version has no bricks
		NothingMade, // the craft made nothing
		NotEnough    // there isn't that much loose cash in the pile
	};

	FCents BandedCash(const FBricks& Bricks);

	// The part of a pile that isn't in a brick. Never below 0.
	FCents LooseCash(FCents Pile, const FBricks& Bricks);

	// Puts a band around BrickCash of the pile's loose cash. Work is the craft of its recipe.
	EResult Band(FBricks& Bricks, const FData& Data, FCents Pile, const CraftSim::FCraftResult& Work);

	// Cash has left the pile, and Pile is what's in it now. Loose cash goes first. If that wasn't
	// enough, bricks are opened from the top, no more than it takes, and what's left of the last
	// one is loose again. Returns how many were opened, each with its band used up.
	int OpenToPay(FBricks& Bricks, FCents Pile);

	// In-game minutes to count a pile by hand. 0 while there are no bricks in the game:
	// before then, counting is a look in the jar.
	float CountMinutes(FCents Pile, const FBricks& Bricks, const FData& Data);

	// The room one brick takes, in liters: LooseLitersPer1000USD for the messiest there is
	// (the stash's own number for loose cash), down to BrickLitersPer1000USD for a perfect one.
	double BrickLiters(const FBrick& Brick, const FData& Data, float LooseLitersPer1000USD);
}
