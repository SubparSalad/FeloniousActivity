// Reads Data/Law/DT_InvestigatorRules for the tests, the same CSV Unreal will
// import, the way the game will: the DT_GameRules row names a row of it, or None,
// which switches the financial investigator off.

#pragma once

#include "CaseData.h"

#include "Investigator/InvestigatorModel.h"

#include <string>
#include <vector>

namespace SimTest
{
	struct FInvestigatorDataLoad
	{
		InvestigatorSim::FData Data;
		std::vector<std::string> Problems;
	};

	// RulesRow: the row of DT_InvestigatorRules to play, such as Stage3.
	inline FInvestigatorDataLoad LoadInvestigatorData(const std::string& DataFolder, const std::string& RulesRow)
	{
		FInvestigatorDataLoad Load;
		std::vector<std::string>& Problems = Load.Problems;
		const FCsvTable Table = ReadCaseTable(DataFolder, "DT_InvestigatorRules", Problems);
		bool bFound = false;
		for (const std::vector<std::string>& Row : Table.Rows)
		{
			if (Row.empty() || Row[0] != RulesRow)
			{
				continue;
			}
			bFound = true;
			const std::string Where = "DT_InvestigatorRules.csv row " + RulesRow;
			Load.Data.bEnabled = true;
			InvestigatorSim::FRules& Out = Load.Data.Rules;
			const auto Cents = [&](const std::string& Column)
			{
				float Dollars = 0.f;
				NumberCell(Table, Row, Column, Dollars, Where, Problems);
				return static_cast<InvestigatorSim::FCents>(std::llround(static_cast<double>(Dollars) * 100.0));
			};
			NumberCell(Table, Row, "AssignAtMoneyStrength", Out.AssignAtMoney, Where, Problems);
			NumberCell(Table, Row, "DrugThinBelow", Out.DrugThinBelow, Where, Problems);
			Out.RecordsDays = WholeCell(Table, Row, "RecordsDays", Where, Problems);
			Out.AnswerDays = WholeCell(Table, Row, "AnswerDays", Where, Problems);
			Out.LookbackWeeks = WholeCell(Table, Row, "LookbackWeeks", Where, Problems);
			Out.MinUnexplained = Cents("MinUnexplainedUSD");
			Out.AccountantFee = Cents("AccountantFeeUSD");
			NumberCell(Table, Row, "AccountantExplainsPercent", Out.AccountantExplainsPercent, Where, Problems);
			NumberCell(Table, Row, "SettleTaxPercent", Out.SettleTaxPercent, Where, Problems);
			NumberCell(Table, Row, "SettlePenaltyPercent", Out.SettlePenaltyPercent, Where, Problems);
			Out.FindingUnit = Cents("FindingUnitUSD");
			Out.CooldownDays = WholeCell(Table, Row, "CooldownDays", Where, Problems);
		}
		if (!bFound)
		{
			Problems.push_back("DT_InvestigatorRules.csv has no row " + RulesRow);
		}
		if (const char* Wrong = InvestigatorSim::CheckRules(Load.Data))
		{
			Problems.push_back("DT_InvestigatorRules.csv row " + RulesRow + ": " + Wrong);
		}
		return Load;
	}

	inline FInvestigatorDataLoad LoadInvestigatorDataForPreset(const std::string& DataFolder, const std::string& Preset)
	{
		const FCsvTable Game = ReadCsv(DataFolder + "/Core/DT_GameRules.csv");
		for (const std::vector<std::string>& Row : Game.Rows)
		{
			if (Row.empty() || Row[0] != Preset)
			{
				continue;
			}
			const std::string RulesRow = Cell(Game, Row, "InvestigatorRules");
			return RulesRow == "None" ? FInvestigatorDataLoad{} : LoadInvestigatorData(DataFolder, RulesRow);
		}
		FInvestigatorDataLoad Missing;
		Missing.Problems.push_back("Core/DT_GameRules.csv has no row " + Preset);
		return Missing;
	}
}
