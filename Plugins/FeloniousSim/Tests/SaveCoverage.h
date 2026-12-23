// Walks every value a saved struct holds, so a test can compare two of them bit for bit and
// change each value in turn. The save tests use it to show that nothing gets lost.
//
// Which structs are saved, and which values they hold, is listed in SaveCoverageLists.h:
//
//   SAVE_FIELDS(GearSim::FGear, Condition, LifeScale, bStuckOn, Finish)
//
// The names go in the order the struct declares them. With a value too few or too many the
// tests don't build, so a value added to a model has to be listed, and a value that is listed
// but doesn't come back from the save fails SaveCoverageTests.cpp.

#pragma once

#include "TestFramework.h"

#include "Saving/SaveStore.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace SimTest
{
	// Specialised by SAVE_FIELDS and NOT_SAVED for the structs they name.
	template <typename T>
	struct TSavedStruct
	{
		static constexpr bool bListed = false;
	};

	template <typename T>
	struct TNotSavedStruct
	{
		static constexpr bool bListed = false;
	};

	template <typename T>
	inline constexpr bool bAlwaysFalse = false;

	// "Condition, LifeScale" as two names.
	inline std::vector<std::string> SplitNames(const char* Text)
	{
		std::vector<std::string> Names(1);
		for (const char* At = Text; *At != 0; ++At)
		{
			if (*At == ',')
			{
				Names.emplace_back();
			}
			else if (*At != ' ' && *At != '\n' && *At != '\t')
			{
				Names.back() += *At;
			}
		}
		return Names;
	}

	// Every struct SAVE_FIELDS lists, and whether a test has walked one since.
	inline std::map<std::string, bool>& SavedStructs()
	{
		static std::map<std::string, bool> Structs;
		return Structs;
	}

	// Values a listed struct holds that aren't saved, each with the reason, and whether a
	// test has come across it.
	struct FLeftOutValue
	{
		std::string Reason;
		bool bSeen = false;
	};

	inline std::map<std::string, FLeftOutValue>& LeftOutValues()
	{
		static std::map<std::string, FLeftOutValue> Values;
		return Values;
	}

	inline std::vector<FLeftOutValue*> LeftOutOf(const char* Struct, const std::vector<std::string>& Names)
	{
		std::vector<FLeftOutValue*> Out;
		for (const std::string& Name : Names)
		{
			const auto Found = LeftOutValues().find(std::string(Struct) + "::" + Name);
			Out.push_back(Found != LeftOutValues().end() ? &Found->second : nullptr);
		}
		return Out;
	}

	struct FListSavedStruct
	{
		explicit FListSavedStruct(const char* Name) { SavedStructs()[Name] = false; }
	};

	struct FListLeftOut
	{
		FListLeftOut(const char* Struct, const char* Value, const char* Reason) { LeftOutValues()[std::string(Struct) + "::" + Value] = { Reason, false }; }
	};

	// Where in a struct a value sits: a chain up to the root, turned into words only when asked.
	struct FPlaceInStruct
	{
		const FPlaceInStruct* Parent = nullptr;
		const std::string* Name = nullptr; // a named value, or null for one of a list
		std::size_t Index = 0;
		bool bKeepIndex = false;           // one of a fixed row of numbers: each has a meaning of its own

		// "Workers[3].Loyalty", or "Workers[].Loyalty" with the places in a list left out.
		std::string Words(bool bEveryIndex) const
		{
			const std::string Before = Parent != nullptr ? Parent->Words(bEveryIndex) : "";
			if (Name != nullptr)
			{
				return Before.empty() ? *Name : Before + "." + *Name;
			}
			if (Parent == nullptr)
			{
				return Before;
			}
			return Before + "[" + (bEveryIndex || bKeepIndex ? std::to_string(Index) : "") + "]";
		}
	};

	template <typename T>
	struct TIsVector : std::false_type {};
	template <typename T>
	struct TIsVector<std::vector<T>> : std::true_type {};
	template <typename T>
	struct TIsMap : std::false_type {};
	template <typename K, typename V>
	struct TIsMap<std::map<K, V>> : std::true_type {};

	template <typename T>
	inline constexpr bool bIsOneValue = std::is_arithmetic_v<T> || std::is_enum_v<T> || std::is_same_v<T, std::string>;

	// Calls Visitor.Value(Place, Value...) for every number, name and flag in one struct, or in
	// several of the same kind side by side. Visitor.Size gets the length of every list.
	template <typename TVisitor, typename TFirst, typename... TMore>
	void Walk(TVisitor& Visitor, const FPlaceInStruct& Place, TFirst& First, TMore&... More)
	{
		using T = std::remove_const_t<TFirst>;
		if constexpr (bIsOneValue<T>)
		{
			Visitor.Value(Place, First, More...);
		}
		else if constexpr (std::is_array_v<T>)
		{
			for (std::size_t Index = 0; Index < std::extent_v<T>; ++Index)
			{
				using TItem = std::remove_all_extents_t<T>;
				Walk(Visitor, FPlaceInStruct{ &Place, nullptr, Index, bIsOneValue<TItem> }, First[Index], More[Index]...);
			}
		}
		else if constexpr (TIsVector<T>::value)
		{
			if (Visitor.Size(Place, First.size(), More.size()...))
			{
				for (std::size_t Index = 0; Index < First.size(); ++Index)
				{
					Walk(Visitor, FPlaceInStruct{ &Place, nullptr, Index, false }, First[Index], More[Index]...);
				}
			}
		}
		else if constexpr (TIsMap<T>::value)
		{
			if (Visitor.Size(Place, First.size(), More.size()...) && Visitor.SameKeys(Place, First, More...))
			{
				std::size_t Index = 0;
				for (auto& [Key, Entry] : First)
				{
					Walk(Visitor, FPlaceInStruct{ &Place, nullptr, Index++, false }, Entry, More.at(Key)...);
				}
			}
		}
		else if constexpr (TSavedStruct<T>::bListed)
		{
			using TList = TSavedStruct<T>;
			static const std::vector<std::string> Names = SplitNames(TList::ValueNames);
			static const std::vector<FLeftOutValue*> LeftOut = LeftOutOf(TList::Name, Names); // which of them aren't saved
			static bool& bWalked = SavedStructs()[TList::Name];
			bWalked = true;
			const auto Each = [&]<std::size_t... Which>(std::index_sequence<Which...>)
			{
				const auto Column = [&]<std::size_t Index>(std::integral_constant<std::size_t, Index>)
				{
					if (LeftOut[Index] != nullptr)
					{
						LeftOut[Index]->bSeen = true;
						return;
					}
					Walk(Visitor, FPlaceInStruct{ &Place, &Names[Index], 0, false }, std::get<Index>(TList::Values(First)),
						std::get<Index>(TList::Values(More))...);
				};
				(Column(std::integral_constant<std::size_t, Which>{}), ...);
			};
			Each(std::make_index_sequence<std::tuple_size_v<decltype(TList::Values(First))>>{});
		}
		else if constexpr (TNotSavedStruct<T>::bListed)
		{
			Visitor.NotSaved(Place, TNotSavedStruct<T>::Name);
		}
		else
		{
			static_assert(bAlwaysFalse<T>, "a saved struct holds a struct that isn't in Tests/SaveCoverageLists.h: add it there");
		}
	}

	template <typename T>
	std::string ValueInWords(const T& Value)
	{
		if constexpr (std::is_same_v<T, std::string>)
		{
			return "\"" + Value + "\"";
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			char Buffer[64];
			std::snprintf(Buffer, sizeof(Buffer), std::is_same_v<T, double> ? "%.17g" : "%.9g", static_cast<double>(Value));
			return Buffer;
		}
		else if constexpr (std::is_enum_v<T>)
		{
			return std::to_string(static_cast<long long>(Value));
		}
		else
		{
			return std::to_string(Value);
		}
	}

	// ---- Comparing ----

	class FCompareVisitor
	{
	public:
		std::string First; // the first difference, in words, or empty

		template <typename T>
		void Value(const FPlaceInStruct& Place, const T& A, const T& B)
		{
			bool bSame = true;
			if constexpr (std::is_floating_point_v<T>)
			{
				bSame = std::memcmp(&A, &B, sizeof(T)) == 0; // bit for bit
			}
			else
			{
				bSame = A == B;
			}
			if (!bSame)
			{
				Note(Place, "is " + ValueInWords(A) + " in one and " + ValueInWords(B) + " in the other");
			}
		}

		bool Size(const FPlaceInStruct& Place, std::size_t A, std::size_t B)
		{
			if (A != B)
			{
				Note(Place, "has " + std::to_string(A) + " entries in one and " + std::to_string(B) + " in the other");
			}
			return A == B;
		}

		template <typename TMap>
		bool SameKeys(const FPlaceInStruct& Place, const TMap& A, const TMap& B)
		{
			for (const auto& Entry : A)
			{
				if (B.count(Entry.first) == 0)
				{
					Note(Place, "has entries for different things");
					return false;
				}
			}
			return true;
		}

		void NotSaved(const FPlaceInStruct& Place, const char* Struct)
		{
			Note(Place, std::string("is a ") + Struct + ", which SaveCoverageLists.h says isn't saved. Say why with LEFT_OUT, or save it");
		}

	private:
		void Note(const FPlaceInStruct& Place, const std::string& What)
		{
			if (First.empty())
			{
				First = Place.Words(true) + " " + What;
			}
		}
	};

	// The first value that isn't the same, bit for bit, in words. Empty when all are.
	template <typename T>
	std::string Difference(const T& A, const T& B)
	{
		FCompareVisitor Visitor;
		Walk(Visitor, FPlaceInStruct{}, A, B);
		return Visitor.First;
	}

	// ---- Writing everything down ----

	// Everything a struct holds, as "Workers[3].Loyalty" and "55.5".
	class FWordsVisitor
	{
	public:
		std::vector<std::pair<std::string, std::string>> Lines;

		template <typename T>
		void Value(const FPlaceInStruct& Place, const T& Value) { Lines.emplace_back(Place.Words(true), ValueInWords(Value)); }

		bool Size(const FPlaceInStruct& Place, std::size_t Count)
		{
			Lines.emplace_back(Place.Words(true) + " entries", std::to_string(Count));
			return true;
		}

		template <typename TMap>
		bool SameKeys(const FPlaceInStruct& Place, const TMap& Map)
		{
			std::size_t Index = 0;
			for (const auto& Entry : Map)
			{
				Lines.emplace_back(Place.Words(true) + "[" + std::to_string(Index++) + "] is for", ValueInWords(Entry.first));
			}
			return true;
		}

		void NotSaved(const FPlaceInStruct&, const char*) {}
	};

	// Everything in it that isn't as a new one would be, one "place = value" to a line.
	template <typename T>
	std::vector<std::string> InWords(const T& Value)
	{
		FWordsVisitor Now;
		Walk(Now, FPlaceInStruct{}, Value);
		const T Fresh{};
		FWordsVisitor New;
		Walk(New, FPlaceInStruct{}, Fresh);
		const std::map<std::string, std::string> Defaults(New.Lines.begin(), New.Lines.end());
		std::vector<std::string> Lines;
		for (const auto& [Place, Words] : Now.Lines)
		{
			const auto Default = Defaults.find(Place);
			if (Default == Defaults.end() || Default->second != Words)
			{
				Lines.push_back(Place + " = " + Words);
			}
		}
		return Lines;
	}

	// ---- Changing one value at a time ----

	// Other values worth trying in place of this one. None of them is what it was.
	template <typename T>
	std::vector<T> OtherValues(const T& Now)
	{
		std::vector<T> Others;
		const auto Add = [&Others, &Now](T Other)
		{
			if (Other != Now)
			{
				Others.push_back(std::move(Other));
			}
		};
		if constexpr (std::is_same_v<T, bool>)
		{
			Add(!Now);
		}
		else if constexpr (std::is_same_v<T, std::string>)
		{
			Add(Now + "X");
		}
		else if constexpr (std::is_enum_v<T>)
		{
			const long long Number = static_cast<long long>(Now);
			for (const long long Other : { Number - 1, 1LL, 2LL, 0LL, 3LL })
			{
				if (Other >= 0)
				{
					Add(static_cast<T>(Other));
				}
			}
		}
		else if constexpr (std::is_floating_point_v<T>)
		{
			Add(Now * static_cast<T>(0.5));
			Add(Now + static_cast<T>(0.25));
			Add(static_cast<T>(0.375));
			Add(Now - static_cast<T>(0.25));
		}
		else
		{
			if (Now < std::numeric_limits<T>::max())
			{
				Add(static_cast<T>(Now + 1));
			}
			if (Now > std::numeric_limits<T>::min())
			{
				Add(static_cast<T>(Now - 1));
			}
			Add(static_cast<T>(1));
			Add(static_cast<T>(2));
			Add(static_cast<T>(0));
		}
		return Others;
	}

	// Every value in the order Walk comes to them: its name, its exact place and what it is.
	class FNamesVisitor
	{
	public:
		std::vector<std::string> Names;
		std::vector<std::string> Places;
		std::vector<std::string> Values;
		std::string Problem;

		template <typename T>
		void Value(const FPlaceInStruct& Place, const T& Now)
		{
			Names.push_back(Place.Words(false));
			Places.push_back(Place.Words(true));
			Values.push_back(ValueInWords(Now));
		}
		bool Size(const FPlaceInStruct&, std::size_t) { return true; }
		template <typename TMap>
		bool SameKeys(const FPlaceInStruct&, const TMap&) { return true; }
		void NotSaved(const FPlaceInStruct& Place, const char* Struct) { Problem = Place.Words(false) + " is a " + Struct + ", which isn't saved"; }
	};

	// Gives the value at number Target its Choice'th other value.
	class FChangeVisitor
	{
	public:
		std::size_t Target = 0;
		std::size_t Choice = 0;
		bool bChanged = false;

		template <typename T>
		void Value(const FPlaceInStruct&, T& Now)
		{
			if (At++ == Target)
			{
				const std::vector<T> Others = OtherValues(Now);
				if (Choice < Others.size())
				{
					Now = Others[Choice];
					bChanged = true;
				}
			}
		}
		bool Size(const FPlaceInStruct&, std::size_t) { return true; }
		template <typename TMap>
		bool SameKeys(const FPlaceInStruct&, const TMap&) { return true; }
		void NotSaved(const FPlaceInStruct&, const char*) {}

	private:
		std::size_t At = 0;
	};

	// Every value of Sample that doesn't come back from the save when it is changed, by name.
	// Reload writes a struct to the save and reads it back: bool(const T& In, T& Out). Empty is
	// what it reads into: the struct as it is when the save holds nothing.
	//
	// A value counts as saved when one changed copy of the struct comes back whole. Several
	// changes are tried for each, because some don't make sense: an hour of 25 is refused, and
	// two bags can't have one number. In a list one entry is enough, since every entry goes
	// through the same code, and places past the end of a list aren't saved at all.
	//
	// Some values can't change alone, such as how many entries a list has. Those count when the
	// example itself comes back whole and has something there that an empty struct hasn't: it can
	// only have come from the save.
	template <typename T, typename TReload>
	std::vector<std::string> ForgottenValues(const T& Sample, const T& Empty, TReload&& Reload)
	{
		FNamesVisitor All;
		Walk(All, FPlaceInStruct{}, Sample);
		std::vector<std::string> Forgotten;
		if (!All.Problem.empty())
		{
			Forgotten.push_back(All.Problem);
		}
		std::map<std::string, bool> CameBack;
		for (std::size_t Target = 0; Target < All.Names.size(); ++Target)
		{
			bool& bCameBack = CameBack[All.Names[Target]];
			for (std::size_t Choice = 0; !bCameBack; ++Choice)
			{
				T Changed = Sample;
				FChangeVisitor Change;
				Change.Target = Target;
				Change.Choice = Choice;
				Walk(Change, FPlaceInStruct{}, Changed);
				if (!Change.bChanged)
				{
					break; // nothing else to try here
				}
				T Back = Empty;
				bCameBack = Reload(static_cast<const T&>(Changed), Back) && Difference(Changed, Back).empty();
			}
		}

		T Back = Empty;
		if (Reload(Sample, Back) && Difference(Sample, Back).empty())
		{
			FNamesVisitor Before;
			Walk(Before, FPlaceInStruct{}, Empty);
			std::map<std::string, std::string> InEmpty;
			for (std::size_t Index = 0; Index < Before.Places.size(); ++Index)
			{
				InEmpty[Before.Places[Index]] = Before.Values[Index];
			}
			for (std::size_t Index = 0; Index < All.Places.size(); ++Index)
			{
				const auto Found = InEmpty.find(All.Places[Index]);
				if (Found != InEmpty.end() && Found->second != All.Values[Index])
				{
					CameBack[All.Names[Index]] = true;
				}
			}
		}

		for (const auto& [Name, bCameBack] : CameBack)
		{
			if (!bCameBack)
			{
				Forgotten.push_back(Name);
			}
		}
		return Forgotten;
	}

	// ---- Playing on ----

	// The choices a scripted player makes. Every step rolls its own, so two runs of one script
	// choose the same whatever the model did in between.
	struct FScriptDice
	{
		std::uint64_t State = 0;

		explicit FScriptDice(int Step) : State(static_cast<std::uint64_t>(Step) * 0x9E3779B97F4A7C15ull + 0x5C11ull) {}

		int Below(int Sides)
		{
			State = State * 6364136223846793005ull + 1442695040888963407ull;
			return static_cast<int>((State >> 33) % static_cast<std::uint64_t>(Sides));
		}
		bool OneIn(int Times) { return Below(Times) == 0; }
		float Unit() { return static_cast<float>(Below(4096)) / 4096.f; }
	};

	// Writes numbers at the end of a log, exactly: two that differ in their last bit look different.
	template <typename... TValues>
	void Put(std::string& Log, const char* What, TValues... Values)
	{
		Log += What;
		const auto One = [&Log](auto Value)
		{
			char Buffer[64];
			if constexpr (std::is_floating_point_v<decltype(Value)>)
			{
				std::snprintf(Buffer, sizeof(Buffer), " %.17g", static_cast<double>(Value));
			}
			else
			{
				std::snprintf(Buffer, sizeof(Buffer), " %lld", static_cast<long long>(Value));
			}
			Log += Buffer;
		};
		(One(Values), ...);
		Log += "; ";
	}

	// Plays a script twice: once straight through, and once with the game closed and opened
	// again after every Every'th step. Step(Model, Number, Log) does one thing and writes what
	// came of it at the end of Log. Reload(In, Out) saves and loads. Says where the two part
	// ways, or nothing when they are the same to the end, bit for bit.
	template <typename TModel, typename TStep, typename TReload>
	std::string DiffersAfterReloads(const TModel& Start, int Steps, int Every, TStep&& Step, TReload&& Reload)
	{
		TModel Straight = Start;
		TModel Reloaded = Start;
		std::string StraightLog;
		std::string ReloadedLog;
		for (int Number = 1; Number <= Steps; ++Number)
		{
			StraightLog.clear();
			ReloadedLog.clear();
			Step(Straight, Number, StraightLog);
			Step(Reloaded, Number, ReloadedLog);
			if (StraightLog != ReloadedLog)
			{
				return "step " + std::to_string(Number) + ": \"" + StraightLog + "\" became \"" + ReloadedLog + "\"";
			}
			if (Number % Every == 0)
			{
				TModel Back{};
				if (!Reload(static_cast<const TModel&>(Reloaded), Back))
				{
					return "step " + std::to_string(Number) + ": what was saved doesn't load";
				}
				Reloaded = std::move(Back);
			}
		}
		// Both through the save once more, because what lies past the end of a list isn't saved and means nothing.
		TModel A{};
		TModel B{};
		if (!Reload(static_cast<const TModel&>(Straight), A) || !Reload(static_cast<const TModel&>(Reloaded), B))
		{
			return "the end of it doesn't load";
		}
		return Difference(A, B);
	}

	// ---- Damage ----

	// The bytes of a section without one of its values: the first field with this number, inside
	// the first with the number before it, and so on. The same bytes if there is none.
	inline SaveSim::FBytes WithoutField(const SaveSim::FBytes& Payload, std::vector<std::uint16_t> Path)
	{
		// Each field is a number in two bytes, a type in one and a length in four, then its value.
		SaveSim::FBytes Out;
		bool bFound = false;
		for (std::size_t At = 0; At + 7 <= Payload.size();)
		{
			const auto Byte = [&Payload, At](std::size_t Index) { return static_cast<std::uint32_t>(Payload[At + Index]); };
			const std::uint32_t Length = Byte(3) | (Byte(4) << 8) | (Byte(5) << 16) | (Byte(6) << 24);
			const std::size_t End = std::min(Payload.size(), At + 7 + Length);
			const auto Begin = Payload.begin();
			const SaveSim::FBytes Field(Begin + static_cast<std::ptrdiff_t>(At), Begin + static_cast<std::ptrdiff_t>(End));
			const bool bThis = !bFound && (Byte(0) | (Byte(1) << 8)) == Path[0];
			bFound = bFound || bThis;
			if (!bThis)
			{
				Out.insert(Out.end(), Field.begin(), Field.end());
			}
			else if (Path.size() > 1)
			{
				const SaveSim::FBytes Inner = WithoutField(SaveSim::FBytes(Field.begin() + 7, Field.end()), std::vector<std::uint16_t>(Path.begin() + 1, Path.end()));
				Out.insert(Out.end(), Field.begin(), Field.begin() + 3);
				for (int Shift = 0; Shift < 32; Shift += 8)
				{
					Out.push_back(static_cast<std::uint8_t>(Inner.size() >> Shift));
				}
				Out.insert(Out.end(), Inner.begin(), Inner.end());
			}
			At = End;
		}
		return Out;
	}

	// Each piece of text in a section, with the section's bytes once that text's last letter has
	// changed: what an old save looks like after the game has renamed that thing.
	inline std::vector<std::pair<std::string, SaveSim::FBytes>> WithEachNameChanged(const SaveSim::FBytes& Payload)
	{
		std::vector<std::pair<std::string, SaveSim::FBytes>> Out;
		const std::function<void(std::size_t, std::size_t)> Look = [&](std::size_t Begin, std::size_t End)
		{
			for (std::size_t At = Begin; At + 7 <= End;)
			{
				const auto Byte = [&Payload, At](std::size_t Index) { return static_cast<std::size_t>(Payload[At + Index]); };
				const std::size_t Length = Byte(3) | (Byte(4) << 8) | (Byte(5) << 16) | (Byte(6) << 24);
				const std::size_t Next = std::min(End, At + 7 + Length);
				if (Payload[At + 2] == static_cast<std::uint8_t>(SaveSim::EFieldType::Object))
				{
					Look(At + 7, Next);
				}
				else if (Payload[At + 2] == static_cast<std::uint8_t>(SaveSim::EFieldType::String) && Next > At + 7)
				{
					const auto Begins = Payload.begin();
					Out.emplace_back(std::string(Begins + static_cast<std::ptrdiff_t>(At + 7), Begins + static_cast<std::ptrdiff_t>(Next)), Payload);
					Out.back().second[Next - 1] = '~';
				}
				At = Next;
			}
		};
		Look(0, Payload.size());
		return Out;
	}

	// Cuts a section short at every length and flips bytes in it Rounds times, and hands each
	// to Try, which reads it and gives back what is wrong with what it read, or nothing.
	// Returns the first thing found, or nothing.
	template <typename TTry>
	std::string TryDamagedCopies(const SaveSim::FSection& Saved, int Rounds, TTry&& Try)
	{
		for (std::size_t Length = 0; Length < Saved.Payload.size(); ++Length)
		{
			SaveSim::FSection Cut = Saved;
			Cut.Payload.resize(Length);
			const std::string Wrong = Try(Cut);
			if (!Wrong.empty())
			{
				return "cut off after " + std::to_string(Length) + " bytes: " + Wrong;
			}
		}
		std::uint64_t State = 0x5C11ull;
		const auto Next = [&State]()
		{
			State = State * 6364136223846793005ull + 1442695040888963407ull;
			return State >> 33;
		};
		for (int Round = 0; Round < Rounds; ++Round)
		{
			SaveSim::FSection Flipped = Saved;
			for (int Change = 0; Change < 1 + Round % 3; ++Change)
			{
				const std::uint64_t Roll = Next();
				Flipped.Payload[static_cast<std::size_t>(Roll % Flipped.Payload.size())] = static_cast<std::uint8_t>(Next() >> 7);
			}
			const std::string Wrong = Try(Flipped);
			if (!Wrong.empty())
			{
				return "damaged copy " + std::to_string(Round) + ": " + Wrong;
			}
		}
		return "";
	}
}

// The lists are in SaveCoverageLists.h and in the files of Tests/SaveSystems/, so what these
// register is each file's own (static, numbered), and two files can't take the same name.

// A saved struct and every value it holds, in the order the struct declares them.
#define SAVE_FIELDS(Type, ...)                                                                   \
	template <>                                                                                  \
	struct SimTest::TSavedStruct<Type>                                                           \
	{                                                                                            \
		static constexpr bool bListed = true;                                                    \
		static constexpr const char* Name = #Type;                                               \
		static constexpr const char* ValueNames = #__VA_ARGS__;                                  \
		template <typename TStruct>                                                              \
		static auto Values(TStruct& Struct)                                                      \
		{                                                                                        \
			auto& [__VA_ARGS__] = Struct;                                                        \
			return std::tie(__VA_ARGS__);                                                        \
		}                                                                                        \
	};                                                                                           \
	static const SimTest::FListSavedStruct SIM_CONCAT(ListSaved_, __COUNTER__)(#Type);

// A struct no save holds, and why that loses nothing: one of the reasons in SaveCoverageLists.h,
// or its own. Its values go after the reason, unless it is a table's row or a part of the save
// code. Tools/check-saves.py compares them with the header, so a new one gets looked at.
#define NOT_SAVED(Type, Reason, ...)                                                             \
	template <>                                                                                  \
	struct SimTest::TNotSavedStruct<Type>                                                        \
	{                                                                                            \
		static constexpr bool bListed = true;                                                    \
		static constexpr const char* Name = #Type;                                               \
		static_assert(sizeof(Type) > 0 && sizeof(Reason) > sizeof(void*), "say why it isn't saved");         \
	};

// One value of a saved struct that isn't saved, and why that loses nothing.
#define LEFT_OUT(Type, Value, Reason)                                                            \
	static const SimTest::FListLeftOut SIM_CONCAT(ListLeftOut_, __COUNTER__)(#Type, #Value, Reason);

// These three are only for Tools/check-saves.py. Something that isn't a struct (a template, a
// named list, a static value), a component's values that are saved, and those that aren't.
#define NOT_SAVED_OTHER(Name, Reason)
#define UNREAL_SAVES(Class, ...)
#define UNREAL_FORGETS(Class, Reason, ...)
