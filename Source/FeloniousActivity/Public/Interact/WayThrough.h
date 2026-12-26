// A thing that takes whoever uses it somewhere else: the keys by the front door go down to the street.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "WayThrough.generated.h"

UCLASS()
class FELONIOUSACTIVITY_API AWayThrough : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	virtual FText UsePrompt(const FVector& HitAt) const override { return Prompt; }
	virtual void UseBy(APawn* User, const FVector& HitAt) override;

	/** Where the user ends up: the middle of their body, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Way Through")
	FVector Destination = FVector::ZeroVector;

	/** The way they face there, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Way Through")
	float DestinationYaw = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Way Through")
	FText Prompt;
};
