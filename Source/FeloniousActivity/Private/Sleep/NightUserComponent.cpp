#include "Sleep/NightUserComponent.h"

#include "Economy/EconomyComponent.h"
#include "Engine/DataTable.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleUserComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NightScreen.h"
#include "Pause/PauseUserComponent.h"
#include "Player/FeloniousCharacter.h"
#include "Saving/SaveGameSubsystem.h"
#include "Sleep/StudioBed.h"
#include "UI/ScreenTextRow.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogNight, Log, All);

UNightUserComponent::UNightUserComponent()
{
	// Rent can fall due at any midnight, awake or asleep, and a save can open on a lost run. A look now and then finds both.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
	SetIsReplicatedByDefault(true);
}

UNightUserComponent* UNightUserComponent::Give(APlayerController* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	UNightUserComponent* Mine = Player->FindComponentByClass<UNightUserComponent>();
	if (!Mine)
	{
		Mine = NewObject<UNightUserComponent>(Player);
		Mine->RegisterComponent();
	}
	return Mine;
}

void UNightUserComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	const AGameStateBase* State = GetWorld()->GetGameState();
	const UEconomyComponent* Economy = State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
	if (!IsShowingEviction() && Player && Player->IsLocalController() && Economy)
	{
		const FEconomyView Money = Economy->GetView();
		if (Money.bReady && Money.bEvicted)
		{
			ShowEviction();
		}
	}
}

void UNightUserComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Close();
	Super::EndPlay(EndPlayReason);
}

void UNightUserComponent::Show(AStudioBed& From, const FNightSummary& Night)
{
	Bed = &From;
	ClientShow(Night);
}

void UNightUserComponent::ClientShow_Implementation(const FNightSummary& Night)
{
	if (IsShowingEviction())
	{
		return;
	}
	Close();
	LoadTables();
	Problem = Night.SaveProblem.IsNone() ? FText::GetEmpty() : ProblemWords(Night.SaveProblem);
	bToldOfProblem = !Problem.IsEmpty();
	PutUp(SNew(SNightSummaryScreen, this, Night, Tables));
	if (!IsOpen())
	{
		ServerWakeUp(); // no screen to press anything on: the others mustn't wait for this player
	}
}

void UNightUserComponent::ShowEviction()
{
	Close();
	LoadTables();
	const EStartOver How = CanStartOver() ? HowToStartOver() : EStartOver::DeleteSave;
	Problem = How == EStartOver::DeleteSave ? FText::GetEmpty() : StartOverWords(How);
	bToldOfProblem = bToldOfProblem || !Problem.IsEmpty();
	PutUp(SNew(SEvictionScreen, this, Tables));
	bEviction = IsOpen();
}

void UNightUserComponent::LoadTables()
{
	const auto Load = [](TObjectPtr<UDataTable>& Table, const TCHAR* Name)
	{
		if (!Table)
		{
			Table = LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Name, Name));
		}
	};
	Load(Tables.Lines, TEXT("DT_Barks"));
	Load(Tables.Rules, TEXT("DT_GameRules"));
	Load(ScreenText, TEXT("DT_ScreenText"));
}

void UNightUserComponent::PutUp(const TSharedRef<SWidget>& NewScreen)
{
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	if (!Player || !Player->IsLocalController() || !View)
	{
		return;
	}
	// Only one screen has the keys. Whatever the player was doing, they slept on it.
	UPauseUserComponent::CloseFor(Player);
	if (UPhoneUserComponent* Phone = Player->FindComponentByClass<UPhoneUserComponent>())
	{
		Phone->Close();
	}
	if (UHaggleUserComponent* Haggle = Player->FindComponentByClass<UHaggleUserComponent>())
	{
		Haggle->Close();
	}
	if (AFeloniousCharacter* Body = Cast<AFeloniousCharacter>(Player->GetPawn()); Body && Body->IsPeeping())
	{
		Body->StopPeeping();
	}
	Screen = NewScreen;
	View->AddViewportWidgetContent(NewScreen, 20);
	Player->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(NewScreen));
	Player->SetShowMouseCursor(true);
}

void UNightUserComponent::Close()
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
	bEviction = false;
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Player && World)
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->SetShowMouseCursor(false);
	}
}

FText UNightUserComponent::ProblemWords(FName Row)
{
	const FScreenTextRow* Found = ScreenText ? ScreenText->FindRow<FScreenTextRow>(Row, TEXT("NightUserComponent"), false) : nullptr;
	return Found ? Found->Text : NSLOCTEXT("Felonious", "SaveFailed", "The game couldn't save.");
}

void UNightUserComponent::WakeUp()
{
	if (IsOpen() && !bEviction)
	{
		Close();
		ServerWakeUp();
	}
}

void UNightUserComponent::ServerWakeUp_Implementation()
{
	APlayerController* Player = Cast<APlayerController>(GetOwner());
	if (Bed.IsValid() && Player)
	{
		Bed->GotUp(*Player);
	}
}

bool UNightUserComponent::CanStartOver() const
{
	const APlayerController* Player = Cast<APlayerController>(GetOwner());
	return Player && Player->IsLocalController() && GetNetMode() != NM_Client;
}

void UNightUserComponent::Quit()
{
	// Everything is saved as it changes, so this only makes sure. It says so once when it can't.
	USaveGameSubsystem* Save = CanStartOver() ? USaveGameSubsystem::Get(this) : nullptr;
	if (Save && !Save->SaveNow() && !Save->GetProblemRow().IsNone() && !bToldOfProblem)
	{
		LoadTables();
		Problem = ProblemWords(Save->GetProblemRow());
		bToldOfProblem = true;
		return;
	}
	UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(GetOwner()), EQuitPreference::Quit, false);
}

EStartOver UNightUserComponent::HowToStartOver() const
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	const AGameStateBase* State = GetWorld()->GetGameState();
	const UEconomyComponent* Economy = State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
	if (!Save || !Economy || !Economy->IsSaving())
	{
		return EStartOver::KeepSave;
	}
	if (Save->CanSave())
	{
		return EStartOver::DeleteSave;
	}
	// A save that couldn't be opened holds nothing here. One that another copy of the game took over still holds the lost run.
	return Save->HasLoadedSave() ? EStartOver::Stuck : EStartOver::KeepSave;
}

FText UNightUserComponent::StartOverWords(EStartOver How)
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	const FName Row = Save ? Save->GetProblemRow() : FName();
	if (How != EStartOver::KeepSave)
	{
		return ProblemWords(Row);
	}
	const FText Kept = NSLOCTEXT("Felonious", "EvictedSaveKept", "The old save is kept as it is. The new run won't be saved.");
	return Row.IsNone() ? Kept : FText::Format(NSLOCTEXT("Felonious", "EvictedSaveKeptWhy", "{0} {1}"), ProblemWords(Row), Kept);
}

void UNightUserComponent::StartOver()
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(this);
	UWorld* World = GetWorld();
	if (!CanStartOver() || !IsShowingEviction() || !Save || !World)
	{
		return;
	}
	// Only this run's own save is deleted. One the game wouldn't touch stays for the player to rescue.
	const EStartOver How = HowToStartOver();
	if (How == EStartOver::Stuck || (How == EStartOver::DeleteSave && !Save->DeleteSave()))
	{
		LoadTables();
		Problem = StartOverWords(HowToStartOver());
		return;
	}
	// The same level once more, for everybody in it. The old run saves nothing after Delete Save.
	const FString Level = UWorld::RemovePIEPrefix(World->GetOutermost()->GetName());
	if (!World->ServerTravel(Level + (World->GetNetMode() == NM_ListenServer ? TEXT("?listen") : TEXT("")), true))
	{
		UE_LOG(LogNight, Error, TEXT("Couldn't open %s again for the new run."), *Level);
	}
}
