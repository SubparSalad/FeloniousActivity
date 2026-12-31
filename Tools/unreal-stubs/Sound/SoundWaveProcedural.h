// A stand-in for Unreal's Sound/SoundWaveProcedural.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWave.h"
#include "UObject/ObjectMacros.h"

class USoundWaveProcedural;

// Unreal makes this with DECLARE_DELEGATE_TwoParams.
class FOnSoundWaveProceduralUnderflow
{
public:
	template <typename TFunction>
	void BindLambda(TFunction&& Function)
	{
		using FNeeded = decltype(Function(static_cast<USoundWaveProcedural*>(nullptr), int32()));
		static_assert(sizeof(FNeeded*) > 0);
	}
};

// A sound that is handed its samples while the game runs.
class USoundWaveProcedural : public USoundWave
{
public:
	void QueueAudio(const uint8* AudioData, const int32 BufferSize);

	FOnSoundWaveProceduralUnderflow OnSoundWaveProceduralUnderflow;
};
