# Row structs for the data tables

Unreal needs a **row struct** for each data table: a C++ struct whose properties have the same names as the CSV's columns. This file holds those structs, ready to paste in when the Unreal project's `Source/` folder exists (week 1, "the empty data tables are wired in"). It is also the column reference: every column has a one-line comment that says what it means and its unit.

How to add them:

1. Create each header at the path in its heading, under `Source/FeloniousActivity/`.
2. Run `bash Tools/generate-project-files.sh`, then `bash Tools/build-editor.sh` with the editor closed.
3. Open the editor and import the CSVs as described in [README.md](README.md#import-a-table-into-unreal).

Rules that keep the CSVs and the structs in step:

- A property name must match its column header exactly, including case.
- Adding a column means changing three places in the same commit: the CSV, the struct here (and in `Source/`), and the table's entry in `TABLES` in [`Tools/check-data.py`](../Tools/check-data.py).
- References to rows in other tables are `FName`s holding a row name, and `None` means "no row".
- Prices are in dollars as typed in the CSV. Game code converts them to whole cents (`int64`) when it loads them, so money never drifts by fractions of a cent: `FMath::RoundToInt64(PriceUSD * 100.0)`.
- Columns named in this file and not yet used by any system are still imported. Game code simply ignores them until the version that needs them is built.

## Core/GameRulesRow.h

Read by every system. `EWeekday` lives here because the economy uses it too.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameRulesRow.generated.h"

/** Days of the week: the start day, paydays and rent day. */
UENUM(BlueprintType)
enum class EWeekday : uint8
{
	Monday,
	Tuesday,
	Wednesday,
	Thursday,
	Friday,
	Saturday,
	Sunday
};

/**
 * One row of DT_GameRules: a preset of whole-game numbers.
 * The game picks one row (VersionOne while stage 1 is built) and loads rows of the other
 * tables whose Version is at or below this row's DemoVersion.
 * 0 in any column means "not used in this preset".
 */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FGameRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Highest demo version (1 to 6) this preset plays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 DemoVersion = 1;

	/** Row name in DT_PlantRules (the plant sim's table): how fast plants grow in this preset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName PlantRules;

	/** Row name in DT_CraftRules: grab sizes on the scale, and how skill grows (none in VersionOne). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName CraftRules;

	/** Real minutes for one whole in-game day, night included. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float RealMinutesPerGameDay = 15.f;

	/** Day of the week on day 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	EWeekday StartDayOfWeek = EWeekday::Monday;

	/** Hour (0 to 23) the player wakes up after sleeping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 WakeUpHour = 7;

	/** Hour night starts: visitors after this look suspicious and fan noise counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 NightStartHour = 22;

	/** Hour night ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 NightEndHour = 6;

	/** Days until the demo ends with a score. 0 means no end: only eviction ends the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 DemoLengthDays = 0;

	/** Cash in the jar on day 1, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	float StartingCashUSD = 0.f;

	/** Row name in DT_Seeds and DT_PlantStrains: the strain in the starter kit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FName StarterStrain;

	/** Seeds in the starter kit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	int32 StarterSeedCount = 0;

	/** Lowest price per gram the phone lets you set, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float PlayerMinPricePerGramUSD = 0.f;

	/** Highest price per gram the phone lets you set, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float PlayerMaxPricePerGramUSD = 0.f;

	/** Days rent can be late before eviction. 0 means evicted on rent day if the jar can't pay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 EvictionDaysLate = 0;

	/** Grams the shady contact fronts you at the start (#266). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float FrontedProductGrams = 0.f;

	/** What you owe the contact for the fronted product, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float FrontedDebtUSD = 0.f;

	/** Game day the debt is due. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	int32 FrontDueDay = 0;

	/** What the contact pays per gram if you sell your harvest to him in bulk, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float ContactBuysPerGramUSD = 0.f;

	/** What an ounce costs from the contact, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float ContactOuncePriceUSD = 0.f;

	/** How much his prices rise each week you keep buying, in percent (#296, a supplier who squeezes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float ContactPriceRisePercent = 0.f;

	/** Visitors a day before the neighbors notice the traffic (#156). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	int32 MaxVisitorsPerDay = 0;

	/** Equipment louder than this, in decibels, at night counts as noise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float NightNoiseLimitDb = 0.f;

	/** An electric bill this many percent above normal living counts as a spike (#234). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float PowerSpikePercent = 0.f;

	/** Watts the studio's circuit takes before the breaker trips (one 15 amp, 120 volt circuit at 80%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float CircuitLimitWatts = 0.f;

	/** Cash saved by the last day that earns the good ending. 0 means no such ending. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Endings")
	float MovingUpSavingsUSD = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```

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

## Economy/EconomyRows.h

The customers, bag sizes, grades, seeds, bills and trust changes.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/GameRulesRow.h"
#include "EconomyRows.generated.h"

/** How often a customer buys. */
UENUM(BlueprintType)
enum class ECustomerProfile : uint8
{
	Occasional,
	Regular,
	Heavy
};

/** A strain's smell family, and what a customer likes. Any means no preference. */
UENUM(BlueprintType)
enum class EScentFamily : uint8
{
	Any,
	PepperyCitrus,
	EarthyPine,
	FruityHerbal
};

/** One row of DT_Customers. The row name matches the character's row in Data/Story/DT_Characters. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FCustomerRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this customer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Name shown in texts and the notebook. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Who")
	FText DisplayName;

	/** Age in years. Always 18 or over (content rule 5); the data check refuses anything lower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Who", meta = (ClampMin = 18))
	int32 Age = 18;

	/** Their job, as they would say it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Who")
	FText Occupation;

	/** How often they buy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habits")
	ECustomerProfile Profile = ECustomerProfile::Regular;

	/** Row name in DT_PackageSizes: the bag they usually ask for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habits")
	FName UsualOrder;

	/** Average orders a week while they have money. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habits")
	float OrdersPerWeek = 1.f;

	/** Game day of their first text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habits")
	int32 FirstDay = 1;

	/** What they pay per gram without haggling, in dollars, for Good product. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float PaysPerGramUSD = 0.f;

	/** The most per gram they will pay after one round of haggling. Above this they leave. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float HaggleLimitPerGramUSD = 0.f;

	/** Grams a bag can be short before they complain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float LightBagToleranceGrams = 0.f;

	/** Dollars they can spend in a week. When it runs out they stop ordering, or ask for credit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float WeeklyBudgetUSD = 0.f;

	/** Day their budget refills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	EWeekday PayDay = EWeekday::Friday;

	/** Smell family they like best. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Taste")
	EScentFamily PreferredScent = EScentFamily::Any;

	/** How much potency counts when they judge a bag. The three weights add up to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Taste")
	float PotencyWeight = 0.34f;

	/** How much smell counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Taste")
	float AromaWeight = 0.33f;

	/** How much looks count. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Taste")
	float LookWeight = 0.33f;

	/** How much a higher price cuts their orders: 1 means 10% dearer gives about 10% fewer orders. 0 means price doesn't matter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Taste")
	float PriceElasticity = 1.f;

	/** Hours they will wait around the agreed time before the meeting counts as missed (#101). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float MeetingWindowHours = 2.f;

	/** Trust in you on the first visit, 0 to 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float StartingTrust = 50.f;

	/** Chance each week they bring a friend, before trust changes it (#21). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float ReferralChancePerWeek = 0.f;

	/** Chance per order that they ask to pay later (#24). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float AsksForCreditChance = 0.f;

	/** Chance they give your name away if they get into trouble. 1 for an undercover buyer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float TalkRisk = 0.f;

	/** Chance per sale that they pay with a fake bill (#179). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float FakeBillChance = 0.f;

	/** Row name in DT_Customers of whoever brings them, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	FName ReferredBy;

	/** An undercover buyer (#34). Every sale to them adds UndercoverSale heat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	bool bIsUndercover = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_PackageSizes: a bag size customers can order. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FPackageSizeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** How it reads in an order text, such as "an eighth". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag")
	FText DisplayName;

	/** Grams in the bag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag")
	float Grams = 1.f;

	/** The going rate in Corvale for this bag of Good product, in dollars. The phone shows it as a hint when you set your price. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag")
	float StreetPriceUSD = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_GradePrices. Row names are the plant sim's grades: Exotic, Loud, Good, Mids, Shake. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FGradePriceRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this grade. Version one has Good only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Every customer price is multiplied by this for product of this grade. Good is 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price")
	float PriceMultiplier = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Seeds: a strain as the shop sells it. The row name matches its row in DT_PlantStrains. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FSeedRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this strain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Strain name shown in the shop and on labels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText DisplayName;

	/** Price of one seed, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	float PriceUSD = 0.f;

	/** Who sells it: Plumber (the contact's row in DT_Characters), Online (the phone shop) or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FName SoldBy;

	/** Chance in percent that a seed grows a female plant. Males make no product (#292). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	float FemaleChancePercent = 99.f;

	/** Its smell family, which customers' PreferredScent compares against. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	EScentFamily ScentFamily = EScentFamily::EarthyPine;

	/** One line of shop text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText ShopBlurb;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Bills: a bill that comes due on a schedule. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FBillRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this bill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Name on the reminder text and the day summary. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bill")
	FText DisplayName;

	/** Who it is paid to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bill")
	FText PaidTo;

	/** Fixed amount each time, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bill")
	float FixedAmountUSD = 0.f;

	/** Price per unit used, in dollars, such as per kWh. Work the bill out in double precision, then round to whole cents. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bill")
	float PricePerUnitUSD = 0.f;

	/** The unit PricePerUnitUSD is for, such as kWh, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bill")
	FName Unit;

	/** Units of normal living a day (lights, fridge, laptop), billed on top of what the grow uses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bill")
	float BaselineUnitsPerDay = 0.f;

	/** Days between bills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Schedule")
	int32 IntervalDays = 7;

	/** Game day of the first bill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Schedule")
	int32 FirstDueDay = 7;

	/** Days it can be late before the late fee. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Schedule")
	int32 GraceDays = 0;

	/** Added once when the grace days run out, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Schedule")
	float LateFeeUSD = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_TrustEvents: how one thing you do changes a customer's trust. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FTrustEventRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 3;

	/** Points added to the customer's trust (0 to 100). Negative takes trust away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trust")
	float TrustChange = 0.f;

	/**
	 * Word of mouth, from -1 to 1. Positive adds to their referral chance that week.
	 * Negative is the chance they warn a friend off you (#21).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trust")
	float WordOfMouth = 0.f;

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

## Heat/HeatRows.h

What raises heat, and what happens as it rises. Heat runs from 0 to 100.

```cpp
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HeatRows.generated.h"

/** One row of DT_HeatEvents: something that raises heat. The row name is the game event's name. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FHeatEventRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 2;

	/** How it reads in the "what gave you away" list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	FText DisplayName;

	/** Heat added each time it happens (per hour or per point where the notes say so). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float HeatAdded = 0.f;

	/** Game days for this heat to fade away completely, at an even rate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float FadeDays = 1.f;

	/** Who notices: Neighbor, Landlord, Police, Utility, DeliveryDriver, Repairman. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	FName NoticedBy;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_HeatLevels: a band of heat and what it can set off. Rows go from low to high. */
USTRUCT(BlueprintType)
struct FELONIOUSACTIVITY_API FHeatLevelRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 2;

	/** Name shown on the heat meter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	FText DisplayName;

	/** Heat at which this level starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	float MinHeat = 0.f;

	/** Game event this level can set off, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	FName ResponseEvent;

	/** Chance each game day, while at this level, that ResponseEvent happens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	float ChancePerDay = 0.f;

	/** True if ResponseEvent can happen only once per run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level")
	bool bOnlyOnce = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```
