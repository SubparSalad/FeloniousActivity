// Reads the skill tables in Data/Progression for the tests, the same files Unreal
// imports: DT_Skills, DT_SkillRules, DT_SkillXp, DT_SkillMilestones and
// DT_CaughtCarryover. The number columns of DT_SkillRules are checked against
// SkillModelColumns.h; every name column must be one the model knows.

#pragma once

#include "EconomyData.h"
#include "PlantData.h"

#include "Progression/Carryover.h"
#include "Progression/SkillModel.h"
#include "Progression/SkillModelColumns.h"

#include <iterator>
#include <set>
#include <string>
#include <vector>

namespace SimTest
{
	struct FSkillDataLoad
	{
		SkillSim::FData Data;
		std::string RulesRow; // the row of DT_SkillRules it plays by
		int DemoVersion = 0;
		std::vector<std::string> Problems;
	};

	// A cell that must be one of a list of names. Returns its index, or 0 after reporting a problem.
	inline int SkillNameCell(const FTableReader& Table, const std::vector<std::string>& Row, const char* Column,
		const char* const* Names, int Count)
	{
		const std::string Text = Table.Text(Row, Column);
		for (int Index = 0; Index < Count; ++Index)
		{
			if (Text == Names[Index])
			{
				return Index;
			}
		}
		Table.Problems->push_back(Table.FileName + " row " + Row[0] + ": " + Column + " '" + Text + "' isn't one the skill model knows");
		return 0;
	}

	inline bool SkillRowInBuild(const FTableReader& Table, const std::vector<std::string>& Row, const SkillSim::FContent& Content)
	{
		return SkillSim::IsInBuild(Content, Table.Whole(Row, "Version"),
			static_cast<SkillSim::ERelease>(SkillNameCell(Table, Row, "Release", SkillSim::ReleaseNames, SkillSim::ReleaseCount)));
	}

	// The skills for one row of DT_SkillRules and the rows a build loads.
	inline FSkillDataLoad LoadSkillData(const std::string& DataFolder, const std::string& RulesRow, const SkillSim::FContent& Content)
	{
		using namespace SkillSim;
		FSkillDataLoad Out;
		Out.RulesRow = RulesRow;
		Out.DemoVersion = Content.DemoVersion;
		std::vector<std::string>& Problems = Out.Problems;

		const FTableReader Rules = OpenTable(DataFolder, "Progression/DT_SkillRules.csv", Problems);
		CheckHeader(Rules.Table, std::vector<std::string>(std::begin(RulesTextColumns), std::end(RulesTextColumns)), RulesNumberColumns,
			Rules.FileName, Problems);
		bool bFound = false;
		for (const std::vector<std::string>& Row : Rules.Table.Rows)
		{
			FRules Entry;
			const std::string Where = Rules.FileName + " row " + Row[0];
			ReadNumbers(Rules.Table, Row, RulesNumberColumns, Entry, Where, Problems);
			ValidateRules(Entry, [&Problems, &Where](const char* Column, const char* Problem)
			{
				Problems.push_back(Where + ": " + Column + " " + Problem);
			});
			if (Row[0] == RulesRow)
			{
				Out.Data.Rules = Entry;
				bFound = true;
			}
		}
		if (!bFound)
		{
			Problems.push_back(Rules.FileName + ": has no row " + RulesRow);
		}

		const FTableReader Skills = OpenTable(DataFolder, "Progression/DT_Skills.csv", Problems);
		std::set<std::string> SkillRows;
		for (const std::vector<std::string>& Row : Skills.Table.Rows)
		{
			SkillRows.insert(Row[0]);
			for (int Index = 0; Index < SkillCount; ++Index)
			{
				if (Row[0] == SkillNames[Index])
				{
					Out.Data.bSkillActive[Index] = SkillRowInBuild(Skills, Row, Content);
				}
			}
		}
		if (SkillRows != std::set<std::string>(std::begin(SkillNames), std::end(SkillNames)))
		{
			Problems.push_back(Skills.FileName + ": its rows aren't exactly the skills the model knows (ESkill in SkillModel.h)");
		}

		const FTableReader Xp = OpenTable(DataFolder, "Progression/DT_SkillXp.csv", Problems);
		for (const std::vector<std::string>& Row : Xp.Table.Rows)
		{
			FSource Source;
			Source.Name = Row[0];
			Source.bActive = SkillRowInBuild(Xp, Row, Content);
			Source.bAnySkill = Xp.Text(Row, "Skill") == "Any";
			if (!Source.bAnySkill)
			{
				Source.Skill = static_cast<ESkill>(SkillNameCell(Xp, Row, "Skill", SkillNames, SkillCount));
			}
			Source.Kind = static_cast<EXpKind>(SkillNameCell(Xp, Row, "Kind", XpKindNames, XpKindCount));
			Source.Source = Xp.Text(Row, "Source");
			Source.Xp = static_cast<float>(Xp.Number(Row, "Xp"));
			Source.TypicalPerDay = static_cast<float>(Xp.Number(Row, "TypicalPerDay"));
			Source.bInside = Xp.Text(Row, "bInside") == "True";
			Out.Data.Sources.push_back(Source);
		}

		const FTableReader Milestones = OpenTable(DataFolder, "Progression/DT_SkillMilestones.csv", Problems);
		for (const std::vector<std::string>& Row : Milestones.Table.Rows)
		{
			FMilestone Milestone;
			Milestone.Name = Row[0];
			Milestone.bActive = SkillRowInBuild(Milestones, Row, Content);
			Milestone.Skill = static_cast<ESkill>(SkillNameCell(Milestones, Row, "Skill", SkillNames, SkillCount));
			Milestone.Level = Milestones.Whole(Row, "Level");
			Milestone.Effect = static_cast<EEffect>(SkillNameCell(Milestones, Row, "Effect", EffectNames, EffectCount));
			Milestone.Amount = static_cast<float>(Milestones.Number(Row, "Amount"));
			Milestone.Target = Milestones.Text(Row, "Target");
			Milestone.PlayerText = Milestones.Text(Row, "PlayerText");
			Out.Data.Milestones.push_back(Milestone);
		}

		for (const std::string& Problem : ValidateData(Out.Data))
		{
			Problems.push_back(Problem);
		}
		return Out;
	}

	// The skills as a DT_GameRules preset plays them.
	inline FSkillDataLoad LoadSkillDataForPreset(const std::string& DataFolder, const std::string& Preset)
	{
		std::vector<std::string> Problems;
		const FTableReader Game = OpenTable(DataFolder, "Core/DT_GameRules.csv", Problems);
		for (const std::vector<std::string>& Row : Game.Table.Rows)
		{
			if (Row[0] == Preset)
			{
				SkillSim::FContent Content;
				Content.DemoVersion = Game.Whole(Row, "DemoVersion");
				return LoadSkillData(DataFolder, Game.Text(Row, "SkillRules"), Content);
			}
		}
		FSkillDataLoad Missing;
		Missing.Problems = Problems;
		Missing.Problems.push_back("DT_GameRules has no row " + Preset);
		return Missing;
	}

	inline SkillSim::FCarryover LoadCarryover(const std::string& DataFolder, std::vector<std::string>& Problems)
	{
		using namespace SkillSim;
		FCarryover Out;
		const FTableReader Table = OpenTable(DataFolder, "Progression/DT_CaughtCarryover.csv", Problems);
		std::set<std::string> Rows;
		for (const std::vector<std::string>& Row : Table.Table.Rows)
		{
			Rows.insert(Row[0]);
			for (int Holding = 0; Holding < HoldingCount; ++Holding)
			{
				for (int Outcome = 0; Row[0] == HoldingNames[Holding] && Outcome < OutcomeCount; ++Outcome)
				{
					Out.KeepPercent[Holding][Outcome] = static_cast<float>(Table.Number(Row, OutcomeNames[Outcome]));
				}
			}
		}
		if (Rows != std::set<std::string>(std::begin(HoldingNames), std::end(HoldingNames)))
		{
			Problems.push_back(Table.FileName + ": its rows aren't exactly the holdings the model knows (EHolding in Carryover.h)");
		}
		for (const std::string& Problem : ValidateCarryover(Out))
		{
			Problems.push_back(Problem);
		}
		return Out;
	}
}
