// A stand-in for Unreal's Sound/SoundBase.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class USoundClass;

enum class EVirtualizationMode : uint8
{
	Disabled,
	PlayWhenSilent,
	Restart
};

class USoundBase : public UObject
{
public:
	TObjectPtr<USoundClass> SoundClassObject;
	EVirtualizationMode VirtualizationMode;

	float Duration;

	virtual float GetDuration() const;
};
