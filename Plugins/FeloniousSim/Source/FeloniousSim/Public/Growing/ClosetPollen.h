// One air: pollen spreads between the pots that share it, in plain C++ with no
// Unreal headers, like StrainGenetics.h.
//
// StrainGenetics.h knows what happens when pollen from one plant reaches another
// (Pollinate). This file decides which plant's pollen reaches which. The rules are
// 3, 4 and 7 of docs/proposals/your-own-cross.md: a pulled male gives no pollen,
// an open one seeds every flowering female in his air that has no seeds yet, and
// the first pollen to reach a plant is the only one that counts.
//
// Call SpreadPollen once per in-game hour, after every plant has had its hour.
// It remembers nothing from one hour to the next, so there is nothing to save.

#pragma once

#include "Growing/StrainGenetics.h"

#include <vector>

namespace PlantSim
{
	// One pot as the air sees it. It points at the pot's own plant and genes.
	struct FPotInAir
	{
		int Pot = 0;                   // the pot's number, different for every pot
		int Air = 0;                   // pots with the same number stand in the same air
		const FPlant* Plant = nullptr; // null: the pot is empty
		FPlantGenes* Genes = nullptr;  // null: the pot is empty
	};

	// A pot whose plant became seeded, and the pot the pollen came from.
	struct FPollinated
	{
		int Pot = 0;
		int FatherPot = 0;
	};

	// Spreads this hour's pollen. In each air, one of the plants that shed
	// (ShedsPollen) is the father: a male before a female with a few male flowers on
	// her, then the one that has been in flower longest, then the lowest pot number.
	// His pollen reaches every flowering female in the same air that has no seeds yet.
	// The order of the list makes no difference.
	//
	// Returns the pots that became seeded this hour, lowest number first, each with its
	// father's, so the game can tell the player and note whose seeds they are
	// (PollenLanded in CrossBook.h). Empty when nothing happened.
	std::vector<FPollinated> SpreadPollen(const std::vector<FPotInAir>& Pots, const FGeneticsRules& Rules);
}
