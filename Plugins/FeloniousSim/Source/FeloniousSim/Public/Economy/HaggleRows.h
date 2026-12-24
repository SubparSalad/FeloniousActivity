// The row types of the two haggling tables: DT_HaggleReasons and DT_HaggleRules. The tested
// rules that read them are in Haggle.h, and the haggling columns of a customer are in
// FCustomerRow in EconomyDataRows.h. EconomyRows::BuildSetup copies them into the selling
// model, which only asks them where a preset's bDiscountTries is on. The browser game's presets do.
//
// The CSV sources are in Data/Economy at the top of the repository. Import them in the
// Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV. Each property has the
// same name as a CSV column; Tools/check-structs.py fails if they drift apart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "HaggleRows.generated.h"

/** Where a customer can give a reason for less. */
UENUM(BlueprintType)
enum class EHaggleWhere : uint8
{
	Door,
	Text,
	Either
};

/** What makes a reason true. The row's Amount says how much of it. */
UENUM(BlueprintType)
enum class EHaggleTrueWhen : uint8
{
	PaydayNear,
	VisitsAtLeast,
	BagLooksThin,
	LastBagThin,
	WorseBud,
	OverRoundTen
};

/** What they offer: a share off the price, or the round ten under it. */
UENUM(BlueprintType)
enum class EHaggleOffer : uint8
{
	Share,
	RoundTen
};

/** One row of DT_HaggleReasons: something a customer can say to pay less than you agreed. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHaggleReasonRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Where they can say it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	EHaggleWhere Where = EHaggleWhere::Either;

	/** What makes it true. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	EHaggleTrueWhen TrueWhen = EHaggleTrueWhen::PaydayNear;

	/** How much of that it takes: days before payday, visits, points of the harvest's score, or dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float Amount = 0.f;

	/** Whether somebody who bluffs can say it when it isn't true. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	bool bCanBluff = false;

	/** What they offer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer")
	EHaggleOffer Offer = EHaggleOffer::Share;

	/** How much of the price they want off, 0 to 1. Not used by RoundTen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer")
	float OfferOff = 0.f;

	/** Times the customer's WalkAwayChanceAtLimit: the chance they leave if you hold your price. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Offer")
	float WalkPush = 0.f;

	/** How often it's picked against the others that fit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float Weight = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_HaggleRules: the numbers of haggling that don't belong to a reason or a customer. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHaggleRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Share of pushes that come by text, right after you agree, 0 to 1. The rest come at the door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pushes")
	float TextShare = 0.f;

	/** Added to the chance of a push while they remember a thin bag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pushes")
	float AfterThinBag = 0.f;

	/** How much of the chance that they leave is left when the reason was a bluff, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pushes")
	float BluffWalkShare = 0.f;

	/** The WalkPush when a bag shows it's thin and you hold your price. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pushes")
	float CaughtWalkPush = 0.f;

	/** The chance that they leave never goes above this, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pushes")
	float MostWalkChance = 0.f;

	/** A bag this close to the size, on your scale's reading, is a fair bag. In grams. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bags")
	float FairBagGrams = 0.f;

	/** A bag short by this share of the order shows at the door, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bags")
	float EyeNoticeShare = 0.f;

	/** With more extra than this share of the order, nobody pays for it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bags")
	float MostExtraShare = 0.f;

	/** This much extra, as a share of their usual order, earns the whole FatBagUrge when you give it away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bags")
	float FullGiftShare = 0.f;

	/** Added to how much they want to buy when they find out about a thin bag. 1 is one order. Never above 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Afterwards")
	float ThinBagUrge = 0.f;

	/** The same, after a gift. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Afterwards")
	float FatBagUrge = 0.f;

	/** The same, after you let them have their price for a reason that was true. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Afterwards")
	float KindUrge = 0.f;

	/** Asked more than their most, they name their usual price instead of leaving, as long as you're no more
	 *  than this share over it: 1 is up to double. 0 and they leave. Only where the price follows the bud. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price")
	float NamesPriceUpToShare = 0.f;

	/** What they name then, as a share of their usual price: under 1, so asking high costs you something. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Price")
	float NamedPriceShare = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
