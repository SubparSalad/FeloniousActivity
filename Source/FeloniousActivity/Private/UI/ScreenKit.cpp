#include "ScreenKit.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "UI/PlayerSettings.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

namespace ScreenKit
{
	FLinearColor Color(uint32 Hex)
	{
		return FLinearColor(FColor(0xff000000 | Hex));
	}

	TSharedRef<STextBlock> Write(const TAttribute<FText>& Text, SettingsSim::ETextRole Role, const FLinearColor& Ink, float WrapAt)
	{
		// The design counts pixels, and Slate points: three quarters of a pixel.
		const float Points = UPlayerSettings::OnScreen().TextPixels(Role) * 0.75f;
		const TCHAR* const Weight = Role == SettingsSim::ETextRole::Title ? TEXT("Bold") : TEXT("Regular");
		return SNew(STextBlock)
			.Text(Text)
			.Font(FCoreStyle::GetDefaultFontStyle(Weight, Points))
			.ColorAndOpacity(Ink)
			.WrapTextAt(WrapAt);
	}

	const FSlateBrush* Card()
	{
		static const FSlateRoundedBoxBrush Brush(Color(0x17191d), 16.f, Color(0x2a2e35), 2.f);
		return &Brush;
	}

	const FSlateBrush* Box(bool bChosen)
	{
		static const FSlateRoundedBoxBrush Plain(Color(0x17191d), 12.f, Color(0x2a2e35), 2.f);
		static const FSlateRoundedBoxBrush Chosen(Color(0x20242a), 12.f, Amber, 4.f);
		return bChosen ? &Chosen : &Plain;
	}

	TSharedRef<SWidget> Button(const FText& Text, const TAttribute<bool>& bChosen, const FSimpleDelegate& Point, const FSimpleDelegate& Press)
	{
		return SNew(SBorder)
			.BorderImage_Lambda([bChosen] { return Box(bChosen.Get()); })
			.Padding(FMargin(24.f, 14.f))
			.OnMouseMove_Lambda([Point](const FGeometry&, const FPointerEvent& Event)
			{
				if (!Event.GetCursorDelta().IsNearlyZero()) // a mouse lying still doesn't take the choice from the keys
				{
					Point.ExecuteIfBound();
				}
				return FReply::Unhandled();
			})
			.OnMouseButtonDown_Lambda([Point, Press](const FGeometry&, const FPointerEvent& Event)
			{
				if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
				{
					return FReply::Unhandled();
				}
				Point.ExecuteIfBound();
				Press.ExecuteIfBound();
				return FReply::Handled();
			})
			[
				Write(Text, SettingsSim::ETextRole::Body)
			];
	}
}
