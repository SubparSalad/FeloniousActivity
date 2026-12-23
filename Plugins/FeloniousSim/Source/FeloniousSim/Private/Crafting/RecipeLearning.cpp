// Which recipes a player knows, in plain C++. See RecipeLearning.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Crafting/RecipeLearning.h"

#include "Core/PresetRows.h"

#include "../Saving/RowNames.h"

namespace CraftSim
{
	namespace
	{
		// An empty name is None in the table, so it never matches.
		bool IsNamed(const std::string& Name, const char* Wanted)
		{
			return Wanted != nullptr && !Name.empty() && SaveSim::SameRowName(Name, Wanted);
		}

		const FLesson* FindLesson(const FLessons& Lessons, const std::string& Name)
		{
			for (const FLesson& Lesson : Lessons)
			{
				if (IsNamed(Lesson.Name, Name.c_str()))
				{
					return &Lesson;
				}
			}
			return nullptr;
		}
	}

	FLessons LessonsInVersion(const FLessons& Rows, int DemoVersion)
	{
		FLessons Lessons;
		for (const FLesson& Row : Rows)
		{
			if (PresetRows::InPlay(Row.Version, DemoVersion))
			{
				Lessons.push_back(Row);
			}
		}
		return Lessons;
	}

	bool Knows(const FKnownRecipes& Known, const FLessons& Lessons, const char* Recipe)
	{
		if (HowLearned(Known, Recipe) != nullptr)
		{
			return true;
		}
		for (const FLesson& Lesson : Lessons)
		{
			if (Lesson.From == ELearnedFrom::Start && IsNamed(Lesson.Recipe, Recipe))
			{
				return true;
			}
		}
		return false;
	}

	const FKnownRecipe* HowLearned(const FKnownRecipes& Known, const char* Recipe)
	{
		for (const FKnownRecipe& One : Known)
		{
			if (IsNamed(One.Recipe, Recipe))
			{
				return &One;
			}
		}
		return nullptr;
	}

	std::vector<const FLesson*> LearnFromEvent(FKnownRecipes& Known, const FLessons& Lessons, const char* Event, std::int64_t Minute)
	{
		std::vector<const FLesson*> Learned;
		for (const FLesson& Lesson : Lessons)
		{
			if (IsNamed(Lesson.Event, Event) && !Knows(Known, Lessons, Lesson.Recipe.c_str()))
			{
				Known.push_back({ Lesson.Recipe, Lesson.Name, Minute });
				Learned.push_back(&Lesson);
			}
		}
		return Learned;
	}

	std::vector<std::string> TaughtBy(const FKnownRecipes& Known, const FLessons& Lessons, const char* Teacher)
	{
		std::vector<std::string> Recipes;
		for (const FKnownRecipe& One : Known)
		{
			const FLesson* Lesson = FindLesson(Lessons, One.Lesson);
			if (Lesson != nullptr && IsNamed(Lesson->Teacher, Teacher))
			{
				Recipes.push_back(One.Recipe);
			}
		}
		return Recipes;
	}

	std::vector<std::string> ValidateLessons(const FLessons& Rows)
	{
		std::vector<std::string> Problems;
		for (const FLesson& Row : Rows)
		{
			const auto Require = [&Problems, &Row](bool bOk, const std::string& Problem)
			{
				if (!bOk)
				{
					Problems.push_back("row " + Row.Name + ": " + Problem);
				}
			};
			const bool bStart = Row.From == ELearnedFrom::Start;
			const bool bPerson = Row.From == ELearnedFrom::Person;
			Require(Row.Version >= 1, "Version must be a demo version, from 1 up");
			Require(!Row.Recipe.empty(), "Recipe is empty, so it teaches nothing");
			Require(Row.Event.empty() == bStart, bStart ? "Event must be None: it is known from the start" : "Event is empty, so nothing would ever teach it");
			Require(Row.Teacher.empty() != bPerson, bPerson ? "Teacher is empty: name who teaches it" : "Teacher must be None unless a person teaches it");
			for (const FLesson& Other : Rows)
			{
				Require(bStart || Other.From != ELearnedFrom::Start || !IsNamed(Other.Recipe, Row.Recipe.c_str()),
					Row.Recipe + " is already known from the start (row " + Other.Name + "), so this would never teach it");
			}
		}
		return Problems;
	}
}
