// The Unreal side of the heat data: the row types of the data tables
// DT_HeatEvents and DT_HeatLevels, and the step that copies them into the
// plain C++ heat model (HeatModel.h).
//
// The CSV sources are in Data/Heat at the top of the repository. Import them in
// the Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV.
//
// These rows live in the plugin, next to the model, so the heat component that
// arrives with demo version 2 can read them. Each property has the same name as
// a CSV column; Tools/test-sim.sh fails if they drift apart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Heat/HeatModel.h"
#include "HeatDataRows.generated.h"

/** One row of DT_HeatEvents: something that raises heat. The row name is the game event's name. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHeatEventRow : public FTableRowBase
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
struct FELONIOUSSIM_API FHeatLevelRow : public FTableRowBase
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

/**
 * Copies DT_HeatEvents and DT_HeatLevels into the heat model's data, leaving out rows from a
 * demo version later than DemoVersion (the game rules row's DemoVersion). Rules carries the
 * heat columns of the game rules row. Returns false, with a line per problem in OutProblems,
 * if a table is missing, has the wrong row type, or names an event, witness or response the
 * model doesn't know.
 */
FELONIOUSSIM_API bool BuildHeatData(const UDataTable* EventsTable, const UDataTable* LevelsTable, int32 DemoVersion,
	const HeatSim::FRules& Rules, HeatSim::FData& OutData, TArray<FString>& OutProblems);
