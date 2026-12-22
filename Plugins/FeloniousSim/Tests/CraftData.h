// Reads the crafting tables in Data/Crafting for the tests, plus the rows of other
// tables the crafting tests lean on (gear, bag sizes, customers, game rules, and the
// skill curve in Data/Progression/DT_SkillRules). The
// number columns are checked against CraftModelColumns.h, so a typo in a CSV header
// fails the tests instead of quietly becoming a zero in the game.

#pragma once

#include "PlantData.h"

#include "Crafting/CraftModel.h"
#include "Crafting/CraftModelColumns.h"
#include "Heat/HeatModel.h"

#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	// A table read as text: row name -> column -> cell.
	using FTextRows = std::map<std::string, std::map<std::string, std::string>>;

	inline FTextRows ReadTextRows(const std::string& Path, std::vector<std::string>& Problems)
	{
		const FCsvTable Table = ReadCsv(Path);
		Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
		FTextRows Rows;
		for (const std::vector<std::string>& Row : Table.Rows)
		{
			std::map<std::string, std::string>& Cells = Rows[Row[0]];
			for (size_t Index = 1; Index < Table.Header.size() && Index < Row.size(); ++Index)
			{
				Cells[Table.Header[Index]] = Row[Index];
			}
		}
		return Rows;
	}

	struct FCraftRecipeRow
	{
		std::string Name;
		std::string Family;
		std::string Station;
		std::string Tool;
		std::string Inputs[CraftSim::MaxInputs];
		std::string Output;
		std::string Byproduct;
		std::string Hazards[CraftSim::MaxSteps];
		int Version = 0;
		CraftSim::FRecipe Recipe;
	};

	struct FCraftData
	{
		std::map<std::string, CraftSim::FRules> Rules;       // DT_CraftRules rows, curve numbers still 0
		std::map<std::string, CraftSim::FRules> SkillCurves; // DT_SkillRules rows: only the four curve numbers are set
		std::map<std::string, FCraftRecipeRow> Recipes;
		std::vector<std::string> RecipeOrder;
		FTextRows Items;
		std::map<std::string, int> ItemHeat; // DT_CraftItems rows whose HeatIfBinned isn't None: the HeatSim::EHeatEvent
		FTextRows Equipment;
		FTextRows PackageSizes;
		FTextRows Customers;
		FTextRows GameRules;
		std::vector<std::string> Problems;

		const CraftSim::FRecipe& Recipe(const std::string& Name) const
		{
			static const CraftSim::FRecipe Missing{};
			auto Found = Recipes.find(Name);
			return Found != Recipes.end() ? Found->second.Recipe : Missing;
		}

		const CraftSim::FRules& RulesRow(const std::string& Name) const
		{
			static const CraftSim::FRules Missing{};
			auto Found = Rules.find(Name);
			return Found != Rules.end() ? Found->second : Missing;
		}

		// The rules the crafting model plays by: a DT_CraftRules row with the skill
		// curve of a DT_SkillRules row, the way the game joins the two rows DT_GameRules names.
		CraftSim::FRules RulesFor(const std::string& CraftRow, const std::string& SkillRow) const
		{
			static const CraftSim::FRules Missing{};
			auto Curve = SkillCurves.find(SkillRow);
			return CraftSim::ApplySkillCurve(RulesRow(CraftRow), Curve != SkillCurves.end() ? Curve->second : Missing);
		}

		// A number cell from one of the text tables, or 0 if it isn't there.
		static float Number(const FTextRows& Table, const std::string& Row, const std::string& Column)
		{
			float Value = 0.f;
			auto FoundRow = Table.find(Row);
			if (FoundRow == Table.end())
			{
				return 0.f;
			}
			auto FoundCell = FoundRow->second.find(Column);
			return FoundCell != FoundRow->second.end() && ParseNumber(FoundCell->second, Value) ? Value : 0.f;
		}

		// The heat event an item raises in the building's bin, or -1 for none.
		int HeatIfBinned(const std::string& Item) const
		{
			auto Found = ItemHeat.find(Item);
			return Found != ItemHeat.end() ? Found->second : -1;
		}

		static std::string Text(const FTextRows& Table, const std::string& Row, const std::string& Column)
		{
			auto FoundRow = Table.find(Row);
			if (FoundRow == Table.end())
			{
				return "";
			}
			auto FoundCell = FoundRow->second.find(Column);
			return FoundCell != FoundRow->second.end() ? FoundCell->second : "";
		}
	};

	inline bool ParseControl(const std::string& Text, CraftSim::EControl& Out)
	{
		using CraftSim::EControl;
		const std::pair<const char*, EControl> Names[] = {
			{ "Weight", EControl::Weight }, { "Trim", EControl::Trim }, { "Force", EControl::Force },
			{ "Finish", EControl::Finish }, { "Time", EControl::Time },
		};
		for (const auto& [Name, Value] : Names)
		{
			if (Text == Name)
			{
				Out = Value;
				return true;
			}
		}
		return false;
	}

	inline bool ParseSkill(const std::string& Text, CraftSim::ESkill& Out)
	{
		using CraftSim::ESkill;
		const std::pair<const char*, ESkill> Names[] = {
			{ "None", ESkill::None }, { "PostHarvest", ESkill::PostHarvest },
			{ "Engineering", ESkill::Engineering }, { "Chemistry", ESkill::Chemistry },
		};
		for (const auto& [Name, Value] : Names)
		{
			if (Text == Name)
			{
				Out = Value;
				return true;
			}
		}
		return false;
	}

	// A cell that names a row of DT_HeatEvents: the HeatSim::EHeatEvent, or -1 for None.
	inline int HeatEventNamed(const std::string& Text, const std::string& Where, std::vector<std::string>& Problems)
	{
		const int Event = HeatSim::FindName(HeatSim::EventNames, HeatSim::EventCount, Text.c_str());
		if (Event < 0 && Text != "None")
		{
			Problems.push_back(Where + ": '" + Text + "' isn't a heat event the heat model knows");
		}
		return Event;
	}

	inline FCraftData LoadCraftData(const std::string& DataFolder)
	{
		FCraftData Data;
		const auto Report = [&Data](const std::string& Where)
		{
			return [&Data, Where](const char* Column, const char* Problem)
			{
				Data.Problems.push_back(Where + ": " + Column + " " + Problem);
			};
		};

		Data.Items = ReadTextRows(DataFolder + "/Crafting/DT_CraftItems.csv", Data.Problems);
		for (const auto& [Name, Cells] : Data.Items)
		{
			// A session replayed with the tables of an older commit (Tools/replay-session.sh --tables)
			// may not have this column yet. Tools/check-data.py makes sure today's table does.
			auto Found = Cells.find("HeatIfBinned");
			const int Event = Found != Cells.end() ? HeatEventNamed(Found->second, "DT_CraftItems.csv row " + Name + ": HeatIfBinned", Data.Problems) : -1;
			if (Event >= 0)
			{
				Data.ItemHeat[Name] = Event;
			}
		}
		Data.Equipment = ReadTextRows(DataFolder + "/Growing/DT_Equipment.csv", Data.Problems);
		Data.PackageSizes = ReadTextRows(DataFolder + "/Economy/DT_PackageSizes.csv", Data.Problems);
		Data.Customers = ReadTextRows(DataFolder + "/Economy/DT_Customers.csv", Data.Problems);
		Data.GameRules = ReadTextRows(DataFolder + "/Core/DT_GameRules.csv", Data.Problems);

		// DT_CraftRules
		const std::string RulesFile = "DT_CraftRules.csv";
		const FCsvTable RulesTable = ReadCsv(DataFolder + "/Crafting/" + RulesFile);
		Data.Problems.insert(Data.Problems.end(), RulesTable.Problems.begin(), RulesTable.Problems.end());
		CheckHeader(RulesTable, {}, CraftSim::RulesNumberColumns, RulesFile, Data.Problems);
		for (const std::vector<std::string>& Row : RulesTable.Rows)
		{
			CraftSim::FRules Entry;
			const std::string Where = RulesFile + " row " + Row[0];
			ReadNumbers(RulesTable, Row, CraftSim::RulesNumberColumns, Entry, Where, Data.Problems);
			CraftSim::ValidateRules(Entry, Report(Where));
			if (Data.Rules.count(Row[0]) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.Rules[Row[0]] = Entry;
		}

		// DT_SkillRules, in Data/Progression: the skill curve.
		const std::string SkillRulesFile = "DT_SkillRules.csv";
		const FCsvTable SkillRulesTable = ReadCsv(DataFolder + "/Progression/" + SkillRulesFile);
		Data.Problems.insert(Data.Problems.end(), SkillRulesTable.Problems.begin(), SkillRulesTable.Problems.end());
		const std::vector<std::string> SkillRulesText(std::begin(CraftSim::SkillRulesOtherColumns), std::end(CraftSim::SkillRulesOtherColumns));
		CheckHeader(SkillRulesTable, SkillRulesText, CraftSim::SkillCurveColumns, SkillRulesFile, Data.Problems);
		for (const std::vector<std::string>& Row : SkillRulesTable.Rows)
		{
			CraftSim::FRules Entry;
			const std::string Where = SkillRulesFile + " row " + Row[0];
			ReadNumbers(SkillRulesTable, Row, CraftSim::SkillCurveColumns, Entry, Where, Data.Problems);
			CraftSim::ValidateSkillCurve(Entry, Report(Where));
			if (Data.SkillCurves.count(Row[0]) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.SkillCurves[Row[0]] = Entry;
		}

		// DT_Recipes
		const std::string RecipesFile = "DT_Recipes.csv";
		const FCsvTable Recipes = ReadCsv(DataFolder + "/Crafting/" + RecipesFile);
		Data.Problems.insert(Data.Problems.end(), Recipes.Problems.begin(), Recipes.Problems.end());
		const std::vector<std::string> RecipeText(std::begin(CraftSim::RecipeTextColumns), std::end(CraftSim::RecipeTextColumns));
		CheckHeader(Recipes, RecipeText, CraftSim::RecipeNumberColumns, RecipesFile, Data.Problems);
		const auto Cell = [](const FCsvTable& Table, const std::vector<std::string>& Row, const char* Column)
		{
			const int Index = ColumnIndex(Table, Column);
			return Index > 0 && Index < static_cast<int>(Row.size()) ? Row[static_cast<size_t>(Index)] : std::string();
		};
		for (const std::vector<std::string>& Row : Recipes.Rows)
		{
			FCraftRecipeRow Entry;
			Entry.Name = Row[0];
			const std::string Where = RecipesFile + " row " + Entry.Name;
			ReadNumbers(Recipes, Row, CraftSim::RecipeNumberColumns, Entry.Recipe, Where, Data.Problems);
			float Version = 0.f;
			ParseNumber(Cell(Recipes, Row, "Version"), Version);
			Entry.Version = static_cast<int>(Version);
			Entry.Family = Cell(Recipes, Row, "Family");
			Entry.Station = Cell(Recipes, Row, "Station");
			Entry.Tool = Cell(Recipes, Row, "Tool");
			Entry.Inputs[0] = Cell(Recipes, Row, "Input1");
			Entry.Inputs[1] = Cell(Recipes, Row, "Input2");
			Entry.Output = Cell(Recipes, Row, "Output");
			Entry.Byproduct = Cell(Recipes, Row, "Byproduct");
			if (!ParseSkill(Cell(Recipes, Row, "Skill"), Entry.Recipe.Skill))
			{
				Data.Problems.push_back(Where + ": Skill must be None, PostHarvest, Engineering or Chemistry");
			}
			if (Data.Recipes.count(Entry.Name) != 0)
			{
				Data.Problems.push_back(Where + ": the row name is used twice");
			}
			Data.RecipeOrder.push_back(Entry.Name);
			Data.Recipes[Entry.Name] = Entry;
		}

		// DT_RecipeSteps, slotted into their recipes by StepOrder.
		const std::string StepsFile = "DT_RecipeSteps.csv";
		const FCsvTable Steps = ReadCsv(DataFolder + "/Crafting/" + StepsFile);
		Data.Problems.insert(Data.Problems.end(), Steps.Problems.begin(), Steps.Problems.end());
		const std::vector<std::string> StepText(std::begin(CraftSim::StepTextColumns), std::end(CraftSim::StepTextColumns));
		CheckHeader(Steps, StepText, CraftSim::StepNumberColumns, StepsFile, Data.Problems);
		std::map<std::string, std::vector<bool>> Filled;
		for (const std::vector<std::string>& Row : Steps.Rows)
		{
			const std::string Where = StepsFile + " row " + Row[0];
			const std::string RecipeName = Cell(Steps, Row, "Recipe");
			auto Found = Data.Recipes.find(RecipeName);
			if (Found == Data.Recipes.end())
			{
				Data.Problems.push_back(Where + ": Recipe '" + RecipeName + "' is not in DT_Recipes");
				continue;
			}
			float Order = 0.f;
			if (!ParseNumber(Cell(Steps, Row, "StepOrder"), Order) || Order < 1.f || Order > static_cast<float>(CraftSim::MaxSteps))
			{
				Data.Problems.push_back(Where + ": StepOrder must be a whole number from 1 to 4");
				continue;
			}
			const int Slot = static_cast<int>(Order) - 1;
			std::vector<bool>& Used = Filled[RecipeName];
			Used.resize(CraftSim::MaxSteps, false);
			if (Used[static_cast<size_t>(Slot)])
			{
				Data.Problems.push_back(Where + ": another step of " + RecipeName + " has the same StepOrder");
			}
			Used[static_cast<size_t>(Slot)] = true;

			CraftSim::FStep Step;
			ReadNumbers(Steps, Row, CraftSim::StepNumberColumns, Step, Where, Data.Problems);
			if (!ParseControl(Cell(Steps, Row, "Control"), Step.Control))
			{
				Data.Problems.push_back(Where + ": Control '" + Cell(Steps, Row, "Control") + "' is not one the model knows");
			}
			const std::string Source = Cell(Steps, Row, "TargetSource");
			if (Source == "Order")
			{
				Step.TargetSource = CraftSim::ETargetSource::Order;
			}
			else if (Source != "Fixed")
			{
				Data.Problems.push_back(Where + ": TargetSource must be Fixed or Order");
			}
			const std::string Ruins = Cell(Steps, Row, "bHazardRuinsOutput");
			Step.bHazardRuinsOutput = Ruins == "True";
			if (Ruins != "True" && Ruins != "False")
			{
				Data.Problems.push_back(Where + ": bHazardRuinsOutput must be True or False");
			}
			FCraftRecipeRow& Recipe = Found->second;
			Recipe.Hazards[Slot] = Cell(Steps, Row, "Hazard");
			Step.Hazard = HeatEventNamed(Recipe.Hazards[Slot], Where + ": Hazard", Data.Problems);
			Recipe.Recipe.Steps[Slot] = Step;
			Recipe.Recipe.StepCount = Recipe.Recipe.StepCount > Slot + 1 ? Recipe.Recipe.StepCount : Slot + 1;
		}

		for (const std::string& Name : Data.RecipeOrder)
		{
			FCraftRecipeRow& Entry = Data.Recipes[Name];
			const std::string Where = RecipesFile + " row " + Name;
			const std::vector<bool>& Used = Filled[Name];
			for (int Slot = 0; Slot < Entry.Recipe.StepCount; ++Slot)
			{
				if (Slot >= static_cast<int>(Used.size()) || !Used[static_cast<size_t>(Slot)])
				{
					Data.Problems.push_back(Where + ": step " + std::to_string(Slot + 1) + " is missing from DT_RecipeSteps");
				}
			}
			// The input a Weight step measures out to the order: a Grams item with no fixed amount.
			const float Amounts[CraftSim::MaxInputs] = { Entry.Recipe.Input1Amount, Entry.Recipe.Input2Amount };
			for (int Input = 0; Input < CraftSim::MaxInputs; ++Input)
			{
				if (Entry.Inputs[Input] != "None" && Amounts[Input] == 0.f
					&& FCraftData::Text(Data.Items, Entry.Inputs[Input], "Unit") == "Grams")
				{
					Entry.Recipe.WeighedInput = Input;
				}
			}
			// Checks the recipe's numbers and every one of its steps.
			CraftSim::ValidateRecipe(Entry.Recipe, Report(Where));
		}
		return Data;
	}
}
