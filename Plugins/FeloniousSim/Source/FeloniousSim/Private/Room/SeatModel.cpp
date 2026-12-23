#include "Room/SeatModel.h"

#include <algorithm>

namespace SeatSim
{
	bool IsSeat(int Seat)
	{
		return Seat >= 1 && Seat <= MaxSeats;
	}

	bool InRoom(const FRoster& Roster, int Seat)
	{
		return IsSeat(Seat) && Roster.bIn[Seat - 1];
	}

	int Players(const FRoster& Roster)
	{
		int Count = 0;
		for (int Seat = 1; Seat <= MaxSeats; ++Seat)
		{
			Count += InRoom(Roster, Seat) ? 1 : 0;
		}
		return Count;
	}

	void Join(FRoster& Roster, int Seat)
	{
		if (!IsSeat(Seat))
		{
			return;
		}
		Roster.bIn[Seat - 1] = true;
		Acted(Roster, Seat);
	}

	void Leave(FRoster& Roster, int Seat, std::int64_t StillCountsMs)
	{
		if (!InRoom(Roster, Seat))
		{
			return;
		}
		Acted(Roster, Seat); // the next player in this seat starts fresh
		Roster.bIn[Seat - 1] = false;
		Roster.LeftMs = std::max(Roster.LeftMs, StillCountsMs);
	}

	void Acted(FRoster& Roster, int Seat)
	{
		if (!IsSeat(Seat))
		{
			return;
		}
		Roster.IdleMs[Seat - 1] = 0;
		Roster.bLyingDown[Seat - 1] = false;
	}

	void LieDown(FRoster& Roster, int Seat)
	{
		if (InRoom(Roster, Seat))
		{
			Roster.bLyingDown[Seat - 1] = true;
		}
	}

	void GetEveryoneUp(FRoster& Roster)
	{
		for (int Seat = 1; Seat <= MaxSeats; ++Seat)
		{
			Acted(Roster, Seat);
		}
	}

	void Pass(FRoster& Roster, std::int64_t Ms)
	{
		Roster.LeftMs = std::max<std::int64_t>(0, Roster.LeftMs - std::max<std::int64_t>(0, Ms));
		for (int Seat = 1; Seat <= MaxSeats; ++Seat)
		{
			if (InRoom(Roster, Seat) && Ms > 0)
			{
				Roster.IdleMs[Seat - 1] += Ms;
			}
		}
	}

	bool Idle(const FRoster& Roster, int Seat, std::int64_t CountsAsleepMs)
	{
		return InRoom(Roster, Seat) && Roster.IdleMs[Seat - 1] >= CountsAsleepMs;
	}

	bool Asleep(const FRoster& Roster, int Seat, std::int64_t CountsAsleepMs)
	{
		return InRoom(Roster, Seat) && (Roster.bLyingDown[Seat - 1] || Idle(Roster, Seat, CountsAsleepMs));
	}

	bool EveryoneAsleep(const FRoster& Roster, std::int64_t CountsAsleepMs)
	{
		if (Roster.LeftMs > 0)
		{
			return false;
		}
		bool bSomebodyLayDown = false;
		for (int Seat = 1; Seat <= MaxSeats; ++Seat)
		{
			if (!InRoom(Roster, Seat))
			{
				continue;
			}
			if (!Asleep(Roster, Seat, CountsAsleepMs))
			{
				return false;
			}
			bSomebodyLayDown = bSomebodyLayDown || Roster.bLyingDown[Seat - 1];
		}
		return bSomebodyLayDown;
	}

	bool Take(FHolds& Holds, EThing Thing, int Seat)
	{
		if (!IsSeat(Seat) || AnotherHasIt(Holds, Thing, Seat))
		{
			return false;
		}
		Holds.By[static_cast<int>(Thing)] = Seat;
		return true;
	}

	void LetGo(FHolds& Holds, EThing Thing)
	{
		Holds.By[static_cast<int>(Thing)] = 0;
	}

	int Holder(const FHolds& Holds, EThing Thing)
	{
		return Holds.By[static_cast<int>(Thing)];
	}

	bool HasIt(const FHolds& Holds, EThing Thing, int Seat)
	{
		return IsSeat(Seat) && Holder(Holds, Thing) == Seat;
	}

	bool AnotherHasIt(const FHolds& Holds, EThing Thing, int Seat)
	{
		const int By = Holder(Holds, Thing);
		return By != 0 && By != Seat;
	}
}
