// Reads the money tables for the tests: the MoneyRules and StartDayOfWeek columns
// of DT_GameRules, then DT_MoneyRules, DT_MoneyLaws and DT_FrontTypes, the same CSV
// files Unreal will import. It loads one preset the way the game will: the
// DT_GameRules row names a DT_MoneyRules row, or None, which switches money
// washing off. The laws are the rows in force in that row's Jurisdiction.
// A column the model reads that is missing or misspelled fails the tests.

#pragma once

#include "PlantData.h"

#include "Laundering/LaunderingModel.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>
#include <vector>

namespace SimTest
{
	struct FLaunderingData
	{
		LaunderingSim::FSetup Setup;
		std::string RulesRow; // the DT_MoneyRules row the preset names, or None
		std::string Jurisdiction;
		std::vector<std::string> Problems;

		int FrontType(const std::string& Name) const
		{
			for (size_t Index = 0; Index < Setup.FrontTypes.size(); ++Index)
			{
				if (Setup.FrontTypes[Index].Name == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	};

	namespace LaunderingDataDetail
	{
		struct FReader
		{
			FCsvTable Table;
			std::string FileName;
			std::vector<std::string>* Problems = nullptr;

			// The header must hold exactly these columns after the row name.
			void Expect(const std::vector<std::string>& Columns) const
			{
				std::set<std::string> Wanted(Columns.begin(), Columns.end());
				std::set<std::string> Seen;
				for (size_t Index = 1; Index < Table.Header.size(); ++Index)
				{
					const std::string& Name = Table.Header[Index];
					if (!Wanted.count(Name))
					{
						Problems->push_back(FileName + ": column " + Name + " isn't one the money model reads (spelling?)");
					}
					if (!Seen.insert(Name).second)
					{
						Problems->push_back(FileName + ": column " + Name + " appears more than once");
					}
				}
				for (const std::string& Name : Columns)
				{
					if (!Seen.count(Name))
					{
						Problems->push_back(FileName + ": column " + Name + " is missing");
					}
				}
			}

			std::string Text(const std::vector<std::string>& Row, const char* Column) const
			{
				const int Index = ColumnIndex(Table, Column);
				if (Index < 0 || Index >= static_cast<int>(Row.size()))
				{
					Problems->push_back(FileName + ": column " + Column + " is missing (the money model reads it)");
					return "";
				}
				return Row[static_cast<size_t>(Index)];
			}

			float Number(const std::vector<std::string>& Row, const char* Column) const
			{
				float Value = 0.f;
				const std::string Cell = Text(Row, Column);
				if (!ParseNumber(Cell, Value))
				{
					Problems->push_back(FileName + ", row " + Row[0] + ", " + Column + ": '" + Cell + "' is not a number");
				}
				return Value;
			}

			int Whole(const std::vector<std::string>& Row, const char* Column) const
			{
				return static_cast<int>(std::lround(Number(Row, Column)));
			}

			LaunderingSim::FCents Cents(const std::vector<std::string>& Row, const char* Column) const
			{
				return static_cast<LaunderingSim::FCents>(std::llround(static_cast<double>(Number(Row, Column)) * 100.0));
			}

			const std::vector<std::string>* Find(const std::string& Name) const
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
		};

		inline FReader Open(const std::string& DataFolder, const std::string& File, std::vector<std::string>& Problems)
		{
			FReader Reader;
			Reader.Table = ReadCsv(DataFolder + "/" + File);
			Reader.FileName = File;
			Reader.Problems = &Problems;
			for (const std::string& Problem : Reader.Table.Problems)
			{
				Problems.push_back(Problem);
			}
			return Reader;
		}

		inline bool Weekday(const std::string& Name, LaunderingSim::EWeekday& Out)
		{
			static const char* const Names[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
			for (int Index = 0; Index < 7; ++Index)
			{
				if (Name == Names[Index])
				{
					Out = static_cast<LaunderingSim::EWeekday>(Index);
					return true;
				}
			}
			return false;
		}
	}

	// Loads the money setup from one row of DT_MoneyRules, the way the game will once
	// a preset names it. The stage 3 slice's preset doesn't exist yet, so the tests
	// use this to play the Standard row.
	inline FLaunderingData LoadMoneyRules(const std::string& DataFolder, const std::string& RulesRowName,
		LaunderingSim::EWeekday StartDay = LaunderingSim::EWeekday::Monday)
	{
		using namespace LaunderingDataDetail;
		using namespace LaunderingSim;
		FLaunderingData Data;
		std::vector<std::string>& Problems = Data.Problems;
		Data.RulesRow = RulesRowName;

		const FReader RulesTable = Open(DataFolder, "Money/DT_MoneyRules.csv", Problems);
		RulesTable.Expect({ "Jurisdiction", "StartingBankUSD", "BaseCoverPerMonthUSD", "CoverAmberPercent", "BooksDay", "BooksHour", "Notes" });
		const std::vector<std::string>* RulesRow = RulesTable.Find(Data.RulesRow);
		if (!RulesRow)
		{
			Problems.push_back("MoneyRules names " + Data.RulesRow + ", which isn't a row in Money/DT_MoneyRules.csv");
			return Data;
		}
		FSetup& Setup = Data.Setup;
		Setup.bEnabled = true;
		FRules& Rules = Setup.Rules;
		Rules.StartDayOfWeek = StartDay;
		Rules.StartingBank = RulesTable.Cents(*RulesRow, "StartingBankUSD");
		Rules.BaseCoverPerMonth = RulesTable.Cents(*RulesRow, "BaseCoverPerMonthUSD");
		Rules.CoverAmberPercent = RulesTable.Number(*RulesRow, "CoverAmberPercent");
		Rules.BooksHour = RulesTable.Whole(*RulesRow, "BooksHour");
		if (!Weekday(RulesTable.Text(*RulesRow, "BooksDay"), Rules.BooksDay))
		{
			Problems.push_back("Money/DT_MoneyRules.csv, row " + Data.RulesRow + ": BooksDay is not a weekday");
		}
		Data.Jurisdiction = RulesTable.Text(*RulesRow, "Jurisdiction");

		const FReader Laws = Open(DataFolder, "Money/DT_MoneyLaws.csv", Problems);
		Laws.Expect({ "Rule", "Jurisdiction", "bInForce", "AmountUSD", "WindowHours", "Percent", "Notes" });
		bool Seen[LawCount] = {};
		for (const std::vector<std::string>& Row : Laws.Table.Rows)
		{
			if (Laws.Text(Row, "Jurisdiction") != Data.Jurisdiction || Laws.Text(Row, "bInForce") != "True")
			{
				continue;
			}
			const std::string Rule = Laws.Text(Row, "Rule");
			int Law = -1;
			for (int Index = 0; Index < LawCount; ++Index)
			{
				if (Rule == LawNames[Index])
				{
					Law = Index;
				}
			}
			if (Law < 0)
			{
				Problems.push_back("Money/DT_MoneyLaws.csv, row " + Row[0] + ": Rule " + Rule + " is not one the money model knows");
				continue;
			}
			if (Seen[Law])
			{
				Problems.push_back("Money/DT_MoneyLaws.csv: two rows in force for " + Rule + " in " + Data.Jurisdiction);
			}
			Seen[Law] = true;
			switch (static_cast<ELaw>(Law))
			{
			case ELaw::CashDepositReport:
				Setup.Laws.CashDepositReportLimit = Laws.Cents(Row, "AmountUSD");
				break;
			case ELaw::Structuring:
				Setup.Laws.StructuringWindowHours = Laws.Whole(Row, "WindowHours");
				break;
			case ELaw::CashPurchaseReport:
				Setup.Laws.CashPurchaseReportLimit = Laws.Cents(Row, "AmountUSD");
				Setup.Laws.RelatedPaymentHours = Laws.Whole(Row, "WindowHours");
				break;
			case ELaw::IncomeTax:
				Setup.Laws.IncomeTaxPercent = Laws.Number(Row, "Percent");
				break;
			case ELaw::Count:
				break;
			}
		}

		const FReader Fronts = Open(DataFolder, "Money/DT_FrontTypes.csv", Problems);
		Fronts.Expect({ "DisplayName", "PriceUSD", "TypicalWeeklySalesUSD", "StandardOpenHoursPerWeek", "StandardMachines",
			"MaxMachines", "MachinePriceUSD", "SupplyCostPercent", "UncountedTradePercent", "WeeklyFixedCostsUSD", "Notes" });
		const FReader Shops = Open(DataFolder, "Fronts/DT_FrontRules.csv", Problems);
		for (const std::vector<std::string>& Row : Fronts.Table.Rows)
		{
			FFrontType Type;
			Type.Name = Row[0];
			Type.Price = Fronts.Cents(Row, "PriceUSD");
			Type.TypicalWeeklySales = Fronts.Cents(Row, "TypicalWeeklySalesUSD");
			Type.StandardOpenHoursPerWeek = Fronts.Whole(Row, "StandardOpenHoursPerWeek");
			Type.StandardMachines = Fronts.Whole(Row, "StandardMachines");
			Type.MaxMachines = Fronts.Whole(Row, "MaxMachines");
			Type.MachinePrice = Fronts.Cents(Row, "MachinePriceUSD");
			Type.SupplyCostPercent = Fronts.Number(Row, "SupplyCostPercent");
			Type.UncountedTradePercent = Fronts.Number(Row, "UncountedTradePercent");
			Type.WeeklyFixedCosts = Fronts.Cents(Row, "WeeklyFixedCostsUSD");
			const auto Shop = std::find_if(Shops.Table.Rows.begin(), Shops.Table.Rows.end(), [&Row](const std::vector<std::string>& Rules) { return Rules[0] == Row[0]; });
			if (Shop == Shops.Table.Rows.end())
			{
				Problems.push_back("DT_FrontRules.csv has no row " + Row[0]);
			}
			else
			{
				Type.ExtraHourCost = Shops.Cents(*Shop, "ExtraHourCostUSD");
				Type.DownPayment = Shops.Cents(*Shop, "DownPaymentUSD");
				Type.SellerSharePercent = Shops.Number(*Shop, "SellerSharePercent");
			}
			Setup.FrontTypes.push_back(Type);
		}

		for (const std::string& Problem : ValidateSetup(Setup))
		{
			Problems.push_back(Problem);
		}
		return Data;
	}

	// Loads the money setup for one DT_GameRules preset, such as VersionOne: the row
	// its MoneyRules column names, or a switched-off setup for None.
	inline FLaunderingData LoadLaunderingData(const std::string& DataFolder, const std::string& Preset)
	{
		using namespace LaunderingDataDetail;
		using namespace LaunderingSim;
		std::vector<std::string> Problems;
		const FReader Game = Open(DataFolder, "Core/DT_GameRules.csv", Problems);
		const std::vector<std::string>* PresetRow = Game.Find(Preset);
		if (!PresetRow)
		{
			FLaunderingData Missing;
			Missing.Problems = Problems;
			Missing.Problems.push_back("Core/DT_GameRules.csv: no row " + Preset);
			return Missing;
		}
		const std::string RulesRow = Game.Text(*PresetRow, "MoneyRules");
		EWeekday StartDay = EWeekday::Monday;
		if (!Weekday(Game.Text(*PresetRow, "StartDayOfWeek"), StartDay))
		{
			Problems.push_back("Core/DT_GameRules.csv, row " + Preset + ": StartDayOfWeek is not a weekday");
		}
		FLaunderingData Data;
		if (RulesRow != "None" && !RulesRow.empty())
		{
			Data = LoadMoneyRules(DataFolder, RulesRow, StartDay);
		}
		else
		{
			Data.RulesRow = RulesRow; // switched off: FSetup stays disabled
		}
		Data.Problems.insert(Data.Problems.begin(), Problems.begin(), Problems.end());
		return Data;
	}
}
