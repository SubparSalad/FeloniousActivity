// Several players in one room: who is in it, who has their hands on which thing, and who
// is asleep. The design is in docs/multiplayer.md, under "Doing things at the same time".
//
// The rules:
//   - A thing one player at a time can use belongs to the first who takes it, until they
//     let go. Everybody else is told it is taken.
//   - The night passes when every player in the room has lain down. A player who has done
//     nothing for a while counts as asleep, so an idle one doesn't hold up the others, but
//     somebody has to lie down: a room full of idle players doesn't sleep by itself.
//   - A player who leaves, or has done nothing for that long, holds nothing. The night can
//     wait a moment after somebody leaves, so a dropped connection doesn't end the day.
//
// What a held thing does when it is let go (a pour becomes one watering, a trim is
// dropped) is the caller's: ask what a seat holds before freeing it.
//
// Seats count from 1. A game played alone is one player in seat 1, and every rule here
// then does what solo play did before: nothing is ever taken, and lying down is enough.
//
// Everything here is plain C++, so the tests run without Unreal. Nothing here is random,
// and no names are kept: a seat is only a number.

#pragma once

#include <cstdint>

namespace SeatSim
{
	/** As many as a room seats. MaxPlayers in the prototype's tuning table. */
	constexpr int MaxSeats = 4;

	/** What one player at a time can use. */
	enum class EThing
	{
		Can,   // the watering can, while it pours
		Lamp,  // the lamp's chain, while it is dragged
		Trim,  // the plant on the trim table
		Scale, // the scale, its bags and the naming box
		Door,  // the chain on the door
		Count
	};
	constexpr int Things = static_cast<int>(EThing::Count);

	/** Who is in the room. */
	struct FRoster
	{
		bool bIn[MaxSeats] = { true, false, false, false }; // a new game is one player in seat 1
		bool bLyingDown[MaxSeats] = {};
		std::int64_t IdleMs[MaxSeats] = {}; // real time since the seat last did something
		std::int64_t LeftMs = 0;            // how much longer the night waits for somebody who left
	};

	/** Who holds each thing: a seat, or 0 for nobody. */
	struct FHolds
	{
		int By[Things] = {};
	};

	// ---- The roster

	bool IsSeat(int Seat); // 1 to MaxSeats
	bool InRoom(const FRoster& Roster, int Seat);
	int Players(const FRoster& Roster);

	void Join(FRoster& Roster, int Seat); // joining again only wakes the seat up
	/** The night doesn't pass for the next StillCountsMs, in case they are straight back. */
	void Leave(FRoster& Roster, int Seat, std::int64_t StillCountsMs = 0);

	/** The seat did something: it is no longer idle, and it gets up if it was lying down. */
	void Acted(FRoster& Roster, int Seat);
	void LieDown(FRoster& Roster, int Seat);
	void GetEveryoneUp(FRoster& Roster); // the morning, or a new run

	/** Real time passed with the room's clock running. */
	void Pass(FRoster& Roster, std::int64_t Ms);

	/** In the room, and has done nothing for this long. */
	bool Idle(const FRoster& Roster, int Seat, std::int64_t CountsAsleepMs);
	/** In the room, and lying down or idle. */
	bool Asleep(const FRoster& Roster, int Seat, std::int64_t CountsAsleepMs);
	/** Everybody in the room is asleep, at least one of them lay down, and nobody just left. */
	bool EveryoneAsleep(const FRoster& Roster, std::int64_t CountsAsleepMs);

	// ---- The things

	/** Takes a thing for a seat. False, with nothing changed, if another seat has it. */
	bool Take(FHolds& Holds, EThing Thing, int Seat);
	void LetGo(FHolds& Holds, EThing Thing);
	int Holder(const FHolds& Holds, EThing Thing); // a seat, or 0
	bool HasIt(const FHolds& Holds, EThing Thing, int Seat);
	bool AnotherHasIt(const FHolds& Holds, EThing Thing, int Seat);
}
