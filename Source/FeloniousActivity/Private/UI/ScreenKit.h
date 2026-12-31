// The look the menus share: colors, text that follows the Text size setting, cards and buttons. The colors are in
// docs/look/visual-style.md. For C++ screens that cover the room; the phone has its own look in PhoneScreen.h.

#pragma once

#include "Input/Reply.h"
#include "Misc/Attribute.h"
#include "Styling/SlateColor.h"
#include "UI/SettingsModel.h"
#include "Widgets/SWidget.h"

struct FSlateBrush;
class STextBlock;

namespace ScreenKit
{
	/** From a hex code, such as 0x17191d. */
	FLinearColor Color(uint32 Hex);

	const FLinearColor Words = Color(0xf3f1ec);
	const FLinearColor Quiet = Color(0xa7adb6);
	const FLinearColor Dim = Color(0x5b616b); // a row that can't be used
	const FLinearColor Amber = Color(0xf2b134);
	const FLinearColor Bad = Color(0xe8836b);

	/** Text at one of the four sizes, as large as the player asked for. It wraps at this width, or not at all with 0. */
	TSharedRef<STextBlock> Write(const TAttribute<FText>& Text, SettingsSim::ETextRole Role, const FLinearColor& Ink = Words, float WrapAt = 0.f);

	/** The dark box with a thin edge that panels are drawn on. */
	const FSlateBrush* Card();
	/** The box of a button or a row: a thick amber edge on the one the keys are at. */
	const FSlateBrush* Box(bool bChosen);

	/**
	 * A button. bChosen says whether the keys are at it, Point is called when the mouse moves onto it and Press when it
	 * is clicked. It never takes the keyboard from its screen.
	 */
	TSharedRef<SWidget> Button(const FText& Text, const TAttribute<bool>& bChosen, const FSimpleDelegate& Point, const FSimpleDelegate& Press);
}
