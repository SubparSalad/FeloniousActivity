// Automated tests for saving and loading the road (section 62).
// Run them with: bash Tools/test-sim.sh
//
// That every value of it comes back, and that damaged copies are refused, is checked for every
// section at once in SaveCoverageTests.cpp. Here:
//   - months of deliveries, drives, dead lights and traffic stops end the same with the game
//     closed and opened again all along, even while an officer is at the window;
//   - cars and customers are saved by name, so a new row in a table never swaps them;
//   - numbers that would break the model are refused.

#include "RoadData.h"
#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "SaveSamples.h"
#include "TestFramework.h"

#include "Road/RoadModel.h"
#include "Saving/RoadSaveSections.h"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace RoadSim;
using SaveSim::ReadRoad;
using SaveSim::WriteRoad;
namespace Play = SimTest::PlayRoad;

SIM_TEST("road save: months of deliveries, drives and traffic stops end the same with the game closed after every 1, 7 or 50 things")
{
	EXPECT_TRUE(SimTest::SaveTables().Road.Problems.empty() && Play::Tables().Rules.bEnabled, "there is a road in these rules");
	const FRoad Start = NewRoad(Play::Tables(), 11, 7 * 60);
	const int Steps = 5000;
	for (const int Every : { 1, 7, 50 })
	{
		const std::string Different = SimTest::DiffersAfterReloads(Start, Steps, Every, &Play::Step, &Play::Reload);
		EXPECT_TRUE(Different.empty(), "closed after every " + std::to_string(Every) + ": " + Different);
	}

	// The months were worth comparing: lights went out, officers asked, and doors opened.
	FRoad Played = Start;
	std::string All;
	for (int Number = 1; Number <= Steps; ++Number)
	{
		Play::Step(Played, Number, All);
	}
	for (const char* Something : { "stop ends 1", "home 0", "door", "fixed", "event 0", "event 1", "event 2", "event 3", "event 4", "event 5" })
	{
		EXPECT_TRUE(All.find(Something) != std::string::npos, std::string("the script led to: ") + Something);
	}

	// And the check can tell: a car whose parts are as good as new after a reload would never break.
	const std::string Forgetful = SimTest::DiffersAfterReloads(Start, Steps, 7, &Play::Step, [](const FRoad& In, FRoad& Out)
	{
		const bool bLoaded = Play::Reload(In, Out);
		for (FVehicle& Vehicle : Out.Vehicles)
		{
			Vehicle.Meters = 0.0;
		}
		return bLoaded;
	});
	EXPECT_TRUE(!Forgetful.empty(), "a save that forgot how far a car has driven would be noticed");
}

SIM_TEST("road save: cars and customers are saved by name, and one the game no longer has is left out")
{
	const FRoad Road = SimTest::SaveSample::Road();
	const SaveSim::FRoadNames Today = { { "Bike", "OldCar" }, { "Ana", "Bo" } };
	const SaveSim::FSection Saved = WriteRoad(Road, Today);

	const SaveSim::FRoadNames Later = { { "Van", "OldCar", "Bike" }, { "Bo", "Ana" } };
	FRoad Back;
	std::string Problem;
	EXPECT_TRUE(ReadRoad(Saved, Later, Back, Problem), "it loads with the tables in another order: " + Problem);
	EXPECT_TRUE(FindVehicle(Back, 1) && FindVehicle(Back, 1)->Row == 2 && FindVehicle(Back, 4) && FindVehicle(Back, 4)->Row == 1, "the bike is a bike, and the car is a car");
	EXPECT_TRUE(FindDelivery(Back, 11) && FindDelivery(Back, 11)->Customer == 1, "and Ana is still the one waiting");

	const SaveSim::FRoadNames Without = { { "OldCar" }, { "Bo" } };
	EXPECT_TRUE(ReadRoad(Saved, Without, Back, Problem) && !FindVehicle(Back, 1) && FindVehicle(Back, 4) && !FindDelivery(Back, 11) && Back.NextVehicle == Road.NextVehicle,
		"without the bike and Ana, the car stays, and nothing gets the bike's number");
}

SIM_TEST("road save: a stop whose reason the game no longer has is over, and the rest of the run goes on")
{
	const FRoad Road = SimTest::SaveSample::Road();
	const SaveSim::FSection Saved = WriteRoad(Road, Play::Names());
	const char* Reason = ReasonNames[static_cast<int>(Road.Travelers[0].Stop.Reason)];
	int Stopped = 0;
	int Over = 0;
	for (const auto& [Text, Payload] : SimTest::WithEachNameChanged(Saved.Payload))
	{
		FRoad Back;
		std::string Problem;
		SaveSim::FSection Renamed = Saved;
		Renamed.Payload = Payload;
		EXPECT_TRUE(Text != Reason || ReadRoad(Renamed, Play::Names(), Back, Problem), "it loads: " + Problem);
		if (Text == Reason)
		{
			const FTraveler& Then = Road.Travelers[0];
			const FTraveler& Now = Back.Travelers[0];
			EXPECT_TRUE(Now.bOut && Now.Handed == Then.Handed && Now.Stops == Then.Stops && Now.NoStopBefore == Then.NoStopBefore, "the player is still out, with what they handed over");
			// The name is there three times: why they were stopped, what else was true, and what is on the ticket.
			(Now.Stop.Step == EStep::None ? Over : Stopped)++;
			EXPECT_TRUE(Now.Stop.Step != EStep::None || (Now.Stop.Reason == EReason::Count && Now.Stop.OnTicket == 0 && Now.Stop.Vehicle == 0), "a stop that is over leaves nothing behind");
		}
	}
	EXPECT_TRUE(Over == 1 && Stopped >= 1, "without the reason itself the stop is over, and otherwise it goes on: " + std::to_string(Over) + ", " + std::to_string(Stopped));

	FRoad NoReason = Road;
	NoReason.Travelers[0].Stop.Reason = EReason::Count;
	FRoad Back;
	std::string Problem;
	EXPECT_TRUE(ReadRoad(WriteRoad(NoReason, Play::Names()), Play::Names(), Back, Problem) && Back.Travelers[0].Stop.Step == EStep::None && Back.Travelers[0].bOut,
		"the same for a damaged save with no reason at all: ending that stop would read past the list of reasons");
}

SIM_TEST("road save: a fault the save has never heard of never breaks that car, instead of breaking it at once")
{
	const FRoad Road = SimTest::SaveSample::Road();
	const SaveSim::FSection Saved = WriteRoad(Road, Play::Names());
	const char* Part = ReasonNames[static_cast<int>(EReason::BrokenTailLight)];
	int Parts = 0;
	for (const auto& [Text, Payload] : SimTest::WithEachNameChanged(Saved.Payload))
	{
		FRoad Back;
		std::string Problem;
		SaveSim::FSection Renamed = Saved;
		Renamed.Payload = Payload;
		if (Text != Part || !ReadRoad(Renamed, Play::Names(), Back, Problem))
		{
			continue;
		}
		for (int Slot = 0; Slot < MaxVehicles; ++Slot)
		{
			const double Then = Road.Vehicles[Slot].BreaksAt[static_cast<int>(EReason::BrokenTailLight)];
			const double Now = Back.Vehicles[Slot].BreaksAt[static_cast<int>(EReason::BrokenTailLight)];
			if (Then != Now)
			{
				++Parts;
				EXPECT_TRUE(Now < 0.0, "the part never goes, where the save said " + std::to_string(Then));
			}
		}
	}
	EXPECT_TRUE(Parts > 0, "a car had that part");
}

SIM_TEST("road save: a road with broken numbers is refused, and what was loaded stays as it was")
{
	const auto Refused = [](const std::string& What, auto&& Break)
	{
		FRoad Road = SimTest::SaveSample::Road();
		Break(Road);
		FRoad Out;
		Out.NextVehicle = 5;
		std::string Problem;
		EXPECT_TRUE(!ReadRoad(WriteRoad(Road, Play::Names()), Play::Names(), Out, Problem) && !Problem.empty() && Out.NextVehicle == 5 && !FindVehicle(Out, 4), What + " is refused");
	};
	constexpr double NotANumber = std::numeric_limits<double>::quiet_NaN();
	Refused("a distance that isn't a number", [](FRoad& Road) { Road.Vehicles[2].Meters = NotANumber; });
	Refused("a part that breaks at no number", [](FRoad& Road) { Road.Vehicles[2].BreaksAt[0] = NotANumber; });
	Refused("two cars with one number", [](FRoad& Road) { Road.Vehicles[2].Id = Road.Vehicles[0].Id; });
	Refused("suspicion that isn't a number", [](FRoad& Road) { Road.Travelers[0].Stop.Suspicion = std::numeric_limits<float>::quiet_NaN(); });
	Refused("a clock from before the game", [](FRoad& Road) { Road.Minute = -1; });
}
