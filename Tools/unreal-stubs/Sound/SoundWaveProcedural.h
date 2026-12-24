// A stand-in for Unreal's Sound/SoundWaveProcedural.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWave.h"
#include "UObject/ObjectMacros.h"

// A sound that is handed its samples while the game runs.
class USoundWaveProcedural : public USoundWave
{
public:
	void QueueAudio(const uint8* AudioData, const int32 BufferSize);
};
