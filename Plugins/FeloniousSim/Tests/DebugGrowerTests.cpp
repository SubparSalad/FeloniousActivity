// The debug room's grow shortcut has to reach ripe for every strain, whatever the tables say.

#include "Debug/DebugGrower.h"
#include "PlantData.h"
#include "TestFramework.h"

#include <cmath>
#include <cstdlib>
#include <string>

using namespace PlantSim;

namespace
{
	const SimTest::FPlantData& Data()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		static const SimTest::FPlantData Loaded = SimTest::LoadPlantData(std::string(Root ? Root : ".") + "/Data/Growing");
		return Loaded;
	}
}

SIM_TEST("the debug room's grow shortcut takes every strain to ripe, healthy, under every rules row")
{
	for (const std::string& RulesName : Data().RulesOrder)
	{
		const FRules& Rules = Data().RulesRow(RulesName);
		for (const std::string& StrainName : Data().StrainOrder)
		{
			FPlant Plant = NewPlant(Rules);
			GrowToRipe(Plant, Data().Strain(StrainName), Rules, 24 * 200);
			EXPECT_TRUE(Plant.Stage == EStage::Ripe, StrainName + " on " + RulesName + " reached ripe");
			EXPECT_GT(Plant.Health, 0.9f, StrainName + " on " + RulesName + " health");
			EXPECT_TRUE(Plant.NightTrouble == 0.f && !Plant.bMaleFlowers, StrainName + " on " + RulesName + " had no broken night on the way");
		}
	}
}

SIM_TEST("the debug room's flower shortcut stops the hour a plant starts flowering, ready for its nights to be broken")
{
	for (const std::string& RulesName : Data().RulesOrder)
	{
		const FRules& Rules = Data().RulesRow(RulesName);
		for (const std::string& StrainName : Data().StrainOrder)
		{
			const FStrain& Strain = Data().Strain(StrainName);
			const std::string What = StrainName + " on " + RulesName;
			FPlant Plant = NewPlant(Rules);
			GrowToStage(Plant, Strain, Rules, 24 * 200, EStage::Flowering);
			EXPECT_TRUE(Plant.Stage == EStage::Flowering, What + " is flowering");
			EXPECT_LE(Plant.FlowerProgress, 0.05f, What + " has only just started");
			const FPlant Before = Plant;
			EXPECT_NEAR(GrowToStage(Plant, Strain, Rules, 24 * 200, EStage::Flowering), 0, 0, What + " isn't grown any further by asking again");

			// What fa.Nights does: one broken night after another until the male flowers show.
			const float Gain = BrokenNightGain(Strain, Rules);
			int Nights = 0;
			while (Gain > 0.f && !Plant.bMaleFlowers && Nights < 40)
			{
				NightPassed(Plant, Strain, Rules, true);
				++Nights;
			}
			if (Gain > 0.f)
			{
				EXPECT_TRUE(Plant.bMaleFlowers && Nights == static_cast<int>(std::ceil(1.f / Gain - 1e-4f)), What + " grows male flowers after its number of broken nights");
				EXPECT_TRUE(PickMaleFlowers(Plant) && !Plant.bMaleFlowers, What + " can have them picked off");
			}
			else
			{
				EXPECT_TRUE(NightPassed(Plant, Strain, Rules, true) == Event::None && Plant.NightTrouble == Before.NightTrouble,
					What + " has no nights to break: an autoflower, or a row with the rule off");
			}
		}
	}
}
