// The rules of a day in the room that belong to no single model: what is in the jar on
// the first morning, when a bag has to wait for the product's name, the phone buzzing
// again, bedtime and passing out, and which two lines the day's summary says.
//
// The browser prototype (Tools/prototype/core/Game.cpp) had these first. They live here
// so the Unreal demo and the prototype run the same code and can't drift apart. The
// server calls them; a client never does.
//
// How a night goes, in the order the callers keep:
//   1. Bedtime (the player lies down, or PassesOut says so). TakePlantLine picks the
//      plant's line from the pot as it is now.
//   2. SleepUntil plays the hours to NextMorning. It stops early when the run ends.
//   3. Morning. If the plant died in the night, TakePlantLine is asked again. Then
//      MoneyLine picks the money's line from the day that ended at midnight, and
//      NextDay starts the day's notes afresh.
//
// The summary's words are in DT_Barks: Situation gives the table's Situation, and the
// caller picks one of its rows (FixedRow names the row where the rule is which row).
// The check of a typed name is NameSim's (Naming/ProductName.h); here is only when one
// is asked for.
//
// Everything here is plain C++, so the tests run without Unreal. Nothing here is random.

#pragma once

#include "Economy/EconomyModel.h"
#include "Growing/PlantModel.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Set where Unreal's linker needs a function by name; the plain C++ tests have no need of it.
#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace DaySim
{
	using FMinute = EconomySim::FMinute;

	// ---- The jar in the closet on the first morning

	// How the plant behind the jar was grown: given a pour of this share of the pot whenever
	// it came within this much of thirsty, under a lamp at its best distance, and trimmed
	// with the rules' DefaultTrimQuality. They came from the prototype's code as they were.
	// They do move the jar's quality, so their place is DT_GameRules, with the next change
	// to that table. Where plants eat (FeedUseMultiplier above 0), it also got a capful of
	// food whenever the soil held less than FeedComfortMin.
	inline constexpr float JarWaterMargin = 0.05f;
	inline constexpr float JarPourShare = 0.8f;
	inline constexpr int JarGrowDaysMax = 60; // a strain that isn't ripe by then gives no jar
	inline constexpr int JarDryDaysMax = 90;  // nor do wet-cut buds still damp after these (biological days)

	// The whole harvest of a careful grower: this strain, kept as above, cut the hour it is ripe
	// or this many hours later, and trimmed this well. A strain that waits for long nights
	// gets them once it has grown for its VegDays, and nobody breaks one. False, with OutBatch
	// untouched, when the strain never ripens or can't be cut.
	bool CarefulHarvest(const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, float TrimQuality,
		PlantSim::FBatch& OutBatch, int HoursRipe = 0);

	// Leaves a harvest hanging until it is dry, looked at every biological hour, as a careful grower
	// would. False when buds never dry by these rules.
	bool HangUntilDry(PlantSim::FBatch& Batch, const PlantSim::FRules& Rules);

	// The buds a careful grower would have cut from this strain, scaled to Grams as they
	// weigh on the scale (DT_GameRules' FrontedProductGrams). Same strain and same rules as
	// the player's own plant, so they sell the same. Where the rules cut buds wet, they were
	// hung at drying speed 1, taken down once dry and jarred. False, with OutBatch untouched,
	// when the strain never ripens or can't be cut, or its buds never dry. Grams below 0
	// count as 0.
	bool StartingJar(const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, float Grams,
		PlantSim::FBatch& OutBatch);

	// ---- The name on the label

	// A strain that already exists sells under its own name. The player only names what
	// they bred themselves.

	// True when sealing this bag has to wait for the player to type a name: its buds are
	// from a cross they bred, and that has no name yet. The name then goes on every bag of
	// it, so it is asked once.
	bool WaitsForName(const std::string& GivenName, bool bOwnCross);

	// What a bag is called: the jar's name for the jar's buds. For a harvest, the name the
	// player gave it, or the strain's own while there is none.
	const std::string& NameOnBag(const std::string& GivenName, const std::string& StrainName, const std::string& JarName, bool bFromStartingJar);

	// What the player is known to sell: the jar until their first harvest, that harvest from then on.
	const std::string& NameOnSale(const std::string& GivenName, const std::string& StrainName, const std::string& JarName, bool bHarvested);

	// ---- The phone buzzing again

	// DT_GameRules' PhoneRebuzzTimes and PhoneRebuzzGameMinutes.
	struct FPhoneRules
	{
		int RebuzzTimes = 0;       // how often it buzzes again while nobody looks
		FMinute RebuzzMinutes = 0; // game minutes between two buzzes
	};

	// Saved whole with the day's notes (Saving/DaySaveSections.h), so a loaded game buzzes on
	// as it would have. A save that keeps only the light, like the browser prototype's, calls
	// WokeUp after a load instead, so whoever comes back hears about the text that waits.
	struct FPhone
	{
		bool bLit = false;    // there is a text nobody has looked at
		int BuzzesLeft = 0;   // how many more times it buzzes by itself
		FMinute NextBuzz = 0; // when the next of those is due
	};

	// A text arrived. The phone lights up; true when it also buzzes now, which it doesn't
	// while the player sleeps.
	bool TextArrived(FPhone& Phone, const FPhoneRules& Rules, FMinute Now, bool bAsleep);

	// The player woke up, or a save was opened. True when the phone buzzes: a text is waiting.
	bool WokeUp(FPhone& Phone, const FPhoneRules& Rules, FMinute Now);

	// Call once a game minute while the player is awake. True when the phone buzzes again.
	bool BuzzesAgain(FPhone& Phone, const FPhoneRules& Rules, FMinute Now);

	// The player picked the phone up: it goes dark and stays quiet.
	void PickedUp(FPhone& Phone);

	// The player read a thread. The phone stays lit only while UnreadLeft texts wait in others.
	void ThreadRead(FPhone& Phone, int UnreadLeft);

	// ---- Bedtime, the night and passing out

	// The hours of the day. WakeUpHour and NightStartHour are the selling rules' own;
	// PassOutHour is DT_GameRules', and is an hour after midnight.
	struct FHours
	{
		int WakeUpHour = 0;
		int NightStartHour = 0;
		int PassOutHour = 0;
	};

	FELONIOUSSIM_API FHours HoursOf(const EconomySim::FRules& Selling, int PassOutHour);

	// Dark outside the door: from NightStartHour until the wake-up hour. The mattress
	// offers "sleep" at night and "sleep until morning" by day.
	FELONIOUSSIM_API bool IsNight(FMinute Now, const FHours& Hours);

	// The minute a player who woke on WokeDay falls asleep where they stand: PassOutHour
	// of the night that follows that day.
	FELONIOUSSIM_API FMinute PassOutMinute(int WokeDay, const FHours& Hours);
	FELONIOUSSIM_API bool PassesOut(FMinute Now, int WokeDay, const FHours& Hours);

	// The morning a sleep that starts now ends in: today's wake-up hour before it, tomorrow's after.
	FELONIOUSSIM_API FMinute NextMorning(FMinute Now, const FHours& Hours);

	// Plays the night from Now to Morning, a whole hour at a time and then the rest.
	// AdvanceTo(Minute) moves the selling side, the texts and the door to that minute, and
	// returns false when the run ended on the way (evicted). HourPassed() is the plant's
	// hour, called at each whole hour reached. Returns false when the run ended.
	template <typename AdvanceType, typename HourType>
	bool SleepUntil(FMinute Now, FMinute Morning, AdvanceType&& AdvanceTo, HourType&& HourPassed)
	{
		while (Now < Morning)
		{
			Now = std::min(Morning, (Now / EconomySim::MinutesPerHour + 1) * EconomySim::MinutesPerHour);
			if (!AdvanceTo(Now))
			{
				return false;
			}
			if (Now % EconomySim::MinutesPerHour == 0)
			{
				HourPassed();
			}
		}
		return true;
	}

	// ---- The closet: its door, the room's light and the lamp's dial

	// DT_GameRules' SunriseHour and SunsetHour: the window is light from the one to the other.
	struct FWindow
	{
		int SunriseHour = 0;
		int SunsetHour = 0;
	};

	bool IsDaylight(FMinute Now, const FWindow& Window);

	// What decides the plant's light. Lit means lit: there is no stopwatch and no brightness,
	// so a slow hand and a quick one are judged the same. A shut door keeps the room's light
	// out, and an open door onto a dark room lets nothing in. Saved, all of it.
	struct FCloset
	{
		bool bDoorOpen = false;
		bool bSwitchOn = true;     // the room's own light
		bool bLitThisHour = false; // the room's light got in at some moment since the last whole hour

		// The lamp's dial: the hour it comes on and the hour it goes off. The same hour twice
		// is always on, which is how a lamp without a timer burns.
		int LampOnHour = 0;
		int LampOffHour = 0;
	};

	// Whether the dial has the lamp on during this hour of the day.
	bool DialHasLampOn(const FCloset& Closet, int Hour);

	// Turns the dial. False, and nothing changes, for hours no clock has. If the lamp burns before
	// or after the turn, the hour that is passing had light in it: the dial is no free torch. Call
	// it when the hand lets go, not for every hour the hand passes.
	bool TurnDial(FCloset& Closet, int OnHour, int OffHour, FMinute Now);

	// Opens or shuts the closet, or flicks the room's switch. Use these and never the two
	// flags, so that a look of a few seconds is noticed.
	void SetClosetDoor(FCloset& Closet, bool bOpen, FMinute Now, const FWindow& Window);
	void SetRoomSwitch(FCloset& Closet, bool bOn, FMinute Now, const FWindow& Window);

	// The plant's light during the hour that just ended.
	struct FClosetHour
	{
		bool bLampOn = false;    // by the dial as it stands
		bool bRoomLight = false; // light got in at some moment, or the lamp burned for a part of the hour (FSurroundings::bRoomLight)
	};

	// Call at each whole hour, asleep or awake, before the plant's hour and before any hand moves
	// the door, the switch or the dial at that same minute. Starts the next hour, which is lit
	// from its first minute while the light still gets in.
	FClosetHour TakeHour(FCloset& Closet, FMinute Now, const FWindow& Window);

	// ---- The second seed packet

	// A packet that is left on the door handle later in the run, from DT_GameRules (SecondStrain
	// and the columns after it). No strain or no seeds: this preset has none.
	struct FSecondPacket
	{
		std::string Strain; // DT_Seeds row name
		int SeedCount = 0;
		int Day = 0;
		int Hour = 0;
		std::string Gear; // DT_Equipment row name of what comes with it; empty for nothing
	};

	// Whether the packet has been left at the door by now, taken in or not.
	bool SecondPacketIsHere(const FSecondPacket& Packet, FMinute Now);

	// Puts the packet's seeds and its gear with the player's things (SaveSim::FSuppliesSave's
	// Seeds and Items) and says true, once in a run: a strain already on the seed list, if only
	// with 0 left, has come. So ask at any time after the clock moved, also after a night slept
	// through or a save from before this preset had a packet. Until this has said true, nothing
	// else may put the strain on the list, not even with 0 by reading Seeds[Strain]: the packet
	// would count as come, and its gear with it.
	bool TakeSecondPacket(const FSecondPacket& Packet, FMinute Now, std::map<std::string, std::int32_t>& Seeds,
		std::map<std::string, std::int32_t>& Items);

	// ---- The day so far, as the summary needs it

	// What happened since the last summary. Saved, all of it (Saving/DaySaveSections.h).
	struct FDay
	{
		int WokeDay = 1;
		float TipBurnBefore = 0.f;   // the plant's tip burn at the last summary
		float LegginessBefore = 0.f; // and its legginess
		bool bWokeSoaked = false;    // the roots were too wet in the morning already
		bool bWatered = false;
		bool bPlantDied = false;
		bool bShorted = false;       // a customer said a bag was light
		bool bRentPaid = false;
	};

	// The notes a run starts with, and the ones for a save from before they were kept:
	// awake since the day it is, and nothing has happened yet.
	FELONIOUSSIM_API FDay FirstDay(FMinute Now);

	// The pot as the summary looks at it. Plant is whatever is, or last was, in it.
	struct FPot
	{
		bool bPlanted = false;
		PlantSim::FPlant Plant;
		float LampCm = 0.f; // the lamp's height above the soil
		int SeedsLeft = 0;
	};

	// The roots sit in more water than the plant likes.
	FELONIOUSSIM_API bool RootsSoaked(const FPot& Pot, const PlantSim::FRules& Rules);

	// Notes for the day, to call when these happen.
	FELONIOUSSIM_API void SeedPlanted(FDay& Today);                           // a new plant has nothing to compare with
	FELONIOUSSIM_API void Watered(FDay& Today);
	FELONIOUSSIM_API void PlantHourPassed(FDay& Today, std::uint32_t Events); // what AdvanceGameHour returned
	FELONIOUSSIM_API void Heard(FDay& Today, const EconomySim::FEvent& Event); // every event of the selling side

	// ---- The summary's two lines

	// The plant's line, most urgent first. Each is a Situation of DT_Barks.
	enum class EPlantLine : std::uint8_t
	{
		None,           // nothing to say: the plant is fine, or the pot is empty and so is the seed bag
		PlantDied,      // it died since the last summary
		NothingPlanted, // an empty pot, or a dead plant already mourned, and a seed to plant
		PlantReady,     // ripe: cut it
		PlantPastBest,  // overripe: cut it now
		Burned,         // more tip burn than at the last summary
		FeedBurned,     // the same, from too much food, where that line is in play (see PlantLine)
		Soggy,          // watered today although the roots were soaked in the morning, and still are
		Thirsty,
		Stretching,     // leggier than at the last summary, with the lamp too far away
	};

	// The money's line, most urgent first.
	enum class EMoneyLine : std::uint8_t
	{
		None,                // no sales and no plant to talk about
		PassedOut,
		RentTomorrowCovered, // rent is due tomorrow and the jar holds it
		RentTomorrow,        // rent is due tomorrow and the jar doesn't
		RentPaid,
		Shorted,
		GoodDay,             // bags sold (on day one only when there is no plant to talk about)
		MixedDay,            // in GoodDay's place when a customer was lost too
		FirstDay,
		NoSales,
	};

	inline constexpr const char* SummarySpeaker = "Narrator";

	// DT_Barks' Situation for a line, such as Summary_Thirsty. Empty for None.
	FELONIOUSSIM_API const char* Situation(EPlantLine Line);
	FELONIOUSSIM_API const char* Situation(EMoneyLine Line);

	// The one row a line has to be, or nullptr when any row of its Situation will do. An
	// empty pot has its own words on day one and others from day two on.
	FELONIOUSSIM_API const char* FixedRow(EPlantLine Line, int WokeDay);

	// True when the plant's line is about no plant at all: an empty pot or a dead one.
	FELONIOUSSIM_API bool NoPlant(const FPot& Pot);

	// The plant's line right now. Changes nothing, so a debug line can show it at any time.
	// bFeedBurnLine says DT_Barks' Summary_Trouble_FeedBurn row is in play under the preset
	// (PresetRows::InPlay); then tips burnt by food say FeedBurned. Without it every burn is
	// Burned, which blames the lamp. Food is the cause while the soil is still too rich and
	// burns at least as hard as the lamp; a burn that is over by bedtime reads as the lamp's.
	EPlantLine PlantLine(const FDay& Today, const FPot& Pot, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules,
		const PlantSim::FLamp& Lamp, bool bFeedBurnLine = false);

	// The same, for the summary: from here on, whatever happens to the plant belongs to
	// the next summary. A death is told once, and burn and stretch are measured from now.
	FELONIOUSSIM_API EPlantLine TakePlantLine(FDay& Today, const FPot& Pot, const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules,
		const PlantSim::FLamp& Lamp, bool bFeedBurnLine = false);

	// TakePlantLine for a closet of several pots (docs/proposals/lamps-and-gear.md). There is one
	// line in the morning, about whichever plant needs the player most: a dying one before a ripe
	// one, any plant before an empty pot, and the earlier pot when two need the same. OutPot is that
	// pot. What is noted for next time, tip burn and stretch, is the worst of them all, so with one
	// pot it is TakePlantLine exactly.
	EPlantLine TakeClosetLine(FDay& Today, const std::vector<FPot>& Pots, const std::vector<PlantSim::FStrain>& Strains, const PlantSim::FRules& Rules,
		const PlantSim::FLamp& Lamp, bool bFeedBurnLine, std::size_t& OutPot);

	// The money's line, in the morning: Economy.Yesterday is the day the player slept
	// through the end of. bNoPlant is NoPlant as it was at bedtime.
	FELONIOUSSIM_API EMoneyLine MoneyLine(const FDay& Today, bool bPassedOut, bool bNoPlant, const EconomySim::FEconomy& Economy,
		const EconomySim::FSetup& Setup);

	// The notes for the day that starts now. What the plant's line compares with carries
	// over, and so does a death in the night that no summary has told yet.
	FELONIOUSSIM_API FDay NextDay(const FDay& Today, int WokeDay, bool bRootsSoaked);

	// ---- For the debug room

	// The day's lines for "fa.Look" (docs/guides/debug-room.md): the hour and when the
	// player passes out, the phone, and the plant line a summary would say right now.
	std::vector<std::string> LookLines(const FDay& Today, const FPhone& Phone, const FPot& Pot, FMinute Now, const FHours& Hours,
		const PlantSim::FStrain& Strain, const PlantSim::FRules& Rules, const PlantSim::FLamp& Lamp, bool bFeedBurnLine = false);
}
