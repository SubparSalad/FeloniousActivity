# Row structs for the data tables

Unreal needs a **row struct** for each data table: a C++ struct whose properties have the same names as the CSV's columns. This file holds the structs for tables no simulation reads yet, ready to paste in when the Unreal project's `Source/` folder exists (week 1, "the empty data tables are wired in"). It is also the column reference: every column has a one-line comment that says what it means and its unit.

Tables that a simulation reads have their structs in the Felonious Sim plugin instead, next to the code that reads them: `DT_PlantStrains` and `DT_PlantRules` in `Public/Growing/PlantDataRows.h`, and the game rules and economy tables as listed [below](#coregamerulesrowh-and-economyeconomydatarowsh-in-the-felonious-sim-plugin).

How to add them:

1. Create each header at the path in its heading, under `Source/FeloniousActivity/`.
2. Run `bash Tools/generate-project-files.sh`, then `bash Tools/build-editor.sh` with the editor closed.
3. Open the editor and import the CSVs as described in [README.md](README.md#import-a-table-into-unreal).

Rules that keep the CSVs and the structs in step:

- A property name must match its column header exactly, including case.
- Adding a column means changing three places in the same commit: the CSV, its struct (in the plugin for tables a simulation reads, otherwise here and in `Source/`), and the table's entry in `TABLES` in [`Tools/check-data.py`](../Tools/check-data.py).
- References to rows in other tables are `FName`s holding a row name, and `None` means "no row".
- Prices are in dollars as typed in the CSV. Game code converts them to whole cents (`int64`) when it loads them, so money never drifts by fractions of a cent: `FMath::RoundToInt64(PriceUSD * 100.0)`.
- Columns named in this file and not yet used by any system are still imported. Game code simply ignores them until the version that needs them is built.

## Core/GameRulesRow.h and Economy/EconomyDataRows.h: in the Felonious Sim plugin

These structs live in the Felonious Sim plugin, so the plugin's components can read them (a plugin can't see types in the game module). Don't paste them into `Source/`; they come with the plugin. Each file is the column reference for its tables, with a one-line comment on every column:

| Tables | Row structs | File |
| --- | --- | --- |
| `Core/DT_GameRules` | `FGameRulesRow` (and the `EWeekday` enum) | [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h) |
| `Economy/DT_Customers`, `DT_PackageSizes`, `DT_GradePrices`, `DT_Seeds`, `DT_Bills`, `DT_TrustEvents` | `FCustomerRow`, `FPackageSizeRow`, `FGradePriceRow`, `FSeedRow`, `FBillRow`, `FTrustEventRow` (and the `ECustomerProfile` and `EScentFamily` enums) | [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/EconomyDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/EconomyDataRows.h) |

The selling model reads these columns, and `bash Tools/test-sim.sh` fails if one is missing from its struct or isn't copied into the model:

- `DT_GameRules`: `DemoVersion`, `StartDayOfWeek`, `WakeUpHour`, `NightStartHour`, `StartingCashUSD`, `StartingPricePerGramUSD`, `PlayerMinPricePerGramUSD`, `PlayerMaxPricePerGramUSD`, `OrderTextFirstHour`, `VisitFirstHour`, `DoorWaitMinutes`, `EvictionDaysLate`.
- `DT_Customers`: `Version`, `UsualOrder`, `OrdersPerWeek`, `FirstDay`, `PaysPerGramUSD`, `HaggleLimitPerGramUSD`, `WalkAwayChanceAtLimit`, `LightBagToleranceGrams`, `WeeklyBudgetUSD`, `PayDay`.
- `DT_PackageSizes`: `Version`, `Grams`, `StreetPriceUSD`. `DT_GradePrices`: `Version`, `PriceMultiplier`. `DT_Bills`: `Version`, `FixedAmountUSD`, `PricePerUnitUSD` (must be 0 until version 2), `IntervalDays`, `FirstDueDay`.

The other columns are imported and wait for the version that uses them.

## Crafting/CraftingRows.h

Recipes, their hands-on steps, the things they use and make, and the crafting rules. The design is in the [crafting system design](https://claude.ai/artifact/9wghPWbD3Lj5Phyxz3LZoy). The tested rules that read these rows are in `Plugins/FeloniousSim` (`Crafting/CraftModel.h`); these structs move into that plugin when the crafting component is built (build weeks 10 to 12).

Stations and tools are rows of `DT_Equipment`, and hazards are rows of `DT_HeatEvents`, so crafting has no tables of its own for them.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CraftingRows.generated.h"

/** What a crafting item is. */
UENUM(BlueprintType)
enum class ECraftItemKind : uint8
{
	Product,
	Packaging,
	Material,
	Waste,
	Food
};

/** How an item is counted. */
UENUM(BlueprintType)
enum class ECraftUnit : uint8
{
	Grams,
	Count
};

/** The five kinds of crafting. Lab arrives with Update 1, after the stage 3 slice. */
UENUM(BlueprintType)
enum class ERecipeFamily : uint8
{
	Product,
	Build,
	Repair,
	Kitchen,
	Lab
};

/** The skill a recipe practices. Skills grow from version 4; growing skills live with the plant sim. */
UENUM(BlueprintType)
enum class ECraftSkill : uint8
{
	None,
	PostHarvest,
	Engineering,
	Chemistry
};

/** What a step's number measures. Weight is a measurement: skill and realism never stretch it. */
UENUM(BlueprintType)
enum class ECraftControl : uint8
{
	Weight,
	Trim,
	Force,
	Finish,
	Time
};

/** Where a step's target comes from: its own Target, or the grams the order asks for. */
UENUM(BlueprintType)
enum class EStepTargetSource : uint8
{
	Fixed,
	Order
};

/** One row of DT_CraftItems: something recipes use or make that isn't gear. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCraftItemRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Name in your hands and in the inventory. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	/** Product, Packaging, Material, Waste or Food. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ECraftItemKind Kind = ECraftItemKind::Material;

	/** Grams or Count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ECraftUnit Unit = ECraftUnit::Count;

	/** Row in DT_Equipment for the pack you buy it in, or None if it isn't bought. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName BoughtAs;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/**
 * One row of DT_Recipes: what goes in, what comes out, where and with what.
 * Its hands-on steps are the rows of DT_RecipeSteps whose Recipe is this row's name.
 */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FRecipeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. Its steps arrive in the same version. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Name on the station's menu and in the notebook. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FText DisplayName;

	/** Product, Build, Repair, Kitchen or Lab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	ERecipeFamily Family = ERecipeFamily::Product;

	/** Row in DT_Equipment the player must stand at, or None for work done where the result goes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FName Station;

	/** Row in DT_Equipment the player must own, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	FName Tool;

	/** Skill the work practices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recipe")
	ECraftSkill Skill = ECraftSkill::None;

	/** Row in DT_CraftItems or DT_Equipment used up, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs")
	FName Input1;

	/** How much of Input1. 0 for grams weighed out to the order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs")
	float Input1Amount = 0.f;

	/** A second input, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs")
	FName Input2;

	/** How much of Input2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inputs")
	float Input2Amount = 0.f;

	/** Row in DT_CraftItems or DT_Equipment it makes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outputs")
	FName Output;

	/** How much it makes. 0 when another system decides (the plant sim's harvest decides the grams). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outputs")
	float OutputAmount = 1.f;

	/** Something else it leaves behind, such as trim, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outputs")
	FName Byproduct;

	/** How much Byproduct. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outputs")
	float ByproductAmount = 0.f;

	/** In-game minutes the work takes at skill 0. Skill shortens it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	float WorkMinutes = 10.f;

	/** Finish (0 to 1) of a complete job done as badly as possible. 0 means a botched job is worthless. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	float QualityFloor = 0.f;

	/** Practice for one craft done perfectly. A botched one gives half. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	float Xp = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/**
 * One row of DT_RecipeSteps: one hands-on step of a recipe.
 * The step's action ends in one number, scored against Target: 1 within PerfectBand, 0 at Window, a straight line between.
 */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FRecipeStepRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it: always its recipe's version. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Row in DT_Recipes this step belongs to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	FName Recipe;

	/** Its place in the recipe, 1 to 4, with no gaps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	int32 StepOrder = 1;

	/** What the screen calls the step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	FText DisplayName;

	/** What the step's number measures. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	ECraftControl Control = ECraftControl::Finish;

	/** Fixed uses Target. Order aims at the grams the order asks for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window")
	EStepTargetSource TargetSource = EStepTargetSource::Fixed;

	/** The value aimed for, in the Control's unit. Ignored when TargetSource is Order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window")
	float Target = 1.f;

	/** This close to the target scores 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window")
	float PerfectBand = 0.f;

	/** This far from the target scores 0. Always wider than PerfectBand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Window")
	float Window = 1.f;

	/** This far above the target sets off Hazard. 0 means the step has none. Overdoing only, never falling short. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard")
	float HazardBeyond = 0.f;

	/** Row in DT_HeatEvents the hazard raises, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard")
	FName Hazard;

	/** True if the hazard ruins the output (a burnt meal); false if it only makes noise (a cracked board). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hazard")
	bool bHazardRuinsOutput = false;

	/** Weight in the recipe's finish. 0 counts only as practice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality")
	float QualityWeight = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CraftRules: the crafting numbers for one preset. DT_GameRules names the row in CraftRules. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCraftRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Multiplies every performed step's PerfectBand, Window and HazardBeyond: above 1 is kinder. Never weighing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Windows")
	float WindowScale = 1.f;

	/** Grams in an average handful onto the scale, for filling big bags fast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale")
	float HandfulGrams = 1.f;

	/** Grams in an average pinch. Smaller than a handful. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale")
	float PinchGrams = 0.3f;

	/** Grams in an average crumb, for the last tenth of a gram. Smaller than a pinch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale")
	float CrumbGrams = 0.04f;

	/** How much a grab varies either way, as a share of its size (0.5 means half as much to half as much again). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scale")
	float GrabVariation = 0.5f;

	/** Multiplies all practice. 0 switches skill growth off (VersionOne). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float SkillXpScale = 1.f;

	/** Practice to reach level 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float XpFirstLevel = 40.f;

	/** Each level costs this many times the one before. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float XpGrowth = 1.6f;

	/** Top skill level, a whole number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float MaxSkillLevel = 10.f;

	/** Share each level widens performed steps' windows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float WindowBonusPerLevel = 0.08f;

	/** Share each level takes off WorkMinutes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float SpeedBonusPerLevel = 0.05f;

	/** From this level, readouts mark the window's edges. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float RevealEdgesLevel = 3.f;

	/** From this level, readouts mark the perfect band too. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float RevealPerfectLevel = 6.f;
};
```

## Growing/EquipmentRow.h

Every piece of gear: the starter kit, room items and upgrades. The plant sim reads the lamp columns.

```cpp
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
struct FELONIOUSACTIVITY_API FEquipmentRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this item. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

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

	/** Who sells it: Online (the phone shop), Plumber, or None for things you can't buy. */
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

	/** Lights only: share (0 to 1) of the light a flowering plant wants, at BestDistanceCm. Per plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float LightOutput = 0.f;

	/** Lights only: lamp-to-canopy distance in cm that gives LightOutput. Farther gives less light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float BestDistanceCm = 0.f;

	/** Lights only: closer than this, in cm, the top leaves burn. Always shorter than BestDistanceCm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float BurnDistanceCm = 0.f;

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

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## Heat rows: in the FeloniousSim plugin

`FHeatEventRow` (DT_HeatEvents), `FHeatLevelRow` (DT_HeatLevels) and `FHeatRulesRow` (DT_HeatRules) live in the simulation plugin, next to the heat model that reads them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatDataRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The columns are the same as in the CSVs, and `bash Tools/test-sim.sh` fails if the two drift apart. Heat arrives in demo version 2, so version one doesn't import these tables.

## Money rows: not yet

`DT_MoneyRules`, `DT_MoneyLaws` and `DT_FrontTypes` belong to the stage 3 slice, so they have no Unreal row structs yet and version one doesn't import them. Until then the column reference is the model that reads them: `FRules`, `FLaws` and `FFrontType` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h), with a one-line comment on every field, and the column lists in `Tools/check-data.py`. The row structs join the plugin, next to that model, when the slice's front business is built. The one column version one does see is `MoneyRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.
