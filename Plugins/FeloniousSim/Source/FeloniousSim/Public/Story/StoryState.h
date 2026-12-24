// What the story remembers about one run: which scripted scenes have started and where each one
// is, the flags their lines have set, and what each regular has already told you. The scene
// player (Story/ScenePlayer.h) and the line picker (Story/LinePicker.h) change it, and the save
// keeps it (Saving/StorySaveSections.h). Everything in it is by row name, so it lasts through a
// change to the tables. Plain C++ with no Unreal headers.

#pragma once

#include <string>
#include <vector>

namespace StorySim
{
	// One conversation that has started and not finished: a text thread, somebody at the door.
	// Several can be open at once, such as a text still waiting for an answer while there is a knock.
	struct FRunningScene
	{
		int Id = 0;                    // how the game names it to the player, never used again in a run
		std::string Row;               // the DT_StoryScenes row to play next, or the one waiting for an answer
		bool bAwaitingAnswer = false;  // Row has been shown and its choices are on screen
		std::vector<std::string> Then; // scenes that started at the same moment, which play after this one
	};

	struct FStoryState
	{
		std::vector<std::string> Played;    // scenes that have started, which never start again
		std::vector<std::string> Flags;     // events the scenes' lines have sent, such as Story.Doreen.Friendly
		std::vector<FRunningScene> Running;
		std::vector<std::string> Told;      // the DT_Barks Personal and PersonalRare_ rows already said
		int ToldDay = 0;                    // the last day somebody told one, 0 for never
		int ScenesStarted = 0;              // the number of the newest conversation
	};
}
