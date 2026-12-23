// The row types of the crafting tables: DT_CraftItems, DT_Recipes, DT_RecipeSteps,
// DT_RecipeLearning, DT_CraftRules and DT_StashRules, with the tables for cash bricks and
// pre-rolls. The tested rules that read these rows are next to this file: CraftModel.h,
// and RecipeLearning.h for who knows what.
//
// The CSV sources are in Data/Crafting at the top of the repository. Import them in the
// Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV. Version one needs
// them from build week 10. Stations and tools are rows of DT_Equipment, and hazards are
// rows of DT_HeatEvents, so crafting has no tables of its own for them.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.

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
struct FELONIOUSSIM_API FCraftItemRow : public FTableRowBase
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
struct FELONIOUSSIM_API FRecipeRow : public FTableRowBase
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
struct FELONIOUSSIM_API FRecipeStepRow : public FTableRowBase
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
struct FELONIOUSSIM_API FRecipeLearningRow : public FTableRowBase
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
struct FELONIOUSSIM_API FCraftRulesRow : public FTableRowBase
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
struct FELONIOUSSIM_API FStashRulesRow : public FTableRowBase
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
struct FELONIOUSSIM_API FCashRulesRow : public FTableRowBase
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
struct FELONIOUSSIM_API FPreRollRulesRow : public FTableRowBase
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
