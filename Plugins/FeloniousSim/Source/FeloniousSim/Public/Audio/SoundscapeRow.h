// The row types of DT_Soundscape (what music and background sound plays when), DT_HandSounds
// (the sounds of your own hands) and DT_SoundRules. The rules behind the columns are in docs/audio/README.md.
//
// The CSV source is Data/Audio/DT_Soundscape.csv at the top of the repository. Import it
// in the Content Browser (Import, pick the CSV, choose Soundscape Row) into
// Content/FeloniousActivity/Data, and use Reimport after editing the CSV.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Sound/SoundBase.h"
#include "UI/SettingsRows.h"
#include "SoundscapeRow.generated.h"

/** Loop: plays for as long as its hours, weather and tension fit. Spot: plays once at random gaps while they fit. Cue: plays once when StartsOn happens. */
UENUM(BlueprintType)
enum class ESoundscapeKind : uint8
{
	Loop,
	Spot,
	Cue
};

/** The weather a row needs. Any plays in all of them. */
UENUM(BlueprintType)
enum class ESoundscapeWeather : uint8
{
	Any,
	Dry,
	Rain,
	Storm
};

/** One row of DT_Soundscape. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FSoundscapeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this sound. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Loop, Spot or Cue. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	ESoundscapeKind Kind = ESoundscapeKind::Loop;

	/** The volume slider this sound listens to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	EVolumeSlider SoundGroup = EVolumeSlider::Background;

	/** The sound wave, or the MetaSound that picks one of its takes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<USoundBase> Sound;

	/** How many takes the MetaSound picks from. 1 means Sound is a single sound wave. For people and the data check. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	int32 Takes = 1;

	/** The actor it comes from, by its actor tag, or Room for in both ears. The same word as its Name in docs/level/studio-layout.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Where")
	FName Place;

	/** Game hour it may start playing, 0 to 24. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float FromHour = 0.f;

	/** Game hour it stops. Lower than FromHour means it plays past midnight. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float ToHour = 24.f;

	/** Weather it needs, or Any. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	ESoundscapeWeather Weather = ESoundscapeWeather::Any;

	/** Lowest tension step it plays at, 0 to 3. The step follows signs the player was shown, never the heat number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 MinTension = 0;

	/** Highest tension step it plays at, 0 to 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	int32 MaxTension = 3;

	/** Event that starts it, or None. A Cue always has one; a Loop with one waits for it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	FName StartsOn;

	/** Event that silences it for HushSeconds, or None. Heat.Noticed means any event under it, such as Heat.Noticed.SmellLeak. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	FName HushedBy;

	/** Real seconds it stays silent after HushedBy happens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float HushSeconds = 0.f;

	/** Spots only: shortest wait between plays, in real seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float MinGapSeconds = 0.f;

	/** Spots only: longest wait between plays, in real seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	float MaxGapSeconds = 0.f;

	/** Real seconds to fade in and out. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float FadeSeconds = 0.f;

	/** Loudness, 0 to 1. Every file is equally loud, so this column is the whole mix. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float Volume = 1.f;

	/** Falls silent at once in an outage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "When")
	bool bNeedsPower = false;

	/** It fades as you walk away from it, like a sound of your hands: the lamp, the fridge, the radio. False is heard from anywhere in the room, as the walls are. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	bool bUpClose = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/**
 * One row of DT_HandSounds: a sound of somebody's own hands, or of a thing they use. The CSV is Data/Audio/DT_HandSounds.csv.
 * The code that does the thing asks for the row by name (Audio/RoomSoundsComponent.h). PickUp_ and PutDown_ rows carry the
 * tag of the thing, and the row without one is for everything that has no row of its own.
 */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FHandSoundRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds this sound. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** The volume slider this sound listens to. Music and background drop while one of the Cues plays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	EVolumeSlider SoundGroup = EVolumeSlider::Effects;

	/** The sound wave. With takes it starts with MS_ and names the set: MS_Snip is SW_Snip_01 and up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	TSoftObjectPtr<USoundBase> Sound;

	/** How many takes there are to pick from. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sound")
	int32 Takes = 1;

	/** Loudness, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float Volume = 1.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** The one row of DT_SoundRules, Demo. The CSV is Data/Audio/DT_SoundRules.csv; the rules behind it are in Audio/SoundscapeModel.h. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FSoundRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds these rules. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** How many times louder the lamp hum is while the closet is open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float LampHumOpenTimes = 2.f;

	/** How many times louder the hall is while the front door is open or on the chain. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float HallwayOpenTimes = 2.f;

	/** Real seconds a sound takes to stop when something hushes it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float HushFadeSeconds = 0.4f;

	/** Real seconds after the police knock before the radio crackles behind the door. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police knock")
	float PoliceRadioDelaySeconds = 1.f;

	/** Real seconds after the police knock when they knock harder. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police knock")
	float KnockLouderAfterSeconds = 10.f;

	/** Real seconds of pounding before the door opens. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Police knock")
	float KnockLastSeconds = 10.f;

	/** Real seconds a sound's caption stays at normal caption time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Captions")
	float CaptionSeconds = 2.6f;

	/** Most sound captions on screen at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Captions")
	float CaptionLines = 2.f;

	/** How loud music and background are while a phone buzzes or somebody knocks, against how loud they were. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float DuckTo = 0.4f;

	/** Real seconds they take to drop. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float DuckInSeconds = 0.1f;

	/** Real seconds they take to come back. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mix")
	float DuckOutSeconds = 1.5f;

	/** Within this many centimeters a sound of the building is at its full volume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance")
	float BackgroundNearCm = 400.f;

	/** Over this many centimeters more it fades to nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance")
	float BackgroundFadeCm = 600.f;

	/** Within this many centimeters a sound of somebody's hands is at its full volume. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance")
	float HandNearCm = 100.f;

	/** Over this many centimeters more it fades to nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Distance")
	float HandFadeCm = 500.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
