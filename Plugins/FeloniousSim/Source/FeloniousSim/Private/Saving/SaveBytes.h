// Little helpers that write and read numbers as bytes in a fixed order
// (least significant byte first), so a save made on one computer reads the
// same on any other. Private to the saving code.

#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace SaveSim::Bytes
{
	// The bytes of a number, and then all of them added at once. Adding them one by one
	// asks for each whether the list still has room, and a save has a million of them.
	template <typename TNumber>
	inline void SetNumber(std::uint8_t* To, TNumber Value)
	{
		for (std::size_t Index = 0; Index < sizeof(TNumber); ++Index)
		{
			To[Index] = static_cast<std::uint8_t>((Value >> (8 * Index)) & 0xFFu);
		}
	}

	template <typename TNumber>
	inline void PutNumber(std::vector<std::uint8_t>& Out, TNumber Value)
	{
		std::uint8_t Raw[sizeof(TNumber)];
		SetNumber(Raw, Value);
		Out.insert(Out.end(), Raw, Raw + sizeof(TNumber));
	}

	inline void PutU8(std::vector<std::uint8_t>& Out, std::uint8_t Value) { Out.push_back(Value); }
	inline void PutU16(std::vector<std::uint8_t>& Out, std::uint16_t Value) { PutNumber(Out, Value); }
	inline void PutU32(std::vector<std::uint8_t>& Out, std::uint32_t Value) { PutNumber(Out, Value); }
	inline void PutU64(std::vector<std::uint8_t>& Out, std::uint64_t Value) { PutNumber(Out, Value); }

	inline void PutBytes(std::vector<std::uint8_t>& Out, const std::uint8_t* Data, std::size_t Size)
	{
		if (Size > 0)
		{
			Out.insert(Out.end(), Data, Data + Size);
		}
	}

	inline std::uint32_t FloatBits(float Value)
	{
		std::uint32_t Bits = 0;
		std::memcpy(&Bits, &Value, sizeof(Bits));
		return Bits;
	}

	inline float FloatFromBits(std::uint32_t Bits)
	{
		float Value = 0.f;
		std::memcpy(&Value, &Bits, sizeof(Value));
		return Value;
	}

	inline std::uint64_t DoubleBits(double Value)
	{
		std::uint64_t Bits = 0;
		std::memcpy(&Bits, &Value, sizeof(Bits));
		return Bits;
	}

	inline double DoubleFromBits(std::uint64_t Bits)
	{
		double Value = 0.0;
		std::memcpy(&Value, &Bits, sizeof(Value));
		return Value;
	}

	// Reads numbers from a run of bytes. Every read checks that the bytes are
	// there first; once a read runs past the end, the cursor is marked bad and
	// every later read returns zero, so damaged data can never read out of bounds.
	class FCursor
	{
	public:
		FCursor(const std::uint8_t* InData, std::size_t InSize)
			: Data(InData), Size(InSize)
		{
		}

		bool Ok() const { return bOk; }
		std::size_t Position() const { return Pos; }
		std::size_t Remaining() const { return bOk ? Size - Pos : 0; }
		bool AtEnd() const { return bOk && Pos == Size; }
		const std::uint8_t* Here() const { return Data + Pos; }

		bool Skip(std::size_t Count)
		{
			if (!Has(Count))
			{
				return false;
			}
			Pos += Count;
			return true;
		}

		std::uint8_t U8()
		{
			if (!Has(1))
			{
				return 0;
			}
			return Data[Pos++];
		}

		std::uint16_t U16()
		{
			if (!Has(2))
			{
				return 0;
			}
			const std::uint16_t Value = static_cast<std::uint16_t>(Data[Pos] | (Data[Pos + 1] << 8));
			Pos += 2;
			return Value;
		}

		std::uint32_t U32()
		{
			if (!Has(4))
			{
				return 0;
			}
			std::uint32_t Value = 0;
			for (int Index = 3; Index >= 0; --Index)
			{
				Value = (Value << 8) | Data[Pos + static_cast<std::size_t>(Index)];
			}
			Pos += 4;
			return Value;
		}

		std::uint64_t U64()
		{
			if (!Has(8))
			{
				return 0;
			}
			std::uint64_t Value = 0;
			for (int Index = 7; Index >= 0; --Index)
			{
				Value = (Value << 8) | Data[Pos + static_cast<std::size_t>(Index)];
			}
			Pos += 8;
			return Value;
		}

	private:
		bool Has(std::size_t Count)
		{
			if (!bOk || Count > Size - Pos)
			{
				bOk = false;
				return false;
			}
			return true;
		}

		const std::uint8_t* Data = nullptr;
		std::size_t Size = 0;
		std::size_t Pos = 0;
		bool bOk = true;
	};
}
