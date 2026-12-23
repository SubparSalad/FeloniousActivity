// How low and how high each saved number may be. The files in Fixtures/SaveRanges/, one for each
// example, have a line for every one:
//
//   crew: Workers[0].Loyalty = 0 to 100
//
// SaveRangesTests.cpp puts both ends in the save, and a number in between that needs every
// digit, and checks that they come back exactly. That catches a number written into too small a
// type, and a load that has become stricter than yesterday's saves.

#pragma once

#include "SaveCoverage.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <system_error>
#include <type_traits>
#include <vector>

namespace SimTest
{
	template <typename T>
	inline constexpr bool bHasRange = (std::is_arithmetic_v<T> && !std::is_same_v<T, bool>) || std::is_enum_v<T>;

	// Every number as a whole number in the same order, so halfway between any two of them is
	// easy to find: from the lowest to the highest a type can hold, without infinity.
	template <typename T>
	std::uint64_t StepOf(T Value)
	{
		if constexpr (std::is_enum_v<T>)
		{
			return StepOf(static_cast<std::underlying_type_t<T>>(Value));
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			using TBits = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
			TBits Bits = 0;
			std::memcpy(&Bits, &Value, sizeof(T));
			const TBits Sign = TBits{ 1 } << (sizeof(T) * 8 - 1);
			return (Bits & Sign) != 0 ? static_cast<TBits>(~Bits) : static_cast<TBits>(Bits | Sign);
		}
		else if constexpr (std::is_signed_v<T>)
		{
			return static_cast<std::uint64_t>(static_cast<std::int64_t>(Value)) ^ (std::uint64_t{ 1 } << 63);
		}
		else
		{
			return static_cast<std::uint64_t>(Value);
		}
	}

	template <typename T>
	T FromStep(std::uint64_t Step)
	{
		if constexpr (std::is_enum_v<T>)
		{
			return static_cast<T>(FromStep<std::underlying_type_t<T>>(Step));
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			using TBits = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
			const TBits Bits = static_cast<TBits>(Step);
			const TBits Sign = TBits{ 1 } << (sizeof(T) * 8 - 1);
			const TBits Back = (Bits & Sign) != 0 ? static_cast<TBits>(Bits & ~Sign) : static_cast<TBits>(~Bits);
			T Value{};
			std::memcpy(&Value, &Back, sizeof(T));
			return Value;
		}
		else if constexpr (std::is_signed_v<T>)
		{
			return static_cast<T>(static_cast<std::int64_t>(Step ^ (std::uint64_t{ 1 } << 63)));
		}
		else
		{
			return static_cast<T>(Step);
		}
	}

	// A number as ValueInWords writes it, read back.
	template <typename T>
	T FromWords(const std::string& Words)
	{
		if constexpr (std::is_enum_v<T>)
		{
			return static_cast<T>(std::strtoll(Words.c_str(), nullptr, 10));
		}
		else if constexpr (std::is_same_v<T, float>)
		{
			return std::strtof(Words.c_str(), nullptr);
		}
		else if constexpr (std::is_same_v<T, double>)
		{
			return std::strtod(Words.c_str(), nullptr);
		}
		else if constexpr (std::is_signed_v<T>)
		{
			return static_cast<T>(std::strtoll(Words.c_str(), nullptr, 10));
		}
		else
		{
			return static_cast<T>(std::strtoull(Words.c_str(), nullptr, 10));
		}
	}

	struct FSavedRange
	{
		std::string Lowest;
		std::string Highest;
		bool bFixed = false; // its line has words instead: it can't change alone, or the tables say how far it goes
	};

	// What there is to know about one type of number, with the numbers as steps, so what follows
	// is built once for each example and not once more for each type in it.
	struct FNumberType
	{
		std::uint64_t Lowest = 0;
		std::uint64_t Highest = 0;
		std::string (*InWords)(std::uint64_t Step) = nullptr;
		std::uint64_t (*FromWords)(const std::string& Words) = nullptr;
		std::uint64_t (*Third)(std::uint64_t Step) = nullptr; // null for a kind, such as a role
	};

	template <typename T>
	const FNumberType& TypeOfNumber()
	{
		static const FNumberType Type = []
		{
			FNumberType Out;
			Out.InWords = [](std::uint64_t Step) { return ValueInWords(FromStep<T>(Step)); };
			Out.FromWords = [](const std::string& Words) { return StepOf(FromWords<T>(Words)); };
			if constexpr (std::is_enum_v<T>)
			{
				using TNumber = std::underlying_type_t<T>;
				Out.Lowest = StepOf(std::numeric_limits<TNumber>::lowest());
				Out.Highest = StepOf(std::numeric_limits<TNumber>::max());
			}
			else
			{
				Out.Lowest = StepOf(std::numeric_limits<T>::lowest());
				Out.Highest = StepOf(std::numeric_limits<T>::max());
				Out.Third = [](std::uint64_t Step) { return StepOf(static_cast<T>(FromStep<T>(Step) / 3)); };
			}
			return Out;
		}();
		return Type;
	}

	// Finds the value at number Target, and gives it another step if asked to.
	class FNumberVisitor
	{
	public:
		explicit FNumberVisitor(std::size_t InTarget) : Target(InTarget) {}
		FNumberVisitor(std::size_t InTarget, std::uint64_t InStep) : Step(InStep), Target(InTarget), bSet(true) {}

		const FNumberType* Type = nullptr; // null if it isn't a number
		std::uint64_t Step = 0;

		template <typename T>
		void Value(const FPlaceInStruct&, T& Now)
		{
			if (At++ != Target)
			{
				return;
			}
			if constexpr (bHasRange<T>)
			{
				Type = &TypeOfNumber<T>();
				if (bSet)
				{
					Now = FromStep<T>(Step);
				}
				Step = StepOf(Now);
			}
		}
		bool Size(const FPlaceInStruct&, std::size_t) { return true; }
		template <typename TMap>
		bool SameKeys(const FPlaceInStruct&, const TMap&) { return true; }
		void NotSaved(const FPlaceInStruct&, const char*) {}

	private:
		std::size_t Target = 0;
		std::size_t At = 0;
		bool bSet = false;
	};

	enum class EComesBack { Yes, Refused, Different };

	// "Workers[3].Loyalty" without the numbers: "Workers[].Loyalty".
	inline std::string WithoutIndexes(const std::string& Place)
	{
		std::string Out;
		bool bInside = false;
		for (const char Letter : Place)
		{
			bInside = bInside && Letter != ']';
			if (!bInside)
			{
				Out += Letter;
			}
			bInside = bInside || Letter == '[';
		}
		return Out;
	}

	// The lines of the range files, by what they are about.
	using FRangeLines = std::map<std::string, std::map<std::string, FSavedRange>>;

	// Whether the end of a line is a range, or one of the words the lists use instead of one.
	inline bool IsRange(const std::string& Range)
	{
		const auto IsNumber = [](const std::string& Words)
		{
			char* End = nullptr;
			std::strtod(Words.c_str(), &End);
			return !Words.empty() && End == Words.c_str() + Words.size();
		};
		const std::size_t To = Range.find(" to ");
		return To != std::string::npos ? IsNumber(Range.substr(0, To)) && IsNumber(Range.substr(To + 4))
			: Range == "can't change alone" || Range == "the rows of a table" || Range == "what today's tables allow";
	}

	// Adds one file's lines to Out. A number that already has a line, in this file or one read
	// before, is named in Twice. A line that can't be read, such as what a merge leaves behind, is
	// in Unreadable: passed over, its number would never be tried.
	inline void ReadRanges(const std::string& Path, FRangeLines& Out, std::string& Twice, std::string& Unreadable)
	{
		std::ifstream File(Path);
		std::string Line;
		while (std::getline(File, Line))
		{
			const std::size_t Colon = Line.find(": ");
			const std::size_t Equals = Line.find(" = ");
			if (Line.empty() || Line[0] == '#')
			{
				continue;
			}
			if (Colon == std::string::npos || Equals == std::string::npos || Equals < Colon || !IsRange(Line.substr(Equals + 3)))
			{
				Unreadable += Line + "   (in " + Path + ")\n";
				continue;
			}
			const std::string Range = Line.substr(Equals + 3);
			const std::size_t To = Range.find(" to ");
			const std::string Name = Line.substr(0, Colon);
			const auto [At, bNew] = Out[Name].try_emplace(Line.substr(Colon + 2, Equals - Colon - 2));
			if (!bNew)
			{
				Twice += Name + ": " + At->first + " has a second line, in " + Path + "\n";
			}
			FSavedRange& Entry = At->second;
			Entry.bFixed = To == std::string::npos;
			Entry.Lowest = Range.substr(0, To);
			Entry.Highest = Entry.bFixed ? "" : Range.substr(To + 4);
		}
	}

	// Path is the folder Fixtures/SaveRanges: reads every .txt file in it. The one list that was there
	// before the folder is read as well, so if a merge ever brings it back, its lines count as written twice.
	inline FRangeLines ReadAllRanges(const std::string& Path, std::string& Twice, std::string& Unreadable)
	{
		FRangeLines Out;
		ReadRanges(Path + ".txt", Out, Twice, Unreadable);
		std::vector<std::string> Files;
		std::error_code NoFolderYet;
		for (const auto& Entry : std::filesystem::directory_iterator(Path, NoFolderYet))
		{
			if (Entry.path().extension() == ".txt")
			{
				Files.push_back(Entry.path().string());
			}
		}
		std::sort(Files.begin(), Files.end());
		for (const std::string& File : Files)
		{
			ReadRanges(File, Out, Twice, Unreadable);
		}
		return Out;
	}

	// Puts new lines in one of those files, each in its place by the alphabet: at the end of the file,
	// two pull requests that each add a number would always meet on the last line. The new file takes the
	// old one's place only once it is written whole, so a full disk loses no line. Says whether it worked.
	inline bool AddRangeLines(const std::string& Path, const std::vector<std::string>& Added)
	{
		std::vector<std::string> Lines;
		{
			std::ifstream File(Path);
			std::string Line;
			while (std::getline(File, Line))
			{
				Lines.push_back(Line);
			}
		}
		for (const std::string& Line : Added)
		{
			Lines.insert(std::upper_bound(Lines.begin(), Lines.end(), Line), Line);
		}
		const std::string NewPath = Path + ".new";
		std::ofstream File(NewPath, std::ios::trunc);
		for (const std::string& Line : Lines)
		{
			File << Line << '\n';
		}
		File.close();
		std::error_code Failed;
		if (File)
		{
			std::filesystem::rename(NewPath, Path, Failed);
			if (!Failed)
			{
				return true;
			}
		}
		std::filesystem::remove(NewPath, Failed);
		return false;
	}

	inline std::string RangeLine(const std::string& Name, const std::string& Place, const FSavedRange& Range)
	{
		return Name + ": " + Place + " = " + (Range.bFixed ? "can't change alone" : Range.Lowest + " to " + Range.Highest);
	}

	// Checks every line about one example, and works out a line for each number that has none.
	// Problem(Text) is called for each thing that is wrong, Missing(Place, Range) for each new line.
	template <typename T, typename TReload, typename TProblem, typename TMissing>
	void CheckRanges(const T& Sample, const T& Empty, TReload&& Reload, const std::map<std::string, FSavedRange>& Lines, TProblem&& Problem, TMissing&& Missing)
	{
		// Puts one number in a copy of the example, and sends it through the save.
		const auto Try = [&](std::size_t Target, std::uint64_t Step)
		{
			T Changed = Sample;
			FNumberVisitor Set(Target, Step);
			Walk(Set, FPlaceInStruct{}, Changed);
			T Back = Empty;
			if (!Reload(static_cast<const T&>(Changed), Back))
			{
				return EComesBack::Refused;
			}
			return Difference(Changed, Back).empty() ? EComesBack::Yes : EComesBack::Different;
		};
		// As far as a number can go one way before it no longer comes back.
		const auto Furthest = [&Try](std::size_t Target, std::uint64_t Good, std::uint64_t Bad)
		{
			if (Try(Target, Bad) == EComesBack::Yes)
			{
				return Bad;
			}
			while (Good + 1 < Bad || Bad + 1 < Good)
			{
				const std::uint64_t Middle = Good < Bad ? Good + (Bad - Good) / 2 : Bad + (Good - Bad) / 2;
				(Try(Target, Middle) == EComesBack::Yes ? Good : Bad) = Middle;
			}
			return Good;
		};
		const auto NumberAt = [&Sample](std::size_t Target)
		{
			T Copy = Sample;
			FNumberVisitor Look(Target);
			Walk(Look, FPlaceInStruct{}, Copy);
			return Look;
		};

		FNamesVisitor All;
		Walk(All, FPlaceInStruct{}, Sample);
		std::map<std::string, std::size_t> Places;
		for (std::size_t Index = 0; Index < All.Places.size(); ++Index)
		{
			Places[All.Places[Index]] = Index;
		}
		std::set<std::string> HasLine; // places without their numbers

		for (const auto& [Place, Range] : Lines)
		{
			HasLine.insert(WithoutIndexes(Place));
			const auto Found = Places.find(Place);
			const FNumberType* Type = Found != Places.end() ? NumberAt(Found->second).Type : nullptr;
			if (Type == nullptr)
			{
				Problem(Place + " isn't a number in the example any more. Take its line out, and put a new one in if the value only moved");
				continue;
			}
			if (Range.bFixed)
			{
				continue;
			}
			const std::uint64_t Lowest = Type->FromWords(Range.Lowest);
			const std::uint64_t Highest = Type->FromWords(Range.Highest);
			for (const std::uint64_t End : { Lowest, Highest })
			{
				const EComesBack What = Try(Found->second, End);
				if (What != EComesBack::Yes)
				{
					Problem(Place + " could be " + Type->InWords(End) + " in a save until now, and " + (What == EComesBack::Refused ? "such a save is refused" : "it comes back as something else"));
				}
			}
			// A third needs every digit there is, in a fraction and in a whole number.
			for (const std::uint64_t End : { Lowest, Highest })
			{
				const std::uint64_t Uneven = Type->Third != nullptr ? Type->Third(End) : End;
				if (Uneven > Lowest && Uneven < Highest && Try(Found->second, Uneven) == EComesBack::Different)
				{
					Problem(Place + " comes back as something else when it is " + Type->InWords(Uneven));
				}
			}
		}

		// One line for each range a number has, at the first place that has it.
		std::map<std::string, std::set<std::string>> Seen;
		std::map<std::string, std::string> Fixed;
		for (std::size_t Index = 0; Index < All.Places.size(); ++Index)
		{
			const std::string Short = WithoutIndexes(All.Places[Index]);
			const FNumberVisitor Now = NumberAt(Index);
			if (HasLine.count(Short) != 0 || Now.Type == nullptr)
			{
				continue;
			}
			FSavedRange Range;
			Range.Lowest = Now.Type->InWords(Furthest(Index, Now.Step, Now.Type->Lowest));
			Range.Highest = Now.Type->InWords(Furthest(Index, Now.Step, Now.Type->Highest));
			Range.bFixed = Range.Lowest == Range.Highest;
			Range.Lowest = Range.Lowest == "-0" ? "0" : Range.Lowest;
			if (Range.bFixed)
			{
				Fixed.emplace(Short, All.Places[Index]);
			}
			else if (Seen[Short].insert(Range.Lowest + " to " + Range.Highest).second)
			{
				Missing(All.Places[Index], Range);
			}
		}
		for (const auto& [Short, Place] : Fixed)
		{
			if (Seen.count(Short) == 0)
			{
				FSavedRange Range;
				Range.bFixed = true;
				Missing(Place, Range);
			}
		}
	}
}
