// The row type of DT_BulkBuyers: who buys the extra, and when. The tested rules that read it are
// in BulkBuyers.h. Nothing in the game reads it yet: step 9 of
// docs/proposals/cheap-buyer-and-offers.md puts her at the PC game's door.
//
// The CSV source is Data/Economy/DT_BulkBuyers.csv at the top of the repository. Import it in
// the Content Browser (Import, pick the CSV, choose Bulk Buyer Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV. Each property has the
// same name as a CSV column; Tools/check-structs.py fails if they drift apart.

#pragma once

#include "Core/GameRulesRow.h"

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BulkBuyerRows.generated.h"

/** One row of DT_BulkBuyers. Her price per gram is DT_GameRules' ContactBuysPerGramUSD. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FBulkBuyerRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds her. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice has her in play whatever her Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** Who she is: the row of DT_Characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Who")
	FName Character;

	/** The day of the week she texts and calls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	EGameWeekday Weekday = EGameWeekday::Saturday;

	/** The first day of a run she can come. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 FirstDay = 1;

	/** Her text comes between these two hours. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 TextFirstHour = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 TextLastHour = 12;

	/** Her knock is on a quarter hour between these two, never within half an hour of a regular's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 VisitFirstHour = 19;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 VisitLastHour = 21;

	/** She only texts when you have at least this much dry bud that no accepted order is waiting for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amount")
	float MinSpareGrams = 0.f;

	/** What her tin takes in one visit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amount")
	float MostGramsPerVisit = 0.f;

	/** Bud with a Safety score under this stays in the jar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Amount")
	float RefuseBelowSafety = 0.f;

	/** Once haggling is built: after she takes this many grams, cheap bags are around. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Later")
	float CheapTalkGrams = 0.f;

	/** And for this many days. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Later")
	int32 CheapTalkDays = 0;

	/** From stage 2: how likely her own customers are to talk. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Later")
	float TalkRisk = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
