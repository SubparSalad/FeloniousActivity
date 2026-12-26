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

void AStudioDoor::BeginPlay()
{
	Super::BeginPlay();
	// The level may have it standing anywhere but shut, and it stays there until it is used.
	if (HasAuthority())
	{
		bOpen = !FMath::IsNearlyEqual(FRotator::NormalizeAxis(GetActorRotation().Yaw - ShutYaw), 0.f, 1.f);
	}
}

void AStudioDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AStudioDoor, bOpen);
}

FText AStudioDoor::UsePrompt(const FVector& HitAt) const
{
	return bOpen ? ShutPrompt : OpenPrompt;
}

void AStudioDoor::Use(const FVector& HitAt)
{
	bOpen = !bOpen;
	OnRep_Open();
}

void AStudioDoor::OnRep_Open()
{
	SetActorTickEnabled(true);
	if (USoundBase* Sound = bOpen ? OpenSound : ShutSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
	}
}

void AStudioDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	FRotator Turn = GetActorRotation();
	const float Target = bOpen ? OpenYaw : ShutYaw;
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
