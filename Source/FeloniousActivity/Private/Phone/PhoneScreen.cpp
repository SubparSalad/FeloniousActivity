#include "PhoneScreen.h"

#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Economy/EconomyComponent.h"
#include "GameFramework/Actor.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneFeed.h"
#include "Phone/PhoneUserComponent.h"
#include "PhoneWords.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "UI/PlayerSettings.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace PhoneScreen
{
	FLinearColor Color(uint32 Hex)
	{
		return FLinearColor(FColor(0xff000000 | Hex));
	}

	const FLinearColor White = Color(0xf2f4f7);
	const FLinearColor Gray = Color(0x9aa3b0);
	const FLinearColor Green = Color(0x2f8f4e);
	const FLinearColor Red = Color(0xa83a3a);
	const FLinearColor Steel = Color(0x3a404a);
	const FLinearColor Lit = Color(0x66707f);

	// As wide as a bubble's or a card's words get before they wrap.
	constexpr float WordsWidth = 360.f;

	TSharedRef<STextBlock> Write(const FText& Words, float Size, const FLinearColor& Ink = White)
	{
		return SNew(STextBlock)
			.Text(Words)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", Size * UPlayerSettings::OnScreen().TextScale()))
			.ColorAndOpacity(Ink)
			.WrapTextAt(WordsWidth);
	}

	TSharedRef<SWidget> Button(const FText& Words, const FLinearColor& Fill, const FOnClicked& Clicked)
	{
		// White boxes, which the button's own color tints.
		static const FButtonStyle Style = FButtonStyle()
			.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.8f, 0.8f, 0.8f), 14.f))
			.SetHovered(FSlateRoundedBoxBrush(FLinearColor::White, 14.f))
			.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.6f, 0.6f, 0.6f), 14.f));
		// The keyboard stays with the screen, so that the keys work after a click too.
		return SNew(SButton)
			.ButtonStyle(&Style)
			.ButtonColorAndOpacity(Fill)
			.ContentPadding(FMargin(16.f, 8.f))
			.IsFocusable(false)
			.OnClicked(Clicked)
			[
				Write(Words, 16.f)
			];
	}

	FText Status(const FPhoneCardView& Card)
	{
		switch (static_cast<PhoneSim::EEnding>(Card.Ended))
		{
		case PhoneSim::EEnding::Open: return NSLOCTEXT("Felonious", "OrderAccepted", "Accepted");
		case PhoneSim::EEnding::Declined: return NSLOCTEXT("Felonious", "OrderDeclined", "Declined");
		case PhoneSim::EEnding::Missed:
		case PhoneSim::EEnding::GaveUp: return NSLOCTEXT("Felonious", "OrderMissed", "Missed");
		case PhoneSim::EEnding::Sold: return NSLOCTEXT("Felonious", "OrderSold", "Sold");
		case PhoneSim::EEnding::WalkedAway: return NSLOCTEXT("Felonious", "OrderWalkedAway", "Walked away");
		case PhoneSim::EEnding::SentAway: return NSLOCTEXT("Felonious", "OrderSentAway", "Sent away");
		case PhoneSim::EEnding::CalledOff: return NSLOCTEXT("Felonious", "OrderCalledOff", "Called off");
		case PhoneSim::EEnding::TheyWait: return NSLOCTEXT("Felonious", "OrderTheyWait", "They'll wait");
		}
		return FText::GetEmpty();
	}
}

void SPhoneScreen::Construct(const FArguments& InArgs, UPhoneUserComponent* InUser, UPhoneComponent* InPhone)
{
	static const FSlateColorBrush Dim(FLinearColor(0.f, 0.f, 0.f, 0.5f));
	static const FSlateRoundedBoxBrush Case(PhoneScreen::Color(0x0d0e10), 56.f);
	static const FSlateRoundedBoxBrush Glass(PhoneScreen::Color(0x1a1d23), 42.f);

	User = InUser;
	Phone = InPhone;
	Economy = InPhone->GetOwner()->FindComponentByClass<UEconomyComponent>();

	// Asked for every frame, so it follows the price whoever changes it.
	const TSharedRef<STextBlock> Price = PhoneScreen::Write(FText::GetEmpty(), 18.f);
	Price->SetText(TAttribute<FText>::CreateSP(this, &SPhoneScreen::PriceNow));

	ChildSlot
	[
		// Right of the middle, so the room still shows.
		SNew(SBorder)
		.BorderImage(&Dim)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(FMargin(600.f, 0.f, 0.f, 0.f))
		[
			SNew(SBox)
			.WidthOverride(540.f)
			.HeightOverride(1000.f)
			[
				SNew(SBorder)
				.BorderImage(&Case)
				.Padding(FMargin(14.f))
				[
					SNew(SBorder)
					.BorderImage(&Glass)
					.Padding(FMargin(24.f, 30.f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SAssignNew(Tabs, SWrapBox)
							.UseAllottedSize(true)
							.InnerSlotPadding(FVector2D(8.0, 8.0))
						]
						+ SVerticalBox::Slot()
						.FillHeight(1.f)
						.Padding(FMargin(0.f, 16.f))
						[
							SAssignNew(Feed, SScrollBox)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							PhoneScreen::Write(NSLOCTEXT("Felonious", "PriceYours", "Your price. Counts from your next yes"), 12.f, PhoneScreen::Gray)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.f, 4.f, 0.f, 16.f))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot()
							.FillWidth(1.f)
							.VAlign(VAlign_Center)
							[
								Price
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							.Padding(FMargin(0.f, 0.f, 10.f, 0.f))
							[
								PhoneScreen::Button(NSLOCTEXT("Felonious", "PriceLower", "[3] Lower"), PhoneScreen::Steel, FOnClicked::CreateSP(this, &SPhoneScreen::StepPrice, false))
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							[
								PhoneScreen::Button(NSLOCTEXT("Felonious", "PriceHigher", "[4] Higher"), PhoneScreen::Steel, FOnClicked::CreateSP(this, &SPhoneScreen::StepPrice, true))
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot()
							.FillWidth(1.f)
							.VAlign(VAlign_Center)
							[
								PhoneScreen::Write(NSLOCTEXT("Felonious", "PhoneNext", "[Tab] Next thread"), 14.f, PhoneScreen::Gray)
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							[
								PhoneScreen::Button(NSLOCTEXT("Felonious", "PhoneClose", "[E] Close"), PhoneScreen::Steel, FOnClicked::CreateSP(this, &SPhoneScreen::Close))
							]
						]
					]
				]
			]
		]
	];

	InPhone->OnChanged.AddSP(this, &SPhoneScreen::Draw);
	Draw();
}

void SPhoneScreen::Draw()
{
	static const FSlateRoundedBoxBrush Bubble(PhoneScreen::Color(0x2a2e35), 22.f);

	if (!User.IsValid() || !Phone.IsValid())
	{
		return;
	}
	const TArray<FPhoneTextView>& Texts = Phone->GetTexts();
	const TArray<FPhoneCardView>& Cards = Phone->GetCards();
	const FPhoneTables& Tables = User->GetTables();
	const auto CardOf = [&Cards](const FPhoneTextView& Text)
	{
		return Text.Order == 0 ? nullptr : Cards.FindByPredicate([&Text](const FPhoneCardView& Card) { return Card.Order == Text.Order; });
	};

	Threads.Reset();
	for (int32 Index = Texts.Num() - 1; Index >= 0; --Index)
	{
		Threads.AddUnique(Texts[Index].Thread);
	}

	// Opens on whoever waits for an answer, or else on the newest text.
	const FName Before = Shown;
	if (!Threads.Contains(Shown))
	{
		const FPhoneTextView* Asking = Texts.FindByPredicate([&CardOf](const FPhoneTextView& Text)
		{
			const FPhoneCardView* Card = CardOf(Text);
			return Card && Card->bNeedsAnswer;
		});
		Shown = Asking ? Asking->Thread : Threads.IsEmpty() ? FName() : Threads[0];
	}

	Tabs->ClearChildren();
	bool bUnreadShown = false;
	for (const FName Thread : Threads)
	{
		int32 Unread = 0;
		for (const FPhoneTextView& Text : Texts)
		{
			Unread += Text.Thread == Thread && !Text.bRead ? 1 : 0;
		}
		const bool bShown = Thread == Shown;
		bUnreadShown |= bShown && Unread > 0;
		const FText Name = PhoneWords::Contact(Thread, Tables);
		Tabs->AddSlot()
		[
			PhoneScreen::Button(Unread > 0 && !bShown ? FText::Format(NSLOCTEXT("Felonious", "ThreadUnread", "{0} ({1})"), Name, Unread) : Name,
				bShown ? PhoneScreen::Lit : PhoneScreen::Steel, FOnClicked::CreateSP(this, &SPhoneScreen::ShowThread, Thread))
		];
	}

	Feed->ClearChildren();
	Waiting = 0;
	int32 Count = 0;
	TSet<int32> Drawn;
	for (const FPhoneTextView& Text : Texts)
	{
		if (Text.Thread != Shown)
		{
			continue;
		}
		++Count;
		const FText Words = PhoneWords::Line(Text, Tables);
		if (!Words.IsEmpty())
		{
			Feed->AddSlot()
			.HAlign(HAlign_Center)
			.Padding(FMargin(0.f, 12.f, 0.f, 4.f))
			[
				PhoneScreen::Write(PhoneWords::DayAndTime(Text.Minute), 12.f, PhoneScreen::Gray)
			];
			const TSharedRef<STextBlock> Said = PhoneScreen::Write(Words, 18.f);
			if (Shown == FName(PhoneSim::LandlordThread))
			{
				Said->SetTransformPolicy(ETextTransformPolicy::ToUpper); // Pruitt only writes in capitals
			}
			Feed->AddSlot()
			.HAlign(HAlign_Left)
			[
				SNew(SBorder)
				.BorderImage(&Bubble)
				.Padding(FMargin(18.f, 12.f))
				[
					Said
				]
			];
		}
		// An order's card goes under the first text about it.
		const FPhoneCardView* Card = CardOf(Text);
		if (Card && !Drawn.Contains(Card->Order))
		{
			Drawn.Add(Card->Order);
			if (Card->bNeedsAnswer && Waiting == 0)
			{
				Waiting = Card->Order;
			}
			Feed->AddSlot()
			.HAlign(HAlign_Left)
			.Padding(FMargin(0.f, 8.f, 0.f, 0.f))
			[
				DrawCard(*Card)
			];
		}
	}
	if (Threads.IsEmpty())
	{
		Feed->AddSlot()
		.HAlign(HAlign_Center)
		[
			PhoneScreen::Write(NSLOCTEXT("Felonious", "PhoneNoTexts", "No texts yet"), 18.f, PhoneScreen::Gray)
		];
	}
	if (Shown != Before || Count > ShownTexts)
	{
		Feed->ScrollToEnd();
	}
	ShownTexts = Count;

	// Last, because on the host this draws the screen again before it returns.
	if (bUnreadShown)
	{
		User->ServerReadThread(Shown);
	}
}

TSharedRef<SWidget> SPhoneScreen::DrawCard(const FPhoneCardView& Card)
{
	static const FSlateRoundedBoxBrush Back(PhoneScreen::Color(0x20242b), 18.f, PhoneScreen::Color(0x5c636e), 2.f);

	const TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			PhoneScreen::Write(PhoneWords::Bag(Card.Package, User->GetTables()), 18.f)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			PhoneScreen::Write(FText::Format(NSLOCTEXT("Felonious", "OrderAround", "Around {0}"), PhoneWords::Time(Card.VisitMinute)), 14.f, PhoneScreen::Gray)
		];
	if (Card.bOnCredit)
	{
		Lines->AddSlot()
		.AutoHeight()
		[
			PhoneScreen::Write(NSLOCTEXT("Felonious", "OrderOnCredit", "Wants to pay later"), 14.f, PhoneScreen::Gray)
		];
	}

	const TSharedRef<SHorizontalBox> Bottom = SNew(SHorizontalBox);
	if (Card.bNeedsAnswer)
	{
		// The keys answer one order at a time, and its buttons show them.
		const bool bKeys = Card.Order == Waiting;
		Bottom->AddSlot()
		.AutoWidth()
		.Padding(FMargin(0.f, 0.f, 10.f, 0.f))
		[
			PhoneScreen::Button(bKeys ? NSLOCTEXT("Felonious", "OrderAcceptKey", "[1] Accept") : NSLOCTEXT("Felonious", "OrderAccept", "Accept"),
				PhoneScreen::Green, FOnClicked::CreateSP(this, &SPhoneScreen::AnswerOrder, Card.Order, true))
		];
		Bottom->AddSlot()
		.AutoWidth()
		[
			PhoneScreen::Button(bKeys ? NSLOCTEXT("Felonious", "OrderDeclineKey", "[2] Decline") : NSLOCTEXT("Felonious", "OrderDecline", "Decline"),
				PhoneScreen::Red, FOnClicked::CreateSP(this, &SPhoneScreen::AnswerOrder, Card.Order, false))
		];
	}
	else
	{
		Bottom->AddSlot()
		.AutoWidth()
		[
			PhoneScreen::Write(PhoneScreen::Status(Card), 16.f)
		];
	}
	Lines->AddSlot()
	.AutoHeight()
	.Padding(FMargin(0.f, 10.f, 0.f, 0.f))
	[
		Bottom
	];

	return SNew(SBorder)
		.BorderImage(&Back)
		.Padding(FMargin(18.f, 14.f))
		[
			Lines
		];
}

FReply SPhoneScreen::AnswerOrder(int32 OrderId, bool bAccept)
{
	if (User.IsValid())
	{
		User->ServerAnswer(OrderId, bAccept);
	}
	return FReply::Handled();
}

FReply SPhoneScreen::StepPrice(bool bHigher)
{
	if (User.IsValid())
	{
		User->ServerStepPrice(bHigher);
	}
	return FReply::Handled();
}

FText SPhoneScreen::PriceNow() const
{
	return Economy.IsValid() ? PhoneWords::PerGram(EconomyRows::ToCents(Economy->GetView().PricePerGramUSD)) : FText::GetEmpty();
}

FReply SPhoneScreen::ShowThread(FName Thread)
{
	Shown = Thread;
	ShownTexts = 0; // so that it opens at its newest text
	Draw();
	return FReply::Handled();
}

FReply SPhoneScreen::Close()
{
	if (User.IsValid())
	{
		User->Close();
	}
	return FReply::Handled();
}

FReply SPhoneScreen::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bAccept = Key == EKeys::One || Key == EKeys::NumPadOne;
	const bool bDecline = Key == EKeys::Two || Key == EKeys::NumPadTwo;
	const bool bLower = Key == EKeys::Three || Key == EKeys::NumPadThree;
	const bool bHigher = Key == EKeys::Four || Key == EKeys::NumPadFour;
	const bool bClose = Key == EKeys::E || Key == EKeys::Escape;
	if (!bAccept && !bDecline && !bLower && !bHigher && !bClose && Key != EKeys::Tab)
	{
		return FReply::Unhandled();
	}
	// A held key counts once. That goes for the E that opened the screen too, or it would close it again.
	if (InKeyEvent.IsRepeat())
	{
		return FReply::Handled();
	}
	if (bClose)
	{
		Closing = Key;
	}
	else if (Key == EKeys::Tab)
	{
		if (Threads.Num() > 1)
		{
			ShowThread(Threads[(Threads.Find(Shown) + 1) % Threads.Num()]);
		}
	}
	else if (bLower || bHigher)
	{
		StepPrice(bHigher);
	}
	else if (Waiting != 0)
	{
		AnswerOrder(Waiting, bAccept);
	}
	return FReply::Handled();
}

FReply SPhoneScreen::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// It closes when the key comes up: closed any sooner, the same E would pick the phone up again.
	if (Closing.IsValid() && InKeyEvent.GetKey() == Closing)
	{
		return Close();
	}
	return FReply::Unhandled();
}

FReply SPhoneScreen::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// A click beside the phone doesn't reach the room, and the keys keep working after it.
	return FReply::Handled().SetUserFocus(AsShared());
}
