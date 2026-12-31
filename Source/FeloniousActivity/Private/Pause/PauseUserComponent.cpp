#include "Pause/PauseUserComponent.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleUserComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PauseMenu.h"
#include "Phone/PhoneUserComponent.h"
#include "SettingsScreen.h"
#include "Sleep/NightUserComponent.h"
#include "UI/PlayerSettings.h"

UPauseUserComponent::UPauseUserComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // the screens do the ticking, which goes on while the room stands still
}

void UPauseUserComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}

APlayerController* UPauseUserComponent::GetPlayer() const
{
	return Cast<APlayerController>(GetOwner());
}

void UPauseUserComponent::Open(APlayerController* Player)
{
	if (!Player || !Player->IsLocalController())
	{
		return;
	}
	const UPhoneUserComponent* Phone = Player->FindComponentByClass<UPhoneUserComponent>();
	const UHaggleUserComponent* Haggle = Player->FindComponentByClass<UHaggleUserComponent>();
	const UNightUserComponent* Night = Player->FindComponentByClass<UNightUserComponent>();
	if ((Phone && Phone->IsOpen()) || (Haggle && Haggle->IsOpen()) || (Night && Night->IsOpen()))
	{
		return;
	}
	UPauseUserComponent* Mine = Player->FindComponentByClass<UPauseUserComponent>();
	if (!Mine)
	{
		Mine = NewObject<UPauseUserComponent>(Player);
		Mine->RegisterComponent();
	}
	if (!Mine->IsOpen())
	{
		Mine->ShowMenu();
	}
}

void UPauseUserComponent::CloseFor(const APlayerController* Player)
{
	if (UPauseUserComponent* Mine = Player ? Player->FindComponentByClass<UPauseUserComponent>() : nullptr)
	{
		Mine->Close();
	}
}

bool UPauseUserComponent::IsOpenFor(const APlayerController* Player)
{
	const UPauseUserComponent* Mine = Player ? Player->FindComponentByClass<UPauseUserComponent>() : nullptr;
	return Mine && Mine->IsOpen();
}

void UPauseUserComponent::ShowMenu()
{
	Show(SNew(SPauseMenu, this));
	bAtSettings = false;
}

void UPauseUserComponent::ShowSettings()
{
	if (UPlayerSettings* Settings = UPlayerSettings::Get(this))
	{
		Show(SNew(SSettingsScreen, Settings)
			.OnBack(FSimpleDelegate::CreateUObject(this, &UPauseUserComponent::ShowMenu))
			.OnFrame(FSimpleDelegate::CreateUObject(this, &UPauseUserComponent::KeepPause)));
		bAtSettings = true;
	}
}

void UPauseUserComponent::Show(const TSharedRef<SWidget>& Next)
{
	APlayerController* Player = GetPlayer();
	UGameViewportClient* View = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Player || !View)
	{
		return;
	}
	if (Screen)
	{
		View->RemoveViewportWidgetContent(Screen.ToSharedRef());
	}
	Screen = Next;
	View->AddViewportWidgetContent(Next, 20);
	Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Next));
	Player->SetShowMouseCursor(true);
	if (!Joining.IsValid())
	{
		// Not left to the screen: nothing on a minimized window is drawn or ticked, and the friend would wait forever.
		Joining = FGameModeEvents::OnGameModePostLoginEvent().AddWeakLambda(this, [this](AGameModeBase*, APlayerController*) { KeepPause(); });
	}
	KeepPause();
}

void UPauseUserComponent::Close()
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
	bAtSettings = false;
	FGameModeEvents::OnGameModePostLoginEvent().Remove(Joining);
	Joining.Reset();
	if (UPlayerSettings* Settings = UPlayerSettings::Get(this))
	{
		Settings->Undo(); // "Keep these settings?" left without an answer
	}
	SetPaused(false);
	if (APlayerController* Player = World ? GetPlayer() : nullptr)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

void UPauseUserComponent::Quit()
{
	UKismetSystemLibrary::QuitGame(this, GetPlayer(), EQuitPreference::Quit, false);
}

bool UPauseUserComponent::HasCompany() const
{
	const UWorld* World = GetWorld();
	const AGameStateBase* Game = World ? World->GetGameState() : nullptr;
	return World && (World->GetNetMode() == NM_Client || (Game && Game->PlayerArray.Num() > 1));
}

void UPauseUserComponent::KeepPause()
{
	SetPaused(IsOpen() && !HasCompany());
}

void UPauseUserComponent::SetPaused(bool bPause)
{
	APlayerController* Player = GetPlayer();
	// A guest's request would stop the host's room, so a guest never asks.
	if (bPause != bPausedRoom && Player && Player->HasAuthority())
	{
		bPausedRoom = bPause;
		Player->SetPause(bPause);
	}
}
