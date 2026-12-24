// What the player keeps after getting caught or starting over, in plain C++: the
// percentages of DT_CaughtCarryover (docs/design/progression.md, "Getting caught feeds
// the climb"). Skills and the secure stash survive every arrest; a raid takes what
// it finds.
//
// Outcomes stack: a raid that ends in an arrest applies Raid, then Bail.
// This only does the sums. The systems that own the cash, the product and the
// rest take the difference away themselves, on the server. The full table works
// whether or not skills are switched on, because getting caught comes earlier
// (stage 2) than skills by doing.

#pragma once

#include "Progression/SkillModel.h"

#include <cstdint>
#include <string>
#include <vector>

namespace SkillSim
{
	// The rows of DT_CaughtCarryover, in order.
	enum class EHolding : std::uint8_t
	{
		Skills,
		Unlocks,
		Contacts,
		Regulars,
		Standing,
		DirtyCash,
		SecureStash,
		CleanMoney,
		Product,
		RoomsAndGear,
		Vehicles,
		Crew,
		Fronts,
		Turf,
		Record,
		OpenCases,
		Count
	};
	inline constexpr int HoldingCount = static_cast<int>(EHolding::Count);
	inline constexpr const char* HoldingNames[HoldingCount] = {
		"Skills", "Unlocks", "Contacts", "Regulars", "Standing", "DirtyCash", "SecureStash", "CleanMoney",
		"Product", "RoomsAndGear", "Vehicles", "Crew", "Fronts", "Turf", "Record", "OpenCases",
	};

	// The columns of DT_CaughtCarryover, in order.
	enum class EOutcome : std::uint8_t
	{
		Warning, // police warned you
		Raid,    // police searched your home
		Bail,    // arrested and out, with the case open
		Jail,    // a short sentence
		Prison,  // a long one (Update 3)
		NewName, // starting over in a new town after prison
		Season,  // the next community server season
		NextRun, // a brand-new run
		Count
	};
	inline constexpr int OutcomeCount = static_cast<int>(EOutcome::Count);
	inline constexpr const char* OutcomeNames[OutcomeCount] = {
		"Warning", "Raid", "Bail", "Jail", "Prison", "NewName", "Season", "NextRun",
	};

	struct FCarryover
	{
		float KeepPercent[HoldingCount][OutcomeCount] = {}; // 0 to 100
	};

	// The outcome with this name. The case file names what getting caught meant with the same
	// words (CaseSim::CaughtNames), so its answer goes straight in. Returns false, and leaves
	// Out alone, for "None" or any other word: then nothing is taken.
	bool FindOutcome(const char* Name, EOutcome& Out);

	// The share of a holding kept, from 0 to 1.
	float KeptShare(const FCarryover& Carryover, EHolding Holding, EOutcome Outcome);

	// What is left of an amount: cents of cash, or a count of regulars or crew, to the
	// nearest whole one. Never more than there was.
	std::int64_t Keep(const FCarryover& Carryover, EHolding Holding, EOutcome Outcome, std::int64_t Amount);

	// What is left of a player's skills. At 100 percent nothing changes at all; at 0 they start again.
	void ApplyOutcome(FSkills& Skills, const FCarryover& Carryover, EOutcome Outcome);

	// Mistakes in the table, in plain words: a percent out of range, or getting caught
	// taking a skill (#215) or the secure stash (#116). Empty when it is fine.
	std::vector<std::string> ValidateCarryover(const FCarryover& Carryover);
}
