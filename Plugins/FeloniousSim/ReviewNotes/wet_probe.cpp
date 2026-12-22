// Throwaway: how much heavier is a bag sealed from fresh-cut buds than from dry ones, with the real tables?
#include "CraftData.h"
#include "PlantData.h"
#include "Crafting/CraftModel.h"
#include "Growing/PlantModel.h"
#include <cstdio>
#include <cstdlib>
#include <string>

int main()
{
	const std::string Root = std::getenv("SIM_REPO_ROOT") ? std::getenv("SIM_REPO_ROOT") : ".";
	const SimTest::FPlantData Plants = SimTest::LoadPlantData(Root + "/Data/Growing");
	const SimTest::FCraftData Craft = SimTest::LoadCraftData(Root + "/Data");
	for (const char* RulesName : { "VersionOne", "Demo", "Standard" })
	{
		if (Plants.Rules.count(RulesName) == 0) { std::printf("%s: no plant rules row\n", RulesName); continue; }
		const PlantSim::FRules& Rules = Plants.RulesRow(RulesName);
		const PlantSim::FStrain& Strain = Plants.Strain("ShortNotice");
		const PlantSim::FLamp Lamp{ 0.35f, 40.f, 25.f };
		PlantSim::FPlant Plant = PlantSim::NewPlant(Rules);
		for (int Hour = 0; Hour < 24 * 200 && Plant.Stage != PlantSim::EStage::Ripe; ++Hour)
		{
			if (Plant.Water < 0.35f) { PlantSim::Water(Plant, Rules, 0.8f); }
			PlantSim::AdvanceGameHour(Plant, Strain, Rules, PlantSim::LightAtCanopy(Lamp, Hour % 24 < 18, Lamp.BestDistanceCm));
		}
		PlantSim::FBatch Batch;
		if (!PlantSim::Harvest(Plant, Strain, Rules, 0.8f, Batch)) { std::printf("%s: no harvest\n", RulesName); continue; }
		const PlantSim::FQuality Fresh = PlantSim::GradeBatch(Batch, Rules);
		std::printf("%s: wet %.3f dry %.3f sellable-max %.3f | fresh: %.1f g, grade %d, overall %.1f, ready %d\n", RulesName,
			static_cast<double>(Rules.WetMoisture), static_cast<double>(Rules.DryMoisture), static_cast<double>(Rules.SellableMaxMoisture),
			static_cast<double>(Fresh.WeightGrams), static_cast<int>(Fresh.Grade), static_cast<double>(Fresh.Overall), Fresh.bReadyToSell);
		// Seal an ounce from the fresh batch.
		PlantSim::FBatch Wet = Batch;
		CraftSim::FPan Pan;
		Pan.TrueGrams = 28.f;
		CraftSim::FBag Bag;
		const bool bSealed = CraftSim::SealBag(Pan, Wet, Rules, Craft.Recipe("Bag_Zip").Steps[0], 28.f, 0.1f, 20.f, Bag);
		std::printf("   sealing 28 g of fresh buds: sealed %d, bag %.1f g, grade %d, ready %d\n", bSealed, static_cast<double>(Bag.TrueGrams),
			static_cast<int>(Bag.Quality.Grade), Bag.Quality.bReadyToSell);
		// Dry it properly.
		PlantSim::FBatch Dry = Batch;
		for (int Hour = 0; Hour < 24 * 30 && !PlantSim::GradeBatch(Dry, Rules).bReadyToSell; ++Hour)
		{
			PlantSim::AdvanceBatchGameHour(Dry, Rules, 1.f);
		}
		const PlantSim::FQuality Dried = PlantSim::GradeBatch(Dry, Rules);
		std::printf("   dried: %.1f g, grade %d, overall %.1f, ready %d, moisture %.3f\n", static_cast<double>(Dried.WeightGrams), static_cast<int>(Dried.Grade),
			static_cast<double>(Dried.Overall), Dried.bReadyToSell, static_cast<double>(Dry.Moisture));
	}
	return 0;
}
