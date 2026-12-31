// Decides what the room plays: which background sounds run at this hour, which file a sound of your hands is, and whether this
// computer has a recording to play in its place. It plays nothing and knows no places: that is the game's own
// Audio/RoomSoundsComponent.h. The rules for the background are in Audio/SoundscapeModel.h.

#pragma once

#include "CoreMinimal.h"
#include "Audio/SoundscapeModel.h"
#include "Engine/DataAsset.h"
#include "Templates/UniquePtr.h"
#include "UI/SettingsRows.h"
#include "UObject/Object.h"
#include "RoomSoundBook.generated.h"

class UDataTable;
class USoundBase;
class USoundClass;
struct FSoundRulesRow;

namespace WaveFile
{
	struct FSamples;
}

/** Every sound the two tables name for this version, take by take, by its file's name. Made by Tools/build-sounds.py. */
UCLASS(BlueprintType)
class FELONIOUSSIM_API URoomSoundSet : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TMap<FName, TObjectPtr<USoundBase>> Sounds;

	/** The volume groups the settings screen turns up and down. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds")
	TMap<EVolumeSlider, TObjectPtr<USoundClass>> Classes;

	/** The one in the game's content, or null before Tools/build-sounds.py has made it. */
	static URoomSoundSet* Load();
	/** The class of a group, or null. */
	USoundClass* ClassOf(EVolumeSlider Group) const;
};

/** What the background has to know about the room right now. */
struct FSoundRoom
{
	float Hour = 12.f; // the game clock, 0 to 24
	bool bClosetOpen = false;
	bool bFrontDoorOpen = false;
	bool bCallerAtDoor = false;
	bool bQuiet = false;
};

/** A sound to play once, or how loud a loop should be. */
struct FRoomSound
{
	FName Row;
	FName Place; // an actor tag, or Room. Not set for a sound of somebody's hands
	FString File;
	float Volume = 0.f;
	float FadeSeconds = 0.f;
	EVolumeSlider Group = EVolumeSlider::Effects;
	bool bUpClose = false; // fades as you walk away

	/** Drops while a cue plays. */
	bool Ducks() const { return Group == EVolumeSlider::Music || Group == EVolumeSlider::Background; }
	/** Makes the others drop. */
	bool IsCue() const { return Group == EVolumeSlider::Cues; }
};

/** What to play it with: the imported sound, or a wave made from a recording. */
struct FFoundSound
{
	USoundBase* Sound = nullptr;
	FString File;
	float Seconds = 0.f;
	bool bRecording = false; // stop it after Seconds, because a recording's wave goes on in silence
};

UCLASS()
class FELONIOUSSIM_API URoomSoundBook : public UObject
{
	GENERATED_BODY()

public:
	/** Reads the tables. False when one is missing or empty, and then nothing plays. */
	bool SetUp(const UDataTable* Background, const UDataTable* Rules, UDataTable* InHands, URoomSoundSet* InSet, int32 DemoVersion, uint32 Seed);

	/** Tells it which recordings this computer has, after SetUp. Names without .wav, all in Folder. */
	void SetRecordings(const FString& Folder, const TArray<FString>& Names);

	/** About once a second. OutLoops says how loud every loop should be, silent ones too. OutPlays are the noises due now. */
	void Step(const FSoundRoom& Room, double Now, TArray<FRoomSound>& OutLoops, TArray<FRoomSound>& OutPlays);

	/** A row of DT_HandSounds, with its next take. False when this version has no such row. */
	bool Hand(FName Row, FRoomSound& Out);

	/** A sound a thing carries itself, with the volume of the row that is named after it, or 1 without one. */
	FRoomSound HandOf(const USoundBase& Sound);

	/** The recording of the sound's file if there is one, or the imported sound. Made is used instead of the set's when it's given. */
	FFoundSound Find(const FRoomSound& Sound, USoundBase* Made, bool bLoop);

	const FSoundRulesRow* GetRules() const;
	int32 CountRecordings() const { return static_cast<int32>(Recordings.size()); }

private:
	/** A recording's samples, read the first time. Null when the file is no good. */
	TSharedPtr<WaveFile::FSamples> SamplesOf(const FString& Recording);

	TUniquePtr<AudioSim::FSoundscape> Scape;
	CraftSim::FRandom Random;

	UPROPERTY(Transient)
	TObjectPtr<UDataTable> Hands;

	UPROPERTY(Transient)
	TObjectPtr<const UDataTable> RulesTable;

	UPROPERTY(Transient)
	TObjectPtr<URoomSoundSet> Set;

	FString RecordingsFolder;
	std::vector<std::string> Recordings;
	TMap<FString, TSharedPtr<WaveFile::FSamples>> Samples; // the recordings played so far
	TMap<FName, int32> LastTake;                           // by row, or by file for recordings
};
