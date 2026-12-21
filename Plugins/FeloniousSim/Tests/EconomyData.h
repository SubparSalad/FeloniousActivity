// Reads the economy data tables for the tests: DT_GameRules, DT_Customers,
// DT_PackageSizes, DT_GradePrices and DT_Bills, the same CSV files Unreal imports.
// It loads one preset the way the game does: the DT_GameRules row, then only the
// rows of the other tables whose Version is at or below its DemoVersion.
// A column the model reads that is missing or misspelled fails the tests.

#pragma once

#include "PlantData.h"

#include "Economy/EconomyModel.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace SimTest
{
	struct FEconomyData
	{
		EconomySim::FSetup Setup;
		int DemoVersion = 0;
		std::vector<std::string> Problems;

		int CustomerIndex(const std::string& Name) const
		{
			for (size_t Index = 0; Index < Setup.Customers.size(); ++Index)
			{
				if (Setup.Customers[Index].Name == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}

		int PackageIndex(const std::string& Name) const
		{
			for (size_t Index = 0; Index < Setup.PackageSizes.size(); ++Index)
			{
				if (Setup.PackageSizes[Index].Name == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}

		int BillIndex(const std::string& Name) const
		{
			for (size_t Index = 0; Index < Setup.Bills.size(); ++Index)
			{
				if (Setup.Bills[Index].Name == Name)
				{
					return static_cast<int>(Index);
				}
			}
			return -1;
		}
	};

	// One table's cells by column name, with problems reported for missing or bad cells.
	struct FTableReader
	{
		FCsvTable Table;
		std::string FileName;
		std::vector<std::string>* Problems = nullptr;

		std::string Text(const std::vector<std::string>& Row, const char* Column) const
		{
			const int Index = ColumnIndex(Table, Column);
			if (Index < 0)
			{
				Problems->push_back(FileName + ": column " + Column + " is missing (the economy model reads it)");
				return "";
			}
			return Index < static_cast<int>(Row.size()) ? Row[static_cast<size_t>(Index)] : "";
		}

		double Number(const std::vector<std::string>& Row, const char* Column) const
		{
			const std::string Cell = Text(Row, Column);
			float Value = 0.f;
			if (!ParseNumber(Cell, Value))
			{
				Problems->push_back(FileName + " row " + Row[0] + ": " + Column + " isn't a number: '" + Cell + "'");
				return 0.0;
			}
			// Re-read in double precision so dollars convert to exact cents.
			return std::strtod(Cell.c_str(), nullptr);
		}

		int Whole(const std::vector<std::string>& Row, const char* Column) const
		{
			const double Value = Number(Row, Column);
			if (Value != std::floor(Value))
			{
				Problems->push_back(FileName + " row " + Row[0] + ": " + Column + " must be a whole number");
			}
			return static_cast<int>(Value);
		}

		EconomySim::FCents Cents(const std::vector<std::string>& Row, const char* Column) const
		{
			return static_cast<EconomySim::FCents>(std::llround(Number(Row, Column) * 100.0));
		}

		EconomySim::EWeekday Weekday(const std::vector<std::string>& Row, const char* Column) const
		{
			static const char* Names[] = { "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday" };
			const std::string Cell = Text(Row, Column);
			for (int Index = 0; Index < 7; ++Index)
			{
				if (Cell == Names[Index])
				{
					return static_cast<EconomySim::EWeekday>(Index);
				}
			}
			Problems->push_back(FileName + " row " + Row[0] + ": " + Column + " must be a weekday, not '" + Cell + "'");
			return EconomySim::EWeekday::Monday;
		}
	};

	inline FTableReader OpenTable(const std::string& DataFolder, const std::string& RelativePath, std::vector<std::string>& Problems)
	{
		FTableReader Reader;
		Reader.Table = ReadCsv(DataFolder + "/" + RelativePath);
		Reader.FileName = RelativePath;
		Reader.Problems = &Problems;
		Problems.insert(Problems.end(), Reader.Table.Problems.begin(), Reader.Table.Problems.end());
		return Reader;
	}

	inline FEconomyData LoadEconomyData(const std::string& DataFolder, const std::string& Preset)
	{
		using namespace EconomySim;
		FEconomyData Data;
		std::vector<std::string>& Problems = Data.Problems;

		const FTableReader Rules = OpenTable(DataFolder, "Core/DT_GameRules.csv", Problems);
		bool bFoundPreset = false;
		for (const std::vector<std::string>& Row : Rules.Table.Rows)
		{
			if (Row[0] != Preset)
			{
				continue;
			}
			bFoundPreset = true;
			FRules& Out = Data.Setup.Rules;
			Data.DemoVersion = Rules.Whole(Row, "DemoVersion");
			Out.StartDayOfWeek = Rules.Weekday(Row, "StartDayOfWeek");
			Out.WakeUpHour = Rules.Whole(Row, "WakeUpHour");
			Out.NightStartHour = Rules.Whole(Row, "NightStartHour");
			Out.StartingCash = Rules.Cents(Row, "StartingCashUSD");
			Out.StartingPricePerGram = Rules.Cents(Row, "StartingPricePerGramUSD");
			Out.PlayerMinPricePerGram = Rules.Cents(Row, "PlayerMinPricePerGramUSD");
			Out.PlayerMaxPricePerGram = Rules.Cents(Row, "PlayerMaxPricePerGramUSD");
			Out.EvictionDaysLate = Rules.Whole(Row, "EvictionDaysLate");
			Out.OrderTextFirstHour = Rules.Whole(Row, "OrderTextFirstHour");
			Out.VisitFirstHour = Rules.Whole(Row, "VisitFirstHour");
			Out.DoorWaitMinutes = Rules.Whole(Row, "DoorWaitMinutes");
		}
		if (!bFoundPreset)
		{
			Problems.push_back("Core/DT_GameRules.csv has no row " + Preset);
			return Data;
		}
		const auto InVersion = [&Data](const FTableReader& Reader, const std::vector<std::string>& Row)
		{
			return Reader.Whole(Row, "Version") <= Data.DemoVersion;
		};

		const FTableReader Sizes = OpenTable(DataFolder, "Economy/DT_PackageSizes.csv", Problems);
		for (const std::vector<std::string>& Row : Sizes.Table.Rows)
		{
			if (InVersion(Sizes, Row))
			{
				FPackageSize Size;
				Size.Name = Row[0];
				Size.Grams = static_cast<float>(Sizes.Number(Row, "Grams"));
				Size.StreetPrice = Sizes.Cents(Row, "StreetPriceUSD");
				Data.Setup.PackageSizes.push_back(Size);
			}
		}

		const FTableReader Customers = OpenTable(DataFolder, "Economy/DT_Customers.csv", Problems);
		for (const std::vector<std::string>& Row : Customers.Table.Rows)
		{
			if (!InVersion(Customers, Row))
			{
				continue;
			}
			FCustomer Customer;
			Customer.Name = Row[0];
			const std::string Usual = Customers.Text(Row, "UsualOrder");
			Customer.UsualOrder = Data.PackageIndex(Usual);
			if (Customer.UsualOrder < 0)
			{
				Problems.push_back("Economy/DT_Customers.csv row " + Row[0] + ": UsualOrder " + Usual + " isn't a bag size in this version");
			}
			Customer.OrdersPerWeek = static_cast<float>(Customers.Number(Row, "OrdersPerWeek"));
			Customer.FirstDay = Customers.Whole(Row, "FirstDay");
			Customer.PaysPerGram = Customers.Cents(Row, "PaysPerGramUSD");
			Customer.HaggleLimitPerGram = Customers.Cents(Row, "HaggleLimitPerGramUSD");
			Customer.LightBagToleranceGrams = static_cast<float>(Customers.Number(Row, "LightBagToleranceGrams"));
			Customer.WeeklyBudget = Customers.Cents(Row, "WeeklyBudgetUSD");
			Customer.PayDay = Customers.Weekday(Row, "PayDay");
			Customer.WalkAwayChanceAtLimit = static_cast<float>(Customers.Number(Row, "WalkAwayChanceAtLimit"));
			Data.Setup.Customers.push_back(Customer);
		}

		const FTableReader Grades = OpenTable(DataFolder, "Economy/DT_GradePrices.csv", Problems);
		static const char* GradeNames[GradeCount] = { "Shake", "Mids", "Good", "Loud", "Exotic" };
		for (const std::vector<std::string>& Row : Grades.Table.Rows)
		{
			if (!InVersion(Grades, Row))
			{
				continue;
			}
			bool bKnown = false;
			for (int Index = 0; Index < GradeCount; ++Index)
			{
				if (Row[0] == GradeNames[Index])
				{
					Data.Setup.GradeMultiplier[Index] = static_cast<float>(Grades.Number(Row, "PriceMultiplier"));
					bKnown = true;
				}
			}
			if (!bKnown)
			{
				Problems.push_back("Economy/DT_GradePrices.csv row " + Row[0] + " isn't one of the plant sim's grades");
			}
		}

		const FTableReader Bills = OpenTable(DataFolder, "Economy/DT_Bills.csv", Problems);
		for (const std::vector<std::string>& Row : Bills.Table.Rows)
		{
			if (!InVersion(Bills, Row))
			{
				continue;
			}
			FBill Bill;
			Bill.Name = Row[0];
			Bill.Amount = Bills.Cents(Row, "FixedAmountUSD");
			Bill.IntervalDays = Bills.Whole(Row, "IntervalDays");
			Bill.FirstDueDay = Bills.Whole(Row, "FirstDueDay");
			if (Bills.Number(Row, "PricePerUnitUSD") > 0.0)
			{
				Problems.push_back("Economy/DT_Bills.csv row " + Row[0] + ": bills by the unit (such as electricity) come with demo version 2");
			}
			Data.Setup.Bills.push_back(Bill);
		}

		for (const std::string& Problem : ValidateSetup(Data.Setup))
		{
			Problems.push_back(Preset + ": " + Problem);
		}
		return Data;
	}
}
