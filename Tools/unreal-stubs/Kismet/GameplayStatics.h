// A stand-in for Unreal's Kismet/GameplayStatics.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class UAudioComponent;
class USoundBase;
class USoundConcurrency;

// Unreal's comes from UBlueprintFunctionLibrary, which nothing here needs.
class UGameplayStatics : public UObject
{
public:
	static UAudioComponent* SpawnSound2D(const UObject* WorldContextObject, USoundBase* Sound, float VolumeMultiplier = 1.f,
		float PitchMultiplier = 1.f, float StartTime = 0.f, USoundConcurrency* ConcurrencySettings = nullptr,
		bool bPersistAcrossLevelTransition = false, bool bAutoDestroy = true);
};
