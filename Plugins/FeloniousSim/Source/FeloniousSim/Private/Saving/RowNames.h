// Compares the names of data table rows the way Unreal does: capitals don't count.
//
// A save holds row names, such as "Lenny", and finds the rows again by them. The editor
// gives a row's name back as the table spells it, but a packaged game may give back
// other capitals, if Unreal met the same word spelled that way first. Comparing the
// letters exactly would then lose a regular from a save made in the other one.
//
// Plain C++ with no Unreal headers, so the automated tests can run it. Used by the saving code, and by
// Crafting/RecipeLearning.cpp for what a player knows, which a save brings back.

#pragma once

#include <algorithm>
#include <string>

namespace SaveSim
{
	inline bool SameRowName(const std::string& A, const std::string& B)
	{
		const auto Small = [](char Letter) { return Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter; };
		return A.size() == B.size()
			&& std::equal(A.begin(), A.end(), B.begin(), [Small](char Left, char Right) { return Small(Left) == Small(Right); });
	}
}
