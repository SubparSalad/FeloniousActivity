#include "HaggleScreen.h"

#include "../Phone/PhoneScreen.h"
#include "../Phone/PhoneWords.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

void SHaggleScreen::Construct(const FArguments& InArgs, UHaggleUserComponent* InUser, const FText& Name, const FHaggleView& Offer)
{
	OpenedAt = FPlatformTime::Seconds();
	static const FSlateRoundedBoxBrush Panel(PhoneScreen::Color(0x101215).CopyWithNewOpacity(0.88f), 16.f);
	const FLinearColor White = PhoneScreen::Color(0xf2f4f7);
	const FLinearColor Gray = PhoneScreen::Color(0x9aa3b0);

	User = InUser;
	OrderId = Offer.OrderId;

	const FText Offers = FText::Format(NSLOCTEXT("Felonious", "HaggleOffer", "{0} offers {1}"), Name, PhoneWords::Money(Offer.OfferCents));
	const FText Hold = FText::Format(NSLOCTEXT("Felonious", "HaggleHold", "[1] Hold your price: {0}"), PhoneWords::Money(Offer.HoldCents));
	const FText Meet = FText::Format(NSLOCTEXT("Felonious", "HaggleMeet", "[2] Meet in the middle: {0}"), PhoneWords::Money(Offer.MiddleCents));

	const auto Choice = [this, &Gray](const FText& Words, const FText& What, uint32 Fill, bool bHold)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				PhoneScreen::Button(Words, PhoneScreen::Color(Fill), FOnClicked::CreateSP(this, &SHaggleScreen::Choose, bHold))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(16.f, 6.f, 0.f, 0.f))
			[
				PhoneScreen::Write(What, 14.f, Gray)
			];
	};

	ChildSlot
	[
		// Low in the middle, with room under it for a caption of a name and three lines: docs/guides/demo-screens/door.md.
		SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.f, 0.f, 0.f, 320.f))
		[
			SNew(SBox)
			.WidthOverride(800.f)
			[
				SNew(SBorder)
				.BorderImage(&Panel)
				.Padding(FMargin(32.f, 24.f, 32.f, 28.f))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 0.f, 0.f, 16.f))
					[
						PhoneScreen::Write(Offers, 20.f, White)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.FillWidth(1.f)
						.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
						[
							Choice(Hold, NSLOCTEXT("Felonious", "HaggleHoldRisk", "May walk away"), 0x3a404a, true)
						]
						+ SHorizontalBox::Slot()
						.FillWidth(1.f)
						.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
						[
							Choice(Meet, NSLOCTEXT("Felonious", "HaggleMeetSure", "A sure sale"), 0x2f8f4e, false)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 16.f, 0.f, 0.f))
					[
						PhoneScreen::Write(NSLOCTEXT("Felonious", "HaggleShut", "[E] Shut the door, no sale"), 14.f, Gray)
					]
				]
			]
		]
	];
}

FReply SHaggleScreen::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bHold = Key == EKeys::One || Key == EKeys::NumPadOne;
	const bool bMeet = Key == EKeys::Two || Key == EKeys::NumPadTwo;
	if (!bHold && !bMeet && Key != EKeys::E)
	{
		return FReply::Unhandled();
	}
	// A held key doesn't count: the E that handed over the bag may still be down. Nor does a second tap of it.
	if (InKeyEvent.IsRepeat() || (Key == EKeys::E && FPlatformTime::Seconds() - OpenedAt < 0.3))
	{
		return FReply::Handled();
	}
	if (Key == EKeys::E)
	{
		bShutting = true;
		return FReply::Handled();
	}
	return Choose(bHold);
}

FReply SHaggleScreen::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// When the key comes up, as on the phone: any sooner, the same E would open the door again.
	return bShutting && InKeyEvent.GetKey() == EKeys::E ? ShutDoor() : FReply::Unhandled();
}

FReply SHaggleScreen::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// A click beside the choice doesn't reach the room, and the keys keep working after it.
	return FReply::Handled().SetUserFocus(AsShared());
}

FReply SHaggleScreen::Choose(bool bHold)
{
	if (User.IsValid())
	{
		User->Choose(OrderId, bHold);
	}
	return FReply::Handled();
}

FReply SHaggleScreen::ShutDoor()
{
	if (User.IsValid())
	{
		User->ShutDoor(OrderId);
	}
	return FReply::Handled();
}
