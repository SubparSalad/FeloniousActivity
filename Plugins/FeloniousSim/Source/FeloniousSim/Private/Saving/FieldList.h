// One list of fields that both writes a model into the save and reads it back.
//
// When writing and reading are two functions, a value can be added to one and forgotten in
// the other. Here a model's fields are listed once, and the list runs both ways:
//
//   template <typename TFields, typename TGear>
//   void GearFields(TFields& Fields, TGear& Gear)
//   {
//       auto& [Condition, LifeScale, bStuckOn, Finish] = Gear;
//       Fields.Share(1, Condition);
//       ...
//   }
//
// The line with the brackets names every value the struct holds, in order. Add one to the
// model and that line stops the build, here and in the game, until the new value is saved
// too. A value that is named there but never saved is caught by the save coverage test
// (Tests/SaveCoverageTests.cpp).
//
// FFieldsOut writes the list. FFieldsIn reads it, and checks every number against
// SaveLimits.h, so nothing it accepts can break the simulation. A field the save doesn't
// have keeps its default. Both have the same functions, so one list fits both.
//
// Plain C++ with no Unreal headers, so the automated tests can run it. Private to the saving code.

#pragma once

#include "RowNames.h"
#include "SaveLimits.h"
#include "Saving/SaveFields.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace SaveSim
{
	// The number of a name in a list the way the game spells it, or -1. Capitals don't count.
	inline int IndexOfName(const char* const* Names, std::size_t Count, const std::string& Name)
	{
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			if (SameRowName(Names[Index], Name))
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	inline int IndexOfName(const std::vector<std::string>& Names, const std::string& Name)
	{
		for (std::size_t Index = 0; Index < Names.size(); ++Index)
		{
			if (SameRowName(Names[Index], Name))
			{
				return static_cast<int>(Index);
			}
		}
		return -1;
	}

	// Field numbers inside the small objects the lists below write.
	namespace ListField
	{
		constexpr std::uint16_t Name = 1;   // a named amount: what it is for
		constexpr std::uint16_t Amount = 2; // a named amount: how much
		constexpr std::uint16_t Slot = 100; // which place in a fixed row of places. A list's own fields stay below 100.
	}

	// ---- Writing ----

	class FFieldsOut
	{
	public:
		static constexpr bool bReading = false;

		explicit FFieldsOut(FFieldWriter& InOut) : Out(InOut) {}

		void Must(std::uint16_t) {}
		void Check(bool) {}
		void CheckNames(bool) {}

		void Bool(std::uint16_t Tag, bool Value) { Out.WriteBool(Tag, Value); }
		void Whole(std::uint16_t Tag, int Value, int, int) { Out.WriteInt32(Tag, Value); }
		void Count(std::uint16_t Tag, int Value) { Out.WriteInt32(Tag, Value); }
		void Minute(std::uint16_t Tag, std::int64_t Value) { Out.WriteInt64(Tag, Value); }
		void MinuteEitherWay(std::uint16_t Tag, std::int64_t Value) { Out.WriteInt64(Tag, Value); }
		void Cents(std::uint16_t Tag, std::int64_t Value) { Out.WriteInt64(Tag, Value); }
		void CentsEitherWay(std::uint16_t Tag, std::int64_t Value) { Out.WriteInt64(Tag, Value); }
		void Share(std::uint16_t Tag, float Value) { Out.WriteFloat(Tag, Value); }
		void Amount(std::uint16_t Tag, float Value) { Out.WriteFloat(Tag, Value); }
		void Amount(std::uint16_t Tag, double Value) { Out.WriteDouble(Tag, Value); }
		void Number(std::uint16_t Tag, float Value) { Out.WriteFloat(Tag, Value); }
		void Text(std::uint16_t Tag, const std::string& Value) { Out.WriteString(Tag, Value); }

		template <typename TBits>
		void Bits(std::uint16_t Tag, const TBits& Value)
		{
			Out.WriteUInt64(Tag, static_cast<std::uint64_t>(Value));
		}

		void NamedNumbers(std::uint16_t Tag, const char* Name, const float* Values, std::size_t HowMany)
		{
			Out.WriteObjectWith(Tag, [&](FFieldWriter& Entry)
			{
				Entry.WriteString(ListField::Name, Name);
				Entry.WriteFloats(ListField::Amount, Values, HowMany);
			});
		}

		template <typename TEnum, std::size_t Size>
		void Named(std::uint16_t Tag, const TEnum& Value, const char* const (&Names)[Size])
		{
			const std::size_t Index = static_cast<std::size_t>(Value);
			if (Index < Size)
			{
				Out.WriteString(Tag, Names[Index]);
			}
		}

		void Row(std::uint16_t Tag, int Index, const std::vector<std::string>& Names)
		{
			if (Index >= 0 && static_cast<std::size_t>(Index) < Names.size())
			{
				Out.WriteString(Tag, Names[static_cast<std::size_t>(Index)]);
			}
		}

		void RowOrNone(std::uint16_t Tag, int Index, const std::vector<std::string>& Names) { Row(Tag, Index, Names); }

		template <typename TBits, typename TNameAt>
		void NamedBits(std::uint16_t Tag, const TBits& Value, std::size_t HowMany, TNameAt&& NameAt)
		{
			for (std::size_t Index = 0; Index < HowMany; ++Index)
			{
				if (((static_cast<std::uint64_t>(Value) >> Index) & 1u) != 0)
				{
					Out.WriteString(Tag, NameAt(Index));
				}
			}
		}

		template <typename TValue, std::size_t Size>
		void NamedAmounts(std::uint16_t Tag, const TValue (&Values)[Size], const char* const (&Names)[Size], TValue Unnamed = TValue{})
		{
			for (std::size_t Index = 0; Index < Size; ++Index)
			{
				if (Values[Index] != Unnamed)
				{
					Out.WriteObjectWith(Tag, [&](FFieldWriter& Entry)
					{
						Entry.WriteString(ListField::Name, Names[Index]);
						Put(Entry, Values[Index]);
					});
				}
			}
		}

		template <typename TEach>
		void Object(std::uint16_t Tag, TEach&& Each)
		{
			Out.WriteObjectWith(Tag, [&Each](FFieldWriter& Inner)
			{
				FFieldsOut Fields(Inner);
				Each(Fields);
			});
		}

		template <typename T, typename TEach>
		void ObjectOrNone(std::uint16_t Tag, const T& Value, TEach&& Each)
		{
			Object(Tag, [&](FFieldsOut& Fields) { Each(Fields, Value); });
		}

		template <typename TModel, typename TWrite, typename TRead>
		void Model(std::uint16_t Tag, const TModel& Value, TWrite&& Write, TRead&&)
		{
			Out.WriteObjectWith(Tag, [&](FFieldWriter& Inner) { Write(Inner, Value); });
		}

		template <typename T, typename TEach>
		void List(std::uint16_t Tag, const std::vector<T>& Items, TEach&& Each)
		{
			for (const T& Item : Items)
			{
				Object(Tag, [&](FFieldsOut& Fields) { Each(Fields, Item); });
			}
		}

		template <typename T, std::size_t Size, typename TEach>
		void List(std::uint16_t Tag, const T (&Items)[Size], const int& Used, TEach&& Each)
		{
			const std::size_t HowMany = Used < 0 ? 0 : (static_cast<std::size_t>(Used) < Size ? static_cast<std::size_t>(Used) : Size);
			for (std::size_t Index = 0; Index < HowMany; ++Index)
			{
				Object(Tag, [&](FFieldsOut& Fields) { Each(Fields, Items[Index]); });
			}
		}

		template <typename T, std::size_t Size, typename TIsUsed, typename TEach>
		void Slots(std::uint16_t Tag, const T (&Items)[Size], TIsUsed&& IsUsed, TEach&& Each)
		{
			for (std::size_t Index = 0; Index < Size; ++Index)
			{
				if (IsUsed(Items[Index]))
				{
					Object(Tag, [&](FFieldsOut& Fields)
					{
						Fields.Count(ListField::Slot, static_cast<int>(Index));
						Each(Fields, Items[Index]);
					});
				}
			}
		}

	private:
		static void Put(FFieldWriter& Entry, int Value) { Entry.WriteInt32(ListField::Amount, Value); }
		static void Put(FFieldWriter& Entry, float Value) { Entry.WriteFloat(ListField::Amount, Value); }
		static void Put(FFieldWriter& Entry, double Value) { Entry.WriteDouble(ListField::Amount, Value); }

		FFieldWriter& Out;
	};

	// ---- Reading ----

	class FFieldsIn
	{
	public:
		static constexpr bool bReading = true;

		explicit FFieldsIn(const FFieldReader& InFrom) : From(InFrom), bGood(InFrom.IsValid()) {}

		// False once anything read was damaged: refuse the section.
		bool IsGood() const { return bGood; }

		// False once a name was read that the game no longer knows, or a row its tables no
		// longer have. The section is fine; what the name belonged to is left out.
		bool KnowsEveryName() const { return bKnown; }

		// A field every save has. Without it, bytes that belong to something else would load
		// as a fresh start.
		void Must(std::uint16_t Tag) { Check(From.Has(Tag)); }

		// Anything else that has to hold for the section to be loaded.
		void Check(bool bOk) { bGood = bGood && bOk; }
		void CheckNames(bool bOk) { bKnown = bKnown && bOk; }

		void Bool(std::uint16_t Tag, bool& Value) { From.ReadBool(Tag, Value); }

		void Whole(std::uint16_t Tag, int& Value, int Lowest, int Highest)
		{
			std::int32_t Saved = Value;
			if (From.ReadInt32(Tag, Saved))
			{
				Check(Saved >= Lowest && Saved <= Highest);
				Value = Saved;
			}
		}

		// Bags, visits, numbers handed out: 0 or more.
		void Count(std::uint16_t Tag, int& Value) { Whole(Tag, Value, 0, Limits::HighestCount); }

		void Minute(std::uint16_t Tag, std::int64_t& Value) { Big(Tag, Value, 0, Limits::HighestMinute); }
		void MinuteEitherWay(std::uint16_t Tag, std::int64_t& Value) { Big(Tag, Value, -Limits::HighestMinute, Limits::HighestMinute); }
		void Cents(std::uint16_t Tag, std::int64_t& Value) { Big(Tag, Value, 0, Limits::HighestCents); }
		void CentsEitherWay(std::uint16_t Tag, std::int64_t& Value) { Big(Tag, Value, -Limits::HighestCents, Limits::HighestCents); }

		// A share of 1 that other numbers are multiplied by.
		void Share(std::uint16_t Tag, float& Value)
		{
			From.ReadFloat(Tag, Value);
			Check(Value >= 0.f && Value <= Limits::HighestShare); // written so that a NaN fails
		}

		void Amount(std::uint16_t Tag, float& Value)
		{
			From.ReadFloat(Tag, Value);
			Check(Limits::IsAmount(Value));
		}

		void Amount(std::uint16_t Tag, double& Value)
		{
			From.ReadDouble(Tag, Value);
			Check(Limits::IsAmount(Value));
		}

		void Number(std::uint16_t Tag, float& Value)
		{
			From.ReadFloat(Tag, Value);
			Check(Limits::IsNumber(Value));
		}

		void Text(std::uint16_t Tag, std::string& Value) { From.ReadString(Tag, Value); }

		// A random stream's state, one bit per something, or the game's own number for a place.
		template <typename TBits>
		void Bits(std::uint16_t Tag, TBits& Value)
		{
			std::uint64_t Saved = static_cast<std::uint64_t>(Value);
			From.ReadUInt64(Tag, Saved);
			Check(Saved <= static_cast<std::uint64_t>(std::numeric_limits<TBits>::max()));
			Value = static_cast<TBits>(Saved);
		}

		// A run of exactly HowMany numbers under a name. Every save has each one.
		void NamedNumbers(std::uint16_t Tag, const char* Name, float* Values, std::size_t HowMany)
		{
			bool bFound = false;
			for (const FFieldReader& Saved : From.ReadObjects(Tag))
			{
				std::string SavedName;
				if (Saved.ReadString(ListField::Name, SavedName) && SameRowName(SavedName, Name))
				{
					bFound = Saved.ReadFloats(ListField::Amount, Values, HowMany) == static_cast<std::int64_t>(HowMany);
				}
			}
			Check(bFound);
			for (std::size_t Index = 0; Index < HowMany; ++Index)
			{
				Check(Limits::IsNumber(Values[Index]));
			}
		}

		// One of a model's named kinds, such as a role.
		template <typename TEnum, std::size_t Size>
		void Named(std::uint16_t Tag, TEnum& Value, const char* const (&Names)[Size])
		{
			std::string Name;
			if (From.ReadString(Tag, Name))
			{
				const int Index = IndexOfName(Names, Size, Name);
				CheckNames(Index >= 0);
				Value = Index >= 0 ? static_cast<TEnum>(Index) : Value;
			}
		}

		// The number of a data table row, which the save keeps by the row's name. -1 for none,
		// and for a row the table no longer has: what it belonged to is then left out.
		void Row(std::uint16_t Tag, int& Index, const std::vector<std::string>& Names)
		{
			std::string Name;
			const bool bSaved = From.ReadString(Tag, Name);
			Index = bSaved ? IndexOfName(Names, Name) : -1;
			CheckNames(!bSaved || Index >= 0);
		}

		// The same, but what it belonged to stays, with no row.
		void RowOrNone(std::uint16_t Tag, int& Index, const std::vector<std::string>& Names)
		{
			std::string Name;
			Index = From.ReadString(Tag, Name) ? IndexOfName(Names, Name) : -1;
		}

		// One bit per name. A name the game no longer knows loses its bit.
		template <typename TBits, typename TNameAt>
		void NamedBits(std::uint16_t Tag, TBits& Value, std::size_t HowMany, TNameAt&& NameAt)
		{
			for (const std::string& Name : From.ReadStrings(Tag))
			{
				for (std::size_t Index = 0; Index < HowMany; ++Index)
				{
					if (SameRowName(NameAt(Index), Name))
					{
						Value = static_cast<TBits>(Value | (TBits{ 1 } << Index));
					}
				}
			}
		}

		// One number per name, such as the heat each event has added. A name the game no
		// longer knows is left out, and one the save doesn't have, which may be newer than the
		// save, gets Unnamed.
		template <typename TValue, std::size_t Size>
		void NamedAmounts(std::uint16_t Tag, TValue (&Values)[Size], const char* const (&Names)[Size], TValue Unnamed = TValue{})
		{
			for (TValue& Value : Values)
			{
				Value = Unnamed;
			}
			for (const FFieldReader& Saved : From.ReadObjects(Tag))
			{
				std::string Name;
				TValue Value{};
				Saved.ReadString(ListField::Name, Name);
				Check(Saved.IsValid() && Get(Saved, Value));
				const int Index = IndexOfName(Names, Size, Name);
				if (Index >= 0)
				{
					Values[Index] = Value;
				}
			}
		}

		// A model inside this one. Missing, it keeps its defaults.
		template <typename TEach>
		void Object(std::uint16_t Tag, TEach&& Each)
		{
			FFieldReader Inner;
			if (From.ReadObject(Tag, Inner))
			{
				FFieldsIn Fields(Inner);
				Each(Fields);
				Check(Fields.IsGood());
				CheckNames(Fields.KnowsEveryName());
			}
		}

		// The same for a model that can also be nothing: naming something the game no longer
		// has, it is as good as none, and what it is in stays.
		template <typename T, typename TEach>
		void ObjectOrNone(std::uint16_t Tag, T& Value, TEach&& Each)
		{
			FFieldReader Inner;
			if (From.ReadObject(Tag, Inner))
			{
				FFieldsIn Fields(Inner);
				Each(Fields, Value);
				Check(Fields.IsGood());
				if (!Fields.KnowsEveryName())
				{
					Value = T{};
				}
			}
		}

		// A model that already has a Write and a Read function of its own, such as a bag.
		// Every save has it.
		template <typename TModel, typename TWrite, typename TRead>
		void Model(std::uint16_t Tag, TModel& Value, TWrite&&, TRead&& Read)
		{
			FFieldReader Inner;
			std::string Problem;
			Check(From.ReadObject(Tag, Inner) && Read(Inner, Value, Problem));
		}

		// Every copy of a repeated field, in order. An entry with a name the game no longer
		// knows is left out, and the rest load.
		template <typename T, typename TEach>
		void List(std::uint16_t Tag, std::vector<T>& Items, TEach&& Each)
		{
			for (const FFieldReader& Saved : From.ReadObjects(Tag))
			{
				T Item{};
				if (Entry(Saved, Item, Each))
				{
					Items.push_back(std::move(Item));
				}
			}
		}

		// The same into a fixed array that says how many of it are used. A save that holds more
		// than fits is refused: never lower the array's size.
		template <typename T, std::size_t Size, typename TEach>
		void List(std::uint16_t Tag, T (&Items)[Size], int& Used, TEach&& Each)
		{
			const std::vector<FFieldReader> All = From.ReadObjects(Tag);
			Check(All.size() <= Size);
			Used = 0;
			for (const FFieldReader& Saved : All)
			{
				T Item{};
				if (Entry(Saved, Item, Each) && static_cast<std::size_t>(Used) < Size)
				{
					Items[Used++] = Item;
				}
			}
		}

		// Things that each keep their own place in a fixed row of places, with gaps.
		template <typename T, std::size_t Size, typename TIsUsed, typename TEach>
		void Slots(std::uint16_t Tag, T (&Items)[Size], TIsUsed&& IsUsed, TEach&& Each)
		{
			bool bTaken[Size] = {};
			for (const FFieldReader& Saved : From.ReadObjects(Tag))
			{
				std::int32_t Slot = -1;
				Check(Saved.ReadInt32(ListField::Slot, Slot) && Slot >= 0 && static_cast<std::size_t>(Slot) < Size && !bTaken[Slot]);
				if (!bGood)
				{
					return;
				}
				bTaken[Slot] = true;
				T Item{};
				if (Entry(Saved, Item, Each))
				{
					Check(IsUsed(Item));
					Items[Slot] = std::move(Item);
				}
			}
		}

	private:
		// True if the entry is good and the game still knows everything it names.
		template <typename T, typename TEach>
		bool Entry(const FFieldReader& Saved, T& Item, TEach& Each)
		{
			FFieldsIn Fields(Saved);
			Each(Fields, Item);
			Check(Fields.IsGood());
			return Fields.IsGood() && Fields.KnowsEveryName();
		}

		void Big(std::uint16_t Tag, std::int64_t& Value, std::int64_t Lowest, std::int64_t Highest)
		{
			From.ReadInt64(Tag, Value);
			Check(Value >= Lowest && Value <= Highest);
		}

		static bool Get(const FFieldReader& Saved, int& Value) { return Saved.ReadInt32(ListField::Amount, Value) && Limits::IsCount(Value); }
		static bool Get(const FFieldReader& Saved, float& Value) { return Saved.ReadFloat(ListField::Amount, Value) && Limits::IsNumber(Value); }
		static bool Get(const FFieldReader& Saved, double& Value) { return Saved.ReadDouble(ListField::Amount, Value) && Limits::IsNumber(Value); }

		const FFieldReader& From;
		bool bGood = false;
		bool bKnown = true;
	};

	// ---- Whole sections ----

	// Writes a model as a section, through its list of fields.
	template <typename TModel, typename TList>
	FSection WriteSectionWith(std::uint16_t Version, const TModel& Model, TList&& List)
	{
		FFieldWriter Out;
		FFieldsOut Fields(Out);
		List(Fields, Model);
		return FinishSection(Version, Out);
	}

	// Reads one back. What names it in the message for the player, such as "gear". False, with
	// OutProblem set and Out left as it was, if the section is damaged or from a newer game.
	template <typename TModel, typename TList>
	bool ReadSectionWith(const FSection& Section, std::uint16_t Version, const char* What, TModel& Out, std::string& OutProblem, TList&& List)
	{
		FFieldReader In;
		if (!OpenSection(Section, Version, What, In, OutProblem))
		{
			return false;
		}
		TModel Model{};
		FFieldsIn Fields(In);
		List(Fields, Model);
		if (!Fields.IsGood())
		{
			OutProblem = std::string("The ") + What + " in the save is damaged.";
			return false;
		}
		Out = std::move(Model);
		return true;
	}
}
