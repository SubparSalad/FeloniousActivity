// Tagged fields. See SaveFields.h.
//
// Each field is stored as:
//   tag   2 bytes
//   type  1 byte
//   size  4 bytes, the number of value bytes that follow
//   value
// Because every field says its own size, code that doesn't know a field (or a
// whole type of field, added in a later version) can step over it safely.

#include "Saving/SaveFields.h"

#include "SaveBytes.h"

#include <cstring>

namespace SaveSim
{
	namespace
	{
		constexpr std::size_t FieldHeaderSize = 2 + 1 + 4;

		bool IsKnownType(std::uint8_t Type)
		{
			return Type >= static_cast<std::uint8_t>(EFieldType::Bool) && Type <= static_cast<std::uint8_t>(EFieldType::Double);
		}
	}

	// ---- Writing ----

	// Header and value are added in one go and filled in where they are: adding them one after
	// the other asks twice for every field whether there is still room, and a full save has some 200,000.
	std::uint8_t* FFieldWriter::BeginField(std::uint16_t Tag, EFieldType Type, std::size_t Size)
	{
		// Most writers take a few hundred bytes. Starting with room for that saves growing seven times over.
		if (Data.capacity() == 0)
		{
			Data.reserve(1024);
		}
		const std::size_t At = Data.size();
		Data.resize(At + FieldHeaderSize + Size);
		std::uint8_t* const Field = Data.data() + At;
		Bytes::SetNumber(Field, Tag);
		Field[2] = static_cast<std::uint8_t>(Type);
		Bytes::SetNumber(Field + 3, static_cast<std::uint32_t>(Size));
		return Field + FieldHeaderSize;
	}

	std::size_t FFieldWriter::BeginObject(std::uint16_t Tag)
	{
		BeginField(Tag, EFieldType::Object, 0);
		return Data.size();
	}

	void FFieldWriter::EndObject(std::size_t Start)
	{
		Bytes::SetNumber(Data.data() + Start - 4, static_cast<std::uint32_t>(Data.size() - Start));
	}

	void FFieldWriter::WriteBool(std::uint16_t Tag, bool Value)
	{
		*BeginField(Tag, EFieldType::Bool, 1) = Value ? 1 : 0;
	}

	void FFieldWriter::WriteInt32(std::uint16_t Tag, std::int32_t Value)
	{
		Bytes::SetNumber(BeginField(Tag, EFieldType::Int32, 4), static_cast<std::uint32_t>(Value));
	}

	void FFieldWriter::WriteInt64(std::uint16_t Tag, std::int64_t Value)
	{
		Bytes::SetNumber(BeginField(Tag, EFieldType::Int64, 8), static_cast<std::uint64_t>(Value));
	}

	void FFieldWriter::WriteUInt64(std::uint16_t Tag, std::uint64_t Value)
	{
		Bytes::SetNumber(BeginField(Tag, EFieldType::UInt64, 8), Value);
	}

	void FFieldWriter::WriteFloat(std::uint16_t Tag, float Value)
	{
		Bytes::SetNumber(BeginField(Tag, EFieldType::Float, 4), Bytes::FloatBits(Value));
	}

	void FFieldWriter::WriteDouble(std::uint16_t Tag, double Value)
	{
		Bytes::SetNumber(BeginField(Tag, EFieldType::Double, 8), Bytes::DoubleBits(Value));
	}

	void FFieldWriter::WriteString(std::uint16_t Tag, const std::string& Value)
	{
		std::uint8_t* const To = BeginField(Tag, EFieldType::String, Value.size());
		if (!Value.empty())
		{
			std::memcpy(To, Value.data(), Value.size());
		}
	}

	void FFieldWriter::WriteFloats(std::uint16_t Tag, const float* Values, std::size_t Count)
	{
		std::uint8_t* const To = BeginField(Tag, EFieldType::FloatList, Count * 4);
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			Bytes::SetNumber(To + Index * 4, Bytes::FloatBits(Values[Index]));
		}
	}

	void FFieldWriter::WriteObject(std::uint16_t Tag, const FFieldWriter& Object)
	{
		const std::size_t Size = Object.Data.size();
		std::uint8_t* const To = BeginField(Tag, EFieldType::Object, Size);
		if (Size > 0)
		{
			std::memcpy(To, Object.Data.data(), Size);
		}
	}

	// ---- Reading ----

	FFieldReader::FFieldReader(FBytes InBytes)
		: Data(std::move(InBytes))
	{
		Parse();
	}

	FFieldReader::FFieldReader(const std::uint8_t* InBytes, std::size_t Size)
	{
		if (Size > 0)
		{
			Data.assign(InBytes, InBytes + Size);
		}
		Parse();
	}

	void FFieldReader::Parse()
	{
		Fields.clear();
		Bytes::FCursor Cursor(Data.data(), Data.size());
		while (Cursor.Remaining() > 0)
		{
			if (Cursor.Remaining() < FieldHeaderSize)
			{
				bValid = false;
				Fields.clear();
				return;
			}
			FField Field;
			Field.Tag = Cursor.U16();
			const std::uint8_t Type = Cursor.U8();
			Field.Size = Cursor.U32();
			Field.Offset = Cursor.Position();
			if (!Cursor.Skip(Field.Size))
			{
				bValid = false;
				Fields.clear();
				return;
			}
			// A type this code doesn't know comes from a newer version of the game:
			// step over it, as with any field it doesn't use.
			if (IsKnownType(Type))
			{
				Field.Type = static_cast<EFieldType>(Type);
				Fields.push_back(Field);
			}
		}
		bValid = true;
	}

	const FFieldReader::FField* FFieldReader::FindLast(std::uint16_t Tag, EFieldType Type, std::size_t RequiredSize) const
	{
		for (auto It = Fields.rbegin(); It != Fields.rend(); ++It)
		{
			if (It->Tag == Tag)
			{
				// The last copy decides. If it has the wrong type or size, the field
				// counts as missing rather than reading something else.
				if (It->Type != Type || (RequiredSize != 0 && It->Size != RequiredSize))
				{
					return nullptr;
				}
				return &*It;
			}
		}
		return nullptr;
	}

	bool FFieldReader::Has(std::uint16_t Tag) const
	{
		for (const FField& Field : Fields)
		{
			if (Field.Tag == Tag)
			{
				return true;
			}
		}
		return false;
	}

	bool FFieldReader::ReadBool(std::uint16_t Tag, bool& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::Bool, 1);
		if (Field == nullptr)
		{
			return false;
		}
		Out = Data[Field->Offset] != 0;
		return true;
	}

	bool FFieldReader::ReadInt32(std::uint16_t Tag, std::int32_t& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::Int32, 4);
		if (Field == nullptr)
		{
			return false;
		}
		Bytes::FCursor Cursor(Data.data() + Field->Offset, Field->Size);
		Out = static_cast<std::int32_t>(Cursor.U32());
		return true;
	}

	bool FFieldReader::ReadInt64(std::uint16_t Tag, std::int64_t& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::Int64, 8);
		if (Field == nullptr)
		{
			return false;
		}
		Bytes::FCursor Cursor(Data.data() + Field->Offset, Field->Size);
		Out = static_cast<std::int64_t>(Cursor.U64());
		return true;
	}

	bool FFieldReader::ReadUInt64(std::uint16_t Tag, std::uint64_t& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::UInt64, 8);
		if (Field == nullptr)
		{
			return false;
		}
		Bytes::FCursor Cursor(Data.data() + Field->Offset, Field->Size);
		Out = Cursor.U64();
		return true;
	}

	bool FFieldReader::ReadFloat(std::uint16_t Tag, float& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::Float, 4);
		if (Field == nullptr)
		{
			return false;
		}
		Bytes::FCursor Cursor(Data.data() + Field->Offset, Field->Size);
		Out = Bytes::FloatFromBits(Cursor.U32());
		return true;
	}

	bool FFieldReader::ReadDouble(std::uint16_t Tag, double& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::Double, 8);
		if (Field == nullptr)
		{
			return false;
		}
		Bytes::FCursor Cursor(Data.data() + Field->Offset, Field->Size);
		Out = Bytes::DoubleFromBits(Cursor.U64());
		return true;
	}

	bool FFieldReader::ReadString(std::uint16_t Tag, std::string& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::String, 0);
		if (Field == nullptr)
		{
			return false;
		}
		Out.assign(reinterpret_cast<const char*>(Data.data() + Field->Offset), Field->Size);
		return true;
	}

	bool FFieldReader::ReadObject(std::uint16_t Tag, FFieldReader& Out) const
	{
		const FField* Field = FindLast(Tag, EFieldType::Object, 0);
		if (Field == nullptr)
		{
			return false;
		}
		Out = FFieldReader(Data.data() + Field->Offset, Field->Size);
		return true;
	}

	std::int64_t FFieldReader::ReadFloats(std::uint16_t Tag, float* Out, std::size_t Capacity) const
	{
		const FField* Field = FindLast(Tag, EFieldType::FloatList, 0);
		if (Field == nullptr || Field->Size % 4 != 0)
		{
			return -1;
		}
		const std::size_t Count = Field->Size / 4;
		Bytes::FCursor Cursor(Data.data() + Field->Offset, Field->Size);
		for (std::size_t Index = 0; Index < Count && Index < Capacity; ++Index)
		{
			Out[Index] = Bytes::FloatFromBits(Cursor.U32());
		}
		return static_cast<std::int64_t>(Count);
	}

	std::vector<std::string> FFieldReader::ReadStrings(std::uint16_t Tag) const
	{
		std::vector<std::string> Result;
		for (const FField& Field : Fields)
		{
			if (Field.Tag == Tag && Field.Type == EFieldType::String)
			{
				Result.emplace_back(reinterpret_cast<const char*>(Data.data() + Field.Offset), Field.Size);
			}
		}
		return Result;
	}

	std::vector<FFieldReader> FFieldReader::ReadObjects(std::uint16_t Tag) const
	{
		std::vector<FFieldReader> Result;
		for (const FField& Field : Fields)
		{
			if (Field.Tag == Tag && Field.Type == EFieldType::Object)
			{
				Result.emplace_back(Data.data() + Field.Offset, Field.Size);
			}
		}
		return Result;
	}
}
