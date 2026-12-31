// DT_Barks.csv as the line picker reads it (Story/LinePicker.h), for the tests that need the
// words that ship.

#pragma once

#include "PlantData.h"

#include "Story/LinePicker.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace SimTest
{
	inline std::vector<StorySim::FLine> ShippedLines()
	{
		const char* Root = std::getenv("SIM_REPO_ROOT");
		const FCsvTable Table = ReadCsv(std::string(Root ? Root : ".") + "/Data/Story/DT_Barks.csv");
		std::vector<StorySim::FLine> Lines;
		const int Name = ColumnIndex(Table, "Name");
		const int Speaker = ColumnIndex(Table, "Speaker");
		const int Situation = ColumnIndex(Table, "Situation");
		const int Channel = ColumnIndex(Table, "Channel");
		const int Text = ColumnIndex(Table, "Line");
		const int Version = ColumnIndex(Table, "Version");
		const int Slice = ColumnIndex(Table, "Slice");
		if (std::min({ Name, Speaker, Situation, Channel, Text, Version, Slice }) < 0)
		{
			return Lines;
		}
		const auto Cell = [](const std::vector<std::string>& Cells, int Index)
		{
			return static_cast<std::size_t>(Index) < Cells.size() ? Cells[static_cast<std::size_t>(Index)] : std::string();
		};
		for (const std::vector<std::string>& Cells : Table.Rows)
		{
			Lines.push_back({ Cell(Cells, Name), Cell(Cells, Speaker), Cell(Cells, Situation), Cell(Cells, Channel), Cell(Cells, Text),
				std::atoi(Cell(Cells, Version).c_str()), Cell(Cells, Slice) });
		}
		return Lines;
	}
}
