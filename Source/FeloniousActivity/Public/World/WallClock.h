// The clock on the room's wall. Its two hands show the game's time, on every player's PC.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "WallClock.generated.h"

UCLASS()
class FELONIOUSACTIVITY_API AWallClock : public AStaticMeshActor
{
	GENERATED_BODY()

public:
	AWallClock();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Each hand turns about its own origin, which sits at the clock's middle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock")
	TObjectPtr<AActor> HourHand;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock")
	TObjectPtr<AActor> MinuteHand;

	/** Turning a hand about this direction, in the world, takes it clockwise for whoever reads the clock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock")
	FVector ClockwiseAxis = FVector::ForwardVector;

	/** The time the level's hands were left at, in minutes after midnight. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Clock")
	int32 PlacedAtMinute = 4 * 60 + 20;

	/** The minute the hands show now. */
	int64 GetShownMinute() const { return ShownMinute; }

private:
	void Show(int64 Minute);

	FQuat HourPlaced = FQuat::Identity;
	FQuat MinutePlaced = FQuat::Identity;
	int64 ShownMinute = 0;
};
