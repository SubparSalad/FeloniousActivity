// Learning recipes from the room and from people (C14). Demo versions 2 to 5.
// Run with: bash Tools/test-sim.sh
//
// What they check: a player starts with version one's two recipes, the room and people
// teach the rest, crafting refuses what a player hasn't learned, and nothing about a
// later version reaches an earlier one. The week playthrough bags its orders through the
// same check, so it also shows that version one plays as it did.

#include "CraftData.h"
#include "RecipeLearningData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeLearning.h"

#include <cstdlib>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace CraftSim;

namespace
{
	std::string Root()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return FromEnvironment ? FromEnvironment : ".";
	}

	const SimTest::FLearningData& Learning()
	{
		static const SimTest::FLearningData Loaded = SimTest::LoadLearningData(Root() + "/Data");
		return Loaded;
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(Root() + "/Data");
		return Loaded;
	}

	constexpr int LastVersion = 6;
	constexpr const char* BoardLifted = "Room.Floorboard.Opened";
	constexpr const char* PlumberShows = "Contact.Plumber.SmellProofBags";

	std::set<std::string> RecipesIn(int Version)
	{
		std::set<std::string> Names;
		for (const std::string& Name : Crafts().RecipeOrder)
		{
			if (Crafts().Recipes.at(Name).Version <= Version)
			{
				Names.insert(Name);
			}
		}
		return Names;
	}

	std::set<std::string> KnownIn(int Version, const FKnownRecipes& Known)
	{
		std::set<std::string> Names;
		const FLessons Lessons = Learning().In(Version);
		for (const std::string& Name : Crafts().RecipeOrder)
		{
			if (Knows(Known, Lessons, Name.c_str()))
			{
				Names.insert(Name);
			}
		}
		return Names;
	}

	FLesson Lesson(const char* Name, const char* Recipe, ELearnedFrom From, const char* Event, const char* Teacher)
	{
		FLesson Out;
		Out.Name = Name;
		Out.Recipe = Recipe;
		Out.From = From;
		Out.Event = Event;
		Out.Teacher = Teacher;
		return Out;
	}
}

SIM_TEST("learning: the table loads, and every recipe can be learned in the very version it arrives")
{
	for (const std::string& Problem : Learning().Problems)
	{
		EXPECT_TRUE(false, Problem);
	}
	for (int Version = 1; Version <= LastVersion; ++Version)
	{
		const FLessons Lessons = Learning().In(Version);
		FKnownRecipes Known;
		for (const FLesson& Row : Lessons)
		{
			LearnFromEvent(Known, Lessons, Row.Event.c_str(), 0);
		}
		EXPECT_TRUE(KnownIn(Version, Known) == RecipesIn(Version),
			"a player who finds everything in version " + std::to_string(Version) + " knows exactly that version's recipes");
	}
}

SIM_TEST("learning: a new player in version one knows how to trim and bag, which is everything there is")
{
	const std::set<std::string> Two = { "Trim_Hand", "Bag_Zip" };
	EXPECT_TRUE(KnownIn(1, {}) == Two, "the two recipes of version one");
	EXPECT_TRUE(RecipesIn(1) == Two, "version one has no recipe a player would have to find");
}

SIM_TEST("learning: the only recipes a player ever has to find are the floorboard stash, aging it, and the smell-proof bag")
{
	const std::set<std::string> ToFind[LastVersion + 1] = { {}, {}, { "Build_FloorStash", "Age_FloorStash" }, { "Build_FloorStash", "Age_FloorStash" },
		{ "Build_FloorStash", "Age_FloorStash", "Bag_Mylar" }, { "Build_FloorStash", "Age_FloorStash", "Bag_Mylar" },
		{ "Build_FloorStash", "Age_FloorStash", "Bag_Mylar" } };
	for (int Version = 1; Version <= LastVersion; ++Version)
	{
		std::set<std::string> Missing = RecipesIn(Version);
		for (const std::string& Name : KnownIn(Version, {}))
		{
			Missing.erase(Name);
		}
		EXPECT_TRUE(Missing == ToFind[Version], "what a new player in version " + std::to_string(Version) + " still has to learn");
	}
}

SIM_TEST("learning: lifting the creaky board teaches the floorboard stash and how to age it, once, and says so")
{
	const FLessons Lessons = Learning().In(2);
	FKnownRecipes Known;
	EXPECT_TRUE(!Knows(Known, Lessons, "Build_FloorStash"), "nobody knows it before they find the board");
	const std::vector<const FLesson*> Learned = LearnFromEvent(Known, Lessons, BoardLifted, 2000);
	EXPECT_TRUE(Learned.size() == 2 && Learned[0]->Recipe == "Build_FloorStash" && Learned[1]->Recipe == "Age_FloorStash", "the screen is told what was just learned");
	EXPECT_TRUE(Knows(Known, Lessons, "Build_FloorStash"), "from then on they know it");
	EXPECT_TRUE(Known.size() == 2 && Known[0].Lesson == "FloorStash_Board" && Known[0].Minute == 2000, "and it's remembered how and when");
	EXPECT_TRUE(LearnFromEvent(Known, Lessons, BoardLifted, 9000).empty(), "lifting it again teaches nothing");
	EXPECT_TRUE(Known.size() == 2 && Known[0].Minute == 2000 && Known[1].Minute == 2000, "and changes nothing");
}

SIM_TEST("learning: a later version's lesson teaches nothing in an earlier one")
{
	for (int Version = 1; Version <= LastVersion; ++Version)
	{
		FKnownRecipes Known;
		LearnFromEvent(Known, Learning().In(Version), BoardLifted, 0);
		LearnFromEvent(Known, Learning().In(Version), PlumberShows, 0);
		EXPECT_TRUE(static_cast<int>(Known.size()) == 2 * (Version >= 2) + (Version >= 4), "what version " + std::to_string(Version) + " teaches");
	}
}

SIM_TEST("learning: the Plumber shows you smell-proof bags, and then he knows you can make them")
{
	const FLessons Lessons = Learning().In(4);
	FKnownRecipes Known;
	LearnFromEvent(Known, Lessons, BoardLifted, 100);
	EXPECT_TRUE(TaughtBy(Known, Lessons, "Plumber").empty(), "he knows nothing about what you found on your own");
	LearnFromEvent(Known, Lessons, PlumberShows, 6000);
	EXPECT_TRUE(Knows(Known, Lessons, "Bag_Mylar"), "you know it now");
	EXPECT_TRUE(TaughtBy(Known, Lessons, "Plumber") == std::vector<std::string>{ "Bag_Mylar" }, "and so does he");
	EXPECT_TRUE(TaughtBy(Known, Lessons, "GardenClerk").empty() && TaughtBy(Known, Lessons, "").empty(), "nobody else does");
}

SIM_TEST("learning: how and when you learned a recipe can be looked up, for the notebook")
{
	const FLessons Lessons = Learning().In(4);
	FKnownRecipes Known;
	LearnFromEvent(Known, Lessons, BoardLifted, 100);
	LearnFromEvent(Known, Lessons, PlumberShows, 6000);
	const FKnownRecipe* Mylar = HowLearned(Known, "BAG_MYLAR");
	EXPECT_TRUE(Mylar != nullptr && Mylar->Lesson == "Mylar_Plumber" && Mylar->Minute == 6000, "from the Plumber, whatever the capitals");
	EXPECT_TRUE(HowLearned(Known, "Trim_Hand") == nullptr, "known from the start, so there is no such day");
	EXPECT_TRUE(HowLearned(Known, "") == nullptr && HowLearned(Known, nullptr) == nullptr && HowLearned({}, "Bag_Mylar") == nullptr, "nor for a recipe they don't know");
}

SIM_TEST("learning: each player knows only what they learned themselves")
{
	const FLessons Lessons = Learning().In(2);
	FKnownRecipes Host, Guest;
	LearnFromEvent(Host, Lessons, BoardLifted, 0);
	EXPECT_TRUE(Knows(Host, Lessons, "Build_FloorStash") && !Knows(Guest, Lessons, "Build_FloorStash"), "the guest has to find the board too");
}

SIM_TEST("learning: a player from an earlier version keeps what they learned and knows the new version's starting recipes")
{
	FKnownRecipes Known;
	LearnFromEvent(Known, Learning().In(2), BoardLifted, 0);
	const FLessons Five = Learning().In(5);
	EXPECT_TRUE(Knows(Known, Five, "Build_FloorStash"), "the stash from version 2");
	EXPECT_TRUE(Knows(Known, Five, "Cook_Noodles") && Knows(Known, Five, "Repair_Timer"), "what the hot plate and the pawn shop bring");
	EXPECT_TRUE(!Knows(Known, Five, "Bag_Mylar"), "but nobody has shown them the bags yet");
	EXPECT_TRUE(Knows(Known, {}, "Build_FloorStash"), "a lesson that leaves the table doesn't take the recipe with it");
}

SIM_TEST("learning: crafting refuses a recipe the player hasn't learned, and lets them start once they have")
{
	const FLessons Lessons = Learning().In(2);
	const FRecipe& Stash = Crafts().Recipe("Build_FloorStash");
	FKnownRecipes Known;
	FCraftContext Bench;
	Bench.bAtStation = Bench.bHasTool = true;
	Bench.InputsOnHand[0] = 1.f;
	Bench.bKnowsRecipe = Knows(Known, Lessons, "Build_FloorStash");
	EXPECT_TRUE(CheckCanCraft(Stash, Bench) == ECraftCheck::NotLearned, "with the pry bar and the box to hand, but no idea");
	LearnFromEvent(Known, Lessons, BoardLifted, 0);
	Bench.bKnowsRecipe = Knows(Known, Lessons, "Build_FloorStash");
	EXPECT_TRUE(CheckCanCraft(Stash, Bench) == ECraftCheck::Ok, "after finding the board");
}

SIM_TEST("learning: names match whatever their capitals, as Unreal's do, and a missing name is nothing")
{
	const FLessons Lessons = Learning().In(4);
	FKnownRecipes Known = { { "build_floorstash", "floorstash_board", 5 }, { "age_floorstash", "agestash_board", 5 } };
	EXPECT_TRUE(Knows(Known, Lessons, "Build_FloorStash"), "a name saved in other capitals is the same recipe");
	EXPECT_TRUE(Knows(Known, Lessons, "TRIM_HAND"), "a starting recipe too");
	EXPECT_TRUE(LearnFromEvent(Known, Lessons, "room.floorboard.opened", 9).empty() && Known.size() == 2, "it isn't learned a second time");
	EXPECT_TRUE(LearnFromEvent(Known, Lessons, "contact.plumber.smellproofbags", 9).size() == 1, "an event matches too");
	if (Known.size() != 3)
	{
		return;
	}
	Known[2].Lesson = "MYLAR_PLUMBER";
	EXPECT_TRUE(TaughtBy(Known, Lessons, "plumber").size() == 1, "and a person");
	const FKnownRecipes Before = Known;
	for (const char* Nothing : { static_cast<const char*>(nullptr), "", "None", "Room" })
	{
		EXPECT_TRUE(!Knows(Known, Lessons, Nothing), "no such recipe");
		EXPECT_TRUE(LearnFromEvent(Known, Lessons, Nothing, 9).empty() && Known.size() == Before.size(), "no such event");
		EXPECT_TRUE(TaughtBy(Known, Lessons, Nothing).empty(), "no such person");
	}
}

SIM_TEST("learning: a lesson that could never teach anything is reported")
{
	const FLesson Good[] = { Lesson("A", "Trim_Hand", ELearnedFrom::Start, "", ""), Lesson("B", "Build_FloorStash", ELearnedFrom::Room, BoardLifted, ""),
		Lesson("C", "Bag_Mylar", ELearnedFrom::Person, PlumberShows, "Plumber") };
	EXPECT_TRUE(ValidateLessons({ Good[0], Good[1], Good[2] }).empty(), "one good row of each kind");
	const auto Reports = [&Good](const FLesson& Bad, const std::string& Word, const std::string& Why)
	{
		const std::vector<std::string> Problems = ValidateLessons({ Good[0], Bad });
		EXPECT_TRUE(Problems.size() == 1 && Problems[0].find(Word) != std::string::npos, Why);
	};
	Reports(Lesson("D", "", ELearnedFrom::Start, "", ""), "Recipe", "it teaches no recipe");
	Reports(Lesson("D", "Bag_Zip", ELearnedFrom::Start, BoardLifted, ""), "Event", "known from the start needs no event");
	Reports(Lesson("D", "Bag_Zip", ELearnedFrom::Room, "", ""), "Event", "the room needs an event");
	Reports(Lesson("D", "Bag_Zip", ELearnedFrom::Person, PlumberShows, ""), "Teacher", "a person needs a name");
	Reports(Lesson("D", "Bag_Zip", ELearnedFrom::Room, BoardLifted, "Plumber"), "Teacher", "the room has no teacher");
	Reports(Lesson("D", "Trim_Hand", ELearnedFrom::Room, BoardLifted, ""), "Trim_Hand", "it is known from the start already");
	FLesson NoVersion = Good[1];
	NoVersion.Version = 0;
	Reports(NoVersion, "Version", "demo versions start at 1");
}

SIM_TEST("learning: the data check (Tools/check-data.py) knows the same ways to learn as the model")
{
	std::ifstream File(Root() + "/Tools/check-data.py");
	std::stringstream Text;
	Text << File.rdbuf();
	std::string List = "RECIPE_LEARNED_FROM = [";
	for (int Index = 0; Index < static_cast<int>(ELearnedFrom::Count); ++Index)
	{
		List += std::string(Index > 0 ? ", " : "") + "\"" + LearnedFromNames[Index] + "\"";
	}
	EXPECT_TRUE(Text.str().find("\n" + List + "]\n") != std::string::npos, "check-data.py has the line " + List + "]");
}
