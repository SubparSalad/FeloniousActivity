// The Unreal side of the genetics rules: the row type of the data table
// DT_GeneticsRules, one row per preset with the same row name as in DT_PlantRules.
//
// The CSV source is Data/Growing/DT_GeneticsRules.csv. Import it in the Content
// Browser (Import, pick the CSV, choose the row type Plant Genetics Rules Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV.
//
// Each row property here has the same name as a CSV column and as a field in
// StrainGenetics.h. Tools/test-sim.sh fails if they drift apart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Growing/StrainGenetics.h"
#include "StrainGeneticsRows.generated.h"

/** The genetics rules for one preset, such as Demo: a row of DT_GeneticsRules. Days are biological days. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPlantGeneticsRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The first demo version that may load this row. Earlier builds treat genetics as off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches")
	int32 Version = 1;

	/** Plants get their own genes: seeds differ, clones copy, males and crosses happen. Off means every plant is exactly its strain row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches")
	bool bStrainGenetics = false;

	/** Breeding on purpose: sex reversal and feminized seeds (Update 1). Needs Strain Genetics on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches")
	bool bPlayerBreeding = false;

	/** Every seed from a packet is female and smells as its packet says. Off means each seed takes its chances. Needs Strain Genetics on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches")
	bool bTrueToType = false;

	/** How far sprouting time spreads across plants of a strain with Stability 0, as a share (one standard deviation). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float GerminationDaysSpread = 0.f;

	/** How far the seedling stage spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float SeedlingDaysSpread = 0.f;

	/** How far the veg stage spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float VegDaysSpread = 0.f;

	/** How far flowering time spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float FloweringDaysSpread = 0.f;

	/** How far the ripe window spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float RipeWindowDaysSpread = 0.f;

	/** How far vigor (frame growth) spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float FrameGrowthPerDaySpread = 0.f;

	/** How far height spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float HeightAtFullFrameCmSpread = 0.f;

	/** How far yield spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float MaxDryYieldGramsSpread = 0.f;

	/** How far potency spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float PotencyPercentSpread = 0.f;

	/** How far aroma spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float AromaPotentialSpread = 0.f;

	/** How far hardiness spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float HardinessSpread = 0.f;

	/** How far water use spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float WaterUsePerGameDaySpread = 0.f;

	/** How far food use spreads, as a share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Spread")
	float FeedUsePerGameDaySpread = 0.f;

	/** Every seed's own luck, as a share of each spreading trait (one standard deviation). Clones keep their mother's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seeds")
	float PhenotypeNoise = 0.f;

	/** Vigor lost per unit of inbreeding; a cross of different strains gains vigor the same way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seeds")
	float InbreedingVigorLoss = 0.f;

	/** The best harvest of a plant that flowers by age, as a share of what the same genes give on one that waits for long nights. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seeds")
	float AutoflowerYieldShare = 0.f;

	/** Chance a seed is female when the pollen came from a male. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seeds")
	float RegularFemaleChancePercent = 0.f;

	/** Chance a seed is female when the pollen came from a sex-reversed female. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Seeds")
	float FeminizedFemaleChancePercent = 0.f;

	/** How dominant the peppery-citrus scent is; the more dominant of a plant's two scents shows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scent")
	float DominancePepperyCitrus = 0.f;

	/** How dominant the earthy-pine scent is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scent")
	float DominanceEarthyPine = 0.f;

	/** How dominant the fruity-herbal scent is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scent")
	float DominanceFruityHerbal = 0.f;

	/** Share of flowering before a male sheds pollen: the window to spot and remove it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Males")
	float PollenFromFlowerProgress = 0.f;

	/** Share of bud growth that goes into seeds once a plant is pollinated. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Males")
	float SeededYieldLoss = 0.f;

	/** Potency share lost if pollinated on the first day of flowering, less if later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Males")
	float SeededPotencyLoss = 0.f;

	/** Seeds per gram of buds grown after pollination. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Males")
	float SeedsPerSeededGram = 0.f;

	/** Biological days from the pollen until her seeds can sprout. 0: they always can. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Males")
	float SeedRipeDays = 0.f;

	/** Biological days a cutting takes to root; replaces sprouting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clones")
	float CloneRootDays = 0.f;

	/** Share of the strain's SeedlingDays a rooted cutting still spends as a seedling. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clones")
	float CloneSeedlingShare = 0.f;

	/** How much each cutting tires the mother, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clones")
	float CloneFatiguePerCut = 0.f;

	/** Tiredness a mother loses per biological day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clones")
	float MotherRecoveryPerDay = 0.f;

	/** Vigor share a cutting from a fully tired mother lacks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clones")
	float TiredMotherVigorLoss = 0.f;

	/** The same numbers in the form the genetics model uses. */
	PlantSim::FGeneticsRules ToModel() const;
};
