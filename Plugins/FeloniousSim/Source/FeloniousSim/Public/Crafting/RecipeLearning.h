// Which recipes a player knows, and how they learned them, in plain C++ (C14).
//
// Recipes are learned from the world and from people, never from a menu. Version one
// starts with two, trimming and bagging. The board that creaks teaches the floorboard
// stash (demo version 2), and the Plumber shows you smell-proof bags (version 4).
// Every way to learn a recipe is a row of Data/Crafting/DT_RecipeLearning.csv.
//
// How the game uses it, on the server:
//   1. LessonsInVersion once, when the tables load: the rows this build plays by.
//   2. An FKnownRecipes for each player, empty for a new one. Recipes known from the
//      start aren't in it: they come from the table, so a player whose save is from an
//      earlier version knows a new version's starting recipes too.
//   3. LearnFromEvent for every shared game event the player sets off. It returns what
//      they just learned, so the screen can say so.
//   4. Knows fills bKnowsRecipe in FCraftContext, and CheckCanCraft refuses the rest.
//
// A recipe somebody taught you is also something they know about you: see TaughtBy.
// Nothing here ever takes a recipe away. An arrest keeps them all, and a new run starts
// empty (the Unlocks row of DT_CaughtCarryover).
//
// Plain C++, no Unreal headers.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace CraftSim
{
	// How a recipe is learned: the LearnedFrom column of DT_RecipeLearning.
	enum class ELearnedFrom : std::uint8_t
	{
		Start,  // known from the first day of its version
		Room,   // something in the room shows you
		Person, // somebody teaches you
		Count
	};
	inline constexpr const char* LearnedFromNames[static_cast<int>(ELearnedFrom::Count)] = { "Start", "Room", "Person" };

	// One way to learn one recipe: a row of DT_RecipeLearning. An empty text is None in the table.
	struct FLesson
	{
		std::string Name;    // the row name
		int Version = 1;     // the first demo version it teaches in
		std::string Recipe;  // the DT_Recipes row it teaches
		ELearnedFrom From = ELearnedFrom::Start;
		std::string Event;   // the shared game event that teaches it; empty for Start
		std::string Teacher; // the DT_Contacts row; only for Person
	};
	using FLessons = std::vector<FLesson>;

	// A recipe a player learned while playing. The save keeps it as it is (PlayerSaveSections.h): both
	// names are row names, and what a player knows doesn't depend on the lesson's row still being there.
	struct FKnownRecipe
	{
		std::string Recipe;      // the DT_Recipes row
		std::string Lesson;      // the DT_RecipeLearning row that taught it
		std::int64_t Minute = 0; // in-game minutes since midnight at the start of day 1
	};

	// One player's learned recipes, in the order they learned them. Lives on the server.
	using FKnownRecipes = std::vector<FKnownRecipe>;

	// The rows a demo version plays by. A later version's row does nothing before it.
	FLessons LessonsInVersion(const FLessons& Rows, int DemoVersion);

	// Whether this player knows a recipe, by its DT_Recipes row name.
	bool Knows(const FKnownRecipes& Known, const FLessons& Lessons, const char* Recipe);

	// How and when this player learned a recipe while playing. Null for one they have known from the
	// start, and for one they don't know.
	const FKnownRecipe* HowLearned(const FKnownRecipes& Known, const char* Recipe);

	// A shared game event happened to this player. Teaches every recipe it has a lesson for that
	// they don't know yet, and returns those lessons. They point into Lessons.
	std::vector<const FLesson*> LearnFromEvent(FKnownRecipes& Known, const FLessons& Lessons, const char* Event, std::int64_t Minute);

	// The recipes this player learned from one person, by DT_Contacts row name: what that
	// person knows they can make.
	std::vector<std::string> TaughtBy(const FKnownRecipes& Known, const FLessons& Lessons, const char* Teacher);

	// Mistakes in the table, in plain words. Empty when it is fine.
	std::vector<std::string> ValidateLessons(const FLessons& Rows);
}
