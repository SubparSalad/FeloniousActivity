// A stand-in for Unreal's Audio.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"

// What is in a WAV file. The pointers lead into the bytes that were read.
class FWaveModInfo
{
public:
	FWaveModInfo();

	const uint32* pSamplesPerSec;
	const uint16* pBitsPerSample;
	const uint16* pChannels;
	uint16* pFormatTag;
	uint32 SampleDataSize;
	const uint8* SampleDataStart;

	bool ReadWaveInfo(const uint8* WaveData, int32 WaveDataSize, FString* ErrorMessage = nullptr, bool InHeaderDataOnly = false, void** OutFormatHeader = nullptr);
};
