// Hiding spots the player builds, in plain C++: what fits in one, how much smell it
// holds in, and whether a search finds it. The first is the floorboard stash (#116),
// demo version 2, "Someone is watching".
//
// Like the other models, this file and StashModel.cpp include no Unreal headers, so the
// automated tests in Plugins/FeloniousSim/Tests run them without the engine. Nothing
// here is a tuning value. A spot's size, smell cut and best concealment are its row in
// DT_Equipment, and the room that product and cash take up is in DT_StashRules.
// Building one is a crafting recipe (Build_FloorStash; see Crafting/CraftModel.h).
//
// How a stash works, on the server:
//   1. Build turns a finished craft into a stash. The better the finish, the better it hides.
//   2. PutBag, TakeBag, PutCash and TakeCash move things in and out, all or nothing. A
//      stash that is full refuses, and nothing changes hands. From demo version 3, PutBrick
//      and TakeBrick do the same for cash banded into bricks (Economy/CashBricks.h).
//   3. SpotOf gives the three numbers the rest of the game reads: its size, its smell cut
//      and its concealment. The smell cut is one more barrier for
//      HeatSim::SmellReachingHallway, after the bag's own.
//   4. Search is one searcher checking the spot. Its concealment is the chance that they
//      miss what's inside. What they find comes out, for the case file
//      (CaseSim::FSearch). What they miss is still there afterwards: that is the secure
//      stash of DT_CaughtCarryover.
//
// Which spots a searcher checks, in what order and for how long belongs to the search
// (docs/mechanics/04-thirty-seconds-and-a-search.md), not to the spot.

#pragma once

#include "Crafting/CraftModel.h"
#include "Economy/CashBricks.h"

#include <cstdint>
#include <vector>

namespace StashSim
{
	using FCents = std::int64_t;  // whole cents, the way the cash jar counts
	using FMinute = std::int64_t; // in-game minutes since midnight at the start of day 1

	// How much room things take up: a row of DT_StashRules.
	struct FRules
	{
		float LitersPer100Grams = 0.f; // sealed bags, by the grams that are really in them
		float LitersPer1000USD = 0.f;  // loose cash, in the twenties people pay with
	};

	// One kind of hiding spot: three columns of its row in DT_Equipment.
	struct FSpotRow
	{
		float SizeLiters = 0.f;            // how much it holds
		float SmellReductionPercent = 0.f; // how much of the smell stays in
		float BestConcealment = 0.f;       // EffectAmount: its concealment with a perfect build, 0 to 100
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		bool bEnabled = false; // on when both rows have a Version this build's demo has reached
		FRules Rules;
		FSpotRow Spot;
		CashSim::FData Bricks; // from version 3: how much less room banded cash takes
	};

	// A bag in the stash. The stash hands out the id when the bag goes in, so "take bag 3"
	// means the same bag whoever else is reaching in, and the game can keep the bag's name
	// and packaging next to it.
	struct FStoredBag
	{
		int Id = 0;
		CraftSim::FBag Bag;
	};

	// One stash. Lives on the server; clients see what the player who opens it sees.
	struct FStash
	{
		bool bBuilt = false;
		float Finish = 0.f;           // how well it was built, 0 to 1: CraftSim::FCraftResult::Finish
		FMinute BuiltAtMinute = 0;
		std::vector<FStoredBag> Bags; // in the order they went in
		int NextBagId = 1;
		FCents Cash = 0;              // all of it, bricks included
		CashSim::FBricks Bricks;      // the part of Cash that is banded
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,          // this demo version has no stash
		NotBuilt,
		AlreadyBuilt, // one stash, built once
		BuildFailed,  // the craft made nothing
		Nothing,      // an empty bag, or no money
		NotEnough,    // the jar doesn't hold that much cash, or the stash that much loose
		NoSuchBag,    // it isn't in there, or somebody else took it first
		Full,         // it doesn't fit
		NoBrick       // there's no brick to move
	};

	// What the rest of the game reads about a stash. All 0 while there isn't one.
	struct FSpot
	{
		float SizeLiters = 0.f;
		float SmellReductionPercent = 0.f;
		float Concealment = 0.f; // 0 to 100: the chance, in percent, that a searcher misses what's inside
	};

	// What one searcher took out of a stash.
	struct FFound
	{
		bool bFound = false;          // false: they missed it, and everything is still in there
		std::vector<FStoredBag> Bags;
		float ProductGrams = 0.f;     // what is really in those bags
		FCents Cash = 0;
	};

	// The player finished building it. Work is the craft of its recipe.
	EResult Build(FStash& Stash, const FData& Data, const CraftSim::FCraftResult& Work, FMinute Minute);

	// Puts one sealed bag in. OutId is the bag's id in here, or 0 if it didn't go in.
	EResult PutBag(FStash& Stash, const FData& Data, const CraftSim::FBag& Bag, int& OutId);

	// Takes one bag out. OutBag is set only when it works.
	EResult TakeBag(FStash& Stash, const FData& Data, int Id, CraftSim::FBag& OutBag);

	// Moves cash from the jar into the stash, or back. Jar is the player's cash
	// (EconomySim::FEconomy::Cash). Not a cent is made or lost on the way. It goes in and
	// comes out loose: what's in a brick down there only comes out as a brick.
	EResult PutCash(FStash& Stash, const FData& Data, FCents& Jar, FCents Amount);
	EResult TakeCash(FStash& Stash, const FData& Data, FCents& Jar, FCents Amount);

	// Moves the top brick from the jar into the stash, or back, as neat as it was. JarBricks is
	// the banded part of the jar.
	EResult PutBrick(FStash& Stash, const FData& Data, FCents& Jar, CashSim::FBricks& JarBricks);
	EResult TakeBrick(FStash& Stash, const FData& Data, FCents& Jar, CashSim::FBricks& JarBricks);

	// How much of the stash is taken up, in liters.
	float UsedLiters(const FStash& Stash, const FData& Data);

	FSpot SpotOf(const FStash& Stash, const FData& Data);

	// A searcher checks this spot. Random is the search's own stream, saved with it, so a
	// reload can't re-roll the search. What they find is gone from the stash.
	FFound Search(FStash& Stash, const FData& Data, CraftSim::FRandom& Random);
}
