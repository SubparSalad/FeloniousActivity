// Pre-rolls, in plain C++: a product rolled from buds of the lowest grade, Shake, and sold
// at the door for a small fixed price. Demo version 4, crafting idea C22, next to grades (#259).
//
// Why they exist: your phone has one price per gram for everything, and regulars pay so much
// less for Shake that it only sells in a bag if you drop the price of your good product too.
// A pre-roll has its own price, so a harvest that went wrong is still worth something. Better
// buds are always worth more in a bag, so nobody has a reason to grow Shake on purpose, and
// only Shake can be rolled.
//
// It is only a product to sell. Nobody in the game uses one, and it does nothing for the
// player but bring in a few dollars (content rule 3).
//
// Who buys: a regular who is at the door for their order. They pay with change, the money too
// small for another of their usual bags, so an extra never takes the place of a bag. What
// they owe you comes first. A few per visit, and no haggling.
//
// How the game uses it, on the server:
//   1. The Roll_PreRolls recipe through CraftSim, then Roll with its result. The game uses up
//      the papers, like any other input. Roll takes the buds.
//   2. With a customer at the door, before the bag: WillBuy says how many they'd take, and
//      SellAtDoor sells them.
//   3. The PreRollsSold event is a sale like any other, so HeatSim::RecordSale should hear
//      about it when the buyer is undercover.
//
// The numbers are in Data/Economy/DT_PreRollRules.csv. No Unreal headers, like the other models.

#pragma once

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <cstdint>

namespace PreRollSim
{
	using EconomySim::FCents;

	// One row of DT_PreRollRules.
	struct FRules
	{
		float PriceUSD = 0.f;     // what one sells for, always
		float MostPerVisit = 0.f; // the most one customer takes in one visit
	};

	// Everything the model reads from the data tables.
	struct FData
	{
		bool bEnabled = false; // on when the rules and the recipe have a Version this build's demo has reached
		FRules Rules;
		float ShakeGrams = 0.f; // the buds one craft takes: Input1Amount of the Roll_PreRolls recipe
	};

	// Pre-rolls kept together.
	struct FPile
	{
		int Count = 0;
		float Safety = 100.f; // the worst Safety score of any buds in it: one moldy batch spoils the pile
	};

	enum class EResult : std::uint8_t
	{
		Done,
		Off,         // this demo version has no pre-rolls
		NothingMade, // the craft made nothing
		NotDry,      // the buds are too damp to sell in any form
		NotShake,    // the buds are too good: they sell for more in a bag
		NotEnough    // there aren't that many grams left in the batch
	};

	// Whether this batch can be rolled right now. Done means yes.
	EResult CanRoll(const FData& Data, const PlantSim::FBatch& Batch, const PlantSim::FRules& PlantRules);

	// How many hold together, out of what the recipe makes: the work's finish decides.
	int HowMany(const CraftSim::FCraftResult& Work);

	// Takes the recipe's grams out of the batch and adds what held together to the pile. Work is
	// the craft of its recipe. Changes nothing unless it returns Done.
	EResult Roll(FPile& Pile, const FData& Data, PlantSim::FBatch& Batch, const PlantSim::FRules& PlantRules, const CraftSim::FCraftResult& Work);

	// How many the customer at the door for this order would still take, however many you have.
	// 0 when nobody is there, while they haggle over the bag, and while there are no pre-rolls.
	int WillBuy(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, int OrderId, const FData& Data);

	// Offers the customer at the door up to Offered pre-rolls from the pile. They take what they
	// want at the fixed price, and still want the bag they came for. Answers the door, like
	// offering a bag. Returns how many were sold.
	int SellAtDoor(EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, int OrderId, FPile& Pile, int Offered, const FData& Data,
		EconomySim::FEvents& OutEvents);
}
