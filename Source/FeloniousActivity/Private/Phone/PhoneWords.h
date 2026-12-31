// Turns what the phone keeps (rows and raw values) into words, in this player's own language.
// The rules are in docs/translation/README.md, "Filling in the words".

#pragma once

#include "CoreMinimal.h"

struct FPhoneTables;
struct FPhoneTextView;

namespace PhoneWords
{
	/** What a text says. Empty if nobody knows its words any more. */
	FText Line(const FPhoneTextView& Text, const FPhoneTables& Tables);

	/** What the phone calls somebody. */
	FText Contact(FName Thread, const FPhoneTables& Tables);

	/** "8:00 PM". */
	FText Time(int64 Minute);

	/** "Day 4 · 7:41 PM", over a text. */
	FText DayAndTime(int64 Minute);

	/** "$29.75", and "$160" for whole dollars. */
	FText Money(int64 Cents);

	/** "$10.25 a gram". */
	FText PerGram(int64 Cents);

	/** "10.5 g". */
	FText Grams(float Grams);

	/** "Thursday", for an in-game day. */
	FText Weekday(int64 Day, const FPhoneTables& Tables);

	/** "A quarter · 7 g", for a DT_PackageSizes row. */
	FText Bag(FName Package, const FPhoneTables& Tables);
}
