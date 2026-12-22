// A small JSON writer for the prototype's answers.
//
// Numbers with a decimal point are written from whole-number arithmetic (Fixed), never by
// printf's %g, so the native build and the browser build print the very same characters.

#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace Proto
{
	inline std::string JsonQuote(const std::string& Text)
	{
		std::string Out = "\"";
		for (const char Char : Text)
		{
			const unsigned char Byte = static_cast<unsigned char>(Char);
			switch (Char)
			{
			case '"': Out += "\\\""; break;
			case '\\': Out += "\\\\"; break;
			case '\n': Out += "\\n"; break;
			case '\r': Out += "\\r"; break;
			case '\t': Out += "\\t"; break;
			default:
				if (Byte < 0x20)
				{
					char Buffer[8];
					std::snprintf(Buffer, sizeof(Buffer), "\\u%04x", static_cast<unsigned>(Byte));
					Out += Buffer;
				}
				else
				{
					Out += Char;
				}
			}
		}
		Out += '"';
		return Out;
	}

	// A number with up to Decimals places, with trailing zeros dropped: 3.5, 7, 0.04.
	// Anything that isn't a real number is written as 0.
	inline std::string FixedText(double Value, int Decimals)
	{
		if (!std::isfinite(Value))
		{
			return "0";
		}
		double Scale = 1.0;
		for (int Place = 0; Place < Decimals; ++Place)
		{
			Scale *= 10.0;
		}
		const double Scaled = Value * Scale;
		if (std::fabs(Scaled) > 9.0e17)
		{
			return "0";
		}
		long long Whole = std::llround(Scaled);
		const bool bNegative = Whole < 0;
		if (bNegative)
		{
			Whole = -Whole;
		}
		std::string Digits = std::to_string(Whole);
		while (static_cast<int>(Digits.size()) <= Decimals)
		{
			Digits.insert(Digits.begin(), '0');
		}
		std::string Out = Digits.substr(0, Digits.size() - static_cast<size_t>(Decimals));
		std::string Fraction = Digits.substr(Digits.size() - static_cast<size_t>(Decimals));
		while (!Fraction.empty() && Fraction.back() == '0')
		{
			Fraction.pop_back();
		}
		if (!Fraction.empty())
		{
			Out += "." + Fraction;
		}
		return bNegative && Out != "0" ? "-" + Out : Out;
	}

	class FJson
	{
	public:
		const std::string& Text() const { return Out; }

		// ---- Inside an object: every call takes the key.
		FJson& Object(const char* Key) { return Open(Key, '{'); }
		FJson& Array(const char* Key) { return Open(Key, '['); }
		FJson& Str(const char* Key, const std::string& Value) { return KeyThen(Key, JsonQuote(Value)); }
		FJson& Int(const char* Key, long long Value) { return KeyThen(Key, std::to_string(Value)); }
		FJson& Fixed(const char* Key, double Value, int Decimals) { return KeyThen(Key, FixedText(Value, Decimals)); }
		FJson& Bool(const char* Key, bool bValue) { return KeyThen(Key, bValue ? "true" : "false"); }
		FJson& Null(const char* Key) { return KeyThen(Key, "null"); }
		FJson& Raw(const char* Key, const std::string& Json) { return KeyThen(Key, Json); }

		// ---- Inside an array, or at the very start.
		FJson& Object() { return Open(nullptr, '{'); }
		FJson& Array() { return Open(nullptr, '['); }
		FJson& StrItem(const std::string& Value) { return KeyThen(nullptr, JsonQuote(Value)); }
		FJson& IntItem(long long Value) { return KeyThen(nullptr, std::to_string(Value)); }
		FJson& RawItem(const std::string& Json) { return KeyThen(nullptr, Json); }

		FJson& Close()
		{
			Out += Closers.back();
			Closers.pop_back();
			First.pop_back();
			return *this;
		}

	private:
		std::string Out;
		std::vector<char> Closers;
		std::vector<bool> First;

		void Separate(const char* Key)
		{
			if (!First.empty())
			{
				if (!First.back())
				{
					Out += ',';
				}
				First.back() = false;
			}
			if (Key != nullptr)
			{
				Out += JsonQuote(Key);
				Out += ':';
			}
		}

		FJson& Open(const char* Key, char Bracket)
		{
			Separate(Key);
			Out += Bracket;
			Closers.push_back(Bracket == '{' ? '}' : ']');
			First.push_back(true);
			return *this;
		}

		FJson& KeyThen(const char* Key, const std::string& Value)
		{
			Separate(Key);
			Out += Value;
			return *this;
		}
	};
}
