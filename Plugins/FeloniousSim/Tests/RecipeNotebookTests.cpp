// The recipe notebook (C11): how often the player made each recipe, their best and their
// usual result, and repeating one they've mastered from their notes. Demo version 4.
// Run with: bash Tools/test-sim.sh
//
// Most checks read their numbers from the data tables, so retuning a number only fails a
// test when it breaks a promise of the design: a repeat is a little worse than your usual,
// never better, and the clock still runs.

#include "CraftData.h"
#include "GearData.h"
#include "RecipeLearningData.h"
#include "TestFramework.h"

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeLearning.h"
#include "Crafting/RecipeNotebook.h"
#include "Gear/GearModel.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

using namespace CraftSim;

namespace
{
	std::string DataFolder()
	{
		const char* FromEnvironment = std::getenv("SIM_REPO_ROOT");
		return std::string(FromEnvironment ? FromEnvironment : ".") + "/Data";
	}

	const SimTest::FCraftData& Crafts()
	{
		static const SimTest::FCraftData Loaded = SimTest::LoadCraftData(DataFolder());
		return Loaded;
	}

	constexpr int NotebookVersion = 4; // C11 in the crafting ideas
	constexpr int LastVersion = 6;

	// The full demo's rules, as one of its versions plays them.
	FRules RulesIn(int Version)
	{
		return NotebookInVersion(Crafts().RulesFor("Demo", "Demo"), Version);
	}

	// A craft that came out with this finish.
	FCraftResult Done(float Finish)
	{
		FCraftResult Result;
		Result.Finish = Finish;
		return Result;
	}

	FNote NoteOn(const FNotebook& Book, const char* Recipe)
	{
		const FNote* Note = FindNote(Book, Recipe);
		return Note != nullptr ? *Note : FNote{};
	}
}

SIM_TEST("notebook: before demo version 4 nothing is ever written down, whichever preset the game plays")
{
	EXPECT_GE(Crafts().Rules.size(), 3, "version one, the full demo and the full game");
	for (const auto& [Preset, Row] : Crafts().Rules)
	{
		for (int Version = 1; Version <= LastVersion; ++Version)
		{
			FNotebook Book;
			WriteDown(Book, NotebookInVersion(Row, Version), "Trim_Hand", Done(0.9f));
			EXPECT_TRUE(Book.empty() == (Version < NotebookVersion), Preset + " in version " + std::to_string(Version));
		}
	}
	FNotebook Book;
	WriteDown(Book, Crafts().RulesFor("Demo", "Demo"), "Trim_Hand", Done(0.9f));
	EXPECT_TRUE(Book.empty(), "nor in a game that never asked for the notebook");
}

SIM_TEST("notebook: each recipe's page keeps how often you made it, your best and your usual")
{
	const FRules Rules = RulesIn(NotebookVersion);
	FNotebook Book;
	for (const float Finish : { 0.6f, 0.9f, 0.75f })
	{
		WriteDown(Book, Rules, "Trim_Hand", Done(Finish));
	}
	WriteDown(Book, Rules, "Bag_Zip", Done(1.f));
	EXPECT_TRUE(Book.size() == 2, "one page for each recipe");
	const FNote Trim = NoteOn(Book, "Trim_Hand");
	EXPECT_TRUE(Trim.ByHand == 3, "made three times");
	EXPECT_NEAR(Trim.Best, 0.9f, 1e-6, "the best of the three");
	EXPECT_NEAR(Trim.Usual, 0.75f, 1e-6, "the usual is their average");
	const FNote Bag = NoteOn(Book, "Bag_Zip");
	EXPECT_TRUE(Bag.ByHand == 1 && Bag.Best == 1.f && Bag.Usual == 1.f, "the other page is its own");
	EXPECT_TRUE(FindNote(Book, "Cook_Noodles") == nullptr, "a recipe never made has no page");
}

SIM_TEST("notebook: your usual follows your latest work, and your best stays")
{
	const FRules Rules = RulesIn(NotebookVersion);
	FNotebook Book;
	WriteDown(Book, Rules, "Trim_Hand", Done(1.f));
	for (int Time = 0; Time < 50; ++Time)
	{
		WriteDown(Book, Rules, "Trim_Hand", Done(0.4f));
	}
	EXPECT_NEAR(NoteOn(Book, "Trim_Hand").Usual, 0.4f, 0.01, "fifty rough ones make a rough usual");
	const int Latest = static_cast<int>(Rules.NotebookUsualOver);
	for (int Time = 0; Time < Latest; ++Time)
	{
		WriteDown(Book, Rules, "Trim_Hand", Done(0.9f));
	}
	EXPECT_GT(NoteOn(Book, "Trim_Hand").Usual, 0.7f, "a run of good ones shows, however long the rough patch was");
	EXPECT_NEAR(NoteOn(Book, "Trim_Hand").Best, 1.f, 1e-6, "the best is still the first");
}

SIM_TEST("notebook: a ruined craft is written down too, as the nothing it made")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Noodles = Crafts().Recipe("Cook_Noodles");
	FNotebook Book;
	for (const float Seconds : { 20.f, 45.f })
	{
		WriteDown(Book, Rules, "Cook_Noodles", Craft(Noodles, Rules, FCrafter{}, &Seconds, 1, 0.f));
	}
	const FNote Note = NoteOn(Book, "Cook_Noodles");
	EXPECT_TRUE(Note.ByHand == 2 && Note.Best == 1.f, "one perfect plate and one fire");
	EXPECT_NEAR(Note.Usual, 0.5f, 1e-6, "half your usual is a smoke alarm");
}

SIM_TEST("notebook: names match whatever their capitals, as Unreal's do, and no name is no page")
{
	const FRules Rules = RulesIn(NotebookVersion);
	FNotebook Book;
	WriteDown(Book, Rules, "Trim_Hand", Done(0.8f));
	WriteDown(Book, Rules, "TRIM_HAND", Done(0.6f));
	EXPECT_TRUE(Book.size() == 1 && NoteOn(Book, "trim_hand").ByHand == 2, "the same recipe in other capitals is the same page");
	for (const char* Nothing : { static_cast<const char*>(nullptr), "" })
	{
		WriteDown(Book, Rules, Nothing, Done(1.f));
		EXPECT_TRUE(Book.size() == 1 && FindNote(Book, Nothing) == nullptr, "no name writes nothing");
	}
}

// ---------------------------------------------------------------------------
// Mastering a recipe

namespace
{
	// Everything at hand for one craft of a recipe, for an order of an eighth if it weighs to one.
	FCraftContext Bench(const FRecipe& Recipe)
	{
		FCraftContext Context;
		Context.bKnowsRecipe = Context.bAtStation = Context.bHasTool = true;
		Context.OrderGrams = 3.5f;
		for (int Input = 0; Input < MaxInputs; ++Input)
		{
			Context.InputsOnHand[Input] = 10.f + InputNeeded(Recipe, Input, Context.OrderGrams);
		}
		return Context;
	}

	// A book in which one recipe is mastered, and usually comes out like this.
	FNotebook Mastered(const char* Recipe, float Usual, float Grip = 1.f)
	{
		FNote Note;
		Note.Recipe = Recipe;
		Note.ByHand = Note.Good = 1000;
		Note.Best = Note.Usual = Usual;
		Note.UsualGrip = Grip;
		return { Note };
	}
}

SIM_TEST("notebook: one good one can be luck, so mastering takes a couple of a long job and half a dozen of a short one")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const auto ToMaster = [&Rules](const char* Name) { return GoodOnesToGo({}, Rules, Name, Crafts().Recipe(Name)); };
	EXPECT_TRUE(ToMaster("Trim_Hand") == 2, "the demo only has a few plants to trim");
	EXPECT_GT(ToMaster("Bag_Zip"), 2 * ToMaster("Trim_Hand"), "a bag is a much shorter job than a plant");
	for (const std::string& Name : Crafts().RecipeOrder)
	{
		const FRecipe& Recipe = Crafts().Recipe(Name);
		const float More = static_cast<float>(ToMaster(Name.c_str())) - 1.f; // after the first good one
		EXPECT_TRUE(More >= 1.f && More * Recipe.WorkMinutes >= Rules.NotebookMasterMinutes, Name + " takes that long, however long one of them is");
		EXPECT_TRUE((More - 1.f) * Recipe.WorkMinutes < Rules.NotebookMasterMinutes, Name + " takes no longer");
	}
	EXPECT_GT(GoodOnesToGo({}, Rules, "Nothing", FRecipe{}), ToMaster("Bag_Zip"), "a job that takes no time isn't mastered in no time");
}

SIM_TEST("notebook: only good work by hand counts toward mastery, and a bad day never takes it back")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Trim = Crafts().Recipe("Trim_Hand");
	const auto ToGo = [&](const FNotebook& Book) { return GoodOnesToGo(Book, Rules, "Trim_Hand", Trim); };
	FNotebook Book;
	const int Needed = ToGo(Book);
	for (int Time = 0; Time < 20; ++Time)
	{
		WriteDown(Book, Rules, "Trim_Hand", Done(Rules.NotebookGoodFinish - 0.01f));
	}
	EXPECT_TRUE(ToGo(Book) == Needed, "twenty that weren't quite good enough");
	for (int Good = 1; Good <= Needed; ++Good)
	{
		WriteDown(Book, Rules, "Trim_Hand", Done(Rules.NotebookGoodFinish));
		EXPECT_TRUE(ToGo(Book) == Needed - Good, "good one number " + std::to_string(Good));
	}
	for (int Time = 0; Time < 20; ++Time)
	{
		WriteDown(Book, Rules, "Trim_Hand", Done(0.1f));
	}
	EXPECT_TRUE(ToGo(Book) == 0, "a bad week doesn't unlearn it");
}

SIM_TEST("notebook: you can only repeat a recipe you've mastered, and then a repeat needs all that doing it by hand does")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Bag = Crafts().Recipe("Bag_Zip");
	const auto Repeat = [&](const FNotebook& Book, const FCraftContext& Context) { return CheckCanRepeat(Book, Rules, "Bag_Zip", Bag, Context); };
	FNotebook Book;
	const int Needed = GoodOnesToGo(Book, Rules, "Bag_Zip", Bag);
	for (int Made = 0; Made < Needed; ++Made)
	{
		EXPECT_TRUE(Repeat(Book, Bench(Bag)) == ECraftCheck::NotMastered, "after " + std::to_string(Made) + " good ones");
		WriteDown(Book, Rules, "Bag_Zip", Done(1.f));
	}
	EXPECT_TRUE(Repeat(Book, Bench(Bag)) == ECraftCheck::Ok, "mastered");
	EXPECT_TRUE(CheckCanRepeat(Book, Rules, "Bag_Mylar", Crafts().Recipe("Bag_Mylar"), Bench(Bag)) == ECraftCheck::NotMastered, "another recipe has its own page");

	std::vector<FCraftContext> Missing(6, Bench(Bag));
	Missing[0].bKnowsRecipe = false;
	Missing[1].bAtStation = false;
	Missing[2].bHasTool = false;
	Missing[3].InputsOnHand[0] = 1.f;
	Missing[4].InputsOnHand[1] = 0.f;
	Missing[5].OrderGrams = 0.f;
	for (size_t Index = 0; Index < Missing.size(); ++Index)
	{
		const ECraftCheck ByHand = CheckCanCraft(Bag, Missing[Index]);
		EXPECT_TRUE(ByHand != ECraftCheck::Ok && Repeat(Book, Missing[Index]) == ByHand, "refused for the same reason, case " + std::to_string(Index));
		EXPECT_TRUE(Repeat({}, Missing[Index]) == ByHand, "and that reason comes first, case " + std::to_string(Index));
	}
}

SIM_TEST("notebook: before demo version 4 nothing can be repeated, even with a full book")
{
	const FRecipe& Bag = Crafts().Recipe("Bag_Zip");
	for (int Version = 1; Version <= LastVersion; ++Version)
	{
		EXPECT_TRUE(CheckCanRepeat(Mastered("Bag_Zip", 1.f), RulesIn(Version), "Bag_Zip", Bag, Bench(Bag))
			== (Version < NotebookVersion ? ECraftCheck::NotMastered : ECraftCheck::Ok), "version " + std::to_string(Version));
	}
}

// ---------------------------------------------------------------------------
// Repeating it from the notes

SIM_TEST("notebook: a repeat lands a little below your usual, whatever the recipe and whatever your skill")
{
	const FRules Rules = RulesIn(NotebookVersion);
	for (const std::string& Name : Crafts().RecipeOrder)
	{
		const FRecipe& Recipe = Crafts().Recipe(Name);
		for (const float Usual : { 0.8f, 0.93f, 1.f })
		{
			for (const float Practice : { 0.f, 500.f, 100000.f })
			{
				FCrafter Crafter;
				for (float& Xp : Crafter.SkillXp)
				{
					Xp = Practice;
				}
				const FCraftResult Repeat = CraftFromNotes(Mastered(Name.c_str(), Usual), Rules, Name.c_str(), Recipe, Crafter, Bench(Recipe));
				EXPECT_NEAR(Repeat.Finish, Usual - Rules.NotebookLoss, 1e-4, Name + " that usually comes out at " + SimTest::Num(Usual));
			}
		}
	}
	EXPECT_TRUE(Rules.NotebookLoss > 0.f && Rules.NotebookLoss <= 0.1f, "a little: enough to notice, too little to regret");
}

SIM_TEST("notebook: a repeat costs and leaves the same as by hand, takes as long, goes wrong never and teaches nothing")
{
	const FRules Rules = RulesIn(NotebookVersion);
	for (const std::string& Name : Crafts().RecipeOrder)
	{
		const FRecipe& Recipe = Crafts().Recipe(Name);
		FCrafter Crafter;
		Crafter.SkillXp[static_cast<int>(Recipe.Skill)] = 300.f;
		float Values[MaxSteps] = {};
		for (int Step = 0; Step < Recipe.StepCount; ++Step)
		{
			Values[Step] = TargetFor(Recipe.Steps[Step], Bench(Recipe).OrderGrams);
		}
		const FCraftResult ByHand = Craft(Recipe, Rules, Crafter, Values, Recipe.StepCount, Bench(Recipe).OrderGrams);
		for (const float Usual : { 0.f, 0.3f, 1.f })
		{
			const FCraftResult Repeat = CraftFromNotes(Mastered(Name.c_str(), Usual), Rules, Name.c_str(), Recipe, Crafter, Bench(Recipe));
			EXPECT_TRUE(Repeat.bFromNotes && !ByHand.bFromNotes, Name + " says it came from the notes");
			EXPECT_TRUE(Repeat.WorkMinutes == ByHand.WorkMinutes && Repeat.WorkMinutes > 0.f, Name + " takes as long as by hand");
			EXPECT_TRUE(Repeat.OutputAmount == ByHand.OutputAmount && Repeat.ByproductAmount == ByHand.ByproductAmount, Name + " makes and leaves the same");
			EXPECT_TRUE(!Repeat.bHazard && !Repeat.bRuined, Name + " never sets anything off");
			EXPECT_TRUE(Repeat.XpGained == 0.f, Name + " is no practice");
			EXPECT_TRUE(Repeat.StepCount == Recipe.StepCount, Name + " has every step");
		}
	}
}

SIM_TEST("notebook: repeats are counted, but only work by hand moves your best and your usual, so the hundredth is as good as the first")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Trim = Crafts().Recipe("Trim_Hand");
	FNotebook Book = Mastered("Trim_Hand", 0.9f);
	const FNote Before = Book[0];
	const float First = CraftFromNotes(Book, Rules, "Trim_Hand", Trim, FCrafter{}, Bench(Trim)).Finish;
	for (int Time = 0; Time < 100; ++Time)
	{
		const FCraftResult Repeat = CraftFromNotes(Book, Rules, "Trim_Hand", Trim, FCrafter{}, Bench(Trim));
		EXPECT_TRUE(Repeat.Finish == First, "the same every time");
		WriteDown(Book, Rules, "Trim_Hand", Repeat);
	}
	const FNote& After = Book[0];
	EXPECT_TRUE(After.FromNotes == 100 && After.ByHand == Before.ByHand, "a hundred from the notes, none by hand");
	EXPECT_TRUE(After.Usual == Before.Usual && After.Best == Before.Best && After.Good == Before.Good, "and nothing else on the page moved");
	WriteDown(Book, Rules, "Trim_Hand", Done(1.f));
	EXPECT_GT(CraftFromNotes(Book, Rules, "Trim_Hand", Trim, FCrafter{}, Bench(Trim)).Finish, First, "one better one by hand makes better notes");
}

SIM_TEST("notebook: hands shakier or scissors stickier than usual make a repeat worse, and better ones never make it better")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Trim = Crafts().Recipe("Trim_Hand");
	const auto Finish = [&](float UsualGrip, float Steadiness, float ToolShare)
	{
		FCrafter Crafter;
		Crafter.Steadiness = Steadiness;
		return CraftFromNotes(Mastered("Trim_Hand", 0.9f, UsualGrip), Rules, "Trim_Hand", Trim, Crafter, Bench(Trim), ToolShare).Finish;
	};
	const float ALittleBelow = 0.9f - Rules.NotebookLoss;
	EXPECT_NEAR(Finish(1.f, 1.f, 1.f), ALittleBelow, 1e-4, "steady hands and clean scissors, as always");
	EXPECT_LT(Finish(1.f, 1.f, 0.7f), ALittleBelow - 0.02f, "sticky scissors show");
	EXPECT_LT(Finish(1.f, 0.7f, 1.f), ALittleBelow - 0.02f, "and so do shaky hands");
	EXPECT_LT(Finish(1.f, 0.7f, 0.7f), Finish(1.f, 1.f, 0.7f), "both at once are worse still");
	EXPECT_NEAR(Finish(0.7f, 1.f, 0.7f), ALittleBelow, 1e-4, "someone who never quite cleans them gets their usual");
	EXPECT_NEAR(Finish(0.7f, 1.f, 1.f), ALittleBelow, 1e-4, "a good clean doesn't make notes better than they are");
	EXPECT_LT(Finish(0.7f, 1.f, 0.4f), ALittleBelow - 0.02f, "but letting them get worse than that does make it worse");
}

SIM_TEST("notebook: the page remembers what shape your hands and scissors are usually in")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Trim = Crafts().Recipe("Trim_Hand");
	const float Clean = 0.9f;
	FCrafter Shaky;
	Shaky.Steadiness = 0.8f;
	FNotebook Book;
	WriteDown(Book, Rules, "Trim_Hand", Craft(Trim, Rules, FCrafter{}, &Clean, 1, 0.f));
	EXPECT_NEAR(NoteOn(Book, "Trim_Hand").UsualGrip, 1.f, 1e-6, "steady and clean");
	WriteDown(Book, Rules, "Trim_Hand", Craft(Trim, Rules, Shaky, &Clean, 1, 0.f, 0.5f));
	EXPECT_NEAR(NoteOn(Book, "Trim_Hand").UsualGrip, 0.7f, 1e-6, "once steady, once shaky with sticky scissors");
}

SIM_TEST("notebook: a bag repeated from your notes is a touch heavy, never light, and never more than there is")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Bag = Crafts().Recipe("Bag_Zip");
	float Pickiest = 1000.f;
	for (const auto& [Name, Row] : Crafts().Customers)
	{
		const float Tolerance = SimTest::FCraftData::Number(Crafts().Customers, Name, "LightBagToleranceGrams");
		Pickiest = Tolerance > 0.f && Tolerance < Pickiest ? Tolerance : Pickiest;
	}
	for (const auto& [Name, Row] : Crafts().PackageSizes)
	{
		FCraftContext Context = Bench(Bag);
		Context.OrderGrams = SimTest::FCraftData::Number(Crafts().PackageSizes, Name, "Grams");
		Context.InputsOnHand[0] = Context.OrderGrams + 5.f;
		const auto Weighed = [&]() { return CraftFromNotes(Mastered("Bag_Zip", 1.f), Rules, "Bag_Zip", Bag, FCrafter{}, Context).Steps[0].Value; };
		EXPECT_GT(Weighed(), Context.OrderGrams, Name + " costs you a crumb");
		EXPECT_LT(Weighed(), Context.OrderGrams + Pickiest, Name + " is close enough that nobody says a word");
		Context.InputsOnHand[0] = Context.OrderGrams;
		EXPECT_TRUE(Weighed() == Context.OrderGrams, Name + " from the last of the jar is all that's left");
	}
	FCrafter Shaky;
	Shaky.Steadiness = 0.5f;
	EXPECT_TRUE(CraftFromNotes(Mastered("Bag_Zip", 1.f), Rules, "Bag_Zip", Bag, Shaky, Bench(Bag)).Finish
		== CraftFromNotes(Mastered("Bag_Zip", 1.f), Rules, "Bag_Zip", Bag, FCrafter{}, Bench(Bag)).Finish, "a scale doesn't shake");
}

// ---------------------------------------------------------------------------
// The page on screen

namespace
{
	const SimTest::FLearningData& Learning()
	{
		static const SimTest::FLearningData Loaded = SimTest::LoadLearningData(DataFolder());
		return Loaded;
	}

	const SimTest::FGearData& Gears()
	{
		static const SimTest::FGearData Loaded = SimTest::LoadGearData(DataFolder());
		return Loaded;
	}

	// Everything the page asks, for one player.
	struct FPlayer
	{
		int Version = NotebookVersion;
		FNotebook Book;
		FCrafter Crafter;
		FKnownRecipes Known;
		std::map<std::string, GearSim::FGear> Gear; // what they own, by its DT_Equipment row

		FPage Open(const char* Recipe)
		{
			const std::string& Tool = Crafts().Recipes.at(Recipe).Tool;
			return PageOf(Book, RulesIn(Version), Recipe, Crafts().Recipe(Recipe), Crafter, Known, Learning().In(Version),
				Gear[Tool], Gears().In(Tool, Version));
		}
	};
}

SIM_TEST("notebook: a page shows your own notes, how many good ones are left, and what a repeat would give")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Trim = Crafts().Recipe("Trim_Hand");
	FPlayer Player;
	const FPage Blank = Player.Open("Trim_Hand");
	EXPECT_TRUE(Blank.bKnown && Blank.Made == 0 && Blank.GoodOnesToGo == GoodOnesToGo({}, Rules, "Trim_Hand", Trim), "a recipe you know has a page before you ever make it");
	EXPECT_TRUE(Blank.FromNotes == 0.f, "with nothing to repeat yet");
	EXPECT_TRUE(!Player.Open("Bag_Mylar").bKnown, "one nobody has shown you has none");

	Player.Book = Mastered("Trim_Hand", 0.9f);
	Player.Book[0].FromNotes = 7;
	const FPage Page = Player.Open("Trim_Hand");
	EXPECT_TRUE(Page.Made == 1007 && Page.Best == 0.9f && Page.Usual == 0.9f && Page.GoodOnesToGo == 0, "by hand and from the notes together");
	EXPECT_TRUE(Page.FromNotes == CraftFromNotes(Player.Book, Rules, "Trim_Hand", Trim, FCrafter{}, Bench(Trim)).Finish, "just what a repeat gives");

	Player.Version = NotebookVersion - 1;
	EXPECT_TRUE(!Player.Open("Trim_Hand").bKnown, "and there are no pages at all before demo version 4");
}

SIM_TEST("notebook: how you learned it, your skill and your scissors are asked for each time a page is opened, never copied into the book")
{
	FPlayer Player;
	Player.Book = Mastered("Trim_Hand", 0.9f);
	const FPage Fresh = Player.Open("Trim_Hand");
	EXPECT_TRUE(!Fresh.bToolShowsSigns && Fresh.Learned == nullptr, "clean scissors, and nobody had to teach you to trim");

	GearSim::Use(Player.Gear["TrimKit"], Gears().In("TrimKit", NotebookVersion), 3);
	const FPage Sticky = Player.Open("Trim_Hand");
	EXPECT_TRUE(Sticky.bToolShowsSigns, "the page knows the scissors are sticky");
	EXPECT_LT(Sticky.FromNotes, Fresh.FromNotes, "and that a repeat would show it");
	Player.Gear["TrimKit"] = GearSim::FGear{};
	EXPECT_TRUE(Player.Open("Trim_Hand").FromNotes == Fresh.FromNotes, "a clean pair and it's as before");

	Player.Crafter.SkillXp[static_cast<int>(ESkill::PostHarvest)] = 1000.f;
	EXPECT_LT(Player.Open("Trim_Hand").WorkMinutes, Fresh.WorkMinutes, "a better hand is quicker");

	LearnFromEvent(Player.Known, Learning().In(NotebookVersion), "Contact.Plumber.SmellProofBags", 6000);
	const FPage Mylar = Player.Open("Bag_Mylar");
	EXPECT_TRUE(Mylar.bKnown && Mylar.Learned != nullptr && Mylar.Learned->Lesson == "Mylar_Plumber" && Mylar.Learned->Minute == 6000,
		"the Plumber's lesson is on its page, with the day");
	EXPECT_TRUE(Player.Book.size() == 1, "and reading has written nothing");
}

SIM_TEST("notebook: a scale that has drifted makes a repeat light, as it does by hand, and your notes are fooled along with you")
{
	const FRules Rules = RulesIn(NotebookVersion);
	const FRecipe& Bag = Crafts().Recipe("Bag_Zip");
	FPlayer Player;
	Player.Book = Mastered("Bag_Zip", 1.f);
	const FPage OnANewScale = Player.Open("Bag_Zip");
	const GearSim::FWear Wear = Gears().In("Scale_Pocket", NotebookVersion);
	for (int Day = 1; Day <= 7; ++Day)
	{
		GearSim::UseOn(Player.Gear["Scale_Pocket"], Wear, Day);
	}
	const float Drift = GearSim::ScaleDrift(Player.Gear["Scale_Pocket"], Wear);
	EXPECT_GT(Drift, 0.2f, "a week of weighing on the cheap scale");

	const auto Weighed = [&](const char* Recipe, float ScaleDrift)
	{
		return CraftFromNotes(Mastered(Recipe, 1.f), Rules, Recipe, Crafts().Recipe(Recipe), FCrafter{}, Bench(Bag), 1.f, ScaleDrift).Steps[0].Value;
	};
	EXPECT_NEAR(Weighed("Bag_Zip", Drift), Weighed("Bag_Zip", 0.f) - Drift, 1e-5, "the scale reads the same, so the difference is missing from the bag");
	EXPECT_LT(Weighed("Bag_Zip", Drift), Bench(Bag).OrderGrams, "and the bag is light");
	EXPECT_TRUE(Weighed("Calibrate_Scale", Drift) == Weighed("Calibrate_Scale", 0.f), "a calibration weight is 50 grams whatever the scale says");

	const FPage OnAnOldOne = Player.Open("Bag_Zip");
	EXPECT_TRUE(OnAnOldOne.FromNotes == OnANewScale.FromNotes, "the page doesn't know: nobody weighs a bag twice");
	EXPECT_TRUE(OnAnOldOne.bToolShowsSigns && !OnANewScale.bToolShowsSigns, "but it does say to take a look at the scale");
}

// ---------------------------------------------------------------------------
// Found in a search

SIM_TEST("notebook: a page about product gives you away when police find the book, and noodles don't")
{
	const FRules Rules = RulesIn(NotebookVersion);
	std::vector<std::string> Product;
	for (const auto& [Name, Row] : Crafts().Recipes)
	{
		if (Row.Family == "Product")
		{
			Product.push_back(Name);
		}
	}
	FNotebook Book;
	EXPECT_TRUE(!IsEvidence(Book, Rules, Product), "an empty book says nothing");
	WriteDown(Book, Rules, "Cook_Noodles", Done(1.f));
	WriteDown(Book, Rules, "Repair_Timer", Done(1.f));
	EXPECT_TRUE(!IsEvidence(Book, Rules, Product), "nor does dinner, or fixing a timer");
	WriteDown(Book, Rules, "Bag_Zip", Done(1.f));
	EXPECT_TRUE(IsEvidence(Book, Rules, Product), "one bag written down is enough");
	for (int Version = 1; Version <= LastVersion; ++Version)
	{
		EXPECT_TRUE(IsEvidence(Book, RulesIn(Version), Product) == (Version >= NotebookVersion), "version " + std::to_string(Version));
	}
}
