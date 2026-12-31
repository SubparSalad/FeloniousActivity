// This player's own settings, for as long as the game runs: what the settings screen changes and everything else
// asks. The rules are in SettingsModel.h, the rows in Data/UI/DT_Settings.csv, and the design is in
// docs/demo/settings-and-accessibility.md.
//
// They belong to the person and their PC, never to the run: they are in Saved/SaveGames/Settings.sav, beside the
// run's folder, and last through a new run. In co-op each PC keeps its own. The window, resolution, frame limit,
// screen refresh and render scale are Unreal's own to save (GameUserSettings.ini).
//
// While Unreal runs an automated test the file is SettingsTests.sav, and neither a test nor the editor touches the
// window: a stand-in takes the display settings there.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UI/SettingsModel.h"
#include "PlayerSettings.generated.h"

class UDataTable;
class UGameUserSettings;

/** The settings file, SG_Settings in the design. Only what the player has changed is in it. */
UCLASS()
class FELONIOUSSIM_API USettingsSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TMap<FString, FString> Values;

	/** How often each hinted action has been done, for "First time only". */
	UPROPERTY()
	TMap<FString, int32> HintsSeen;
};

UCLASS()
class FELONIOUSSIM_API UPlayerSettings : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The settings of the game an object is in, or null outside a game. */
	static UPlayerSettings* Get(const UObject* WorldContextObject);

	/** The same for something that only reads: outside a game, every setting at its normal. */
	static const UPlayerSettings& Of(const UObject* WorldContextObject);

	/** Those of the game on screen, for a widget that has no world to ask with. */
	static const UPlayerSettings& OnScreen();

	/** Told after any setting has changed. */
	FSimpleMulticastDelegate OnChanged;

	// --- What the settings mean, for the parts of the game that follow them ---

	/** What the mouse's movement is multiplied by. Y is negative with "Invert look up and down" on. */
	FVector2D LookScale() const;
	float FieldOfView() const;
	/** 0 with Reduced camera movement, which cuts instead of gliding. */
	float CameraBlendSeconds(float FullSeconds) const;
	/** Whether a hold is pressed on and off instead. */
	bool PressesInsteadOfHolds() const;
	SettingsSim::EHoldResult Press(SettingsSim::FHold& Hold, const TCHAR* Target, SettingsSim::EHoldKind Kind) const;
	bool IsArmed(const SettingsSim::FHold& Hold) const;
	/** 0 to 1, "Everything" counted in. */
	float Volume(SettingsSim::EVolume Group) const;
	/** 1 is Unreal's own picture. */
	float Brightness() const;
	/** In pixels of a 1080-high screen. */
	float TextPixels(SettingsSim::ETextRole Role) const;
	/** How much larger than Normal the player wants text: 1, 1.3 or 1.6. */
	float TextScale() const;
	bool ShowsSoundCaptions() const;
	float CaptionSeconds(const FString& Words, bool bSpeech) const;
	float CaptionBoxOpacity() const;
	/** Table rows of a later version than this stay hidden. */
	int32 DemoVersion() const { return Setup.DemoVersion; }
	/** Whether the word on a thing you can use shows. Why it can't be used always does. */
	bool ShowsHint(const FString& Action) const;
	void CountUse(const FString& Action);
	/** Every action counts as new again. For the debug room and the tests. */
	void ForgetHints();

	// --- For the settings screen ---

	/** The rows of a tab in this version, in the table's order. */
	TArray<FName> RowsOf(SettingsSim::ETab Tab) const;
	const SettingsSim::FSetting* Find(FName Name) const;
	FText NameOf(FName Name) const;
	FText HelpOf(FName Name) const;
	/** The value in force as saved, such as "130". */
	FString ValueOf(FName Name) const;
	/** The value in force as the player reads it, such as "Large". */
	FText ValueText(FName Name) const;
	double NumberOf(FName Name) const;
	bool IsEnabled(FName Name) const;

	/** One press of ‹ (-1) or › (1). */
	bool Nudge(FName Name, int32 Direction);
	bool Change(FName Name, const FString& Value);
	void ResetTab(SettingsSim::ETab Tab);

	/** Whether "Keep these settings?" is up, after a new window or resolution. */
	bool IsAsking() const { return Trial.bActive; }
	int32 SecondsToAnswer() const;
	void Keep();
	void Undo();
	/** Puts the window back once the time to answer is up. The screen calls it every frame, also while the game is paused. */
	void TickQuestion();

	/** Every setting and what it is at, for "fa.Settings". */
	TArray<FString> Describe() const;

	/** Rows of this version that no code acts on: a row added to the table and forgotten here. */
	TArray<FName> NotHandled() const;

	/** Starts over from these tables and this file. Tests hand in their own; the game loads its own at the start. */
	void Open(const UDataTable* Settings, const UDataTable* Options, int32 DemoVersion, const FString& SaveSlot, UGameUserSettings* StandIn);

private:
	void Fill(const UDataTable* Settings, const UDataTable* Options, int32 DemoVersion);
	/** After a change: hands the window settings to Unreal, saves soon, and tells everyone. */
	void Changed();
	/** Writes the files half a second from now, however often it's called before then. Closing the game writes at once. */
	void WriteSoon();
	void Write();
	void Save();
	void HandToPc();
	/** Whether the display settings act on this PC's window. */
	bool OwnsWindow() const;
	SettingsSim::FValues ReadFromPc() const;
	void NoteDraggedWindow();
	/** "Native", then every resolution this PC's screen takes, such as "1920x1080". */
	TArray<FString> Resolutions() const;
	bool NudgeResolution(int32 Direction);

	struct FWords
	{
		FText Name;
		FText Help;
	};

	SettingsSim::FSetup Setup;
	SettingsSim::FValues Values;
	SettingsSim::FHintsSeen HintsSeen;
	SettingsSim::FTrial Trial;
	TMap<FName, FWords> Words;
	TMap<FString, FText> OptionWords; // "TextSize/130" to "Large"
	FString Slot;
	SettingsSim::FValues HandedToPc; // the window settings as Unreal was last given them
	FTSTicker::FDelegateHandle Writing;

	UPROPERTY(Transient)
	TObjectPtr<UGameUserSettings> Pc;
};
