// Automated tests for who stands where outside your door (Hallway/DoorLine.h), with the real people of
// Data/Hallway and the real selling code's visits.
// Run them with: bash Tools/test-sim.sh

#include "EconomyData.h"
#include "HallwayData.h"
#include "TestFramework.h"

#include "Economy/EconomyModel.h"
#include "Hallway/DoorLine.h"
#include "Hallway/HallwayEconomy.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace HallwaySim;

namespace
{
	constexpr double Walk = 445.0; // Spot_VisitorArrive to Spot_Visitor

	std::string DataFolder()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		return std::string(Root ? Root : ".") + "/Data";
	}

	const FSetup& Floor()
	{
		static const FSetup Setup = SimTest::LoadHallwayData(DataFolder(), "VersionOne").Setup;
		return Setup;
	}

	FCaller Caller(int Order, const std::string& Name, FMinute Visit)
	{
		FCaller Out;
		Out.Id = Order;
		Out.Person = FindPerson(Floor(), Name);
		Out.VisitMinute = Visit;
		Out.LeaveMinute = Visit + 120;
		return Out;
	}

	const FFigure* Figure(const FDoorLine& Line, int Order)
	{
		const auto Found = std::find_if(Line.Figures.begin(), Line.Figures.end(), [Order](const FFigure& Each) { return Each.Order == Order; });
		return Found == Line.Figures.end() ? nullptr : &*Found;
	}

	void EverybodyArrives(FDoorLine& Line)
	{
		const std::vector<FFigure> Now = Line.Figures;
		for (const FFigure& Each : Now)
		{
			Reached(Line, Each.Order);
		}
	}
}

SIM_TEST("a regular walks up in time, knocks on the minute and again in their own time")
{
	const std::vector<FCaller> Callers = { Caller(1, "Lenny", 1080) };
	const FMinute Needs = WalkMinutes(Floor(), Callers[0].Person, Walk);
	EXPECT_TRUE(Needs > 0 && Needs <= LongestWalk(Floor(), Walk), "the look ahead covers his walk");

	FDoorLine Line;
	std::vector<FMinute> Knocks;
	for (FMinute Now = 1000; Now < 1200; ++Now)
	{
		Follow(Line, Floor(), Callers, Now, Walk);
		const FFigure* Lenny = Figure(Line, 1);
		EXPECT_TRUE((Lenny != nullptr) == (Now >= 1080 - Needs), "he is on the floor from the minute he has to leave the stairs, at " + std::to_string(Now));
		if (Now == 1079)
		{
			EXPECT_TRUE(AtDoor(Line) == nullptr, "not there before his body is");
			Reached(Line, 1);
			EXPECT_TRUE(AtDoor(Line) != nullptr && !KnocksNow(Line, Floor(), Now, false), "a minute early, he waits for it");
		}
		if (KnocksNow(Line, Floor(), Now, false))
		{
			Knocks.push_back(Now);
		}
	}
	EXPECT_TRUE(Knocks == std::vector<FMinute>({ 1080, 1100, 1120, 1140, 1160, 1180 }), "every 20 minutes until he gives up");
}

SIM_TEST("nobody knocks at a door that has been opened to them, nor for the time it stood open")
{
	const std::vector<FCaller> Callers = { Caller(1, "Lenny", 1080) };
	FDoorLine Line;
	Follow(Line, Floor(), Callers, 1079, Walk);
	Reached(Line, 1);
	EXPECT_TRUE(!KnocksNow(Line, Floor(), 1080, true), "the door stood open already");
	EXPECT_TRUE(!KnocksNow(Line, Floor(), 1110, true), "or was opened");
	EXPECT_TRUE(!KnocksNow(Line, Floor(), 1111, false), "the knock of 1100 is not made up for");
	EXPECT_TRUE(KnocksNow(Line, Floor(), 1120, false), "the next one comes on its own minute");
}

SIM_TEST("the second waits behind without knocking, and steps up when the first has gone")
{
	std::vector<FCaller> Callers = { Caller(2, "Kai", 1140), Caller(1, "Lenny", 1080) };
	FDoorLine Line;
	Follow(Line, Floor(), Callers, 1080, Walk);
	EXPECT_TRUE(Figure(Line, 2) == nullptr, "Kai is not due for an hour");
	Follow(Line, Floor(), Callers, 1140, Walk);
	EverybodyArrives(Line);
	EXPECT_TRUE(AtDoor(Line) != nullptr && AtDoor(Line)->Order == 1, "Lenny has the door");
	EXPECT_TRUE(Figure(Line, 2) != nullptr && Figure(Line, 2)->Post == EPost::Behind && Figure(Line, 2)->Behind == 0, "Kai is behind him");
	KnocksNow(Line, Floor(), 1141, false);

	Callers.pop_back(); // Lenny is sent away
	Follow(Line, Floor(), Callers, 1150, Walk);
	EXPECT_TRUE(Figure(Line, 1) != nullptr && Figure(Line, 1)->bLeaving && Figure(Line, 1)->Post == EPost::Stairs, "Lenny walks off");
	EXPECT_TRUE(AtDoor(Line) == nullptr && !KnocksNow(Line, Floor(), 1150, false), "Kai is still stepping up");
	Reached(Line, 2);
	EXPECT_TRUE(KnocksNow(Line, Floor(), 1151, false), "he knocks the moment he is there");
	EXPECT_TRUE(!KnocksNow(Line, Floor(), 1165, false) && KnocksNow(Line, Floor(), 1166, false), "and 15 minutes after that");
	Reached(Line, 1);
	EXPECT_TRUE(Figure(Line, 1) == nullptr, "Lenny is gone once he reaches the stairs");
}

SIM_TEST("Nadia waits on the stairs, and a third stands further back")
{
	const std::vector<FCaller> Callers = { Caller(1, "Lenny", 1080), Caller(2, "Nadia", 1081), Caller(3, "Kai", 1082), Caller(4, "Kai", 1083) };
	FDoorLine Line;
	Follow(Line, Floor(), Callers, 1083, Walk);
	EXPECT_TRUE(Figure(Line, 2)->Post == EPost::Stairs, "Nadia won't stand in a hallway with another buyer");
	EXPECT_TRUE(Figure(Line, 3)->Post == EPost::Behind && Figure(Line, 3)->Behind == 0, "the first behind him");
	EXPECT_TRUE(Figure(Line, 4)->Behind == 1, "and one more behind that");
}

SIM_TEST("after loading, whoever had knocked stands there at once and knocks on in their own time")
{
	const std::vector<FCaller> Callers = { Caller(1, "Lenny", 1080), Caller(2, "Kai", 1090), Caller(3, "Nadia", 1132) };
	FDoorLine Line;
	Follow(Line, Floor(), Callers, 1130, Walk);
	EXPECT_TRUE(AtDoor(Line) != nullptr && AtDoor(Line)->Order == 1, "at the door, not walking up again");
	EXPECT_TRUE(Figure(Line, 2) != nullptr && Figure(Line, 2)->bThere, "and the one behind him too");
	EXPECT_TRUE(!KnocksNow(Line, Floor(), 1130, false) && !KnocksNow(Line, Floor(), 1139, false), "his knocks before now are over");
	EXPECT_TRUE(KnocksNow(Line, Floor(), 1140, false), "the next is 60 minutes after his first");
}

SIM_TEST("a customer with no row of their own still comes, knocks once and goes")
{
	std::vector<FCaller> Callers = { Caller(1, "NobodyWeKnow", 1080) };
	EXPECT_TRUE(Callers[0].Person == -1, "no row");
	FDoorLine Line;
	Follow(Line, Floor(), {}, 1000, Walk);
	Follow(Line, Floor(), Callers, 1080, Walk);
	Reached(Line, 1);
	EXPECT_TRUE(KnocksNow(Line, Floor(), 1080, false) && !KnocksNow(Line, Floor(), 1100, false), "one knock");
	Callers.clear();
	Follow(Line, Floor(), Callers, 1200, Walk);
	Reached(Line, 1);
	EXPECT_TRUE(Line.Figures.empty(), "and gone");
}

SIM_TEST("over ten days of real orders, the line always agrees with the selling code")
{
	const SimTest::FEconomyData Selling = SimTest::LoadEconomyData(DataFolder(), "VersionOne");
	const FMinute Ahead = LongestWalk(Floor(), Walk);
	int Waited = 0;
	for (std::uint32_t Seed = 1; Seed <= 20; ++Seed)
	{
		EconomySim::FEvents FirstEvents;
		EconomySim::FEconomy Economy = EconomySim::NewEconomy(Selling.Setup, 7 * MinutesPerHour, Seed, FirstEvents);
		FDoorLine Line;
		std::set<int> KnockedOrders;
		std::set<int> Visited;
		for (FMinute Now = Economy.Minute + 1; Now < Economy.Minute + 10 * MinutesPerDay && !Economy.bEvicted; ++Now)
		{
			EconomySim::FEvents Events;
			EconomySim::AdvanceTo(Economy, Selling.Setup, Now, Events);
			for (const EconomySim::FEvent& Event : Events)
			{
				if (Event.Type == EconomySim::EEventType::VisitorArrived)
				{
					Visited.insert(Event.OrderId);
				}
			}
			const std::vector<EconomySim::FOrder> Orders = Economy.Orders;
			for (const EconomySim::FOrder& Order : Orders)
			{
				if (Order.Status == EconomySim::EOrderStatus::Texted)
				{
					EconomySim::AnswerOrder(Economy, Selling.Setup, Order.Id, true, Events);
				}
			}
			Follow(Line, Floor(), CallersFromOrders(Floor(), Economy, Selling.Setup, Ahead), Now, Walk);
			EverybodyArrives(Line); // a body needs a few seconds; here they are quick
			if (KnocksNow(Line, Floor(), Now, false))
			{
				const int Order = AtDoor(Line)->Order;
				EXPECT_TRUE(Visited.count(Order) == 1, "a knock before the selling code's own visit, seed " + std::to_string(Seed));
				KnockedOrders.insert(Order);
			}
			for (const EconomySim::FEvent& Visitor : EconomySim::VisitorsAtDoor(Economy, Selling.Setup))
			{
				const FFigure* Body = Figure(Line, Visitor.OrderId);
				EXPECT_TRUE(Body != nullptr && !Body->bLeaving, "everybody at the door has a body, seed " + std::to_string(Seed));
				Waited += Body != nullptr && Body->Post != EPost::Door ? 1 : 0;
			}
			const int AtTheDoorNow = static_cast<int>(std::count_if(Line.Figures.begin(), Line.Figures.end(), [](const FFigure& Each) { return Each.Post == EPost::Door; }));
			EXPECT_TRUE(AtTheDoorNow <= 1, "one at the door at a time, seed " + std::to_string(Seed));
		}
		EXPECT_TRUE(!KnockedOrders.empty(), "somebody knocks, seed " + std::to_string(Seed));
	}
	EXPECT_TRUE(Waited > 0, "and in some runs somebody has to wait");
}
