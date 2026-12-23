# Row structs for the data tables

Unreal needs a **row struct** for each data table: a C++ struct whose properties have the same names as the CSV's columns. This file holds the structs for tables no simulation reads yet, ready to paste in when the Unreal project's `Source/` folder exists (week 1, "the empty data tables are wired in"). It is also the column reference: every column has a one-line comment that says what it means and its unit.

Tables that a simulation reads have their structs in the Felonious Sim plugin instead, next to the code that reads them: `DT_PlantStrains` and `DT_PlantRules` in `Public/Growing/PlantDataRows.h`, `DT_GeneticsRules` in `Public/Growing/StrainGeneticsRows.h`, `DT_GrowRoomRules`, `DT_GrowProblems` and `DT_GrowRemedies` in `Public/Growing/GrowRoomRows.h`, and the game rules and economy tables as listed [below](#coregamerulesrowh-and-economyeconomydatarowsh-in-the-felonious-sim-plugin).

How to add them:

1. Create each header at the path in its heading, under `Source/FeloniousActivity/`. Two of them include another by its folder, such as `UI/SettingsRows.h`. If the build says that file isn't found, add `PrivateIncludePaths.Add(ModuleDirectory);` to `Source/FeloniousActivity/FeloniousActivity.Build.cs`.
2. Run `bash Tools/generate-project-files.sh`, then `bash Tools/build-editor.sh` with the editor closed.
3. Open the editor and import the CSVs as described in [README.md](README.md#import-a-table-into-unreal).

Rules that keep the CSVs and the structs in step:

- A property name must match its column header exactly, including case. [`Tools/check-structs.py`](../Tools/check-structs.py) compares every struct, here and in the plugin, with the table's entry in `TABLES` in [`Tools/check-data.py`](../Tools/check-data.py) on every push: names, types, words and limits. Every cell is checked against that same entry.
- A struct or enum can't share its name with one of Unreal's own. No script here can see that, so search for a new name in [Epic's API docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/API) first. `ESoundGroup` was [already taken](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/ESoundGroup).
- Adding a column means changing three places in the same commit: the CSV, its struct (in the plugin for tables a simulation reads, otherwise here and in `Source/`), and the table's entry in `TABLES` in [`Tools/check-data.py`](../Tools/check-data.py).
- References to rows in other tables are `FName`s holding a row name, and `None` means "no row".
- Prices are in dollars as typed in the CSV. Game code converts them to whole cents (`int64`) when it loads them, so money never drifts by fractions of a cent: `FMath::RoundToInt64(PriceUSD * 100.0)`.
- Columns named in this file and not yet used by any system are still imported. Game code simply ignores them until the version that needs them is built.

## Core/GameRulesRow.h and Economy/EconomyDataRows.h: in the Felonious Sim plugin

These structs live in the Felonious Sim plugin, so the plugin's components can read them (a plugin can't see types in the game module). Don't paste them into `Source/`; they come with the plugin. Each file is the column reference for its tables, with a one-line comment on every column:

| Tables | Row structs | File |
| --- | --- | --- |
| `Core/DT_GameRules` | `FGameRulesRow` (and the `EGameWeekday` enum) | [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/GameRulesRow.h) |
| `Economy/DT_Customers`, `DT_PackageSizes`, `DT_GradePrices`, `DT_Seeds`, `DT_Bills`, `DT_TrustEvents`, `DT_TrustRules` | `FCustomerRow`, `FPackageSizeRow`, `FGradePriceRow`, `FSeedRow`, `FBillRow`, `FTrustEventRow`, `FTrustRulesRow` (and the `ECustomerProfile` and `EScentFamily` enums) | [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/EconomyDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/EconomyDataRows.h) |

The selling model reads these columns, and `bash Tools/test-sim.sh` fails if one is missing from its struct or isn't copied into the model:

- `DT_GameRules`: `DemoVersion`, `StartDayOfWeek`, `WakeUpHour`, `NightStartHour`, `StartingCashUSD`, `StartingPricePerGramUSD`, `PlayerMinPricePerGramUSD`, `PlayerMaxPricePerGramUSD`, `OrderTextFirstHour`, `FirstTextBeforeHour`, `VisitFirstHour`, `DoorWaitMinutes`, `EvictionDaysLate`.
- `DT_Customers`: `Version`, `UsualOrder`, `OrdersPerWeek`, `FirstDay`, `PaysPerGramUSD`, `HaggleLimitPerGramUSD`, `WalkAwayChanceAtLimit`, `LightBagToleranceGrams`, `WeeklyBudgetUSD`, `PayDay`.
- `DT_PackageSizes`: `Version`, `Grams`, `StreetPriceUSD`. `DT_GradePrices`: `Version`, `PriceMultiplier`. `DT_Bills`: `Version`, `FixedAmountUSD`, `PricePerUnitUSD` (must be 0 until version 2), `IntervalDays`, `FirstDueDay`.
- From version 3, the regulars' memory also reads `DT_Customers`: `StartingTrust`, `ReferralChancePerWeek`, `AsksForCreditChance`, `ReferredBy`; `DT_TrustEvents`: `Version`, `TrustChange`, `WordOfMouth`, `HalfLifeDays`, `OrderLine`, `DoorLine`; and every column of `DT_TrustRules`.

The other columns are imported and wait for the version that uses them.

## Crafting/CraftingRows.h

Recipes, their hands-on steps, the things they use and make, the crafting rules, the room things take up in a hiding spot you built and how long it looks new, what banding cash into bricks changes, and what a pre-roll sells for. The design is in the [crafting system design](https://claude.ai/artifact/9wghPWbD3Lj5Phyxz3LZoy). The tested rules that read these rows are in `Plugins/FeloniousSim` (`Crafting/CraftModel.h`, `Crafting/RecipeLearning.h` for who knows what); these structs move into that plugin when the crafting component is built (build weeks 10 to 12).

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
	Food,
	Cash
};

/** How an item is counted. */
UENUM(BlueprintType)
enum class ECraftUnit : uint8
{
	Grams,
	Count,
	Dollars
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

/** How a recipe is learned. */
UENUM(BlueprintType)
enum class ERecipeLearnedFrom : uint8
{
	Start,
	Room,
	Person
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

	/** Product, Packaging, Material, Waste, Food or Cash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ECraftItemKind Kind = ECraftItemKind::Material;

	/** Grams, Count or Dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	ECraftUnit Unit = ECraftUnit::Count;

	/** Row in DT_Equipment for the pack you buy it in, or None if it isn't bought. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName BoughtAs;

	/** Row in DT_HeatEvents that one of these raises when it goes in the building's bin, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FName HeatIfBinned;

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

	/** How many times the step asks for its move: the cuts in the trim mini-game. 0 means the step is one go. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Step")
	int32 Repeats = 0;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_RecipeLearning: one way to learn a recipe. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FRecipeLearningRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version it starts teaching in: its recipe's version, or later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Row in DT_Recipes it teaches. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Learning")
	FName Recipe;

	/** Start: known from the first day. Room: something they find. Person: somebody shows them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Learning")
	ERecipeLearnedFrom LearnedFrom = ERecipeLearnedFrom::Start;

	/** The shared game event that teaches it, such as Room.Floorboard.Opened, or None for Start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Learning")
	FName Event;

	/** Row in DT_Contacts who teaches it, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Learning")
	FName Teacher;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CraftRules: the crafting numbers for one preset. DT_GameRules names the row in CraftRules. The skill curve itself is in DT_SkillRules (Progression/ProgressionRows.h). */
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

	/** Demo version the recipe notebook arrives in. Before it nothing is written down or repeated. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notebook")
	float NotebookVersion = 4.f;

	/** The usual result is the average of about this many of the latest ones made by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notebook")
	float NotebookUsualOver = 10.f;

	/** A craft by hand that comes out this well or better, from 0 to 1, counts toward mastering its recipe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notebook")
	float NotebookGoodFinish = 0.8f;

	/** After a first good one, in-game minutes of good crafts by hand that master a recipe, at its own WorkMinutes: 45 makes it two plants trimmed or six bags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notebook")
	float NotebookMasterMinutes = 45.f;

	/** How far below the usual result a repeat from the notes comes out, on the same scale from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notebook")
	float NotebookLoss = 0.05f;
};

/** One row of DT_StashRules: how much room things take up in a hiding spot you built, and how long the work looks new. The spot itself is its row in DT_Equipment. The tested rules that read both are in Storage/StashModel.h. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FStashRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it, with the first hiding spot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Liters that 100 g of bagged product takes up. The same as in DT_RoadRules, so a bag is as big under the floor as in a car. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	float LitersPer100Grams = 1.f;

	/** Liters that $1,000 of loose cash takes up. Neat bricks take BrickLitersPer1000USD in DT_CashRules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	float LitersPer1000USD = 0.12f;

	/** In-game days until new work looks old by itself. It gets a little harder to find all the time. 0 means it never looks new. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "New work")
	float FreshDays = 3.f;

	/** How much of its concealment a spot has the minute it's built, from 0 to 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "New work")
	float FreshConcealmentPercent = 60.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CashRules: the room a brick of cash takes and how long counting takes. What goes into a brick is the Band_Cash recipe. The tested rules that read both are in Economy/CashBricks.h. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCashRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it, with counting cash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Liters that $1,000 takes up in neat bricks. Less than LitersPer1000USD in DT_StashRules, which is loose cash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Room")
	float BrickLitersPer1000USD = 0.06f;

	/** In-game minutes to count $1,000 of loose cash by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Counting")
	float CountMinutesPer1000USD = 20.f;

	/** In-game minutes to count one neat brick. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Counting")
	float CountMinutesPerBrick = 0.2f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_PreRollRules: what a pre-roll sells for and how many a customer takes. What goes into one is the Roll_PreRolls recipe. The tested rules that read both are in Economy/PreRolls.h. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FPreRollRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it, with the lower grades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** What one sells for, in dollars, whatever the price per gram on the phone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float PriceUSD = 5.f;

	/** The most one customer takes in one visit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 MostPerVisit = 3;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## Nerve/NerveRows.h

What rattles the player, how it settles and what it does to their hands, from demo version 2. The tested rules that read all three tables are in the plugin's `Nerve/NerveModel.h`.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "NerveRows.generated.h"

/** One row of DT_NerveRules: how a fright settles and what a full night is. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FNerveRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** In-game minutes until a fresh fright (Jolt) has faded to nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float SettleMinutes = 60.f;

	/** Hours of sleep that restore all a night can. A shorter night restores its share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float FullNightHours = 7.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_NerveEvents: how much one game event rattles or calms the player. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FNerveEventRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** The game event's tag, as in DT_StoryTags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	FName Event;

	/** Nerve that lasts until the player sleeps, on a scale from 0 (calm) to 100 (rattled). Below 0 calms them, and is never a product (content rule 3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float NerveChange = 0.f;

	/** Nerve on top of that, right when it happens. It fades within SettleMinutes. 0 on anything calming. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float Jolt = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_NerveBands: what Nerve does from MinNerve up to the next row. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FNerveBandRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Where this row starts. The first row starts at 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float MinNerve = 0.f;

	/** How steady the player's hands are, where 1 is steady. It narrows the windows of performed crafting steps, never of weighing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float Steadiness = 1.f;

	/** Nerve taken away by a full night's sleep that starts here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Nerve")
	float SleepRestore = 25.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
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
```

## Growing/GearWearRow.h

How gear wears out, drifts, quits and gets fixed at home (demo version 5, and the scissors and scales from version 4). A row is named after its `DT_Equipment` row. The model that reads it is `Gear/GearModel.h` in the simulation plugin.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GearWearRow.generated.h"

/** What wears a piece of gear. */
UENUM(BlueprintType)
enum class EGearWearsBy : uint8
{
	Days,
	Uses,
	DaysUsed
};

/** What a worn-out piece does. None: only does its job worse. Stops: a dead fan. Sticks: a timer that no longer switches. */
UENUM(BlueprintType)
enum class EGearFails : uint8
{
	None,
	Stops,
	Sticks
};

/** One row of DT_GearWear. */
USTRUCT(BlueprintType)
struct FGearWearRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version it starts to wear in. Before that it never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Days of running, uses, or days it is used on (a scale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	EGearWearsBy WearsBy = EGearWearsBy::Days;

	/** What it does once it's worn out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	EGearFails Fails = EGearFails::None;

	/** Running days, uses, or days of use, until an average one is worn out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	float Life = 1.f;

	/** How much longer or shorter one piece may last, as a share of Life. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	float LifeVariation = 0.f;

	/** How much of its job it still does just before it's worn out, from 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	float WornShare = 1.f;

	/** Scales only: how many grams too much it reads once it is worn out. 0 for all other gear. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	float DriftGrams = 0.f;

	/** From this condition down you can see or hear it going. 1 is as new, 0 is worn out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Wear")
	float SignsFrom = 0.f;

	/** The condition a perfect home repair brings it back to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Repair")
	float RepairsTo = 0.f;

	/** What the player reads when they look at it and it shows signs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText SignsLine;

	/** What they read once it has quit. Empty for gear that never quits. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FText FailedLine;

	/** For us: why the numbers are what they are. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes")
	FString Notes;
};
```

## Progression/ProgressionRows.h

Skills that improve by doing, contacts, unlock routes, the ladder, pacing, getting caught, backgrounds, perks, flaws, titles, tracked stats and achievements. The design is [docs/progression.md](../docs/progression.md), and [docs/achievements.md](../docs/achievements.md) for the last two. The skill model (`Public/Progression/` in the Felonious Sim plugin) reads `DT_Skills`, `DT_SkillRules`, `DT_SkillXp`, `DT_SkillMilestones` and `DT_CaughtCarryover`; the crafting model reads the curve in the first four columns of `DT_SkillRules`, and `Tools/pacing.py` reads the ladder. No code reads the other tables yet. These structs move into the plugin when skills come to Unreal (demo version 4, stage 3).

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ProgressionRows.generated.h"

/** When the full game first uses a row, in roadmap order. */
UENUM(BlueprintType)
enum class EReleaseStage : uint8
{
	Stage1,
	Stage2,
	Stage3,
	Stage4,
	Update1,
	Update2,
	Update3,
	Update4,
	Update5,
	Later,
};

/** What kind of work a skill covers. */
UENUM(BlueprintType)
enum class ESkillGroup : uint8
{
	Grow,
	Make,
	Street,
	Business,
	Law,
};

/** Where practice comes from. */
UENUM(BlueprintType)
enum class ESkillXpKind : uint8
{
	Event,
	Recipe,
	Study,
	Lesson,
	Teach,
};

/** What reaching a skill level does. */
UENUM(BlueprintType)
enum class EMilestoneEffect : uint8
{
	RevealInfo,
	EarlierWarning,
	BetterEstimate,
	BetterPrice,
	FasterWork,
	FewerFailures,
	DialogueOption,
	MoreReferrals,
	UnlockRoute,
	CanTeach,
};

/** One condition for meeting a contact or opening a route. */
UENUM(BlueprintType)
enum class ERequirementKind : uint8
{
	None,
	Cash,
	Clean,
	Skill,
	Contact,
	Owns,
	Customers,
	WeeklySales,
	Arrests,
	Record,
	DaysInside,
	DaysClean,
	Background,
	Visits,
};

/** What kind of thing a route opens. */
UENUM(BlueprintType)
enum class EGrantKind : uint8
{
	Equipment,
	Recipe,
	Room,
	Product,
	Vehicle,
	Crew,
	Front,
	Territory,
	Service,
	Path,
};

/** How a thing is opened: through a person, through practice, by buying it, or by reaching a milestone. */
UENUM(BlueprintType)
enum class EUnlockRoute : uint8
{
	People,
	Practice,
	Purchase,
	Milestone,
};

/** Which money a cost takes. */
UENUM(BlueprintType)
enum class EMoneyKind : uint8
{
	None,
	Dirty,
	Clean,
	Either,
};

/** Who builds the case at a rung (law design). */
UENUM(BlueprintType)
enum class ECaseAgency : uint8
{
	None,
	Sheriff,
	CityNarcotics,
	StateBureau,
	FederalTaskForce,
};

/** The story act a rung sits in. */
UENUM(BlueprintType)
enum class EStoryAct : uint8
{
	Prologue,
	Act1,
	Act2,
	Act3,
	Act4,
	Act5,
	Ending,
};

/** Which choice in character creation a background is. */
UENUM(BlueprintType)
enum class EBackgroundAxis : uint8
{
	Place,
	Money,
	Tie,
};

/** What family money does when you're arrested. */
UENUM(BlueprintType)
enum class ESafetyNet : uint8
{
	None,
	OneSmallBond,
	BailOnce,
	PrivateLawyer,
};

/** A perk helps; a flaw costs. */
UENUM(BlueprintType)
enum class ETraitKind : uint8
{
	Perk,
	Flaw,
};

/** What a perk or flaw changes outside skills. */
UENUM(BlueprintType)
enum class ETraitEffect : uint8
{
	None,
	NerveGain,
	WitnessMemory,
	WakeHourShift,
	StartingDebtUSD,
	TalkRisk,
	LifestyleHeat,
	StartingArrests,
};

/** How a title's stat is compared with its threshold. */
UENUM(BlueprintType)
enum class ETitleComparison : uint8
{
	AtLeast,
	AtMost,
};

/** Who sees a title. */
UENUM(BlueprintType)
enum class ETitleAudience : uint8
{
	Customers,
	Crew,
	Everyone,
};

/** How a tracked stat grows. Average goes up and down, so only titles use it. */
UENUM(BlueprintType)
enum class EStatKind : uint8
{
	Count,
	Sum,
	Highest,
	Lowest,
	Streak,
	Flag,
	Average,
};

/** What a tracked stat counts, so a screen knows how to write it. */
UENUM(BlueprintType)
enum class EStatUnit : uint8
{
	Bags,
	Days,
	Grade,
	Heat,
	HeatLevel,
	People,
	Plants,
	Share,
	Strains,
	Times,
	USD,
	Weeks,
};

/** The way of playing an achievement rewards. */
UENUM(BlueprintType)
enum class EAchievementPath : uint8
{
	Grower,
	FairDealing,
	People,
	Quiet,
	StayingSmall,
	GettingBy,
	Money,
	TheRoom,
};

/** Which tally an achievement looks at: this run's, or the player's over every run. */
UENUM(BlueprintType)
enum class ECountedOver : uint8
{
	Run,
	AllRuns,
};

/** When an achievement is checked and shown. Never in the moment: that would give away what the room hides. */
UENUM(BlueprintType)
enum class EJudgedAt : uint8
{
	DayEnd,
	MoveUp,
};

/** Who gets it in co-op: everyone who was there, or only the player whose hands did it. */
UENUM(BlueprintType)
enum class ECreditTo : uint8
{
	Everyone,
	Doer,
};

/** One row of DT_Skills: a skill that improves by doing (#206). The row name is the skill. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSkillRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version (1 to 6) that loads this row; 0 means the 14-day demo never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** What kind of work it covers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	ESkillGroup Group = ESkillGroup::Make;

	/** Name shown to players. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FText DisplayName;

	/** One line for players: what practices it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FText GrowsBy;

	/** One line for players: what it gives, as information and precision (G30). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FText Gives;

	/** The crew role that uses it (Update 2), or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Crew")
	FName CrewRole;

	/** Row in DT_Contacts whose lessons lift the self-taught cap. That contact's Teaches is this skill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FName Teacher;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SkillRules: the curve every skill shares and the practice limits, for one preset. DT_GameRules names the row in SkillRules; the crafting model reads the first four columns. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSkillRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Multiplies all practice. 0 switches skill growth off (VersionOne). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve")
	float SkillXpScale = 1.f;

	/** Practice to reach level 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve")
	float XpFirstLevel = 40.f;

	/** Each level costs this many times the one before. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve")
	float XpGrowth = 1.6f;

	/** Top skill level, a whole number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve")
	float MaxSkillLevel = 10.f;

	/** Times the same event gives full practice in one in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	int32 RepeatsBeforeFalloff = 5;

	/** Each repeat after that is worth this share of the one before. Resets each in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	float RepeatFalloff = 0.8f;

	/** Highest level practice alone reaches at full pace. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	int32 SelfTaughtCap = 7;

	/** Share of practice that still counts above the self-taught cap without a lesson. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	float AboveCapShare = 0.25f;

	/** Levels each teacher's lesson lifts the self-taught cap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	int32 LessonCapRaise = 1;

	/** In-game days unused before a skill rusts. 0 means skills never rust. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rust")
	int32 RustAfterDays = 0;

	/** Percent of the progress into the current level lost each rusting day. Rust never takes a level away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rust")
	float RustPercentPerDay = 0.f;

	/** In-game days of the prison routine's practice that each sentenced year served counts as. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prison")
	int32 InsideDaysPerYear = 40;

	/** Share of that practice a solo player keeps when they skip the sentence instead of playing it out (L28). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prison")
	float SkippedSentenceShare = 0.5f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SkillXp: one way a skill gets practice. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSkillXpRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version (1 to 6) that loads this row; 0 means the 14-day demo never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Row in DT_Skills, or Any for Teach rows (teaching practices what you teach). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	FName Skill;

	/** Event: a game event. Recipe: a DT_Recipes row. Study: per in-game hour at a place or with an item. Lesson: a DT_Contacts teacher. Teach: teaching others. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	ESkillXpKind Kind = ESkillXpKind::Event;

	/** The event tag, recipe, place, item or contact, by Kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	FName Source;

	/** Practice per event, per study hour or per lesson. 0 for Recipe rows: the recipe's Xp counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	float Xp = 0.f;

	/** How often a player who does this as their main job gets it in an in-game day, for Tools/pacing.py. For a prison routine, its hours a day, which a served sentence counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tuning")
	float TypicalPerDay = 0.f;

	/** True: only while serving time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Practice")
	bool bInside = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SkillMilestones: what one skill level gives. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSkillMilestoneRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version (1 to 6) that loads this row; 0 means the 14-day demo never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Row in DT_Skills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	FName Skill;

	/** The level that gives it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	int32 Level = 1;

	/** What it does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	EMilestoneEffect Effect = EMilestoneEffect::RevealInfo;

	/** EarlierWarning: in-game hours. BetterEstimate: share of error left. BetterPrice, FasterWork, FewerFailures, MoreReferrals: share. 0 for yes-or-no effects. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	float Amount = 0.f;

	/** UnlockRoute: the DT_Unlocks row it opens. RevealEdgesLevel or RevealPerfectLevel: the DT_CraftRules column that holds this level. Otherwise None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	FName Target;

	/** The line players read when they reach it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Milestone")
	FText PlayerText;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Contacts: a person who opens doors, teaches or both (#202). */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FContactRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version (1 to 6) that loads this row; 0 means the 14-day demo never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Row in DT_Characters when the story has written them, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Story")
	FName Character;

	/** Name shown until the story gives one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	FText DisplayName;

	/** One line for the phone's contact card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	FText Blurb;

	/** Row in DT_Skills they teach, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FName Teaches;

	/** Row in DT_Contacts who introduces them, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meeting")
	FName IntroducedBy;

	/** What it takes to meet them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meeting")
	ERequirementKind MeetReqKind = ERequirementKind::None;

	/** The skill, contact, owned thing, background or place the requirement names, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meeting")
	FName MeetReqTarget;

	/** The amount: dollars, customers, days, arrests or a skill level, by kind. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Meeting")
	float MeetReqAmount = 0.f;

	/** Dollars per lesson. 0 when they want a favor instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	float LessonCostUSD = 0.f;

	/** The favor a lesson costs, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Teaching")
	FText LessonFavor;

	/** Chance from 0 to 1 that they talk when pressured (same meaning as DT_Customers). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Risk")
	float TalkRisk = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Unlocks: one route to a thing. Rows with the same Grants are different routes to the same thing. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FUnlockRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version (1 to 6) that loads this row; 0 means the 14-day demo never does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** The thing this route opens, shared by every route to it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unlock")
	FName Grants;

	/** What kind of thing it is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unlock")
	EGrantKind GrantKind = EGrantKind::Service;

	/** Row in DT_Equipment or DT_Recipes for those kinds, otherwise None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Unlock")
	FName GrantRow;

	/** People, Practice, Purchase or Milestone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	EUnlockRoute Route = EUnlockRoute::Purchase;

	/** People: the DT_Contacts row. Practice: the DT_Skills row. Otherwise None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	FName Through;

	/** Practice: the skill level it needs. Otherwise 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	int32 Level = 0;

	/** One more condition. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	ERequirementKind ReqKind = ERequirementKind::None;

	/** What the condition names, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	FName ReqTarget;

	/** The condition's amount. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	float ReqAmount = 0.f;

	/** One-time cost. 0 for equipment purchases: the price is in DT_Equipment. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	float CostUSD = 0.f;

	/** Which money the cost takes. Dirty money spent above Cover feeds lifestyle heat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	EMoneyKind MoneyKind = EMoneyKind::None;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Rungs: a step on the ladder from the closet to the way out. The ledger shows the rung; Tools/pacing.py reads the numbers. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FRungRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Position on the ladder, from 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rung")
	int32 Order = 1;

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Name shown in the ledger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rung")
	FText DisplayName;

	/** The story act it sits in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rung")
	EStoryAct StoryAct = EStoryAct::Prologue;

	/** One line: what the job is at this rung (#96). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rung")
	FText TheJob;

	/** The DT_Unlocks Grants value that starts this rung, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rung")
	FName EntryGrant;

	/** Who builds the case against you here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Law")
	ECaseAgency CaseAgency = ECaseAgency::Sheriff;

	/** Weekly sales when the rung starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float SalesStartPerWeekUSD = 0.f;

	/** Weekly sales once it's running. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float SalesFullPerWeekUSD = 0.f;

	/** In-game weeks to get from start to full sales. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float RampWeeks = 1.f;

	/** Percent of sales kept after product cost. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float MarginPercent = 0.f;

	/** Rent, power, cars, crew and the rest, per in-game week. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float UpkeepPerWeekUSD = 0.f;

	/** Savings the step up to the next rung spends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float MoveUpUSD = 0.f;

	/** In-game weeks at this rung before moving up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	float MinWeeks = 0.f;

	/** In-game day the rung should start. Tools/pacing.py --check allows 25 percent either way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pacing")
	int32 TargetStartDay = 0;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Pacing: how fast the clock runs. Every pacing shares the same dollars per in-game day. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FPacingRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Real minutes for a whole in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clock")
	float RealMinutesPerGameDay = 24.f;

	/** Share of the day played: 0.625 when sleep skips 10 pm to 7 am, 1 when nobody can skip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clock")
	float AwakeShare = 1.f;

	/** Biological days per in-game day (G29). Becomes a DT_PlantRules row when the plant side adds full-game presets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clock")
	float BiologySpeed = 3.5f;

	/** Row in DT_SkillRules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presets")
	FName SkillRules;

	/** Row in DT_PlantStrains for the first crop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presets")
	FName StarterStrain;

	/** Row in DT_Backgrounds the pacing assumes (its StartingCashUSD). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Presets")
	FName Background;

	/** True for the default in solo and co-op runs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	bool bDefaultSolo = false;

	/** True for the default on community servers. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	bool bDefaultServer = false;

	/** Earliest real hours for the first $1,000 earned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targets")
	float FirstThousandMinHours = 0.f;

	/** Latest real hours for the first $1,000 earned. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targets")
	float FirstThousandMaxHours = 0.f;

	/** Hours a typical player plays a week, to turn hours into weeks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Targets")
	float PlayHoursPerWeek = 10.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CaughtCarryover: the percent of one kind of holding kept after each way of getting caught or starting over. Outcomes stack: a raid with an arrest applies Raid, then Bail. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCaughtCarryoverRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Name of the holding. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	FText DisplayName;

	/** Percent kept after a police warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float Warning = 100.f;

	/** Percent kept after a raid on your home. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float Raid = 100.f;

	/** Percent kept after an arrest and bail, with the case open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float Bail = 100.f;

	/** Percent kept after a short jail sentence. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float Jail = 100.f;

	/** Percent kept after a prison sentence (Update 3). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float Prison = 100.f;

	/** Percent kept when you start over in a new town after prison. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float NewName = 100.f;

	/** Percent kept into the next community server season (#117). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float Season = 100.f;

	/** Percent kept into a brand-new run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carryover")
	float NextRun = 100.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Backgrounds: one choice at character creation (#82 to #94). A character picks one Place, one Money and up to one Tie. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FBackgroundRow : public FTableRowBase
{
	GENERATED_BODY()

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Which choice it is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Background")
	EBackgroundAxis Axis = EBackgroundAxis::Place;

	/** Name shown in character creation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Background")
	FText DisplayName;

	/** One line: what it gives. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Background")
	FText Gives;

	/** One line: what it costs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Background")
	FText Costs;

	/** Cash on day 1 (Money rows only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float StartingCashUSD = 0.f;

	/** A one-time draw available from the start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float TrustUSD = 0.f;

	/** Money from family each in-game month. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float AllowancePerMonthUSD = 0.f;

	/** Monthly income your known life can explain. Spending above it feeds lifestyle heat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float CoverPerMonthUSD = 0.f;

	/** What family does when you're arrested. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	ESafetyNet SafetyNet = ESafetyNet::None;

	/** Multiplies rents (Place rows only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	float RentMultiplier = 1.f;

	/** Multiplies wholesale prices. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	float WholesaleMultiplier = 1.f;

	/** Multiplies lifestyle heat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	float LifestyleHeatMultiplier = 1.f;

	/** Row in DT_Contacts known from day 1, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FName StartingContact;

	/** Regulars who already know you. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	int32 StartingRegulars = 0;

	/** A DT_Unlocks Grants value owned from day 1, such as Car, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FName StartingGrant;

	/** Row in DT_Skills that starts above 0, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FName Skill1;

	/** Its starting level, at most 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	int32 Skill1Level = 0;

	/** A second starting skill, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FName Skill2;

	/** Its starting level, at most 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	int32 Skill2Level = 0;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Traits: a perk or a flaw picked at character creation (#207). One perk is free; a second perk needs a flaw. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FTraitRow : public FTableRowBase
{
	GENERATED_BODY()

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Perk or flaw. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	ETraitKind Kind = ETraitKind::Perk;

	/** Name shown in character creation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FText DisplayName;

	/** One line for players. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trait")
	FText Blurb;

	/** Row in DT_Skills it changes, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	FName Skill;

	/** Multiplies practice in that skill: above 1 for perks, below 1 for flaws. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	float PracticeMultiplier = 1.f;

	/** Levels added at the start. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Skill")
	int32 StartLevelBonus = 0;

	/** What it changes outside skills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	ETraitEffect Effect = ETraitEffect::None;

	/** Multiplier for NerveGain, WitnessMemory, TalkRisk and LifestyleHeat; hours for WakeHourShift; dollars for StartingDebtUSD; a count for StartingArrests. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Effect")
	float EffectAmount = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Titles: a title others see, earned from how you work (#251). */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FTitleRow : public FTableRowBase
{
	GENERATED_BODY()

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Name shown to others. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	FText DisplayName;

	/** Row in DT_TrackedStats, such as FullBagShare or AverageHeat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	FName Stat;

	/** AtLeast or AtMost the threshold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	ETitleComparison Comparison = ETitleComparison::AtLeast;

	/** The stat's threshold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	float Threshold = 0.f;

	/** In-game days the stat is averaged over. 0 means the whole run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	int32 WindowDays = 0;

	/** Events needed in the window before the title can show. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	int32 MinCount = 0;

	/** Who sees it. Police never see titles. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	ETitleAudience ShownTo = ETitleAudience::Everyone;

	/** One line for players: what it changes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Title")
	FText Changes;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};


/** One row of DT_TrackedStats: a number the game keeps about how you play. Titles, achievements and the end card read it. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FTrackedStatRow : public FTableRowBase
{
	GENERATED_BODY()

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Demo version that first has something to count, 1 to 6. 0 is after the demo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** Name shown to players on the end card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat")
	FText DisplayName;

	/** How it grows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat")
	EStatKind Kind = EStatKind::Count;

	/** What it counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat")
	EStatUnit Unit = EStatUnit::Times;

	/** Whether the end card lists it (#230). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stat")
	bool bOnEndCard = false;

	/** For us: where the simulation or the story already says so, as Folder/Header.h:Name or Story:Event.Name. The check reads the headers. */
	UPROPERTY(EditAnywhere, Category = "Notes")
	FString RecordedBy;

	/** For us: what still has to be recorded before this can be counted, besides adding it up. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Missing;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Achievements. The row name is Steam's API name, so it never changes after release. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FAchievementRow : public FTableRowBase
{
	GENERATED_BODY()

	/** When the full game first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	EReleaseStage Release = EReleaseStage::Stage1;

	/** Demo version it can first be earned in, 1 to 6. 0 is after the demo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 0;

	/** Its name. Steam asks for one that suits all ages. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	FText DisplayName;

	/** One line: what to do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	FText Description;

	/** The way of playing it rewards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	EAchievementPath Path = EAchievementPath::Grower;

	/** Row in DT_TrackedStats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	FName Stat;

	/** AtLeast or AtMost the threshold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	ETitleComparison Comparison = ETitleComparison::AtLeast;

	/** The stat's threshold, in the stat's own unit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	float Threshold = 1.f;

	/** This run's tally, or the player's over every run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	ECountedOver CountedOver = ECountedOver::Run;

	/** DayEnd: with the day's summary. MoveUp: only on the card of a run that ends by moving up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	EJudgedAt JudgedAt = EJudgedAt::DayEnd;

	/** Who gets it in co-op. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	ECreditTo CreditTo = ECreditTo::Everyone;

	/** Hidden on Steam until it's earned, because its name or its line gives something away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Achievement")
	bool bSpoiler = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## Hallway rows: in the FeloniousSim plugin

`FHallPersonRow` (DT_HallPeople), `FHallRoutineRow` (DT_HallRoutines), `FHallVisitRow` (DT_HallVisits) and `FHallReactionRow` (DT_HallReactions) live in the simulation plugin, next to the planner that reads them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Hallway/HallwayDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Hallway/HallwayDataRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. Version one imports only `DT_HallPeople`, in build weeks 15 and 16. [The people outside the door](../docs/people-at-the-door.md) says what the columns do in the game.

## Heat rows: in the FeloniousSim plugin

`FHeatEventRow` (DT_HeatEvents), `FHeatLevelRow` (DT_HeatLevels) and `FHeatRulesRow` (DT_HeatRules) live in the simulation plugin, next to the heat model that reads them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatDataRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The columns are the same as in the CSVs, and `bash Tools/test-sim.sh` fails if the two drift apart. Heat arrives in demo version 2, so version one doesn't import these tables.

## Character/CharacterRows.h

The character creator's tables, explained in [Character/README.md](Character/README.md). They are first used in demo version 5. `ETextGender` is Unreal's own enum (Masculine, Feminine, Neuter), the one its text formatting uses for gender forms.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "CharacterRows.generated.h"

class USkeletalMesh;
class UPrimaryDataAsset;

/** The parts a character is built from, one part per slot. */
UENUM(BlueprintType)
enum class ECharacterSlot : uint8
{
	Body,
	Head,
	Hair,
	FacialHair,
	Brows,
	Top,
	Bottom,
	Shoes,
	Glasses
};

/** Which set of swatches a color belongs to, and which set a part is recolored from. */
UENUM(BlueprintType)
enum class EAppearancePalette : uint8
{
	None,
	Skin,
	Hair,
	Eyes,
	Clothing
};

/** How much arm a top covers, so the first-person arms match it. None for anything that isn't a top. */
UENUM(BlueprintType)
enum class ESleeveLength : uint8
{
	None,
	Sleeveless,
	Short,
	Long
};

/** Where a slider sits on the card. */
UENUM(BlueprintType)
enum class EBodySliderGroup : uint8
{
	Body,
	Face
};

/**
 * One row of DT_CreatorRules. The row name matches a preset in DT_GameRules
 * (VersionOne, FullDemo), and the game reads the row with its preset's name.
 */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCreatorRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Show the "Who you are" card on a new game. False means everyone plays the default character. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Creator")
	bool bShowCreator = false;

	/** Row in DT_LookPresets for a new character, or None. The default name is the Player row's DisplayName in Data/Story/DT_Characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	FName DefaultLook;

	/** Row in DT_PronounSets for a new character, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	FName DefaultPronouns;

	/** Row in DT_VoiceSets for a new character, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Defaults")
	FName DefaultVoice;

	/** Shortest name a player can type, in characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	int32 NameMinLength = 1;

	/** Longest name a player can type, in characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Name")
	int32 NameMaxLength = 16;

	/** Let players type their own pronouns (English only). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	bool bAllowCustomPronouns = false;

	/** Longest custom pronoun form, in characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	int32 CustomPronounMaxLength = 12;

	/** Height at slider position 0, in centimeters. Never below 150 (content rule 5). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = "150"))
	float HeightMinCm = 160.f;

	/** Height at slider position 1, in centimeters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	float HeightMaxCm = 190.f;

	/** Height of the base body as exported, in centimeters. The skeleton is scaled by chosen height / this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body")
	float BaseHeightCm = 172.f;

	/** How far the voice pitch slider goes up or down, in semitones. 0 hides the slider. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	float VoicePitchMaxSemitones = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_PronounSets. Custom pronouns are typed by the player and saved with the character instead. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FPronounSetRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 5;

	/** How the card shows it, such as "they/them". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	FText DisplayName;

	/** Fills {AboutThey}: they, she, he. Lowercase; the game never starts a sentence with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	FText Subject;

	/** Fills {AboutThem}: them, her, him. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	FText Object;

	/** Fills {AboutTheir}: their, her, his. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	FText PossessiveAdjective;

	/** Fills {AboutTheirs}: theirs, hers, his. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	FText PossessivePronoun;

	/** Fills {AboutThemself}: themself, herself, himself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pronouns")
	FText Reflexive;

	/** True if verbs agree as plural (they are, they were, they have). Picks the form {AboutIs}, {AboutWas} and {AboutHas} take. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grammar")
	bool bPluralVerbs = false;

	/** The gender translators' |gender(...) forms use in other languages. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grammar")
	ETextGender TextGender = ETextGender::Neuter;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_AppearanceColors: a swatch for skin, hair, eyes or clothes. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FAppearanceColorRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 5;

	/** Which swatches it appears among. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color")
	EAppearancePalette Palette = EAppearancePalette::Clothing;

	/** Name read out for the swatch, such as "Tone 3" or "Olive". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color")
	FText DisplayName;

	/** The color as six sRGB hex digits, such as 8D5524. Code turns it into a material color with
	 *  FLinearColor::FromSRGBColor(FColor::FromHex(ColorHex)). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color")
	FString ColorHex;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_AppearanceParts: one piece a character can wear or be made of. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FAppearancePartRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this part. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 5;

	/** The slot it fills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	ECharacterSlot Slot = ECharacterSlot::Top;

	/** Name shown on the card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	FText DisplayName;

	/** The skeletal mesh, on the shared character skeleton. Until it exists, the slot shows its gray box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Part")
	TSoftObjectPtr<USkeletalMesh> Mesh;

	/** Which swatches recolor it. Skin and Hair parts follow the character's one skin tone and hair color. None means it can't be recolored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color")
	EAppearancePalette ColorPalette = EAppearancePalette::None;

	/** Row in DT_AppearanceColors it starts in, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Color")
	FName DefaultColor;

	/** For a top: how much arm the first-person arms show. None for every other slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "First person")
	ESleeveLength Sleeves = ESleeveLength::None;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_LookPresets: a whole starting look. Picking a look never changes name, pronouns or voice. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FLookPresetRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 5;

	/** Name shown on the card. Looks have names, never genders. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	FText DisplayName;

	/** Version 5 only: the whole look as one skeletal mesh. The full creator builds the look from the parts below instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TSoftObjectPtr<USkeletalMesh> CombinedMesh;

	/** Rows in DT_AppearanceParts, one per slot. Hair, FacialHair and Glasses can be None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Body;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Head;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Hair;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName FacialHair;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Brows;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Top;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Bottom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Shoes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Parts")
	FName Glasses;

	/** Rows in DT_AppearanceColors from the matching palette. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	FName SkinTone;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	FName HairColor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	FName EyeColor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	FName TopColor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	FName BottomColor;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	FName ShoesColor;

	/** Slider positions from 0 to 1 for the Height, Frame and Build rows of DT_BodySliders. Other sliders start at their DefaultValue. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0", ClampMax = "1"))
	float Height = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0", ClampMax = "1"))
	float Frame = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = "0", ClampMax = "1"))
	float Build = 0.5f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_VoiceSets: the breaths, sighs and effort sounds of one player voice. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FVoiceSetRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this voice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 5;

	/** Name shown on the card, by sound, never by gender. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	FText DisplayName;

	/** The prompt the voice was designed from. Always states an adult age; never names a real person. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Voice", meta = (MultiLine = true))
	FString VoiceCard;

	/** Data asset holding this voice's sounds, one per effort (Sigh, Cough, LiftShort and the rest). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voice")
	TSoftObjectPtr<UPrimaryDataAsset> VoiceAsset;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_BodySliders. The row name is the Mutable float parameter it drives, except Height, which scales the skeleton. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FBodySliderRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this slider. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 6;

	/** Body or Face page of the card. Rows show in table order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slider")
	EBodySliderGroup Group = EBodySliderGroup::Body;

	/** Name shown beside the slider. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slider")
	FText DisplayName;

	/** Word at the slider's left end, such as "Narrow". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slider")
	FText LowLabel;

	/** Word at the slider's right end, such as "Broad". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slider")
	FText HighLabel;

	/** Starting position from 0 to 1 when a look doesn't set it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slider", meta = (ClampMin = "0", ClampMax = "1"))
	float DefaultValue = 0.5f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## Custody/CustodyRows.h

What happens after an arrest: booking, the one phone call, bail, the week out, court, sentences and time inside. The design is [docs/after-the-arrest.md](../docs/after-the-arrest.md). The custody code (`Custody/CustodyModel.h` in the Felonious Sim plugin) plays by them, and the automated tests read the same files; `Tools/caught.py` plays the numbers. They arrive with stage 2, so version one and the one-room demo don't import them. The rows stay on this page until Unreal needs them, like the crew's and the road's.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Progression/ProgressionRows.h" // EReleaseStage
#include "CustodyRows.generated.h"

/** Which part of getting caught a scene belongs to. */
UENUM(BlueprintType)
enum class ECustodyPhase : uint8
{
	Custody,
	Court,
	Prison,
};

/** Which set a scene plays on. */
UENUM(BlueprintType)
enum class ECustodyPlace : uint8
{
	Home,
	Van,
	BookingHall,
	HoldingCell,
	InterviewRoom,
	Courtroom,
	PrisonIntake,
	PrisonUnit,
	Street,
};

/** What the one phone call from booking does. */
UENUM(BlueprintType)
enum class EPhoneCallEffect : uint8
{
	LawyerEarly,
	BondReady,
	HomeKept,
	MoneyOffer,
	ExtraQuestions,
	RentWaits,
	FriendHelps,
	CrewRunsThings,
	Comfort,
	Nothing,
};

/** Who a way out depends on, besides you. */
UENUM(BlueprintType)
enum class EReleaseRouteNeeds : uint8
{
	Nothing,
	Friend,
	SafetyNet,
	Crew,
};

/** Something you spend an appointment on, or something the judge notices by itself. */
UENUM(BlueprintType)
enum class EDefenseWorkKind : uint8
{
	Appointment,
	Noticed,
};

/** What a rung of the sentence ladder is. */
UENUM(BlueprintType)
enum class ESentenceKind : uint8
{
	Free,
	Program,
	Fine,
	Probation,
	HouseArrest,
	County,
	Prison,
};

/** Where the sentence starts, or a step up or down from there. */
UENUM(BlueprintType)
enum class ESentenceFactorKind : uint8
{
	Start,
	Add,
};

/** Where an event or a routine happens. */
UENUM(BlueprintType)
enum class ECustodyWhere : uint8
{
	BailWeek,
	County,
	Prison,
	Parole,
};

/** How something is got inside. */
UENUM(BlueprintType)
enum class ETradeShelf : uint8
{
	Canteen,
	Swap,
	Contraband,
};

/** One row of DT_CustodyRules: the numbers for one version of getting caught. The row has the same name as the DT_CaseRules row in play. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCustodyRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** In-game days from release to the night before court. Court is the morning after. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 BailWeekDays = 7;

	/** Appointments a full day on bail holds: one in the morning, one in the afternoon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 AppointmentsPerDay = 2;

	/** In-game hours each one takes, there and back. The clock runs on, an hour at a time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 AppointmentHours = 2;

	/** Appointments left on the day you get out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 FirstDayAppointments = 1;

	/** More on that first day, for guessing right in the cell what gave you away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 GuessAppointments = 1;

	/** Small events picked at random for a week on bail (the rows of DT_CustodyEvents with a Weight). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 SmallEventsPerWeek = 2;

	/** Dollars a day-work appointment pays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float OddJobPayUSD = 70.f;

	/** Percent added to bail for each earlier arrest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float BailPerPriorPercent = 50.f;

	/** Percent added to bail if you have ever missed court. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float BailMissedCourtPercent = 100.f;

	/** Percent taken off bail for each tie to the town: a rent paid on time, a job, someone who came to the hearing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float BailPerTiePercent = 10.f;

	/** Most percent ties can take off bail. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float BailMaxTiesPercent = 30.f;

	/** Chance of losing at the end when what is left of the case is exactly at ProbableCauseAt (DT_CaseRules). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float GuiltyAtProbableCausePercent = 35.f;

	/** Chance of losing when it is at BeyondDoubtAt or above. Straight line in between, and on down below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float GuiltyAtBeyondDoubtPercent = 90.f;

	/** The chance never goes under this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float GuiltyMinPercent = 5.f;

	/** The chance never goes over this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float GuiltyMaxPercent = 97.f;

	/** Points of the judge's view that make one rung down the sentence ladder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 ViewPointsPerRung = 3;

	/** Most rungs a good view can take off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 ViewMaxRungsDown = 2;

	/** Below this many points the sentence goes up a rung (the BadView row of DT_SentenceFactors). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 ViewRungUpBelow = -1;

	/** Broken rules that send you back inside until court. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 StrikesToRevoke = 3;

	/** Highest rung a first arrest can reach, whatever adds up, unless the charge is severity 4 or 5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 FirstArrestMaxRung = 6;

	/** Days after a stay inside before rent that fell due counts as late. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 GraceDaysAfterRelease = 3;

	/** Weeks of rent owed after a stay inside, however long it was: 0 or 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 RentWeeksOwedAfterStay = 1;

	/** Parts a fine can be paid in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 FineParts = 5;

	/** In-game days between the parts of a fine. A missed part is a phone call, never an arrest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 DaysPerFinePart = 7;

	/** Dollars owed when any case ends, a dropped one too, on top of a fine and paid the same way. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float CourtCostsUSD = 300.f;

	/** Percent added to a part nobody paid. A week later it is taken at the door, down to BrokeBelowUSD. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float FineLateFeePercent = 10.f;

	/** With less than this in all, the player is broke: no collector takes any more, and there is day work. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float BrokeBelowUSD = 260.f;

	/** Shifts of day work a week for any broke player, arrested or not. On bail MaxTimes in DT_DefenseWork counts instead. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 DayWorkPerWeek = 2;

	/** In-game days between the regulars who come back after an arrest scared them off. 0: they never do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	int32 RegularBackDays = 7;

	/** How much they trust you when they come back, in percent of their StartingTrust. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float RegularBackTrustPercent = 50.f;

	/** Real minutes of play for each sentenced year. 0 while prison isn't built. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float PrisonMinutesPerYear = 0.f;

	/** Most real minutes any sentence takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float PrisonMaxMinutes = 0.f;

	/** Percent of a prison sentence served before the first parole hearing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float ParoleHearingAtPercent = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CustodyScenes: one scene between the arrest and the end of the case, in order. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCustodySceneRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Custody (cuffs to street), Court, or Prison. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	ECustodyPhase Phase = ECustodyPhase::Custody;

	/** Order of play. Unique, with gaps to add scenes between. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	int32 Order = 1;

	/** The set it plays on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	ECustodyPlace Place = ECustodyPlace::InterviewRoom;

	/** Name on the skip screen and in the playtest log. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FText DisplayName;

	/** Typical real minutes the first time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	float FirstMinutes = 0.f;

	/** Typical real minutes after that. 0 is skipped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	float RepeatMinutes = 0.f;

	/** What the player does with their hands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FText YouDo;

	/** What the player decides. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FText YouChoose;

	/** What comes out of it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scene")
	FText ItChanges;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_PhoneCalls: one person you can reach with your one phone call. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FPhoneCallRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Name, once they pick up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	FText DisplayName;

	/** Row name in DT_Characters, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	FName Character = NAME_None;

	/** Number to dial, from 555-0100 to 555-0199 (kept for fiction). Empty for a friend's real call or a crew member. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	FString Number;

	/** True if the number is painted on the wall, so nobody has to know it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	bool bOnTheWall = false;

	/** True if the call is recorded. Never for a lawyer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	bool bRecorded = false;

	/** What the call does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	EPhoneCallEffect Effect = EPhoneCallEffect::Nothing;

	/** How much: extra questions, percent off the first payment, dollars or days, depending on Effect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	float EffectAmount = 0.f;

	/** Their first line. Empty for a real friend. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	FText WhatTheySay;

	/** What the player reads afterwards. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Call")
	FText WhatItDoes;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_ReleaseRoutes: one way out after the bail hearing. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FReleaseRouteRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Name on the ways-out screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	FText DisplayName;

	/** Who it depends on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	EReleaseRouteNeeds Needs = EReleaseRouteNeeds::Nothing;

	/** Percent of the bail paid now. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	float PayNowPercent = 0.f;

	/** Percent of the bail paid later, before court. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	float PayLaterPercent = 0.f;

	/** Last day of the week on bail to pay the later part. 0 when there is none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	int32 PayLaterByDay = 0;

	/** Percent of the bail that comes back when you show up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	float ReturnedPercent = 0.f;

	/** Most serious charge it takes, 1 to 5 (DT_CaseCharges). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	int32 MaxSeverity = 5;

	/** Most earlier arrests it takes. 99 takes anyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	int32 MaxPriors = 99;

	/** False for waiting inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	bool bGetsYouOut = false;

	/** Real minutes the wait takes. 0 when it gets you out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	float MinutesInside = 0.f;

	/** The line under the name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Route")
	FText YouRead;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Conditions: one rule you live under, on bail or on a sentence served at home. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FConditionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Name on the rules sheet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	FText DisplayName;

	/** Applies when you, friends, family or the crew paid all of the bail. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bPaidInFull = false;

	/** Applies on a bondsman's bond. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bBond = false;

	/** Applies on supervised release. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bSupervised = false;

	/** Applies in the first-offender program. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bProgram = false;

	/** Applies on probation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bProbation = false;

	/** Applies under house arrest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bHouseArrest = false;

	/** Applies on parole. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	bool bParole = false;

	/** Times a week it comes up. 0 for a rule that is always on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	int32 TimesPerWeek = 0;

	/** Appointments each time takes. 0 for a call or a rule at home. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	int32 Appointments = 0;

	/** Hour it starts, 0 to 23. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	int32 FromHour = 0;

	/** Hour it ends, 0 to 23. Smaller than FromHour runs past midnight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	int32 ToHour = 0;

	/** Chance a broken rule is noticed at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	float NoticedPercent = 100.f;

	/** Missed or noticed times that make one break: 2 for the bondsman's calls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	int32 MissesPerStrike = 1;

	/** Strikes for breaking it. As many as StrikesToRevoke sends you straight back in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	int32 StrikesIfBroken = 1;

	/** The line on the rules sheet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	FText YouRead;

	/** What it is in play. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rule")
	FText HowItPlays;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_WeakSpots: what a week's work can do to one kind of evidence. Row names are the kinds in DT_CaseEvidence. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FWeakSpotRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Appointments the work takes. 0 means there is no weak spot, and the file says so. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	int32 Appointments = 0;

	/** Dollars the work costs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	float CostUSD = 0.f;

	/** Share of this kind's strength left after the lawyer argues it, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	float KeepsShare = 1.f;

	/** The same, when something from before the arrest helps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	float KeepsShareHelped = 1.f;

	/** A Tag in DT_StoryTags that helps if it happened in this run, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	FString HelpedByEvent;

	/** A DT_Equipment row that helps if it was in the room before the arrest, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	FName HelpedByItem = NAME_None;

	/** The line in the case file. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	FText FileNote;

	/** The work, in one line. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	FText YouDo;

	/** What the player reads when something helped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "WeakSpot")
	FText HelpedLine;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_DefenseWork: something else to do with an appointment, or something the judge notices. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FDefenseWorkRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Appointment, or Noticed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	EDefenseWorkKind Kind = EDefenseWorkKind::Appointment;

	/** Name on the door list, or on the judge's sheet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	FText DisplayName;

	/** Appointments it takes. 0 for Noticed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	int32 Appointments = 0;

	/** Dollars it costs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	float CostUSD = 0.f;

	/** Dollars it pays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	float PaysUSD = 0.f;

	/** Points added to the judge's view each time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	int32 ViewPoints = 0;

	/** Most times it counts in one case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	int32 MaxTimes = 1;

	/** Another row that has to be done first, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	FName AfterWork = NAME_None;

	/** How many times that row has to be done. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	int32 AfterTimes = 0;

	/** What the player does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	FText YouDo;

	/** What the judge's sheet says about it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Work")
	FText JudgeLine;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Lawyers: one kind of lawyer. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FLawyerRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Name on the lawyer screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	FText DisplayName;

	/** Row in DT_Unlocks that gets you this lawyer, with its price. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	FName UnlockRow = NAME_None;

	/** Lines of the case file they have time to explain at the visit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	int32 QuestionsAtVisit = 0;

	/** Weak spots they can argue in one case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	int32 SpotsArgued = 0;

	/** Points they take off the chance of losing at the end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	float GuiltyCutPercent = 0.f;

	/** What the player reads about them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lawyer")
	FText YouRead;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Deals: one offer from the prosecutor. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FDealRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Name on the offer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FText DisplayName;

	/** Day of the week on bail it is made. 0 is the hearing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	int32 OfferDay = 0;

	/** Last day it can be taken. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	int32 ExpiresDay = 0;

	/** Rungs off the sentence when the case is under BeyondDoubtAt that day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	int32 RungsDownWeak = 0;

	/** Rungs off when it is at or over it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	int32 RungsDownStrong = 0;

	/** Most serious charge it is offered for, 1 to 5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	int32 MaxSeverity = 5;

	/** True if it asks you to give someone up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	bool bCooperate = false;

	/** What the prosecutor says. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deal")
	FText YouRead;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SentenceLadder: one sentence. When two rows share a rung, the game uses the newest one the stage has that the player qualifies for. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSentenceLadderRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Step on the ladder, from 0 (dropped). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	int32 Rung = 0;

	/** What it is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	ESentenceKind Kind = ESentenceKind::Free;

	/** Name on the ladder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	FText DisplayName;

	/** Most earlier convictions it takes. 99 takes anyone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	int32 MaxPriors = 99;

	/** True if it goes on your record. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	bool bConviction = false;

	/** Dollars to pay, all at once or in parts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	float FineUSD = 0.f;

	/** In-game days it lasts. The world outside moves on by this much while you are inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	int32 DaysOutside = 0;

	/** Sentenced years, for prison. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	float Years = 0.f;

	/** Real minutes of play inside. 0 when you serve it at home. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	float RealMinutes = 0.f;

	/** What the player reads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sentence")
	FText YouRead;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SentenceFactors: one step in working out the sentence. Every step is shown. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSentenceFactorRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factor")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Start for the Severity rows, Add for the rest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factor")
	ESentenceFactorKind Kind = ESentenceFactorKind::Add;

	/** The rung to start on, or steps up (above 0) or down (below 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factor")
	int32 Rungs = 0;

	/** Most times it counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factor")
	int32 MaxTimes = 1;

	/** Name beside the step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factor")
	FText DisplayName;

	/** What the player reads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Factor")
	FText YouRead;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CustodyEvents: something that happens on bail, in county, in prison or on parole. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCustodyEventRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Where it can happen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	ECustodyWhere Where = ECustodyWhere::BailWeek;

	/** Day it always happens on, or 0 to be picked by Weight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	int32 Day = 0;

	/** Hour it starts, 0 to 23. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	int32 Hour = 0;

	/** How often it is picked, against the others in the same place. 0 for a fixed day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	float Weight = 0.f;

	/** A picked event only happens under this rule (a DT_Conditions row) or with this kind of evidence in the file (a DT_CaseEvidence row). None for any week. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FName OnlyWith = NAME_None;

	/** Dollars on offer, shown as {Pays} in the text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	float PaysUSD = 0.f;

	/** Name in the playtest log. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FText DisplayName;

	/** What the player sees. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FText WhatHappens;

	/** What the player decides. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FText YouChoose;

	/** What comes out of it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Event")
	FText ItChanges;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_InsideRoutines: something to do with a block of time inside. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FInsideRoutineRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** County or Prison. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	ECustodyWhere Where = ECustodyWhere::Prison;

	/** Name on the day sheet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FText DisplayName;

	/** An inside Source in DT_SkillXp, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FName PracticeSource = NAME_None;

	/** Soups one block pays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	float SoupsPerBlock = 0.f;

	/** Days one block takes off a prison sentence. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	float GoodDaysPerBlock = 0.f;

	/** What it gets you close to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FText OpensDoor;

	/** What the player does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Routine")
	FText YouDo;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_InsideTrade: something to buy, swap or hide inside. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FInsideTradeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Roadmap stage or update that first uses this row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	EReleaseStage Release = EReleaseStage::Stage2;

	/** Canteen, Swap or Contraband. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	ETradeShelf Shelf = ETradeShelf::Canteen;

	/** Its name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	FText DisplayName;

	/** Price in soups. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	float PriceSoups = 0.f;

	/** Most you can keep. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	int32 MaxHeld = 1;

	/** Chance one cell search finds it. 0 for things you may have. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	float FoundPercent = 0.f;

	/** What the player reads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trade")
	FText YouRead;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## UI/SettingsRows.h

The settings screen's rows and choices, and the words shown for sounds. What each setting does, where it is saved and how the screen is built from these tables is in [settings and accessibility](../docs/settings-and-accessibility.md). Paste them in when the settings screen is built (build week 23), and `FSoundCaptionRow` a week earlier with the sounds.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SettingsRows.generated.h"

/** The settings screen's four tabs. */
UENUM(BlueprintType)
enum class ESettingTab : uint8
{
	Controls,
	Sound,
	Display,
	Captions
};

/** What the player moves. ChoiceFromPC is a list the PC gives, such as its resolutions. Page opens another screen. */
UENUM(BlueprintType)
enum class ESettingKind : uint8
{
	Slider,
	Switch,
	Choice,
	ChoiceFromPC,
	Page
};

/** How a slider's number is written: 90°, 75%, 1.0×, or plain. */
UENUM(BlueprintType)
enum class ESettingUnit : uint8
{
	None,
	Percent,
	Degrees,
	Times
};

/** Where the value is saved. The run's own save never holds a setting. */
UENUM(BlueprintType)
enum class ESettingStore : uint8
{
	/** SG_Settings, our own small save. */
	SettingsSave,
	/** Unreal's GameUserSettings.ini. */
	GameUserSettings,
	/** Enhanced Input's own save of changed keys. */
	KeyBindings
};

/** The volume slider a sound listens to. Every sound belongs to exactly one. (Unreal has its own ESoundGroup, so this can't be called that.) */
UENUM(BlueprintType)
enum class EVolumeSlider : uint8
{
	Music,
	Background,
	Effects,
	Cues,
	Voices
};

/** One row of DT_Settings: one line on the settings screen. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSettingRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. The screen skips rows from later versions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** The tab it sits on. Rows show in the table's order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingTab Tab = ESettingTab::Controls;

	/** Slider, switch, choice, a choice the PC fills in, or a page of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingKind Kind = ESettingKind::Slider;

	/** Name on the row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	FText DisplayName;

	/** One plain sentence under the list, for the row that has focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	FText Help;

	/** Slider only: the left end. 0 otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	float MinValue = 0.0f;

	/** Slider only: the right end. 0 otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	float MaxValue = 0.0f;

	/** Slider only: how far one press moves it. 0 otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	float Step = 0.0f;

	/** What a new player gets, and what Defaults puts back: a number, True or False, or the Value of one option. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	FString DefaultValue;

	/** How a slider's number is written. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingUnit Unit = ESettingUnit::None;

	/** Where the value is saved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingStore Store = ESettingStore::SettingsSave;

	/** Designer notes, mostly the Unreal node that applies it. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SettingOptions: one answer of a Choice setting, in the order they show. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSettingOptionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Row in DT_Settings it belongs to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option")
	FName Setting;

	/** What gets saved and what the code compares: one word or a whole number. Never change it once players have saves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option")
	FString Value;

	/** What the player reads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option")
	FText DisplayName;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SoundCaptions: a sound that tells the player something, and how to know it without hearing it. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSoundCaptionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** The words, in square brackets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Caption")
	FText Caption;

	/** The volume slider this sound listens to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Caption")
	EVolumeSlider SoundGroup = EVolumeSlider::Cues;

	/** The sound's asset name, or None until it exists. For people: the game shows a caption by its row name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Caption")
	FName Sound;

	/** What the room shows at the same moment. Never empty: a sound alone can't carry news. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes")
	FString SeenAs;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## UI/ScreenTextRow.h

The small words on version one's screens: what a key does, why it can't, first-use hints, words the code fills in, and the loading tips. Where each one shows and how long it may be is in [the small words](../docs/ui/screen-text.md). Paste it in at build week 11.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ScreenTextRow.generated.h"

/** Where a piece of screen text shows. */
UENUM(BlueprintType)
enum class EScreenTextKind : uint8
{
	/** The look-at prompt: what the key does. */
	Verb,
	/** Greyed, beside or in place of the verb: why the key does nothing right now. */
	Reason,
	/** The prompt's second line, until that player has done it once. A row ending in _Pad is for a gamepad, one ending in _Press for Hold to use: Press on and off. */
	Hint,
	/** A word or line one screen shows and code picks or fills in. */
	Screen,
	/** One of these, picked at random, while the studio loads. */
	Tip
};

/** One row of DT_ScreenText: a word or a short line on a screen that nobody says out loud. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FScreenTextRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Where it shows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	EScreenTextKind Kind = EScreenTextKind::Screen;

	/** What the player reads. Words in {braces} are filled in with Format Text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (MultiLine = true))
	FText Text;

	/** Where it comes up, for whoever builds or translates it. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## Audio/SoundscapeRow.h

What music and background sound plays when. The rules behind the columns are in [the audio direction](../docs/audio/README.md). `SoundGroup` uses `EVolumeSlider`, the five volume sliders, which the settings tables use too: keep one copy of that enum, in `UI/SettingsRows.h`, because two with the same name stop the project from building.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Sound/SoundBase.h"
#include "UI/SettingsRows.h"
#include "SoundscapeRow.generated.h"

/** Loop: plays for as long as its hours, weather and tension fit. Spot: plays once at random gaps while they fit. Cue: plays once when StartsOn happens. */
UENUM(BlueprintType)
enum class ESoundscapeKind : uint8
{
	Loop,
	Spot,
	Cue
};

/** The weather a row needs. Any plays in all of them. */
UENUM(BlueprintType)
enum class ESoundscapeWeather : uint8
{
	Any,
	Dry,
	Rain,
	Storm
};

/** One row of DT_Soundscape. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSoundscapeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this sound. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Loop, Spot or Cue. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	ESoundscapeKind Kind = ESoundscapeKind::Loop;

	/** The volume slider this sound listens to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	EVolumeSlider SoundGroup = EVolumeSlider::Background;

	/** The sound wave, or the MetaSound that picks one of its takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<USoundBase> Sound;

	/** How many takes the MetaSound picks from. 1 means Sound is a single sound wave. For people and the data check. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	int32 Takes = 1;

	/** The actor it comes from, by its actor tag, or Room for in both ears. The same word as its Name in docs/level/studio-layout.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where")
	FName Place;

	/** Game hour it may start playing, 0 to 24. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float FromHour = 0.f;

	/** Game hour it stops. Lower than FromHour means it plays past midnight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float ToHour = 24.f;

	/** Weather it needs, or Any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	ESoundscapeWeather Weather = ESoundscapeWeather::Any;

	/** Lowest tension step it plays at, 0 to 3. The step follows signs the player was shown, never the heat number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 MinTension = 0;

	/** Highest tension step it plays at, 0 to 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 MaxTension = 3;

	/** Event that starts it, or None. A Cue always has one; a Loop with one waits for it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	FName StartsOn;

	/** Event that silences it for HushSeconds, or None. Heat.Noticed means any event under it, such as Heat.Noticed.SmellLeak. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	FName HushedBy;

	/** Real seconds it stays silent after HushedBy happens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float HushSeconds = 0.f;

	/** Spots only: shortest wait between plays, in real seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float MinGapSeconds = 0.f;

	/** Spots only: longest wait between plays, in real seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float MaxGapSeconds = 0.f;

	/** Real seconds to fade in and out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float FadeSeconds = 0.f;

	/** Loudness, 0 to 1. Every file is equally loud, so this column is the whole mix. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float Volume = 1.f;

	/** Falls silent at once in an outage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	bool bNeedsPower = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

## Case rows: in the FeloniousSim plugin

`FCaseRulesRow` (DT_CaseRules), `FCaseEvidenceRow` (DT_CaseEvidence), `FCaseFeedRow` (DT_CaseFeeds), `FCaseWarrantRow` (DT_CaseWarrants) and `FCaseChargeRow` (DT_CaseCharges) live in the simulation plugin, next to the case file that reads them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseDataRows.h), with a one-line comment on every column. Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The columns are the same as in the CSVs, and `bash Tools/test-sim.sh` fails if the two drift apart. The case file arrives with stage 2, so version one and the one-room demo don't import these tables. The one column they do see is `CaseRules` in `DT_GameRules` (`None` in both demo presets), which is in `FGameRulesRow`.

## World rows: not yet

`DT_Districts`, `DT_Blocks`, `DT_Places`, `DT_Properties`, `DT_PropertyRules`, `DT_TravelModes`, `DT_Brands` and `DT_Signs` start with stage 2, so they have no Unreal row structs yet and version one doesn't import them. Until then every column is explained in [`World/README.md`](World/README.md), and `Tools/check-data.py` holds their types and limits. The structs get written when stage 2's first block is built. The one column version one does see is `PropertyRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Arrest story rows: not yet

`DT_CaughtCast`, `DT_CaughtScenes` and `DT_CaughtLines` start with stage 2, so they have no Unreal row structs yet and version one doesn't import them. They are `DT_Characters`, `DT_StoryScenes` and `DT_Barks` with a `Release` in place of the `Version`, and until then their columns are explained in [`Story/README.md`](Story/README.md#the-story-after-an-arrest).

## Rival story rows: not yet

`DT_RivalCast`, `DT_RivalScenes` and `DT_RivalLines` start with stage 3, so they have no Unreal row structs yet and version one doesn't import them. They are `DT_Characters`, `DT_StoryScenes` and `DT_Barks` with a `Release` in place of the `Version` and a `Standing`, and until then their columns are explained in [`Story/README.md`](Story/README.md#the-rival-crews-story).

## Crew story rows: not yet

`DT_CrewCast`, `DT_CrewScenes`, `DT_CrewLines` and `DT_CrewNames` start with Update 2, so they have no Unreal row structs yet and version one doesn't import them. Until then their columns are explained in [`Story/README.md`](Story/README.md#what-the-crew-says).

## Radio rows: not yet

`DT_RadioItems` and `DT_RadioLines` belong to demo version 5's radio, so they have no Unreal row structs yet and version one doesn't import them. Until then every column is explained in [`Radio/README.md`](Radio/README.md), and `Tools/check-data.py` holds their types and limits. The demo's radio lines are in `DT_Barks`, which already has its struct.

## Phone rows: not yet

`DT_PhoneContacts`, `DT_PhoneItems`, `DT_PhoneLines` and `DT_PhoneRules` start with demo version 3, so they have no Unreal row structs yet and version one doesn't import them. Until then every column is explained in [`Phone/README.md`](Phone/README.md), and `Tools/check-data.py` holds their types and limits. Players read `ShownAs`, `Line`, `Choice1` and `Choice2`, so make those `FText`. Orders and the story's texts are in `DT_Barks` and `DT_StoryScenes`.

## Money rows: not yet

`DT_MoneyRules`, `DT_MoneyLaws` and `DT_FrontTypes` belong to the stage 3 slice, so they have no Unreal row structs yet and version one doesn't import them. Until then the column reference is the model that reads them: `FRules`, `FLaws` and `FFrontType` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h), with a one-line comment on every field, and the column lists in `Tools/check-data.py`. The row structs join the plugin, next to that model, when the slice's front business is built. The one column version one does see is `MoneyRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Crew rows: not yet

`DT_CrewRules`, `DT_CrewRoles`, `DT_CrewHires`, `DT_CrewLoyalty` and `DT_CrewMistakes` belong to Update 2, so they have no Unreal row structs yet and nothing before then imports them. Until then the column reference is the model that reads them: `FRules`, `FRoleRow`, `FHireRow`, `FLoyaltyRow` and `FMistakeRow` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/CrewModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/CrewModel.h), with a comment on the fields whose names don't say it all, and the column lists in `Tools/check-data.py`. The one column version one does see is `CrewRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Road rows: not yet

`DT_RoadRules`, `DT_Vehicles`, `DT_CarryPlaces`, `DT_StopReasons` and `DT_StopAnswers` belong to stage 3, so they have no Unreal row structs yet and nothing before then imports them. Until then the column reference is the model that reads them: `FRules`, `FVehicleRow`, `FPlaceRow`, `FReasonRow` and `FAnswerRow` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Road/RoadModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Road/RoadModel.h), and the column lists in `Tools/check-data.py`. The one column version one does see is `RoadRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Product rows: not yet

The tables in [`Products/`](Products/README.md) start in Update 1, so they have no Unreal row structs yet and version one doesn't import them. Until the product model is built, the column reference is [Products/README.md](Products/README.md) and the column lists in `Tools/check-data.py`.

## Rival rows: not yet

The tables in [`Rivals/`](Rivals/README.md) start in stage 3, so they have no Unreal row structs yet and version one doesn't import them. Until then the column reference is [Rivals/README.md](Rivals/README.md), the model that reads the stage 3 rows ([`Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h)) and the column lists in `Tools/check-data.py`. The one column version one does see is `RivalRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Deputy rows: not yet

The tables in [`Deputy/`](Deputy/README.md) belong to the one-hour test after stage 2, so they have no Unreal row structs yet and nothing before then imports them. Until then the column reference is [Deputy/README.md](Deputy/README.md), the model that reads them ([`Plugins/FeloniousSim/Source/FeloniousSim/Public/Deputy/DeputyModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Deputy/DeputyModel.h)) and the column lists in `Tools/check-data.py`. The one column version one does see is `DeputyRules` in `DT_GameRules` (`None` in every preset), which is already in `FGameRulesRow`.

## Rows for running a front: not yet

The tables in [`Fronts/`](Fronts/README.md) start in stage 3, so they have no Unreal row structs yet and version one doesn't import them. Until then the column reference is [Fronts/README.md](Fronts/README.md), the model that reads the stage 3 rows ([`Plugins/FeloniousSim/Source/FeloniousSim/Public/Fronts/FrontModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Fronts/FrontModel.h)) and the column lists in `Tools/check-data.py`. The one column version one does see is `FrontVisitRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.
