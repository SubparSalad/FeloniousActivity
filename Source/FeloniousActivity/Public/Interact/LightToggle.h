// A switch, or a lamp with its own switch: using it turns its lights on and off.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "LightToggle.generated.h"

class ALight;
class USoundBase;

UCLASS()
class FELONIOUSACTIVITY_API ALightToggle : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	ALightToggle();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void Use(const FVector& HitAt) override;

	bool IsOn() const { return bOn; }

	/** Told on the server after the switch is thrown. */
	FSimpleMulticastDelegate OnThrown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	TArray<TObjectPtr<ALight>> Lights;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	FText TurnOnPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	FText TurnOffPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	TObjectPtr<USoundBase> OnSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Light")
	TObjectPtr<USoundBase> OffSound;

private:
	UFUNCTION()
	void OnRep_On();

	UPROPERTY(ReplicatedUsing = OnRep_On)
	bool bOn = true;
};
