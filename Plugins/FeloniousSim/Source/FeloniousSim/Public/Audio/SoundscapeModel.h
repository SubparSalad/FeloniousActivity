// What plays when: the background sounds, the music, the one-off noises of the building, and
// the captions for sounds that tell the player something.
//
// The rows are DT_Soundscape, and the design is docs/audio/README.md. The game gives this the
// moment (the hour, the weather, the tension step and what is open) about once a second, and
// tells it when something happens. Back comes how loud each running sound should be and which
// one-off sounds to play now. After telling it that something happened, call Step at once, so
// that what has to stop doesn't wait for the next second. It plays nothing itself and saves nothing: sound is only a look,
// so each PC runs its own.
//
// Sounds of your own hands (snips, pours, cash) aren't here: whoever does the thing plays them.
// Music and background drop under a knock or a buzz with an Unreal sound mix, not here.
//
// Plain C++ without any Unreal types. Tested in Tests/SoundscapeModelTests.cpp.

#pragma once

#include "Crafting/CraftModel.h" // CraftSim::FRandom

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace AudioSim
{
	enum class EKind : std::uint8_t
	{
		Loop, // plays for as long as it fits
		Spot, // plays once at random gaps while it fits
		Cue   // plays once when its event happens
	};

	enum class EWeather : std::uint8_t
	{
		Any, // only a row says this
		Dry,
		Rain,
		Storm
	};

	// The volume slider a sound listens to, in EVolumeSlider's order (UI/SettingsRows.h).
	enum class EGroup : std::uint8_t
	{
		Music,
		Background,
		Effects,
		Cues,
		Voices
	};

	// One row of DT_Soundscape. FSoundscapeRow (Audio/SoundscapeRow.h) says what each value is.
	struct FSound
	{
		std::string Name;
		int Version = 1;
		EKind Kind = EKind::Loop;
		EGroup Group = EGroup::Background;
		std::string Asset;   // the sound wave or MetaSound
		int Takes = 1;
		std::string Place;   // an actor tag, or Room
		float FromHour = 0.f;
		float ToHour = 24.f;
		EWeather Weather = EWeather::Any;
		int MinTension = 0;
		int MaxTension = 3;
		std::string StartsOn; // empty for none
		std::string HushedBy; // empty for none
		float HushSeconds = 0.f;
		float MinGapSeconds = 0.f;
		float MaxGapSeconds = 0.f;
		float FadeSeconds = 0.f;
		float Volume = 1.f;
		bool bNeedsPower = false;
		bool bUpClose = false; // fades as you walk away, like a thing in your hands. The rest is heard from anywhere in the room
	};

	// DT_SoundRules, and KnockHideSeconds from DT_HeatRules.
	struct FRules
	{
		float LampHumOpenTimes = 0.f;        // the lamp hum while the closet is open
		float HallwayOpenTimes = 0.f;        // the hall while the front door is open or on the chain
		float HushFadeSeconds = 0.f;         // how fast a sound stops when something hushes it, or a card stops the game
		float PoliceRadioDelaySeconds = 0.f; // the radio behind the door, after the police knock
		float KnockLouderAfterSeconds = 0.f; // when the police knock harder
		float KnockLastSeconds = 0.f;        // the last stretch, when they pound
		float CaptionSeconds = 0.f;          // how long a sound's caption stays at normal caption time
		float CaptionLines = 0.f;            // how many captions at once, a whole number
		float DuckTo = 0.f;                    // how loud music and background are while a phone buzzes or somebody knocks, against how loud they were
		float DuckInSeconds = 0.f;             // real seconds they take to drop
		float DuckOutSeconds = 0.f;            // real seconds they take to come back
		float BackgroundNearCm = 0.f;          // within this many centimeters a sound of the building is at its full volume
		float BackgroundFadeCm = 0.f;          // over this many centimeters more it fades to nothing
		float HandNearCm = 0.f;                // within this many centimeters a sound of somebody's hands is at its full volume
		float HandFadeCm = 0.f;                // over this many centimeters more it fades to nothing
		float KnockHideSeconds = 0.f;        // from DT_HeatRules
	};

	// One row of DT_SoundCaptions.
	struct FCaption
	{
		std::string Name;
		int Version = 1;
		std::string Caption;
		std::string Asset;
	};

	struct FSetup
	{
		FRules Rules;
		std::vector<FSound> Sounds;     // every row of the table
		std::vector<FCaption> Captions; // every row of the table
		int DemoVersion = 1;            // rows above this never play
	};

	// How things stand right now.
	struct FMoment
	{
		float Hour = 12.f;              // the game clock, 0 to 24
		EWeather Weather = EWeather::Dry;
		int Tension = 0;                // 0 to 3, from signs the player was shown
		bool bQuiet = false;            // a card, the day's summary, the title or a pause
		bool bClosetOpen = false;
		bool bFrontDoorOpen = false;    // or on the chain
		bool bFanOn = false;            // the closet fan
		bool bCallerAtDoor = false;     // no one-off noises, so nothing talks through them
	};

	// What a looping sound should do. Volume 0 means silent. Get there over FadeSeconds. Every Step
	// says it again, so start a fade only when Volume differs from the last one you were given.
	// A spot of music (a whole piece, started by an FPlay) is listed too: 0 means stop it if it
	// is still playing. It never means start it.
	struct FLoopState
	{
		int Sound = 0; // index into FSetup::Sounds
		float Volume = 0.f;
		float FadeSeconds = 0.f;
	};

	// A sound to play once.
	struct FPlay
	{
		int Sound = 0; // index into FSetup::Sounds
		int Take = 1;  // 1 to the row's Takes
		float Volume = 0.f;
		float DelaySeconds = 0.f;
	};

	// The events this model knows by name. The others are only compared with the table's words.
	inline constexpr const char* PowerOutageEvent = "Power.Outage";
	inline constexpr const char* PowerRestoredEvent = "Power.Restored"; // ends the outage
	inline constexpr const char* PoliceKnockEvent = "Heat.Knock.Police";

	// Whether Hour is inside From to To. A To below From runs past midnight.
	bool InHours(float Hour, float From, float To);

	// Whether Event is Name itself or something under it: Heat.Noticed covers Heat.Noticed.SmellLeak.
	bool IsUnder(std::string_view Event, std::string_view Name);

	// The knock a customer is heard by: their own, or the plain one. Null when this version has neither.
	const FCaption* KnockFor(const FSetup& Setup, std::string_view Customer);

	// The police knock changes while you hide. Null before it and once the door opens.
	const FCaption* PoliceKnockAt(const FSetup& Setup, float SecondsSinceKnock);

	const FCaption* FindCaption(const FSetup& Setup, std::string_view Name);

	// The sound captions on screen. Speech has its own, which always shows.
	class FCaptionStack
	{
	public:
		// TimeTimes is the Caption time setting: 1 for normal, 1.5 for longer. False when nothing
		// new shows: captions are off, or the same words are still up.
		bool Show(const FSetup& Setup, const FCaption& Caption, bool bSoundCaptionsOn, float TimeTimes, double Now);

		// What is on screen now, oldest first.
		std::vector<std::string> Lines(double Now);

		void Clear() { Shown.clear(); }

	private:
		struct FLine
		{
			std::string Text;
			double Until = 0.0;
		};
		std::vector<FLine> Shown;
	};

	// One PC's soundscape. Now is real seconds and only goes forward.
	class FSoundscape
	{
	public:
		FSoundscape(FSetup InSetup, std::uint32_t Seed);

		// About once a second. OutLoops gets every looping row and every spot of music of this
		// version, silent ones too.
		// OutPlays gets the one-off noises that are due.
		void Step(const FMoment& Moment, double Now, std::vector<FLoopState>& OutLoops, std::vector<FPlay>& OutPlays);

		// Something happened: cues for it play, and whatever it hushes falls silent.
		void Happened(std::string_view Event, const FMoment& Moment, double Now, std::vector<FPlay>& OutPlays);

		// Something started and stays on until Ended: a radio station. One station plays at a time.
		// Power.Outage and Power.Restored may simply be passed to Happened. After the police knock,
		// call Ended(PoliceKnockEvent) when the door opens, not when the player calls through it:
		// the music comes back at once.
		void Began(std::string_view Event, const FMoment& Moment, double Now, std::vector<FPlay>& OutPlays);
		void Ended(std::string_view Event);

		// Turns one row up or down on top of the table, such as the lamp hum swelling to lead a
		// player to the closet. 1 puts it back.
		void Scale(std::string_view Row, float Times);

		const FSetup& Setup() const { return Data; }

	private:
		struct FRow
		{
			double HushedUntil = 0.0;
			double NextAt = -1.0; // spots: when the next one is due, below 0 before the first Step
			int LastTake = 0;
			float Times = 1.f;
		};

		bool IsOn(std::string_view Event) const;
		bool Fits(const FSound& Sound, const FMoment& Moment) const;
		bool Allowed(const FSound& Sound, const FMoment& Moment) const; // Fits, at any hour
		float Level(int Index, const FMoment& Moment) const;
		int PickTake(int Index);

		FSetup Data;
		std::vector<FRow> Rows;
		std::vector<std::string> On; // events that began and haven't ended
		double MusicQuietUntil = 0.0;
		CraftSim::FRandom Random;
	};
}
