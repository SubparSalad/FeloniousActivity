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

/** Starter: in the room or the starter kit on day 1. Consumable: used up. Tool: bought once. Upgrade: replaces something you have. */
UENUM(BlueprintType)
enum class EEquipmentKind : uint8
{
	Starter,
	Consumable,
	Tool,
	Upgrade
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

	/** Starter, Consumable, Tool or Upgrade. */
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
