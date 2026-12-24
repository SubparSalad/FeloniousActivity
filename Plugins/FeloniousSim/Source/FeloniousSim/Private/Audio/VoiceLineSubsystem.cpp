#include "Audio/VoiceLineSubsystem.h"

#include "Audio/VoiceLines.h"
#include "Audio.h"
#include "Components/AudioComponent.h"
#include "CoreGlobals.h"
#include "Debug/DebugRoom.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

FString UVoiceLineSubsystem::Folder()
{
	return FPaths::ProjectDir() / TEXT("LocalAudio/Voice");
}

bool UVoiceLineSubsystem::PlayLine(const FString& Speaker, const FString& Line, float Volume)
{
	UWorld* World = GetWorld();
	const std::string Relative = VoiceSim::FileOf(TCHAR_TO_UTF8(*Speaker), TCHAR_TO_UTF8(*Line));
	if (!World || World->GetNetMode() == NM_DedicatedServer || Relative.empty())
	{
		Result = FString::Printf(TEXT("%s: can't be played here"), *Line);
		return false;
	}

	const FString Path = Folder() / UTF8_TO_TCHAR(Relative.c_str());
	TArray<uint8> Bytes;
	if (!FPaths::FileExists(Path) || !FFileHelper::LoadFileToArray(Bytes, *Path))
	{
		Result = FString::Printf(TEXT("%s: silent, no file at %s"), *Line, *Path);
		return false;
	}

	FWaveModInfo Info;
	FString Error;
	if (Bytes.Num() < 44 || !Info.ReadWaveInfo(Bytes.GetData(), Bytes.Num(), &Error) || *Info.pFormatTag != 1
		|| *Info.pBitsPerSample != 16 || *Info.pChannels < 1 || *Info.pChannels > 2 || *Info.pSamplesPerSec == 0)
	{
		Result = FString::Printf(TEXT("%s: %s is not a 16-bit WAV. %s"), *Line, *Path, *Error);
		UE_LOG(LogTemp, Warning, TEXT("Voice: %s"), *Result);
		return false;
	}

	const uint32 Rate = *Info.pSamplesPerSec;
	const int32 Channels = *Info.pChannels;
	const int32 SampleBytes = Channels * static_cast<int32>(sizeof(int16));
	// Whole samples only: a cut-off file's last half sample would have the wave take none of it.
	const int32 Size = static_cast<int32>(Info.SampleDataSize) / SampleBytes * SampleBytes;
	if (Size <= 0)
	{
		Result = FString::Printf(TEXT("%s: %s has no sound in it"), *Line, *Path);
		return false;
	}
	const float Seconds = static_cast<float>(Size) / static_cast<float>(Rate * Channels * sizeof(int16));

	// A procedural wave takes the samples as they are, so the file needs no import.
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(Rate, false);
	Wave->NumChannels = Channels;
	Wave->Duration = Seconds;
	Wave->SoundGroup = SOUNDGROUP_Voice;
	Wave->bLooping = false;
	Wave->QueueAudio(Info.SampleDataStart, Size);

	StopLine();
	Current = UGameplayStatics::SpawnSound2D(World, Wave, Volume);
	if (!Current)
	{
		Result = FString::Printf(TEXT("%s: no sound output"), *Line);
		return false;
	}
	// A procedural wave goes on playing silence after its samples, so it is stopped by the clock.
	World->GetTimerManager().SetTimer(StopTimer, this, &UVoiceLineSubsystem::StopLine, Seconds + 0.25f, false);
	Result = FString::Printf(TEXT("%s: playing, %.1f seconds"), *Line, Seconds);
	return true;
}

void UVoiceLineSubsystem::StopLine()
{
	if (const UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StopTimer);
	}
	if (IsValid(Current))
	{
		Current->Stop();
	}
	Current = nullptr;
}

#if FA_WITH_DEBUG_ROOM

namespace
{
	void PlayVoice(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		UVoiceLineSubsystem* Voice = World.GetSubsystem<UVoiceLineSubsystem>();
		if (!Voice)
		{
			return;
		}
		if (Args.Num() == 0)
		{
			TArray<FString> Files;
			IFileManager::Get().FindFilesRecursive(Files, *UVoiceLineSubsystem::Folder(), TEXT("*.wav"), true, false);
			FeloniousDebug::Say(Out, FString::Printf(TEXT("%d voice files under %s. Play one: fa.Voice Dusty_BudGood_01"),
				Files.Num(), *UVoiceLineSubsystem::Folder()));
			return;
		}
		const std::string Line = TCHAR_TO_UTF8(*Args[0]);
		const std::string Speaker(VoiceSim::SpeakerOf(Line));
		Voice->PlayLine(Args.Num() > 1 ? Args[1] : FString(UTF8_TO_TCHAR(Speaker.c_str())), Args[0]);
		FeloniousDebug::Say(Out, Voice->LastResult());
	}

	void ShowVoice(UWorld& World, TArray<FString>& Lines)
	{
		if (const UVoiceLineSubsystem* Voice = World.GetSubsystem<UVoiceLineSubsystem>())
		{
			Lines.Add(FString::Printf(TEXT("Voice: %s"), *Voice->LastResult()));
		}
	}

	const FeloniousDebug::FCommand VoiceCommand(TEXT("fa.Voice"),
		TEXT("Plays a line's recorded voice: fa.Voice Dusty_BudGood_01. A scene row whose name doesn't start with its speaker needs the speaker too: fa.Voice Tut_MoveIn_01 Plumber. Alone, counts the recordings."),
		&PlayVoice);
	// Static registration, so that fa.Look shows the voice without anything else asking for it.
	struct FVoiceReadout
	{
		FVoiceReadout() { FeloniousDebug::AddReadout(&ShowVoice); }
	} VoiceReadout;
}

#endif
