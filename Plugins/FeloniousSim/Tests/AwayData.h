// Reads DT_AwayRules for the tests, the same file Unreal will import. The row is loaded
// switched on: the game only switches it on at its Release, on an always-on server.

#pragma once

#include "EconomyData.h" // the table reader
#include "PlantData.h"

#include "Away/AwayModel.h"
#include "Away/AwayModelColumns.h"

#include <iterator>
#include <string>
#include <vector>

namespace SimTest
{
	struct FAwayDataLoad
	{
		AwaySim::FRules Rules;
		std::string Release;
		std::vector<std::string> Problems;
	};

	inline FAwayDataLoad LoadAwayData(const std::string& DataFolder, const std::string& RowName = "CommunityServer")
	{
		FAwayDataLoad Load;
		std::vector<std::string>& Problems = Load.Problems;
		const FTableReader Table = OpenTable(DataFolder, "Away/DT_AwayRules.csv", Problems);
		CheckHeader(Table.Table, { std::begin(AwaySim::RulesTextColumns), std::end(AwaySim::RulesTextColumns) },
			AwaySim::RulesNumberColumns, Table.FileName, Problems);
		bool bFound = false;
		for (const std::vector<std::string>& Row : Table.Table.Rows)
		{
			if (Row[0] == RowName)
			{
				bFound = true;
				Load.Rules.bEnabled = true;
				Load.Release = Table.Text(Row, "Release");
				ReadNumbers(Table.Table, Row, AwaySim::RulesNumberColumns, Load.Rules, Table.FileName + " row " + RowName, Problems);
			}
		}
		if (!bFound)
		{
			Problems.push_back(Table.FileName + " has no row " + RowName);
			return Load;
		}
		AwaySim::ValidateData(Load.Rules, [&Problems](const char* Column, const char* Problem)
		{
			Problems.push_back(std::string("DT_AwayRules' ") + Column + " " + Problem);
		});
		return Load;
	}
}
