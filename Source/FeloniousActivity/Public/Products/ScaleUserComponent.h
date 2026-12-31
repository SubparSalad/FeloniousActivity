#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Crafting/WeighingComponent.h"
#include "UI/SettingsModel.h"
#include "ScaleUserComponent.generated.h"

class APlayerController;
class APocketScale;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
class UProductBatchComponent;
struct FInputActionValue;

/**
 * What a player does at the scale: the keys, what they have chosen, and asking the server. On every character, and
 * awake only while the server says they are at a scale.
 */
UCLASS()
class FELONIOUSACTIVITY_API UScaleUserComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** How long F is held to seal a bag. */
	static constexpr float SealSeconds = 0.6f;

	UScaleUserComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void BindKeys(UEnhancedInputComponent& Input);

	// Called by the scale on the player's own PC, once the server has let them have it or freed it.
	void Enter(APocketScale* At);
	void Leave();

	/** Steps away. The view goes back when the server says so. */
	void AskLeave();

	/** The scale this player's own screen is at, or null. */
	APocketScale* GetScale() const { return Scale; }

	EScaleGrab GetGrab() const { return Grab; }
	int32 GetSizeIndex() const { return SizeIndex; }
	/** The buds the next grab comes from, or null when there are none. */
	UProductBatchComponent* GetBuds() const;
	/** 0 to 1 while F is held. */
	float GetSealProgress() const;
	/** With "Press on and off": F was pressed once, and a second press seals. */
	bool IsSealArmed() const;

private:
	void MakeKeys();
	void AddPressed();
	void BackPressed();
	void WheelTurned(const FInputActionValue& Value);
	void SizePressed(const FInputActionValue& Value);
	void SwitchPressed();
	void SealStarted();
	void SealLetGo();
	void SealHeld();
	void Seal();

	/** The scale the server has this player at. */
	APocketScale* AtScale() const;
	/** Nobody's hands are this fast: more than that in a second is a program, and is ignored. */
	bool TooFast();

	UFUNCTION(Server, Reliable)
	void ServerAdd(UProductBatchComponent* From, EScaleGrab Size);

	UFUNCTION(Server, Reliable)
	void ServerTakeBack(EScaleGrab Size);

	UFUNCTION(Server, Reliable)
	void ServerSeal(FName Size, float SeenGrams);

	UFUNCTION(Server, Reliable)
	void ServerLeave();

	UPROPERTY(Transient)
	TObjectPtr<APocketScale> Scale;

	TWeakObjectPtr<APlayerController> Keyboard;
	TWeakObjectPtr<UProductBatchComponent> Chosen;
	EScaleGrab Grab = EScaleGrab::Handful;
	int32 SizeIndex = 0;
	double SealFrom = -1.0;
	SettingsSim::FHold SealPresses;

	double SecondBegan = 0.0;
	int32 AsksThisSecond = 0;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Mapping;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AddAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BackAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WheelAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SizeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SwitchAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SealAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LeaveAction;
};
