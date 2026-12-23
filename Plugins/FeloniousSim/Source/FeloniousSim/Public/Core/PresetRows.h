// Which rows of the data tables a preset plays. A preset is a row of DT_GameRules: it plays
// every row at or below its DemoVersion, and also the rows of the slices it lists, whatever
// their version. A slice is how one later piece comes in alone (the grower's cut takes the
// loupe, a version 4 row, without version 2's hallway).
// Plain C++: the models, the data loaders, the tests and the browser game all ask this.

#pragma once

#include <string_view>

namespace PresetRows
{
	// Is Name one of the slices in List? A list is written "GrowersCut" or "GrowersCut + Another".
	// An empty name is in no list.
	inline bool Lists(std::string_view List, std::string_view Name)
	{
		while (!Name.empty() && !List.empty())
		{
			const size_t Plus = List.find('+');
			std::string_view One = List.substr(0, Plus);
			while (!One.empty() && One.front() == ' ')
			{
				One.remove_prefix(1);
			}
			while (!One.empty() && One.back() == ' ')
			{
				One.remove_suffix(1);
			}
			if (One == Name)
			{
				return true;
			}
			List = Plus == std::string_view::npos ? std::string_view() : List.substr(Plus + 1);
		}
		return false;
	}

	// A row of a table that has no Slice column.
	inline bool InPlay(int RowVersion, int DemoVersion)
	{
		return RowVersion <= DemoVersion;
	}

	// A row with a Slice column, against the preset's version and its list of slices.
	inline bool InPlay(int RowVersion, std::string_view RowSlice, int DemoVersion, std::string_view Slices)
	{
		return InPlay(RowVersion, DemoVersion) || Lists(Slices, RowSlice);
	}
}
