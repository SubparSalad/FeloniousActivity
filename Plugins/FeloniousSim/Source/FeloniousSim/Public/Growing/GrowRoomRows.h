// The Unreal side of the closet's air and of what goes wrong with a grow: the row types
// of DT_GrowRoomRules, DT_GrowProblems and DT_GrowRemedies, and the signs the plant's
// Blueprint shows. Demo version 4; nothing uses them before that.
//
// The CSV sources are in Data/Growing. Import each in the Content Browser (Import, pick
// the CSV, choose the row type named below) into Content/FeloniousActivity/Data, and use
// Reimport after editing a CSV.
//
// Each row property here has the same name as a CSV column and as a field in GrowRoom.h
// or GrowProblems.h. Tools/test-sim.sh fails if they drift apart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Growing/GrowProblems.h"
#include "Growing/GrowRoom.h"
#include "GrowRoomRows.generated.h"

/** How a problem changes the plant's shape. Every problem has its own, so nobody has to tell two apart by color. */
UENUM(BlueprintType)
enum class EPlantSign : uint8
{
	/** The lowest leaves hang down, then fall off (Hungry). */
	LowerLeafDrop,
	/** Leaf tips curl up, dry and crisp (FeedBurn). */
	TipCurl,
	/** New leaves come out twisted and small (PhLockout). */
	NewLeafTwist,
	/** Leaf edges fold up like a taco (HeatStress). */
	EdgeCurl,
	/** Fine webs between the leaves, and raised pale specks (SpiderMites). */
	Webbing,
	/** Tiny flies over the soil (FungusGnats). */
	Flies,
	/** Raised white patches, like flour (PowderyMildew). */
	PowderPatches,
	/** A bud goes soft, sinks in and grows gray fuzz (BudRot). */
	FuzzyBud,
	/** The plant hangs limp although the soil is wet (RootRot). */
	WetCollapse,
	/** No sign. No row of DT_GrowProblems may have it. */
	None
};

/**
 * What can be seen on a plant, 0 (nothing) to 1 (as bad as it gets) for each shape sign.
 * The server sends this to players and never the real numbers, so a problem that doesn't
 * show yet can't be read out of the game. All of it is 0 before demo version 4.
 */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPlantSigns
{
	GENERATED_BODY()

	/** The lowest leaves hang down, then fall off (Hungry). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float LowerLeafDrop = 0.f;

	/** Leaf tips curl up, dry and crisp (FeedBurn). Curl the tips by the larger of this and Tip Burn in Plant Look, so a burnt tip always curls. */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float TipCurl = 0.f;

	/** New leaves come out twisted and small (PhLockout). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float NewLeafTwist = 0.f;

	/** Leaf edges fold up like a taco (HeatStress). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float EdgeCurl = 0.f;

	/** Fine webs between the leaves, and raised pale specks (SpiderMites). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float Webbing = 0.f;

	/** Tiny flies over the soil (FungusGnats). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float Flies = 0.f;

	/** Raised white patches, like flour (PowderyMildew). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float PowderPatches = 0.f;

	/** A bud goes soft, sinks in and grows gray fuzz (BudRot). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float FuzzyBud = 0.f;

	/** The plant hangs limp although the soil is wet (RootRot). */
	UPROPERTY(BlueprintReadOnly, Category = "Signs")
	float WetCollapse = 0.f;

	static FPlantSigns FromModel(const PlantSim::FSigns& Signs);
};

/** The air, pests and mold for one preset, such as Demo: one row of DT_GrowRoomRules, with the same row name as in DT_PlantRules. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGrowRoomRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The first demo version that may use this row's air and problems. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches")
	int32 Version = 1;

	/** The room has air, and pests, mold and feeding problems. Off means the plant plays exactly as it does without them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Switches")
	bool bGrowProblems = false;

	/** The studio's temperature, in degrees C. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outside")
	float OutsideTempC = 0.f;

	/** The studio's humidity, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outside")
	float OutsideHumidity = 0.f;

	/** The size of the closet, in cubic meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float RoomCubicMeters = 0.f;

	/** Watts that leak out per degree the closet is warmer than the studio, with the door shut. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float HeatLossShut = 0.f;

	/** The same with the door open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float HeatLossOpen = 0.f;

	/** Watt hours it takes to warm the closet and everything in it by one degree. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float HeatHeld = 0.f;

	/** How many times an hour the closet's air is replaced through the gaps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float AirSwapsShut = 0.f;

	/** The same with the door open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float AirSwapsOpen = 0.f;

	/** Extra air swaps an hour for each watt of heat an exhaust fan carries out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float AirSwapsPerCoolingWatt = 0.f;

	/** This much Airflow (DT_Equipment) stirs the closet completely. The clip fan gives 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Space")
	float FullAirflow = 0.f;

	/** Water a full pot holds that can end up in the air. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float PotLiters = 0.f;

	/** Air this thirsty dries the soil at the speed in DT_PlantRules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float SoilDryingKpa = 0.f;

	/** The slowest the air can make the soil dry, as a multiple of that speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float SoilDryingLeast = 0.f;

	/** The fastest the air can make the soil dry, as a multiple of that speed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float SoilDryingMost = 0.f;

	/** Air this thirsty dries buds in the IdealDryDays of DT_PlantRules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float BudDryingKpa = 0.f;

	/** Share of that speed when the air doesn't move at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float StillAirDrying = 0.f;

	/** How eager all pests and mold are. 1 is normal; a realism setting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pests and mold")
	float ProblemPressure = 0.f;

	/** How fast they live and die. 1 suits plants that grow ten times faster than real; faster plants need faster pests. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pests and mold")
	float ProblemSpeed = 0.f;

	/** Share of their growth that a strain with Hardiness 100 stops. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pests and mold")
	float HardinessHelps = 0.f;

	/** How much faster they grow on a fully stressed plant. 1 is twice as fast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pests and mold")
	float StressHelps = 0.f;

	/** The pH of fresh potting mix. 7 is neutral, below it is sour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float StartPh = 0.f;

	/** The lowest pH at which roots feed well. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float PhLow = 0.f;

	/** The highest pH at which roots feed well. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float PhHigh = 0.f;

	/** How far outside PhLow and PhHigh no food gets through at all. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float PhLockoutSpan = 0.f;

	/** The pH of the studio's tap water (WaterQuality 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float TapWaterPh = 0.f;

	/** The pH of the best water there is (WaterQuality 100). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float GoodWaterPh = 0.f;

	/** Share of the way the soil moves toward the water's pH per full pot poured. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float PhPerPot = 0.f;

	/** pH lost per unit of plant food. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Soil")
	float PhDropPerFeed = 0.f;

	/** How much of the spray on the leaves wears off per in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf spray")
	float ResidueFadePerDay = 0.f;

	/** Points of safety and smoothness that a full coat of spray costs at harvest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Leaf spray")
	float ResidueTaint = 0.f;

	/** The demo version from which a plant cut in a soaked pot gives some mold, and a bad batch can be seen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	int32 SoakedHarvestVersion = 3;

	/** Mold on a batch cut from a pot as wet as it gets, in days of mold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float SoakedHarvestMoldDays = 0.f;

	/** While a batch with mold is damp, each drying day adds this many days of mold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float MoldSpread = 0.f;

	/** Share of a batch thrown away per day of mold when it's picked over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float PickOverLoss = 0.f;

	/** Share of the mold that picking over misses. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float PickOverLeaves = 0.f;

	/** A jar damper than this smells of it, before mold shows (0 to 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float JarDampActivity = 0.f;

	/** How fast a damp jar molds, as a share of the pace in DT_PlantRules. Fast plants need less than 1, or a jar goes bad overnight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float JarMoldPace = 0.f;

	/** Below this Safety score anyone can see the batch is bad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float BadBatchSafety = 0.f;

	/** The same numbers in the form the model uses. Pass it through PlantSim::PlayedRoomRules with the demo version first. */
	PlantSim::FRoomRules ToModel() const;
};

/** One thing that can go wrong with a plant: one row of DT_GrowProblems. The row name is the problem, and it needs code. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGrowProblemRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 4;

	/** What the notebook calls it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What the player sees")
	FText DisplayName;

	/** How it changes the plant's shape. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What the player sees")
	EPlantSign ShapeSign = EPlantSign::None;

	/** The shape in words, for the notebook and for captions. Never a color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What the player sees")
	FText LooksLike;

	/** The color that goes with it, for players who can see it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What the player sees")
	FText ColorHelp;

	/** A pest or a mold: it grows by itself, spreads and stays in the room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed")
	bool bLiving = false;

	/** How fast it gets worse per day in perfect conditions for it. For pests and mold a day is an in-game day divided by ProblemSpeed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed")
	float GrowthPerDay = 0.f;

	/** How fast it clears per day when conditions don't suit it. For pests and mold a day is an in-game day divided by ProblemSpeed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Speed")
	float FadePerDay = 0.f;

	/** It starts to do well at this temperature. Both temperatures 0: it doesn't care. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float TempFromC = 0.f;

	/** It does best at this temperature. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float TempFullC = 0.f;

	/** It starts to do well at this humidity, 0 to 1. Higher than HumidityFull for something that likes it dry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float HumidityFrom = 0.f;

	/** It does best at this humidity, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float HumidityFull = 0.f;

	/** It starts to do well when the roots have been this wet lately, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float WetSoilFrom = 0.f;

	/** It does best when they have been this wet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float WetSoilFull = 0.f;

	/** Share of its growth that a good fan takes away. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float StillAirShare = 0.f;

	/** It needs buds this full (0 to 1) to do its worst. 0: any leaf will do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What suits it")
	float NeedsBuds = 0.f;

	/** The faint trace of it in every room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where it comes from")
	float AlwaysAround = 0.f;

	/** Share of the worst plant's trouble that ends up around the room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where it comes from")
	float Sheds = 0.f;

	/** Days for half of that to go away again. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where it comes from")
	float LingersDays = 0.f;

	/** This bad (0 to 1), anyone who looks can see it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What shows")
	float SeenFrom = 0.f;

	/** This bad, a loupe shows it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What shows")
	float LoupeFrom = 0.f;

	/** Back below this, it counts as cured. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What shows")
	float GoneBelow = 0.f;

	/** Share of the plant's care lost at its worst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it costs")
	float CareLoss = 0.f;

	/** Share of the buds it destroys a day at its worst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it costs")
	float BudLossPerDay = 0.f;

	/** Mold a batch starts with if it's cut at its worst, in days of mold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it costs")
	float HarvestMoldDays = 0.f;

	/** Share of the batch's looks and smell lost if it's cut at its worst. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it costs")
	float HarvestCareLoss = 0.f;

	/** The same numbers in the form the model uses. */
	PlantSim::FProblemRule ToModel() const;
};

/** One thing the player can do about a problem: one row of DT_GrowRemedies. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGrowRemedyRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 4;

	/** The choice as the player reads it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What the player sees")
	FText DisplayName;

	/** The DT_Equipment row it uses up, or None for something done by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	FName Item;

	/** Share of the spider mites it takes away: at once if WorksDays is 0, or else per day (an in-game day divided by ProblemSpeed). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it takes away")
	float SpiderMites = 0.f;

	/** The same for fungus gnats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it takes away")
	float FungusGnats = 0.f;

	/** The same for powdery mildew. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it takes away")
	float PowderyMildew = 0.f;

	/** The same for bud rot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it takes away")
	float BudRot = 0.f;

	/** The same for root rot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it takes away")
	float RootRot = 0.f;

	/** In-game days it keeps working, on every plant in the room. 0: used at once, on one plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "What it takes away")
	float WorksDays = 0.f;

	/** Buds that go with it, as a share of the bud rot cut out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	float BudsLost = 0.f;

	/** What it leaves on the plant, 0 to 1. It has to wear off before the harvest. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cost")
	float Residue = 0.f;

	/** Share of the way the soil goes back to its best pH. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Other")
	float FixesPh = 0.f;

	/** Share of what is around the room that it removes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Other")
	float CleansRoom = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notes", meta = (MultiLine = true))
	FString Notes;

	/** The same numbers in the form the model uses. */
	PlantSim::FRemedy ToModel() const;
};
