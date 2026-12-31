#include "Haggle/HaggleUserComponent.h"

#include "Door/DoorVisitsComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleComponent.h"
#include "HaggleScreen.h"
#include "Pause/PauseUserComponent.h"
#include "Phone/PhoneUserComponent.h"
#include "Sleep/NightUserComponent.h"

UHaggleUserComponent::UHaggleUserComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UHaggleUserComponent* UHaggleUserComponent::Give(APlayerController* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	UHaggleUserComponent* Mine = Player->FindComponentByClass<UHaggleUserComponent>();
	if (!Mine)
	{
		Mine = NewObject<UHaggleUserComponent>(Player);
		Mine->RegisterComponent();
	}
	return Mine;
}

void UHaggleUserComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}

void UHaggleUserComponent::Ask(UHaggleComponent& From, UDoorVisitsComponent& Visits, const FHaggleView& Offer)
{
	Asker = &From;
	ClientOpen(&Visits, Offer);
}

void UHaggleUserComponent::ClientOpen_Implementation(UDoorVisitsComponent* Visits, const FHaggleView& Offer)
{
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	if (IsOpen() || !Player || !Player->IsLocalController() || !View)
	{
		return;
	}
	// The night's summary has the keys. The customer waits, and time stands still while it is up.
	const UNightUserComponent* Night = Player->FindComponentByClass<UNightUserComponent>();
	if (Night && Night->IsOpen())
	{
		return;
	}
	// Asked because the other player left, they may be reading the phone. Only one screen has the keys.
	if (UPhoneUserComponent* Phone = Player->FindComponentByClass<UPhoneUserComponent>())
	{
		Phone->Close();
	}
	UPauseUserComponent::CloseFor(Player);
	const FText Name = Visits ? Visits->NameOf(Offer.Person) : FText::FromName(Offer.Person);
	const TSharedRef<SWidget> NewScreen = SNew(SHaggleScreen, this, Name, Offer);
	Screen = NewScreen;
	View->AddViewportWidgetContent(NewScreen, 10);
	// Nobody walks or looks away until they have answered.
	Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(NewScreen));
	Player->SetShowMouseCursor(true);
}

void UHaggleUserComponent::ClientClose_Implementation()
{
	Close();
}

void UHaggleUserComponent::Close()
{
	if (!IsOpen())
	{
		return;
	}
	const UWorld* World = GetWorld();
	if (UGameViewportClient* View = World ? World->GetGameViewport() : nullptr)
	{
		View->RemoveViewportWidgetContent(Screen.ToSharedRef());
	}
	Screen.Reset();
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Player && World)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void UHaggleUserComponent::Choose(int32 OrderId, bool bHold)
{
	Close();
	ServerAnswer(OrderId, bHold);
}

void UHaggleUserComponent::ShutDoor(int32 OrderId)
{
	Close();
	ServerShutDoor(OrderId);
}

void UHaggleUserComponent::ServerAnswer_Implementation(int32 OrderId, bool bHold)
{
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Asker.IsValid() && Player)
	{
		Asker->Answer(*Player, OrderId, bHold);
	}
}

void UHaggleUserComponent::ServerShutDoor_Implementation(int32 OrderId)
{
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Asker.IsValid() && Player)
	{
		Asker->ShutDoor(*Player, OrderId);
	}
}
