#include "Interact/StudioDoor.h"

#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

AStudioDoor::AStudioDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
}

void AStudioDoor::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	// The level may have it standing anywhere but shut, and it stays there until it is used.
	// Every player's PC works this out from the same level, before anything is sent to it.
	bPlacedOpen = !FMath::IsNearlyEqual(FRotator::NormalizeAxis(GetActorRotation().Yaw - ShutYaw), 0.f, 1.f);
}

void AStudioDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AStudioDoor, State);
}

FText AStudioDoor::UsePrompt(const FVector& HitAt) const
{
	return IsOpen() ? ShutPrompt : OpenPrompt;
}

void AStudioDoor::Use(const FVector& HitAt)
{
	State = IsOpen() ? EStudioDoorState::Shut : EStudioDoorState::Open;
	OnRep_State();
}

void AStudioDoor::OnRep_State()
{
	SetActorTickEnabled(true);
	if (USoundBase* Sound = IsOpen() ? OpenSound : ShutSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}

void AStudioDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FRotator Turn = GetActorRotation();
	const float Target = IsOpen() ? OpenYaw : ShutYaw;
	const float Left = FRotator::NormalizeAxis(Target - Turn.Yaw);
	const float Step = SwingSpeed * DeltaSeconds;
	if (FMath::Abs(Left) <= Step)
	{
		Turn.Yaw = Target;
		SetActorTickEnabled(false);
	}
	else
	{
		Turn.Yaw += FMath::Sign(Left) * Step;
	}
	SetActorRotation(Turn);
}
