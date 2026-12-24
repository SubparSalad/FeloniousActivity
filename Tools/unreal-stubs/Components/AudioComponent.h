// A stand-in for Unreal's Components/AudioComponent.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "UObject/ObjectMacros.h"

class UAudioComponent : public USceneComponent
{
public:
	virtual void Stop();
};
