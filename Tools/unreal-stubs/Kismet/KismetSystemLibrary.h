// A stand-in for Unreal's Kismet/KismetSystemLibrary.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

// Unreal's comes from UBlueprintFunctionLibrary, which nothing here needs.
class UKismetSystemLibrary : public UObject
{
public:
	static bool GetSupportedFullscreenResolutions(TArray<FIntPoint>& Resolutions);
	static bool GetConvenientWindowedResolutions(TArray<FIntPoint>& Resolutions);
};
