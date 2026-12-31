#include "Interact/PeepholeDoor.h"

#include "Audio/RoomSoundsComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Door/DoorVisitsComponent.h"

APeepholeDoor::APeepholeDoor()
{
	Peephole = CreateDefaultSubobject<UCameraComponent>(TEXT("Peephole"));
	Peephole->SetupAttachment(GetStaticMeshComponent());
	// From the hinge: half way along the door, just past the wall on the hallway side, at eye height.
	Peephole->SetRelativeLocationAndRotation(FVector(50.f, -22.f, 154.f), FRotator(0.f, -90.f, 0.f));
	Peephole->FieldOfView = 105.f;
	Visits = CreateDefaultSubobject<UDoorVisitsComponent>(TEXT("Visits"));
}

bool APeepholeDoor::AimsAtPeephole(const FVector& HitAt) const
{
	return !IsOpen() && HitAt.Z - GetActorLocation().Z >= PeepholeFrom;
}

FText APeepholeDoor::UsePrompt(const FVector& HitAt) const
{
	return AimsAtPeephole(HitAt) ? NSLOCTEXT("Felonious", "Peephole", "Look through the peephole") : Super::UsePrompt(HitAt);
}

AActor* APeepholeDoor::ViewThrough(const FVector& HitAt)
{
	if (!AimsAtPeephole(HitAt))
	{
		return nullptr;
	}
	// Only the player who looks hears the cover: this runs on their PC alone.
	RoomSounds::Play(this, TEXT("Peephole_Cover"), HitAt);
	return this;
}
