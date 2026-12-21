// Copies the economy data tables into the plain C++ selling model, and the model's
// results back into the types Blueprints see. Plugins/FeloniousSim/Tests/EconomyData.h
// does the same from the CSV files for the automated tests: keep the two in step.

#include "Economy/EconomyDataRows.h"

// The Unreal enums must line up with the model's, value for value.
static_assert(static_cast<uint8>(EWeekday::Monday) == static_cast<uint8>(EconomySim::EWeekday::Monday), "EWeekday must match EconomySim::EWeekday");
static_assert(static_cast<uint8>(EWeekday::Sunday) == static_cast<uint8>(EconomySim::EWeekday::Sunday), "EWeekday must match EconomySim::EWeekday");
static_assert(static_cast<uint8>(EEconomyOrderStatus::Planned) == static_cast<uint8>(EconomySim::EOrderStatus::Planned), "EEconomyOrderStatus must match EconomySim::EOrderStatus");
static_assert(static_cast<uint8>(EEconomyOrderStatus::Haggling) == static_cast<uint8>(EconomySim::EOrderStatus::Haggling), "EEconomyOrderStatus must match EconomySim::EOrderStatus");
static_assert(static_cast<uint8>(EEconomyEventType::OrderTexted) == static_cast<uint8>(EconomySim::EEventType::OrderTexted), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::SaleCompleted) == static_cast<uint8>(EconomySim::EEventType::SaleCompleted), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::DayEnded) == static_cast<uint8>(EconomySim::EEventType::DayEnded), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyOfferResult::NotAtDoor) == static_cast<uint8>(EconomySim::EOfferResult::NotAtDoor), "EEconomyOfferResult must match EconomySim::EOfferResult");
static_assert(static_cast<uint8>(EEconomyOfferResult::WalkedAway) == static_cast<uint8>(EconomySim::EOfferResult::WalkedAway), "EEconomyOfferResult must match EconomySim::EOfferResult");
static_assert(static_cast<uint8>(EProductGrade::Shake) == static_cast<uint8>(PlantSim::EGrade::Shake), "EProductGrade must match PlantSim::EGrade");
static_assert(static_cast<uint8>(EProductGrade::Exotic) == static_cast<uint8>(PlantSim::EGrade::Exotic) && EconomySim::GradeCount == 5, "EProductGrade must match PlantSim::EGrade");

namespace
{
	// Every row of a table whose Version is at or below the preset's, in the table's order.
	template <typename RowType>
	TArray<TPair<FName, const RowType*>> RowsInVersion(const UDataTable* Table, int32 DemoVersion)
	{
		TArray<TPair<FName, const RowType*>> Out;
		for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
		{
			const RowType* Row = reinterpret_cast<const RowType*>(Pair.Value);
			if (Row != nullptr && Row->Version <= DemoVersion)
			{
				Out.Emplace(Pair.Key, Row);
			}
		}
		return Out;
	}

	// The table is set in the Details panel and has the expected row type.
	bool CheckTable(const UDataTable* Table, const UScriptStruct* RowType, const TCHAR* Name, TArray<FString>& OutProblems)
	{
		if (Table == nullptr)
		{
			OutProblems.Add(FString::Printf(TEXT("No %s table is set on the Economy component."), Name));
			return false;
		}
		if (Table->GetRowStruct() != RowType)
		{
			OutProblems.Add(FString::Printf(TEXT("%s uses the wrong row type. Reimport it with %s."), *Table->GetName(), *RowType->GetName()));
			return false;
		}
		return true;
	}
}

namespace EconomyRows
{
	bool BuildSetup(const FGameRulesRow& Rules, const UDataTable* Customers, const UDataTable* PackageSizes,
		const UDataTable* GradePrices, const UDataTable* Bills, EconomySim::FSetup& OutSetup, TArray<FString>& OutProblems)
	{
		// Model types are spelled out in full: Unreal has many global names of its own.
		OutSetup = EconomySim::FSetup();
		const int32 ProblemsBefore = OutProblems.Num();

		// Check every table before giving up, so one Play lists every one that is missing.
		bool bTablesSet = CheckTable(Customers, FCustomerRow::StaticStruct(), TEXT("Customers"), OutProblems);
		bTablesSet = CheckTable(PackageSizes, FPackageSizeRow::StaticStruct(), TEXT("Package Sizes"), OutProblems) && bTablesSet;
		bTablesSet = CheckTable(GradePrices, FGradePriceRow::StaticStruct(), TEXT("Grade Prices"), OutProblems) && bTablesSet;
		bTablesSet = CheckTable(Bills, FBillRow::StaticStruct(), TEXT("Bills"), OutProblems) && bTablesSet;
		if (!bTablesSet)
		{
			return false;
		}

		EconomySim::FRules& OutRules = OutSetup.Rules;
		OutRules.StartDayOfWeek = static_cast<EconomySim::EWeekday>(Rules.StartDayOfWeek);
		OutRules.WakeUpHour = Rules.WakeUpHour;
		OutRules.NightStartHour = Rules.NightStartHour;
		OutRules.StartingCash = ToCents(Rules.StartingCashUSD);
		OutRules.StartingPricePerGram = ToCents(Rules.StartingPricePerGramUSD);
		OutRules.PlayerMinPricePerGram = ToCents(Rules.PlayerMinPricePerGramUSD);
		OutRules.PlayerMaxPricePerGram = ToCents(Rules.PlayerMaxPricePerGramUSD);
		OutRules.EvictionDaysLate = Rules.EvictionDaysLate;
		OutRules.OrderTextFirstHour = Rules.OrderTextFirstHour;
		OutRules.VisitFirstHour = Rules.VisitFirstHour;
		OutRules.DoorWaitMinutes = Rules.DoorWaitMinutes;

		TArray<FName> SizeNames;
		for (const TPair<FName, const FPackageSizeRow*>& Pair : RowsInVersion<FPackageSizeRow>(PackageSizes, Rules.DemoVersion))
		{
			EconomySim::FPackageSize Size;
			Size.Name = TCHAR_TO_UTF8(*Pair.Key.ToString());
			Size.Grams = Pair.Value->Grams;
			Size.StreetPrice = ToCents(Pair.Value->StreetPriceUSD);
			OutSetup.PackageSizes.push_back(Size);
			SizeNames.Add(Pair.Key);
		}

		for (const TPair<FName, const FCustomerRow*>& Pair : RowsInVersion<FCustomerRow>(Customers, Rules.DemoVersion))
		{
			const FCustomerRow& Row = *Pair.Value;
			EconomySim::FCustomer Customer;
			Customer.Name = TCHAR_TO_UTF8(*Pair.Key.ToString());
			Customer.UsualOrder = SizeNames.IndexOfByKey(Row.UsualOrder);
			if (Customer.UsualOrder == INDEX_NONE)
			{
				OutProblems.Add(FString::Printf(TEXT("%s row %s: UsualOrder %s isn't a bag size in this version."),
					*Customers->GetName(), *Pair.Key.ToString(), *Row.UsualOrder.ToString()));
			}
			Customer.OrdersPerWeek = Row.OrdersPerWeek;
			Customer.FirstDay = Row.FirstDay;
			Customer.PaysPerGram = ToCents(Row.PaysPerGramUSD);
			Customer.HaggleLimitPerGram = ToCents(Row.HaggleLimitPerGramUSD);
			Customer.LightBagToleranceGrams = Row.LightBagToleranceGrams;
			Customer.WeeklyBudget = ToCents(Row.WeeklyBudgetUSD);
			Customer.PayDay = static_cast<EconomySim::EWeekday>(Row.PayDay);
			Customer.WalkAwayChanceAtLimit = Row.WalkAwayChanceAtLimit;
			OutSetup.Customers.push_back(Customer);
		}

		// Row names are the plant sim's grades, in EProductGrade order.
		const UEnum* GradeEnum = StaticEnum<EProductGrade>();
		for (const TPair<FName, const FGradePriceRow*>& Pair : RowsInVersion<FGradePriceRow>(GradePrices, Rules.DemoVersion))
		{
			int32 Grade = INDEX_NONE;
			for (int32 Value = 0; Value < EconomySim::GradeCount; ++Value)
			{
				if (GradeEnum->GetNameStringByValue(Value) == Pair.Key.ToString())
				{
					Grade = Value;
				}
			}
			if (Grade == INDEX_NONE)
			{
				OutProblems.Add(FString::Printf(TEXT("%s row %s isn't one of the plant sim's grades."), *GradePrices->GetName(), *Pair.Key.ToString()));
				continue;
			}
			OutSetup.GradeMultiplier[Grade] = Pair.Value->PriceMultiplier;
		}

		for (const TPair<FName, const FBillRow*>& Pair : RowsInVersion<FBillRow>(Bills, Rules.DemoVersion))
		{
			EconomySim::FBill Bill;
			Bill.Name = TCHAR_TO_UTF8(*Pair.Key.ToString());
			Bill.Amount = ToCents(Pair.Value->FixedAmountUSD);
			Bill.IntervalDays = Pair.Value->IntervalDays;
			Bill.FirstDueDay = Pair.Value->FirstDueDay;
			if (Pair.Value->PricePerUnitUSD > 0.f)
			{
				OutProblems.Add(FString::Printf(TEXT("%s row %s: bills by the unit (such as electricity) come with demo version 2."),
					*Bills->GetName(), *Pair.Key.ToString()));
			}
			OutSetup.Bills.push_back(Bill);
		}

		for (const std::string& Problem : EconomySim::ValidateSetup(OutSetup))
		{
			OutProblems.Add(UTF8_TO_TCHAR(Problem.c_str()));
		}
		return OutProblems.Num() == ProblemsBefore;
	}

	FName LineName(EconomySim::ELine Line)
	{
		using EconomySim::ELine;
		switch (Line)
		{
		case ELine::FirstOrder:   return TEXT("FirstOrder");
		case ELine::Order:        return TEXT("Order");
		case ELine::Declined:     return TEXT("Declined");
		case ELine::DoorHello:    return TEXT("DoorHello");
		case ELine::Haggle:       return TEXT("Haggle");
		case ELine::MetInMiddle:  return TEXT("MetInMiddle");
		case ELine::HeldPays:     return TEXT("HeldPays");
		case ELine::HeldLeaves:   return TEXT("HeldLeaves");
		case ELine::TooExpensive: return TEXT("TooExpensive");
		case ELine::Thanks:       return TEXT("Thanks");
		case ELine::LightBag:     return TEXT("LightBag");
		case ELine::HeavyBag:     return TEXT("HeavyBag");
		case ELine::RentReminder: return TEXT("RentReminder");
		case ELine::RentTaken:    return TEXT("RentTaken");
		case ELine::EvictedPlain: return TEXT("EvictedPlain");
		case ELine::None:
		default:                  return NAME_None;
		}
	}

	float ToDollars(int64 Cents)
	{
		return static_cast<float>(static_cast<double>(Cents) / static_cast<double>(EconomySim::CentsPerDollar));
	}

	int64 ToCents(double Dollars)
	{
		EconomySim::FCents Cents = 0;
		return EconomySim::DollarsToCents(Dollars, Cents) ? Cents : 0;
	}
}
