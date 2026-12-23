// The front businesses in the save: section 66, what is going on in each shop a player runs, such
// as its machines, its name around town, the soap in the back and when the investigator comes
// (Fronts/FrontModel.h). One beside each player's bank (section 34), which has the books and what
// the seller is still owed: a shop knows its front by its place in that list. The first front is
// in stage 3 of the roadmap; until then the game leaves this section out, and a missing section
// loads as no shop at all (FrontSim::NewFronts). The bank's fronts then go on as books alone.
//
// Faults, finds, news, questions and upgrades are saved by their row names in Data/Fronts. A fault
// whose row is gone is fixed, a question is not asked, and news that is gone is an ordinary week.
// Prices, customers and how fast talk goes round are tuning numbers: they come from the tables.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Fronts/FrontModel.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	inline constexpr std::uint16_t FrontsVersion = 1;

	// The row names of the tables, each in the order of its list in FrontSim::FData.
	struct FFrontNames
	{
		std::vector<std::string> Faults;    // DT_FrontFaults
		std::vector<std::string> Finds;     // DT_FrontFinds
		std::vector<std::string> News;      // DT_FrontWeeks
		std::vector<std::string> Questions; // DT_FrontQuestions
		std::vector<std::string> Upgrades;  // DT_FrontUpgrades
	};

	FSection WriteFronts(const FrontSim::FFronts& Fronts, const FFrontNames& Names);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadFronts(const FSection& Section, const FFrontNames& Names, FrontSim::FFronts& Out, std::string& OutProblem);
}
