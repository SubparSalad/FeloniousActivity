#include "Phone/PhoneUserComponent.h"

#include "Core/GameRulesRow.h"
#include "Economy/EconomyComponent.h"
#include "Engine/DataTable.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleUserComponent.h"
#include "Pause/PauseUserComponent.h"
#include "Phone/PhoneComponent.h"
#include "PhoneScreen.h"
#include "Sleep/NightUserComponent.h"
#include "UObject/UObjectGlobals.h"

UPhoneUserComponent::UPhoneUserComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UPhoneUserComponent* UPhoneUserComponent::Give(APlayerController* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	UPhoneUserComponent* Mine = Player->FindComponentByClass<UPhoneUserComponent>();
	if (!Mine)
	{
		Mine = NewObject<UPhoneUserComponent>(Player);
		Mine->RegisterComponent();
	}
	return Mine;
}

void UPhoneUserComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}

void UPhoneUserComponent::ClientOpen_Implementation()
{
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	UPhoneComponent* Phone = UPhoneComponent::Get(this);
	if (IsOpen() || !Player || !Player->IsLocalController() || !View || !Phone)
	{
		return;
	}
	// The answer to an E pressed just before Esc: the pause menu has the keys by now.
	if (UPauseUserComponent::IsOpenFor(Player))
	{
		return;
	}
	// Somebody who has to answer a haggle does that first.
	const UHaggleUserComponent* Haggle = Player->FindComponentByClass<UHaggleUserComponent>();
	if (Haggle && Haggle->IsOpen())
	{
		return;
	}

	const UNightUserComponent* Night = Player->FindComponentByClass<UNightUserComponent>();
	if (Night && Night->IsOpen())
	{
		return;
	}

	// Only the server's phone has its tables loaded, so each PC loads its own.
	const auto Load = [](TObjectPtr<UDataTable>& Table, const TCHAR* Name)
	{
		if (!Table)
		{
			Table = LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Name, Name));
		}
	};
	Tables.Lines = Phone->Lines;
	Load(Tables.Lines, TEXT("DT_Barks"));
	Load(Tables.Sizes, TEXT("DT_PackageSizes"));
	Load(Tables.People, TEXT("DT_Characters"));
	Load(Tables.Rules, TEXT("DT_GameRules"));

	const TSharedRef<SWidget> NewScreen = SNew(SPhoneScreen, this, Phone);
	Screen = NewScreen;
	View->AddViewportWidgetContent(NewScreen, 10);
	// The walking keys go up by themselves when the view loses the keyboard, so nobody walks on while reading.
	Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(NewScreen));
	Player->SetShowMouseCursor(true);
}

void UPhoneUserComponent::Close()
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

void UPhoneUserComponent::ServerAnswer_Implementation(int32 OrderId, bool bAccept)
{
	if (UPhoneComponent* Phone = UPhoneComponent::Get(this))
	{
		Phone->Answer(OrderId, bAccept);
	}
}

void UPhoneUserComponent::ServerReadThread_Implementation(FName Thread)
{
	if (UPhoneComponent* Phone = UPhoneComponent::Get(this))
	{
		Phone->ReadThread(Thread);
	}
}

// A step and not a price, so that two players who press at once both count.
void UPhoneUserComponent::ServerStepPrice_Implementation(bool bHigher)
{
	const UPhoneComponent* Phone = UPhoneComponent::Get(this);
	UEconomyComponent* Economy = Phone ? Phone->GetOwner()->FindComponentByClass<UEconomyComponent>() : nullptr;
	if (const FGameRulesRow* Rules = Economy ? Economy->GameRules.GetRow<FGameRulesRow>(TEXT("PhonePrice")) : nullptr)
	{
		const int64 Step = bHigher ? Rules->PriceStepCents : -Rules->PriceStepCents;
		Economy->SetPricePerGram(EconomyRows::ToDollars(Economy->GetModel().PricePerGram + Step));
	}
}
