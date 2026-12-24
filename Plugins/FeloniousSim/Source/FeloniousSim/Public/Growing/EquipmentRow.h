// The row type of DT_Equipment: every piece of gear, from the starter kit to room items and
// upgrades. The plant model reads the lamp columns.
//
// The CSV source is Data/Growing/DT_Equipment.csv at the top of the repository. Import it
// in the Content Browser (Import, pick the CSV, choose Equipment Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV. Version one
// needs it in build week 1.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "EquipmentRow.generated.h"

/** Where an item shows up in the shop and the room. */
UENUM(BlueprintType)
enum class EEquipmentCategory : uint8
{
	Space,
	Light,
	Airflow,
	Container,
	GrowMedium,
	Watering,
	Tool,
	Meter,
	Packaging,
	Storage,
	Security,
	Room
};

/** Starter: in the room or the starter kit on day 1. Consumable: used up. Tool: bought once. Upgrade: replaces something you have. Built: made with a recipe in DT_Recipes, never bought. */
UENUM(BlueprintType)
enum class EEquipmentKind : uint8
{
	Starter,
	Consumable,
	Tool,
	Upgrade,
	Built
};

/** One row of DT_Equipment. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FEquipmentRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice has this gear in play whatever its Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** Name in the shop and when you look at it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText DisplayName;

	/** Invented brand, or empty for things that came with the apartment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText Brand;

	/** Shop and room category. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	EEquipmentCategory Category = EEquipmentCategory::Tool;

	/** Starter, Consumable, Tool, Upgrade or Built. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	EEquipmentKind Kind = EEquipmentKind::Tool;

	/** Who sells it: Online (the phone shop), Plumber, PawnShop, or None for things you can't buy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FName SoldBy;

	/** Price in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	float PriceUSD = 0.f;

	/** First game day the shop offers it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	int32 AvailableFromDay = 1;

	/** Watts drawn while switched on. Feeds the electric bill and the circuit limit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Running")
	float PowerWatts = 0.f;

	/** Noise in decibels at one meter while running. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Running")
	float NoiseDb = 0.f;

	/** Lights only: the light right under the lamp at BestDistanceCm, where 1 is all a flowering plant wants. A plant can't use more, so a number a little above 1 only helps the pots beside it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float LightOutput = 0.f;

	/** Lights only: lamp-to-canopy distance in cm that gives LightOutput. Farther gives less light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float BestDistanceCm = 0.f;

	/** Lights only: closer than this, in cm, the top leaves burn. Always shorter than BestDistanceCm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float BurnDistanceCm = 0.f;

	/** Lights only: how wide the light spreads, for the pots beside the lamp (Growing/GrowLights.h). 100 is the normal spread; 200 reaches twice as far to the side. 0 for everything that isn't a lamp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float LightSpreadPercent = 0.f;

	/** Percent of the grow's smell this item stops from reaching the hallway. Several items stack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grow")
	float SmellReductionPercent = 0.f;

	/** Plant spots it gives. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grow")
	int32 PlantSlots = 0;

	/** Liters it holds: pot size, soil in the bag, water in the can, jar space. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grow")
	float SizeLiters = 0.f;

	/** Uses before it is used up. 0 means it lasts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grow")
	int32 Uses = 0;

	/** What else it does, by name (see the list in README.md), or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	FName Effect;

	/** How strong the effect is. Its unit depends on Effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	float EffectAmount = 0.f;

	/** A watering can: the share of one pot it pours each real second the player holds it. 0 for everything else. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Watering")
	float PourPotSharePerSecond = 0.f;

	/** A hanging lamp: centimeters above the soil it hangs on day 1. 0 for everything that doesn't hang. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanging")
	float HangStartCm = 0.f;

	/** The lowest the chain lets it hang, in centimeters above the soil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanging")
	float HangMinCm = 0.f;

	/** The highest the chain lets it hang, in centimeters above the soil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanging")
	float HangMaxCm = 0.f;

	/** One notch of the chain, in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hanging")
	float HangStepCm = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
