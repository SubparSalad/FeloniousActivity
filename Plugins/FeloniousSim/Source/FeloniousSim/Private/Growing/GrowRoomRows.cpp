// Copies the rows of DT_GrowRoomRules, DT_GrowProblems and DT_GrowRemedies into the plain
// C++ model, and the model's signs into what Blueprints read.
// Tools/test-sim.sh checks that every column is copied.

#include "Growing/GrowRoomRows.h"

// The enums must stay in the same order as the model's.
static_assert(static_cast<uint8>(EPlantSign::LowerLeafDrop) == static_cast<uint8>(PlantSim::ESign::LowerLeafDrop), "EPlantSign must match PlantSim::ESign");
static_assert(static_cast<uint8>(EPlantSign::WetCollapse) == static_cast<uint8>(PlantSim::ESign::WetCollapse), "EPlantSign must match PlantSim::ESign");
static_assert(static_cast<uint8>(EPlantSign::None) == static_cast<uint8>(PlantSim::ESign::None), "EPlantSign must match PlantSim::ESign");

FPlantSigns FPlantSigns::FromModel(const PlantSim::FSigns& Signs)
{
	FPlantSigns Out;
	Out.LowerLeafDrop = Signs.Of(PlantSim::ESign::LowerLeafDrop);
	Out.TipCurl = Signs.Of(PlantSim::ESign::TipCurl);
	Out.NewLeafTwist = Signs.Of(PlantSim::ESign::NewLeafTwist);
	Out.EdgeCurl = Signs.Of(PlantSim::ESign::EdgeCurl);
	Out.Webbing = Signs.Of(PlantSim::ESign::Webbing);
	Out.Flies = Signs.Of(PlantSim::ESign::Flies);
	Out.PowderPatches = Signs.Of(PlantSim::ESign::PowderPatches);
	Out.FuzzyBud = Signs.Of(PlantSim::ESign::FuzzyBud);
	Out.WetCollapse = Signs.Of(PlantSim::ESign::WetCollapse);
	return Out;
}

PlantSim::FRoomRules FGrowRoomRulesRow::ToModel() const
{
	PlantSim::FRoomRules Out;
	Out.Version = Version;
	Out.bGrowProblems = bGrowProblems;
	Out.OutsideTempC = OutsideTempC;
	Out.OutsideHumidity = OutsideHumidity;
	Out.RoomCubicMeters = RoomCubicMeters;
	Out.HeatLossShut = HeatLossShut;
	Out.HeatLossOpen = HeatLossOpen;
	Out.HeatHeld = HeatHeld;
	Out.AirSwapsShut = AirSwapsShut;
	Out.AirSwapsOpen = AirSwapsOpen;
	Out.AirSwapsPerCoolingWatt = AirSwapsPerCoolingWatt;
	Out.FullAirflow = FullAirflow;
	Out.PotLiters = PotLiters;
	Out.SoilDryingKpa = SoilDryingKpa;
	Out.SoilDryingLeast = SoilDryingLeast;
	Out.SoilDryingMost = SoilDryingMost;
	Out.BudDryingKpa = BudDryingKpa;
	Out.StillAirDrying = StillAirDrying;
	Out.ProblemPressure = ProblemPressure;
	Out.ProblemSpeed = ProblemSpeed;
	Out.HardinessHelps = HardinessHelps;
	Out.StressHelps = StressHelps;
	Out.StartPh = StartPh;
	Out.PhLow = PhLow;
	Out.PhHigh = PhHigh;
	Out.PhLockoutSpan = PhLockoutSpan;
	Out.TapWaterPh = TapWaterPh;
	Out.GoodWaterPh = GoodWaterPh;
	Out.PhPerPot = PhPerPot;
	Out.PhDropPerFeed = PhDropPerFeed;
	Out.ResidueFadePerDay = ResidueFadePerDay;
	Out.ResidueTaint = ResidueTaint;
	Out.SoakedHarvestVersion = SoakedHarvestVersion;
	Out.SoakedHarvestMoldDays = SoakedHarvestMoldDays;
	Out.MoldSpread = MoldSpread;
	Out.PickOverLoss = PickOverLoss;
	Out.PickOverLeaves = PickOverLeaves;
	Out.JarDampActivity = JarDampActivity;
	Out.JarMoldPace = JarMoldPace;
	Out.BadBatchSafety = BadBatchSafety;
	return Out;
}

PlantSim::FProblemRule FGrowProblemRow::ToModel() const
{
	PlantSim::FProblemRule Out;
	Out.Version = Version;
	Out.Shape = static_cast<PlantSim::ESign>(ShapeSign);
	Out.bLiving = bLiving;
	Out.GrowthPerDay = GrowthPerDay;
	Out.FadePerDay = FadePerDay;
	Out.TempFromC = TempFromC;
	Out.TempFullC = TempFullC;
	Out.HumidityFrom = HumidityFrom;
	Out.HumidityFull = HumidityFull;
	Out.WetSoilFrom = WetSoilFrom;
	Out.WetSoilFull = WetSoilFull;
	Out.StillAirShare = StillAirShare;
	Out.NeedsBuds = NeedsBuds;
	Out.AlwaysAround = AlwaysAround;
	Out.Sheds = Sheds;
	Out.LingersDays = LingersDays;
	Out.SeenFrom = SeenFrom;
	Out.LoupeFrom = LoupeFrom;
	Out.GoneBelow = GoneBelow;
	Out.CareLoss = CareLoss;
	Out.BudLossPerDay = BudLossPerDay;
	Out.HarvestMoldDays = HarvestMoldDays;
	Out.HarvestCareLoss = HarvestCareLoss;
	return Out;
}

PlantSim::FRemedy FGrowRemedyRow::ToModel() const
{
	PlantSim::FRemedy Out;
	Out.Version = Version;
	Out.SpiderMites = SpiderMites;
	Out.FungusGnats = FungusGnats;
	Out.PowderyMildew = PowderyMildew;
	Out.BudRot = BudRot;
	Out.RootRot = RootRot;
	Out.WorksDays = WorksDays;
	Out.BudsLost = BudsLost;
	Out.Residue = Residue;
	Out.FixesPh = FixesPh;
	Out.CleansRoom = CleansRoom;
	return Out;
}
