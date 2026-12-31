// Plays a WAV file from this computer without importing it. Recordings aren't in the repository, so they can't be assets.

#pragma once

#include "CoreMinimal.h"

class USoundWaveProcedural;

namespace WaveFile
{
	struct FSamples
	{
		TArray<uint8> Bytes; // 16-bit samples, and nothing else
		uint32 Rate = 0;
		int32 Channels = 0;
		float Seconds = 0.f;
		float Begins = 0.f; // seconds of quiet before the sound itself
	};

	/** The samples of a 16-bit WAV with one or two channels. Null with what is wrong in OutProblem. */
	TSharedPtr<FSamples> Read(const FString& Path, FString& OutProblem);

	/** A wave that plays them once, from FromSeconds in. It goes on playing silence afterwards, so whoever plays it stops it after Seconds. */
	USoundWaveProcedural* Once(UObject* Outer, const TSharedRef<FSamples>& Samples, float FromSeconds = 0.f);

	/** A wave that plays them round and round, from FromShare of the way in, 0 to 1. */
	USoundWaveProcedural* Loop(UObject* Outer, const TSharedRef<FSamples>& Samples, float FromShare);
}
