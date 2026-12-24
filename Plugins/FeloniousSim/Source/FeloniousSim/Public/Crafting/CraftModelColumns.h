// The number columns of DT_Recipes, DT_RecipeSteps and DT_CraftRules, and the skill
// curve columns of DT_SkillRules, in plain C++.
//
// Works like Growing/PlantModelColumns.h: each number the crafting model reads is
// listed once with its name and a sanity range. The automated tests use these lists
// to read the CSV files in Data/Crafting and fail on a missing, misspelled or
// out-of-range column. The ranges only catch typing mistakes; balance lives in the
// data tables. Tools/check-data.py checks the word columns and the links between tables.
//
// Adding a number column: add the field to the struct in CraftModel.h, add a line
// here, add it to the CSV, to the row struct in Data/row-structs.md and to TABLES in
// Tools/check-data.py. The tests say which of those steps is missing.

#pragma once

#include "Crafting/CraftModel.h"
#include "Growing/PlantModelColumns.h"

#include <cmath>

namespace CraftSim
{
	using PlantSim::CheckRanges;
	using PlantSim::TNumberColumn;

	// DT_Recipes: the row name is the recipe, then the word columns below, then these.
	inline constexpr TNumberColumn<FRecipe> RecipeNumberColumns[] = {
		{ "Input1Amount", &FRecipe::Input1Amount, 0.f, 1000.f },
		{ "Input2Amount", &FRecipe::Input2Amount, 0.f, 1000.f },
		{ "OutputAmount", &FRecipe::OutputAmount, 0.f, 1000.f },
		{ "ByproductAmount", &FRecipe::ByproductAmount, 0.f, 1000.f },
		{ "WorkMinutes", &FRecipe::WorkMinutes, 0.f, 1440.f },
		{ "QualityFloor", &FRecipe::QualityFloor, 0.f, 1.f },
		{ "Xp", &FRecipe::Xp, 0.f, 1000.f },
	};

	inline constexpr const char* RecipeTextColumns[] = {
		"Version", "DisplayName", "Family", "Station", "Tool", "Skill", "Input1", "Input2", "Output", "Byproduct", "Notes",
	};

	// DT_RecipeSteps: the row name is RecipeName_StepOrder, then the word columns below, then these.
	inline constexpr TNumberColumn<FStep> StepNumberColumns[] = {
		{ "Target", &FStep::Target, 0.f, 1000.f },
		{ "PerfectBand", &FStep::PerfectBand, 0.f, 1000.f },
		{ "Window", &FStep::Window, 0.0001f, 1000.f },
		{ "HazardBeyond", &FStep::HazardBeyond, 0.f, 1000.f },
		{ "QualityWeight", &FStep::QualityWeight, 0.f, 10.f },
		{ "Repeats", &FStep::Repeats, 0.f, 100.f },
	};

	inline constexpr const char* StepTextColumns[] = {
		"Version", "Recipe", "StepOrder", "DisplayName", "Control", "TargetSource", "Hazard", "bHazardRuinsOutput", "Notes",
	};

	// DT_CraftRules: the row name is the preset, then these.
	inline constexpr TNumberColumn<FRules> RulesNumberColumns[] = {
		{ "WindowScale", &FRules::WindowScale, 0.1f, 5.f },
		{ "HandfulGrams", &FRules::HandfulGrams, 0.1f, 50.f },
		{ "PinchGrams", &FRules::PinchGrams, 0.01f, 5.f },
		{ "CrumbGrams", &FRules::CrumbGrams, 0.001f, 1.f },
		{ "GrabVariation", &FRules::GrabVariation, 0.f, 0.95f },
		{ "WindowBonusPerLevel", &FRules::WindowBonusPerLevel, 0.f, 1.f },
		{ "SpeedBonusPerLevel", &FRules::SpeedBonusPerLevel, 0.f, 1.f },
		{ "RevealEdgesLevel", &FRules::RevealEdgesLevel, 0.f, 100.f },
		{ "RevealPerfectLevel", &FRules::RevealPerfectLevel, 0.f, 100.f },
		{ "NotebookVersion", &FRules::NotebookVersion, 1.f, 6.f },
		{ "NotebookUsualOver", &FRules::NotebookUsualOver, 1.f, 100.f },
		{ "NotebookGoodFinish", &FRules::NotebookGoodFinish, 0.f, 1.f },
		{ "NotebookMasterMinutes", &FRules::NotebookMasterMinutes, 1.f, 10000.f },
		{ "NotebookLoss", &FRules::NotebookLoss, 0.f, 0.5f },
	};

	// DT_SkillRules (Data/Progression): the skill curve every skill shares, one row per
	// preset, named by DT_GameRules' SkillRules column. The crafting model reads these
	// four columns into FRules (see ApplySkillCurve below).
	inline constexpr TNumberColumn<FRules> SkillCurveColumns[] = {
		{ "SkillXpScale", &FRules::SkillXpScale, 0.f, 10.f },
		{ "XpFirstLevel", &FRules::XpFirstLevel, 1.f, 100000.f },
		{ "XpGrowth", &FRules::XpGrowth, 1.f, 5.f },
		{ "MaxSkillLevel", &FRules::MaxSkillLevel, 0.f, 100.f },
	};

	// The rest of DT_SkillRules: practice limits for skills by doing (repeats, the
	// self-taught cap, lessons, rust and practice in prison). The skill model reads them
	// (Progression/SkillModelColumns.h); they are listed here so this header check still
	// knows every column. docs/design/progression.md says what each one does.
	inline constexpr const char* SkillRulesOtherColumns[] = {
		"RepeatsBeforeFalloff", "RepeatFalloff", "SelfTaughtCap", "AboveCapShare", "LessonCapRaise",
		"RustAfterDays", "RustPercentPerDay", "InsideDaysPerYear", "SkippedSentenceShare", "Notes",
	};

	// Copies a preset's skill curve (read from DT_SkillRules into Curve) into its
	// crafting rules (read from DT_CraftRules), so the crafting model sees one FRules.
	inline FRules ApplySkillCurve(FRules Rules, const FRules& Curve)
	{
		for (const TNumberColumn<FRules>& Column : SkillCurveColumns)
		{
			Rules.*(Column.Member) = Curve.*(Column.Member);
		}
		return Rules;
	}

	template <typename TReport>
	int ValidateSkillCurve(const FRules& Curve, TReport&& Report)
	{
		int Problems = CheckRanges(Curve, SkillCurveColumns, Report);
		if (std::floor(Curve.MaxSkillLevel) != Curve.MaxSkillLevel)
		{
			Report("MaxSkillLevel", "must be a whole number");
			++Problems;
		}
		return Problems;
	}

	template <typename TReport>
	int ValidateRules(const FRules& Rules, TReport&& Report)
	{
		int Problems = CheckRanges(Rules, RulesNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Rules.CrumbGrams < Rules.PinchGrams, "CrumbGrams", "must be smaller than PinchGrams");
		Require(Rules.PinchGrams < Rules.HandfulGrams, "PinchGrams", "must be smaller than HandfulGrams");
		Require(Rules.RevealEdgesLevel <= Rules.RevealPerfectLevel, "RevealEdgesLevel",
			"must not be above RevealPerfectLevel: the edges show before the perfect band");
		return Problems;
	}

	template <typename TReport>
	int ValidateStep(const FStep& Step, TReport&& Report)
	{
		int Problems = CheckRanges(Step, StepNumberColumns, Report);
		const auto Require = [&Problems, &Report](bool bOk, const char* Column, const char* Problem)
		{
			if (!bOk)
			{
				Report(Column, Problem);
				++Problems;
			}
		};
		Require(Step.PerfectBand < Step.Window, "PerfectBand", "must be smaller than Window");
		Require(Step.HazardBeyond == 0.f || Step.HazardBeyond > Step.PerfectBand, "HazardBeyond",
			"must be bigger than PerfectBand, or a perfect step sets off the hazard");
		Require(!IsMeasured(Step.Control) || Step.HazardBeyond == 0.f, "HazardBeyond",
			"must be 0 on a Weight step: weighing is a measurement");
		Require(Step.TargetSource != ETargetSource::Order || IsMeasured(Step.Control), "TargetSource",
			"can be Order only on a Weight step");
		Require(!Step.bHazardRuinsOutput || Step.HazardBeyond > 0.f, "bHazardRuinsOutput",
			"is True on a step that has no hazard");
		Require(Step.HazardBeyond == 0.f || Step.Hazard >= 0, "Hazard",
			"must name a row of DT_HeatEvents when HazardBeyond is set, or nobody hears it");
		Require(Step.Hazard < 0 || Step.HazardBeyond > 0.f, "HazardBeyond",
			"must be above 0 on a step with a Hazard, or it never goes off");
		return Problems;
	}

	template <typename TReport>
	int ValidateRecipe(const FRecipe& Recipe, TReport&& Report)
	{
		int Problems = CheckRanges(Recipe, RecipeNumberColumns, Report);
		if (Recipe.StepCount < 1 || Recipe.StepCount > MaxSteps)
		{
			Report("StepOrder", "a recipe needs 1 to 4 steps in DT_RecipeSteps");
			++Problems;
		}
		for (int Index = 0; Index < Recipe.StepCount && Index < MaxSteps; ++Index)
		{
			Problems += ValidateStep(Recipe.Steps[Index], Report);
		}
		return Problems;
	}
}
