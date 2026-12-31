#include "NightScreen.h"

#include "../Phone/PhoneScreen.h"
#include "../Phone/PhoneWords.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneUserComponent.h"
#include "Sleep/NightUserComponent.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace NightScreen
{
	constexpr float Wide = 760.f;

	/** One line on its own row, as wide as the summary. */
	TSharedRef<STextBlock> Line(const FText& Words, float Size, uint32 Ink)
	{
		const TSharedRef<STextBlock> Text = PhoneScreen::Write(Words, Size, PhoneScreen::Color(Ink));
		Text->SetWrapTextAt(Wide);
		return Text;
	}

	/** What the narrator says, by the row's name. */
	FText Said(FName Row, const FPhoneTables& Tables)
	{
		FPhoneTextView Text;
		Text.Row = Row;
		return PhoneWords::Line(Text, Tables);
	}

	struct FFact
	{
		FText Name;
		FText Value;
		uint32 Ink = 0xf2f4f7;
	};

	TSharedRef<SWidget> Card(const FText& Title, const TArray<FFact>& Facts)
	{
		static const FSlateRoundedBoxBrush Panel(PhoneScreen::Color(0x17191d), 14.f, PhoneScreen::Color(0x2a2e35), 1.f);
		const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, 0.f, 0.f, 10.f))
			[
				PhoneScreen::Write(Title, 16.f, PhoneScreen::Color(0x9aa3b0))
			];
		for (const FFact& Fact : Facts)
		{
			Rows->AddSlot()
			.AutoHeight()
			.Padding(FMargin(0.f, 4.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				[
					PhoneScreen::Write(Fact.Name, 16.f, PhoneScreen::Color(0xf2f4f7))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					PhoneScreen::Write(Fact.Value, 16.f, PhoneScreen::Color(Fact.Ink))
				]
			];
		}
		return SNew(SBorder)
			.BorderImage(&Panel)
			.Padding(FMargin(24.f, 18.f))
			[
				Rows
			];
	}

	/** Everything on a dark screen, in the middle. */
	TSharedRef<SWidget> Page(uint32 Fill, const TSharedRef<SWidget>& Content)
	{
		static const FSlateColorBrush White(FLinearColor::White);
		return SNew(SBorder)
			.BorderImage(&White)
			.BorderBackgroundColor(PhoneScreen::Color(Fill))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(Wide)
				[
					Content
				]
			];
	}

	FText RentLine(const FNightSummary& Night, const FPhoneTables& Tables)
	{
		const FText Rent = PhoneWords::Money(Night.RentCents);
		return Night.DaysUntilRent == 0
			? FText::Format(NSLOCTEXT("Felonious", "SummaryRentToday", "Rent {0} is due tonight"), Rent)
			: FText::Format(NSLOCTEXT("Felonious", "SummaryRentDue", "Rent {0} is due in {1} {1}|plural(one=day,other=days), on {2}"),
				Rent, Night.DaysUntilRent, PhoneWords::Weekday(Night.Today + Night.DaysUntilRent, Tables));
	}
}

void SNightSummaryScreen::Construct(const FArguments& InArgs, UNightUserComponent* InUser, const FNightSummary& Night, const FPhoneTables& Tables)
{
	using NightScreen::FFact;
	using NightScreen::Line;
	User = InUser;
	OpenedAt = FPlatformTime::Seconds();

	const FEconomyDaySummary& Day = Night.Ended;
	const bool bDayEnded = Day.Day > 0;
	const int32 Shown = bDayEnded ? Day.Day : Night.Today;
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const auto Add = [&Rows](const TSharedRef<SWidget>& Row, float Below)
	{
		Rows->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, Below))[ Row ];
	};

	Add(Line(FText::Format(NSLOCTEXT("Felonious", "SummaryDay", "{0} · Day {1}"), PhoneWords::Weekday(Shown, Tables), Shown), 16.f, 0x9aa3b0), 4.f);
	// A run starts before dawn: that first sleep ends no day, so there is nothing to count yet.
	Add(Line(bDayEnded ? NSLOCTEXT("Felonious", "SummaryTitle", "End of the day") : NSLOCTEXT("Felonious", "SummaryMorning", "Morning"), 34.f, 0xf2f4f7), 16.f);
	for (const FName Row : { Night.MoneyLine, Night.PlantLine })
	{
		const FText Words = NightScreen::Said(Row, Tables);
		if (!Words.IsEmpty())
		{
			Add(Line(Words, 18.f, 0xd5dae1), 8.f);
		}
	}
	if (bDayEnded)
	{
		const TArray<FFact> Money = {
			{ NSLOCTEXT("Felonious", "SummaryIn", "In"),
				FText::Format(NSLOCTEXT("Felonious", "SummaryMoneyIn", "+{0}"), PhoneWords::Money(EconomyRows::ToCents(Day.MoneyInUSD))), 0x5fc47f },
			{ NSLOCTEXT("Felonious", "SummaryOut", "Out"),
				FText::Format(NSLOCTEXT("Felonious", "SummaryMoneyOut", "−{0}"), PhoneWords::Money(EconomyRows::ToCents(Day.MoneyOutUSD))) },
			{ NSLOCTEXT("Felonious", "SummaryJar", "In the jar"), PhoneWords::Money(EconomyRows::ToCents(Day.CashAtEndUSD)) } };
		const TArray<FFact> Product = {
			{ NSLOCTEXT("Felonious", "SummaryBags", "Bags sold"),
				FText::Format(NSLOCTEXT("Felonious", "SummaryBagsSold", "{0} · {1}"), Day.BagsSold, PhoneWords::Grams(Day.GramsSold)) },
			{ NSLOCTEXT("Felonious", "SummaryOrders", "Orders"), FText::AsNumber(Day.OrdersTexted) },
			{ NSLOCTEXT("Felonious", "SummaryLost", "Customers lost"), FText::AsNumber(Day.CustomersLost) } };
		Add(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[
				NightScreen::Card(NSLOCTEXT("Felonious", "SummaryMoney", "Money"), Money)
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				NightScreen::Card(NSLOCTEXT("Felonious", "SummaryProduct", "Product"), Product)
			], 14.f);
	}
	if (Night.DaysUntilRent >= 0 && Night.RentCents > 0)
	{
		Add(Line(NightScreen::RentLine(Night, Tables), 16.f, 0xf2f4f7), 14.f);
	}
	if (Night.bSaved)
	{
		Add(Line(NSLOCTEXT("Felonious", "SummarySaved", "✓ Saved"), 14.f, 0x5fc47f), 14.f);
	}
	// Also what Save and quit finds out later, so it is asked for again every time it is drawn.
	Add(SNew(STextBlock)
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14.f))
		.ColorAndOpacity(PhoneScreen::Color(0xe06c6c))
		.WrapTextAt(NightScreen::Wide)
		.Text_Lambda([Weak = User] { return Weak.IsValid() ? Weak->GetProblem() : FText::GetEmpty(); }), 14.f);
	Add(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(0.f, 0.f, 12.f, 0.f))
		[
			PhoneScreen::Button(NSLOCTEXT("Felonious", "SummaryWakeUp", "[Enter] Wake up"), PhoneScreen::Color(0x2f8f4e),
				FOnClicked::CreateSP(this, &SNightSummaryScreen::WakeUp))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			PhoneScreen::Button(NSLOCTEXT("Felonious", "SummaryQuit", "Save and quit"), PhoneScreen::Color(0x3a404a),
				FOnClicked::CreateSP(this, &SNightSummaryScreen::Quit))
		], 0.f);

	ChildSlot[ NightScreen::Page(0x0d0e10, Rows) ];
}

FReply SNightSummaryScreen::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	if (Key != EKeys::Enter && Key != EKeys::SpaceBar)
	{
		return FReply::Unhandled();
	}
	// Somebody who fell asleep mid-jump mustn't miss the summary.
	return InKeyEvent.IsRepeat() || FPlatformTime::Seconds() - OpenedAt < 0.5 ? FReply::Handled() : WakeUp();
}

FReply SNightSummaryScreen::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled().SetUserFocus(AsShared());
}

FReply SNightSummaryScreen::WakeUp()
{
	if (User.IsValid())
	{
		User->WakeUp();
	}
	return FReply::Handled();
}

FReply SNightSummaryScreen::Quit()
{
	if (User.IsValid())
	{
		User->Quit();
	}
	return FReply::Handled();
}

void SEvictionScreen::Construct(const FArguments& InArgs, UNightUserComponent* InUser, const FPhoneTables& Tables)
{
	User = InUser;
	OpenedAt = FPlatformTime::Seconds();

	const FText Said = NightScreen::Said(TEXT("Narrator_EvictedPlain_01"), Tables);
	const TSharedRef<STextBlock> Words = NightScreen::Line(
		Said.IsEmpty() ? NSLOCTEXT("Felonious", "Evicted", "EVICTED. The rent was due and the jar came up short.") : Said, 24.f, 0xf2f4f7);
	Words->SetJustification(ETextJustify::Center);
	const TSharedRef<SHorizontalBox> Buttons = SNew(SHorizontalBox);
	const bool bHost = User.IsValid() && User->CanStartOver();
	if (bHost)
	{
		Buttons->AddSlot().AutoWidth().Padding(FMargin(0.f, 0.f, 12.f, 0.f))
		[
			PhoneScreen::Button(NSLOCTEXT("Felonious", "EvictedStartOver", "[Enter] Start over"), PhoneScreen::Color(0x2f8f4e),
				FOnClicked::CreateSP(this, &SEvictionScreen::StartOver))
		];
	}
	Buttons->AddSlot().AutoWidth()
	[
		PhoneScreen::Button(NSLOCTEXT("Felonious", "EvictedQuit", "Quit"), PhoneScreen::Color(0x3a404a),
			FOnClicked::CreateSP(this, &SEvictionScreen::Quit))
	];

	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		.Padding(FMargin(0.f, 0.f, 0.f, 32.f))
		[
			Words
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Center)
		[
			Buttons
		];
	const TSharedRef<STextBlock> Below = bHost
		? SNew(STextBlock)
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14.f))
			.ColorAndOpacity(PhoneScreen::Color(0xe06c6c))
			.WrapTextAt(NightScreen::Wide)
			.Text_Lambda([Weak = User] { return Weak.IsValid() ? Weak->GetProblem() : FText::GetEmpty(); })
		: NightScreen::Line(NSLOCTEXT("Felonious", "EvictedGuest", "The host can start over."), 14.f, 0x9aa3b0);
	Rows->AddSlot()
	.AutoHeight()
	.HAlign(HAlign_Center)
	.Padding(FMargin(0.f, 20.f, 0.f, 0.f))
	[
		Below
	];
	ChildSlot[ NightScreen::Page(0x000000, Rows) ];
}

FReply SEvictionScreen::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() != EKeys::Enter)
	{
		return FReply::Unhandled();
	}
	// It can come up at any midnight, under a hand that was on its way to something else.
	return InKeyEvent.IsRepeat() || FPlatformTime::Seconds() - OpenedAt < 1.0 ? FReply::Handled() : StartOver();
}

FReply SEvictionScreen::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled().SetUserFocus(AsShared());
}

FReply SEvictionScreen::StartOver()
{
	if (User.IsValid())
	{
		User->StartOver();
	}
	return FReply::Handled();
}

FReply SEvictionScreen::Quit()
{
	if (User.IsValid())
	{
		User->Quit();
	}
	return FReply::Handled();
}
