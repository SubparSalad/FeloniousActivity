// The player's recipe notebook, in plain C++ (C11): how often they made each recipe, their
// best and their usual result, and repeating one they have mastered from their notes. Demo
// version 4.
//
// How the game uses it, on the server:
//   1. NotebookInVersion once, when the tables load. Before NotebookVersion in DT_CraftRules
//      nothing is written, repeated or found, so earlier versions play as they always did.
//   2. An FNotebook for each player, empty for a new one.
//   3. WriteDown after every craft, by hand or from the notes.
//   4. When the player picks "from my notes" at the station: CheckCanRepeat in place of
//      CheckCanCraft, then CraftFromNotes in place of the hands-on steps and Craft. All that
//      follows is the same: the inputs go, the minutes pass, the tool wears, the waste is left.
//   5. PageOf when the player opens the book.
//   6. IsEvidence when a search finds it, for FSearch::bNotebookFound in Case/CaseModel.h.
//
// The book remembers only what nothing else does. How a recipe was learned
// (RecipeLearning.h), what shape its tool is in (Gear/GearModel.h) and how good the player is
// are asked for each time a page is opened, so a page can never disagree with them.
//
// A player whose book is taken starts a new one, FNotebook{}. They still know every recipe and
// keep their skills, but each recipe has to be mastered by hand again.
//
// Plain C++, no Unreal headers.

#pragma once

#include "Crafting/CraftModel.h"
#include "Crafting/RecipeLearning.h"
#include "Gear/GearModel.h"

#include <string>
#include <vector>

namespace CraftSim
{
	// What one player wrote about one recipe. A save can store it as it is.
	struct FNote
	{
		std::string Recipe;    // the DT_Recipes row
		int ByHand = 0;        // times made by hand
		int FromNotes = 0;     // times repeated from these notes
		int Good = 0;          // of those by hand, how many came out at NotebookGoodFinish or better
		float Best = 0.f;      // the best finish by hand, 0 to 1
		float Usual = 0.f;     // the usual finish by hand: about the average of the latest NotebookUsualOver
		float UsualGrip = 1.f; // how steady the hands and how good the tool usually were: FCraftResult::Grip

		bool operator==(const FNote&) const = default;
	};

	// One player's notebook, one note for each recipe they have made. Lives on the server.
	using FNotebook = std::vector<FNote>;

	// The rules as a demo version plays them: with the notebook from NotebookVersion on.
	FRules NotebookInVersion(FRules Rules, int DemoVersion);

	// The note on one recipe, by its DT_Recipes row name. Null if they never made it.
	const FNote* FindNote(const FNotebook& Book, const char* Recipe);

	// A craft is over: writes it down, a ruined one too. One by hand moves the best and the usual,
	// and may count toward mastering the recipe. One from the notes is only counted. The player writes
	// what they saw, so for a bag pass how it would have gone at FBag::ShownGrams: a scale that has
	// drifted (GearSim::ScaleDrift) fools the notes too.
	void WriteDown(FNotebook& Book, const FRules& Rules, const char* Recipe, const FCraftResult& Result);

	// How many more good ones by hand until this recipe is mastered. 0 once it is, for as long as they
	// keep the book. The first can be luck; after it, NotebookMasterMinutes of good work at the recipe's
	// own WorkMinutes, so a long job takes fewer than a short one.
	int GoodOnesToGo(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe);

	// Whether the player can repeat this recipe from their notes now: everything CheckCanCraft
	// asks for, and then that they have mastered it.
	ECraftCheck CheckCanRepeat(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe, const FCraftContext& Context);

	// Makes the recipe from the notes, without the hands-on steps. It finishes NotebookLoss below the
	// usual, and lower still when the hands are shakier or the tool is worse than they usually are.
	// The inputs, the minutes and the waste are the same as by hand, nothing is ever overdone, and it
	// is no practice. For a recipe that weighs to an order, the value of its Weight step is the grams
	// to seal in the bag: a touch heavy, less what the scale has drifted, and never more than there is.
	// Call CheckCanRepeat first.
	FCraftResult CraftFromNotes(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe,
		const FCrafter& Crafter, const FCraftContext& Context, float ToolShare = 1.f, float ScaleDriftGrams = 0.f);

	// One recipe's page, as it reads right now.
	struct FPage
	{
		bool bKnown = false;                   // false: there is no such page, and nothing below is filled in
		int Made = 0;                          // by hand and from the notes
		float Best = 0.f;                      // by hand, 0 to 1
		float Usual = 0.f;
		int GoodOnesToGo = 0;                  // until it can be repeated from the notes
		float FromNotes = 0.f;                 // the finish a repeat would have; 0 until it's mastered
		float WorkMinutes = 0.f;               // at the player's skill
		bool bToolShowsSigns = false;          // its tool looks worn: the SignsLine of its DT_GearWear row says how
		const FKnownRecipe* Learned = nullptr; // how and when they learned it; null if they always knew it. Points into Known.
	};

	// Tool and ToolWear are the gear in the recipe's Tool column, or left as they come for none.
	FPage PageOf(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe, const FCrafter& Crafter,
		const FKnownRecipes& Known, const FLessons& Lessons, const GearSim::FGear& Tool = {}, const GearSim::FWear& ToolWear = {});

	// Whether the book gives the player away: it has a note on making product. ProductRecipes are
	// the DT_Recipes rows whose Family is Product. Dinner and repairs say nothing.
	bool IsEvidence(const FNotebook& Book, const FRules& Rules, const std::vector<std::string>& ProductRecipes);
}
