// The front door: it opens as far as its chain, has a peephole to look through while it is shut, and customers come to it.

#pragma once

#include "CoreMinimal.h"
#include "Interact/StudioDoor.h"
#include "PeepholeDoor.generated.h"

class UCameraComponent;
class UDoorVisitsComponent;

UCLASS()
class FELONIOUSACTIVITY_API APeepholeDoor : public AStudioDoor
{
	GENERATED_BODY()

public:
	APeepholeDoor();

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual AActor* ViewThrough(const FVector& HitAt) override;

	/** A look this high above the door's foot or higher is at the peephole, in cm. Lower is at the door. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float PeepholeFrom = 130.f;

private:
	bool AimsAtPeephole(const FVector& HitAt) const;

	/** The view from the hallway side of the peephole. */
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UCameraComponent> Peephole;

	/** Who comes to it. */
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UDoorVisitsComponent> Visits;
};
