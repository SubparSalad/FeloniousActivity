// Joins the skills (SkillModel.h) to the growing, crafting and selling models: what
// the player does there gives practice, and what their levels give reaches those models.
//
// None of those models knows about skills. The game calls them as before and calls
// these beside them, on the server:
// - Growing: PracticeEvent with GameEvent::PlantWatered, PlantChecked and
//   PlantHarvested when the player does it, and PracticePlantHour after each hour the
//   plant grows. LookAhead and GuessHarvest are what a good grower can tell by looking.
// - Crafting: CrafterFor before a craft, PracticeCraft after it.
// - Selling: CharmFor into EconomySim::OfferBag and AnswerHaggle, and PracticeSelling
//   with the events they sent.
//
// With skills switched off (version one) all of it gives an unskilled player.
// Plain C++, no Unreal headers.

#pragma once

#include "Crafting/CraftModel.h"
#include "Economy/EconomyModel.h"
#include "Growing/GrowProblems.h"
#include "Growing/PlantModel.h"
#include "Progression/SkillModel.h"

#include <cstdint>

namespace SkillSim
{
	// The shared game events the models here can already send. The rest of
	// DT_SkillXp's events come with the systems that fire them.
	namespace GameEvent
	{
		inline constexpr const char* PlantWatered = "Grow.Plant.Watered";
		inline constexpr const char* PlantChecked = "Grow.Plant.Checked";
		inline constexpr const char* PlantStageChanged = "Grow.Plant.StageChanged";
		inline constexpr const char* PlantHarvested = "Grow.Plant.Harvested";
		inline constexpr const char* PlantRecovered = "Grow.Plant.Recovered";
		inline constexpr const char* JarOpened = "Cure.Jar.Opened";
		inline constexpr const char* SaleCompleted = "Sale.Completed";
		inline constexpr const char* SaleHaggled = "Sale.Haggled";
		inline constexpr const char* CustomerReferred = "Customer.Referred";
		inline constexpr const char* CustomerMet = "Customer.Met"; // sent when the player opens the door to a new face
		inline constexpr const char* KnockPassed = "Heat.Knock.Passed";
		inline constexpr const char* GearRepaired = "Gear.Repaired"; // sent when GearSim::Repair says it worked
	}

	// ---- Growing

	// Whether something is hurting the plant now: thirst, soaked roots, hunger or burnt tips, and
	// from demo version 4 any problem in Troubles that can be seen on it (GrowProblems.h).
	bool IsInTrouble(const PlantSim::FPlant& Plant, const PlantSim::FRules& Rules,
		const PlantSim::FPlantTroubles& Troubles = PlantSim::FPlantTroubles());

	// After an hour of growing: a new stage (but not a death) and a plant brought back from
	// trouble are practice. Before is the plant as it was before the hour; PlantEvents is
	// what PlantSim::AdvanceGameHour returned. From demo version 4 the last two are what was
	// wrong with it before and after the hour, so curing mites or mold is practice too.
	void PracticePlantHour(FSkills& Skills, const FData& Data, const PlantSim::FPlant& Before, const PlantSim::FPlant& After,
		std::uint32_t PlantEvents, const PlantSim::FRules& Rules, FMinute Minute, FPractices& Out,
		const PlantSim::FPlantTroubles& TroublesBefore = PlantSim::FPlantTroubles(),
		const PlantSim::FPlantTroubles& TroublesAfter = PlantSim::FPlantTroubles());

	// The lamp over the plant, for looking ahead.
	struct FLampSetup
	{
		PlantSim::FLamp Lamp;
		float HeightAboveSoilCm = 0.f;
		bool bOn = false;
	};

	// What a skilled grower sees coming if nothing is done: in-game hours until each problem
	// starts, 0 if it already has, or -1 if it isn't due within the warning their level gives.
	struct FOutlook
	{
		int HoursToThirst = -1; // the leaves start to droop
		int HoursToBurn = -1;   // the leaf tips start to burn
		int HoursToRot = -1;    // the roots have been soaked too long
	};
	FOutlook LookAhead(const FPerks& Perks, const PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain,
		const PlantSim::FRules& Rules, const FLampSetup& Lamp);

	// The same in a closet with air (demo version 4), where hot, dry air empties a pot sooner. Runs a
	// copy of the closet ahead with everything in it left as it is now. Pots are all its pots, as for
	// PlantSim::AdvanceGrowRoom, and Which is the one being looked at.
	FOutlook LookAheadInRoom(const FPerks& Perks, const PlantSim::FGrowRoom& Room, const PlantSim::FRoomPot* Pots, int PotCount, int Which,
		const PlantSim::FRoomGear& Gear, const FLampSetup& Lamp, const PlantSim::FRules& Rules,
		const PlantSim::FRoomRules& RoomRules, const PlantSim::FProblemRules& Problems);

	// The same for buds drying or in a jar: hours until mold starts, 0 or -1.
	int HoursToMold(const FPerks& Perks, const PlantSim::FBatch& Batch, const PlantSim::FRules& Rules, float DryingSpeed);

	// What the grower thinks the plant would weigh, dry, if it were cut now. The guess misses by up
	// to HarvestGuessError of the real weight, always the same way for the same plant, so looking
	// again can't narrow it down. PlantId is any number that stays with the plant.
	struct FHarvestGuess
	{
		bool bKnows = false; // false: no skill for it yet, or nothing to cut
		float Grams = 0.f;
	};
	FHarvestGuess GuessHarvest(const FPerks& Perks, const PlantSim::FPlant& Plant, const PlantSim::FStrain& Strain,
		const PlantSim::FRules& Rules, std::uint32_t PlantId);

	// ---- Crafting

	// The crafter the crafting model needs: this player's crafting skills and their steadiness.
	CraftSim::FCrafter CrafterFor(const FSkills& Skills, const FData& Data, float Steadiness = 1.f);

	// After a craft, in place of CraftSim::AddPractice: repeats and the self-taught cap count here.
	void PracticeCraft(FSkills& Skills, const FData& Data, const char* RecipeRow, const CraftSim::FCraftResult& Result,
		FMinute Minute, FPractices& Out);

	// ---- Selling

	// The seller the selling model needs: what this player's Charm does at the door.
	EconomySim::FCharm CharmFor(const FSkills& Skills, const FData& Data);

	// Every sale, every haggle that ended in one and every friend a regular sends is practice.
	// Meeting a new buyer isn't read from here: a knock slept through teaches nothing, so the
	// door sends CustomerMet.
	void PracticeSelling(FSkills& Skills, const FData& Data, const EconomySim::FEvents& Events, FPractices& Out);
}
