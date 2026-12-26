#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SkyOverStudio.generated.h"

/**
 * Puts the sky over the demo room, and so over the street round it, when the game starts.
 * No level holds it: a sky saved in the startup level would keep its materials loaded while
 * Tools/build-sky.py rebuilds them.
 */
UCLASS()
class USkyOverStudio : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& World) override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
};
