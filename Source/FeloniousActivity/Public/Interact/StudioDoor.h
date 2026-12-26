// A door that swings on its hinge when used.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "StudioDoor.generated.h"

class USoundBase;

/** As Placed is how the level has it, so a door nobody has used needs nothing sent. */
UENUM()
enum class EStudioDoorState : uint8
{
	AsPlaced,
	Open,
	Shut
};

UCLASS()
class FELONIOUSACTIVITY_API AStudioDoor : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	AStudioDoor();

	virtual void PostInitializeComponents() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void Use(const FVector& HitAt) override;

	bool IsOpen() const { return State == EStudioDoorState::AsPlaced ? bPlacedOpen : State == EStudioDoorState::Open; }

	/** The yaw when shut and the yaw it swings to, in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float ShutYaw = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float OpenYaw = 90.f;

	/** Degrees a second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	float SwingSpeed = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	FText OpenPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	FText ShutPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door")
	TObjectPtr<USoundBase> ShutSound;

private:
	UFUNCTION()
	void OnRep_State();

	UPROPERTY(ReplicatedUsing = OnRep_State)
	EStudioDoorState State = EStudioDoorState::AsPlaced;

	bool bPlacedOpen = false;
};
