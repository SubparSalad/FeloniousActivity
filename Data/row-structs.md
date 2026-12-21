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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body", meta = (ClampMin = 150))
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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float Height = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
	float Frame = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shape", meta = (ClampMin = 0, ClampMax = 1))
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
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slider", meta = (ClampMin = 0, ClampMax = 1))
	float DefaultValue = 0.5f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
```
