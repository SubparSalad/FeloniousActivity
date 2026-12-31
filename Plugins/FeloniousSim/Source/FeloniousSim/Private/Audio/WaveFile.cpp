#include "Audio/WaveFile.h"

#include "Audio.h"
#include "Audio/SoundTakes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace WaveFile
{
	TSharedPtr<FSamples> Read(const FString& Path, FString& OutProblem)
	{
		TArray<uint8> File;
		if (!FPaths::FileExists(Path) || !FFileHelper::LoadFileToArray(File, *Path))
		{
			OutProblem = FString::Printf(TEXT("no file at %s"), *Path);
			return nullptr;
		}
		FWaveModInfo Info;
		FString Error;
		if (File.Num() < 44 || !Info.ReadWaveInfo(File.GetData(), File.Num(), &Error) || *Info.pFormatTag != 1
			|| *Info.pBitsPerSample != 16 || *Info.pChannels < 1 || *Info.pChannels > 2 || *Info.pSamplesPerSec == 0)
		{
			OutProblem = FString::Printf(TEXT("%s is not a 16-bit WAV. %s"), *Path, *Error);
			return nullptr;
		}
		const TSharedRef<FSamples> Samples = MakeShared<FSamples>();
		Samples->Rate = *Info.pSamplesPerSec;
		Samples->Channels = *Info.pChannels;
		const int32 SampleBytes = Samples->Channels * static_cast<int32>(sizeof(int16));
		// Whole samples only: a cut-off file's last half sample would have the wave take none of it.
		const int32 Size = static_cast<int32>(Info.SampleDataSize) / SampleBytes * SampleBytes;
		if (Size <= 0)
		{
			OutProblem = FString::Printf(TEXT("%s has no sound in it"), *Path);
			return nullptr;
		}
		Samples->Bytes.Append(Info.SampleDataStart, Size);
		Samples->Seconds = static_cast<float>(Size) / static_cast<float>(Samples->Rate * SampleBytes);
		Samples->Begins = static_cast<float>(AudioSim::WhereSoundBegins(reinterpret_cast<const int16*>(Samples->Bytes.GetData()),
			static_cast<size_t>(Size / SampleBytes), Samples->Channels, static_cast<int32>(Samples->Rate))) / static_cast<float>(Samples->Rate);
		return Samples;
	}

	namespace
	{
		// Half a second whenever the sound thread runs low. Unreal moves all that is still waiting each time it takes some,
		// so a whole four-minute song in one piece would keep that thread busy. The samples never change and live as long as this.
		USoundWaveProcedural* Feed(UObject* Outer, const TSharedRef<FSamples>& Samples, int32 FromByte, bool bLoops)
		{
			USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Outer);
			Wave->SetSampleRate(Samples->Rate, false);
			Wave->NumChannels = Samples->Channels;
			Wave->Duration = Samples->Seconds;
			Wave->bLooping = bLoops; // Unreal takes a looping wave as endless
			if (bLoops)
			{
				Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; // or it ends for good once you walk out of its reach
			}
			const TSharedRef<int32> At = MakeShared<int32>(FromByte);
			Wave->OnSoundWaveProceduralUnderflow.BindLambda([Samples, At, bLoops](USoundWaveProcedural* Hungry, int32 Needed)
			{
				const int32 Half = static_cast<int32>(Samples->Rate) / 2 * Samples->Channels;
				int32 Left = FMath::Max(Needed, Half) * static_cast<int32>(sizeof(int16));
				while (Left > 0)
				{
					if (*At >= Samples->Bytes.Num())
					{
						if (!bLoops)
						{
							return;
						}
						*At = 0;
					}
					const int32 Piece = FMath::Min(Left, Samples->Bytes.Num() - *At);
					Hungry->QueueAudio(Samples->Bytes.GetData() + *At, Piece);
					*At += Piece;
					Left -= Piece;
				}
			});
			return Wave;
		}

		int32 ByteAt(const FSamples& Samples, float Seconds)
		{
			const int32 SampleBytes = Samples.Channels * static_cast<int32>(sizeof(int16));
			const int32 Last = Samples.Bytes.Num() / SampleBytes - 1;
			return FMath::Clamp(static_cast<int32>(Seconds * static_cast<float>(Samples.Rate)), 0, Last) * SampleBytes;
		}
	}

	USoundWaveProcedural* Once(UObject* Outer, const TSharedRef<FSamples>& Samples, float FromSeconds)
	{
		return Feed(Outer, Samples, ByteAt(*Samples, FromSeconds), false);
	}

	USoundWaveProcedural* Loop(UObject* Outer, const TSharedRef<FSamples>& Samples, float FromShare)
	{
		return Feed(Outer, Samples, ByteAt(*Samples, FromShare * Samples->Seconds), true);
	}
}
