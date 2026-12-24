// The heat part of the save: section 40, the heat around one home (HeatModel.h).
//
// It holds the heat model's whole state, so a reload gives back exactly the same
// heat, the same "what gave you away" list and the same patrols and knocks:
//   - every heat mark, with its event by name, how much heat it added and when;
//   - the random stream, so loading can't re-roll a patrol or a knock;
//   - which once-only warnings have happened, the highest level reached and the last
//     hour's, by DT_HeatLevels row name;
//   - today's log and the heat each event ever added (the case file), by event name;
//   - when the announced inspection comes, on the save's clock (0 for none).
//
// Heat amounts per event, fade times and level thresholds are tuning numbers: they
// come from the data tables when the game loads, never from the save. So a balance
// patch to DT_HeatEvents changes how fast old marks fade, and reordering or adding
// rows in DT_HeatLevels keeps old saves right.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Heat/HeatModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SaveSim
{
	// Still 1, although today's StartHeat and Added have run from midnight since 23 December
	// 2026 and ran from the wake-up hour before that: no game had saved heat yet, only tests
	// and tools. Once a game does, a change like that raises this number (Saving.md, rule 6).
	inline constexpr std::uint16_t HeatVersion = 1;

	// The home in the one-room demo. A later stage with more homes gives each its own key.
	inline constexpr const char* DemoHomeSaveKey = "Home";

	struct FHeatSave
	{
		std::string RulesRow;  // DT_HeatRules row this home plays by, normally "Demo"
		HeatSim::FHeat Heat;   // the heat model's whole state
	};

	// What a save without section 40 holds, and what to start from when the section is
	// refused: no marks yet, at the clock the save holds (Now). A plain two-argument
	// NewHeat won't do, because that one is on day 1.
	HeatSim::FHeat HeatWhenMissing(const HeatSim::FData& Data, std::uint64_t Seed, std::int64_t Now);

	// LevelNames: the DT_HeatLevels row names in the order of FData::Levels, as
	// BuildHeatData gives them. They must name every level the model uses.
	FSection WriteHeat(const FHeatSave& Home, const std::vector<std::string>& LevelNames);

	// False, with a message for the player in OutProblem, if the section is damaged or
	// was saved by a newer version of the game; Out is left as it was.
	// What a newer data table changes, on purpose:
	//   - a mark, today's heat or case-file entry whose event the game no longer has is
	//     left out, since nothing can fade or show it;
	//   - a once-only warning or highest level whose DT_HeatLevels row is gone is
	//     forgotten: the warning can come again, and the highest level rises again from
	//     the next hour's heat. The last hour's level is then worked out from the heat.
	bool ReadHeat(const FSection& Section, const std::vector<std::string>& LevelNames, FHeatSave& Out, std::string& OutProblem);

	// The heat model on its own, for any section that holds one.
	void WriteHeatModel(FFieldWriter& Out, const HeatSim::FHeat& Heat, const std::vector<std::string>& LevelNames);
	bool ReadHeatModel(const FFieldReader& In, const std::vector<std::string>& LevelNames, HeatSim::FHeat& Out, std::string& OutProblem);
}
