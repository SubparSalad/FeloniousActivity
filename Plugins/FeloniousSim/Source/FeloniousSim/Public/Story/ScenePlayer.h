// Plays the scripted conversations of DT_StoryScenes (Data/Story), in plain C++. The rules are
// in Data/Story/README.md, "How scenes play".
//
// The game tells the book what happens (OnEvent) or starts a scene by name (Start). Each
// conversation that is open is in Story.Running, with its number: the game asks each for its
// lines one at a time (Step), at whatever pace the phone or the door wants, and hands back the
// player's answer (Choose). Look through Story.Running after a Step too: a question on the phone
// lets the scenes waiting behind it go on as a conversation of their own. A line
// comes back as its row: the game shows the words through Format Text, sends the row's Event to
// the shared event list like any other event (which brings it back to OnEvent), and does what
// the event asks. A scene never moves money or product itself.
//
// Not decided here, because another system knows better: whether it's a good moment (an ending
// stops everything else), how long to wait between lines, and offering a declined question again
// on a later day (Denise_Offer and Denise_Job).
//
// What has happened is kept in an FStoryState, which the save keeps. Write its section in the
// same save action as whatever a line's event changed (rule 7 in Saving.md), so that a game
// closed in between can't lose the event. No Unreal headers.

#pragma once

#include "Story/StoryState.h"

#include <array>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace StorySim
{
	inline constexpr int ChoiceCount = 3;

	// One answer a line offers. No Text means there is no such answer.
	struct FSceneChoice
	{
		std::string Text;
		std::string Next; // the row that follows, or empty: the scene ends
	};

	// One row of DT_StoryScenes.
	struct FSceneLine
	{
		std::string Row;
		std::string Scene;
		std::string Channel; // Text, Door, Note and so on
		std::string Speaker; // DT_Characters row
		std::string Text;    // the English words, with {Tokens}
		std::string Next;
		std::array<FSceneChoice, ChoiceCount> Choices;
		std::string Event;
		int Day = 0;          // on a scene's first row: the earliest day it starts, 0 for any
		std::string StartsOn; // on a scene's first row
		std::string OnlyIf;   // on a scene's first row
		int Version = 1;

		bool HasChoices() const;
	};

	// Whether something another system knows is true right now, such as Cash.Enough.Rent,
	// Room.Grow.Visible or Feature.Drying. Not asked about flags the scenes set themselves.
	using FHasFlag = std::function<bool(const std::string&)>;

	class FSceneBook
	{
	public:
		FSceneBook() = default;

		// Keeps the rows the preset plays (DT_GameRules' DemoVersion). NotOnEvents are scenes no
		// event starts: those DT_HallVisits' Plays column names, which their visit starts by name,
		// and any this run leaves out, such as MoveUp_HintPlumber when there is no last day.
		FSceneBook(const std::vector<FSceneLine>& All, int DemoVersion, std::vector<std::string> NotOnEvents = {});

		const FSceneLine* Find(std::string_view Row) const;
		const FSceneLine* FirstOf(std::string_view Scene) const;

		// Whether Start would play it: the preset has it, it hasn't played and its OnlyIf holds.
		bool CanStart(const FStoryState& Story, std::string_view Scene, const FHasFlag& HasFlag = {}) const;

		// For a prop or a visit that starts a scene by name. Returns the conversation's number, or 0.
		int Start(FStoryState& Story, std::string_view Scene, const FHasFlag& HasFlag = {}) const;

		// Nobody opened to a visit that won't try again: its scene is gone.
		void Miss(FStoryState& Story, std::string_view Scene) const;

		// Something happened. Starts every scene waiting for this event on this day, as one
		// conversation that plays them in the table's order. Returns its number, or 0 for none.
		int OnEvent(FStoryState& Story, std::string_view Event, int Day, const FHasFlag& HasFlag = {}) const;

		// The line that plays next, or the one waiting for an answer. Null when the conversation is over.
		const FSceneLine* Peek(const FStoryState& Story, int Conversation) const;

		// Plays the next line and returns it. Null when the conversation is over, or waits for an answer.
		const FSceneLine* Step(FStoryState& Story, int Conversation) const;

		// The player's answer, 0 to 2, to the question they were looking at, by its row: a tap that
		// arrives after the conversation has moved on (another player was faster) counts for nothing.
		// False, with nothing changed, when that row isn't waiting or has no such answer.
		bool Choose(FStoryState& Story, int Conversation, std::string_view Row, int Choice) const;

	private:
		int Open(FStoryState& Story, const std::vector<const FSceneLine*>& Firsts) const;
		// Moves on to NextRow; when there is none, to the next scene waiting. False when nothing is left.
		bool MoveOn(FRunningScene& Running, const std::string& NextRow) const;

		std::vector<FSceneLine> Lines;
		std::vector<std::string> Held; // NotOnEvents
	};
}
