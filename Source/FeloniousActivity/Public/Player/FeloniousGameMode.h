// The rules of a game in the studio: who you play as, and where you start.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FeloniousGameMode.generated.h"

UCLASS()
class FELONIOUSACTIVITY_API AFeloniousGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFeloniousGameMode();

	/** Your own window gets the player start tagged Host, a friend gets the one tagged Guest. */
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
