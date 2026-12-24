// The story in the save: section 80, one per save (docs/proposals/save-plan.md).
//
//   1  Played, once for each scene that has started
//   2  Flag, once for each event a scene's line has sent
//   3  Running, once for each conversation not finished:
//        1  Id
//        2  Row             the DT_StoryScenes row to play next, or waiting for an answer
//        3  bAwaitingAnswer
//        4  Then, once for each scene waiting behind it
//   4  Told, once for each Personal or PersonalRare_ line of DT_Barks already said
//   5  ToldDay
//   6  ScenesStarted       always written
//
// The numbers are written into save files: never change or reuse one.
//
// Everything is by row or scene name. A name the tables no longer have is kept: the scene player
// passes over it (Story/ScenePlayer.h). A run without this section loads as one where no scene
// has played and nobody has told you anything.
//
// The rules every section follows are at the top of SaveSections.h.
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Story/StoryState.h"

#include <cstdint>
#include <string>

namespace SaveSim
{
	inline constexpr std::uint16_t StoryVersion = 1;

	FSection WriteStory(const StorySim::FStoryState& Story);

	// False, with a message for the player in OutProblem, if the section is damaged or was
	// saved by a newer version of the game; Out is left as it was.
	bool ReadStory(const FSection& Section, StorySim::FStoryState& Out, std::string& OutProblem);
}
