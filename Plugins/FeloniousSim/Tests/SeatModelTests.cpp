// Several players in one room (Room/SeatModel.h): taking and letting go of the things one
// player at a time uses, and when the night passes. The browser prototype's robot plays
// the same rules through the game itself (Tools/prototype/build/seats.test.mjs).

#include "TestFramework.h"

#include "Room/SeatModel.h"

#define CHECK(Condition) EXPECT_TRUE(Condition, #Condition)

namespace
{
	using SeatSim::EThing;

	constexpr std::int64_t Away = 300000; // five minutes, the prototype's number
}

SIM_TEST("A new game is one player in seat one")
{
	const SeatSim::FRoster Roster;
	CHECK(SeatSim::Players(Roster) == 1);
	CHECK(SeatSim::InRoom(Roster, 1));
	CHECK(!SeatSim::InRoom(Roster, 2));
	CHECK(!SeatSim::InRoom(Roster, 0));
	CHECK(!SeatSim::InRoom(Roster, SeatSim::MaxSeats + 1));
}

SIM_TEST("Playing alone lying down is enough to sleep")
{
	SeatSim::FRoster Roster;
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::LieDown(Roster, 1);
	CHECK(SeatSim::EveryoneAsleep(Roster, Away));
}

SIM_TEST("The night waits for every player in the room")
{
	SeatSim::FRoster Roster;
	SeatSim::Join(Roster, 2);
	SeatSim::Join(Roster, 3);
	CHECK(SeatSim::Players(Roster) == 3);
	SeatSim::LieDown(Roster, 1);
	SeatSim::LieDown(Roster, 2);
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::LieDown(Roster, 3);
	CHECK(SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::Acted(Roster, 2); // doing anything gets you up
	CHECK(!SeatSim::Asleep(Roster, 2, Away));
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away));
}

SIM_TEST("An idle player counts as asleep but somebody has to lie down")
{
	SeatSim::FRoster Roster;
	SeatSim::Join(Roster, 2);
	SeatSim::Pass(Roster, Away - 1);
	CHECK(!SeatSim::Idle(Roster, 2, Away));
	SeatSim::Pass(Roster, 1);
	CHECK(SeatSim::Idle(Roster, 1, Away));
	CHECK(SeatSim::Idle(Roster, 2, Away));
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away)); // nobody lay down
	SeatSim::Acted(Roster, 1);
	SeatSim::LieDown(Roster, 1);
	CHECK(SeatSim::EveryoneAsleep(Roster, Away));
}

SIM_TEST("Leaving stops holding up the night")
{
	SeatSim::FRoster Roster;
	SeatSim::Join(Roster, 2);
	SeatSim::LieDown(Roster, 2);
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::Leave(Roster, 1);
	CHECK(SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::Leave(Roster, 2);
	CHECK(SeatSim::Players(Roster) == 0);
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away)); // an empty room never sleeps
}

SIM_TEST("The night waits a moment for somebody who has just left")
{
	SeatSim::FRoster Roster;
	SeatSim::Join(Roster, 2);
	SeatSim::LieDown(Roster, 1);
	SeatSim::Leave(Roster, 2, 30000);
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::Pass(Roster, 29999);
	CHECK(!SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::Pass(Roster, 1);
	CHECK(SeatSim::EveryoneAsleep(Roster, Away));
	SeatSim::Leave(Roster, 2, 30000); // not there to leave: nothing to wait for
	CHECK(SeatSim::EveryoneAsleep(Roster, Away));
}

SIM_TEST("Whoever comes back to a seat starts awake")
{
	SeatSim::FRoster Roster;
	SeatSim::Join(Roster, 2);
	SeatSim::LieDown(Roster, 2);
	SeatSim::Pass(Roster, Away);
	SeatSim::Leave(Roster, 2);
	SeatSim::Join(Roster, 2);
	CHECK(!SeatSim::Asleep(Roster, 2, Away));
}

SIM_TEST("The morning gets everybody up")
{
	SeatSim::FRoster Roster;
	SeatSim::Join(Roster, 2);
	SeatSim::LieDown(Roster, 1);
	SeatSim::Pass(Roster, Away);
	SeatSim::GetEveryoneUp(Roster);
	CHECK(!SeatSim::Asleep(Roster, 1, Away));
	CHECK(!SeatSim::Asleep(Roster, 2, Away));
}

SIM_TEST("The first to take a thing keeps it until they let go")
{
	SeatSim::FHolds Holds;
	CHECK(SeatSim::Holder(Holds, EThing::Can) == 0);
	CHECK(SeatSim::Take(Holds, EThing::Can, 2));
	CHECK(SeatSim::Take(Holds, EThing::Can, 2)); // still theirs
	CHECK(!SeatSim::Take(Holds, EThing::Can, 1));
	CHECK(SeatSim::HasIt(Holds, EThing::Can, 2));
	CHECK(SeatSim::AnotherHasIt(Holds, EThing::Can, 1));
	CHECK(!SeatSim::AnotherHasIt(Holds, EThing::Can, 2));
	CHECK(SeatSim::Take(Holds, EThing::Scale, 1)); // one thing held says nothing about another
	SeatSim::LetGo(Holds, EThing::Can);
	CHECK(!SeatSim::HasIt(Holds, EThing::Can, 2));
	CHECK(SeatSim::Take(Holds, EThing::Can, 1));
}

SIM_TEST("A seat that is no seat takes nothing")
{
	SeatSim::FHolds Holds;
	CHECK(!SeatSim::Take(Holds, EThing::Door, 0));
	CHECK(!SeatSim::Take(Holds, EThing::Door, SeatSim::MaxSeats + 1));
	CHECK(SeatSim::Holder(Holds, EThing::Door) == 0);
	CHECK(!SeatSim::HasIt(Holds, EThing::Door, 0));
}
