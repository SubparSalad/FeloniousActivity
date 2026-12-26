// Something the player can look at and use with one key. Any actor, indoors or out, can be one.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FeloniousUsable.generated.h"

UINTERFACE(MinimalAPI)
class UFeloniousUsable : public UInterface
{
	GENERATED_BODY()
};

class IFeloniousUsable
{
	GENERATED_BODY()

public:
	/** What the key would do, shown on screen. Empty for nothing. Hit At is where the player's look landed. */
	virtual FText UsePrompt(const FVector& HitAt) const = 0;

	/** Does it. Runs on the server only. */
	virtual void Use(const FVector& HitAt) {}

	/** Use, for a thing that needs to know who used it. Runs on the server only. */
	virtual void UseBy(APawn* User, const FVector& HitAt) { Use(HitAt); }

	/** For something only this player sees, such as a peephole: the actor to look through. Null uses it as usual. */
	virtual AActor* ViewThrough(const FVector& HitAt) { return nullptr; }
};
