#include "Haggle/HaggleComponent.h"

#include "Door/DoorVisitsComponent.h"
#include "Door/Visitor.h"
#include "Economy/EconomyComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleUserComponent.h"
#include "Interact/PeepholeDoor.h"
#include "Player/FeloniousCharacter.h"
#include "Products/Baggie.h"
#include "Saving/SaveGameSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogHaggle, Log, All);

UHaggleComponent::UHaggleComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UHaggleComponent::BeginPlay()
{
	Super::BeginPlay();
	// Whoever is here already, and whoever joins later: their own end has to reach their PC before a haggle does.
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		UHaggleUserComponent::Give(It->Get());
	}
	FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &UHaggleComponent::PlayerJoined);
}

void UHaggleComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	Super::EndPlay(EndPlayReason);
}

void UHaggleComponent::PlayerJoined(AGameModeBase* GameMode, APlayerController* Player)
{
	// The editor can run several games at once, and all of them are told.
	if (Player && Player->GetWorld() == GetWorld())
	{
		UHaggleUserComponent::Give(Player);
	}
}

UDoorVisitsComponent* UHaggleComponent::GetVisits() const
{
	return GetOwner()->FindComponentByClass<UDoorVisitsComponent>();
}

UEconomyComponent* UHaggleComponent::GetEconomy() const
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	return State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
}

void UHaggleComponent::Begin(AVisitor& With, ABaggie& Offered)
{
	Forget();
	OrderId = With.GetOrder();
	Visitor = &With;
	Bag = &Offered;
	Contents = EconomySim::BagForSale(Offered.GetContents()->Bag);
	SetComponentTickEnabled(true);
	const AFeloniousCharacter* Holder = Offered.GetState().Holder;
	Ask(Holder ? Cast<APlayerController>(Holder->GetController()) : nullptr);
}

void UHaggleComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!CanAnswer())
	{
		Forget();
	}
	else if (!Chooser.IsValid()) // they left the game
	{
		Ask(FindSomebodyAtTheDoor());
	}
}

bool UHaggleComponent::CanAnswer() const
{
	const UEconomyComponent* Economy = GetEconomy();
	const EconomySim::FOrder* Order = Economy ? EconomySim::FindOrder(Economy->GetModel(), OrderId) : nullptr;
	if (!Order || Order->Status != EconomySim::EOrderStatus::Haggling || (Economy->bSaveAndLoad && !Economy->IsSaving()))
	{
		return false;
	}
	const ABaggie* Offered = Bag.Get();
	const SaveSim::FBagSave* Now = Offered && Offered->CanHandOver() ? Offered->GetContents() : nullptr;
	return Now && EconomySim::SameBag(EconomySim::BagForSale(Now->Bag), Contents);
}

APlayerController* UHaggleComponent::FindSomebodyAtTheDoor() const
{
	const FVector Gap = GetVisits()->GetHandover();
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		const AFeloniousCharacter* Who = Player ? Cast<AFeloniousCharacter>(Player->GetPawn()) : nullptr;
		if (Who && Who->CanReach(Gap))
		{
			return Player;
		}
	}
	return nullptr;
}

void UHaggleComponent::Ask(APlayerController* Player)
{
	Chooser = Player;
	UHaggleUserComponent* Theirs = UHaggleUserComponent::Give(Player);
	const UEconomyComponent* Economy = GetEconomy();
	const EconomySim::FOrder* Order = Economy ? EconomySim::FindOrder(Economy->GetModel(), OrderId) : nullptr;
	if (Theirs && Order)
	{
		FHaggleView View;
		View.OrderId = OrderId;
		View.Person = Visitor.IsValid() ? Visitor->GetPerson() : FName();
		View.OfferCents = Order->OfferPrice;
		View.HoldCents = EconomySim::PriceAsked(Economy->GetSetup(), *Order);
		View.MiddleCents = Order->MiddlePrice;
		Theirs->Ask(*this, *GetVisits(), View);
	}
}

void UHaggleComponent::Forget()
{
	OrderId = 0;
	SetComponentTickEnabled(false);
	if (UHaggleUserComponent* Theirs = Chooser.IsValid() ? Chooser->FindComponentByClass<UHaggleUserComponent>() : nullptr)
	{
		Theirs->ClientClose();
	}
	Chooser.Reset();
	Visitor.Reset();
	Bag.Reset();
}

void UHaggleComponent::Answer(const APlayerController& Player, int32 OfOrder, bool bHold)
{
	if (OfOrder != OrderId || Chooser != &Player || !CanAnswer())
	{
		return;
	}
	UStaticMesh* const Mesh = Bag->GetLabel().Mesh;
	const FString Which = Bag->GetName();
	EEconomyOfferResult Result;
	{
		// The bag leaving and the cash arriving are saved as one.
		FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
		Result = GetEconomy()->AnswerHaggle(OrderId, bHold);
		SaveSim::FBagSave Gone;
		if (Result == EEconomyOfferResult::Sold && !Bag->HandOver(Gone))
		{
			UE_LOG(LogHaggle, Error, TEXT("%s was sold for order %d, but it is still in the room."), *Which, OrderId);
		}
	}
	UE_LOG(LogHaggle, Log, TEXT("Order %d, %s: %s"), OrderId, bHold ? TEXT("held the price") : TEXT("met in the middle"), *UEnum::GetValueAsString(Result));
	if (Result == EEconomyOfferResult::Sold && Visitor.IsValid())
	{
		Visitor->MulticastSwap(Mesh);
	}
	Forget();
}

// The door's own watch sends them away, and the choice closes when their order is gone.
void UHaggleComponent::ShutDoor(const APlayerController& Player, int32 OfOrder)
{
	APeepholeDoor* Door = GetVisits()->GetDoor();
	if (OfOrder == OrderId && Chooser == &Player && Door && Door->IsOpen())
	{
		Door->UseBy(Player.GetPawn(), Door->GetActorLocation());
	}
}
