// The Unreal side of the plant data: the row types of the data tables
// DT_PlantStrains and DT_PlantRules, and the types Blueprints see.
//
// The CSV sources are in Data/Growing at the top of the repository. Import them in
// the Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV.
//
// Each row property here has the same name as a CSV column and as a field in
// PlantModel.h. Tools/test-sim.sh fails if they drift apart.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Growing/PlantModel.h"
#include "PlantDataRows.generated.h"

FELONIOUSSIM_API DECLARE_LOG_CATEGORY_EXTERN(LogFeloniousSim, Log, All);

UENUM(BlueprintType)
enum class EPlantFloweringType : uint8
{
	/** Starts flowering when the lamp is cut to short days. */
	Photoperiod,
	/** Starts flowering by age, whatever the light. */
	Autoflower
};

UENUM(BlueprintType)
enum class EPlantStage : uint8
{
	Seed,
	Seedling,
	Vegetative,
	Flowering,
	Ripe,
	Overripe,
	Dead
};

UENUM(BlueprintType)
enum class EProductGrade : uint8
{
	Shake,
	Mids,
	Good,
	Loud,
	Exotic
};

UENUM(BlueprintType)
enum class EProductBatchStage : uint8
{
	Empty,
	Drying,
	Curing
};

/** One strain's genetics: a row of DT_PlantStrains. Days are biological days. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPlantStrainRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The name players see. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	FText DisplayName;

	/** Photoperiod plants need short days to flower; autoflowers flower by age. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	EPlantFloweringType FloweringType = EPlantFloweringType::Autoflower;

	/** Seed to sprout. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float GerminationDays = 0.f;

	/** Sprout to vegetative. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float SeedlingDays = 0.f;

	/** Autoflower: days of veg before it flowers; photoperiod: the least veg before short days can flip it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float VegDays = 0.f;

	/** Flowering start to ripe, stretch included. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float FloweringDays = 0.f;

	/** How long it stays at its best before it turns overripe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float RipeWindowDays = 0.f;

	/** How fast the plant fills out its frame of stems and leaves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float FrameGrowthPerDay = 0.f;

	/** Height of a full-size plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float HeightAtFullFrameCm = 0.f;

	/** Dry buds at ripe from a full frame in full light with perfect care. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float MaxDryYieldGrams = 0.f;

	/** The best potency this strain can reach, in % THC. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float PotencyPercent = 0.f;

	/** 0 to 100: the best aroma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float AromaPotential = 0.f;

	/** 0 to 100: how alike its plants turn out; becomes Consistency. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float Stability = 0.f;

	/** 0 to 100: share of stress and damage it shrugs off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float Hardiness = 0.f;

	/** Share of a full pot a full-size plant drinks per in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float WaterUsePerGameDay = 0.f;

	/** Soil food a full-size, thriving plant eats per in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strain")
	float FeedUsePerGameDay = 0.f;

	/** The same numbers in the form the plant model uses. */
	PlantSim::FStrain ToModel() const;
};

/** The rules of biology for one preset, such as VersionOne or Demo: a row of DT_PlantRules. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPlantRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Biological days that pass per in-game day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float BiologySpeed = 0.f;

	/** Pot water at planting, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planting")
	float StartWater = 0.f;

	/** Soil food at planting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planting")
	float StartFeed = 0.f;

	/** Frame size when the seed sprouts, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Planting")
	float SeedlingStartFrame = 0.f;

	/** At or below this the water score is 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float WaterWiltPoint = 0.f;

	/** Drier than this starts to hurt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float WaterComfortMin = 0.f;

	/** Roots kept wetter than this on average start to drown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float WaterComfortMax = 0.f;

	/** Water score when the roots stay soaked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float WaterSoggyScore = 0.f;

	/** How many in-game hours of wetness the roots "remember". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float SoggyAverageGameHours = 0.f;

	/** Water the soil loses per in-game day by itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float SoilDryingPerGameDay = 0.f;

	/** Share of soil food washed out per full pot of overflow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Water")
	float FlushFeedLoss = 0.f;

	/** Food score with no food in the soil. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float FeedStarvedScore = 0.f;

	/** Less food than this slows the plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float FeedComfortMin = 0.f;

	/** More than this starts to burn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float FeedComfortMax = 0.f;

	/** Food score is 0 here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float FeedBurnMax = 0.f;

	/** Scales how much plants eat; 0 switches feeding off (demo version one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float FeedUseMultiplier = 0.f;

	/** Soil food one capful of plant food adds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Food")
	float FeedPerCapful = 0.f;

	/** Lit hours a day that count as a full day before flowering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float VegLightHours = 0.f;

	/** Lit hours a day that count as a full day in flower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float FlowerLightHours = 0.f;

	/** A photoperiod plant flowers after one unbroken night of at least 24 minus this many hours. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float FlowerTriggerLightHours = 0.f;

	/** Broken nights before a flowering photoperiod plant of a fully stable strain grows male flowers. 0 switches the rule off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float BrokenNightsToMaleFlowers = 0.f;

	/** 0 to 1: the share of those nights that a strain with Stability 0 needs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float UnstableStrainNightShare = 0.f;

	/** How much of one broken night a good night undoes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float GoodNightFade = 0.f;

	/** In-game days from male flowers showing to opening: the player's time to pick them off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float MaleFlowersOpenGameDays = 0.f;

	/** How fast buds fill while night trouble is full, whether or not the male flowers were picked off. 1 is no slower. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float FullNightTroubleBudGrowth = 1.f;

	/** How fast buds fill once male flowers have opened and seeded the plant, on a row whose plants have no genes. Leave at 1 where genetics are on: there the seeds take their share. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float OpenMaleFlowersBudGrowth = 1.f;

	/** What an hour of room light on a plant in the dark goes on its record as: enough to break its night, too little to grow on. 0 means the room's light never reaches a plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float RoomLightLevel = 0.f;

	/** Daily light below this stresses the plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float LightStarvationBelow = 0.f;

	/** Extra height share a plant grown in total darkness would reach. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Light")
	float LowLightStretch = 0.f;

	/** Any score below this adds stress. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress and health")
	float StressThreshold = 0.f;

	/** Any score below this also costs health. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress and health")
	float DamageThreshold = 0.f;

	/** Stress added per in-game day at the worst conditions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress and health")
	float StressGainPerGameDay = 0.f;

	/** Stress that fades per in-game day once things are fixed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress and health")
	float StressRecoveryPerGameDay = 0.f;

	/** Health lost per in-game day at the worst conditions (a score of 0). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress and health")
	float HealthLossPerGameDay = 0.f;

	/** Health regained per in-game day in good conditions, slowed by stress. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stress and health")
	float HealthRecoveryPerGameDay = 0.f;

	/** Turns % THC into the 0 to 100 Potency score. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float PotencyScorePerPercent = 0.f;

	/** Share of potency if cut on the first day of flowering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float EarlyHarvestPotency = 0.f;

	/** Share of potency lost per day past the ripe window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float OverripePotencyLossPerDay = 0.f;

	/** Share of potency gone if every resin head were amber. 0 keeps strength flat through the window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float AmberPotencyLoss = 0.f;

	/** Share of the bud growth rate lost once ripe, so weight only creeps on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float RipeBudGrowthLoss = 0.f;

	/** The most in-game hours a seed ripens early or late. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float RipeningSpreadGameHours = 0.f;

	/** Ripeness (1 is ripe) where the white hairs start to brown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float HairsTurnRipeness = 0.f;

	/** Ripeness where they have all browned. 0 shows no browning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float HairsBrownRipeness = 0.f;

	/** The most in-game hours a seed's hairs brown early or late, so they only hint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float HairsSpreadGameHours = 0.f;

	/** Potency share lost at full stress through flowering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float PotencyStressPenalty = 0.f;

	/** Potency share lost in total darkness through flowering. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float PotencyLowLightPenalty = 0.f;

	/** How much care in flower decides aroma, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float AromaCareWeight = 0.f;

	/** How much trimming decides look, 0 to 1 (the rest is care). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float LookTrimWeight = 0.f;

	/** Trim quality used until the trimming mini-game exists. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Harvest")
	float DefaultTrimQuality = 0.f;

	/** Moisture of fresh-cut buds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float WetMoisture = 0.f;

	/** Moisture when dry enough for the jar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float DryMoisture = 0.f;

	/** Bone dry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float MinMoisture = 0.f;

	/** Days to dry at drying speed 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float IdealDryDays = 0.f;

	/** Drying faster than this turns harsh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float HarshDryDays = 0.f;

	/** Still damp after this many days and mold sets in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float MoldDryDays = 0.f;

	/** Share of aroma kept by an instant dry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float FastDryAromaKeep = 0.f;

	/** Aroma share lost per day left hanging after it is dry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float OverDryAromaLossPerDay = 0.f;

	/** Smoothness after a good dry, before curing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float DrySmoothness = 0.f;

	/** Wetter than this and it can't be sold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float SellableMaxMoisture = 0.f;

	/** Jar water activity with buds at DryMoisture. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float JarActivityAtDry = 0.f;

	/** How much it rises per unit of extra moisture. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float JarActivityPerMoisture = 0.f;

	/** Above this, mold grows. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float JarMoldActivity = 0.f;

	/** Below this, the smell fades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float JarDryActivity = 0.f;

	/** Moisture buds settle at in room air. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float RoomMoisture = 0.f;

	/** Share of the gap to RoomMoisture one burp removes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float BurpExchange = 0.f;

	/** Smoothness a full cure adds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float CureSmoothnessMax = 0.f;

	/** Days for half of the curing gain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float CureHalfDays = 0.f;

	/** Aroma share lost per day in a too-dry jar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float DryJarAromaLossPerDay = 0.f;

	/** Safety points lost per day of mold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float MoldSafetyLossPerDay = 0.f;

	/** How fast the rail by the lamp dries, the line being 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float RailDryingSpeed = 1.f;

	/** Bud dry matter of a usual harvest: its buds take IdealDryDays on the line. 0 for no difference. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float UsualHarvestGrams = 0.f;

	/** How much longer a fatter harvest takes to dry: 0.5 is half as much longer as it is bigger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float FatBudDrying = 0.f;

	/** Days of mold per day that branches touch while still damp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float TouchingMoldPerDay = 0.f;

	/** Days past dry that a bent stem still snaps, before the buds crumble. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drying")
	float SnapDays = 0.f;

	/** The fastest a jar with its lid lifted dries, the line being 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float JarDryingPace = 1.f;

	/** Days of mold per day in a jar that is too damp. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float DampJarMoldPace = 1.f;

	/** Damp still inside buds jarred at the snap, in times they can turn soft. 0 for no sweat. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float SweatAtSnap = 0.f;

	/** Share of the damp inside that reaches the surface per day. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float SweatRisePerDay = 0.f;

	/** Share of the surface damp that leaves per day with the lid off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float SweatAirPerDay = 0.f;

	/** Aroma share lost per day under a closed lid while soft, for each softening still inside. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float SweatAromaLossPerDay = 0.f;

	/** Aroma share lost per day with the lid off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curing")
	float LidOffAromaLossPerDay = 0.f;

	/** Smell of a ripe plant, or of drying or jarred buds, with aroma 100. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Smell")
	float SmellAtRipe = 0.f;

	/** Share of that smell from a seedling or vegetative plant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Smell")
	float SmellVegFactor = 0.f;

	/** Weight of Potency in the overall score. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float WeightPotency = 0.f;

	/** Weight of Aroma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float WeightAroma = 0.f;

	/** Weight of Look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float WeightLook = 0.f;

	/** Weight of Smoothness. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float WeightSmoothness = 0.f;

	/** Weight of Safety. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float WeightSafety = 0.f;

	/** Weight of Consistency. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float WeightConsistency = 0.f;

	/** Lowest overall score that grades Exotic. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float GradeExoticMin = 0.f;

	/** Lowest overall score that grades Loud. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float GradeLoudMin = 0.f;

	/** Lowest overall score that grades Good. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float GradeGoodMin = 0.f;

	/** Lowest overall score that grades Mids; below it is Shake. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quality report")
	float GradeMidsMin = 0.f;

	/** The same numbers in the form the plant model uses. */
	PlantSim::FRules ToModel() const;
};

/** A grow lamp's light, from its row in DT_Equipment. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGrowLampLight
{
	GENERATED_BODY()

	/** Light at the best distance; 1 is full light. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp")
	float LightOutput = 0.f;

	/** Farther than this from the top of the plant, light falls off with the square of the distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp")
	float BestDistanceCm = 0.f;

	/** Closer than this to the top of the plant, the leaves burn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Lamp")
	float BurnDistanceCm = 0.f;
};

/** What every player's game needs to draw a plant. The rest of the plant stays on the server. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPlantLook
{
	GENERATED_BODY()

	/** False for an empty pot. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	bool bHasPlant = false;

	/** True when the save isn't keeping up with this pot, so its plant can't be harvested: a red message says why. Ask Can Harvest before offering a cut. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	bool bNotBeingSaved = false;

	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	EPlantStage Stage = EPlantStage::Seed;

	/** 0 to 1: how much of a full-size plant it has built. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float Size = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float HeightCm = 0.f;

	/** 0 to about 1: bud mass against the strain's best. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float BudFill = 0.f;

	/** 0 to 1: leaves hanging from too little or too much water. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float Droop = 0.f;

	/** 0 to 1: leaves turning yellow from poor health or hunger. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float Yellowing = 0.f;

	/** 0 to 1: burnt leaf tips from a lamp too close or too much food. Curl the tips as well as turning them brown, so players who can't tell the colors apart still see it. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float TipBurn = 0.f;

	/** 0 to 1: long, thin stems from too little light. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float Legginess = 0.f;

	/** A few male flowers among the buds, grown after broken nights. The player can pick them off until they open. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	bool bMaleFlowers = false;

	/** 0 to 1: how swollen the male flowers are. At 1 they are open and shed pollen, and it is too late to pick them. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float MaleFlowersOpen = 0.f;

	/** New leaf among the buds after a broken night. It stays until good nights have undone it. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	bool bNightLeaves = false;

	/** Two white hairs where a leaf meets the stem: old enough to flower, and only a whole unbroken night is missing. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	bool bWaitingForNight = false;

	/** 0 to 1: how wet the soil is; dark soil when high. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant")
	float WaterLevel = 0.f;

	/** Trichome colors under a loupe, adding up to 1. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant|Trichomes")
	float ClearShare = 1.f;

	UPROPERTY(BlueprintReadOnly, Category = "Plant|Trichomes")
	float CloudyShare = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Plant|Trichomes")
	float AmberShare = 0.f;

	/** 0 to 1: hairs turned from white to orange-brown. They turn before the resin does. */
	UPROPERTY(BlueprintReadOnly, Category = "Plant|Trichomes")
	float BrownHairShare = 0.f;

	static FPlantLook FromModel(const PlantSim::FLook& Look);
};

/** What players can see of a batch of buds. The rest stays on the server. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FProductBatchView
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Batch")
	EProductBatchStage Stage = EProductBatchStage::Empty;

	/** Current weight, water included, to a tenth of a gram. Get True Grams has the exact one, on the server. */
	UPROPERTY(BlueprintReadOnly, Category = "Batch")
	float WeightGrams = 0.f;

	/** 0 to 1: share of the weight that is water. Fresh buds are wet; dry ones crisp. */
	UPROPERTY(BlueprintReadOnly, Category = "Batch")
	float Moisture = 0.f;

	/** What the buds are: their strain's row in DT_PlantStrains, or a name of their own such as the stash jar's. None if nobody said. */
	UPROPERTY(BlueprintReadOnly, Category = "Batch")
	FName Product;

	/** Too wet to weigh out and sell. Fresh-cut buds weigh four times what they do dry, and nobody pays for the water. */
	UPROPERTY(BlueprintReadOnly, Category = "Batch")
	bool bTooDamp = false;

	/** True when the save isn't keeping up with these buds (or couldn't load them), so none can be taken: a red message says why. Ask Can Take Product before offering it. */
	UPROPERTY(BlueprintReadOnly, Category = "Batch")
	bool bNotBeingSaved = false;
};

/** A batch's report card. Only the server knows it; what players learn of it is up to the game. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FPlantQualityReport
{
	GENERATED_BODY()

	/** What a lab test would read, in % THC. */
	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float PotencyPercent = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Potency = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Aroma = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Look = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Smoothness = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Safety = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Consistency = 0.f;

	/** The weighted average of the six scores, 0 to 100. */
	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float Overall = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	EProductGrade Grade = EProductGrade::Shake;

	/** False while it is too wet to sell. */
	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	bool bReadyToSell = false;

	UPROPERTY(BlueprintReadOnly, Category = "Quality")
	float WeightGrams = 0.f;

	static FPlantQualityReport FromModel(const PlantSim::FQuality& Quality);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSimSmell, float, Strength);
