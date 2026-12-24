// A stand-in for Unreal's Sound/SoundWave.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Containers/EnumAsByte.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundGroups.h"
#include "UObject/ObjectMacros.h"

class USoundWave : public USoundBase
{
public:
	int32 NumChannels;
	TEnumAsByte<ESoundGroup> SoundGroup;
	uint8 bLooping : 1;

	void SetSampleRate(uint32 InSampleRate, const bool bFromDecoders);
};
