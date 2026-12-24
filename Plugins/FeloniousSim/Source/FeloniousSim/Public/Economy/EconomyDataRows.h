// The Unreal side of the economy data: the row types of DT_Customers,
// DT_PackageSizes, DT_GradePrices, DT_Seeds, DT_Bills, DT_TrustRules and
// DT_TrustEvents, and the types Blueprints see of the selling model (orders, the
// day's summary, events).
//
// The CSV sources are in Data/Economy at the top of the repository. Import them in
// the Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV. Each row
// property has the same name as a CSV column; Data/row-structs.md says what every
// column means, and Tools/test-sim.sh fails if a column the model reads is missing here.

#pragma once

#include "CoreMinimal.h"
#include "Core/GameRulesRow.h"
#include "Economy/EconomyModel.h"
#include "Engine/DataTable.h"
#include "Growing/PlantDataRows.h"
#include "EconomyDataRows.generated.h"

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
struct FELONIOUSSIM_API FCustomerRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this customer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Name shown in texts and the notebook. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Who")
	FText DisplayName;

	/** Age in years. Always 18 or over (content rule 5); the data check refuses anything lower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Who", meta = (ClampMin = "18"))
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

	/** Chance (0 to 1) they walk away if you hold your price at their haggle limit. Just above their usual price the risk is close to 0, rising in a straight line to this. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money", meta = (ClampMin = "0", ClampMax = "1"))
	float WalkAwayChanceAtLimit = 0.f;

	/** Grams a bag can be short (or over) before they remark on it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float LightBagToleranceGrams = 0.f;

	/** Dollars they can spend in a week. When it can't cover their usual bag they stop ordering, or ask for credit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float WeeklyBudgetUSD = 0.f;

	/** Day their budget refills. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	EGameWeekday PayDay = EGameWeekday::Friday;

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

	/** Trust in you on the first visit, 0 to 100 (version 3). At this trust they behave exactly as this row says. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = "0", ClampMax = "100"))
	float StartingTrust = 50.f;

	/** Chance each week they send a friend, before trust changes it (#21, version 3). The friend's row names them in ReferredBy. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = "0", ClampMax = "1"))
	float ReferralChancePerWeek = 0.f;

	/** Chance per order, when they're short of money, that they ask to pay later (#24, version 3). At most once a week. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = "0", ClampMax = "1"))
	float AsksForCreditChance = 0.f;

	/** Chance they give your name away if they get into trouble. 1 for an undercover buyer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float TalkRisk = 0.f;

	/** Chance per sale that they pay with a fake bill (#179). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float FakeBillChance = 0.f;

	/** Row name in DT_Customers of whoever brings them, or None. From version 3 they only text once that regular has sent them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	FName ReferredBy;

	/** An undercover buyer (#34). Every sale to them adds UndercoverSale heat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	bool bIsUndercover = false;

	/** Chance a visit that they push for a discount although the price suits them, 0 to 1. The rules are in Economy/Haggle.h. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haggling")
	float DiscountTryChance = 0.f;

	/** Share of those pushes that are a bluff, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haggling")
	float BluffShare = 0.f;

	/** Chance that they pay for the extra in a fat bag, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haggling")
	float TakesExtraChance = 0.f;

	/** Chance that they find out at home about a thin bag that didn't show at the door, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haggling")
	float NoticesAtHomeChance = 0.f;

	/** Never pushes and never checks a bag. Something to notice about a buyer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Haggling")
	bool bNeverHaggles = false;

	/** Chance that they accept half of what they asked for when you offer less, 0 to 1. Other sizes follow in a straight line (Economy/OfferLess.h). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offering less")
	float TakesHalfChance = 0.f;

	/** The biggest bag they ever ask for, a row name in DT_PackageSizes. None: they stay on their usual (Economy/BiggerBags.h). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bigger bags")
	FName TopOrder;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_PackageSizes: a bag size customers can order. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPackageSizeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice plays the row whatever its Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** How it reads in an order text, such as "an eighth". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag")
	FText DisplayName;

	/** Grams in the bag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag")
	float Grams = 1.f;

	/** The going rate in Corvale for this bag of Good product, in dollars. The phone shows it as a hint when you set your price. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag")
	float StreetPriceUSD = 0.f;

	/** The share of the price a gram this size goes at for a regular whose usual bag is smaller, once regulars order bigger bags. 1 for the small sizes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bag", meta = (ClampMin = "0", ClampMax = "1"))
	float PriceShare = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_GradePrices. Row names are the plant sim's grades: Exotic, Loud, Good, Mids, Shake. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGradePriceRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this grade. Version one has Good only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice plays the row whatever its Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** Where the price follows the score (DT_GameRules' bPriceFollowsScore), the score at which PriceMultiplier is paid exactly; between two grades it moves in a straight line. 0: no point. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price")
	float AtScore = 0.f;

	/** Every customer price is multiplied by this for product of this grade. Good is 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price")
	float PriceMultiplier = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Seeds: a strain as the shop sells it. Strain says which row of DT_PlantStrains it grows. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FSeedRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this strain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice plays the row whatever its Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** Strain name shown in the shop and on labels: a real strain, which the row name (kept for saves) doesn't follow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText DisplayName;

	/** The row in DT_PlantStrains that grows from it. Two rows can share one: a feminized packet and a regular one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	FName Strain;

	/** Price of one seed, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	float PriceUSD = 0.f;

	/** Who sells it: Plumber (the contact's row in DT_Characters), Online (the phone shop) or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FName SoldBy;

	/** Chance in percent that a seed grows a female plant. Males make no product (#292). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	float FemaleChancePercent = 99.f;

	/** Loose or regular seed: every seed takes its chances, even where packets come true to type (DT_GeneticsRules' bTrueToType). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	bool bMixed = false;

	/** Its smell family, which customers' PreferredScent compares against. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	EScentFamily ScentFamily = EScentFamily::EarthyPine;

	/**
	 * The smell family on the strain's other side, which some of its seeds carry. Put its own
	 * family when it breeds true, and Any when nobody knows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Plant")
	EScentFamily HiddenScent = EScentFamily::EarthyPine;

	/** The real strain's parents, as breeders and seed shops record them, such as "Skunk #1 x Citral". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText Lineage;

	/** What people say the real strain feels like. Show it after "People report:". It never changes anything in the game. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText PeopleReport;

	/** One line of shop text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText ShopBlurb;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_Bills: a bill that comes due on a schedule. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FBillRow : public FTableRowBase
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

	/** Game day of the first bill. Paid from the jar when that day ends. */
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

/**
 * One row of DT_TrustEvents: one thing you do that a regular remembers, and how it
 * changes their trust. The row name is the memory's name in the model (RegularsModel.h),
 * such as LightBag or MissedMeeting; Tools/check-data.py refuses any other.
 */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FTrustEventRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 3;

	/** Points added to the customer's trust (0 to 100). Negative takes trust away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trust")
	float TrustChange = 0.f;

	/**
	 * Word of mouth, from -1 to 1 (#21). Added to their weekly chance of sending a friend
	 * while they remember it, fading with the memory. Negative makes it less likely.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trust", meta = (ClampMin = "-1", ClampMax = "1"))
	float WordOfMouth = 0.f;

	/** In-game days for the memory to fade to half as vivid. Bad news usually lasts longer than good. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = "0.01"))
	float HalfLifeDays = 3.f;

	/** Situation in DT_Barks for their order texts while the memory is vivid, or None for their usual lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	FName OrderLine;

	/** Situation in DT_Barks for their hello at the door while the memory is vivid, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	FName DoorLine;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/**
 * The row of DT_TrustRules: how regulars remember (version 3), and how trust changes
 * what they do. Memory is off unless the Economy component's Trust Rules row has a
 * Version at or below the preset's DemoVersion, so versions 1 and 2 play as before.
 * Every "At Zero Trust" and "At Full Trust" number multiplies a column of the regular's
 * DT_Customers row: 1 at their StartingTrust, this at trust 0 or 100, in a straight line between.
 */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FTrustRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that switches memory on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 3;

	/** Memories each regular keeps. When full, the faintest is forgotten to make room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = "1"))
	int32 MaxMemories = 12;

	/** A memory fainter than this (in trust points) is forgotten. Trust it changed stays changed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float ForgetBelow = 0.5f;

	/** A memory at least this vivid (in trust points) colors their texts and hellos. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory")
	float LineMinStrength = 1.5f;

	/** The same memory comes up on the phone, or at the door, at most once in this many days. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Memory", meta = (ClampMin = "1"))
	int32 LineCooldownDays = 7;

	/** Open the door within this many minutes of the knock and you're on time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	int32 OnTimeMinutes = 10;

	/** Left knocking this long, they text that they're outside. Must be shorter than DT_GameRules DoorWaitMinutes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	int32 WaitingTextMinutes = 20;

	/** Answer an order text later than this many minutes and it's a slow reply. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Timing")
	int32 ReplyWithinMinutes = 120;

	/** Multiplies OrdersPerWeek at trust 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	float OrdersAtZeroTrust = 0.25f;

	/** Multiplies OrdersPerWeek at trust 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	float OrdersAtFullTrust = 1.5f;

	/** Below this trust they stop texting you. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Orders")
	float StopsOrderingBelowTrust = 10.f;

	/** Multiplies PaysPerGramUSD and HaggleLimitPerGramUSD at trust 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float PayAtZeroTrust = 0.85f;

	/** Multiplies PaysPerGramUSD and HaggleLimitPerGramUSD at trust 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float PayAtFullTrust = 1.1f;

	/** Multiplies WalkAwayChanceAtLimit at trust 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float WalkAwayAtZeroTrust = 2.f;

	/** Multiplies WalkAwayChanceAtLimit at trust 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	float WalkAwayAtFullTrust = 0.5f;

	/** They start tipping at this trust... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tips")
	float TipFromTrust = 65.f;

	/** ...with a chance per sale rising in a straight line to this at trust 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tips", meta = (ClampMin = "0", ClampMax = "1"))
	float TipChanceAtFullTrust = 0.5f;

	/** A tip is this percent of the bag's price, in whole dollars, at least $1, and never more than they have left. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tips", meta = (ClampMin = "0", ClampMax = "100"))
	float TipPercent = 10.f;

	/** They only send a friend at this trust or above. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Referrals")
	float ReferralFromTrust = 50.f;

	/** Multiplies ReferralChancePerWeek at trust 100 (and it is 0 at trust 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Referrals")
	float ReferralAtFullTrust = 2.f;

	/** 0 to 1: the share of the trust the referrer gained or lost with you that the friend starts with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Referrals", meta = (ClampMin = "0", ClampMax = "1"))
	float ReferralTrustShare = 0.5f;

	/** They only ask to pay later at this trust or above. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Credit")
	float CreditFromTrust = 40.f;

	/** More than this many trust points below a regular's StartingTrust, their lines turn wary (DT_Barks "<Situation>_Wary"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lines", meta = (ClampMin = "0", ClampMax = "100"))
	float WaryBelowStart = 8.f;

	/** More than this many trust points above a regular's StartingTrust, their lines turn loyal (DT_Barks "<Situation>_Loyal"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lines", meta = (ClampMin = "0", ClampMax = "100"))
	float LoyalAboveStart = 8.f;

	/** A bag with a Safety score below this makes whoever buys it sick. 0: nobody ever gets sick. Keep it at or below BadBatchSafety in DT_GrowRoomRules, so the player is always warned first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bad batches", meta = (ClampMin = "0", ClampMax = "100"))
	float SickBelowSafety = 50.f;

	/** Game hours after buying such a bag that they text that they're sick. At least 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bad batches", meta = (ClampMin = "0"))
	int32 SickAfterHours = 14;

	/** Days they stay in bed and order nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bad batches", meta = (ClampMin = "0"))
	int32 SickDays = 2;

	/** A free sample lighter than this isn't enough to try: they won't take it. Keep it at or below the weight Bag_Sample aims for in DT_RecipeSteps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Samples", meta = (ClampMin = "0"))
	float SampleMinGrams = 0.4f;

	/** Game hours after you hand over a sample that they make up their mind about it, at home. At least 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Samples", meta = (ClampMin = "0"))
	int32 SampleAfterHours = 14;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

// ---------------------------------------------------------------------------
// What Blueprints see of the selling model

UENUM(BlueprintType)
enum class EEconomyOrderStatus : uint8
{
	/** The customer will text later. Never sent to players. */
	Planned,
	/** The phone buzzed: accept or decline. */
	Texted,
	/** Accepted: they'll knock at the visit time. */
	Accepted,
	/** Knocking. Hand over a bag, or send them away. */
	AtDoor,
	/** They made a counter-offer: hold your price or meet in the middle. */
	Haggling,
	/** They want a discount by text, right after your yes: answer with Answer Push. Saying nothing until they'd come is holding your price. */
	PushedByText,
	/** You offered them a smaller bag by text, and they're thinking about it. */
	Offered
};

UENUM(BlueprintType)
enum class EEconomyEventType : uint8
{
	/** The phone buzzes with an order. Line is FirstOrder or Order. */
	OrderTexted,
	/** You said no. Line is Declined. */
	OrderDeclined,
	/** Nobody answered the order by its visit time. */
	OrderExpired,
	/** A knock at the door. Line is DoorHello; First Visit is set on their first ever visit. */
	VisitorArrived,
	/** They gave up knocking, or you sent them away. If nobody opened the door, Line is NoAnswer (GaveUp in version 3): send it as a text. */
	VisitorLeft,
	/** A counter-offer. Amount is the offer. Line is Haggle. */
	HaggleStarted,
	/** Cash for a bag. Line is Thanks, MetInMiddle or HeldPays; Bag Line is LightBag, HeavyBag or None. */
	SaleCompleted,
	/** No sale. Line is TooExpensive or HeldLeaves. */
	WalkedAway,
	/** The day before a bill is due. Line is RentReminder. */
	RentReminder,
	/** A bill came out of the jar. Line is RentTaken. */
	BillPaid,
	/** The jar was short the night a bill was due. */
	BillMissed,
	/** The run is over. Line is EvictedPlain. */
	Evicted,
	/** Midnight: the day's summary is ready. */
	DayEnded,
	// Version 3: regulars who remember.
	/** Left knocking a while, they text that they're outside. Line is Waiting. */
	WaitingAtDoor,
	/** A tip on top of the price. Amount is the tip. Line is Tip. */
	Tipped,
	/** They paid back what they owed. Amount is what they paid. */
	CreditRepaid,
	/** They're sending a friend, who can text from tomorrow. Friend is who. Line is Referral. */
	Referred,
	/** A regular will remember this: Trust Event and Trust Change say what and how much. For a "they'll remember that" hint, the notebook and debugging. */
	Remembered,
	/** Their trust just fell too low: a last text before they stop texting you. Line is StopsTexting. */
	StoppedTexting,
	/** A bad bag made them sick, and they text about it. Line is BadBatch. Order Id is tonight's order, now off, or 0. */
	GotSick,
	/** Version 4: pre-rolls sold at the door, on top of the order, which is still open. Count says how many, Amount what they paid for all of them. */
	PreRollsSold,
	/** You texted them a smaller bag than they asked for. Package is that one, Asked Package the one they asked for, Amount its price. */
	OfferedLess,
	/** Their answer to it, with the same numbers. Line is OfferTakes (the order is now the smaller bag) or OfferWaits (the order is off). */
	OfferAnswered,
	/** They won't pay for the extra in a fat bag. Line is NoExtra; the bag is still yours. */
	ExtraTurnedDown,
	/** You answered a push by text and they're still coming. Amount is the price now. */
	PushSettled
};

/** Version 3: how a regular feels about you as they say a line. */
UENUM(BlueprintType)
enum class EEconomyTrustLevel : uint8
{
	/** Their usual lines. */
	None,
	/** Well below the trust they started with: look for DT_Barks "<Situation>_Wary" first. */
	Wary,
	/** Well above it: look for DT_Barks "<Situation>_Loyal" first. */
	Loyal
};

/** Your answer to a push for a discount, at the door or by text. */
UENUM(BlueprintType)
enum class EEconomyHaggleAnswer : uint8
{
	/** Keep your price. They may leave, or call a text order off. */
	Hold,
	/** Half way between. */
	MeetInMiddle,
	/** Their price. */
	LetThemHaveIt
};

UENUM(BlueprintType)
enum class EEconomyOfferResult : uint8
{
	/** No such order at the door right now. Nothing changed. */
	NotAtDoor,
	/** The bag looks like a smaller size than the one ordered. Refused; nothing changed. */
	BagTooLight,
	Sold,
	/** They countered: answer with Answer Haggle. */
	Haggling,
	WalkedAway,
	/** Another customer is waiting on an answer to their offer: answer that first. Nothing changed. */
	AnswerFirst,

	/** The bag is moldy or tainted: its Safety is below the preset's Refuse Below Safety. Refused; nothing changed. */
	BagMoldy,
	/** You asked money for the extra and they said no: the bag stays yours and they're still at the door. */
	TurnedDownExtra,
	/** A push by text is answered and they're still coming. */
	Agreed
};

/** An order as players see it on the phone and at the door. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FEconomyOrderView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	int32 OrderId = 0;

	/** Row name in DT_Customers. */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	FName Customer;

	/** Row name in DT_PackageSizes: the bag they want. */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	FName Package;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	EEconomyOrderStatus Status = EEconomyOrderStatus::Texted;

	/** Their first text ever: use the FirstOrder lines. */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	bool bFirstOrder = false;

	/** In-game minute the text arrived (minute 0 is midnight starting day 1). */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	int64 TextMinute = 0;

	/** In-game minute they knock: "around {Time}". */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	int64 VisitMinute = 0;

	/** From your yes on: the agreed price for the bag, in dollars. 0 before that. */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	float AskUSD = 0.f;

	/** While haggling: their counter-offer, in dollars ({OfferPrice}). */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	float OfferUSD = 0.f;

	/** While haggling: half way between, in dollars ({MiddlePrice}). */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	float MiddleUSD = 0.f;

	/** They asked to pay later (version 3). Accepting puts the bag on the book. */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	bool bOnCredit = false;

	/** At the door: they've seen you open it, so they have said their hello, before a save was loaded too. */
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	bool bDoorAnswered = false;
};

/** One day's money, for the end-of-day summary. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FEconomyDaySummary
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	int32 Day = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float MoneyInUSD = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float MoneyOutUSD = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	int32 BagsSold = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float GramsSold = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	int32 OrdersTexted = 0;

	/** Walked out at the door, or gave up knocking. */
	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	int32 CustomersLost = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float CashAtEndUSD = 0.f;

	/** Tips, in dollars (version 3). Already counted in Money In. */
	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float TipsUSD = 0.f;

	/** Bags handed over on credit, at their price, in dollars (version 3). Not in Money In: no cash came. */
	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float CreditGivenUSD = 0.f;

	/** Old debts paid back, in dollars (version 3). Already counted in Money In. */
	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	float CreditRepaidUSD = 0.f;

	/** Customers a bad bag made sick (version 3). */
	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	int32 CustomersSick = 0;

	/** Pre-rolls sold (version 4). What they sold for is already counted in Money In. */
	UPROPERTY(BlueprintReadOnly, Category = "Summary")
	int32 PreRollsSold = 0;
};

/** What every player sees of one regular (version 3): for the notebook. Trust itself stays on the server. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FEconomyRegularView
{
	GENERATED_BODY()

	/** Row name in DT_Customers. */
	UPROPERTY(BlueprintReadOnly, Category = "Regular")
	FName Customer;

	/** What they owe you, in dollars ({Amount} in the notebook, #228). */
	UPROPERTY(BlueprintReadOnly, Category = "Regular")
	float OwedUSD = 0.f;
};

/** What every player sees of the money side. Sent from the server. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FEconomyView
{
	GENERATED_BODY()

	/** False until the data tables load without problems. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	bool bReady = false;

	/** The in-game minute this view is from (minute 0 is midnight starting day 1). */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	int64 Minute = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	int32 Day = 1;

	/** Cash in the jar, in whole cents. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	int64 CashCents = 0;

	/** Cash in the jar, in dollars: for the jar's fill level and the summary. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	float CashUSD = 0.f;

	/** Your price per gram on the phone, in dollars. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	float PricePerGramUSD = 0.f;

	/** Days until the first bill (rent) is due: 0 on the day itself. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	int32 DaysUntilRent = 0;

	/** The rent, in dollars ({Rent}). */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	float RentUSD = 0.f;

	/** The run is over. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	bool bEvicted = false;

	/** Orders on the phone and at the door. Orders not texted yet are never sent. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	TArray<FEconomyOrderView> Orders;

	/** The last finished day, for the end-of-day summary. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	FEconomyDaySummary LastDay;

	/** Regulars who owe you money (version 3). Empty while memory is off. */
	UPROPERTY(BlueprintReadOnly, Category = "Economy")
	TArray<FEconomyRegularView> Regulars;
};

/** Something that happened in the money side: a buzz, a knock, a sale, rent. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FEconomyEvent
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	EEconomyEventType Type = EEconomyEventType::DayEnded;

	/** In-game minute it happened. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	int64 Minute = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Event")
	int32 OrderId = 0;

	/** Row name in DT_Customers, or None. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName Customer;

	/** Row name in DT_PackageSizes, or None ({Amount}). */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName Package;

	/** Row name in DT_Bills, or None. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName Bill;

	/** Cash paid, the counter-offer, the refused price or the bill, in dollars. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	float AmountUSD = 0.f;

	/** The bag's true weight ({Weight}). */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	float Grams = 0.f;

	/** When they knock ({Time}). */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	int64 VisitMinute = 0;

	/** Their first ever knock at your door. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bFirstVisit = false;

	/** The Situation in Data/Story/DT_Barks.csv to pick a line from, such as Haggle or Thanks. None for no line. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName Line;

	/** A second line about the bag: LightBag, HeavyBag or None. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName BagLine;

	/**
	 * Version 3: a Situation in DT_Barks to use instead of Line, because they remember
	 * something (such as OrderAfterLightBag on a text, or DoorAfterLate at the door). None
	 * for their usual line. If no line of theirs has this Situation, use Line.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName MemoryLine;

	/** Version 3: the memory behind Memory Line, or what a Remembered event remembers, as its DT_TrustEvents row name. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName TrustEvent;

	/** Remembered events: how much their trust in you changed. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	float TrustChange = 0.f;

	/** Referred events: row name in DT_Customers of the friend they're sending. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName Friend;

	/** The order or sale is on credit: they asked to pay later, or the bag went on the book. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bOnCredit = false;

	/**
	 * Version 3, on a line (Line or Memory Line): how they feel about you as they say it. For
	 * Wary or Loyal, look for the DT_Barks Situation with "_Wary" or "_Loyal" added (such as
	 * Order_Wary), and fall back to the plain Situation if they have none.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	EEconomyTrustLevel TrustLevel = EEconomyTrustLevel::None;

	/**
	 * Version 3, beside Memory Line: the memory's number, for a line that says it. Grams of the
	 * bag (FairWeight, LightBag, HeavyBag), minutes waited (OnTime, Late, MissedMeeting) or to
	 * reply (SlowReply), dollars per gram (PriceBelowUsual, PriceAboveUsual), dollars owed
	 * (GaveCredit), or the grade's number (BetterThanUsual, WorseThanUsual). 0 otherwise.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	float MemoryDetail = 0.f;

	/** How many pre-rolls were sold (version 4). 0 on every other event. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	int32 Count = 0;

	/** Offered Less and Offer Answered: the size they first asked for, a row name in DT_PackageSizes. None on every other event. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName AskedPackage;

	/** Haggling: this push, or your answer to it, was on the phone, not at the door. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bByText = false;

	/** Sale Completed: the bag didn't show it was thin, and they weighed it at home. */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bFoundAtHome = false;
};

struct FHaggleRulesRow; // Economy/HaggleRows.h

namespace EconomyRows
{
	/**
	 * Builds the selling model's setup from the data tables for one DT_GameRules preset:
	 * only rows whose Version is at or below the preset's DemoVersion. Returns false, with
	 * a plain-words problem for each mistake, if selling can't run on this data.
	 * Regulars remember (version 3) only when TrustRules is given and its Version is at or
	 * below the preset's; TrustEvents is then needed too.
	 * PlayAsVersion, when above 0, loads the customers, bag sizes, grades and trust rows of
	 * that demo version instead, for trying a version before its preset exists. Bills stay at
	 * the preset's version. The automated tests load the CSV files the same way (Tests/EconomyData.h).
	 * Haggling is filled when HaggleRules and HaggleReasons (Economy/HaggleRows.h) are given. Without
	 * HaggleRules nobody pushes for a discount, whatever the preset's bDiscountTries says.
	 */
	FELONIOUSSIM_API bool BuildSetup(const FGameRulesRow& Rules, const UDataTable* Customers, const UDataTable* PackageSizes,
		const UDataTable* GradePrices, const UDataTable* Bills, EconomySim::FSetup& OutSetup, TArray<FString>& OutProblems,
		const FTrustRulesRow* TrustRules = nullptr, const UDataTable* TrustEvents = nullptr, int32 PlayAsVersion = 0,
		const FHaggleRulesRow* HaggleRules = nullptr, const UDataTable* HaggleReasons = nullptr);

	/** The Situation name in DT_Barks for a model line, or None. */
	FELONIOUSSIM_API FName LineName(EconomySim::ELine Line);

	/** Whole cents to dollars, for display. */
	FELONIOUSSIM_API float ToDollars(int64 Cents);

	/** Dollars from a data table or the phone to whole cents. 0 for a number that isn't real (see EconomySim::DollarsToCents). */
	FELONIOUSSIM_API int64 ToCents(double Dollars);
}
