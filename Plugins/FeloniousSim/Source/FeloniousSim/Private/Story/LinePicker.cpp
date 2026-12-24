#include "Story/LinePicker.h"

#include "Core/PresetRows.h"

#include <algorithm>

namespace StorySim
{
	namespace
	{
		// Said once each, in the table's order, by rules of their own (Data/Story/README.md).
		bool IsToldInOrder(std::string_view Situation)
		{
			return Situation == "Personal" || Situation.starts_with("PersonalRare_") || Situation.starts_with("Quiet_")
				|| Situation.starts_with("Sharing_");
		}

		bool IsSpace(char Char)
		{
			return Char == ' ' || Char == '\t' || Char == '\n' || Char == '\r';
		}

		bool IsSmall(char Char)
		{
			return Char >= 'a' && Char <= 'z';
		}

		bool IsBig(char Char)
		{
			return Char >= 'A' && Char <= 'Z';
		}

		// Whether a sentence starts at this place: the line's start, or after . ! or ? and a space.
		bool StartsSentence(std::string_view Line, std::size_t At)
		{
			if (At == 0)
			{
				return true;
			}
			std::size_t Before = At;
			while (Before > 0 && IsSpace(Line[Before - 1]))
			{
				--Before;
			}
			return Before < At && Before > 0 && (Line[Before - 1] == '.' || Line[Before - 1] == '!' || Line[Before - 1] == '?');
		}

		const FValue* ValueOf(const std::vector<FValue>& Values, const std::string& Token)
		{
			const auto Found = std::find_if(Values.begin(), Values.end(), [&Token](const FValue& Value) { return Value.Token == Token; });
			return Found == Values.end() ? nullptr : &*Found;
		}

		bool CanFill(const FLine& Line, const std::vector<FValue>& Values)
		{
			const std::vector<FSlot> Slots = SlotsOf(Line.Text);
			return std::all_of(Slots.begin(), Slots.end(), [&Values](const FSlot& Slot) { return ValueOf(Values, Slot.Token) != nullptr; });
		}
	}

	std::vector<FValue> ValuesOf(const FFacts& Facts)
	{
		std::vector<FValue> Values;
		const auto Named = [&Values](const char* Token, EValueKind Kind, const std::optional<std::string>& Name)
		{
			if (Name && !Name->empty())
			{
				Values.push_back({ Token, Kind, 0, 0.f, *Name });
			}
		};
		const auto Whole = [&Values](const char* Token, EValueKind Kind, const auto& Number)
		{
			if (Number)
			{
				Values.push_back({ Token, Kind, static_cast<std::int64_t>(*Number), 0.f, {} });
			}
		};
		const auto Weight = [&Values](const char* Token, const std::optional<float>& Grams)
		{
			if (Grams)
			{
				Values.push_back({ Token, EValueKind::Grams, 0, *Grams, {} });
			}
		};
		Named("Amount", EValueKind::Package, Facts.Package);
		Named("BagWeight", EValueKind::Package, Facts.Package);
		Named("ProductName", EValueKind::Typed, Facts.ProductName);
		Whole("Time", EValueKind::Minute, Facts.Visit);
		Whole("WindowStart", EValueKind::Minute, Facts.WindowStart);
		Whole("WindowEnd", EValueKind::Minute, Facts.WindowEnd);
		Whole("OnDay", EValueKind::Count, Facts.Day);
		Whole("RentDay", EValueKind::Day, Facts.RentDay);
		Whole("OfferPrice", EValueKind::Cents, Facts.Offer);
		Whole("MiddlePrice", EValueKind::Cents, Facts.Middle);
		Whole("Price", EValueKind::Cents, Facts.Price);
		Whole("Rent", EValueKind::Cents, Facts.Rent);
		Whole("PerGram", EValueKind::Cents, Facts.PerGram);
		Whole("MemoryMinutes", EValueKind::Count, Facts.RememberedMinutes);
		Weight("Weight", Facts.Grams);
		Weight("MemoryWeight", Facts.RememberedGrams);
		return Values;
	}

	bool TakesCapital(std::string_view Line)
	{
		bool bHasBig = false;
		bool bInToken = false;
		for (std::size_t At = 0; At < Line.size(); ++At)
		{
			const char Char = Line[At];
			if (IsSmall(Char) && StartsSentence(Line, At))
			{
				return false;
			}
			if (Char == '{')
			{
				bInToken = Line.find('}', At) != std::string_view::npos;
			}
			else if (Char == '}')
			{
				bInToken = false;
			}
			else if (!bInToken && IsBig(Char))
			{
				bHasBig = true;
			}
		}
		return bHasBig;
	}

	std::vector<FSlot> SlotsOf(std::string_view Line)
	{
		std::vector<FSlot> Slots;
		const bool bCapitals = TakesCapital(Line);
		for (std::size_t At = Line.find('{'); At != std::string_view::npos; At = Line.find('{', At + 1))
		{
			const std::size_t End = Line.find('}', At);
			if (End == std::string_view::npos)
			{
				break;
			}
			Slots.push_back({ std::string(Line.substr(At + 1, End - At - 1)), bCapitals && StartsSentence(Line, At) });
		}
		return Slots;
	}

	FLineBook::FLineBook(const std::vector<FLine>& All, int DemoVersion, std::string_view Slices)
	{
		std::copy_if(All.begin(), All.end(), std::back_inserter(Lines),
			[DemoVersion, Slices](const FLine& Line) { return PresetRows::InPlay(Line.Version, Line.Slice, DemoVersion, Slices); });
	}

	std::vector<const FLine*> FLineBook::Candidates(const FMoment& Moment) const
	{
		if (IsToldInOrder(Moment.Situation))
		{
			return {}; // not drawn from a hat
		}
		const auto Of = [this, &Moment](const std::string& Situation)
		{
			const std::string Again = Situation + "_Again";
			std::vector<const FLine*> Found;
			for (const FLine& Line : Lines)
			{
				if (Line.Speaker == Moment.Speaker && (Moment.Channel.empty() || Line.Channel == Moment.Channel)
					&& (Line.Situation == Situation || (Moment.bBeenBefore && Line.Situation == Again)) && CanFill(Line, Moment.Values))
				{
					Found.push_back(&Line);
				}
			}
			return Found;
		};
		std::vector<const FLine*> Found;
		if (Moment.bFirstTime)
		{
			Found = Of(Moment.Situation + "_First");
		}
		if (Found.empty() && Moment.Feeling != ETrustLevel::None)
		{
			Found = Of(Moment.Situation + "_" + EconomySim::TrustLevelName(Moment.Feeling));
		}
		return Found.empty() ? Of(Moment.Situation) : Found;
	}

	FSaid FLineBook::Say(const FMoment& Moment, double Roll)
	{
		std::vector<const FLine*> Rows = Candidates(Moment);
		if (Rows.empty())
		{
			return {};
		}
		std::string& Last = LastRow[Moment.Speaker + " " + Moment.Situation + " " + Moment.Channel];
		if (Rows.size() > 1)
		{
			Rows.erase(std::remove_if(Rows.begin(), Rows.end(), [&Last](const FLine* Line) { return Line->Row == Last; }), Rows.end());
		}
		// A roll that isn't from 0 to 1, or isn't a number, takes the first row.
		const std::size_t Pick = Roll >= 0.0 && Roll < 1.0
			? std::min(Rows.size() - 1, static_cast<std::size_t>(Roll * static_cast<double>(Rows.size())))
			: 0;
		const FLine& Line = *Rows[Pick];
		Last = Line.Row;

		FSaid Said;
		Said.Row = Line.Row;
		for (const FSlot& Slot : SlotsOf(Line.Text))
		{
			const FValue* Value = ValueOf(Moment.Values, Slot.Token);
			if (Value != nullptr && ValueOf(Said.Values, Slot.Token) == nullptr)
			{
				Said.Values.push_back(*Value);
			}
		}
		return Said;
	}

	const FLine* FLineBook::OpenUp(FStoryState& Story, const FOpening& Opening) const
	{
		if (Opening.bFirstVisit || Opening.bLightBag || Story.ToldDay == Opening.Day)
		{
			return nullptr;
		}
		const auto IsTheMoment = [&Opening](std::string_view When)
		{
			return (When == "RentDay" && Opening.bRentDay) || (When == "LateNight" && Opening.bLateNight)
				|| (When == "RecordPlaying" && Opening.bRecordPlaying) || (When == "OwnHarvest" && Opening.bOwnHarvest);
		};
		// The table's order is the order they open up in. A line that waits for its moment can be said
		// from the step above it on, so nobody mentions the record before they've told you about it.
		constexpr std::string_view Rare = "PersonalRare_";
		const FLine* Next = nullptr;
		for (const FLine& Line : Lines)
		{
			if (Line.Speaker != Opening.Speaker || std::find(Story.Told.begin(), Story.Told.end(), Line.Row) != Story.Told.end())
			{
				continue;
			}
			if (Line.Situation == "Personal")
			{
				Next = Next != nullptr ? Next : &Line;
				break;
			}
			if (Next == nullptr && Line.Situation.starts_with(Rare) && IsTheMoment(std::string_view(Line.Situation).substr(Rare.size())))
			{
				Next = &Line;
			}
		}
		if (Next != nullptr)
		{
			Story.Told.push_back(Next->Row);
			Story.ToldDay = Opening.Day;
		}
		return Next;
	}

	const FLine* FLineBook::Find(std::string_view Row) const
	{
		const auto Found = std::find_if(Lines.begin(), Lines.end(), [Row](const FLine& Line) { return Line.Row == Row; });
		return Found == Lines.end() ? nullptr : &*Found;
	}
}
