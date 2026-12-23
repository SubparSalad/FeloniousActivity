// The debug room's grow shortcut has to reach ripe for every strain, whatever the tables say.

#include "Debug/DebugGrower.h"
#include "PlantData.h"
#include "TestFramework.h"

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
		}
	}
}
