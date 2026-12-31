#include "Phone/PhoneHandset.h"

#include "Audio/RoomSoundsComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneUserComponent.h"

APhoneHandset::APhoneHandset()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
}

void APhoneHandset::BeginPlay()
{
	Super::BeginPlay();
	if (UPhoneComponent* Phone = UPhoneComponent::Get(this))
	{
		Phone->OnBuzz.AddUObject(this, &APhoneHandset::Buzz);
	}
	if (HasAuthority())
	{
		// Whoever is here already, and whoever joins later.
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			UPhoneUserComponent::Give(It->Get());
		}
		FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &APhoneHandset::PlayerJoined);
	}
}

void APhoneHandset::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	if (UPhoneComponent* Phone = UPhoneComponent::Get(this))
	{
		Phone->OnBuzz.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void APhoneHandset::PlayerJoined(AGameModeBase* GameMode, APlayerController* Player)
{
	// The editor can run several games at once, and all of them are told.
	if (Player && Player->GetWorld() == GetWorld())
	{
		UPhoneUserComponent::Give(Player);
	}
}

FText APhoneHandset::UsePrompt(const FVector& HitAt) const
{
	const UPhoneComponent* Phone = UPhoneComponent::Get(this);
	const APlayerController* Player = GEngine->GetFirstLocalPlayerController(GetWorld());
	const UPhoneUserComponent* Mine = Player ? Player->FindComponentByClass<UPhoneUserComponent>() : nullptr;
	if (!Phone || (Mine && Mine->IsOpen()))
	{
		return FText::GetEmpty();
	}
	const int32 Unread = Phone->GetUnread();
	return Unread > 0
		? FText::Format(NSLOCTEXT("Felonious", "PhoneUnread", "Pick up phone ({0} unread)"), Unread)
		: NSLOCTEXT("Felonious", "Phone", "Pick up phone");
}

void APhoneHandset::UseBy(APawn* User, const FVector& HitAt)
{
	if (UPhoneUserComponent* Mine = User ? UPhoneUserComponent::Give(Cast<APlayerController>(User->GetController())) : nullptr)
	{
		Mine->ClientOpen();
	}
}

void APhoneHandset::Buzz()
{
	// A second buzz during the first starts the rattle over, from where the phone really lies.
	if (!IsActorTickEnabled())
	{
		Rest = GetActorRotation();
	}
	BuzzedFor = 0.f;
	SetActorTickEnabled(true);
	if (!BuzzSounds.IsEmpty())
	{
		if (USoundBase* Sound = BuzzSounds[FMath::RandHelper(BuzzSounds.Num())])
		{
			RoomSounds::PlayWave(this, Sound, GetActorLocation());
		}
	}
}

// Two short rattles, the way SourceArt/UI/Curve_Phone_Buzz.csv draws them.
void APhoneHandset::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	constexpr int32 Rattles = 2;
	constexpr float RattleSeconds = 0.5f;
	constexpr float NextAfterSeconds = 0.65f;
	constexpr float TurnsPerSecond = 12.f;

	BuzzedFor += DeltaSeconds;
	FRotator Turn = Rest;
	if (BuzzedFor >= Rattles * NextAfterSeconds)
	{
		SetActorTickEnabled(false);
	}
	else if (const float Into = FMath::Fmod(BuzzedFor, NextAfterSeconds); Into < RattleSeconds)
	{
		Turn.Yaw += BuzzDegrees * FMath::Sin(UE_TWO_PI * TurnsPerSecond * Into);
	}
	SetActorRotation(Turn);
}
