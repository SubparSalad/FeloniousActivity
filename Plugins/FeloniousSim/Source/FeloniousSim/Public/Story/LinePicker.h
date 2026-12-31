// Which line somebody says for a moment, from DT_Barks (Data/Story), in plain C++. The writing
// rules are in Data/Story/README.md, "How single lines play", and the browser game's picker is
// FGame::PickBark (Tools/prototype/core/Game.cpp).
//
// The game describes a moment (who speaks, about what, how they feel about you, and the numbers
// that are true right now) and gets back one row and the values for its {Tokens}. It never gets
// a row with a token it has no value for, so braces can't reach the screen. The words are not
// put into the line here: Unreal's Format Text does that, so that translations work
// (docs/translation/README.md, "Filling in the words"). The values are the ones the phone's log
// keeps (Phone/PhoneLog.h), so a text can be stored as its row and raw values.
//
// What regulars tell you about themselves (Personal and PersonalRare_ rows) is said once each in
// the table's order, by OpenUp. Not picked here: Quiet_ and Sharing_ rows, and the scripted
// conversations in DT_StoryScenes (Story/ScenePlayer.h). The day summary's
// "nothing planted" line is one fixed row a day (DaySim::FixedRow): ask that first. No fact
// fills {HarvestGrams} yet.
//
// Nothing here is random: the caller rolls the dice and hands in the roll. The book remembers
// each moment's last row so that it isn't said twice in a row. That memory isn't saved, so the
// first line after loading may be the last one before it. No Unreal headers.

#pragma once

#include "Economy/RegularsModel.h"
#include "Phone/PhoneLog.h"
#include "Story/StoryState.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#ifndef FELONIOUSSIM_API
#define FELONIOUSSIM_API
#endif

namespace StorySim
{
	using EconomySim::ETrustLevel;
	using EconomySim::FCents;
	using EconomySim::FMinute;
	using PhoneSim::EValueKind;
	using PhoneSim::FValue;

	// One row of DT_Barks.
	struct FLine
	{
		std::string Row;       // the row's name, such as Lenny_Order_01
		std::string Speaker;   // DT_Characters row
		std::string Situation; // what is going on, such as Order
		std::string Channel;   // Text, Door, Note and so on
		std::string Text;      // the English words, with {Tokens}
		int Version = 1;       // demo version that adds it
		std::string Slice;     // or the slice that brings it in early
	};

	// The numbers and names that are true at a moment. Leave a fact unset when there is none:
	// lines that need it are then not picked.
	struct FFacts
	{
		std::optional<std::string> Package;     // DT_PackageSizes row: {Amount} and {BagWeight}
		std::optional<FMinute> Visit;           // {Time}
		std::optional<FMinute> WindowStart;     // {WindowStart}
		std::optional<FMinute> WindowEnd;       // {WindowEnd}
		std::optional<int> Day;                 // {OnDay}
		std::optional<int> RentDay;             // {RentDay}, the day's number
		std::optional<FCents> Offer;            // {OfferPrice}
		std::optional<FCents> Middle;           // {MiddlePrice}
		std::optional<FCents> Price;            // {Price}
		std::optional<FCents> Rent;             // {Rent}
		std::optional<FCents> PerGram;          // {PerGram}
		std::optional<float> Grams;             // {Weight}
		std::optional<float> RememberedGrams;   // {MemoryWeight}
		std::optional<int> RememberedMinutes;   // {MemoryMinutes}
		std::optional<std::string> ProductName; // {ProductName}, as the player typed it
	};

	// One value for each token those facts can fill. A token that isn't here, such as {Debt},
	// can be added to the moment's Values by the system that knows it.
	std::vector<FValue> ValuesOf(const FFacts& Facts);

	struct FMoment
	{
		std::string Speaker;
		std::string Situation;                    // the plain one, without _Wary, _Loyal, _Again or _First
		std::string Channel;                      // empty for any channel
		ETrustLevel Feeling = ETrustLevel::None;  // wary or loyal lines come first, where they have some
		bool bBeenBefore = false;                 // they've been before: _Again lines join the others
		bool bFirstTime = false;                  // the first time this comes up: a _First line says it plainly
		std::vector<FValue> Values;               // usually ValuesOf(facts)
	};

	// What to say. Row is empty when nobody has a line for the moment.
	struct FSaid
	{
		std::string Row;
		std::vector<FValue> Values; // one for each token the line uses, in the order they first come up
	};

	// One {Token} where it stands in a line.
	struct FSlot
	{
		std::string Token;
		bool bCapital = false; // its value starts a sentence and takes a capital: "A quarter". Never for what the player typed
	};

	// Every token of a line, in order, including one that comes up twice.
	FELONIOUSSIM_API std::vector<FSlot> SlotsOf(std::string_view Line);

	// The capital letter rule (docs/translation/README.md): a value that starts a sentence gets a
	// capital, unless a sentence in the line starts with a small letter, or the line's own words
	// have no capitals at all. Plain A to Z only, as Tools/check-text.py reads it.
	bool TakesCapital(std::string_view Line);

	// A sale at the door, when a regular may say something about themselves.
	struct FOpening
	{
		std::string Speaker;
		int Day = 1;               // the in-game day, as EconomySim::DayOf counts it
		bool bFirstVisit = false;  // never on a first visit
		bool bLightBag = false;    // nor with a light bag
		// The moments a PersonalRare_ row waits for, each true when it is one right now.
		bool bRentDay = false;       // rent is due or overdue, or was taken at the midnight that started today
		bool bLateNight = false;     // from 9 PM to when you wake
		bool bRecordPlaying = false; // the record next door, 6 to 10 PM
		bool bOwnHarvest = false;    // the bag they just bought is your own harvest
	};

	class FLineBook
	{
	public:
		FLineBook() = default;

		// Keeps the rows the preset plays: DT_GameRules' DemoVersion and Slices.
		FLineBook(const std::vector<FLine>& All, int DemoVersion, std::string_view Slices);

		// Every row that could be said now, in the table's order.
		std::vector<const FLine*> Candidates(const FMoment& Moment) const;

		// Picks one and remembers it, so the same moment's next line is another one, where
		// there is another. Roll is one number from 0 up to (not including) 1. Ask for a moment the
		// same way each time, with its channel or without: the two are remembered apart.
		FELONIOUSSIM_API FSaid Say(const FMoment& Moment, double Roll);

		// The next thing they tell about themselves, after a sale at the door. Writes it down in
		// Story, so it is said once a run, and one a day over everybody. Null when they keep quiet.
		// A PersonalRare_ row waits for its moment and can come once the steps above it are told.
		const FLine* OpenUp(FStoryState& Story, const FOpening& Opening) const;

		// A new run: nothing has been said yet.
		void Forget() { LastRow.clear(); }

		// The row by name, or null. For the words of a text the log kept.
		const FLine* Find(std::string_view Row) const;

	private:
		std::vector<FLine> Lines;
		std::map<std::string, std::string> LastRow;
	};
}
