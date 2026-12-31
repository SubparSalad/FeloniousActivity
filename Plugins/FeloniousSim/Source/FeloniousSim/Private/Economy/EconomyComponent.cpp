// The money side of a run. See EconomyComponent.h.

#include "Economy/EconomyComponent.h"

#include "Economy/HaggleRows.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Misc/DateTime.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/HaggleSave.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "../Saving/SaveLimits.h"
#include "TimerManager.h"

UEconomyComponent::UEconomyComponent()
{
	// The economy changes when the game clock or a player says so, never per frame.
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UEconomyComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UEconomyComponent, View, Params);
}

void UEconomyComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!HasServerAuthority())
	{
		return;
	}

	if (LoadRows())
	{
		if (bSaveAndLoad && RestoreFromSave())
		{
			// The run carries on where it was left.
		}
		else
		{
			StartNewRun();
		}
	}

	if (bRunOwnClock)
	{
		if (RealSecondsPerGameHour > 0.f)
		{
			GetWorld()->GetTimerManager().SetTimer(TestClockTimer, this, &UEconomyComponent::TickTestClock, RealSecondsPerGameHour, true);
		}
		else
		{
			ReportProblem(TEXT("Run Own Clock is on but Real Seconds Per Game Hour is 0, so no orders will come."));
		}
	}
}

void UEconomyComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TestClockTimer);
	}
	Super::EndPlay(EndPlayReason);
}

bool UEconomyComponent::HasServerAuthority() const
{
	// An actor that doesn't replicate has authority on every machine, a guest's too.
	// So also ask that this isn't a guest's copy, or each guest would run a game of their own.
	const AActor* Owner = GetOwner();
	return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
}

void UEconomyComponent::ReportProblem(const FString& Message) const
{
	const FString Full = FString::Printf(TEXT("%s: %s"), *GetPathNameSafe(this), *Message);
	UE_LOG(LogFeloniousSim, Error, TEXT("%s"), *Full);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 10.f, FColor::Red, Full);
	}
}

bool UEconomyComponent::LoadRows()
{
	bRowsLoaded = false;
	static const FString Context(TEXT("UEconomyComponent"));
	const FGameRulesRow* RulesRow = GameRules.GetRow<FGameRulesRow>(Context);
	if (RulesRow == nullptr)
	{
		ReportProblem(TEXT("pick a Game Rules row from DT_GameRules (such as VersionOne) in the Details panel."));
		return false;
	}

	// Version 3's memory is optional: with no Trust Rules row set, regulars simply don't remember.
	const FTrustRulesRow* TrustRulesRow = nullptr;
	TArray<FString> Problems;
	if (TrustRules.DataTable != nullptr)
	{
		TrustRulesRow = TrustRules.GetRow<FTrustRulesRow>(Context);
		if (TrustRulesRow == nullptr)
		{
			Problems.Add(TEXT("pick the Demo row of DT_TrustRules for Trust Rules in the Details panel, or clear it."));
		}
	}
	const FHaggleRulesRow* HaggleRulesRow = nullptr;
	if (HaggleRules.DataTable != nullptr)
	{
		HaggleRulesRow = HaggleRules.GetRow<FHaggleRulesRow>(Context);
		if (HaggleRulesRow == nullptr)
		{
			Problems.Add(TEXT("pick the Demo row of DT_HaggleRules for Haggle Rules in the Details panel, or clear it."));
		}
	}
	EconomyRows::BuildSetup(*RulesRow, Customers, PackageSizes, GradePrices, Bills, Setup, Problems, TrustRulesRow, TrustEvents, PlayAsDemoVersion,
		HaggleRulesRow, HaggleReasons);
	for (const FString& Problem : Problems)
	{
		ReportProblem(Problem);
	}
	bRowsLoaded = Problems.IsEmpty();
	return bRowsLoaded;
}

void UEconomyComponent::StartNewRun()
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return;
	}
	const uint64 RunSeed = Seed != 0 ? static_cast<uint64>(Seed) : static_cast<uint64>(FDateTime::UtcNow().GetTicks());
	const EconomySim::FMinute WakeUp = static_cast<EconomySim::FMinute>(Setup.Rules.WakeUpHour) * EconomySim::MinutesPerHour;
	// A run saved before it had a money side carries on from its clock's time. From the first
	// morning, every day since would be played at once, with every order missed.
	EconomySim::FMinute Start = WakeUp;
	USaveGameSubsystem* Save = bSaveAndLoad ? USaveGameSubsystem::Get(this) : nullptr;
	const SaveSim::FSection* ClockSection = Save ? Save->FindSection(SaveSim::Section::Clock, FString()) : nullptr;
	SaveSim::FClockSave Clock;
	std::string ClockProblem; // the clock says what is wrong with its own section
	if (ClockSection != nullptr && SaveSim::ReadClock(*ClockSection, Clock, ClockProblem))
	{
		Start = FMath::Max<EconomySim::FMinute>(Start, Clock.GameMinutes);
	}
	EconomySim::FEvents Events;
	Model = EconomySim::NewEconomy(Setup, Start, RunSeed, Events);
	Publish(Events);
}

void UEconomyComponent::AdvanceToMinute(int64 Minute)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return;
	}
	if (!SaveSim::Limits::IsMinute(Minute))
	{
		// The model would go there and save it, and the save would then be refused on loading.
		ReportProblem(FString::Printf(TEXT("Advance To Minute was given minute %lld, which is below zero or later than a save can hold, so the clock wasn't moved."), static_cast<long long>(Minute)));
		return;
	}
	EconomySim::FEvents Events;
	const int64 Before = Model.Minute;
	EconomySim::AdvanceTo(Model, Setup, Minute, Events);
	// The day clock moves the money on every game minute. A minute in which nothing happened isn't
	// worth a write to disk: the next hour's end saves it, and the clock is saved no more often.
	Publish(Events, !Events.empty() || Before / 60 != Model.Minute / 60);
}

void UEconomyComponent::AdvanceGameMinutes(int32 Minutes)
{
	if (Minutes > 0)
	{
		AdvanceToMinute(Model.Minute + Minutes);
	}
}

float UEconomyComponent::SetPricePerGram(float PricePerGramUSD)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return View.PricePerGramUSD;
	}
	EconomySim::FCents Asked = 0;
	if (!EconomySim::DollarsToCents(PricePerGramUSD, Asked))
	{
		ReportProblem(TEXT("Set Price Per Gram was given a price that isn't a real number, so the price wasn't changed."));
		return View.PricePerGramUSD;
	}
	const EconomySim::FCents Set = EconomySim::SetPricePerGram(Model, Setup, Asked);
	Publish({});
	return EconomyRows::ToDollars(Set);
}

bool UEconomyComponent::AnswerOrder(int32 OrderId, bool bAccept)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return false;
	}
	EconomySim::FEvents Events;
	const bool bAnswered = EconomySim::AnswerOrder(Model, Setup, OrderId, bAccept, Events);
	Publish(Events);
	return bAnswered;
}

EEconomyOfferResult UEconomyComponent::OfferSealedBag(int32 OrderId, const CraftSim::FBag& Bag, bool bByWeight)
{
	return OfferModelBag(OrderId, EconomySim::BagForSale(Bag), bByWeight);
}

EEconomyOfferResult UEconomyComponent::DebugOfferBag(int32 OrderId, float Grams, EProductGrade Grade, float Safety, bool bByWeight)
{
	EconomySim::FBag Bag;
	Bag.Grams = Grams;
	Bag.Grade = static_cast<PlantSim::EGrade>(Grade);
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return EEconomyOfferResult::NotAtDoor;
	}
	if (!FMath::IsFinite(Safety))
	{
		// A counter-offer keeps the bag on the order, and a save with such a bag is refused on loading.
		ReportProblem(TEXT("Debug Offer Bag was given a Safety that isn't a real number, so nothing was offered."));
		return EEconomyOfferResult::NotAtDoor;
	}
	Bag.Safety = FMath::Clamp(Safety, 0.f, 100.f);
	return OfferModelBag(OrderId, Bag, bByWeight);
}

EEconomyOfferResult UEconomyComponent::OfferModelBag(int32 OrderId, const EconomySim::FBag& Bag, bool bByWeight)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return EEconomyOfferResult::NotAtDoor;
	}
	const int32 Grade = static_cast<int32>(Bag.Grade);
	if (Grade < 0 || Grade >= EconomySim::GradeCount)
	{
		// The order keeps the bag it was offered, and a regular remembers its grade. The save refuses
		// a grade that isn't one of the five, so this one bag would stop the cash and orders loading.
		ReportProblem(TEXT("a bag was offered with a grade that isn't one of the five (Shake to Exotic), so nothing was offered."));
		return EEconomyOfferResult::NotAtDoor;
	}
	// The cash and the customer change as one save action. Whatever hands over the bag
	// should open its own FSaveActionScope around taking the bag and calling Offer Sealed Bag,
	// so the bag leaving and the cash arriving are saved together too.
	FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
	EconomySim::FEvents Events;
	const EconomySim::EOfferResult Result = EconomySim::OfferBag(Model, Setup, OrderId, Bag, Events, EconomySim::FCharm(),
		bByWeight ? EconomySim::EBagPrice::ByWeight : EconomySim::EBagPrice::Agreed);
	Publish(Events);
	return static_cast<EEconomyOfferResult>(Result);
}

EEconomyOfferResult UEconomyComponent::AnswerHaggle(int32 OrderId, bool bHoldPrice)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return EEconomyOfferResult::NotAtDoor;
	}
	FSaveActionScope SaveAction(USaveGameSubsystem::Get(this)); // a sale: cash and customer saved together
	EconomySim::FEvents Events;
	const EconomySim::EHaggleAnswer Answer = bHoldPrice ? EconomySim::EHaggleAnswer::Hold : EconomySim::EHaggleAnswer::MeetInMiddle;
	const EconomySim::EOfferResult Result = EconomySim::AnswerHaggle(Model, Setup, OrderId, Answer, Events);
	Publish(Events);
	return static_cast<EEconomyOfferResult>(Result);
}

EEconomyOfferResult UEconomyComponent::AnswerPush(int32 OrderId, EEconomyHaggleAnswer Answer)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return EEconomyOfferResult::NotAtDoor;
	}
	FSaveActionScope SaveAction(USaveGameSubsystem::Get(this)); // a sale: cash and customer saved together
	EconomySim::FEvents Events;
	const EconomySim::EOfferResult Result = EconomySim::AnswerHaggle(Model, Setup, OrderId, static_cast<EconomySim::EHaggleAnswer>(Answer), Events);
	Publish(Events);
	return static_cast<EEconomyOfferResult>(Result);
}

bool UEconomyComponent::DebugForcePush(FName Customer, FName Reason)
{
	const int Who = CustomerIndex(Customer);
	int Which = -1;
	for (int Index = 0; Index < static_cast<int>(Setup.Haggle.Reasons.size()); ++Index)
	{
		if (FName(UTF8_TO_TCHAR(Setup.Haggle.Reasons[static_cast<size_t>(Index)].Name.c_str())) == Reason)
		{
			Which = Index;
		}
	}
	if (!HasServerAuthority() || !bRowsLoaded || !Setup.Rules.bDiscountTries || Who < 0 || Which < 0)
	{
		return false;
	}
	Setup.Haggle.ForcedCustomer = Who;
	Setup.Haggle.ForcedReason = Which;
	return true;
}

FString UEconomyComponent::DebugDescribeHaggle(int32 OrderId) const
{
	const EconomySim::FOrder* Order = EconomySim::FindOrder(Model, OrderId);
	if (Order == nullptr || Order->Customer < 0 || Order->Customer >= static_cast<int>(Setup.Customers.size()))
	{
		return FString();
	}
	const EconomySim::FCustomer& Customer = Setup.Customers[static_cast<size_t>(Order->Customer)];
	const HaggleSim::FDice Dice = HaggleSim::DiceFor(Order->Haggle.Dice);
	const int Reason = Order->Haggle.Reason;
	const bool bHasReason = Reason >= 0 && Reason < static_cast<int>(Setup.Haggle.Reasons.size());
	return FString::Printf(
		TEXT("Order %d haggle: agreed $%.2f, %s usually pays $%.2f and at most $%.2f a gram (before trust and bud). Rolls: push %.2f, where %.2f, bluff %.2f, reason %.2f, hold %.2f, extra %.2f, notice %.2f. %s"),
		OrderId, EconomyRows::ToDollars(Order->AskPrice), UTF8_TO_TCHAR(Customer.Name.c_str()), EconomyRows::ToDollars(Customer.PaysPerGram),
		EconomyRows::ToDollars(Customer.HaggleLimitPerGram), Dice.Push, Dice.Where, Dice.Bluff, Dice.Reason, Dice.Hold, Dice.Extra, Dice.Notice,
		bHasReason ? *FString::Printf(TEXT("Reason: %s, %s."), UTF8_TO_TCHAR(Setup.Haggle.Reasons[static_cast<size_t>(Reason)].Name.c_str()),
			Order->Haggle.bReasonTrue ? TEXT("true") : TEXT("a bluff")) : TEXT("No reason given."));
}

bool UEconomyComponent::AnswerDoor(int32 OrderId)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return false;
	}
	EconomySim::FEvents Events;
	const bool bAnswered = EconomySim::AnswerDoor(Model, Setup, OrderId, Events);
	if (bAnswered)
	{
		Publish(Events); // only then: a room that answers its open door on every On View Changed would never be done
	}
	return bAnswered;
}

bool UEconomyComponent::SendAway(int32 OrderId)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return false;
	}
	EconomySim::FEvents Events;
	const bool bSent = EconomySim::SendAway(Model, Setup, OrderId, Events);
	Publish(Events);
	return bSent;
}

TArray<FEconomyEvent> UEconomyComponent::GetVisitorsAtDoor() const
{
	TArray<FEconomyEvent> Visitors;
	if (HasServerAuthority() && bRowsLoaded)
	{
		for (const EconomySim::FEvent& Knock : EconomySim::VisitorsAtDoor(Model, Setup))
		{
			Visitors.Add(ToBlueprintEvent(Knock));
		}
	}
	return Visitors;
}

float UEconomyComponent::BagPriceUSD(float PricePerGramUSD, float Grams)
{
	return EconomyRows::ToDollars(EconomySim::BagPrice(EconomyRows::ToCents(PricePerGramUSD), Grams));
}

void UEconomyComponent::DebugSetCash(float CashUSD)
{
	if (!HasServerAuthority() || !bRowsLoaded)
	{
		return;
	}
	EconomySim::FCents Cash = 0;
	if (!EconomySim::DollarsToCents(CashUSD, Cash))
	{
		ReportProblem(TEXT("Debug Set Cash was given an amount that isn't a real number, so the jar wasn't changed."));
		return;
	}
	Model.Cash = FMath::Max<int64>(0, Cash);
	Publish({});
}

FString UEconomyComponent::DebugDescribeRegular(FName Customer) const
{
	const int Index = CustomerIndex(Customer);
	if (!HasServerAuthority() || !bRowsLoaded || Index < 0 || Index >= static_cast<int>(Model.Regulars.size()))
	{
		return FString::Printf(TEXT("%s isn't a customer in this version."), *Customer.ToString());
	}
	if (!Setup.Trust.bEnabled)
	{
		return TEXT("Regulars don't remember before demo version 3 (or Trust Rules isn't set).");
	}
	const EconomySim::FRegular& Regular = Model.Regulars[static_cast<size_t>(Index)];
	FString Out = FString::Printf(TEXT("%s: trust %.1f, owes $%.2f"), *Customer.ToString(), Regular.Trust, EconomyRows::ToDollars(Regular.Owed));
	for (const EconomySim::FMemory& Memory : Regular.Memories)
	{
		Out += FString::Printf(TEXT("\n  day %d %s, vivid %.1f of %.1f"), EconomySim::DayOf(Memory.Minute), UTF8_TO_TCHAR(EconomySim::TrustEventName(Memory.Event)),
			EconomySim::MemoryStrength(Setup.Trust, Memory, Model.Minute), Memory.Strength);
	}
	return Out;
}

bool UEconomyComponent::IntroduceFriend(FName Friend)
{
	const int Index = CustomerIndex(Friend);
	if (!HasServerAuthority() || !bRowsLoaded || Index < 0)
	{
		return false;
	}
	EconomySim::FEvents Events;
	const bool bIntroduced = EconomySim::IntroduceFriend(Model, Setup, Index, Events);
	Publish(Events);
	return bIntroduced;
}

void UEconomyComponent::DebugSetTrust(FName Customer, float Trust)
{
	const int Index = CustomerIndex(Customer);
	if (!HasServerAuthority() || !bRowsLoaded || Index < 0 || Index >= static_cast<int>(Model.Regulars.size()) || !FMath::IsFinite(Trust))
	{
		return;
	}
	Model.Regulars[static_cast<size_t>(Index)].Trust = FMath::Clamp(static_cast<double>(Trust), 0.0, 100.0);
	Publish({}); // so the change is saved, as with Debug Set Cash
}

bool UEconomyComponent::RestoreFromSave()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	if (Save == nullptr)
	{
		return false;
	}
	SaveRun = Save->GetRunNumber(); // this is the run the money side belongs to from here on
	// (Named ...Section so they don't hide the component's Customers and Bills tables.)
	const SaveSim::FSection* MoneySection = Save->FindSection(SaveSim::Section::Money, FString());
	const SaveSim::FSection* OrdersSection = Save->FindSection(SaveSim::Section::Orders, FString());
	const SaveSim::FSection* BillsSection = Save->FindSection(SaveSim::Section::Bills, FString());
	const SaveSim::FSection* RegularsSection = Save->FindSection(SaveSim::Section::Regulars, FString()); // version 3 only
	if (MoneySection == nullptr && OrdersSection == nullptr && BillsSection == nullptr)
	{
		return false; // a new run
	}

	// Start from a fresh economy, so anything the save doesn't mention (a regular added
	// to the tables since) starts fresh, then put back what was saved.
	EconomySim::FEvents Ignored;
	const EconomySim::FMinute WakeUp = static_cast<EconomySim::FMinute>(Setup.Rules.WakeUpHour) * EconomySim::MinutesPerHour;
	EconomySim::FEconomy Loaded = EconomySim::NewEconomy(Setup, WakeUp, 1, Ignored);
	std::vector<std::string> Notes;
	std::string Problem;
	if (!SaveSim::ReadEconomy(MoneySection, OrdersSection, BillsSection, RegularsSection, Setup, Loaded, Notes, Problem))
	{
		bKeepSaveUntouched = true;
		ReportProblem(FString::Printf(TEXT("couldn't load the cash and orders from the save (%s). The save is left as it is."), UTF8_TO_TCHAR(Problem.c_str())));
		return false;
	}
	for (const std::string& Note : Notes)
	{
		UE_LOG(LogFeloniousSim, Warning, TEXT("%s: %s"), *GetPathNameSafe(this), UTF8_TO_TCHAR(Note.c_str()));
	}
	Model = SaveSim::BeforeTheOffer(MoveTemp(Loaded)); // a save from before this rule may have one open
	Publish({});
	return true;
}

void UEconomyComponent::WriteToSave()
{
	if (!bSaveAndLoad || bKeepSaveUntouched || !HasServerAuthority())
	{
		return;
	}
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	if (Save == nullptr)
	{
		return;
	}
	// The sections always change together, so a crash can't leave the jar and the customers
	// out of step, or a bag given on credit off the regular's book.
	FSaveActionScope SaveAction(Save);
	SaveSim::FEconomySave Saved = SaveSim::WriteEconomy(SaveSim::BeforeTheOffer(Model), Setup); // an open haggle is never saved
	Save->WriteSection(SaveSim::Section::Money, FString(), MoveTemp(Saved.Money), SaveRun);
	Save->WriteSection(SaveSim::Section::Orders, FString(), MoveTemp(Saved.Orders), SaveRun);
	Save->WriteSection(SaveSim::Section::Bills, FString(), MoveTemp(Saved.Bills), SaveRun);
	if (Saved.bHasRegulars)
	{
		Save->WriteSection(SaveSim::Section::Regulars, FString(), MoveTemp(Saved.Regulars), SaveRun); // demo version 3
	}
}

void UEconomyComponent::TickTestClock()
{
	AdvanceGameMinutes(static_cast<int32>(EconomySim::MinutesPerHour));
}

FName UEconomyComponent::CustomerName(int Index) const
{
	return Index >= 0 && Index < static_cast<int>(Setup.Customers.size()) ? FName(UTF8_TO_TCHAR(Setup.Customers[static_cast<size_t>(Index)].Name.c_str())) : NAME_None;
}

FName UEconomyComponent::PackageName(int Index) const
{
	return Index >= 0 && Index < static_cast<int>(Setup.PackageSizes.size()) ? FName(UTF8_TO_TCHAR(Setup.PackageSizes[static_cast<size_t>(Index)].Name.c_str())) : NAME_None;
}

FName UEconomyComponent::BillName(int Index) const
{
	return Index >= 0 && Index < static_cast<int>(Setup.Bills.size()) ? FName(UTF8_TO_TCHAR(Setup.Bills[static_cast<size_t>(Index)].Name.c_str())) : NAME_None;
}

int UEconomyComponent::CustomerIndex(FName Customer) const
{
	for (int Index = 0; Index < static_cast<int>(Setup.Customers.size()); ++Index)
	{
		if (CustomerName(Index) == Customer)
		{
			return Index;
		}
	}
	return -1;
}

FEconomyEvent UEconomyComponent::ToBlueprintEvent(const EconomySim::FEvent& Event) const
{
	FEconomyEvent Out;
	Out.Type = static_cast<EEconomyEventType>(Event.Type);
	Out.Minute = Event.Minute;
	Out.OrderId = Event.OrderId;
	Out.Customer = CustomerName(Event.Customer);
	Out.Package = PackageName(Event.Package);
	Out.AskedPackage = PackageName(Event.AskedPackage);
	Out.Bill = BillName(Event.Bill);
	Out.AmountUSD = EconomyRows::ToDollars(Event.Amount);
	Out.Grams = Event.Grams;
	Out.VisitMinute = Event.VisitMinute;
	Out.bFirstVisit = Event.bFirstVisit;
	Out.Line = EconomyRows::LineName(Event.Line);
	Out.BagLine = EconomyRows::LineName(Event.BagLine);
	Out.MemoryLine = Event.MemoryLine.empty() ? NAME_None : FName(UTF8_TO_TCHAR(Event.MemoryLine.c_str()));
	Out.TrustEvent = Event.TrustEvent == EconomySim::ETrustEvent::None ? NAME_None : FName(UTF8_TO_TCHAR(EconomySim::TrustEventName(Event.TrustEvent)));
	Out.TrustChange = static_cast<float>(Event.TrustChange);
	Out.Friend = CustomerName(Event.Friend);
	Out.bOnCredit = Event.bOnCredit;
	Out.TrustLevel = static_cast<EEconomyTrustLevel>(Event.TrustLevel);
	Out.MemoryDetail = static_cast<float>(EconomySim::MemoryDetailInPlainUnits(Event.TrustEvent, Event.MemoryDetail));
	Out.Count = Event.Count;
	Out.bByText = Event.bByText;
	Out.bFoundAtHome = Event.bFoundAtHome;
	return Out;
}

void UEconomyComponent::Publish(const EconomySim::FEvents& Events, bool bSave)
{
	// The debug room asks for one push, so once it has come the dice decide again.
	for (const EconomySim::FEvent& Event : Events)
	{
		// A word about a thin bag or a last offer gives no reason, and leaves it waiting.
		if (Event.Type == EconomySim::EEventType::HaggleStarted && Event.Customer == Setup.Haggle.ForcedCustomer
			&& Event.Reason == Setup.Haggle.ForcedReason)
		{
			Setup.Haggle.ForcedCustomer = -1;
			Setup.Haggle.ForcedReason = -1;
		}
	}
	// Whatever is saved by those who hear of this change below is saved with it, as one action. The
	// phone's log writes an order's text down that way, so a crash can't keep one and lose the other.
	FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));

	FEconomyView Next;
	Next.bReady = true;
	Next.Minute = Model.Minute;
	Next.Day = EconomySim::DayOf(Model.Minute);
	Next.CashCents = Model.Cash;
	Next.CashUSD = EconomyRows::ToDollars(Model.Cash);
	Next.PricePerGramUSD = EconomyRows::ToDollars(Model.PricePerGram);
	if (!Setup.Bills.empty())
	{
		Next.DaysUntilRent = EconomySim::DaysUntilDue(Model, 0);
		Next.RentUSD = EconomyRows::ToDollars(Setup.Bills[0].Amount);
	}
	Next.bEvicted = Model.bEvicted;
	for (const EconomySim::FOrder& Order : Model.Orders)
	{
		if (Order.Status == EconomySim::EOrderStatus::Planned)
		{
			continue; // players learn of an order when the phone buzzes
		}
		FEconomyOrderView& OrderView = Next.Orders.AddDefaulted_GetRef();
		OrderView.OrderId = Order.Id;
		OrderView.Customer = CustomerName(Order.Customer);
		OrderView.Package = PackageName(Order.Package);
		OrderView.Status = static_cast<EEconomyOrderStatus>(Order.Status);
		OrderView.bFirstOrder = Order.bFirstOrder;
		OrderView.TextMinute = Order.TextMinute;
		OrderView.VisitMinute = Order.VisitMinute;
		OrderView.AskUSD = EconomyRows::ToDollars(EconomySim::PriceAsked(Setup, Order)); // by weight, what holding would charge
		OrderView.OfferUSD = EconomyRows::ToDollars(Order.OfferPrice);
		OrderView.MiddleUSD = EconomyRows::ToDollars(Order.MiddlePrice);
		OrderView.bOnCredit = Order.bOnCredit;
		OrderView.bDoorAnswered = Order.bDoorAnswered;
	}
	const EconomySim::FDayLedger& Day = Model.Yesterday;
	Next.LastDay.Day = Day.Day;
	Next.LastDay.MoneyInUSD = EconomyRows::ToDollars(Day.MoneyIn);
	Next.LastDay.MoneyOutUSD = EconomyRows::ToDollars(Day.MoneyOut);
	Next.LastDay.BagsSold = Day.BagsSold;
	Next.LastDay.GramsSold = Day.GramsSold;
	Next.LastDay.OrdersTexted = Day.OrdersTexted;
	Next.LastDay.CustomersLost = Day.CustomersLost;
	Next.LastDay.CashAtEndUSD = EconomyRows::ToDollars(Day.CashAtEnd);
	Next.LastDay.TipsUSD = EconomyRows::ToDollars(Day.Tips);
	Next.LastDay.CreditGivenUSD = EconomyRows::ToDollars(Day.CreditGiven);
	Next.LastDay.CreditRepaidUSD = EconomyRows::ToDollars(Day.CreditRepaid);
	Next.LastDay.CustomersSick = Day.CustomersSick;
	Next.LastDay.PreRollsSold = Day.PreRollsSold;
	for (int Index = 0; Index < static_cast<int>(Model.Regulars.size()); ++Index)
	{
		const EconomySim::FRegular& Regular = Model.Regulars[static_cast<size_t>(Index)];
		if (Regular.Owed > 0)
		{
			FEconomyRegularView& RegularView = Next.Regulars.AddDefaulted_GetRef();
			RegularView.Customer = CustomerName(Index);
			RegularView.OwedUSD = EconomyRows::ToDollars(Regular.Owed);
		}
	}

	View = MoveTemp(Next);
	MARK_PROPERTY_DIRTY_FROM_NAME(UEconomyComponent, View, this);

	// Every change to the economy ends here, so this is where it gets saved.
	if (bSave)
	{
		WriteToSave();
	}

	OnModelEvents.Broadcast(Events);
	OnViewChanged.Broadcast(View);

	if (!Events.empty())
	{
		TArray<FEconomyEvent> Out;
		Out.Reserve(static_cast<int32>(Events.size()));
		for (const EconomySim::FEvent& Event : Events)
		{
			Out.Add(ToBlueprintEvent(Event));
		}
		MulticastEvents(Out);
	}
}

void UEconomyComponent::OnRep_View()
{
	OnViewChanged.Broadcast(View);
}

void UEconomyComponent::MulticastEvents_Implementation(const TArray<FEconomyEvent>& Events)
{
	for (const FEconomyEvent& Event : Events)
	{
		OnEconomyEvent.Broadcast(Event);
	}
}
