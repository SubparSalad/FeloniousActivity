// Plays the recorded voice of a spoken line. Whatever shows a line's words to a player (a
// subtitle at the door, a voicemail) calls Play Line with the row's Speaker and Name; a line
// with no recording stays silent. It only makes sound on the machine that calls it, so in a
// two-player game each window calls it for the words it shows.
//
// The recordings are not in the repository: they are loose WAV files (16-bit) on each computer,
// under LocalAudio/Voice/ in the project folder, named as Audio/VoiceLines.h says.
// In the debug room: fa.Voice Dusty_BudGood_01

#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Subsystems/WorldSubsystem.h"
#include "VoiceLineSubsystem.generated.h"

class UAudioComponent;

UCLASS()
class FELONIOUSSIM_API UVoiceLineSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Plays the line's voice, cutting off the one still playing. False, and nothing changes, when
	 * there is no recording or it can't be played. Volume is 0 to 1, for the Voices setting.
	 */
	UFUNCTION(BlueprintCallable, Category = "Voice")
	bool PlayLine(const FString& Speaker, const FString& Line, float Volume = 1.0f);

	UFUNCTION(BlueprintCallable, Category = "Voice")
	void StopLine();

	/** Where the recordings are looked for. */
	static FString Folder();

	/** What the last Play Line did, for fa.Look and fa.Voice. */
	const FString& LastResult() const { return Result; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Current;

	FTimerHandle StopTimer;
	FString Result = TEXT("no line played yet");
};
