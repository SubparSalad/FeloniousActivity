// The air of a grow space, in plain C++: how hot, how damp and how still it is in
// the closet or the tent, and what that does to the pots and the drying buds.
//
// Like PlantModel.h, this file and GrowRoom.cpp include no Unreal headers, so the
// automated tests (Plugins/FeloniousSim/Tests) can run years of it without the engine.
//
// The air arrives in demo version 4, switched by a row of DT_GrowRoomRules. Before
// that a room has no air at all, and plants and harvests play exactly as they did.
//
// How it works, in short. Once per in-game hour:
// - Every watt of light and gear ends up as heat. The heat leaks out through the
//   walls and the door, or an exhaust fan carries it out. A strong lamp in a shut
//   closet gets hot.
// - Most of the water a plant drinks comes back out into the air. It leaves with the
//   air that swaps in and out: a little through the gaps, a lot through an open door
//   or an exhaust fan.
// - Warm air holds more water than cool air. So when the lamp goes off and the
//   closet cools, the same air is suddenly much damper. That is when mold starts.
// - How thirsty the air is ("dryness") decides how fast the soil dries and how fast
//   harvested buds do.
//
// The air settles toward where it is heading and never past it, so no combination of
// gear, doors and lamps can make it swing wildly or go below nothing.
//
// Mold, pests and feeding problems, which grow in this air, are in GrowProblems.h.
// Gear that breaks is not in here: a dead fan is simply a fan that moves no air.

#pragma once

#include "Growing/PlantModel.h"

namespace PlantSim
{
	// The rules of the air for one realism preset: a row of DT_GrowRoomRules, with the
	// same row name as the preset's row in DT_PlantRules (VersionOne, Demo, Standard).
	struct FRoomRules
	{
		// Switches
		int Version = 0;            // the first demo version that may use this row's air and problems
		bool bGrowProblems = false; // the room has air, and pests, mold and feeding problems. Off means nothing changes

		// The air outside the closet: the studio's own
		float OutsideTempC = 0.f;
		float OutsideHumidity = 0.f; // 0 to 1

		// The space
		float RoomCubicMeters = 0.f;     // the size of the closet
		float HeatLossShut = 0.f;        // watts that leak out per degree the closet is warmer than the studio, door shut
		float HeatLossOpen = 0.f;        // the same with the door open
		float HeatHeld = 0.f;            // watt hours it takes to warm the closet and everything in it by one degree
		float AirSwapsShut = 0.f;        // how many times an hour the closet's air is replaced through the gaps
		float AirSwapsOpen = 0.f;        // the same with the door open
		float AirSwapsPerCoolingWatt = 0.f; // extra swaps an hour for each watt of heat an exhaust fan carries out
		float FullAirflow = 0.f;         // this much Airflow stirs the closet completely; the clip fan gives 1

		// Water
		float PotLiters = 0.f;           // water a full pot holds that can end up in the air
		float SoilDryingKpa = 0.f;       // air this thirsty dries the soil at the speed in DT_PlantRules
		float SoilDryingLeast = 0.f;     // the slowest and fastest the air can make the soil dry,
		float SoilDryingMost = 0.f;      // as multiples of that speed

		// Drying buds
		float BudDryingKpa = 0.f;        // air this thirsty dries buds at speed 1 (IdealDryDays in DT_PlantRules)
		float StillAirDrying = 0.f;      // share of that speed when the air doesn't move at all

		// Pests and mold (DT_GrowProblems has one row for each)
		float ProblemPressure = 0.f;     // how eager they all are: 1 is normal, and it's a realism setting
		float ProblemSpeed = 0.f;        // how fast they live and die: 1 suits plants that grow ten times faster than real; faster plants need faster pests
		float HardinessHelps = 0.f;      // share of their growth that a strain with Hardiness 100 stops
		float StressHelps = 0.f;         // how much faster they grow on a fully stressed plant (1 is twice as fast)

		// The soil's pH: 7 is neutral, below it is sour. Outside the band the roots can't use the food in the soil
		float StartPh = 0.f;             // fresh potting mix
		float PhLow = 0.f;               // the band where roots feed well...
		float PhHigh = 0.f;
		float PhLockoutSpan = 0.f;       // ...and how far outside it no food gets through at all
		float TapWaterPh = 0.f;          // water from the studio's tap (WaterQuality 0)
		float GoodWaterPh = 0.f;         // the best water there is (WaterQuality 100)
		float PhPerPot = 0.f;            // share of the way the soil moves toward the water's pH per full pot poured
		float PhDropPerFeed = 0.f;       // pH lost per unit of plant food

		// Leaf spray
		float ResidueFadePerDay = 0.f;   // how much of it wears off per in-game day
		float ResidueTaint = 0.f;        // points of safety and smoothness that a full coat costs at harvest

		// The harvest
		int SoakedHarvestVersion = 0;    // the demo version from which a plant cut in a soaked pot gives some mold
		float SoakedHarvestMoldDays = 0.f; // that mold, in days, for a pot as wet as it gets
		float MoldSpread = 0.f;          // while a batch with mold is damp, each drying day adds this many days of mold
		float PickOverLoss = 0.f;        // share of a batch thrown away per day of mold when it's picked over
		float PickOverLeaves = 0.f;      // share of the mold that picking over misses
		float JarDampActivity = 0.f;     // a jar damper than this smells of it, before mold shows
		float JarMoldPace = 0.f;         // how fast a damp jar molds, as a share of the pace in DT_PlantRules. Fast plants need less than 1
		float BadBatchSafety = 0.f;      // below this Safety score anyone can see the batch is bad
	};

	// The rules as the version being played uses them. Before the row's Version the switch is
	// off, and before its SoakedHarvestVersion no harvest gives mold and no batch counts as bad.
	// Load a row through this once, and pass the result to everything else here.
	FRoomRules PlayedRoomRules(const FRoomRules& Row, int DemoVersion);

	// What is running in the room this hour. The game fills it from DT_Equipment.
	struct FRoomGear
	{
		float LampWatts = 0.f;    // the lamp's PowerWatts
		bool bLampOn = false;
		float GearWatts = 0.f;    // PowerWatts of everything else that is running
		float CoolingWatts = 0.f; // heat an exhaust fan carries out (CoolingWatts in DT_Equipment)
		float Airflow = 0.f;      // how much fans stir the air: 0 is still, 1 is the clip fan (Airflow in DT_Equipment)
		bool bDoorOpen = false;
	};

	// The air of one closet or tent. Lives on the server and is saved with the game.
	struct FRoomAir
	{
		float TemperatureC = 0.f;
		float VaporKpa = 0.f; // the water in the air, as the pressure it adds
		float Stir = 0.f;     // 0 is still air, 1 is well stirred
	};

	// The closet as it is before anything runs in it: the studio's air, standing still.
	FRoomAir NewRoomAir(const FRoomRules& Rules);

	// Runs one in-game hour of the room's air. PotWaterLost is the water all its pots gave
	// off in the last hour, as shares of a full pot. Gear or water that isn't a real number
	// counts as none.
	void AdvanceRoomAir(FRoomAir& Air, const FRoomRules& Rules, const FRoomGear& Gear, float PotWaterLost);

	// How damp the air is, 0 to 1: what a humidity meter shows.
	float Humidity(const FRoomAir& Air);

	// How thirsty the air is, in kPa: the room left in it for more water. Growers call it VPD.
	float DrynessKpa(const FRoomAir& Air);

	// How fast this air dries the soil, as a multiple of the speed in DT_PlantRules.
	float SoilDrying(const FRoomAir& Air, const FRoomRules& Rules);

	// How fast this air dries buds on the line: the DryingSpeed of AdvanceBatchGameHour.
	float BudDryingSpeed(const FRoomAir& Air, const FRoomRules& Rules);
}
