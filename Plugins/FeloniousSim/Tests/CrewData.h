// Reads the crew's numbers for the tests: the five tables in Data/Crew, the same
// files Unreal will import, for one row of DT_CrewRules, plus the columns the crew
// borrows from other tables (the start weekday and the night's hours from
// DT_GameRules, the skill curve from DT_SkillRules). Rows from a later release
// than the rules row's are left out, as the game will do.
//
// Every role, loyalty event, heat event and weekday is matched to a name in
// CrewModel.h or HeatModel.h, so a typo in a table fails the tests instead of
// quietly doing nothing in the game.

#pragma once

#include "CaseData.h" // the cell readers and the releases' names
#include "Crew/CrewModel.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	struct FCrewDataLoad
	{
		CrewSim::FData Data;
		std::string RulesRow;                  // the DT_CrewRules row, or None
		std::vector<std::string> HireNames;    // DT_CrewHires row names, by index into Data.Hires
		std::vector<std::string> MistakeNames; // DT_CrewMistakes row names, by index into Data.Mistakes
		std::vector<std::string> Problems;

		int HireRow(const std::string& Name) const
		{
			for (size_t Index = 0; Index < HireNames.size(); ++Index)
			{
				if (HireNames[Index] == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	};

	namespace CrewDataDetail
	{
		inline FCsvTable Read(const std::string& DataFolder, const std::string& File, std::vector<std::string>& Problems)
		{
			FCsvTable Table = ReadCsv(DataFolder + "/" + File);
			Problems.insert(Problems.end(), Table.Problems.begin(), Table.Problems.end());
			if (Table.Rows.empty())
			{
				Problems.push_back(File + " is missing or has no rows");
			}
			return Table;
		}

		inline const std::vector<std::string>* FindRow(const FCsvTable& Table, const std::string& Name)
		{
			for (const std::vector<std::string>& Row : Table.Rows)
			{
				if (!Row.empty() && Row[0] == Name)
				{
					return &Row;
				}
			}
			return nullptr;
		}

		inline CrewSim::FCents CentsCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
			const std::string& Where, std::vector<std::string>& Problems)
		{
			float Dollars = 0.f;
			NumberCell(Table, Row, Column, Dollars, Where, Problems);
			return static_cast<CrewSim::FCents>(std::llround(static_cast<double>(Dollars) * 100.0));
		}

		inline int WeekdayCell(const FCsvTable& Table, const std::vector<std::string>& Row, const std::string& Column,
			const std::string& Where, std::vector<std::string>& Problems)
		{
			static const char* const Names[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
			return CaseNameCell(Table, Row, Column, Names, 7, "a weekday", Where, Problems);
		}
	}

	// RulesRow: the row of DT_CrewRules to play, such as Update2. Preset is the row
	// of DT_GameRules whose clock it plays on, and SkillRules the skill curve's row.
	inline FCrewDataLoad LoadCrewData(const std::string& DataFolder, const std::string& RulesRow,
		const std::string& Preset = "FullDemo", const std::string& SkillRules = "Standard")
	{
		using namespace CrewDataDetail;
		using namespace CrewSim;
		FCrewDataLoad Load;
		Load.RulesRow = RulesRow;
		FData& Data = Load.Data;
		std::vector<std::string>& Problems = Load.Problems;

		const FCsvTable RulesTable = Read(DataFolder, "Crew/DT_CrewRules.csv", Problems);
		const std::vector<std::string>* Found = FindRow(RulesTable, RulesRow);
		if (Found == nullptr)
		{
			Problems.push_back("DT_CrewRules.csv has no row " + RulesRow);
			return Load;
		}
		const std::string RulesWhere = "DT_CrewRules.csv row " + RulesRow;
		const int Release = CaseReleaseCell(RulesTable, *Found, RulesWhere, Problems);
		FRules& Rules = Data.Rules;
		Rules.bEnabled = true;
		Rules.PayDay = WeekdayCell(RulesTable, *Found, "PayDayOfWeek", RulesWhere, Problems);
		const auto Whole = [&](const char* Column) { return WholeCell(RulesTable, *Found, Column, RulesWhere, Problems); };
		const auto Number = [&](const char* Column, float& Out) { NumberCell(RulesTable, *Found, Column, Out, RulesWhere, Problems); };
		Rules.PayHour = Whole("PayHour");
		Rules.PayGraceDays = Whole("PayGraceDays");
		Rules.MaxCrew = Whole("MaxCrew");
		Rules.StateBureauCrew = Whole("StateBureauCrew");
		Rules.QuietWorkersPerPost = Whole("QuietWorkersPerPost");
		Number("LoyaltyDriftPerWeek", Rules.LoyaltyDriftPerWeek);
		Number("WagePerLevelPercent", Rules.WagePerLevelPercent);
		Number("RaiseAskPercent", Rules.RaiseAskPercent);
		Number("PayrollTaxPercent", Rules.PayrollTaxPercent);
		Rules.TiredAfterShifts = Whole("TiredAfterShifts");
		Number("TiredMistakeTimes", Rules.TiredMistakeTimes);
		Number("NoShowMaxChance", Rules.NoShowMaxChance);
		Number("XpPerShift", Rules.XpPerShift);
		Number("CarePerLevelPercent", Rules.CarePerLevelPercent);
		Rules.PromoteAtLevel = Whole("PromoteAtLevel");
		Number("SkimChancePerShift", Rules.SkimChancePerShift);
		Number("OwedSkimTimes", Rules.OwedSkimTimes);
		Number("AwaySkimTimes", Rules.AwaySkimTimes);
		Number("ManagerSkimShare", Rules.ManagerSkimShare);
		Number("AwaySpeedPercent", Rules.AwaySpeedPercent);
		Number("ManagerSpeedPerLevelPercent", Rules.ManagerSpeedPerLevelPercent);
		Number("QuitBelowLoyalty", Rules.QuitBelowLoyalty);
		Number("QuitChancePerDay", Rules.QuitChancePerDay);
		Number("ScaredQuitChancePerDay", Rules.ScaredQuitChancePerDay);
		Number("AngryBelowLoyalty", Rules.AngryBelowLoyalty);
		Rules.AngryDays = Whole("AngryDays");
		Number("TalkChancePerDay", Rules.TalkChancePerDay);
		Number("AngryTalkTimes", Rules.AngryTalkTimes);
		Number("CashTalkTimes", Rules.CashTalkTimes);
		Number("StopPressureTimes", Rules.StopPressureTimes);
		Rules.HeldDays = Whole("HeldDays");
		Number("FlipChancePerDay", Rules.FlipChancePerDay);
		Number("LawyerFlipShare", Rules.LawyerFlipShare);
		Number("DroppedChancePerDay", Rules.DroppedChancePerDay);
		Rules.InformantReportDays = Whole("InformantReportDays");
		Number("CaughtHonestyGain", Rules.CaughtHonestyGain);
		Number("PoachBaseLoyalty", Rules.PoachBaseLoyalty);
		Number("PoachLoyaltyPerDouble", Rules.PoachLoyaltyPerDouble);

		const FCsvTable Game = Read(DataFolder, "Core/DT_GameRules.csv", Problems);
		if (const std::vector<std::string>* Row = FindRow(Game, Preset))
		{
			const std::string Where = "DT_GameRules.csv row " + Preset;
			Rules.StartDayOfWeek = WeekdayCell(Game, *Row, "StartDayOfWeek", Where, Problems);
			Rules.NightStartHour = WholeCell(Game, *Row, "NightStartHour", Where, Problems);
			Rules.NightEndHour = WholeCell(Game, *Row, "NightEndHour", Where, Problems);
		}
		else
		{
			Problems.push_back("DT_GameRules.csv has no row " + Preset);
		}
		const FCsvTable Curves = Read(DataFolder, "Progression/DT_SkillRules.csv", Problems);
		if (const std::vector<std::string>* Row = FindRow(Curves, SkillRules))
		{
			const std::string Where = "DT_SkillRules.csv row " + SkillRules;
			NumberCell(Curves, *Row, "XpFirstLevel", Data.Skill.XpFirstLevel, Where, Problems);
			NumberCell(Curves, *Row, "XpGrowth", Data.Skill.XpGrowth, Where, Problems);
			Data.Skill.MaxLevel = WholeCell(Curves, *Row, "MaxSkillLevel", Where, Problems);
		}
		else
		{
			Problems.push_back("DT_SkillRules.csv has no row " + SkillRules);
		}
		const auto InUse = [Release](int RowRelease) { return RowRelease <= Release; };

		const FCsvTable Roles = Read(DataFolder, "Crew/DT_CrewRoles.csv", Problems);
		std::map<std::string, int> Skills;
		bool bRoleSeen[RoleCount] = {};
		for (const std::vector<std::string>& Row : Roles.Rows)
		{
			const std::string Where = "DT_CrewRoles.csv row " + Row[0];
			const int Role = CaseSim::FindName(RoleNames, RoleCount, Row[0].c_str());
			if (Role < 0)
			{
				Problems.push_back(Where + ": the crew model has no role by this name");
				continue;
			}
			bRoleSeen[Role] = true;
			FRoleRow& Out = Data.Roles[Role];
			const std::string Skill = Cell(Roles, Row, "Skill");
			const auto Known = Skills.find(Skill);
			Out.Skill = Known != Skills.end() ? Known->second : (Skills[Skill] = static_cast<int>(Skills.size()));
			NumberCell(Roles, Row, "WorkPerShift", Out.WorkPerShift, Where, Problems);
			Out.ShiftHours = WholeCell(Roles, Row, "ShiftHours", Where, Problems);
			Out.ShiftStartHour = WholeCell(Roles, Row, "ShiftStartHour", Where, Problems);
			Out.WagePerShift = CentsCell(Roles, Row, "WagePerShiftUSD", Where, Problems);
			NumberCell(Roles, Row, "SpeedPerLevelPercent", Out.SpeedPerLevelPercent, Where, Problems);
			NumberCell(Roles, Row, "NormalLossPercent", Out.NormalLossPercent, Where, Problems);
			NumberCell(Roles, Row, "SkimMaxPercent", Out.SkimMaxPercent, Where, Problems);
			NumberCell(Roles, Row, "MistakeChance", Out.MistakeChance, Where, Problems);
			NumberCell(Roles, Row, "StopChance", Out.StopChance, Where, Problems);
			NumberCell(Roles, Row, "CarryGrams", Out.CarryGrams, Where, Problems);
			NumberCell(Roles, Row, "KnowsPerShift", Out.KnowsPerShift, Where, Problems);
			NumberCell(Roles, Row, "KnowsMax", Out.KnowsMax, Where, Problems);
			Out.Bail = CentsCell(Roles, Row, "BailUSD", Where, Problems);
			NumberCell(Roles, Row, "TurfPresence", Out.TurfPresence, Where, Problems);
			Out.bInside = CaseBoolCell(Roles, Row, "bInside", Where, Problems);
			Out.bPromotionOnly = CaseBoolCell(Roles, Row, "bPromotionOnly", Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Roles, Row, Where, Problems));
		}
		for (int Role = 0; Role < RoleCount; ++Role)
		{
			if (!bRoleSeen[Role])
			{
				Problems.push_back(std::string("DT_CrewRoles.csv has no row ") + RoleNames[Role]);
			}
		}

		const FCsvTable Loyalty = Read(DataFolder, "Crew/DT_CrewLoyalty.csv", Problems);
		bool bLoyaltySeen[LoyaltyCount] = {};
		for (const std::vector<std::string>& Row : Loyalty.Rows)
		{
			const std::string Where = "DT_CrewLoyalty.csv row " + Row[0];
			const int Event = CaseSim::FindName(LoyaltyNames, LoyaltyCount, Row[0].c_str());
			if (Event < 0)
			{
				Problems.push_back(Where + ": the crew model has no loyalty event by this name");
				continue;
			}
			bLoyaltySeen[Event] = true;
			NumberCell(Loyalty, Row, "Change", Data.Loyalty[Event].Change, Where, Problems);
			NumberCell(Loyalty, Row, "SeenByCrew", Data.Loyalty[Event].SeenByCrew, Where, Problems);
			Data.Loyalty[Event].bActive = InUse(CaseReleaseCell(Loyalty, Row, Where, Problems));
		}
		for (int Event = 0; Event < LoyaltyCount; ++Event)
		{
			if (!bLoyaltySeen[Event])
			{
				Problems.push_back(std::string("DT_CrewLoyalty.csv has no row ") + LoyaltyNames[Event]);
			}
		}

		const FCsvTable Hires = Read(DataFolder, "Crew/DT_CrewHires.csv", Problems);
		for (const std::vector<std::string>& Row : Hires.Rows)
		{
			const std::string Where = "DT_CrewHires.csv row " + Row[0];
			if (Data.HireCount >= MaxHires)
			{
				Problems.push_back(Where + ": more rows than the crew model allows");
				continue;
			}
			FHireRow& Out = Data.Hires[Data.HireCount++];
			Load.HireNames.push_back(Row[0]);
			Out.Role = static_cast<ERole>(CaseNameCell(Hires, Row, "Role", RoleNames, RoleCount, "a role", Where, Problems));
			Out.Age = WholeCell(Hires, Row, "Age", Where, Problems);
			Out.SkillLevel = WholeCell(Hires, Row, "SkillLevel", Where, Problems);
			Out.MaxSkill = WholeCell(Hires, Row, "MaxSkill", Where, Problems);
			NumberCell(Hires, Row, "Loyalty", Out.Loyalty, Where, Problems);
			NumberCell(Hires, Row, "Nerve", Out.Nerve, Where, Problems);
			NumberCell(Hires, Row, "Reliability", Out.Reliability, Where, Problems);
			NumberCell(Hires, Row, "Honesty", Out.Honesty, Where, Problems);
			NumberCell(Hires, Row, "Spread", Out.Spread, Where, Problems);
			NumberCell(Hires, Row, "WagePercent", Out.WagePercent, Where, Problems);
			Out.bUndercover = CaseBoolCell(Hires, Row, "bIsUndercover", Where, Problems);
			Out.bRepeats = CaseBoolCell(Hires, Row, "bRepeats", Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Hires, Row, Where, Problems));
		}

		const FCsvTable Mistakes = Read(DataFolder, "Crew/DT_CrewMistakes.csv", Problems);
		for (const std::vector<std::string>& Row : Mistakes.Rows)
		{
			const std::string Where = "DT_CrewMistakes.csv row " + Row[0];
			if (Data.MistakeCount >= MaxMistakes)
			{
				Problems.push_back(Where + ": more rows than the crew model allows");
				continue;
			}
			FMistakeRow& Out = Data.Mistakes[Data.MistakeCount++];
			Load.MistakeNames.push_back(Row[0]);
			Out.Role = Cell(Mistakes, Row, "Role") == "Any" ? AnyRole
				: CaseNameCell(Mistakes, Row, "Role", RoleNames, RoleCount, "a role", Where, Problems);
			NumberCell(Mistakes, Row, "Weight", Out.Weight, Where, Problems);
			NumberCell(Mistakes, Row, "LostPercent", Out.LostPercent, Where, Problems);
			Out.HeatEvent = Cell(Mistakes, Row, "HeatEvent") == "None" ? -1
				: CaseNameCell(Mistakes, Row, "HeatEvent", HeatSim::EventNames, HeatSim::EventCount, "a heat event", Where, Problems, -1);
			NumberCell(Mistakes, Row, "HeatTimes", Out.HeatTimes, Where, Problems);
			Out.bActive = InUse(CaseReleaseCell(Mistakes, Row, Where, Problems));
		}

		ValidateData(Data, [&Problems](const char* Where, const char* Problem)
		{
			Problems.push_back(std::string(Where) + ": " + Problem);
		});
		return Load;
	}

	// The crew for one DT_GameRules preset, such as FullDemo, the way the game will
	// switch it: the DT_CrewRules row the preset's CrewRules column names, or no
	// crew for None.
	inline FCrewDataLoad LoadCrewDataForPreset(const std::string& DataFolder, const std::string& Preset)
	{
		FCrewDataLoad Load;
		const FCsvTable Game = CrewDataDetail::Read(DataFolder, "Core/DT_GameRules.csv", Load.Problems);
		const std::vector<std::string>* Row = CrewDataDetail::FindRow(Game, Preset);
		if (Row == nullptr)
		{
			Load.Problems.push_back("DT_GameRules.csv has no row " + Preset);
			return Load;
		}
		Load.RulesRow = Cell(Game, *Row, "CrewRules");
		if (Load.RulesRow != "None")
		{
			return LoadCrewData(DataFolder, Load.RulesRow, Preset, Cell(Game, *Row, "SkillRules"));
		}
		return Load;
	}
}
