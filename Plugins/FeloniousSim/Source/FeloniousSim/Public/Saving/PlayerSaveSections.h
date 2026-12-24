// The player part of the save: section 50, one player's own state, keyed by the
// player's save id. In co-op each player has their own section inside the host's
// run, so skills never travel between runs (docs/design/progression.md, docs/multiplayer.md).
//
// It holds the player's skills (SkillModel.h), whole:
//   - each skill by its DT_Skills row name, never by position: its practice (the
//     exact bits), the lessons taken and the last day it was practiced;
//   - the in-game day today's repeat counts belong to;
//   - today's repeat counts, only the ones above 0, each by its DT_SkillXp row name.
//
// And the recipes they learned while playing (RecipeLearning.h), in the order they learned
// them, by DT_Recipes row name, with the lesson and the minute. Recipes everybody knows from
// the start come from the table and aren't in the save. With none learned nothing is added,
// so a save from before there were any reads and writes the same bytes as ever.
//
// And their Nerve (NerveModel.h), whole: what a scare left that lasts, the fresh jolt and
// its minute. A calm player adds nothing, and a save without it reads as calm.
//
// And their recipe notebook (RecipeNotebook.h), one note for each recipe they made, by
// DT_Recipes row name. An empty one adds nothing either.
//
// The curve, the self-taught cap, what each source is worth and what each level
// gives are tuning numbers: they come from the data tables when the game loads,
// never from the save. So a balance patch to DT_SkillRules reaches old saves, and
// reordering or adding rows in DT_SkillXp keeps today's counts right.
//
// With skills switched off (SkillXpScale 0, every demo preset before version 4)
// nothing changes a player's skills, so the game may leave this section out. A
// missing section loads as a player with untouched skills, SkillSim::FSkills().
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Crafting/RecipeLearning.h"
#include "Crafting/RecipeNotebook.h"
#include "Nerve/NerveModel.h"
#include "Progression/SkillModel.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveStore.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t PlayerVersion = 1;

	// The one player of a solo run. In co-op the save subsystem keys each player by
	// their own save id instead.
	inline constexpr const char* SoloPlayerSaveKey = "Player1";

	struct FPlayerSave
	{
		SkillSim::FSkills Skills;        // the skill model's whole state
		CraftSim::FKnownRecipes Recipes; // what they learned from the room and from people
		NerveSim::FNerve Nerve;          // how rattled they are
		CraftSim::FNotebook Notebook;    // what they wrote down about each recipe they made
	};

	// Skills: the data the skill model plays by. Only its DT_SkillXp row names are
	// read, to name today's repeat counts. A count whose row isn't in Skills.Sources
	// has no name to be saved by, and is left out.
	FSection WritePlayer(const FPlayerSave& Player, const SkillSim::FData& Skills);

	// False, with a message for the player in OutProblem, if the section is damaged or
	// was saved by a newer version of the game; Out is left as it was.
	// What a newer data table changes, on purpose:
	//   - a skill whose name the game no longer knows is left out;
	//   - a repeat count whose DT_SkillXp row is gone is left out, so that source
	//     counts from full again today. Every count is cleared the next day anyway.
	// A skill or count the section doesn't hold reads as untouched. A learned recipe is
	// kept even when its row is gone, so a later version that brings it back finds it known.
	bool ReadPlayer(const FSection& Section, const SkillSim::FData& Skills, FPlayerSave& Out, std::string& OutProblem);

	// The skill model on its own, for any section that holds one.
	void WriteSkillsModel(FFieldWriter& Out, const SkillSim::FSkills& Skills, const SkillSim::FData& Data);
	bool ReadSkillsModel(const FFieldReader& In, const SkillSim::FData& Data, SkillSim::FSkills& Out, std::string& OutProblem);
}
