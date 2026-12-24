// Copies the economy data tables into the plain C++ selling model, and the model's
// results back into the types Blueprints see. Plugins/FeloniousSim/Tests/EconomyData.h
// does the same from the CSV files for the automated tests: keep the two in step.

#include "Economy/EconomyDataRows.h"

#include "Core/PresetRows.h"
#include "Economy/HaggleColumns.h"
#include "Economy/HaggleRows.h"

// The Unreal enums must line up with the model's, value for value.
static_assert(static_cast<uint8>(EGameWeekday::Monday) == static_cast<uint8>(EconomySim::EWeekday::Monday), "EGameWeekday must match EconomySim::EWeekday");
static_assert(static_cast<uint8>(EGameWeekday::Sunday) == static_cast<uint8>(EconomySim::EWeekday::Sunday), "EGameWeekday must match EconomySim::EWeekday");
static_assert(static_cast<uint8>(EEconomyOrderStatus::Planned) == static_cast<uint8>(EconomySim::EOrderStatus::Planned), "EEconomyOrderStatus must match EconomySim::EOrderStatus");
static_assert(static_cast<uint8>(EEconomyOrderStatus::Haggling) == static_cast<uint8>(EconomySim::EOrderStatus::Haggling), "EEconomyOrderStatus must match EconomySim::EOrderStatus");
static_assert(static_cast<uint8>(EEconomyOrderStatus::PushedByText) == static_cast<uint8>(EconomySim::EOrderStatus::PushedByText), "EEconomyOrderStatus must match EconomySim::EOrderStatus");
static_assert(static_cast<uint8>(EEconomyOrderStatus::Offered) == static_cast<uint8>(EconomySim::EOrderStatus::Offered), "EEconomyOrderStatus must match EconomySim::EOrderStatus");
static_assert(static_cast<uint8>(EHaggleWhere::Either) == static_cast<uint8>(HaggleSim::EWhere::Either), "EHaggleWhere must match HaggleSim::EWhere");
static_assert(static_cast<uint8>(EHaggleTrueWhen::OverRoundTen) == static_cast<uint8>(HaggleSim::ETrueWhen::OverRoundTen), "EHaggleTrueWhen must match HaggleSim::ETrueWhen");
static_assert(static_cast<uint8>(EHaggleOffer::RoundTen) == static_cast<uint8>(HaggleSim::EOffer::RoundTen), "EHaggleOffer must match HaggleSim::EOffer");
static_assert(static_cast<uint8>(EEconomyEventType::OrderTexted) == static_cast<uint8>(EconomySim::EEventType::OrderTexted), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::SaleCompleted) == static_cast<uint8>(EconomySim::EEventType::SaleCompleted), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::DayEnded) == static_cast<uint8>(EconomySim::EEventType::DayEnded), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::WaitingAtDoor) == static_cast<uint8>(EconomySim::EEventType::WaitingAtDoor), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::Remembered) == static_cast<uint8>(EconomySim::EEventType::Remembered), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::StoppedTexting) == static_cast<uint8>(EconomySim::EEventType::StoppedTexting), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::GotSick) == static_cast<uint8>(EconomySim::EEventType::GotSick), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::PreRollsSold) == static_cast<uint8>(EconomySim::EEventType::PreRollsSold), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::OfferAnswered) == static_cast<uint8>(EconomySim::EEventType::OfferAnswered), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyEventType::PushSettled) == static_cast<uint8>(EconomySim::EEventType::PushSettled), "EEconomyEventType must match EconomySim::EEventType");
static_assert(static_cast<uint8>(EEconomyTrustLevel::Wary) == static_cast<uint8>(EconomySim::ETrustLevel::Wary), "EEconomyTrustLevel must match EconomySim::ETrustLevel");
static_assert(static_cast<uint8>(EEconomyTrustLevel::Loyal) == static_cast<uint8>(EconomySim::ETrustLevel::Loyal), "EEconomyTrustLevel must match EconomySim::ETrustLevel");
static_assert(static_cast<uint8>(EEconomyHaggleAnswer::Hold) == static_cast<uint8>(EconomySim::EHaggleAnswer::Hold), "EEconomyHaggleAnswer must match EconomySim::EHaggleAnswer");
static_assert(static_cast<uint8>(EEconomyHaggleAnswer::MeetInMiddle) == static_cast<uint8>(EconomySim::EHaggleAnswer::MeetInMiddle), "EEconomyHaggleAnswer must match EconomySim::EHaggleAnswer");
static_assert(static_cast<uint8>(EEconomyHaggleAnswer::LetThemHaveIt) == static_cast<uint8>(EconomySim::EHaggleAnswer::LetThemHaveIt), "EEconomyHaggleAnswer must match EconomySim::EHaggleAnswer");
static_assert(static_cast<uint8>(EEconomyOfferResult::NotAtDoor) == static_cast<uint8>(EconomySim::EOfferResult::NotAtDoor), "EEconomyOfferResult must match EconomySim::EOfferResult");
static_assert(static_cast<uint8>(EEconomyOfferResult::WalkedAway) == static_cast<uint8>(EconomySim::EOfferResult::WalkedAway), "EEconomyOfferResult must match EconomySim::EOfferResult");
static_assert(static_cast<uint8>(EEconomyOfferResult::AnswerFirst) == static_cast<uint8>(EconomySim::EOfferResult::AnswerFirst), "EEconomyOfferResult must match EconomySim::EOfferResult");
static_assert(static_cast<uint8>(EEconomyOfferResult::BagMoldy) == static_cast<uint8>(EconomySim::EOfferResult::BagMoldy), "EEconomyOfferResult must match EconomySim::EOfferResult");
static_assert(static_cast<uint8>(EEconomyOfferResult::Agreed) == static_cast<uint8>(EconomySim::EOfferResult::Agreed), "EEconomyOfferResult must match EconomySim::EOfferResult");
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
			if (Row != nullptr && PresetRows::InPlay(Row->Version, DemoVersion))
			{
				Out.Emplace(Pair.Key, Row);
			}
		}
		return Out;
	}

	// A data table name as the model spells it: empty for None.
	std::string ModelName(const FName& Name)
	{
		return Name.IsNone() ? std::string() : std::string(TCHAR_TO_UTF8(*Name.ToString()));
	}

	// The memory event a row of DT_TrustEvents is about, or None. Compared as FNames: see Core/ModelNames.h.
	EconomySim::ETrustEvent TrustEventOf(const FName& RowName)
	{
		for (int32 Index = 0; Index < EconomySim::TrustEventCount; ++Index)
		{
			const EconomySim::ETrustEvent Event = static_cast<EconomySim::ETrustEvent>(Index);
			if (RowName == FName(UTF8_TO_TCHAR(EconomySim::TrustEventName(Event))))
			{
				return Event;
			}
		}
		return EconomySim::ETrustEvent::None;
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
		const UDataTable* GradePrices, const UDataTable* Bills, EconomySim::FSetup& OutSetup, TArray<FString>& OutProblems,
		const FTrustRulesRow* TrustRules, const UDataTable* TrustEvents, int32 PlayAsVersion,
		const FHaggleRulesRow* HaggleRules, const UDataTable* HaggleReasons)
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
		OutRules.FirstTextBeforeHour = Rules.FirstTextBeforeHour;
		OutRules.VisitFirstHour = Rules.VisitFirstHour;
		OutRules.DoorWaitMinutes = Rules.DoorWaitMinutes;
		OutRules.FirstVisitHoursAfterText = Rules.FirstVisitHoursAfterText;
		OutRules.bPriceFollowsScore = Rules.bPriceFollowsScore;
		OutRules.bDiscountTries = Rules.bDiscountTries;
		OutRules.bCanOfferLess = Rules.bCanOfferLess;
		OutRules.BiggerBagsFromDay = Rules.BiggerBagsFromDay;
		OutRules.BagsToStepUp = Rules.BagsToStepUp;
		OutRules.BagsAWeekCovered = Rules.BagsAWeekCovered;
		OutRules.RefuseBelowSafety = Rules.RefuseBelowSafety;
		OutRules.BranchGrams = Rules.BranchGrams;
		OutRules.BranchQuality = Rules.BranchQuality;

		// Bills always follow the preset; the other rows can be tried at a later version.
		const int32 RowsVersion = PlayAsVersion > 0 ? PlayAsVersion : Rules.DemoVersion;

		// A slice can bring a size in early: the half and the ounce, for regulars who order bigger bags.
		const std::string Slices = TCHAR_TO_UTF8(*Rules.Slices);
		TArray<FName> SizeNames;
		for (const TPair<FName, uint8*>& Found : PackageSizes->GetRowMap())
		{
			const FPackageSizeRow* Row = reinterpret_cast<const FPackageSizeRow*>(Found.Value);
			if (Row == nullptr || !PresetRows::InPlay(Row->Version, std::string(TCHAR_TO_UTF8(*Row->Slice)), RowsVersion, Slices))
			{
				continue;
			}
			const TPair<FName, const FPackageSizeRow*> Pair(Found.Key, Row);
			EconomySim::FPackageSize Size;
			Size.Name = TCHAR_TO_UTF8(*Pair.Key.ToString());
			Size.Grams = Pair.Value->Grams;
			Size.StreetPrice = ToCents(Pair.Value->StreetPriceUSD);
			Size.PriceShare = Pair.Value->PriceShare;
			OutSetup.PackageSizes.push_back(Size);
			SizeNames.Add(Pair.Key);
		}

		const TArray<TPair<FName, const FCustomerRow*>> CustomerRows = RowsInVersion<FCustomerRow>(Customers, RowsVersion);
		for (const TPair<FName, const FCustomerRow*>& Pair : CustomerRows)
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
			Customer.StartingTrust = Row.StartingTrust;
			Customer.ReferralChancePerWeek = Row.ReferralChancePerWeek;
			Customer.AsksForCreditChance = Row.AsksForCreditChance;
			Customer.bUndercover = Row.bIsUndercover;
			Customer.TakesHalfChance = Row.TakesHalfChance;
			Customer.TopOrder = SizeNames.IndexOfByKey(Row.TopOrder); // one that isn't in this version yet counts as none
			OutSetup.Customers.push_back(Customer);
		}
		// Who sends whom, once every customer of this version is known.
		for (int32 Index = 0; Index < CustomerRows.Num(); ++Index)
		{
			const FName Referrer = CustomerRows[Index].Value->ReferredBy;
			if (Referrer.IsNone())
			{
				continue;
			}
			const int32 ReferrerIndex = CustomerRows.IndexOfByPredicate([&Referrer](const TPair<FName, const FCustomerRow*>& Other) { return Other.Key == Referrer; });
			OutSetup.Customers[static_cast<size_t>(Index)].ReferredBy = ReferrerIndex;
			if (ReferrerIndex == INDEX_NONE)
			{
				OutProblems.Add(FString::Printf(TEXT("%s row %s: ReferredBy %s isn't a customer in this version."),
					*Customers->GetName(), *CustomerRows[Index].Key.ToString(), *Referrer.ToString()));
			}
		}

		// Row names are the plant sim's grades, in EProductGrade order.
		const UEnum* GradeEnum = StaticEnum<EProductGrade>();
		for (const TPair<FName, uint8*>& Found : GradePrices->GetRowMap())
		{
			const FGradePriceRow* Price = reinterpret_cast<const FGradePriceRow*>(Found.Value);
			if (Price == nullptr || !PresetRows::InPlay(Price->Version, std::string(TCHAR_TO_UTF8(*Price->Slice)), RowsVersion, Slices))
			{
				continue;
			}
			const TPair<FName, const FGradePriceRow*> Pair(Found.Key, Price);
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
			OutSetup.GradeAtScore[Grade] = Pair.Value->AtScore > 0.f ? Pair.Value->AtScore : -1.f;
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

		// Version 3: regulars who remember. Off unless the trust rules row is in this version,
		// so earlier versions play exactly as before.
		if (TrustRules != nullptr && PresetRows::InPlay(TrustRules->Version, RowsVersion)
			&& CheckTable(TrustEvents, FTrustEventRow::StaticStruct(), TEXT("Trust Events"), OutProblems))
		{
			EconomySim::FTrust& Trust = OutSetup.Trust;
			Trust.bEnabled = true;
			EconomySim::FTrustRules& Out = Trust.Rules;
			Out.MaxMemories = TrustRules->MaxMemories;
			Out.ForgetBelow = TrustRules->ForgetBelow;
			Out.LineMinStrength = TrustRules->LineMinStrength;
			Out.LineCooldownDays = TrustRules->LineCooldownDays;
			Out.OnTimeMinutes = TrustRules->OnTimeMinutes;
			Out.WaitingTextMinutes = TrustRules->WaitingTextMinutes;
			Out.ReplyWithinMinutes = TrustRules->ReplyWithinMinutes;
			Out.OrdersAtZeroTrust = TrustRules->OrdersAtZeroTrust;
			Out.OrdersAtFullTrust = TrustRules->OrdersAtFullTrust;
			Out.StopsOrderingBelowTrust = TrustRules->StopsOrderingBelowTrust;
			Out.PayAtZeroTrust = TrustRules->PayAtZeroTrust;
			Out.PayAtFullTrust = TrustRules->PayAtFullTrust;
			Out.WalkAwayAtZeroTrust = TrustRules->WalkAwayAtZeroTrust;
			Out.WalkAwayAtFullTrust = TrustRules->WalkAwayAtFullTrust;
			Out.TipFromTrust = TrustRules->TipFromTrust;
			Out.TipChanceAtFullTrust = TrustRules->TipChanceAtFullTrust;
			Out.TipPercent = TrustRules->TipPercent;
			Out.ReferralFromTrust = TrustRules->ReferralFromTrust;
			Out.ReferralAtFullTrust = TrustRules->ReferralAtFullTrust;
			Out.ReferralTrustShare = TrustRules->ReferralTrustShare;
			Out.CreditFromTrust = TrustRules->CreditFromTrust;
			Out.WaryBelowStart = TrustRules->WaryBelowStart;
			Out.LoyalAboveStart = TrustRules->LoyalAboveStart;
			Out.SickBelowSafety = TrustRules->SickBelowSafety;
			Out.SickAfterHours = TrustRules->SickAfterHours;
			Out.SickDays = TrustRules->SickDays;
			Out.SampleMinGrams = TrustRules->SampleMinGrams;
			Out.SampleAfterHours = TrustRules->SampleAfterHours;

			for (const TPair<FName, const FTrustEventRow*>& Pair : RowsInVersion<FTrustEventRow>(TrustEvents, RowsVersion))
			{
				const EconomySim::ETrustEvent Event = TrustEventOf(Pair.Key);
				if (Event == EconomySim::ETrustEvent::None)
				{
					OutProblems.Add(FString::Printf(TEXT("%s row %s: the regulars' memory has no event by this name, so nothing would ever raise it."),
						*TrustEvents->GetName(), *Pair.Key.ToString()));
					continue;
				}
				EconomySim::FTrustEventRule& Rule = Trust.Events[static_cast<int>(Event)];
				Rule.bLoaded = true;
				Rule.TrustChange = Pair.Value->TrustChange;
				Rule.WordOfMouth = Pair.Value->WordOfMouth;
				Rule.HalfLifeDays = Pair.Value->HalfLifeDays;
				Rule.OrderLine = ModelName(Pair.Value->OrderLine);
				Rule.DoorLine = ModelName(Pair.Value->DoorLine);
			}
		}

		// Haggling: filled whenever its tables are given, whether the preset switches it on or not. Like the
		// memory above, it's left out when no rules row is given, so a preset with the switch on still plays.
		if (HaggleRules == nullptr)
		{
			OutSetup.Rules.bDiscountTries = false;
		}
		if (HaggleRules != nullptr && CheckTable(HaggleReasons, FHaggleReasonRow::StaticStruct(), TEXT("Haggle Reasons"), OutProblems))
		{
			HaggleSim::FData& Haggle = OutSetup.Haggle;
			HaggleSim::FRules& Out = Haggle.Rules;
			Out.TextShare = HaggleRules->TextShare;
			Out.AfterThinBag = HaggleRules->AfterThinBag;
			Out.BluffWalkShare = HaggleRules->BluffWalkShare;
			Out.CaughtWalkPush = HaggleRules->CaughtWalkPush;
			Out.MostWalkChance = HaggleRules->MostWalkChance;
			Out.FairBagGrams = HaggleRules->FairBagGrams;
			Out.EyeNoticeShare = HaggleRules->EyeNoticeShare;
			Out.MostExtraShare = HaggleRules->MostExtraShare;
			Out.FullGiftShare = HaggleRules->FullGiftShare;
			Out.ThinBagUrge = HaggleRules->ThinBagUrge;
			Out.FatBagUrge = HaggleRules->FatBagUrge;
			Out.KindUrge = HaggleRules->KindUrge;
			Out.NamesPriceUpToShare = HaggleRules->NamesPriceUpToShare;
			Out.NamedPriceShare = HaggleRules->NamedPriceShare;

			for (const TPair<FName, const FHaggleReasonRow*>& Pair : RowsInVersion<FHaggleReasonRow>(HaggleReasons, RowsVersion))
			{
				HaggleSim::FReason Reason;
				Reason.Name = TCHAR_TO_UTF8(*Pair.Key.ToString());
				Reason.Where = static_cast<HaggleSim::EWhere>(Pair.Value->Where);
				Reason.TrueWhen = static_cast<HaggleSim::ETrueWhen>(Pair.Value->TrueWhen);
				Reason.Offer = static_cast<HaggleSim::EOffer>(Pair.Value->Offer);
				Reason.bCanBluff = Pair.Value->bCanBluff;
				Reason.Amount = Pair.Value->Amount;
				Reason.OfferOff = Pair.Value->OfferOff;
				Reason.WalkPush = Pair.Value->WalkPush;
				Reason.Weight = Pair.Value->Weight;
				Haggle.Reasons.push_back(Reason);
			}

			// The same customers in the same order as OutSetup.Customers.
			for (const TPair<FName, const FCustomerRow*>& Pair : CustomerRows)
			{
				HaggleSim::FPerson Person;
				Person.Name = TCHAR_TO_UTF8(*Pair.Key.ToString());
				Person.DiscountTryChance = Pair.Value->DiscountTryChance;
				Person.BluffShare = Pair.Value->BluffShare;
				Person.TakesExtraChance = Pair.Value->TakesExtraChance;
				Person.NoticesAtHomeChance = Pair.Value->NoticesAtHomeChance;
				Person.bNeverHaggles = Pair.Value->bNeverHaggles;
				Haggle.People.push_back(Person);
			}

			HaggleSim::ValidateData(Haggle, [&OutProblems](const char* Column, const char* Problem)
			{
				OutProblems.Add(FString::Printf(TEXT("The haggling's %s %s."), UTF8_TO_TCHAR(Column), UTF8_TO_TCHAR(Problem)));
			});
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
		case ELine::Waiting:       return TEXT("Waiting");
		case ELine::GaveUp:        return TEXT("GaveUp");
		case ELine::AsksCredit:    return TEXT("AsksCredit");
		case ELine::CreditRefused: return TEXT("CreditRefused");
		case ELine::Referral:      return TEXT("Referral");
		case ELine::Tip:           return TEXT("Tip");
		case ELine::StopsTexting:  return TEXT("StopsTexting");
		case ELine::NoAnswer:      return TEXT("NoAnswer");
		case ELine::BadBatch:      return TEXT("BadBatch");
		case ELine::ThinBag:       return TEXT("ThinBag");
		case ELine::GotDiscount:   return TEXT("GotDiscount");
		case ELine::OfferTakes:    return TEXT("OfferTakes");
		case ELine::OfferWaits:    return TEXT("OfferWaits");
		case ELine::NoExtra:       return TEXT("NoExtra");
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
