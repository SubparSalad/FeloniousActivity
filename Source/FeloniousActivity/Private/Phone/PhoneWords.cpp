#include "PhoneWords.h"

#include "Core/GameRulesRow.h"
#include "Economy/EconomyDataRows.h"
#include "Engine/DataTable.h"
#include "Internationalization/Text.h"
#include "Misc/DateTime.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneUserComponent.h"
#include "Story/LinePicker.h"
#include "Story/StoryRows.h"

#include <string>

namespace PhoneWords
{
	namespace
	{
		template <typename RowType>
		const RowType* Find(const UDataTable* Table, FName Row)
		{
			return Table && !Row.IsNone() ? Table->FindRow<RowType>(Row, TEXT("PhoneWords"), false) : nullptr;
		}

		FText Weight(float Grams)
		{
			FNumberFormattingOptions Options;
			Options.SetMaximumFractionalDigits(1);
			return FText::Format(NSLOCTEXT("Felonious", "Grams", "{0} g"), FText::AsNumber(Grams, &Options));
		}

		FText DayName(int64 Day, const FPhoneTables& Tables)
		{
			const FGameRulesRow* Rules = Find<FGameRulesRow>(Tables.Rules, TEXT("VersionOne"));
			const int64 First = Rules ? static_cast<int64>(Rules->StartDayOfWeek) : 0;
			// 1 January 2001 was a Monday.
			return FText::AsDateTime(FDateTime(2001, 1, 1) + FTimespan::FromDays(static_cast<double>(First + Day - 1)),
				TEXT("%A"), FText::GetInvariantTimeZone());
		}

		FText Size(FName Package, const FPhoneTables& Tables)
		{
			const FPackageSizeRow* Row = Find<FPackageSizeRow>(Tables.Sizes, Package);
			return Row ? Row->DisplayName : FText::FromName(Package);
		}

		FText Capital(const FText& Text)
		{
			const FString Words = Text.ToString();
			return FText::FromString(FText::FromString(Words.Left(1)).ToUpper().ToString() + Words.Mid(1));
		}

		FFormatArgumentValue Written(const FPhoneValueView& Value, bool bCapital, const FPhoneTables& Tables)
		{
			FText Words;
			switch (static_cast<PhoneSim::EValueKind>(Value.Kind))
			{
			case PhoneSim::EValueKind::Count:
				return Value.Whole; // the number itself, so that plurals work
			case PhoneSim::EValueKind::Typed:
				return FText::FromString(Value.Name); // as the player typed it
			case PhoneSim::EValueKind::Cents:
				Words = Money(Value.Whole);
				break;
			case PhoneSim::EValueKind::Minute:
				Words = Time(Value.Whole);
				break;
			case PhoneSim::EValueKind::Day:
				Words = DayName(Value.Whole, Tables);
				break;
			case PhoneSim::EValueKind::Grams:
				Words = Weight(Value.Grams);
				break;
			case PhoneSim::EValueKind::Package:
				Words = Size(FName(*Value.Name), Tables);
				break;
			}
			return bCapital ? Capital(Words) : Words;
		}
	}

	FText Line(const FPhoneTextView& Text, const FPhoneTables& Tables)
	{
		const FBarkRow* Row = Find<FBarkRow>(Tables.Lines, Text.Row);
		if (!Row)
		{
			return FText::GetEmpty();
		}
		// The line picker knows which values start a sentence and take a capital.
		const std::string Plain(TCHAR_TO_UTF8(*Row->Line.ToString()));
		FFormatNamedArguments Arguments;
		for (const StorySim::FSlot& Slot : StorySim::SlotsOf(Plain))
		{
			const FString Token(UTF8_TO_TCHAR(Slot.Token.c_str()));
			const FPhoneValueView* Value = Text.Values.FindByPredicate([&Token](const FPhoneValueView& Each) { return Each.Token == Token; });
			if (Value)
			{
				Arguments.Add(Token, Written(*Value, Slot.bCapital, Tables));
			}
		}
		return FText::Format(Row->Line, Arguments);
	}

	FText Contact(FName Thread, const FPhoneTables& Tables)
	{
		const FStoryCharacterRow* Row = Find<FStoryCharacterRow>(Tables.People, Thread);
		return Row && !Row->ContactName.IsEmpty() ? Row->ContactName : FText::FromName(Thread);
	}

	FText Time(int64 Minute)
	{
		// The game's clock has no time zone, so Unreal mustn't move it to the player's.
		return FText::AsTime(FDateTime(2001, 1, 1) + FTimespan::FromMinutes(static_cast<double>(Minute)),
			EDateTimeStyle::Short, FText::GetInvariantTimeZone());
	}

	FText DayAndTime(int64 Minute)
	{
		return FText::Format(NSLOCTEXT("Felonious", "PhoneDayTime", "Day {0} · {1}"),
			Minute / EconomySim::MinutesPerDay + 1, Time(Minute));
	}

	FText Money(int64 Cents)
	{
		const int32 Places = Cents % 100 == 0 ? 0 : 2;
		FNumberFormattingOptions Options;
		Options.SetMinimumFractionalDigits(Places).SetMaximumFractionalDigits(Places);
		return FText::AsCurrency(static_cast<double>(Cents) / 100.0, TEXT("USD"), &Options);
	}

	FText PerGram(int64 Cents)
	{
		return FText::Format(NSLOCTEXT("Felonious", "PricePerGram", "{0} a gram"), Money(Cents));
	}

	FText Grams(float Grams)
	{
		return Weight(Grams);
	}

	FText Weekday(int64 Day, const FPhoneTables& Tables)
	{
		return DayName(Day, Tables);
	}

	FText Bag(FName Package, const FPhoneTables& Tables)
	{
		const FText Name = Capital(Size(Package, Tables));
		const FPackageSizeRow* Row = Find<FPackageSizeRow>(Tables.Sizes, Package);
		return Row ? FText::Format(NSLOCTEXT("Felonious", "OrderBag", "{0} · {1}"), Name, Weight(Row->Grams)) : Name;
	}
}
