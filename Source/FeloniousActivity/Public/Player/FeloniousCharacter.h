// The player: walks, jumps and uses things in first person. No body yet.
// Walk, jump and look numbers are in Config/DefaultGame.ini. Nothing here knows about rooms, so it works outdoors too.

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

	/** What E would do right now, or empty. */
	FText CurrentPrompt() const;

	/** The usable thing being looked at within reach, or null. */
	AActor* FindUsable(FHitResult& OutHit) const;

	/** E: uses what is looked at, or steps back from a peephole. */
	void UsePressed();

	bool IsPeeping() const { return Peeping != nullptr; }

	/** Walking speed in cm per second. 350 is a calm indoor walk. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float WalkSpeed = 350.f;

	/** How far the view turns for the same mouse movement. 2 is twice as fast. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float MouseLookScale = 1.f;

	/** Upward speed of a jump in cm per second. 300 is a small indoor hop, about 45 cm. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float JumpSpeed = 300.f;

	/** How far the player can reach to use something, in cm from the eyes. */
	UPROPERTY(Config, EditAnywhere, Category = "Player")
	float Reach = 220.f;

private:
	void MakeInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void JumpPressed();
	void StopPeeping();
	void MovePressed();

	UFUNCTION(Server, Reliable)
	void ServerUse(AActor* Target, FVector_NetQuantize HitAt);

	UPROPERTY(Transient)
	TObjectPtr<AActor> Peeping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> UseAction;

	UPROPERTY(VisibleAnywhere, Category = "Player")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Mapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
};
