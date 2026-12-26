// The player: walks the studio in first person. No body yet, and no jumping.
// Walk and look speed are in Config/DefaultGame.ini.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FeloniousCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS(Config = Game)
class FELONIOUSACTIVITY_API AFeloniousCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AFeloniousCharacter();

	virtual void NotifyControllerChanged() override;
	virtual void PostInitializeComponents() override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Walking speed in cm per second. 350 is a calm indoor walk. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float WalkSpeed = 350.f;

	/** How far the view turns for the same mouse movement. 2 is twice as fast. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float MouseLookScale = 1.f;

private:
	void MakeInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, Category = "Player")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Mapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
};
