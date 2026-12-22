// The road in the save: section 62, what the players ride, the orders people wait for at
// their doors, and each player's run and traffic stop (Road/RoadModel.h). One per save:
// everyone in the host's run shares the cars and the orders. The first release with a road is
// stage 3 of the roadmap; until then the game leaves this section out, and a missing section
// loads as nothing to ride and nobody waiting (RoadSim::NewRoad).
//
// It holds the whole model, with the distance each part of a car will break at and the road's
// random stream, so a reload can't re-roll a stop or a dead tail light. Speeds, tickets and
// how often parts break are tuning numbers: they come from the data tables when the game loads.
//
// Vehicles are saved by their DT_Vehicles row name and customers by their DT_Customers row
// name. A car whose row is gone, and an order from someone the game no longer has, are left out.
//
// Players are saved by their place at the table, 0 to 3: whose name a car is in, and whose run
// is whose. In co-op each player must get the same place back when the run is loaded.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Road/RoadModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t RoadVersion = 1;

	// The row names behind the numbers in the model.
	struct FRoadNames
	{
		std::vector<std::string> Vehicles;  // DT_Vehicles, in the order of RoadSim::FData::Vehicles
		std::vector<std::string> Customers; // DT_Customers, in the order of the selling model's customers
	};

	FSection WriteRoad(const RoadSim::FRoad& Road, const FRoadNames& Names);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadRoad(const FSection& Section, const FRoadNames& Names, RoadSim::FRoad& Out, std::string& OutProblem);
}
