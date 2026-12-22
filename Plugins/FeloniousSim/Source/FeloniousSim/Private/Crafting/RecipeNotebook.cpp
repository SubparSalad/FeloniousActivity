// The player's recipe notebook, in plain C++. See RecipeNotebook.h for the overview.
// No Unreal headers here: this file also builds in the automated tests.

#include "Crafting/RecipeNotebook.h"

#include "../Saving/RowNames.h"

#include <cmath>

namespace CraftSim
{
	namespace
	{
		float Clamp01(float Value)
		{
			// Written so that a NaN becomes 0.
			return Value > 0.f ? (Value < 1.f ? Value : 1.f) : 0.f;
		}

		// Moves an average over about the last Over results one result on. Count includes this one, so the
		// first few are a plain average.
		void Average(float& Usual, float Latest, int Count, float Over)
		{
			const float Results = static_cast<float>(Count) < Over ? static_cast<float>(Count) : Over;
			Usual += (Latest - Usual) / (Results > 1.f ? Results : 1.f);
		}

		FNote& PageFor(FNotebook& Book, const char* Recipe)
		{
			for (FNote& Note : Book)
			{
				if (SaveSim::SameRowName(Note.Recipe, Recipe))
				{
					return Note;
				}
			}
			Book.emplace_back();
			Book.back().Recipe = Recipe;
			return Book.back();
		}
	}

	FRules NotebookInVersion(FRules Rules, int DemoVersion)
	{
		Rules.bNotebook = Rules.NotebookVersion > 0.f && static_cast<float>(DemoVersion) >= Rules.NotebookVersion;
		return Rules;
	}

	const FNote* FindNote(const FNotebook& Book, const char* Recipe)
	{
		for (const FNote& Note : Book)
		{
			if (Recipe != nullptr && SaveSim::SameRowName(Note.Recipe, Recipe))
			{
				return &Note;
			}
		}
		return nullptr;
	}

	void WriteDown(FNotebook& Book, const FRules& Rules, const char* Recipe, const FCraftResult& Result)
	{
		if (!Rules.bNotebook || Recipe == nullptr || *Recipe == '\0')
		{
			return;
		}
		FNote& Note = PageFor(Book, Recipe);
		if (Result.bFromNotes)
		{
			++Note.FromNotes;
			return;
		}
		const float Finish = Clamp01(Result.Finish);
		++Note.ByHand;
		Note.Good += Finish >= Rules.NotebookGoodFinish ? 1 : 0;
		Note.Best = Finish > Note.Best ? Finish : Note.Best;
		Average(Note.Usual, Finish, Note.ByHand, Rules.NotebookUsualOver);
		Average(Note.UsualGrip, Clamp01(Result.Grip), Note.ByHand, Rules.NotebookUsualOver);
	}

	int GoodOnesToGo(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe)
	{
		const float Minutes = Recipe.WorkMinutes > 1.f ? Recipe.WorkMinutes : 1.f;
		const int Needed = 1 + static_cast<int>(std::ceil(Rules.NotebookMasterMinutes / Minutes));
		const FNote* Note = FindNote(Book, Name);
		const int ToGo = Needed - (Note != nullptr ? Note->Good : 0);
		return ToGo > 0 ? ToGo : 0;
	}

	ECraftCheck CheckCanRepeat(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe, const FCraftContext& Context)
	{
		const ECraftCheck ByHand = CheckCanCraft(Recipe, Context);
		if (ByHand != ECraftCheck::Ok)
		{
			return ByHand;
		}
		return Rules.bNotebook && GoodOnesToGo(Book, Rules, Name, Recipe) == 0 ? ECraftCheck::Ok : ECraftCheck::NotMastered;
	}

	FCraftResult CraftFromNotes(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe,
		const FCrafter& Crafter, const FCraftContext& Context, float ToolShare, float ScaleDriftGrams)
	{
		const FNote* Found = FindNote(Book, Name);
		const FNote Note = Found != nullptr ? *Found : FNote{};

		// The score every step needs for the whole craft to finish a little below the usual.
		const float Floor = Clamp01(Recipe.QualityFloor);
		const float Score = Floor < 1.f ? Clamp01((Note.Usual - Rules.NotebookLoss - Floor) / (1.f - Floor)) : 1.f;

		// Hands that miss by just that much when they and the tool are in their usual shape. They fall short,
		// so nothing is ever overdone, but on the scale they err on the heavy side: nobody complains about that.
		const int Level = SkillLevelOf(Crafter, Rules, Recipe.Skill);
		float Values[MaxSteps] = {};
		for (int Index = 0; Index < MaxSteps; ++Index)
		{
			const FStep& Step = Recipe.Steps[Index];
			const float Miss = Score < 1.f ? Step.PerfectBand + (1.f - Score) * (Step.Window - Step.PerfectBand) : 0.f;
			const float Target = TargetFor(Step, Context.OrderGrams);
			if (IsMeasured(Step.Control))
			{
				Values[Index] = Target + Miss;
				if (Step.TargetSource == ETargetSource::Order)
				{
					// What the scale reads. A drifted one reads too much, so that is missing from the pan.
					Values[Index] -= std::isfinite(ScaleDriftGrams) ? ScaleDriftGrams : 0.f;
					const bool bFromStock = Recipe.WeighedInput >= 0 && Recipe.WeighedInput < MaxInputs;
					const float OnHand = bFromStock ? Context.InputsOnHand[Recipe.WeighedInput] : Values[Index];
					Values[Index] = Values[Index] < OnHand ? Values[Index] : OnHand;
				}
			}
			else
			{
				const float Short = Target - Miss * WindowMultiplier(Rules, Step.Control, Level, 1.f);
				Values[Index] = Short > 0.f ? Short : 0.f;
			}
		}

		// Worse hands or a worse tool than usual narrow the steps, as they do by hand. Better ones change nothing.
		const float Grip = Clamp01(Crafter.Steadiness) * Clamp01(ToolShare);
		FCrafter Hands = Crafter;
		Hands.Steadiness = Grip < Note.UsualGrip ? Grip / Note.UsualGrip : 1.f;

		FCraftResult Result = Craft(Recipe, Rules, Hands, Values, MaxSteps, Context.OrderGrams);
		Result.Grip = Grip;
		Result.bFromNotes = true;
		Result.XpGained = 0.f;
		return Result;
	}

	FPage PageOf(const FNotebook& Book, const FRules& Rules, const char* Name, const FRecipe& Recipe, const FCrafter& Crafter,
		const FKnownRecipes& Known, const FLessons& Lessons, const GearSim::FGear& Tool, const GearSim::FWear& ToolWear)
	{
		FPage Page;
		if (!Rules.bNotebook || !Knows(Known, Lessons, Name))
		{
			return Page;
		}
		Page.bKnown = true;
		if (const FNote* Note = FindNote(Book, Name))
		{
			Page.Made = Note->ByHand + Note->FromNotes;
			Page.Best = Note->Best;
			Page.Usual = Note->Usual;
		}
		Page.GoodOnesToGo = GoodOnesToGo(Book, Rules, Name, Recipe);
		if (Page.GoodOnesToGo == 0)
		{
			// The finish doesn't depend on the size of the order, so any order will do, with plenty in stock.
			FCraftContext Plenty;
			Plenty.OrderGrams = 1.f;
			for (float& OnHand : Plenty.InputsOnHand)
			{
				OnHand = 1000.f;
			}
			Page.FromNotes = CraftFromNotes(Book, Rules, Name, Recipe, Crafter, Plenty, GearSim::EffectShare(Tool, ToolWear)).Finish;
		}
		Page.WorkMinutes = WorkMinutesAt(Recipe, Rules, SkillLevelOf(Crafter, Rules, Recipe.Skill));
		Page.bToolShowsSigns = GearSim::ShowsSigns(Tool, ToolWear);
		Page.Learned = HowLearned(Known, Name);
		return Page;
	}

	bool IsEvidence(const FNotebook& Book, const FRules& Rules, const std::vector<std::string>& ProductRecipes)
	{
		for (const std::string& Recipe : ProductRecipes)
		{
			if (Rules.bNotebook && FindNote(Book, Recipe.c_str()) != nullptr)
			{
				return true;
			}
		}
		return false;
	}
}
