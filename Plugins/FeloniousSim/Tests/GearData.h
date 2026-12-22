// Reads Data/Growing/DT_GearWear.csv for the tests, the same file Unreal imports. Its
// columns are checked against GearModelColumns.h, so a typo in a header fails the tests
// instead of quietly becoming a zero in the game.

#pragma once

#include "EconomyData.h"
#include "PlantData.h"

#include "Gear/GearModel.h"
#include "Gear/GearModelColumns.h"

#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	struct FGearData
	{
		std::map<std::string, GearSim::FWear> Wear; // by DT_Equipment row
		std::vector<std::string> Problems;

		// What a row means in a demo version, the way the game asks for it: a missing row never wears.
		GearSim::FWear In(const std::string& Equipment, int DemoVersion) const
		{
			const auto Found = Wear.find(Equipment);
			return GearSim::WearInVersion(Found != Wear.end() ? Found->second : GearSim::FWear{}, DemoVersion);
		}
	};

	inline FGearData LoadGearData(const std::string& DataFolder)
	{
		FGearData Data;
		const FTableReader Table = OpenTable(DataFolder, "Growing/DT_GearWear.csv", Data.Problems);
		CheckHeader(Table.Table, std::vector<std::string>(std::begin(GearSim::WearTextColumns), std::end(GearSim::WearTextColumns)),
			GearSim::WearNumberColumns, Table.FileName, Data.Problems);
		for (const std::vector<std::string>& Row : Table.Table.Rows)
		{
			const std::string Where = Table.FileName + " row " + Row[0];
			const auto Word = [&](const char* Column, const char* const* Names, int Count)
			{
				const std::string Cell = Table.Text(Row, Column);
				for (int Index = 0; Index < Count; ++Index)
				{
					if (Cell == Names[Index])
					{
						return Index;
					}
				}
				Data.Problems.push_back(Where + ": " + Column + " '" + Cell + "' isn't one the gear model knows");
				return 0;
			};
			GearSim::FWear Entry;
			Entry.Version = Table.Whole(Row, "Version");
			Entry.WearsBy = static_cast<GearSim::EWearsBy>(Word("WearsBy", GearSim::WearsByNames, static_cast<int>(GearSim::EWearsBy::Count)));
			Entry.Fails = static_cast<GearSim::EFails>(Word("Fails", GearSim::FailsNames, static_cast<int>(GearSim::EFails::Count)));
			ReadNumbers(Table.Table, Row, GearSim::WearNumberColumns, Entry, Where, Data.Problems);
			GearSim::ValidateWear(Entry, [&Data, &Where](const char* Column, const char* Problem)
			{
				Data.Problems.push_back(Where + ": " + Column + " " + Problem);
			});
			Data.Wear[Row[0]] = Entry;
		}
		return Data;
	}
}
