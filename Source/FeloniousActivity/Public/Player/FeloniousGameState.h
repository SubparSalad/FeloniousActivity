// What every player's PC knows about the game as a whole. It holds the day's clock, the money, the phone and the room's sounds.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "FeloniousGameState.generated.h"

class UEconomyComponent;
class UGameClockComponent;
class UPhoneComponent;
class URoomSoundsComponent;

UCLASS()
class FELONIOUSACTIVITY_API AFeloniousGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AFeloniousGameState();

	virtual void PostInitializeComponents() override;

	UGameClockComponent* GetClock() const { return Clock; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Clock")
	TObjectPtr<UGameClockComponent> Clock;

	// The money is created first: the phone finds it and hands it its tables as they are set up.
	UPROPERTY(VisibleAnywhere, Category = "Money")
	TObjectPtr<UEconomyComponent> Money;

	UPROPERTY(VisibleAnywhere, Category = "Phone")
	TObjectPtr<UPhoneComponent> Phone;

	UPROPERTY(VisibleAnywhere, Category = "Audio")
	TObjectPtr<URoomSoundsComponent> Sounds;
};
