// Plays the scripted conversations of DT_StoryScenes (Data/Story), in plain C++. The rules are
// in Data/Story/README.md, "How scenes play".
//
// The game tells the book what happens (OnEvent) or starts a scene by name (Start), and gets back
// a conversation's number. It then asks for that conversation's lines one at a time (Step), at
// whatever pace the phone or the door wants, and hands back the player's answer (Choose). A line
// comes back as its row: the game shows the words through Format Text, sends the row's Event to
// the shared event list like any other event (which brings it back to OnEvent), and does what
// the event asks. A scene never moves money or product itself.
//
// Not decided here, because another system knows better: whether it's a good moment (an ending
// stops everything else), and offering a declined question again on a later day
// (Denise_Offer and Denise_Job).
//
// What has happened is kept in an FStoryState, which the save keeps. No Unreal headers.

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

		// Keeps the rows the preset plays (DT_GameRules' DemoVersion). VisitScenes are the scenes
		// DT_HallVisits' Plays column names: the visit starts them by name, never an event.
		FSceneBook(const std::vector<FSceneLine>& All, int DemoVersion, std::vector<std::string> VisitScenes = {});

		const FSceneLine* Find(std::string_view Row) const;
		const FSceneLine* FirstOf(std::string_view Scene) const;

		// Whether Start would play it: the preset has it, it hasn't played and its OnlyIf holds.
		bool CanStart(const FStoryState& Story, std::string_view Scene, const FHasFlag& HasFlag = {}) const;

		// For a prop or a visit that starts a scene by name. Returns the conversation's number, or 0.
		int Start(FStoryState& Story, std::string_view Scene, const FHasFlag& HasFlag = {}) const;

		// Something happened. Starts every scene waiting for this event on this day, as one
		// conversation that plays them in the table's order. Returns its number, or 0 for none.
		int OnEvent(FStoryState& Story, std::string_view Event, int Day, const FHasFlag& HasFlag = {}) const;

		// The line that plays next, or the one waiting for an answer. Null when the conversation is over.
		const FSceneLine* Peek(const FStoryState& Story, int Conversation) const;

		// Plays the next line and returns it. Null when the conversation is over, or waits for an answer.
		const FSceneLine* Step(FStoryState& Story, int Conversation) const;

		// The player's answer, 0 to 2, to the line Step last returned. False, with nothing changed,
		// when that conversation isn't waiting or has no such answer.
		bool Choose(FStoryState& Story, int Conversation, int Choice) const;

	private:
		int Open(FStoryState& Story, const std::vector<const FSceneLine*>& Firsts) const;
		// Moves on to NextRow; when there is none, to the next scene waiting. False when nothing is left.
		bool MoveOn(FRunningScene& Running, const std::string& NextRow) const;

		std::vector<FSceneLine> Lines;
		std::vector<std::string> Visits;
	};
}
