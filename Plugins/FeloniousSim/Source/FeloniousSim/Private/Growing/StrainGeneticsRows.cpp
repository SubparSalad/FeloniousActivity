// Copies a DT_GeneticsRules row into the plain C++ genetics model.
// Tools/test-sim.sh checks that every column is copied.

#include "Growing/StrainGeneticsRows.h"

PlantSim::FGeneticsRules FPlantGeneticsRulesRow::ToModel() const
{
	PlantSim::FGeneticsRules Out;
	Out.Version = Version;
	Out.bStrainGenetics = bStrainGenetics;
	Out.bPlayerBreeding = bPlayerBreeding;
	Out.bTrueToType = bTrueToType;
	Out.GerminationDaysSpread = GerminationDaysSpread;
	Out.SeedlingDaysSpread = SeedlingDaysSpread;
	Out.VegDaysSpread = VegDaysSpread;
	Out.FloweringDaysSpread = FloweringDaysSpread;
	Out.RipeWindowDaysSpread = RipeWindowDaysSpread;
	Out.FrameGrowthPerDaySpread = FrameGrowthPerDaySpread;
	Out.HeightAtFullFrameCmSpread = HeightAtFullFrameCmSpread;
	Out.MaxDryYieldGramsSpread = MaxDryYieldGramsSpread;
	Out.PotencyPercentSpread = PotencyPercentSpread;
	Out.AromaPotentialSpread = AromaPotentialSpread;
	Out.HardinessSpread = HardinessSpread;
	Out.WaterUsePerGameDaySpread = WaterUsePerGameDaySpread;
	Out.FeedUsePerGameDaySpread = FeedUsePerGameDaySpread;
	Out.PhenotypeNoise = PhenotypeNoise;
	Out.InbreedingVigorLoss = InbreedingVigorLoss;
	Out.AutoflowerYieldShare = AutoflowerYieldShare;
	Out.RegularFemaleChancePercent = RegularFemaleChancePercent;
	Out.FeminizedFemaleChancePercent = FeminizedFemaleChancePercent;
	Out.DominancePepperyCitrus = DominancePepperyCitrus;
	Out.DominanceEarthyPine = DominanceEarthyPine;
	Out.DominanceFruityHerbal = DominanceFruityHerbal;
	Out.PollenFromFlowerProgress = PollenFromFlowerProgress;
	Out.SeededYieldLoss = SeededYieldLoss;
	Out.SeededPotencyLoss = SeededPotencyLoss;
	Out.SeedsPerSeededGram = SeedsPerSeededGram;
	Out.SeedRipeDays = SeedRipeDays;
	Out.CloneRootDays = CloneRootDays;
	Out.CloneSeedlingShare = CloneSeedlingShare;
	Out.CloneFatiguePerCut = CloneFatiguePerCut;
	Out.MotherRecoveryPerDay = MotherRecoveryPerDay;
	Out.TiredMotherVigorLoss = TiredMotherVigorLoss;
	return Out;
}
