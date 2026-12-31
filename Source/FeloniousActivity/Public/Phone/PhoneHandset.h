// The phone on the table. It rattles when a text comes, and E on it puts its screen up for whoever pressed it.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "PhoneHandset.generated.h"

class AGameModeBase;
class APlayerController;
class USoundBase;

UCLASS()
class FELONIOUSACTIVITY_API APhoneHandset : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	APhoneHandset();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void UseBy(APawn* User, const FVector& HitAt) override;

	/** One of these, picked at random, for each buzz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Phone")
	TArray<TObjectPtr<USoundBase>> BuzzSounds;

	/** How far it turns to each side while it rattles. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Phone")
	float BuzzDegrees = 3.f;

private:
	/** On every player's PC. */
	void Buzz();
	void PlayerJoined(AGameModeBase* GameMode, APlayerController* Player);

	/** How it lies when it's still. */
	FRotator Rest = FRotator::ZeroRotator;
	float BuzzedFor = 0.f;
};
