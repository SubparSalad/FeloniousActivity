// What a bud tells about its grow: what went well, what didn't, and what each thing costs
// at the door.
//
// A harvest is held against the best one the same strain could have given under the same
// lamp, and the difference is told in the order it happened: how the plant was kept, the
// hour it was cut, and the trim. The steps always add up to the harvest's own score, and
// their prices to what the bud is worth, so nothing the player is shown is left over. A
// flawless grow under a weak lamp is therefore never blamed for the lamp.
//
// Plain C++ without any Unreal types. Tested in Tests/BudStoryTests.cpp.

#pragma once

#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

namespace DaySim
{
	// What moved a bud's score, in the order it happened. Drying and curing get theirs here
	// when they can go wrong.
	enum class EBudCause : std::uint8_t
	{
		Grow, // the plant's care through flowering
		Cut,  // the hour it was cut
		Trim
	};
	inline constexpr int BudCauseCount = 3;

	enum class ECutTime : std::uint8_t
	{
		Unknown, // a harvest from before the game remembered
		Right,
		Early,
		Late
	};

	struct FBudStory
	{
		float BestScore = 0.f;             // what this strain could have been here, 0 to 100
		float ScoreAfter[BudCauseCount] = {}; // what was left of it after each cause. The last one is the harvest's own score
		float CareShare = 0.f;             // how the plant was kept against the best it could be, 0 to 1
		float TrimQuality = 0.f;           // 0 to 1
		ECutTime Cut = ECutTime::Unknown;
		PlantSim::ETrouble Trouble = PlantSim::ETrouble::None; // what held the plant back most. None with points lost: small things, such as a pot a bit too dry too often

		float Score() const { return ScoreAfter[BudCauseCount - 1]; }
		// The points of score this cause took, 0 or more.
		float Lost(EBudCause Cause) const
		{
			const int Index = static_cast<int>(Cause);
			return (Index == 0 ? BestScore : ScoreAfter[Index - 1]) - ScoreAfter[Index];
		}
	};

	// The best harvest this strain can give under this lamp: CarefulHarvest (DayModel.h), left on
	// the plant for as long as it still gains weight and is still on time. What amber takes inside
	// the window is set aside by TellBud. False, with OutBatch untouched, when the strain never
	// ripens or can't be cut.
	bool BestHarvest(const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, float TrimQuality,
		PlantSim::FBatch& OutBatch);

	// Holds a harvest against Best (BestHarvest, trimmed as well as hands can).
	// Where the player did better than Best, their own mark is the best, so no cause ever gives points.
	FBudStory TellBud(const PlantSim::FBatch& Batch, const PlantSim::FBatch& Best, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules);

	// The same story in money, for a bag of one size at its street price. Whole dollars, and
	// Best less every Lost is exactly Worth.
	struct FBudPrice
	{
		EconomySim::FCents Usual = 0; // the street price, for bud like the regulars' usual
		EconomySim::FCents Best = 0;
		EconomySim::FCents Lost[BudCauseCount] = {};
		EconomySim::FCents Worth = 0;
		EconomySim::FCents WorthPerGram = 0; // before the bag's price is rounded to dollars
	};

	// Package is an index into Setup.PackageSizes. All 0 for one that isn't there.
	FBudPrice PriceBud(const FBudStory& Story, const EconomySim::FSetup& Setup, const PlantSim::FRules& Rules, int Package);
}
