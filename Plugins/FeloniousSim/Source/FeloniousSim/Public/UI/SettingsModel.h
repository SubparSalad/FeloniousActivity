// The rules of the settings screen and of what the settings change: defaults, choices,
// values that no longer fit, hold or press, captions, text size, hints, camera movement
// and volume. The design is in docs/demo/settings-and-accessibility.md, and the browser
// game's Tools/prototype/web/settings.js behaves the same way.
//
// Plain C++ so it can be tested without Unreal. The PC game fills FSetup from DT_Settings
// and DT_SettingOptions (the row types are in SettingsRows.h), starts FValues with Load,
// and keeps ForSettingsSave's part of it and FHintsSeen in its settings save, SG_Settings,
// never in the run's save.

#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace SettingsSim
{
	// These follow the enums of SettingsRows.h, in the same order.
	enum class ETab : std::uint8_t { Controls, Sound, Display, Captions, Count };
	inline constexpr const char* TabNames[] = { "Controls", "Sound", "Display", "Captions" };

	enum class EKind : std::uint8_t { Slider, Switch, Choice, ChoiceFromPC, Page, Count };
	inline constexpr const char* KindNames[] = { "Slider", "Switch", "Choice", "ChoiceFromPC", "Page" };

	enum class EUnit : std::uint8_t { None, Percent, Degrees, Times, Count };
	inline constexpr const char* UnitNames[] = { "None", "Percent", "Degrees", "Times" };

	enum class EStore : std::uint8_t { SettingsSave, GameUserSettings, KeyBindings, Count };
	inline constexpr const char* StoreNames[] = { "SettingsSave", "GameUserSettings", "KeyBindings" };

	enum class EVolume : std::uint8_t { Music, Background, Effects, Cues, Voices };

	/** One row of DT_Settings. */
	struct FSetting
	{
		std::string Name;
		int Version = 1;
		ETab Tab = ETab::Controls;
		EKind Kind = EKind::Slider;
		double Min = 0.0;
		double Max = 0.0;
		double Step = 0.0;
		std::string Default;
		EUnit Unit = EUnit::None;
		EStore Store = EStore::SettingsSave;
	};

	/** One row of DT_SettingOptions. */
	struct FOption
	{
		std::string Setting;
		std::string Value;
		int Version = 1;
	};

	/** Numbers the design page keeps as variables on the widgets. The PC game can hand in its own. */
	struct FTuning
	{
		double ReadBaseSeconds = 1.0;        // a caption of speech: this long,
		double ReadCharactersPerSecond = 15; // plus a second for every this many characters
		double SoundCaptionSeconds = 2.6;    // a caption of a sound, as in the browser game
		double ArmedSeconds = 3.0;           // how long "Again to seal" waits
		double KeepSettingsSeconds = 10.0;   // then a window change is undone
		int HintLearnedAfter = 3;            // "First time only": uses before a hint goes
		int SmallPixels = 20;                // text sizes at 100%, on a 1080p screen
		int BodyPixels = 24;
		int CaptionPixels = 28;
		int TitlePixels = 40;
	};

	struct FSetup
	{
		std::vector<FSetting> Settings; // in the table's order
		std::vector<FOption> Options;   // in the table's order
		int DemoVersion = 1;
		FTuning Tuning;
	};

	/** What the player has changed, by row name: {"TextSize", "130"}. A setting that isn't here has its default. */
	using FValues = std::map<std::string, std::string>;
	/** How often each hinted action has been done. */
	using FHintsSeen = std::map<std::string, int>;

	// --- The values ---

	const FSetting* Find(const FSetup& Setup, const std::string& Name);
	/** In the table, and not from a later demo version. */
	bool IsShown(const FSetup& Setup, const std::string& Name);
	/** A Choice's answers in this version, in the order they show. */
	std::vector<std::string> Choices(const FSetup& Setup, const std::string& Name);

	/**
	 * The value in force: the player's, when it still fits, or the table's. A slider's number
	 * is brought inside its ends and onto a step. Nothing is written, so a value from a later
	 * build stays in the save. "" for a setting the table doesn't have.
	 */
	std::string Get(const FSetup& Setup, const FValues& Values, const std::string& Name);
	double GetNumber(const FSetup& Setup, const FValues& Values, const std::string& Name);
	bool IsOn(const FSetup& Setup, const FValues& Values, const std::string& Name);

	/** False, and nothing changes, when this version has no such setting or the value doesn't fit it. */
	bool Set(const FSetup& Setup, FValues& Values, const std::string& Name, const std::string& Value);
	/** A slider's number as written: "90°", "75%", "1.0×". "" for anything that isn't a slider. */
	std::string NumberText(const FSetup& Setup, const FValues& Values, const std::string& Name);
	/** False for a row to grey out: Resolution while the window is Borderless. */
	bool IsEnabled(const FSetup& Setup, const FValues& Values, const std::string& Name);
	/** What goes into SG_Settings: not what Unreal or Enhanced Input save for themselves. */
	FValues ForSettingsSave(const FSetup& Setup, const FValues& Values);
	/**
	 * The values to start with: what SG_Settings held, and for the rows Unreal saves itself
	 * (window, resolution, frame limit and so on) what Get Game User Settings says is in use.
	 * Leave those out and the screen shows defaults the PC isn't running. On a first launch,
	 * apply the table's defaults to Game User Settings before asking it. A value the screen
	 * doesn't offer is brought onto a slider's step, or reads as the default.
	 */
	FValues Load(const FSetup& Setup, const FValues& Saved, const FValues& FromPc);

	// --- "Keep these settings?" ---

	/** A window or resolution change waiting to be kept. */
	struct FTrial
	{
		bool bActive = false;
		double UndoAt = 0.0;
		FValues Before; // the window settings the player had changed, as they were
	};

	// NowSeconds here and under "Hold to use" is real time, which runs on while the game is paused.

	/**
	 * What the settings screen calls: Set, and for the window and resolution, start or restart
	 * the countdown. False for a greyed out row.
	 */
	bool Change(const FSetup& Setup, FValues& Values, FTrial& Trial, const std::string& Name, const std::string& Value, double NowSeconds);
	/** One press of ‹ (Direction -1) or › (+1), through Change. A slider stops at its ends; a choice or switch goes round. */
	bool Nudge(const FSetup& Setup, FValues& Values, FTrial& Trial, const std::string& Name, int Direction, double NowSeconds);
	void Keep(FTrial& Trial);
	/** Puts the window back. Also for leaving the screen while the question is up. */
	void Undo(FValues& Values, FTrial& Trial);
	/** Call while the question is up. True when time ran out and the window was put back. */
	bool Tick(FValues& Values, FTrial& Trial, double NowSeconds);
	/** The Defaults button: forgets this tab's values, and on Display drops the question. */
	void ResetTab(const FSetup& Setup, FValues& Values, FTrial& Trial, ETab Tab);

	// --- Hold to use ---

	/** A long hold pours or trims. A safety hold is one you'd not want by accident: seal, sleep, count. */
	enum class EHoldKind : std::uint8_t { Long, Safety };
	enum class EHoldResult : std::uint8_t { Nothing, Started, Stopped, Armed, Confirmed };

	struct FHold
	{
		bool bUsing = false; // the PC keeps telling the server "still using it", and the server times it
		bool bArmed = false; // "Again to seal" is showing
		double ArmedUntil = 0.0;
		std::string Target;  // the thing being used or asked about
		EHoldKind Kind = EHoldKind::Long;
	};

	/**
	 * The use button went down on Target. Call once per press, not for a held key's repeats.
	 * A press on another thing starts afresh, so "Again to seal" can't confirm anything else.
	 * Whatever was being used before is over then: stop telling the server about it.
	 */
	EHoldResult Press(const FSetup& Setup, const FValues& Values, FHold& Hold, const std::string& Target, EHoldKind Kind, double NowSeconds);
	/** The use button came up. Does nothing with "Press on and off". */
	EHoldResult Release(const FSetup& Setup, const FValues& Values, FHold& Hold);
	/**
	 * Looked away, walked off, a screen came up, the game's window lost focus, or the server
	 * says it's done or refuses. A confirmed seal or sleep ends only this way, or by a press on another thing.
	 */
	EHoldResult LetGo(FHold& Hold);
	bool IsArmed(const FHold& Hold, double NowSeconds);

	// --- What the other settings change ---

	/** Speech always shows. Sounds only with Sound captions on. */
	bool ShowsCaption(const FSetup& Setup, const FValues& Values, bool bSpeech);
	/** How long a caption stays. The text is the line itself, without the speaker's name. */
	double CaptionSeconds(const FSetup& Setup, const FValues& Values, const std::string& Text, bool bSpeech);
	/** 0 to 1. */
	double CaptionBoxOpacity(const FSetup& Setup, const FValues& Values);

	enum class ETextRole : std::uint8_t { Small, Body, Caption, Title };
	/** The size WBP_Text draws, at 1080p. Above Normal, small text grows from the body size. */
	double TextPixels(const FSetup& Setup, const FValues& Values, ETextRole Role);

	/** The word on a thing you can use. The reason you can't use it, and a warning, always show. */
	bool ShowsHint(const FSetup& Setup, const FValues& Values, const FHintsSeen& Seen, const std::string& Action);
	void CountUse(const FSetup& Setup, FHintsSeen& Seen, const std::string& Action);

	/** 0 with Reduced camera movement: cut, don't glide. */
	double CameraBlendSeconds(const FSetup& Setup, const FValues& Values, double FullSeconds);
	bool AllowsSwayAndShake(const FSetup& Setup, const FValues& Values);

	/** 0 to 1: the "Everything" slider times the group's own. A slider from a later version counts as full. */
	double Volume(const FSetup& Setup, const FValues& Values, EVolume Group);
}
