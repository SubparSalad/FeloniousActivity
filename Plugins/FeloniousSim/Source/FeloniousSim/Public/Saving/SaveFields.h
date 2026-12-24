// Tagged fields: how one section of a save file stores its values.
//
// Every value is written with a field number (its "tag") and its type, like a
// labelled box. Reading looks boxes up by number, so:
//   - a new field can be added at any time, and old saves simply don't have it
//     (the value keeps its default);
//   - a field that is no longer written is skipped by newer code;
//   - a field number is never reused for something else, even after the field is gone.
//
// A field number may appear more than once: that is how lists are saved (one
// copy per item). Reading a single value takes the last copy; the list readers
// return every copy, in order.
//
// Plain C++ with no Unreal headers, so the automated tests can run it without the engine.

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace SaveSim
{
	using FBytes = std::vector<std::uint8_t>;

	// The type of a saved value. These numbers are written into save files: never change one.
	enum class EFieldType : std::uint8_t
	{
		Bool = 1,
		Int32 = 2,
		Int64 = 3,
		UInt64 = 4,
		Float = 5,
		String = 6,     // UTF-8 text
		Object = 7,     // a nested set of fields
		FloatList = 8,  // a run of floats, such as the plant's 24-hour light history
		Double = 9,
	};

	// Builds the bytes of one section (or of a nested object).
	class FFieldWriter
	{
	public:
		void WriteBool(std::uint16_t Tag, bool Value);
		void WriteInt32(std::uint16_t Tag, std::int32_t Value);
		void WriteInt64(std::uint16_t Tag, std::int64_t Value);
		void WriteUInt64(std::uint16_t Tag, std::uint64_t Value);
		void WriteFloat(std::uint16_t Tag, float Value);
		void WriteDouble(std::uint16_t Tag, double Value);
		void WriteString(std::uint16_t Tag, const std::string& Value);
		void WriteFloats(std::uint16_t Tag, const float* Values, std::size_t Count);
		void WriteObject(std::uint16_t Tag, const FFieldWriter& Object);

		// The same, written straight into this one instead of into a writer of its own that is
		// then copied: Write(Inner) writes the object's fields. Quicker for anything a section
		// has many of.
		template <typename TWrite>
		void WriteObjectWith(std::uint16_t Tag, TWrite&& Write)
		{
			const std::size_t Start = BeginObject(Tag);
			Write(*this);
			EndObject(Start);
		}

		const FBytes& Bytes() const { return Data; }
		FBytes TakeBytes() { return std::move(Data); }

	private:
		// Adds a field's header and Size bytes for its value, and says where the value goes.
		std::uint8_t* BeginField(std::uint16_t Tag, EFieldType Type, std::size_t Size);
		std::size_t BeginObject(std::uint16_t Tag); // where the object's own bytes start
		void EndObject(std::size_t Start);          // fills in its size, now that it is known
		FBytes Data;
	};

	// Reads the fields of one section (or of a nested object).
	// Each getter returns false, and leaves Out alone, when the field is missing
	// or was saved as a different type, so the caller's default stays in place.
	class FFieldReader
	{
	public:
		FFieldReader() = default;
		explicit FFieldReader(FBytes InBytes);
		FFieldReader(const std::uint8_t* InBytes, std::size_t Size);

		// False when the bytes don't hold whole fields (a damaged or cut-off section).
		bool IsValid() const { return bValid; }

		bool Has(std::uint16_t Tag) const;
		bool ReadBool(std::uint16_t Tag, bool& Out) const;
		bool ReadInt32(std::uint16_t Tag, std::int32_t& Out) const;
		bool ReadInt64(std::uint16_t Tag, std::int64_t& Out) const;
		bool ReadUInt64(std::uint16_t Tag, std::uint64_t& Out) const;
		bool ReadFloat(std::uint16_t Tag, float& Out) const;
		bool ReadDouble(std::uint16_t Tag, double& Out) const;
		bool ReadString(std::uint16_t Tag, std::string& Out) const;
		bool ReadObject(std::uint16_t Tag, FFieldReader& Out) const;

		// Copies up to Capacity floats into Out. Returns how many the save held
		// (which may be more or fewer than Capacity), or -1 if the field is missing.
		std::int64_t ReadFloats(std::uint16_t Tag, float* Out, std::size_t Capacity) const;

		// Every copy of a repeated field, in the order they were written.
		std::vector<std::string> ReadStrings(std::uint16_t Tag) const;
		std::vector<FFieldReader> ReadObjects(std::uint16_t Tag) const;

		// How many fields the section holds, every copy counted.
		std::size_t FieldCount() const { return Fields.size(); }

	private:
		struct FField
		{
			std::uint16_t Tag = 0;
			EFieldType Type = EFieldType::Bool;
			std::size_t Offset = 0;
			std::size_t Size = 0;
		};

		void Parse();
		const FField* FindLast(std::uint16_t Tag, EFieldType Type, std::size_t RequiredSize) const;

		FBytes Data;
		std::vector<FField> Fields;
		bool bValid = false;
	};
}
