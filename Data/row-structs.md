# Row structs for the data tables

Unreal needs a **row struct** for each data table: a C++ struct whose properties have the same names as the CSV's columns. This file says where each table's struct lives, and holds the structs for tables of later versions that no code reads yet, ready to paste in when their version is built. For those it is also the column reference: every column has a one-line comment that says what it means and its unit.

**Every table version one imports has its struct in the Felonious Sim plugin already,** as real C++ that is compiled and checked on every push, and so does every table a simulation reads. Nothing has to be pasted for the one-room demo. Each has a short section below that links to its header: the plant, genetics and grow room tables in `Public/Growing/`, the gear in `Public/Growing/EquipmentRow.h`, the places for pots and lamps in `Public/Growing/GrowSpotRow.h`, crafting in `Public/Crafting/CraftingRows.h`, the story tables in `Public/Story/StoryRows.h`, the refused names in `Public/Naming/NamingRows.h`, the nudges in `Public/Core/OnboardingRow.h`, settings, captions and screen text in `Public/UI/`, the soundscape in `Public/Audio/SoundscapeRow.h`, and the game rules and economy tables as listed [below](#coregamerulesrowh-and-economyeconomydatarowsh-in-the-felonious-sim-plugin).

How to add the ones that are still written out here:

1. Create each header at the path in its heading, under `Source/FeloniousActivity/`. One of them includes another by its folder: `Custody/CustodyRows.h` includes `Progression/ProgressionRows.h`. If the build says that file isn't found, add `PrivateIncludePaths.Add(ModuleDirectory);` to `Source/FeloniousActivity/FeloniousActivity.Build.cs`.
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
| `Economy/DT_BulkBuyers` | `FBulkBuyerRow` | [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/BulkBuyerRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/BulkBuyerRows.h) |
| `Economy/DT_HaggleReasons`, `DT_HaggleRules` | `FHaggleReasonRow`, `FHaggleRulesRow` | [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/HaggleRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/HaggleRows.h) |

The selling model reads these columns, and `bash Tools/test-sim.sh` fails if one is missing from its struct or isn't copied into the model:

- `DT_GameRules`: `DemoVersion`, `StartDayOfWeek`, `WakeUpHour`, `NightStartHour`, `StartingCashUSD`, `StartingPricePerGramUSD`, `PlayerMinPricePerGramUSD`, `PlayerMaxPricePerGramUSD`, `OrderTextFirstHour`, `FirstTextBeforeHour`, `VisitFirstHour`, `DoorWaitMinutes`, `FirstVisitHoursAfterText`, `EvictionDaysLate`, `Slices` (text, the slices this preset plays, `A + B`), `bPriceFollowsScore` (True or False), `bDiscountTries` (True or False), `bCanOfferLess` (True or False), `bBuysExtra` (True or False, whether Val buys the extra), `BiggerBagsFromDay` (a day), `BagsToStepUp` (fair bags in a row, 0 for off), `BagsAWeekCovered`, `RefuseBelowSafety` (0 to 100, 0 for never), `BranchGrams` (grams once dry, 0 for no branch), `BranchQuality` (0 to 1).
- `DT_Customers`: `Version`, `UsualOrder`, `OrdersPerWeek`, `FirstDay`, `PaysPerGramUSD`, `HaggleLimitPerGramUSD`, `WalkAwayChanceAtLimit`, `LightBagToleranceGrams`, `WeeklyBudgetUSD`, `PayDay`, `TakesHalfChance` (0 to 1), `TopOrder` (a `DT_PackageSizes` row or None).
- `DT_PackageSizes`: `Version`, `Slice` (a name, or blank), `Grams`, `StreetPriceUSD`, `PriceShare` (above 0, up to 1). `DT_GradePrices`: `Version`, `Slice` (a name, or blank), `PriceMultiplier`, `AtScore` (0 to 100, 0 for no point). `DT_Bills`: `Version`, `FixedAmountUSD`, `PricePerUnitUSD` (must be 0 until version 2), `IntervalDays`, `FirstDueDay`.
- From version 3, the regulars' memory also reads `DT_Customers`: `StartingTrust`, `ReferralChancePerWeek`, `AsksForCreditChance`, `ReferredBy`; `DT_TrustEvents`: `Version`, `TrustChange`, `WordOfMouth`, `HalfLifeDays`, `OrderLine`, `DoorLine`; and every column of `DT_TrustRules`.

The other columns are imported and wait for the version that uses them.

## The cheap buyer: what each column means

These are the numbers for [Val, who buys the extra](../docs/proposals/cheap-buyer-and-offers.md#part-2-val-who-buys-the-extra). The tested rules are in `Economy/BulkBuyers.h`. **No preset has her yet:** the switch is a `DT_GameRules` column that step 5 of that page adds.

**`DT_BulkBuyers`**, one row, `Val`:

- `Character`: her row of `DT_Characters`, which comes with her words (step 4b).
- `Weekday`: the day she texts and calls.
- `FirstDay`: the first day of a run she can come.
- `TextFirstHour`, `TextLastHour`: her text comes between these hours.
- `VisitFirstHour`, `VisitLastHour`: her knock is on a quarter hour between these, never within half an hour of a regular's.
- `MinSpareGrams`: she only texts with this much dry bud that no accepted order is waiting for.
- `MostGramsPerVisit`: what her tin takes.
- `RefuseBelowSafety`: bud with a Safety score under this stays in the jar.
- `CheapTalkGrams`, `CheapTalkDays`: once haggling is built, taking this much puts cheap bags around for this long.
- `TalkRisk`: from stage 2, how likely her own customers are to talk.

Her price per gram is `ContactBuysPerGramUSD` in `DT_GameRules`, scaled by the bud's grade or score and never above it.

## Haggling: what each column means

These are the numbers for [the price at the door](../docs/mechanics/16-the-price-at-the-door.md): a customer pushing for a discount, and bags that are thin or fat. The tested rules that read them are in the plugin's `Economy/Haggle.h`. The selling model asks them where a preset's `bDiscountTries` in `DT_GameRules` is True. **No preset switches it on yet.** A "push" is a customer asking for less than the price you agreed. A share or a chance runs from 0 to 1, so 0.25 is one time in four.

**`DT_HaggleReasons`**, one row for each reason a customer can give:

- `Where`: where it can be said: `Door`, `Text` or `Either`.
- `TrueWhen`: what makes it true. `PaydayNear` (payday is close, or they've already bought since the last one), `VisitsAtLeast` (they've come often enough), `BagLooksThin` (only ever a bluff as a push), `LastBagThin` (they remember a thin bag), `WorseBud` (this bud is worse than the last) or `OverRoundTen` (the price is a few dollars over a round ten).
- `Amount`: how much of that it takes: days before payday, visits, points of harvest score, or dollars. 0 where the reason needs none.
- `bCanBluff`: whether somebody may say it when it isn't true.
- `Offer`: `Share` takes `OfferOff` off the price. `RoundTen` offers the round ten under it.
- `OfferOff`: the share of the price they want off.
- `WalkPush`: their `WalkAwayChanceAtLimit` is multiplied by this to get the chance they leave if you hold your price.
- `Weight`: how often this reason is picked against the others that fit.

**`DT_HaggleRules`**, one row, `Demo`:

- `TextShare`: the share of pushes that come by text, right after the yes.
- `AfterThinBag`: added to the chance of a push while they remember a thin bag.
- `BluffWalkShare`: how much of the walk-out chance is left when the reason was a bluff. At 0 a bluffer always pays.
- `CaughtWalkPush`: the `WalkPush` when the bag shows it's thin and you hold your price.
- `MostWalkChance`: the walk-out chance never goes above this.
- `FairBagGrams`: a bag this close to the ordered weight, on the scale's reading, is a fair bag.
- `EyeNoticeShare`: a bag short by this share of the order shows at the door.
- `MostExtraShare`: with more extra than this share of the order, nobody pays for it.
- `FullGiftShare`: this much extra, as a share of their usual order and given away, earns the whole `FatBagUrge`.
- `ThinBagUrge`: added to how much they want to buy when they find out about a thin bag. 1 is one order, and it is 0 or less.
- `FatBagUrge`: the same, after a gift.
- `KindUrge`: the same, after you give them their price for a reason that was true.

**Five columns of `DT_Customers`**, which belong to `FCustomerRow` with the rest of the customer:

- `DiscountTryChance`: the chance a visit that they push although the price suits them.
- `BluffShare`: the share of those pushes that are a bluff.
- `TakesExtraChance`: the chance they pay for the extra in a fat bag.
- `NoticesAtHomeChance`: the chance they find out at home about a thin bag that didn't show at the door.
- `bNeverHaggles`: True for a buyer who never pushes and never checks a bag. Their `DiscountTryChance` has to be 0, and an undercover buyer has to be True.

## Crafting rows: in the FeloniousSim plugin

The row types of the crafting tables (recipes, their hands-on steps, the things they use and make, the crafting rules, the room things take up in a hiding spot, cash bricks and pre-rolls) live in the simulation plugin, next to the tested rules that read them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Crafting/CraftingRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Crafting/CraftingRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The design is in the [crafting system design](https://claude.ai/artifact/9wghPWbD3Lj5Phyxz3LZoy). Stations and tools are rows of `DT_Equipment`, and hazards are rows of `DT_HeatEvents`, so crafting has no tables of its own for them. Version one imports these tables from build week 10.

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

## The gear catalogue has no struct

`DT_GearCatalog` is grow gear the game doesn't sell yet ([the list](../docs/proposals/gear-catalog.md)). No row struct reads it, nothing imports it and no preset plays it. An item is put in play by moving its row into `DT_Equipment`.

## Equipment rows: in the FeloniousSim plugin

`FEquipmentRow` (DT_Equipment: every piece of gear, from the starter kit to room items and upgrades) lives in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Growing/EquipmentRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Growing/EquipmentRow.h). Don't create it under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The plant model reads the lamp columns. Version one imports the table in build week 1.

## Grow spot rows: in the FeloniousSim plugin

`FGrowSpotRow` (DT_GrowSpots: where a pot can stand and where a lamp hangs, in the closet and the tent) lives in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Growing/GrowSpotRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Growing/GrowSpotRow.h). Don't create it under `Source/FeloniousActivity/` as well. Nothing in the game reads it yet, so version one doesn't need it imported.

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

Skills that improve by doing, contacts, unlock routes, the ladder, pacing, getting caught, backgrounds, perks, flaws, titles, tracked stats and achievements. The design is [docs/design/progression.md](../docs/design/progression.md), and [docs/design/achievements.md](../docs/design/achievements.md) for the last two. The skill model (`Public/Progression/` in the Felonious Sim plugin) reads `DT_Skills`, `DT_SkillRules`, `DT_SkillXp`, `DT_SkillMilestones` and `DT_CaughtCarryover`; the crafting model reads the curve in the first four columns of `DT_SkillRules`, and `Tools/pacing.py` reads the ladder. No code reads the other tables yet. These structs move into the plugin when skills come to Unreal (demo version 4, stage 3).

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

`FHallPersonRow` (DT_HallPeople), `FHallRoutineRow` (DT_HallRoutines), `FHallVisitRow` (DT_HallVisits) and `FHallReactionRow` (DT_HallReactions) live in the simulation plugin, next to the planner that reads them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Hallway/HallwayDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Hallway/HallwayDataRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. Version one imports only `DT_HallPeople`, in build weeks 15 and 16. [The people outside the door](../docs/demo/people-at-the-door.md) says what the columns do in the game.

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

What happens after an arrest: booking, the one phone call, bail, the week out, court, sentences and time inside. The design is [docs/design/after-the-arrest.md](../docs/design/after-the-arrest.md). The custody code (`Custody/CustodyModel.h` in the Felonious Sim plugin) plays by them, and the automated tests read the same files; `Tools/caught.py` plays the numbers. They arrive with stage 2, so version one and the one-room demo don't import them. The rows stay on this page until Unreal needs them, like the crew's and the road's.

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

## Settings and caption rows: in the FeloniousSim plugin

`FSettingRow` (DT_Settings), `FSettingOptionRow` (DT_SettingOptions) and `FSoundCaptionRow` (DT_SoundCaptions), with the `EVolumeSlider` enum the soundscape uses too, live in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/UI/SettingsRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/UI/SettingsRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. What each setting does, where it is saved and how the screen is built from these tables is in [settings and accessibility](../docs/demo/settings-and-accessibility.md). Version one imports `DT_SoundCaptions` with the sounds (build week 22) and the settings tables a week later.

## Screen text rows: in the FeloniousSim plugin

`FScreenTextRow` (DT_ScreenText) lives in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/UI/ScreenTextRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/UI/ScreenTextRow.h). Don't create it under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. Where each of the small words shows and how long it may be is in [the small words](../docs/ui/screen-text.md). Version one imports the table in build week 11.

## Story rows: in the FeloniousSim plugin

`FStoryCharacterRow` (DT_Characters), `FBarkRow` (DT_Barks) and `FStorySceneRow` (DT_StoryScenes), with the `EStoryChannel` enum, live in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Story/StoryRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Story/StoryRows.h). Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. Cells that can be empty (`Next`, the three `ChoiceNext` columns, `Event`, `StartsOn`, `OnlyIf`, `Day` and `Age`) are text there, because an empty cell only imports cleanly into text; `StoryRowName` in the same file turns one into a name. [The story README](Story/README.md) explains every column. Version one imports `DT_Characters` and `DT_Barks` in build week 13 and `DT_StoryScenes` in build week 18.

## Refused name rows: in the FeloniousSim plugin

`FRefusedNameRow` (DT_RefusedNames) lives in the simulation plugin, next to the name check that reads it: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Naming/NamingRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Naming/NamingRows.h). Don't create it under `Source/FeloniousActivity/` as well. `Match` and `Kind` are the enums `ERefusedNameMatch` and `ERefusedNameKind`. Version one imports the table in build week 13.

## Onboarding rows: in the FeloniousSim plugin

`FOnboardingRow` (DT_Onboarding), with the `EOnboardingClock` and `EOnboardingPlays` enums, lives in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/OnboardingRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Core/OnboardingRow.h). Don't create it under `Source/FeloniousActivity/` as well. [The first ten minutes](../docs/demo/first-ten-minutes.md#nudges-for-a-player-who-stalls) says what the nudges are. Version one imports the table in build week 22.

## Soundscape rows: in the FeloniousSim plugin

`FSoundscapeRow` (DT_Soundscape) and `FSoundRulesRow` (DT_SoundRules) live in the simulation plugin: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Audio/SoundscapeRow.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Audio/SoundscapeRow.h). Don't create it under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The `SoundGroup` column uses `EVolumeSlider`, the five volume sliders, from `UI/SettingsRows.h` in the same plugin. The rules behind the columns are in [the audio direction](../docs/audio/README.md).

## Case rows: in the FeloniousSim plugin

`FCaseRulesRow` (DT_CaseRules), `FCaseEvidenceRow` (DT_CaseEvidence), `FCaseFeedRow` (DT_CaseFeeds), `FCaseWarrantRow` (DT_CaseWarrants) and `FCaseChargeRow` (DT_CaseCharges) live in the simulation plugin, next to the case file that reads them: [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseDataRows.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseDataRows.h), with a one-line comment on every column. Don't create them under `Source/FeloniousActivity/` as well: two structs with the same name stop the project from building. The columns are the same as in the CSVs, and `bash Tools/test-sim.sh` fails if the two drift apart. The case file arrives with stage 2, so version one and the one-room demo don't import these tables. The one column they do see is `CaseRules` in `DT_GameRules` (`None` in both demo presets), which is in `FGameRulesRow`.

## World rows: not yet

`DT_Districts`, `DT_Blocks`, `DT_Places`, `DT_Properties`, `DT_PropertyRules`, `DT_TravelModes`, `DT_Brands` and `DT_Signs` start with stage 2, so they have no Unreal row structs yet and version one doesn't import them. Until then every column is explained in [`World/README.md`](World/README.md), and `Tools/check-data.py` holds their types and limits. The structs get written when stage 2's first block is built. The one column version one does see is `PropertyRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Result card row: not yet

`DT_RunCard` has no Unreal row struct yet: the rule for when a run ends and what its card says (`Public/Progression/RunEnd.h` in the Felonious Sim plugin) is plain C++, and the card isn't in the game yet. It has one row, `Default`. `GoodBudScore` (0 to 100) is the report-card score that bud you grew yourself needs, once it is ready to sell, for the bud star. `EarnedUSD` is the money earned by the end of the last day that gets the money star. The struct gets written with the card.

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

## Away rows: not yet

`DT_AwayRules` belongs to Update 4's community servers, so it has no Unreal row struct yet and nothing before then imports it. Until then the column reference is the model that reads it: `FRules` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Away/AwayModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Away/AwayModel.h), with a comment on the fields whose names don't say it all, the column list in `Public/Away/AwayModelColumns.h` next to it, and `Tools/check-data.py`. [While you're away](../docs/mechanics/13-while-youre-away.md) says what each number does.

## Crew rows: not yet

`DT_CrewRules`, `DT_CrewRoles`, `DT_CrewHires`, `DT_CrewLoyalty` and `DT_CrewMistakes` belong to Update 2, so they have no Unreal row structs yet and nothing before then imports them. Until then the column reference is the model that reads them: `FRules`, `FRoleRow`, `FHireRow`, `FLoyaltyRow` and `FMistakeRow` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/CrewModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/CrewModel.h), with a comment on the fields whose names don't say it all, and the column lists in `Tools/check-data.py`. The one column version one does see is `CrewRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Road rows: not yet

`DT_RoadRules`, `DT_Vehicles`, `DT_CarryPlaces`, `DT_StopReasons` and `DT_StopAnswers` belong to stage 3, so they have no Unreal row structs yet and nothing before then imports them. Until then the column reference is the model that reads them: `FRules`, `FVehicleRow`, `FPlaceRow`, `FReasonRow` and `FAnswerRow` in [`Plugins/FeloniousSim/Source/FeloniousSim/Public/Road/RoadModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Road/RoadModel.h), and the column lists in `Tools/check-data.py`. The one column version one does see is `RoadRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Product rows: not yet

The tables in [`Products/`](Products/README.md) start in Update 1, so they have no Unreal row structs yet and version one doesn't import them. Until the product model is built, the column reference is [Products/README.md](Products/README.md) and the column lists in `Tools/check-data.py`.

## Rival rows: not yet

The tables in [`Rivals/`](Rivals/README.md) start in stage 3, so they have no Unreal row structs yet and version one doesn't import them. Until then the column reference is [Rivals/README.md](Rivals/README.md), the model that reads the stage 3 rows ([`Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h)) and the column lists in `Tools/check-data.py`. The one column version one does see is `RivalRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.

## Investigator rows: not yet

`Law/DT_InvestigatorRules` belongs to the stage 3 money case, so it has no Unreal row struct yet and nothing before then imports it. Until then the column reference is the model that reads it: `FRules` in [`Investigator/InvestigatorModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Investigator/InvestigatorModel.h), with the columns and limits in `Tools/check-data.py`.

## Deputy rows: not yet

The tables in [`Deputy/`](Deputy/README.md) belong to the one-hour test after stage 2, so they have no Unreal row structs yet and nothing before then imports them. Until then the column reference is [Deputy/README.md](Deputy/README.md), the model that reads them ([`Plugins/FeloniousSim/Source/FeloniousSim/Public/Deputy/DeputyModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Deputy/DeputyModel.h)) and the column lists in `Tools/check-data.py`. The one column version one does see is `DeputyRules` in `DT_GameRules` (`None` in every preset), which is already in `FGameRulesRow`.

## Rows for running a front: not yet

The tables in [`Fronts/`](Fronts/README.md) start in stage 3, so they have no Unreal row structs yet and version one doesn't import them. Until then the column reference is [Fronts/README.md](Fronts/README.md), the model that reads the stage 3 rows ([`Plugins/FeloniousSim/Source/FeloniousSim/Public/Fronts/FrontModel.h`](../Plugins/FeloniousSim/Source/FeloniousSim/Public/Fronts/FrontModel.h)) and the column lists in `Tools/check-data.py`. The one column version one does see is `FrontVisitRules` in `DT_GameRules` (`None` in both demo presets), which is already in `FGameRulesRow`.
