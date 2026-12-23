// The check of a product's name. ProductName.h says what it does.

#include "Naming/ProductName.h"

#include <cstddef>
#include <utility>

namespace NameSim
{
	namespace
	{
		constexpr char32_t BadCodePoint = 0xFFFFFFFF;
		constexpr char32_t FirstAccented = 0x00C0; // À
		constexpr char32_t LastAccented = 0x017E;  // ž
		constexpr char32_t CurlyApostrophe = 0x2019;

		// Every character from À (U+00C0) to ſ (U+017F) as its plain small letter, so that
		// É, é and e are one letter in a Key. Made from Unicode's own table: the first
		// letter of the character's decomposed form (NFD), made small. Letters that don't
		// decompose but look like a plain letter (Ø, Đ, Ð, Ħ, Ł, Ŧ, Ŋ, and ı, ĸ, ŀ, ŉ, ß, ſ)
		// become that letter, so they can't stand in for it. Æ, Þ, Ĳ and Œ have no plain
		// letter and only become small. × and ÷ aren't letters and are refused before this
		// is used.
		constexpr std::uint16_t Folded[] = {
			0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0xE6, 0x63, 0x65, 0x65, 0x65, 0x65, 0x69, 0x69, 0x69, 0x69,
			0x64, 0x6E, 0x6F, 0x6F, 0x6F, 0x6F, 0x6F, 0xD7, 0x6F, 0x75, 0x75, 0x75, 0x75, 0x79, 0xFE, 0x73,
			0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0xE6, 0x63, 0x65, 0x65, 0x65, 0x65, 0x69, 0x69, 0x69, 0x69,
			0x64, 0x6E, 0x6F, 0x6F, 0x6F, 0x6F, 0x6F, 0xF7, 0x6F, 0x75, 0x75, 0x75, 0x75, 0x79, 0xFE, 0x79,
			0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x64, 0x64,
			0x64, 0x64, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65, 0x65, 0x67, 0x67, 0x67, 0x67,
			0x67, 0x67, 0x67, 0x67, 0x68, 0x68, 0x68, 0x68, 0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x69, 0x69,
			0x69, 0x69, 0x133, 0x133, 0x6A, 0x6A, 0x6B, 0x6B, 0x6B, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C, 0x6C,
			0x6C, 0x6C, 0x6C, 0x6E, 0x6E, 0x6E, 0x6E, 0x6E, 0x6E, 0x6E, 0x6E, 0x6E, 0x6F, 0x6F, 0x6F, 0x6F,
			0x6F, 0x6F, 0x153, 0x153, 0x72, 0x72, 0x72, 0x72, 0x72, 0x72, 0x73, 0x73, 0x73, 0x73, 0x73, 0x73,
			0x73, 0x73, 0x74, 0x74, 0x74, 0x74, 0x74, 0x74, 0x75, 0x75, 0x75, 0x75, 0x75, 0x75, 0x75, 0x75,
			0x75, 0x75, 0x75, 0x75, 0x77, 0x77, 0x79, 0x79, 0x79, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x7A, 0x73,
		};
		static_assert(sizeof(Folded) / sizeof(Folded[0]) == 0x0180 - 0x00C0, "one entry for each character from U+00C0 to U+017F");

		// Reads one character of UTF-8 at At and moves At past it. Anything that isn't
		// well-formed UTF-8 gives BadCodePoint and moves one byte on.
		char32_t Next(std::string_view Utf8, std::size_t& At)
		{
			const auto Byte = [&Utf8](std::size_t Index) { return static_cast<unsigned char>(Utf8[Index]); };
			const unsigned char First = Byte(At);
			if (First < 0x80)
			{
				++At;
				return First;
			}
			const int More = (First & 0xE0) == 0xC0 ? 1 : (First & 0xF0) == 0xE0 ? 2 : (First & 0xF8) == 0xF0 ? 3 : 0;
			if (More == 0 || At + static_cast<std::size_t>(More) >= Utf8.size())
			{
				++At;
				return BadCodePoint;
			}
			char32_t Code = More == 1 ? First & 0x1Fu : More == 2 ? First & 0x0Fu : First & 0x07u;
			for (int Index = 1; Index <= More; ++Index)
			{
				const unsigned char Continued = Byte(At + static_cast<std::size_t>(Index));
				if ((Continued & 0xC0) != 0x80)
				{
					++At;
					return BadCodePoint;
				}
				Code = (Code << 6) | (Continued & 0x3Fu);
			}
			// The shortest form only, no halves of a surrogate pair, and nothing past the last character.
			const char32_t Smallest = More == 1 ? 0x80u : More == 2 ? 0x800u : 0x10000u;
			if (Code < Smallest || (Code >= 0xD800 && Code <= 0xDFFF) || Code > 0x10FFFF)
			{
				++At;
				return BadCodePoint;
			}
			At += static_cast<std::size_t>(More) + 1;
			return Code;
		}

		bool IsAsciiLetter(char32_t Code) { return (Code >= U'a' && Code <= U'z') || (Code >= U'A' && Code <= U'Z'); }
		bool IsDigit(char32_t Code) { return Code >= U'0' && Code <= U'9'; }
		bool IsAccentedLetter(char32_t Code) { return Code >= FirstAccented && Code <= LastAccented && Code != 0x00D7 && Code != 0x00F7; }
		bool IsApostrophe(char32_t Code) { return Code == U'\'' || Code == CurlyApostrophe; }

		void Append(std::string& Text, char32_t Code)
		{
			if (Code < 0x80)
			{
				Text += static_cast<char>(Code);
			}
			else if (Code < 0x800)
			{
				Text += static_cast<char>(0xC0 | (Code >> 6));
				Text += static_cast<char>(0x80 | (Code & 0x3F));
			}
			else if (Code < 0x10000)
			{
				Text += static_cast<char>(0xE0 | (Code >> 12));
				Text += static_cast<char>(0x80 | ((Code >> 6) & 0x3F));
				Text += static_cast<char>(0x80 | (Code & 0x3F));
			}
			else
			{
				Text += static_cast<char>(0xF0 | (Code >> 18));
				Text += static_cast<char>(0x80 | ((Code >> 12) & 0x3F));
				Text += static_cast<char>(0x80 | ((Code >> 6) & 0x3F));
				Text += static_cast<char>(0x80 | (Code & 0x3F));
			}
		}
	}

	std::string Tidy(std::string_view Typed)
	{
		std::string Name;
		bool bSpaceOwed = false;
		for (std::size_t At = 0; At < Typed.size();)
		{
			const std::size_t From = At;
			const char32_t Code = Next(Typed, At);
			if (Code == U' ')
			{
				bSpaceOwed = !Name.empty();
				continue;
			}
			if (bSpaceOwed)
			{
				Name += ' ';
				bSpaceOwed = false;
			}
			if (Code == CurlyApostrophe)
			{
				Name += '\'';
			}
			else
			{
				// Kept as typed, bad bytes included: AllowedCharacters is what refuses them.
				Name.append(Typed.substr(From, At - From));
			}
		}
		return Name;
	}

	int Characters(std::string_view Utf8)
	{
		int Count = 0;
		for (std::size_t At = 0; At < Utf8.size(); ++Count)
		{
			Next(Utf8, At);
		}
		return Count;
	}

	bool AllowedCharacters(std::string_view Utf8)
	{
		for (std::size_t At = 0; At < Utf8.size();)
		{
			const char32_t Code = Next(Utf8, At);
			if (!(IsAsciiLetter(Code) || IsDigit(Code) || IsAccentedLetter(Code) || IsApostrophe(Code) || Code == U' ' || Code == U'-'))
			{
				return false;
			}
		}
		return true;
	}

	namespace
	{
		// A name's key, and for each byte of it whether a word starts there. A word starts
		// at the name's first letter or digit and after every space or hyphen. An
		// apostrophe doesn't start one: "Plumber's" is one word.
		struct FKeyed
		{
			std::string Key;
			std::vector<bool> StartsWord;
		};

		FKeyed Keyed(std::string_view Utf8)
		{
			FKeyed Made;
			bool bNewWord = true;
			for (std::size_t At = 0; At < Utf8.size();)
			{
				const char32_t Code = Next(Utf8, At);
				if (IsDigit(Code) || (Code >= U'a' && Code <= U'z'))
				{
					Made.Key += static_cast<char>(Code);
				}
				else if (Code >= U'A' && Code <= U'Z')
				{
					Made.Key += static_cast<char>(Code - U'A' + U'a');
				}
				else if (IsAccentedLetter(Code))
				{
					Append(Made.Key, Folded[Code - FirstAccented]);
				}
				else
				{
					bNewWord = bNewWord || Code == U' ' || Code == U'-';
					continue;
				}
				Made.StartsWord.push_back(bNewWord);
				Made.StartsWord.resize(Made.Key.size(), false);
				bNewWord = false;
			}
			return Made;
		}

		bool Refuses(const FRefused& Row, const FKeyed& Typed)
		{
			// A row without a key would be inside every name. ValidateList reports it.
			if (Row.Key.empty())
			{
				return false;
			}
			if (Row.Match == EMatch::Whole)
			{
				return Typed.Key == Row.Key;
			}
			for (std::size_t At = Typed.Key.find(Row.Key); At != std::string::npos; At = Typed.Key.find(Row.Key, At + 1))
			{
				const std::size_t End = At + Row.Key.size();
				if (Typed.StartsWord[At] && (End == Typed.Key.size() || Typed.StartsWord[End]))
				{
					return true;
				}
			}
			return false;
		}
	}

	std::string Key(std::string_view Utf8)
	{
		return Keyed(Utf8).Key;
	}

	bool Refuses(const FRefused& Row, std::string_view Name)
	{
		return Refuses(Row, Keyed(Name));
	}

	FRefusedList MakeList(std::vector<FRefused> Rows)
	{
		FRefusedList List;
		List.Rows = std::move(Rows);
		for (FRefused& Row : List.Rows)
		{
			Row.Key = Key(Row.Words);
		}
		return List;
	}

	int RefusedBy(std::string_view Name, const FRefusedList& List)
	{
		const FKeyed Typed = Keyed(Name);
		for (std::size_t Index = 0; Index < List.Rows.size(); ++Index)
		{
			if (Refuses(List.Rows[Index], Typed))
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	FChecked Check(std::string_view Typed, const FRefusedList& List, int MaxCharacters)
	{
		FChecked Checked;
		const std::string Name = Tidy(Typed);
		if (Name.empty())
		{
			Checked.Verdict = EVerdict::Empty;
		}
		else if (Characters(Name) > MaxCharacters)
		{
			Checked.Verdict = EVerdict::TooLong;
		}
		else if (!AllowedCharacters(Name))
		{
			Checked.Verdict = EVerdict::BadCharacter;
		}
		else if (Key(Name).empty())
		{
			// Only hyphens and apostrophes: nothing to read on the label.
			Checked.Verdict = EVerdict::Empty;
		}
		else if (const int Row = RefusedBy(Name, List); Row >= 0)
		{
			Checked.Verdict = EVerdict::Refused;
			Checked.RefusedBy = Row;
		}
		else
		{
			Checked.Verdict = EVerdict::Accepted;
			Checked.Name = Name;
		}
		return Checked;
	}
}
