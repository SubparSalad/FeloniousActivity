// The row type of DT_GrowSpots: the places in the closet and the tent where a pot can
// stand or a lamp can hang. GrowLights.h works out the light each pot gets from them.
//
// The CSV source is Data/Growing/DT_GrowSpots.csv at the top of the repository. Import it
// in the Content Browser (Import, pick the CSV, choose Grow Spot Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV. Nothing in the
// game reads it yet, so version one doesn't need it.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GrowSpotRow.generated.h"

/** What a place is for. */
UENUM(BlueprintType)
enum class EGrowSpotKind : uint8
{
	Pot,
	Hook
};

/** One row of DT_GrowSpots. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGrowSpotRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this place. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** A slice this row belongs to, or None. A preset that lists the slice has this place in play whatever its Version (DT_GameRules' Slices). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slice;

	/** Where the place is: the row of DT_Equipment, with Category Space, for the closet or the tent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	FName Space;

	/** Pot: a pot stands here. Hook: a lamp hangs here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	EGrowSpotKind Kind = EGrowSpotKind::Pot;

	/** Centimeters along the row from the middle of the space. Left of the middle is below 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	float SideCm = 0.f;

	/** Hooks only: 1 for the hook a single lamp uses, 2 for each of the two hooks of a pair. 0 for a pot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Place")
	int32 LampsHung = 0;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
