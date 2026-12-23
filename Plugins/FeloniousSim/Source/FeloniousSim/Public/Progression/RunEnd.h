// When a run is over, and what its result card says, in plain C++: slice 8 of
// docs/proposals/perfect-weed-simulator.md. The rules of the endings are in
// Data/Story/README.md ("How the endings play").
//
// The end is a question, not a state: EndOf only looks at the money side. The tally
// is what the card counts over a run; feed it every batch of economy events and every
// harvest. TakeRunCard says when there is a card to show and keeps it, so playing on
// after "Keep playing" doesn't change what it said. The two numbers the stars need
// come from Data/Core/DT_RunCard.csv.

#pragma once

#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <cstdint>

namespace RunEndSim
{
	enum class EEnding : std::uint8_t
	{
		Running,
		Finished, // the last day is over and the rent isn't late
		Evicted
	};

	// One row of DT_RunCard.
	struct FRunCardRules
	{
		float GoodBudScore = 0.f; // a harvest of your own scoring this much or more is a good one
		double EarnedUSD = 0.0;   // money earned by the end of the last day that earns a star
	};

	// What the card counts, from the first morning on.
	struct FRunTally
	{
		EconomySim::FCents Earned = 0; // sales, tips, credit paid back and pre-rolls, up to the midnight that ends the last day
		int Bags = 0;                  // bags sold by then
		float Grams = 0.f;             // grams sold by then
		int CustomersLost = 0;         // walked out, gave up knocking or were sent away
		int RentsPaid = 0;             // the rent is the first bill; the others aren't counted
		int LateNights = 0;            // nights the rent went unpaid
		int Harvests = 0;
		float BestScore = 0.f;         // the best bud you grew yourself that was ready to sell; never the starting jar's
		PlantSim::EGrade BestGrade = PlantSim::EGrade::Shake;
	};

	// BestGrade means nothing while BestScore is 0 (no bud of your own was ready to judge):
	// show no grade then.
	struct FRunCard
	{
		EEnding Ending = EEnding::Running;
		int Day = 0;              // days played: the day before this morning once finished, the eviction's day, or today
		int Stars = 0;            // 0 to 3: one each for the three below, none if evicted
		bool bKeptRoom = false;   // the rent was never late, and nothing put you out
		bool bGoodBud = false;
		bool bEarnedEnough = false;
		int RentsPaid = 0;
		int RentsDue = 0;         // rents paid, and one more if the rent is unpaid now
		int LateNights = 0;
		double EarnedUSD = 0.0;
		double TargetUSD = 0.0;
		double CashUSD = 0.0;
		int Harvests = 0;
		float BestScore = 0.f;
		float GoodScore = 0.f;
		PlantSim::EGrade BestGrade = PlantSim::EGrade::Shake;
		int Bags = 0;
		float Grams = 0.f;
		int CustomersLost = 0;
		float LeftGrams = 0.f;    // still in the room
	};

	// The card as it was when the run ended.
	struct FKeptCard
	{
		bool bTaken = false;
		FRunCard Card;
	};

	// Evicted at once. Finished once day LastDay is over and the rent isn't late. LastDay
	// is DT_GameRules' DemoLengthDays; 0 never finishes.
	EEnding EndOf(const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup, int LastDay);

	// Adds what happened to the tally. Give it each event once. From the midnight that ends
	// LastDay on, sales, tips, repayments, pre-rolls and lost customers add nothing; 0 never stops.
	void CountEvents(FRunTally& Tally, const EconomySim::FEvents& Events, int LastDay);

	// A plant of your own was cut: its report card. It counts as a harvest either way,
	// but only bud that is ready to sell is judged.
	void CountHarvest(FRunTally& Tally, const PlantSim::FQuality& Quality);

	// Your own bud is ready to sell, or got better after the harvest, such as by drying or
	// curing. Bud that isn't bReadyToSell is ignored. Never for bud you didn't grow.
	void NoteOwnBud(FRunTally& Tally, const PlantSim::FQuality& Quality);

	// The card as things stand. LeftGrams is everything still in the room.
	FRunCard MakeRunCard(const FRunTally& Tally, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const FRunCardRules& Rules, int LastDay, float LeftGrams);

	// True once: the first time the run is over, when Kept takes its card. After that Kept is
	// left as it is, so playing on (or a later eviction, which has its own screen) can't
	// change what the card said. Ask after counting the events of each step, never before:
	// asked first, the last night's rent is missing from the card.
	bool TakeRunCard(FKeptCard& Kept, const FRunTally& Tally, const EconomySim::FEconomy& Economy, const EconomySim::FSetup& Setup,
		const FRunCardRules& Rules, int LastDay, float LeftGrams);
}
