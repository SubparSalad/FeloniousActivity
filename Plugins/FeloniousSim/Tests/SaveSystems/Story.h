// The story on the save lists: its structs, an example and a script (section 80).

#pragma once

#include "SaveCoverageLists.h"
#include "SavePlays.h"
#include "Saving/StorySaveSections.h"
#include "Story/ScenePlayer.h"

#include <string>
#include <vector>

SAVE_FIELDS(StorySim::FRunningScene, Id, Row, bAwaitingAnswer, Then)
SAVE_FIELDS(StorySim::FStoryState, Played, Flags, Running, Told, ToldDay, ScenesStarted)

namespace SimTest::SaveSystem
{
	struct Story
	{
		using FSave = StorySim::FStoryState;
		static constexpr const char* Name = "story"; // its ranges: Fixtures/SaveRanges/story.txt
		static constexpr std::uint16_t Kind = SaveSim::Section::Story;
		static constexpr const char* Key = "";

		static FSave Example()
		{
			return { { "Tut_MoveIn", "Doreen_Door", "Plumber_Front", "Pruitt_Welcome" }, { "Story.Tutorial.Started", "Story.Doreen.Friendly" },
				{ { 2, "Doreen_Door_03", true, {} }, { 3, "Plumber_Front_01", false, { "Pruitt_Welcome" } } },
				{ "Lenny_Personal_01", "Lenny_PersonalRare_02" }, 6, 3 };
		}

		static FSave Start() { return {}; }

		// Twelve made-up scenes of three lines, the second of them a question, three to an event.
		static const StorySim::FSceneBook& Book()
		{
			static const StorySim::FSceneBook Made = []
			{
				std::vector<StorySim::FSceneLine> Lines;
				for (int Scene = 0; Scene < 12; ++Scene)
				{
					const std::string Of = "Scene" + std::to_string(Scene);
					StorySim::FSceneLine First;
					First.Row = Of + "_1";
					First.Scene = Of;
					First.Next = Of + "_2";
					First.StartsOn = "Event" + std::to_string(Scene / 3);
					First.OnlyIf = Scene % 4 == 3 ? "Flag" + std::to_string(Scene - 2) : "";
					First.Event = "Flag" + std::to_string(Scene);
					StorySim::FSceneLine Question = First;
					Question.Row = Of + "_2";
					Question.Next = Question.StartsOn = Question.OnlyIf = Question.Event = "";
					Question.Choices = { StorySim::FSceneChoice{ "Yes", Of + "_3" }, StorySim::FSceneChoice{ "No", "" }, StorySim::FSceneChoice{} };
					StorySim::FSceneLine Last = Question;
					Last.Row = Of + "_3";
					Last.Choices = {};
					Lines.insert(Lines.end(), { First, Question, Last });
				}
				return StorySim::FSceneBook(Lines, 1);
			}();
			return Made;
		}

		// Something happens, a line plays or gets its answer, or a regular says something.
		static void Step(FSave& Save, int Number, std::string& Log)
		{
			FScriptDice Dice(Number);
			const int What = Dice.Below(8);
			if (What == 0)
			{
				Log += "event " + std::to_string(Book().OnEvent(Save, "Event" + std::to_string(Dice.Below(4)), 1 + Number / 20)) + ";";
			}
			else if (What == 1 && Save.ToldDay != 1 + Number / 20)
			{
				Save.ToldDay = 1 + Number / 20;
				Save.Told.push_back("Personal_" + std::to_string(Save.Told.size()));
				Log += "told;";
			}
			else if (!Save.Running.empty())
			{
				const int Id = Save.Running[static_cast<std::size_t>(Dice.Below(static_cast<int>(Save.Running.size())))].Id;
				const StorySim::FSceneLine* Line = Book().Step(Save, Id);
				if (Line != nullptr)
				{
					Log += Line->Row + ";";
				}
				else
				{
					const StorySim::FSceneLine* Asked = Book().Peek(Save, Id);
					Log += Asked != nullptr && Book().Choose(Save, Id, Asked->Row, Dice.Below(2)) ? "answered;" : "nothing;";
				}
			}
		}

		static SaveSim::FSection Write(const FSave& In) { return SaveSim::WriteStory(In); }
		static bool Read(const SaveSim::FSection& Saved, FSave& Out, std::string& Problem) { return SaveSim::ReadStory(Saved, Out, Problem); }
	};
}
