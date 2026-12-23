// The name a player gives their product, checked on the server before it goes on a
// label (version one, feature 10). The player types it once, the server runs Check, and
// only the server's copy counts.
//
// A name is refused when it is empty, longer than the limit, holds a character the
// label's handwriting can't draw, or is on the list of names nobody may take: real
// brands, and the stash jar's own name (Data/Core/DT_RefusedNames.csv).
//
// The list is compared by Key, never by the text as typed. A key has no capitals, no
// accents, no spaces, no hyphens and no apostrophes, so "Plumber's Choice",
// "plumbers choice" and "PLUMBERS-CHOICE" are one name. A row matches either the
// Whole name, or whole words anywhere inside it (Contains): "Red Bull Gold" has the
// words of "Red Bull" in it, and "Red Bullet" and "Sacred Bull" don't. ValidateList
// refuses a list that would turn away ordinary words by accident.
//
// What it doesn't try to stop: a digit in place of a letter, or a brand with a word
// stuck to it without a space. It keeps honest names honest; it isn't a filter for a
// public server.
//
// Everything here is plain C++ and reads text as UTF-8, so the tests run without
// Unreal. Nothing here keeps or logs what was typed.

#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace NameSim
{
	// How a refused name is compared with what the player typed.
	enum class EMatch : std::uint8_t
	{
		Whole,    // the whole name, such as a brand that is also an everyday word
		Contains, // as whole words anywhere in the name, for a made-up word nobody types by accident
	};

	// One row of DT_RefusedNames.
	struct FRefused
	{
		std::string RowName; // such as Brand_Example
		std::string Words;   // the name as the table has it
		EMatch Match = EMatch::Whole;
		std::string Key;     // Key(Words), filled in by MakeList
	};

	// The whole table, ready to compare.
	struct FRefusedList
	{
		std::vector<FRefused> Rows;
	};

	// What the server says about a typed name. The screen shows a different line for each.
	enum class EVerdict : std::uint8_t
	{
		Accepted,
		Empty,        // no letter and no digit in it
		TooLong,      // more characters than the limit
		BadCharacter, // something other than a letter, a digit, a space, a hyphen or an apostrophe
		Refused,      // on the list: the narrator's NameRefused line
	};

	struct FChecked
	{
		EVerdict Verdict = EVerdict::Empty;
		// The name to keep when it is Accepted: tidied, with a straight apostrophe.
		std::string Name;
		// The place in the list of the row that refused it, or -1.
		int RefusedBy = -1;
	};

	// The fewest letters and digits a Contains row may have. Shorter ones sit inside
	// ordinary words.
	inline constexpr int ContainsKeyMin = 6;

	// The name as the player meant it: no spaces at the ends, one space where several were
	// typed, and a straight apostrophe where a phone typed a curly one.
	std::string Tidy(std::string_view Typed);

	// How many characters a UTF-8 text has, as a player counts them.
	int Characters(std::string_view Utf8);

	// True when every character can go on a label: A to Z, the accented letters from À to
	// ž, digits, spaces, hyphens and apostrophes. Text that isn't UTF-8 is never allowed.
	bool AllowedCharacters(std::string_view Utf8);

	// What two names are compared by: small letters without their accents, and digits.
	// Spaces, hyphens, apostrophes and anything else are left out.
	std::string Key(std::string_view Utf8);

	// Fills in every row's Key.
	FRefusedList MakeList(std::vector<FRefused> Rows);

	// Calls Report(row name, what's wrong) for every row that would refuse nothing, the same
	// thing as another row, or far too much. Returns true when there was nothing to report.
	template <typename ReportType>
	bool ValidateList(const FRefusedList& List, ReportType&& Report);

	// True when this one row refuses the name. A Contains row has to start where a word
	// of the name starts and end where one ends; spaces and hyphens part the words.
	bool Refuses(const FRefused& Row, std::string_view Name);

	// The row that refuses this name, or -1. The name doesn't have to be tidied first.
	int RefusedBy(std::string_view Name, const FRefusedList& List);

	// The server's whole check, in the order the verdicts are listed. MaxCharacters is
	// the length limit, which the caller reads from the game rules; below 1 it refuses every
	// name as TooLong. The length is counted after tidying.
	FChecked Check(std::string_view Typed, const FRefusedList& List, int MaxCharacters);

	template <typename ReportType>
	bool ValidateList(const FRefusedList& List, ReportType&& Report)
	{
		bool bGood = true;
		// A row that is reported refuses nothing, so it can't make a later row a repeat.
		std::vector<bool> Reported(List.Rows.size(), false);
		for (std::size_t Index = 0; Index < List.Rows.size(); ++Index)
		{
			const FRefused& Row = List.Rows[Index];
			const auto Say = [&](const char* Problem)
			{
				Report(Row.RowName.c_str(), Problem);
				Reported[Index] = true;
				bGood = false;
			};
			if (Row.Key.empty())
			{
				Say("has no letters or digits, so it would refuse nothing");
				continue;
			}
			if (Row.Key != Key(Row.Words))
			{
				Say("has a Key that isn't made from its Words: build the list with MakeList");
				continue;
			}
			if (Row.Match == EMatch::Contains && static_cast<int>(Row.Key.size()) < ContainsKeyMin)
			{
				Say("is too short to look for inside other names: it would refuse ordinary words. Use Whole");
				continue;
			}
			for (std::size_t Earlier = 0; Earlier < Index; ++Earlier)
			{
				if (!Reported[Earlier] && Refuses(List.Rows[Earlier], Row.Words))
				{
					Say("is already refused by an earlier row");
					break;
				}
			}
		}
		return bGood;
	}
}
