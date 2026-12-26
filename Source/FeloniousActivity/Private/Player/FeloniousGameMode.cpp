#include "Player/FeloniousGameMode.h"

#include "Engine/PlayerStartPIE.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Player/FeloniousCharacter.h"

AFeloniousGameMode::AFeloniousGameMode()
{
	DefaultPawnClass = AFeloniousCharacter::StaticClass();
}

AActor* AFeloniousGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	AActor* Fallback = Super::ChoosePlayerStart_Implementation(Player);

	// "Play From Here" in the editor still starts where you clicked.
	if (Fallback && Fallback->IsA<APlayerStartPIE>())
	{
		return Fallback;
	}

	const FName Tag = Player && Player->IsLocalController() ? TEXT("Host") : TEXT("Guest");
	for (TActorIterator<APlayerStart> Start(GetWorld()); Start; ++Start)
	{
		if (Start->PlayerStartTag == Tag)
		{
			return *Start;
		}
	}
	return Fallback;
}
