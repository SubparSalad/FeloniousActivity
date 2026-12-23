// Reads the Default row of Data/Core/DT_RunCard.csv for the tests.

#pragma once

#include "CraftData.h"
#include "TestFramework.h"

#include "Progression/RunEnd.h"

#include <string>
#include <vector>

namespace SimTest
{
	inline RunEndSim::FRunCardRules LoadRunCardRules(const std::string& DataDir)
	{
		std::vector<std::string> Problems;
		const FTextRows Rows = ReadTextRows(DataDir + "/Core/DT_RunCard.csv", Problems);
		for (const std::string& Problem : Problems)
		{
			EXPECT_TRUE(false, Problem);
		}
		RunEndSim::FRunCardRules Out;
		Out.GoodBudScore = FCraftData::Number(Rows, "Default", "GoodBudScore");
		Out.EarnedUSD = static_cast<double>(FCraftData::Number(Rows, "Default", "EarnedUSD"));
		EXPECT_TRUE(Out.GoodBudScore > 0.f && Out.EarnedUSD > 0.0, "DT_RunCard's Default row has both thresholds");
		return Out;
	}
}
