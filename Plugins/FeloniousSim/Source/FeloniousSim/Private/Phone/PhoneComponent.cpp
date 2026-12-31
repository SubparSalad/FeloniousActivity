#include "Phone/PhoneComponent.h"

#include "Core/GameRulesRow.h"
#include "Economy/EconomyComponent.h"
#include "Economy/EconomyDataRows.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameStateBase.h"
#include "Misc/DateTime.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Phone/PhoneFeed.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Story/BarkBook.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

namespace
{
	UDataTable* RoomTable(const TCHAR* Name)
	{
		return LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Name, Name));
	}

	std::string ToStd(const FString& Text)
	{
		return std::string(TCHAR_TO_UTF8(*Text));
	}
}

FPhoneTextView ViewOfText(const PhoneSim::FText& Text)
{
	FPhoneTextView Out;
	Out.Thread = FName(UTF8_TO_TCHAR(Text.Thread.c_str()));
	Out.Minute = Text.Minute;
	Out.Row = Text.Row.empty() ? FName() : FName(UTF8_TO_TCHAR(Text.Row.c_str()));
	Out.Order = Text.Order;
	Out.bRead = Text.bRead;
	for (const PhoneSim::FValue& Value : Text.Values)
	{
		FPhoneValueView& OutValue = Out.Values.AddDefaulted_GetRef();
		OutValue.Token = UTF8_TO_TCHAR(Value.Token.c_str());
		OutValue.Kind = static_cast<uint8>(Value.Kind);
		OutValue.Whole = Value.Whole;
		OutValue.Grams = Value.Grams;
		OutValue.Name = UTF8_TO_TCHAR(Value.Name.c_str());
	}
	return Out;
}

UPhoneComponent::UPhoneComponent()
{
	// The phone changes when the selling model or a player says so, never per frame.
	PrimaryComponentTick.bCanEverTick = false;
	bWantsInitializeComponent = true;
	SetIsReplicatedByDefault(true);
}

void UPhoneComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UPhoneComponent, Texts, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UPhoneComponent, Cards, Params);
}

UPhoneComponent* UPhoneComponent::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UPhoneComponent>() : nullptr;
}

bool UPhoneComponent::HasServerAuthority() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

// Before anybody's Begin Play: the selling model reads its tables there, and tells the phone of
// the run's first orders.
void UPhoneComponent::InitializeComponent()
{
	Super::InitializeComponent();
	const UWorld* World = GetWorld();
	if (World == nullptr || !World->IsGameWorld() || !HasServerAuthority())
	{
		return;
	}
	Economy = GetOwner()->FindComponentByClass<UEconomyComponent>();
	if (Economy.Get() == nullptr)
	{
		UE_LOG(LogFeloniousSim, Error, TEXT("%s: the phone needs an Economy component beside it, so no texts will come."), *GetPathNameSafe(this));
		return;
	}
	SetUpEconomy();
	Economy->OnModelEvents.AddUObject(this, &UPhoneComponent::Hear);
}

// The bills are in, so rent day comes: the money side takes the rent out of the jar at midnight by itself.
void UPhoneComponent::SetUpEconomy()
{
	if (Economy->Customers != nullptr)
	{
		return; // somebody has set it up by hand
	}
	Economy->GameRules.DataTable = RoomTable(TEXT("DT_GameRules"));
	Economy->GameRules.RowName = TEXT("VersionOne");
	Economy->Customers = RoomTable(TEXT("DT_Customers"));
	Economy->PackageSizes = RoomTable(TEXT("DT_PackageSizes"));
	Economy->GradePrices = RoomTable(TEXT("DT_GradePrices"));
	Economy->Bills = RoomTable(TEXT("DT_Bills"));
	Economy->bSaveAndLoad = true;
}

void UPhoneComponent::LoadLines()
{
	static const FString Context(TEXT("UPhoneComponent"));
	const FGameRulesRow* RulesRow = Economy->GameRules.GetRow<FGameRulesRow>(Context);
	if (Lines == nullptr)
	{
		Lines = RoomTable(TEXT("DT_Barks"));
	}
	if (RulesRow == nullptr || Lines == nullptr)
	{
		UE_LOG(LogFeloniousSim, Error, TEXT("%s: no DT_Barks or no Game Rules row, so orders arrive without words."), *GetPathNameSafe(this));
		return;
	}
	Rules.RebuzzTimes = RulesRow->PhoneRebuzzTimes;
	Rules.RebuzzMinutes = RulesRow->PhoneRebuzzGameMinutes;
	BagTextDelay = RulesRow->BagTextDelayGameMinutes;

	Book = MakeBarkBook(*Lines, *RulesRow);
	Dice = CraftSim::SeededRandom(static_cast<uint32>(FDateTime::UtcNow().GetTicks()));
}

bool UPhoneComponent::LoadSave()
{
	if (bLoaded)
	{
		return false;
	}
	bLoaded = true;
	LoadLines();

	// The run number is taken here and never again. After Delete Save the old run plays on until the
	// level opens again, and its texts must not go into the new run's save.
	// When the money side isn't the save's own run, the texts in the save aren't this run's either.
	USaveGameSubsystem* SaveGame = Economy->IsSaving() ? USaveGameSubsystem::Get(this) : nullptr;
	SaveRun = SaveGame ? SaveGame->GetRunNumber() : -1;
	bKeepSaveUntouched = SaveGame == nullptr;

	const EconomySim::FEconomy& Model = Economy->GetModel();
	if (const SaveSim::FSection* Section = SaveGame ? SaveGame->FindSection(SaveSim::Section::Phone, FString()) : nullptr)
	{
		std::string Problem;
		if (!SaveSim::ReadPhone(*Section, Log, Problem))
		{
			bKeepSaveUntouched = true;
			UE_LOG(LogFeloniousSim, Error, TEXT("%s: couldn't load the phone from the save (%s). The save is left as it is."),
				*GetPathNameSafe(this), UTF8_TO_TCHAR(Problem.c_str()));
		}
		PhoneSim::MatchOrders(Log, Model, Economy->GetSetup());
	}
	else if (!Model.Orders.empty())
	{
		Log = SaveSim::PhoneWhenMissing(Model, Economy->GetSetup()); // a save from before the phone
	}
	Light.bLit = PhoneSim::Unread(Log) > 0;
	return true;
}

bool UPhoneComponent::ShowsAnsweredOrder() const
{
	for (const FPhoneCardView& Card : Cards)
	{
		if (Card.bNeedsAnswer)
		{
			const EconomySim::FOrder* Order = EconomySim::FindOrder(Economy->GetModel(), Card.Order);
			if (Order == nullptr || Order->Status != EconomySim::EOrderStatus::Texted)
			{
				return true;
			}
		}
	}
	return false;
}

std::string UPhoneComponent::ProductName() const
{
	// What's on sale is what grows in the closet.
	static const FString Context(TEXT("UPhoneComponent"));
	for (TObjectIterator<UPlantGrowthComponent> Plant; Plant; ++Plant)
	{
		if (IsValid(*Plant) && Plant->IsRegistered() && Plant->GetWorld() == GetWorld())
		{
			if (const FPlantStrainRow* Strain = Plant->Strain.GetRow<FPlantStrainRow>(Context))
			{
				return ToStd(Strain->DisplayName.ToString());
			}
		}
	}
	return std::string();
}

// Called with every change of the selling model and every game minute, inside its save action.
void UPhoneComponent::Hear(const EconomySim::FEvents& Events)
{
	const bool bJustLoaded = LoadSave();
	const EconomySim::FEconomy& Model = Economy->GetModel();

	int Arrived = 0;
	if (!Events.empty())
	{
		const PhoneSim::FFeed Feed{ Model, Economy->GetSetup(), Book, ProductName(), BagTextDelay,
			[this] { return static_cast<double>(CraftSim::NextUnit(Dice)); } };
		Arrived = PhoneSim::Hear(Log, Events, Feed);
	}
	const int Landed = PhoneSim::Arrive(Log, Model.Minute); // texts that were on their way
	Arrived += Landed;

	bool bBuzz = false;
	for (int Index = 0; Index < Arrived; ++Index)
	{
		bBuzz |= DaySim::TextArrived(Light, Rules, Model.Minute, false);
	}
	if (Arrived == 0)
	{
		bBuzz = DaySim::BuzzesAgain(Light, Rules, Model.Minute);
	}
	// A loaded game has no events to tell of, and neither has a yes to an order.
	if (bJustLoaded || !Events.empty() || Landed > 0 || ShowsAnsweredOrder())
	{
		Save();
		Publish();
	}
	if (bBuzz)
	{
		MulticastBuzz();
	}
}

bool UPhoneComponent::Answer(int32 OrderId, bool bAccept)
{
	// The selling model tells the phone of its answer, which changes the card.
	return HasServerAuthority() && Economy.Get() != nullptr && Economy->AnswerOrder(OrderId, bAccept);
}

void UPhoneComponent::ReadThread(FName Thread)
{
	if (!HasServerAuthority() || !bLoaded)
	{
		return;
	}
	const int Before = PhoneSim::Unread(Log);
	const int UnreadLeft = PhoneSim::ReadThread(Log, ToStd(Thread.ToString()));
	DaySim::ThreadRead(Light, UnreadLeft);
	if (PhoneSim::Unread(Log) != Before)
	{
		FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
		Save();
		Publish();
	}
}

void UPhoneComponent::Save()
{
	USaveGameSubsystem* SaveGame = bKeepSaveUntouched ? nullptr : USaveGameSubsystem::Get(this);
	if (SaveGame != nullptr)
	{
		SaveGame->WriteSection(SaveSim::Section::Phone, FString(), SaveSim::WritePhone(Log), SaveRun);
	}
}

void UPhoneComponent::Publish()
{
	Texts.Reset();
	for (const PhoneSim::FText& Text : Log.Texts)
	{
		Texts.Add(ViewOfText(Text));
	}

	Cards.Reset();
	const EconomySim::FEconomy& Model = Economy->GetModel();
	for (const PhoneSim::FCard& Card : Log.Cards)
	{
		FPhoneCardView& Out = Cards.AddDefaulted_GetRef();
		Out.Order = Card.Order;
		Out.Customer = FName(UTF8_TO_TCHAR(Card.Customer.c_str()));
		Out.Package = FName(UTF8_TO_TCHAR(Card.Package.c_str()));
		Out.VisitMinute = Card.VisitMinute;
		Out.bOnCredit = Card.bOnCredit;
		Out.Ended = static_cast<uint8>(Card.Ended);
		const EconomySim::FOrder* Order = EconomySim::FindOrder(Model, Card.Order);
		Out.bNeedsAnswer = Card.Ended == PhoneSim::EEnding::Open && Order != nullptr && Order->Status == EconomySim::EOrderStatus::Texted;
	}

	MARK_PROPERTY_DIRTY_FROM_NAME(UPhoneComponent, Texts, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UPhoneComponent, Cards, this);
	OnChanged.Broadcast();
}

int32 UPhoneComponent::GetUnread() const
{
	int32 Unread = 0;
	for (const FPhoneTextView& Text : Texts)
	{
		Unread += Text.bRead ? 0 : 1;
	}
	return Unread;
}

void UPhoneComponent::MulticastBuzz_Implementation()
{
	OnBuzz.Broadcast();
}

void UPhoneComponent::OnRep_Phone()
{
	OnChanged.Broadcast();
}
