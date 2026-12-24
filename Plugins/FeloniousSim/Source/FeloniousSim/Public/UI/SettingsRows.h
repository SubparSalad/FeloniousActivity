// The row types of the settings screen's tables, DT_Settings and DT_SettingOptions, and of
// DT_SoundCaptions, the words shown for sounds. What each setting does, where it is saved
// and how the screen is built from these tables is in docs/demo/settings-and-accessibility.md.
//
// The CSV sources are in Data/UI at the top of the repository. Import them in the Content
// Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV. Version one needs
// DT_SoundCaptions with the sounds (build week 22) and the settings tables a week later.
//
// Each property has the same name as a CSV column; Tools/check-structs.py fails if they
// drift apart. The plugin brings these row types, so don't create them under
// Source/FeloniousActivity/ as well: two structs with the same name stop the build.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SettingsRows.generated.h"

/** The settings screen's four tabs. */
UENUM(BlueprintType)
enum class ESettingTab : uint8
{
	Controls,
	Sound,
	Display,
	Captions
};

/** What the player moves. ChoiceFromPC is a list the PC gives, such as its resolutions. Page opens another screen. */
UENUM(BlueprintType)
enum class ESettingKind : uint8
{
	Slider,
	Switch,
	Choice,
	ChoiceFromPC,
	Page
};

/** How a slider's number is written: 90°, 75%, 1.0×, or plain. */
UENUM(BlueprintType)
enum class ESettingUnit : uint8
{
	None,
	Percent,
	Degrees,
	Times
};

/** Where the value is saved. The run's own save never holds a setting. */
UENUM(BlueprintType)
enum class ESettingStore : uint8
{
	/** SG_Settings, our own small save. */
	SettingsSave,
	/** Unreal's GameUserSettings.ini. */
	GameUserSettings,
	/** Enhanced Input's own save of changed keys. */
	KeyBindings
};

/** The volume slider a sound listens to. Every sound belongs to exactly one. (Unreal has its own ESoundGroup, so this can't be called that.) */
UENUM(BlueprintType)
enum class EVolumeSlider : uint8
{
	Music,
	Background,
	Effects,
	Cues,
	Voices
};

/** One row of DT_Settings: one line on the settings screen. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FSettingRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. The screen skips rows from later versions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** The tab it sits on. Rows show in the table's order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingTab Tab = ESettingTab::Controls;

	/** Slider, switch, choice, a choice the PC fills in, or a page of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingKind Kind = ESettingKind::Slider;

	/** Name on the row. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	FText DisplayName;

	/** One plain sentence under the list, for the row that has focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	FText Help;

	/** Slider only: the left end. 0 otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	float MinValue = 0.0f;

	/** Slider only: the right end. 0 otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	float MaxValue = 0.0f;

	/** Slider only: how far one press moves it. 0 otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	float Step = 0.0f;

	/** What a new player gets, and what Defaults puts back: a number, True or False, or the Value of one option. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	FString DefaultValue;

	/** How a slider's number is written. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingUnit Unit = ESettingUnit::None;

	/** Where the value is saved. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Setting")
	ESettingStore Store = ESettingStore::SettingsSave;

	/** Designer notes, mostly the Unreal node that applies it. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SettingOptions: one answer of a Choice setting, in the order they show. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FSettingOptionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** Row in DT_Settings it belongs to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option")
	FName Setting;

	/** What gets saved and what the code compares: one word or a whole number. Never change it once players have saves. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option")
	FString Value;

	/** What the player reads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Option")
	FText DisplayName;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_SoundCaptions: a sound that tells the player something, and how to know it without hearing it. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FSoundCaptionRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Demo version that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 Version = 1;

	/** The words, in square brackets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Caption")
	FText Caption;

	/** The volume slider this sound listens to. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Caption")
	EVolumeSlider SoundGroup = EVolumeSlider::Cues;

	/** The sound's asset name, or None until it exists. For people: the game shows a caption by its row name. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Caption")
	FName Sound;

	/** What the room shows at the same moment. Never empty: a sound alone can't carry news. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes")
	FString SeenAs;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
