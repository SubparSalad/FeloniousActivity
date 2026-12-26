#include "Interact/WayThrough.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void AWayThrough::UseBy(APawn* User, const FVector& HitAt)
{
	const FRotator Facing(0.f, DestinationYaw, 0.f);
	// TeleportTo finds a free spot nearby if another player is standing there.
	if (User && User->TeleportTo(Destination, Facing))
	{
		// The look is the player's own, so their PC has to be told to turn it.
		if (APlayerController* PlayerController = Cast<APlayerController>(User->GetController()))
		{
			PlayerController->ClientSetRotation(Facing);
		}
	}
}
