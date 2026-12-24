// A stand-in for Unreal's Sound/SoundBase.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class USoundBase : public UObject
{
public:
	float Duration;

	virtual float GetDuration() const;
};
