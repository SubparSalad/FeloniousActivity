// Reads the economy data tables for the tests: DT_GameRules, DT_Customers,
// DT_PackageSizes, DT_GradePrices, DT_Bills, DT_TrustRules and DT_TrustEvents, the
// same CSV files Unreal imports. It loads one preset the way the game does: the
// DT_GameRules row, then only the rows of the other tables whose Version is at or
// below its DemoVersion.
// A column the model reads that is missing or misspelled fails the tests, except one read with WholeOr or NumberOr.

#pragma once

#include "HaggleData.h"
#include "PlantData.h"
#include "Core/PresetRows.h"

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
		std::string Slices; // DT_GameRules' Slices: the slices whose rows are in play too (Core/PresetRows.h)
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

		// For a column that was added later. Tables from before it, such as those Tools/replay-session.sh --tables
		// reads, play with the number that leaves things as they were.
		int WholeOr(const std::vector<std::string>& Row, const char* Column, int Before) const
		{
			return ColumnIndex(Table, Column) < 0 ? Before : Whole(Row, Column);
		}

		float NumberOr(const std::vector<std::string>& Row, const char* Column, float Before) const
		{
			return ColumnIndex(Table, Column) < 0 ? Before : static_cast<float>(Number(Row, Column));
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

	// PlayAsVersion, when above 0, plays the preset's rules with the rows of that demo version,
	// for testing systems built ahead of their version (regulars' memory is version 3). DT_Bills
	// stays at the preset's version: the electric bill (version 2) isn't in the selling model yet.
	// TrustRulesRow is the row of DT_TrustRules to use.
	inline FEconomyData LoadEconomyData(const std::string& DataFolder, const std::string& Preset, int PlayAsVersion = 0,
		const std::string& TrustRulesRow = "Demo")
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
			Out.FirstTextBeforeHour = Rules.WholeOr(Row, "FirstTextBeforeHour", 0);
			Out.VisitFirstHour = Rules.Whole(Row, "VisitFirstHour");
			Out.DoorWaitMinutes = Rules.Whole(Row, "DoorWaitMinutes");
			Out.FirstVisitHoursAfterText = Rules.WholeOr(Row, "FirstVisitHoursAfterText", 0);
			// Added later: a table from before them plays no slice and prices by grade.
			if (ColumnIndex(Rules.Table, "Slices") >= 0)
			{
				Data.Slices = Rules.Text(Row, "Slices");
			}
			Out.bPriceFollowsScore = ColumnIndex(Rules.Table, "bPriceFollowsScore") >= 0 && Rules.Text(Row, "bPriceFollowsScore") == "True";
			Out.bDiscountTries = ColumnIndex(Rules.Table, "bDiscountTries") >= 0 && Rules.Text(Row, "bDiscountTries") == "True";
			Out.bCanOfferLess = ColumnIndex(Rules.Table, "bCanOfferLess") >= 0 && Rules.Text(Row, "bCanOfferLess") == "True";
			// And for bigger bags: off before their columns.
			Out.BiggerBagsFromDay = Rules.WholeOr(Row, "BiggerBagsFromDay", 0);
			Out.BagsToStepUp = Rules.WholeOr(Row, "BagsToStepUp", 0);
			Out.BagsAWeekCovered = Rules.WholeOr(Row, "BagsAWeekCovered", 0);
			// The same for a moldy bag at the door and the Plumber's branch: none before their columns.
			Out.RefuseBelowSafety = Rules.NumberOr(Row, "RefuseBelowSafety", 0.f);
			Out.BranchGrams = Rules.NumberOr(Row, "BranchGrams", 0.f);
			Out.BranchQuality = Rules.NumberOr(Row, "BranchQuality", 0.f);
		}
		if (!bFoundPreset)
		{
			Problems.push_back("Core/DT_GameRules.csv has no row " + Preset);
			return Data;
		}
		const int PresetVersion = Data.DemoVersion;
		if (PlayAsVersion > 0)
		{
			Data.DemoVersion = PlayAsVersion;
		}
		const auto InVersion = [&Data](const FTableReader& Reader, const std::vector<std::string>& Row)
		{
			return Reader.Whole(Row, "Version") <= Data.DemoVersion;
		};

		const FTableReader Sizes = OpenTable(DataFolder, "Economy/DT_PackageSizes.csv", Problems);
		for (const std::vector<std::string>& Row : Sizes.Table.Rows)
		{
			const std::string Slice = ColumnIndex(Sizes.Table, "Slice") < 0 ? std::string() : Sizes.Text(Row, "Slice");
			if (PresetRows::InPlay(Sizes.Whole(Row, "Version"), Slice, Data.DemoVersion, Data.Slices))
			{
				FPackageSize Size;
				Size.Name = Row[0];
				Size.Grams = static_cast<float>(Sizes.Number(Row, "Grams"));
				Size.StreetPrice = Sizes.Cents(Row, "StreetPriceUSD");
				Size.PriceShare = Sizes.NumberOr(Row, "PriceShare", 1.f);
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
			Customer.StartingTrust = static_cast<float>(Customers.Number(Row, "StartingTrust"));
			Customer.ReferralChancePerWeek = static_cast<float>(Customers.Number(Row, "ReferralChancePerWeek"));
			Customer.AsksForCreditChance = static_cast<float>(Customers.Number(Row, "AsksForCreditChance"));
			Customer.bUndercover = Customers.Text(Row, "bIsUndercover") == "True";
			// Tables from before offering less (the frozen ones in Tests/Fixtures) have no such column.
			Customer.TakesHalfChance = ColumnIndex(Customers.Table, "TakesHalfChance") >= 0 ? static_cast<float>(Customers.Number(Row, "TakesHalfChance")) : 0.f;
			// The biggest they ask for, where regulars order bigger bags. A size that isn't in this version yet counts as none.
			Customer.TopOrder = ColumnIndex(Customers.Table, "TopOrder") >= 0 ? Data.PackageIndex(Customers.Text(Row, "TopOrder")) : -1;
			Data.Setup.Customers.push_back(Customer);
		}
		// Who sends whom, once every customer of this version is known.
		for (const std::vector<std::string>& Row : Customers.Table.Rows)
		{
			const int Index = Data.CustomerIndex(Row[0]);
			if (Index < 0)
			{
				continue;
			}
			const std::string Referrer = Customers.Text(Row, "ReferredBy");
			if (Referrer != "None")
			{
				Data.Setup.Customers[static_cast<size_t>(Index)].ReferredBy = Data.CustomerIndex(Referrer);
				if (Data.CustomerIndex(Referrer) < 0)
				{
					Problems.push_back("Economy/DT_Customers.csv row " + Row[0] + ": ReferredBy " + Referrer + " isn't a customer in this version");
				}
			}
		}

		// Haggling: the rules, the reasons and five columns of the same customers, whether the preset switches it
		// on or not. Tables from before it (Tools/replay-session.sh --tables, and the frozen ones in
		// Tests/Fixtures) have no DT_HaggleRules, and play without.
		if (Data.Setup.Rules.bDiscountTries || FileExists(DataFolder + "/Economy/DT_HaggleRules.csv"))
		{
			FHaggleDataLoad Haggle = LoadHaggleData(DataFolder, Data.DemoVersion);
			Problems.insert(Problems.end(), Haggle.Problems.begin(), Haggle.Problems.end());
			// The model finds a person by their customer's index, so both have to hold the same names in the same order.
			bool bSamePeople = Haggle.Data.People.size() == Data.Setup.Customers.size();
			for (size_t Index = 0; bSamePeople && Index < Haggle.Data.People.size(); ++Index)
			{
				bSamePeople = Haggle.Data.People[Index].Name == Data.Setup.Customers[Index].Name;
			}
			if (!bSamePeople)
			{
				Problems.push_back("Economy/DT_Customers.csv: the haggling columns were read for other customers than the selling model's");
			}
			Data.Setup.Haggle = Haggle.Data;
		}

		const FTableReader Grades = OpenTable(DataFolder, "Economy/DT_GradePrices.csv", Problems);
		static const char* GradeNames[GradeCount] = { "Shake", "Mids", "Good", "Loud", "Exotic" };
		for (const std::vector<std::string>& Row : Grades.Table.Rows)
		{
			const std::string Slice = ColumnIndex(Grades.Table, "Slice") < 0 ? std::string() : Grades.Text(Row, "Slice");
			if (!PresetRows::InPlay(Grades.Whole(Row, "Version"), Slice, Data.DemoVersion, Data.Slices))
			{
				continue;
			}
			bool bKnown = false;
			for (int Index = 0; Index < GradeCount; ++Index)
			{
				if (Row[0] == GradeNames[Index])
				{
					Data.Setup.GradeMultiplier[Index] = static_cast<float>(Grades.Number(Row, "PriceMultiplier"));
					if (ColumnIndex(Grades.Table, "AtScore") >= 0)
					{
						const float At = static_cast<float>(Grades.Number(Row, "AtScore"));
						Data.Setup.GradeAtScore[Index] = At > 0.f ? At : -1.f;
					}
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
			if (Bills.Whole(Row, "Version") > PresetVersion)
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

		// Regulars who remember: on only if the trust rules row is in this version.
		FTrust& Trust = Data.Setup.Trust;
		const FTableReader TrustRules = OpenTable(DataFolder, "Economy/DT_TrustRules.csv", Problems);
		bool bFoundTrustRules = false;
		for (const std::vector<std::string>& Row : TrustRules.Table.Rows)
		{
			if (Row[0] != TrustRulesRow)
			{
				continue;
			}
			bFoundTrustRules = true;
			if (!InVersion(TrustRules, Row))
			{
				break;
			}
			Trust.bEnabled = true;
			FTrustRules& Out = Trust.Rules;
			const auto Float = [&TrustRules, &Row](const char* Column) { return static_cast<float>(TrustRules.Number(Row, Column)); };
			Out.MaxMemories = TrustRules.Whole(Row, "MaxMemories");
			Out.ForgetBelow = Float("ForgetBelow");
			Out.LineMinStrength = Float("LineMinStrength");
			Out.LineCooldownDays = TrustRules.Whole(Row, "LineCooldownDays");
			Out.OnTimeMinutes = TrustRules.Whole(Row, "OnTimeMinutes");
			Out.WaitingTextMinutes = TrustRules.Whole(Row, "WaitingTextMinutes");
			Out.ReplyWithinMinutes = TrustRules.Whole(Row, "ReplyWithinMinutes");
			Out.OrdersAtZeroTrust = Float("OrdersAtZeroTrust");
			Out.OrdersAtFullTrust = Float("OrdersAtFullTrust");
			Out.StopsOrderingBelowTrust = Float("StopsOrderingBelowTrust");
			Out.PayAtZeroTrust = Float("PayAtZeroTrust");
			Out.PayAtFullTrust = Float("PayAtFullTrust");
			Out.WalkAwayAtZeroTrust = Float("WalkAwayAtZeroTrust");
			Out.WalkAwayAtFullTrust = Float("WalkAwayAtFullTrust");
			Out.TipFromTrust = Float("TipFromTrust");
			Out.TipChanceAtFullTrust = Float("TipChanceAtFullTrust");
			Out.TipPercent = Float("TipPercent");
			Out.ReferralFromTrust = Float("ReferralFromTrust");
			Out.ReferralAtFullTrust = Float("ReferralAtFullTrust");
			Out.ReferralTrustShare = Float("ReferralTrustShare");
			Out.CreditFromTrust = Float("CreditFromTrust");
			Out.WaryBelowStart = Float("WaryBelowStart");
			Out.LoyalAboveStart = Float("LoyalAboveStart");
			Out.SickBelowSafety = Float("SickBelowSafety");
			Out.SickAfterHours = TrustRules.Whole(Row, "SickAfterHours");
			Out.SickDays = TrustRules.Whole(Row, "SickDays");
			Out.SampleMinGrams = Float("SampleMinGrams");
			Out.SampleAfterHours = TrustRules.Whole(Row, "SampleAfterHours");
		}
		if (!bFoundTrustRules)
		{
			Problems.push_back("Economy/DT_TrustRules.csv has no row " + TrustRulesRow);
		}
		const FTableReader TrustEvents = OpenTable(DataFolder, "Economy/DT_TrustEvents.csv", Problems);
		for (const std::vector<std::string>& Row : TrustEvents.Table.Rows)
		{
			ETrustEvent Event = ETrustEvent::None;
			if (!FindTrustEvent(Row[0], Event))
			{
				Problems.push_back("Economy/DT_TrustEvents.csv row " + Row[0] + ": the regulars' memory has no event by this name, so nothing would ever raise it");
				continue;
			}
			if (!Trust.bEnabled || !InVersion(TrustEvents, Row))
			{
				continue;
			}
			FTrustEventRule& Rule = Trust.Events[static_cast<int>(Event)];
			Rule.bLoaded = true;
			Rule.TrustChange = static_cast<float>(TrustEvents.Number(Row, "TrustChange"));
			Rule.WordOfMouth = static_cast<float>(TrustEvents.Number(Row, "WordOfMouth"));
			Rule.HalfLifeDays = static_cast<float>(TrustEvents.Number(Row, "HalfLifeDays"));
			Rule.OrderLine = TrustEvents.Text(Row, "OrderLine");
			Rule.DoorLine = TrustEvents.Text(Row, "DoorLine");
		}

		for (const std::string& Problem : ValidateSetup(Data.Setup))
		{
			Problems.push_back(Preset + ": " + Problem);
		}
		return Data;
	}
}
