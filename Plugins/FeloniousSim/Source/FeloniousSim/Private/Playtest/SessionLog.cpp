// The session log's text. See SessionLog.h for what a line means.

#include "Playtest/SessionLog.h"

#include "../Saving/SaveLimits.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace SessionSim
{
	namespace
	{
		// ---- Text that may hold spaces, "=" and new lines ----

		bool NeedsEscape(char Character)
		{
			const unsigned char Byte = static_cast<unsigned char>(Character);
			return Byte <= 0x20 || Byte == 0x7F || Character == '=' || Character == '%' || Character == '#';
		}

		char HexDigit(unsigned int Value)
		{
			return "0123456789abcdef"[Value & 0xFu];
		}

		int FromHexDigit(char Digit)
		{
			if (Digit >= '0' && Digit <= '9')
			{
				return Digit - '0';
			}
			if (Digit >= 'a' && Digit <= 'f')
			{
				return Digit - 'a' + 10;
			}
			return Digit >= 'A' && Digit <= 'F' ? Digit - 'A' + 10 : -1;
		}

		std::string Escape(const std::string& Text)
		{
			std::string Out;
			Out.reserve(Text.size());
			for (const char Character : Text)
			{
				if (NeedsEscape(Character))
				{
					const unsigned int Byte = static_cast<unsigned char>(Character);
					Out += '%';
					Out += HexDigit(Byte >> 4);
					Out += HexDigit(Byte);
				}
				else
				{
					Out += Character;
				}
			}
			return Out;
		}

		bool Unescape(const std::string& Text, std::string& Out)
		{
			std::string Read;
			Read.reserve(Text.size());
			for (std::size_t Index = 0; Index < Text.size(); ++Index)
			{
				if (Text[Index] != '%')
				{
					Read += Text[Index];
					continue;
				}
				const int High = Index + 2 < Text.size() ? FromHexDigit(Text[Index + 1]) : -1;
				const int Low = Index + 2 < Text.size() ? FromHexDigit(Text[Index + 2]) : -1;
				if (High < 0 || Low < 0)
				{
					return false;
				}
				Read += static_cast<char>(static_cast<unsigned char>(High * 16 + Low));
				Index += 2;
			}
			Out = std::move(Read);
			return true;
		}

		// ---- Whole numbers ----

		bool TextToWhole(const std::string& Text, std::int64_t& Out)
		{
			const bool bNegative = !Text.empty() && Text[0] == '-';
			const std::size_t First = bNegative ? 1 : 0;
			if (Text.size() == First)
			{
				return false;
			}
			const std::uint64_t Limit = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()) + (bNegative ? 1u : 0u);
			std::uint64_t Value = 0;
			for (std::size_t Index = First; Index < Text.size(); ++Index)
			{
				if (Text[Index] < '0' || Text[Index] > '9')
				{
					return false;
				}
				const std::uint64_t Digit = static_cast<std::uint64_t>(Text[Index] - '0');
				if (Value > (Limit - Digit) / 10)
				{
					return false;
				}
				Value = Value * 10 + Digit;
			}
			// Written this way round so the smallest number of all doesn't overflow on the way.
			Out = bNegative ? (Value == 0 ? 0 : -static_cast<std::int64_t>(Value - 1) - 1) : static_cast<std::int64_t>(Value);
			return true;
		}

		bool ReadCount(const std::string& Text, std::int64_t& Out)
		{
			std::int64_t Value = 0;
			if (!TextToWhole(Text, Value) || Value < 0)
			{
				return false;
			}
			Out = Value;
			return true;
		}

		const std::string* Find(const FLine& Line, const char* Key)
		{
			for (const auto& [Name, Value] : Line.Details)
			{
				if (Name == Key)
				{
					return &Value;
				}
			}
			return nullptr;
		}

		FLine Make(const char* InKind)
		{
			FLine Line;
			Line.Kind = InKind;
			return Line;
		}

		// ---- Names for what the selling model reports ----

		// The model may grow kinds of event before this file hears of them, so an
		// unknown one gives null instead of a compile error.
		const char* KindOf(EconomySim::EEventType Type)
		{
			using EType = EconomySim::EEventType;
			switch (Type)
			{
			case EType::OrderTexted: return "Order.Requested";
			case EType::OrderDeclined: return "Order.Declined";
			case EType::OrderExpired: return "Order.Expired";
			case EType::VisitorArrived: return "Visitor.Arrived";
			case EType::VisitorLeft: return "Visitor.Left";
			case EType::HaggleStarted: return "Sale.Countered";
			case EType::SaleCompleted: return "Sale.Completed";
			case EType::WalkedAway: return "Sale.Lost";
			case EType::RentReminder: return "Rent.Reminder";
			case EType::BillPaid: return "Rent.Paid";
			case EType::BillMissed: return "Rent.Missed";
			case EType::Evicted: return "Demo.Ending.Evicted";
			case EType::DayEnded: return "Time.Day.Ended";
			case EType::WaitingAtDoor: return "Visitor.Waiting";
			case EType::Tipped: return "Sale.Tipped";
			case EType::CreditRepaid: return "Sale.Credit.Repaid";
			case EType::Referred: return "Regular.Referred";
			case EType::Remembered: return "Regular.Remembered";
			case EType::StoppedTexting: return "Regular.Stopped";
			case EType::GotSick: return "Regular.Sick";
			case EType::PreRollsSold: return "Sale.PreRolls";
			case EType::OfferedLess: return "Order.Offered";
			case EType::OfferAnswered: return "Order.Offer.Answered";
			case EType::ExtraTurnedDown: return "Sale.Extra.Refused";
			case EType::PushSettled: return "Sale.Push.Settled";
			default: return nullptr;
			}
		}

		constexpr const char* UnnamedEvent = "Selling.Event";

		// Why a sale went the way it did, for the report.
		const char* ReasonOf(EconomySim::ELine Line)
		{
			using ELine = EconomySim::ELine;
			switch (Line)
			{
			case ELine::Thanks: return "asking";
			case ELine::MetInMiddle: return "middle";
			case ELine::HeldPays: return "held";
			case ELine::HeldLeaves: return "held";
			case ELine::GotDiscount: return "theirs";
			case ELine::TooExpensive: return "price";
			case ELine::OfferTakes: return "takes";
			case ELine::OfferWaits: return "waits";
			default: return nullptr;
			}
		}

		template <typename FRow>
		void AddRow(FLine& Line, const char* Key, const std::vector<FRow>& Rows, int Index)
		{
			if (Index >= 0 && static_cast<std::size_t>(Index) < Rows.size())
			{
				Line.Text(Key, Rows[static_cast<std::size_t>(Index)].Name);
			}
		}
	}

	// ---- Details ----

	FLine& FLine::Text(const char* Key, const std::string& Value)
	{
		Details.emplace_back(Key, Value);
		return *this;
	}

	FLine& FLine::Whole(const char* Key, std::int64_t Value)
	{
		return Text(Key, std::to_string(Value));
	}

	FLine& FLine::Real(const char* Key, float Value)
	{
		return Text(Key, RealToText(Value));
	}

	FLine& FLine::Flag(const char* Key, bool bValue)
	{
		return Text(Key, bValue ? "yes" : "no");
	}

	FLine& FLine::Bytes(const char* Key, const SaveSim::FBytes& Value)
	{
		std::string Hex;
		Hex.reserve(Value.size() * 2);
		for (const std::uint8_t Byte : Value)
		{
			Hex += HexDigit(static_cast<unsigned int>(Byte) >> 4);
			Hex += HexDigit(Byte);
		}
		return Text(Key, Hex);
	}

	bool FLine::GetText(const char* Key, std::string& Out) const
	{
		const std::string* Value = Find(*this, Key);
		if (!Value)
		{
			return false;
		}
		Out = *Value;
		return true;
	}

	bool FLine::GetWhole(const char* Key, std::int64_t& Out) const
	{
		const std::string* Value = Find(*this, Key);
		return Value && TextToWhole(*Value, Out);
	}

	bool FLine::GetReal(const char* Key, float& Out) const
	{
		const std::string* Value = Find(*this, Key);
		return Value && TextToReal(*Value, Out);
	}

	bool FLine::GetFlag(const char* Key, bool& Out) const
	{
		const std::string* Value = Find(*this, Key);
		if (!Value || (*Value != "yes" && *Value != "no"))
		{
			return false;
		}
		Out = *Value == "yes";
		return true;
	}

	bool FLine::GetBytes(const char* Key, SaveSim::FBytes& Out) const
	{
		const std::string* Value = Find(*this, Key);
		if (!Value || Value->size() % 2 != 0)
		{
			return false;
		}
		SaveSim::FBytes Read;
		Read.reserve(Value->size() / 2);
		for (std::size_t Index = 0; Index < Value->size(); Index += 2)
		{
			const int High = FromHexDigit((*Value)[Index]);
			const int Low = FromHexDigit((*Value)[Index + 1]);
			if (High < 0 || Low < 0)
			{
				return false;
			}
			Read.push_back(static_cast<std::uint8_t>(High * 16 + Low));
		}
		Out = std::move(Read);
		return true;
	}

	// ---- Numbers with a decimal point ----

	std::string RealToText(float Value)
	{
		char Buffer[64];
		std::string Out;
		// The shortest of these that reads back as the same float: 0.35, not 0.349999994.
		// Nine digits are always enough for a float.
		for (int Digits = 6; Digits <= 9; ++Digits)
		{
			const int Length = std::snprintf(Buffer, sizeof(Buffer), "%.*g", Digits, static_cast<double>(Value));
			Out.clear();
			bool bInPoint = false;
			for (int Index = 0; Index < Length; ++Index)
			{
				// Whatever this PC's language uses for a decimal point becomes one dot.
				const char Character = Buffer[Index];
				const bool bPlain = (Character >= '0' && Character <= '9') || Character == '-' || Character == '+'
					|| (Character >= 'a' && Character <= 'z');
				if (bPlain)
				{
					Out += Character;
				}
				else if (!bInPoint)
				{
					Out += '.';
				}
				bInPoint = !bPlain;
			}
			float Back = 0.f;
			if (TextToReal(Out, Back) && !(Back < Value) && !(Back > Value))
			{
				break;
			}
		}
		return Out;
	}

	bool TextToReal(const std::string& Text, float& Out)
	{
		std::size_t Index = 0;
		const auto IsDigit = [&Text](std::size_t At) { return At < Text.size() && Text[At] >= '0' && Text[At] <= '9'; };
		const bool bNegative = !Text.empty() && Text[0] == '-';
		Index += bNegative ? 1u : 0u;

		// Digits past the first 18 can't change a float, so they only move the decimal point.
		std::uint64_t Digits = 0;
		int DigitsKept = 0;
		int Power = 0;
		bool bAnyDigit = false;
		const auto TakeDigits = [&](bool bAfterPoint)
		{
			for (; IsDigit(Index); ++Index)
			{
				bAnyDigit = true;
				if (DigitsKept < 18)
				{
					Digits = Digits * 10 + static_cast<std::uint64_t>(Text[Index] - '0');
					DigitsKept += Digits > 0 ? 1 : 0;
					Power -= bAfterPoint ? 1 : 0;
				}
				else
				{
					Power += bAfterPoint ? 0 : 1;
				}
			}
		};
		TakeDigits(false);
		if (Index < Text.size() && Text[Index] == '.')
		{
			++Index;
			TakeDigits(true);
		}
		if (!bAnyDigit)
		{
			return false;
		}
		if (Index < Text.size() && Text[Index] == 'e')
		{
			++Index;
			const bool bSmall = Index < Text.size() && Text[Index] == '-';
			Index += Index < Text.size() && (Text[Index] == '-' || Text[Index] == '+') ? 1u : 0u;
			if (!IsDigit(Index))
			{
				return false;
			}
			int Exponent = 0;
			for (; IsDigit(Index); ++Index)
			{
				Exponent = Exponent < 10000 ? Exponent * 10 + (Text[Index] - '0') : Exponent;
			}
			Power += bSmall ? -Exponent : Exponent;
		}
		if (Index != Text.size())
		{
			return false;
		}

		double Value = static_cast<double>(Digits);
		for (; Power > 0 && Value > 0.0 && Value < 1e60; --Power)
		{
			Value *= 10.0;
		}
		// One division by an exact power of ten for as long as that is possible keeps the last bit right.
		while (Power < 0 && Value > 0.0)
		{
			double Scale = 1.0;
			for (int Step = 0; Step < 22 && Power < 0; ++Step, ++Power)
			{
				Scale *= 10.0;
			}
			Value /= Scale;
		}

		// Nine digits of the biggest float round to a hair above it, which is still that float.
		constexpr double Biggest = static_cast<double>(std::numeric_limits<float>::max());
		if (Value > Biggest * (1.0 + 1e-8))
		{
			return false;
		}
		const float Read = static_cast<float>(Value > Biggest ? Biggest : Value);
		Out = bNegative ? -Read : Read;
		return true;
	}

	// ---- Lines ----

	std::string Format(const FLine& Line)
	{
		std::string Out = std::to_string(Line.RealMs) + ' ' + std::to_string(Line.GameMinute) + ' ' + std::to_string(Line.Player) + ' ' + Escape(Line.Kind);
		for (const auto& [Key, Value] : Line.Details)
		{
			Out += ' ';
			Out += Escape(Key);
			Out += '=';
			Out += Escape(Value);
		}
		Out += '\n';
		return Out;
	}

	bool Parse(const std::string& Text, FLine& Out, std::string& OutProblem)
	{
		std::vector<std::string> Words;
		std::string Word;
		for (const char Character : Text + ' ')
		{
			if (Character != ' ' && Character != '\n' && Character != '\r')
			{
				Word += Character;
			}
			else if (!Word.empty())
			{
				Words.push_back(Word);
				Word.clear();
			}
		}
		FLine Line;
		std::int64_t Player = 0;
		if (Words.size() < 4 || !ReadCount(Words[0], Line.RealMs) || !ReadCount(Words[1], Line.GameMinute) || !ReadCount(Words[2], Player)
			|| Player > std::numeric_limits<int>::max())
		{
			OutProblem = "it should start with the real milliseconds, the game minute, the player's number and what happened";
			return false;
		}
		Line.Player = static_cast<int>(Player);
		if (!Unescape(Words[3], Line.Kind))
		{
			OutProblem = "'" + Words[3] + "' has a % that isn't followed by two hex digits";
			return false;
		}
		for (std::size_t Index = 4; Index < Words.size(); ++Index)
		{
			const std::size_t Equals = Words[Index].find('=');
			std::string Key;
			std::string Value;
			if (Equals == std::string::npos || Equals == 0)
			{
				OutProblem = "'" + Words[Index] + "' should be a name, an equals sign and a value";
				return false;
			}
			if (!Unescape(Words[Index].substr(0, Equals), Key) || !Unescape(Words[Index].substr(Equals + 1), Value))
			{
				OutProblem = "'" + Words[Index] + "' has a % that isn't followed by two hex digits";
				return false;
			}
			Line.Details.emplace_back(std::move(Key), std::move(Value));
		}
		Out = std::move(Line);
		return true;
	}

	FLog ParseLog(const std::string& Text)
	{
		FLog Log;
		int Number = 0;
		for (std::size_t Start = 0; Start < Text.size();)
		{
			const std::size_t End = Text.find('\n', Start);
			if (End == std::string::npos)
			{
				Log.bCutOff = true;
				break;
			}
			const std::string Words = Text.substr(Start, End - Start);
			Start = End + 1;
			++Number;
			if (Words.find_first_not_of(" \r") == std::string::npos || Words[0] == '#')
			{
				continue;
			}
			FLine Line;
			std::string Problem;
			if (!Parse(Words, Line, Problem))
			{
				Log.Problems.push_back("line " + std::to_string(Number) + ": " + Problem);
				continue;
			}
			if (Log.Lines.empty())
			{
				std::int64_t Format = 0;
				if (!Line.Is(Kind::Started) || !Line.GetWhole("format", Format))
				{
					Log.Problems.push_back("line " + std::to_string(Number) + ": a session log begins with " + Kind::Started + ", and this doesn't");
					return Log;
				}
				if (Format > FormatVersion)
				{
					Log.Problems.push_back("this log was made by a newer version of the game than this copy of the project; pull the latest and try again");
					return Log;
				}
				if (Line.RealMs > MostRealMs || !SaveSim::Limits::IsMinute(Line.GameMinute))
				{
					Log.Problems.push_back("line " + std::to_string(Number) + ": no sitting can start at that time, so there is nothing to measure the rest from");
					return Log;
				}
				Log.bReadable = true;
			}
			else if (Line.Is(Kind::Started))
			{
				Log.Problems.push_back("line " + std::to_string(Number) + ": another sitting begins here, so reading stopped; give each sitting a file of its own");
				Log.bCutOff = false;
				return Log;
			}
			// Both are 0 or more, so neither subtraction can overflow.
			const std::int64_t FromStart = Log.Lines.empty() ? 0 : Line.GameMinute - Log.Lines.front().GameMinute;
			if (Line.RealMs > MostRealMs || FromStart > MostGameMinutes || FromStart < -MostGameMinutes)
			{
				Log.Problems.push_back("line " + std::to_string(Number) + ": its clock is too far from the start of the sitting to be right");
				continue;
			}
			Log.Lines.push_back(std::move(Line));
			Log.LineNumbers.push_back(Number);
		}
		if (!Log.bReadable && Log.Problems.empty())
		{
			Log.Problems.push_back("there is nothing in this log");
		}
		return Log;
	}

	// ---- The start ----

	FLine Started(const std::string& Build, const std::string& GameRulesRow, const std::string& Tester)
	{
		return Make(Kind::Started).Whole("format", FormatVersion).Text("build", Build).Text("rules", GameRulesRow).Text("tester", Tester);
	}

	FLine State(const SaveSim::FSectionId& Id, const SaveSim::FSection& Section)
	{
		return Make(Kind::State).Whole("section", Id.Type).Text("key", Id.Key).Whole("version", Section.Version).Bytes("data", Section.Payload);
	}

	bool ReadState(const FLine& Line, SaveSim::FSectionId& OutId, SaveSim::FSection& OutSection)
	{
		constexpr std::int64_t Most = std::numeric_limits<std::uint16_t>::max();
		std::int64_t Type = 0;
		std::int64_t Version = 0;
		SaveSim::FSectionId Id;
		SaveSim::FSection Section;
		if (!Line.Is(Kind::State) || !Line.GetWhole("section", Type) || Type < 0 || Type > Most || !Line.GetWhole("version", Version) || Version < 0
			|| Version > Most || !Line.GetText("key", Id.Key) || !Line.GetBytes("data", Section.Payload))
		{
			return false;
		}
		Id.Type = static_cast<std::uint16_t>(Type);
		Section.Version = static_cast<std::uint16_t>(Version);
		OutId = std::move(Id);
		OutSection = std::move(Section);
		return true;
	}

	// ---- What a player did ----

	FLine SeedPlanted(const std::string& Pot, const std::string& StrainRow, const std::string& RulesRow, float RipenShift)
	{
		FLine Line = Make(Kind::SeedPlanted).Text("pot", Pot).Text("strain", StrainRow).Text("rules", RulesRow);
		return RipenShift != 0.f ? Line.Real("ripen", RipenShift) : Line;
	}

	FLine PotCleared(const std::string& Pot)
	{
		return Make(Kind::PotCleared).Text("pot", Pot);
	}

	FLine Watered(const std::string& Pot, float PotShare, float Capfuls)
	{
		FLine Line = Make(Kind::Watered).Text("pot", Pot).Real("amount", PotShare);
		return Capfuls > 0.f ? Line.Real("capfuls", Capfuls) : Line;
	}

	FLine LampSet(const std::string& Pot, const PlantSim::FLamp& Lamp, float HeightAboveSoilCm, bool bOn)
	{
		return Make(Kind::LampSet).Text("pot", Pot).Real("height", HeightAboveSoilCm).Flag("on", bOn).Real("light", Lamp.LightOutput)
			.Real("best", Lamp.BestDistanceCm).Real("burn", Lamp.BurnDistanceCm);
	}

	void PlacedHours(FLine& Line, float PotSideCm, float SpreadPercent, float LampSideCm, float HeightAboveSoilCm)
	{
		Line.Real("side", PotSideCm).Real("spread", SpreadPercent).Real("hung", LampSideCm).Real("high", HeightAboveSoilCm);
	}

	void SecondLamp(FLine& Line, float LampSideCm, float HeightAboveSoilCm)
	{
		Line.Real("hung2", LampSideCm).Real("high2", HeightAboveSoilCm);
	}

	FLine PlantHours(const std::string& Pot, int Hours, bool bLampOn, bool bRoomLight)
	{
		FLine Line = Make(Kind::PlantHours).Text("pot", Pot).Whole("hours", Hours);
		if (!bLampOn)
		{
			Line.Flag("lamp", false);
		}
		if (bRoomLight)
		{
			Line.Flag("lit", true);
		}
		return Line;
	}

	FLine MaleFlowersPicked(const std::string& Pot)
	{
		return Make(Kind::MaleFlowersPicked).Text("pot", Pot);
	}

	FLine Harvested(const std::string& Pot, const std::string& Tray, float CleanShare, float TrimQuality, float GramsCut)
	{
		return Make(Kind::Harvested).Text("pot", Pot).Text("tray", Tray).Real("clean", CleanShare).Real("trim", TrimQuality).Real("grams", GramsCut);
	}

	FLine TrayHours(const std::string& Tray, int Hours, float DryingSpeed)
	{
		return Make(Kind::TrayHours).Text("tray", Tray).Whole("hours", Hours).Real("drying", DryingSpeed);
	}

	FLine TrayHung(const std::string& Tray, bool bOnRail, float TouchingShare)
	{
		return Make(Kind::TrayHung).Text("tray", Tray).Flag("rail", bOnRail).Real("touching", TouchingShare);
	}

	FLine TrayJarred(const std::string& Tray)
	{
		return Make(Kind::TrayJarred).Text("tray", Tray);
	}

	FLine JarLid(const std::string& Tray, bool bOff)
	{
		return Make(Kind::JarLid).Text("tray", Tray).Flag("off", bOff);
	}

	FLine BranchGiven(const std::string& Tray, const std::string& StrainRow, const std::string& RulesRow, float GramsOnceDry, float Quality)
	{
		return Make(Kind::BranchGiven).Text("tray", Tray).Text("strain", StrainRow).Text("rules", RulesRow).Real("grams", GramsOnceDry).Real("quality", Quality);
	}

	FLine Grabbed(const std::string& Scale, const std::string& Tray, CraftSim::EGrab Grab, bool bAdded, float Grams)
	{
		return Make(bAdded ? Kind::GrabAdded : Kind::GrabTaken).Text("scale", Scale).Text("tray", Tray).Text("grab", GrabName(Grab)).Real("grams", Grams);
	}

	FLine BagSealed(const std::string& Scale, const std::string& Tray, int BagNumber, const CraftSim::FBag& Bag)
	{
		return Make(Kind::BagSealed).Text("scale", Scale).Text("tray", Tray).Whole("bag", BagNumber).Real("target", Bag.TargetGrams)
			.Real("shown", Bag.ShownGrams).Real("grams", Bag.TrueGrams);
	}

	FLine PriceSet(EconomySim::FCents PricePerGram)
	{
		return Make(Kind::PriceSet).Whole("cents", PricePerGram);
	}

	FLine OrderAnswered(int OrderId, bool bAccept)
	{
		return Make(Kind::OrderAnswered).Whole("order", OrderId).Flag("accept", bAccept);
	}

	FLine LessOffered(int OrderId, const std::string& Size, int ReplyMinutes)
	{
		return Make(Kind::LessOffered).Whole("order", OrderId).Text("size", Size).Whole("reply", ReplyMinutes);
	}

	FLine BagOffered(int OrderId, int BagNumber, bool bByWeight)
	{
		FLine Line = Make(Kind::BagOffered).Whole("order", OrderId).Whole("bag", BagNumber);
		if (bByWeight)
		{
			Line.Flag("weighed", true);
		}
		return Line;
	}

	FLine HaggleAnswered(int OrderId, bool bHold)
	{
		return HaggleAnswered(OrderId, bHold ? EconomySim::EHaggleAnswer::Hold : EconomySim::EHaggleAnswer::MeetInMiddle);
	}

	FLine HaggleAnswered(int OrderId, EconomySim::EHaggleAnswer Answer)
	{
		const char* Word = "hold";
		switch (Answer)
		{
		case EconomySim::EHaggleAnswer::Hold: break;
		case EconomySim::EHaggleAnswer::MeetInMiddle: Word = "middle"; break;
		case EconomySim::EHaggleAnswer::LetThemHaveIt: Word = "theirs"; break;
		}
		return Make(Kind::HaggleAnswered).Whole("order", OrderId).Text("answer", Word);
	}

	FLine DoorAnswered(int OrderId)
	{
		return Make(Kind::DoorAnswered).Whole("order", OrderId);
	}

	FLine SentAway(int OrderId)
	{
		return Make(Kind::SentAway).Whole("order", OrderId);
	}

	FLine SleepStarted()
	{
		return Make(Kind::SleepStarted);
	}

	FLine Woke()
	{
		return Make(Kind::Woke);
	}

	FLine CameBack()
	{
		return Make(Kind::CameBack);
	}

	// ---- What came of it ----

	FLine StageChanged(const std::string& Pot, PlantSim::EStage Stage)
	{
		return Make(Kind::StageChanged).Text("pot", Pot).Text("stage", StageName(Stage));
	}

	FLine PlantChecked(const std::string& Pot)
	{
		return Make(Kind::PlantChecked).Text("pot", Pot);
	}

	FLine ClosetOpened()
	{
		return Make(Kind::ClosetOpened);
	}

	FLine BulkSold(const std::string& Tray, float Grams, EconomySim::FCents Paid)
	{
		return Make(Kind::BulkSold).Text("tray", Tray).Real("grams", Grams).Whole("cents", Paid);
	}

	FLine Nudged(const std::string& Nudge)
	{
		return Make(Kind::Nudged).Text("nudge", Nudge);
	}

	FLine Happened(const EconomySim::FEvent& Event, const EconomySim::FSetup& Setup)
	{
		const char* Name = KindOf(Event.Type);
		FLine Line = Make(OutcomeName(Event.Type));
		Line.GameMinute = Event.Minute;
		if (!Name)
		{
			Line.Whole("number", static_cast<std::int64_t>(Event.Type));
		}
		if (Event.OrderId > 0)
		{
			Line.Whole("order", Event.OrderId);
		}
		AddRow(Line, "customer", Setup.Customers, Event.Customer);
		AddRow(Line, "package", Setup.PackageSizes, Event.Package);
		AddRow(Line, "asked", Setup.PackageSizes, Event.AskedPackage);
		AddRow(Line, "bill", Setup.Bills, Event.Bill);
		if (Event.VisitMinute > 0)
		{
			Line.Whole("visit", Event.VisitMinute);
		}
		if (Event.Amount != 0)
		{
			Line.Whole("cents", Event.Amount);
		}
		if (Event.Grams > 0.f)
		{
			Line.Real("grams", Event.Grams);
		}
		if (const char* Reason = ReasonOf(Event.Line))
		{
			Line.Text("how", Reason);
		}
		if (Event.bOnCredit)
		{
			Line.Flag("credit", true);
		}
		if (Event.bByText)
		{
			Line.Flag("text", true);
		}
		AddRow(Line, "friend", Setup.Customers, Event.Friend);
		if (Event.TrustEvent != EconomySim::ETrustEvent::None)
		{
			Line.Text("memory", EconomySim::TrustEventName(Event.TrustEvent));
		}
		if (Event.Type == EconomySim::EEventType::Remembered)
		{
			Line.Real("trust", static_cast<float>(Event.TrustChange));
		}
		if (Event.BagLine == EconomySim::ELine::LightBag || Event.BagLine == EconomySim::ELine::HeavyBag)
		{
			Line.Text("remark", Event.BagLine == EconomySim::ELine::LightBag ? "light" : "heavy");
		}
		return Line;
	}

	// ---- Names ----

	const char* OutcomeName(EconomySim::EEventType Type)
	{
		const char* Name = KindOf(Type);
		return Name ? Name : UnnamedEvent;
	}

	bool IsSellingOutcome(const FLine& Line)
	{
		for (int Type = 0; Type <= std::numeric_limits<std::uint8_t>::max(); ++Type)
		{
			if (Line.Is(OutcomeName(static_cast<EconomySim::EEventType>(Type))))
			{
				return true;
			}
		}
		return false;
	}

	const char* GrabName(CraftSim::EGrab Grab)
	{
		switch (Grab)
		{
		case CraftSim::EGrab::Handful: return "handful";
		case CraftSim::EGrab::Pinch: return "pinch";
		case CraftSim::EGrab::Crumb: return "crumb";
		}
		return "unknown";
	}

	bool FindGrab(const std::string& Name, CraftSim::EGrab& Out)
	{
		for (const CraftSim::EGrab Grab : { CraftSim::EGrab::Handful, CraftSim::EGrab::Pinch, CraftSim::EGrab::Crumb })
		{
			if (Name == GrabName(Grab))
			{
				Out = Grab;
				return true;
			}
		}
		return false;
	}

	const char* StageName(PlantSim::EStage Stage)
	{
		switch (Stage)
		{
		case PlantSim::EStage::Seed: return "seed";
		case PlantSim::EStage::Seedling: return "seedling";
		case PlantSim::EStage::Vegetative: return "vegetative";
		case PlantSim::EStage::Flowering: return "flowering";
		case PlantSim::EStage::Ripe: return "ripe";
		case PlantSim::EStage::Overripe: return "overripe";
		case PlantSim::EStage::Dead: return "dead";
		}
		return "unknown";
	}
}
