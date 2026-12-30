// Copies data table rows into the plain C++ model, and the model's results back
// into the types Blueprints see. Tools/test-sim.sh checks that every column is copied.

#include "Growing/PlantDataRows.h"

// The Unreal enums must line up with the model's, value for value. Every value is named here:
// the stage and the grade are copied across by number, so a swap in the middle would show a
// seedling as a grown plant, or print the wrong grade on a harvest, and no other check would see it.
static_assert(static_cast<uint8>(EPlantFloweringType::Photoperiod) == static_cast<uint8>(PlantSim::EFloweringType::Photoperiod), "EPlantFloweringType must match PlantSim::EFloweringType");
static_assert(static_cast<uint8>(EPlantFloweringType::Autoflower) == static_cast<uint8>(PlantSim::EFloweringType::Autoflower), "EPlantFloweringType must match PlantSim::EFloweringType");
static_assert(static_cast<uint8>(EPlantStage::Seed) == static_cast<uint8>(PlantSim::EStage::Seed), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EPlantStage::Seedling) == static_cast<uint8>(PlantSim::EStage::Seedling), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EPlantStage::Vegetative) == static_cast<uint8>(PlantSim::EStage::Vegetative), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EPlantStage::Flowering) == static_cast<uint8>(PlantSim::EStage::Flowering), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EPlantStage::Ripe) == static_cast<uint8>(PlantSim::EStage::Ripe), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EPlantStage::Overripe) == static_cast<uint8>(PlantSim::EStage::Overripe), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EPlantStage::Dead) == static_cast<uint8>(PlantSim::EStage::Dead), "EPlantStage must match PlantSim::EStage");
static_assert(static_cast<uint8>(EProductGrade::Shake) == static_cast<uint8>(PlantSim::EGrade::Shake), "EProductGrade must match PlantSim::EGrade");
static_assert(static_cast<uint8>(EProductGrade::Mids) == static_cast<uint8>(PlantSim::EGrade::Mids), "EProductGrade must match PlantSim::EGrade");
static_assert(static_cast<uint8>(EProductGrade::Good) == static_cast<uint8>(PlantSim::EGrade::Good), "EProductGrade must match PlantSim::EGrade");
static_assert(static_cast<uint8>(EProductGrade::Loud) == static_cast<uint8>(PlantSim::EGrade::Loud), "EProductGrade must match PlantSim::EGrade");
static_assert(static_cast<uint8>(EProductGrade::Exotic) == static_cast<uint8>(PlantSim::EGrade::Exotic), "EProductGrade must match PlantSim::EGrade");

PlantSim::FStrain FPlantStrainRow::ToModel() const
{
	PlantSim::FStrain Out;
	Out.FloweringType = static_cast<PlantSim::EFloweringType>(FloweringType);
	Out.GerminationDays = GerminationDays;
	Out.SeedlingDays = SeedlingDays;
	Out.VegDays = VegDays;
	Out.FloweringDays = FloweringDays;
	Out.RipeWindowDays = RipeWindowDays;
	Out.FrameGrowthPerDay = FrameGrowthPerDay;
	Out.HeightAtFullFrameCm = HeightAtFullFrameCm;
	Out.MaxDryYieldGrams = MaxDryYieldGrams;
	Out.PotencyPercent = PotencyPercent;
	Out.AromaPotential = AromaPotential;
	Out.Stability = Stability;
	Out.Hardiness = Hardiness;
	Out.WaterUsePerGameDay = WaterUsePerGameDay;
	Out.FeedUsePerGameDay = FeedUsePerGameDay;
	return Out;
}

PlantSim::FRules FPlantRulesRow::ToModel() const
{
	PlantSim::FRules Out;
	Out.BiologySpeed = BiologySpeed;
	Out.StartWater = StartWater;
	Out.StartFeed = StartFeed;
	Out.SeedlingStartFrame = SeedlingStartFrame;
	Out.WaterWiltPoint = WaterWiltPoint;
	Out.WaterComfortMin = WaterComfortMin;
	Out.WaterComfortMax = WaterComfortMax;
	Out.WaterSoggyScore = WaterSoggyScore;
	Out.SoggyAverageGameHours = SoggyAverageGameHours;
	Out.SoilDryingPerGameDay = SoilDryingPerGameDay;
	Out.FlushFeedLoss = FlushFeedLoss;
	Out.FeedStarvedScore = FeedStarvedScore;
	Out.FeedComfortMin = FeedComfortMin;
	Out.FeedComfortMax = FeedComfortMax;
	Out.FeedBurnMax = FeedBurnMax;
	Out.FeedUseMultiplier = FeedUseMultiplier;
	Out.FeedPerCapful = FeedPerCapful;
	Out.VegLightHours = VegLightHours;
	Out.FlowerLightHours = FlowerLightHours;
	Out.FlowerTriggerLightHours = FlowerTriggerLightHours;
	Out.BrokenNightsToMaleFlowers = BrokenNightsToMaleFlowers;
	Out.UnstableStrainNightShare = UnstableStrainNightShare;
	Out.GoodNightFade = GoodNightFade;
	Out.MaleFlowersOpenGameDays = MaleFlowersOpenGameDays;
	Out.FullNightTroubleBudGrowth = FullNightTroubleBudGrowth;
	Out.OpenMaleFlowersBudGrowth = OpenMaleFlowersBudGrowth;
	Out.RoomLightLevel = RoomLightLevel;
	Out.LightStarvationBelow = LightStarvationBelow;
	Out.LowLightStretch = LowLightStretch;
	Out.StressThreshold = StressThreshold;
	Out.DamageThreshold = DamageThreshold;
	Out.StressGainPerGameDay = StressGainPerGameDay;
	Out.StressRecoveryPerGameDay = StressRecoveryPerGameDay;
	Out.HealthLossPerGameDay = HealthLossPerGameDay;
	Out.HealthRecoveryPerGameDay = HealthRecoveryPerGameDay;
	Out.PotencyScorePerPercent = PotencyScorePerPercent;
	Out.EarlyHarvestPotency = EarlyHarvestPotency;
	Out.OverripePotencyLossPerDay = OverripePotencyLossPerDay;
	Out.AmberPotencyLoss = AmberPotencyLoss;
	Out.RipeBudGrowthLoss = RipeBudGrowthLoss;
	Out.RipeningSpreadGameHours = RipeningSpreadGameHours;
	Out.HairsTurnRipeness = HairsTurnRipeness;
	Out.HairsBrownRipeness = HairsBrownRipeness;
	Out.HairsSpreadGameHours = HairsSpreadGameHours;
	Out.PotencyStressPenalty = PotencyStressPenalty;
	Out.PotencyLowLightPenalty = PotencyLowLightPenalty;
	Out.AromaCareWeight = AromaCareWeight;
	Out.LookTrimWeight = LookTrimWeight;
	Out.DefaultTrimQuality = DefaultTrimQuality;
	Out.WetMoisture = WetMoisture;
	Out.DryMoisture = DryMoisture;
	Out.MinMoisture = MinMoisture;
	Out.IdealDryDays = IdealDryDays;
	Out.HarshDryDays = HarshDryDays;
	Out.MoldDryDays = MoldDryDays;
	Out.FastDryAromaKeep = FastDryAromaKeep;
	Out.OverDryAromaLossPerDay = OverDryAromaLossPerDay;
	Out.DrySmoothness = DrySmoothness;
	Out.SellableMaxMoisture = SellableMaxMoisture;
	Out.JarActivityAtDry = JarActivityAtDry;
	Out.JarActivityPerMoisture = JarActivityPerMoisture;
	Out.JarMoldActivity = JarMoldActivity;
	Out.JarDryActivity = JarDryActivity;
	Out.RoomMoisture = RoomMoisture;
	Out.BurpExchange = BurpExchange;
	Out.CureSmoothnessMax = CureSmoothnessMax;
	Out.CureHalfDays = CureHalfDays;
	Out.DryJarAromaLossPerDay = DryJarAromaLossPerDay;
	Out.MoldSafetyLossPerDay = MoldSafetyLossPerDay;
	Out.RailDryingSpeed = RailDryingSpeed;
	Out.UsualHarvestGrams = UsualHarvestGrams;
	Out.FatBudDrying = FatBudDrying;
	Out.TouchingMoldPerDay = TouchingMoldPerDay;
	Out.SnapDays = SnapDays;
	Out.JarDryingPace = JarDryingPace;
	Out.DampJarMoldPace = DampJarMoldPace;
	Out.SweatAtSnap = SweatAtSnap;
	Out.SweatRisePerDay = SweatRisePerDay;
	Out.SweatAirPerDay = SweatAirPerDay;
	Out.SweatAromaLossPerDay = SweatAromaLossPerDay;
	Out.LidOffAromaLossPerDay = LidOffAromaLossPerDay;
	Out.SmellAtRipe = SmellAtRipe;
	Out.SmellVegFactor = SmellVegFactor;
	Out.WeightPotency = WeightPotency;
	Out.WeightAroma = WeightAroma;
	Out.WeightLook = WeightLook;
	Out.WeightSmoothness = WeightSmoothness;
	Out.WeightSafety = WeightSafety;
	Out.WeightConsistency = WeightConsistency;
	Out.GradeExoticMin = GradeExoticMin;
	Out.GradeLoudMin = GradeLoudMin;
	Out.GradeGoodMin = GradeGoodMin;
	Out.GradeMidsMin = GradeMidsMin;
	return Out;
}

FPlantLook FPlantLook::FromModel(const PlantSim::FLook& Look)
{
	FPlantLook Out;
	Out.bHasPlant = true;
	Out.Stage = static_cast<EPlantStage>(Look.Stage);
	Out.Size = Look.Size;
	Out.HeightCm = Look.HeightCm;
	Out.BudFill = Look.BudFill;
	Out.Droop = Look.Droop;
	Out.Yellowing = Look.Yellowing;
	Out.TipBurn = Look.TipBurn;
	Out.Legginess = Look.Legginess;
	Out.bMaleFlowers = Look.bMaleFlowers;
	Out.MaleFlowersOpen = Look.MaleFlowersOpen;
	Out.bNightLeaves = Look.bNightLeaves;
	Out.bWaitingForNight = Look.bWaitingForNight;
	Out.WaterLevel = Look.WaterLevel;
	Out.ClearShare = Look.ClearShare;
	Out.CloudyShare = Look.CloudyShare;
	Out.AmberShare = Look.AmberShare;
	Out.BrownHairShare = Look.BrownHairShare;
	return Out;
}

FPlantQualityReport FPlantQualityReport::FromModel(const PlantSim::FQuality& Quality)
{
	FPlantQualityReport Out;
	Out.PotencyPercent = Quality.PotencyPercent;
	Out.Potency = Quality.Potency;
	Out.Aroma = Quality.Aroma;
	Out.Look = Quality.Look;
	Out.Smoothness = Quality.Smoothness;
	Out.Safety = Quality.Safety;
	Out.Consistency = Quality.Consistency;
	Out.Overall = Quality.Overall;
	Out.Grade = static_cast<EProductGrade>(Quality.Grade);
	Out.bReadyToSell = Quality.bReadyToSell;
	Out.WeightGrams = Quality.WeightGrams;
	return Out;
}
