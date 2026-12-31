// The player: walks, jumps and uses things in first person. No body yet.
// Walk, jump and look numbers are in Config/DefaultGame.ini. Nothing here knows about rooms, so it works outdoors too.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "FeloniousCharacter.generated.h"

class AHoldable;
class APottedPlant;
class UCameraComponent;
class UScaleUserComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS(Config = Game)
class FELONIOUSACTIVITY_API AFeloniousCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AFeloniousCharacter();

	virtual void NotifyControllerChanged() override;
	virtual void PostInitializeComponents() override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;
	virtual void CalcCamera(float DeltaTime, struct FMinimalViewInfo& OutResult) override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	/** The thing carried, or null. */
	AHoldable* GetHolding() const;
	/** Set by the thing itself, as this screen shows it. */
	void SetHolding(AHoldable* Thing);

	/** Whether a point is within reach of the eyes, with a small allowance for lag. */
	bool CanReach(const FVector& Point) const;
	/** Whether nothing stands between the eyes and this point on that actor, give or take a few cm. */
	bool CanSee(const AActor& Thing, const FVector& Point) const;
	/** The surface at a point, looked at from the eyes: false if the point isn't on one that can be seen. */
	bool FindSurface(const FVector& Point, FVector& OutNormal) const;

	/** When the hand last picked up or put down, in world seconds. */
	double HandUsedAt = -1.0;

	/** What E would do right now, or empty. */
	FText CurrentPrompt() const;
	/** Why it can't be done just now, or empty when it can. */
	FText CurrentWhyNot() const;

	/** What a prompt is about, the same whatever thing or language it names: "First time only" counts by it. */
	static FString ActionOf(const FText& Prompt);

	/** The keys and choices of a player at the scale. */
	UScaleUserComponent* GetScaleUser() const { return ScaleUser; }

	/** The usable thing being looked at within reach, or null. */
	AActor* FindUsable(FHitResult& OutHit) const;

	/** E: uses what is looked at, or steps back from a peephole. */
	void UsePressed();

	/** How high the lamp hangs, while the look is on it, its hanger or its pot. Empty otherwise. */
	FText CurrentLampLine() const;

	bool IsPeeping() const { return Peeping != nullptr; }
	/** Steps back from the peephole. */
	void StopPeeping();
	/** Whether the walking keys do nothing: at a peephole, or at the scale. */
	bool IsStandingStill() const;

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
	void SetUpAbilities();
	/** Asks the ability system to pick up or put down, aimed at what the look hit. */
	void AskHand(const struct FGameplayTag& Tag, AActor* Target, const FHitResult& Hit);
	/** Whether the look rests on something a thing could be put down on. */
	bool CanPutDownAt(const FHitResult& Hit) const;

	TWeakObjectPtr<AHoldable> Holding;
	bool bAbilitiesGiven = false;

	void MakeInput();
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void JumpPressed();
	void MovePressed();
	void PausePressed();

	UFUNCTION(Server, Reliable)
	void ServerUse(AActor* Target, FVector_NetQuantize HitAt);

	/** The pot whose lamp the wheel would move: the look is on the pot, the lamp or its hanger. */
	APottedPlant* FindLamp(FHitResult& OutHit) const;
	void WheelTurned(const FInputActionValue& Value);

	/** One notch up or down. */
	UFUNCTION(Server, Reliable)
	void ServerMoveLamp(APottedPlant* Pot, FVector_NetQuantize HitAt, bool bUp);

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WheelAction;

	UPROPERTY(Transient)
	TObjectPtr<AActor> Peeping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> UseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(VisibleAnywhere, Category = "Player")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Player")
	TObjectPtr<UScaleUserComponent> ScaleUser;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Mapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;
};
