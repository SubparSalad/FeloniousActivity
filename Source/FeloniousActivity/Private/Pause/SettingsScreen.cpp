#include "SettingsScreen.h"

#include "../UI/ScreenKit.h"
#include "Brushes/SlateColorBrush.h"
#include "Input/Events.h"
#include "UI/PlayerSettings.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace SettingsScreenParts
{
	constexpr int32 TabCount = static_cast<int32>(SettingsSim::ETab::Count);

	FText TabName(int32 Which)
	{
		switch (static_cast<SettingsSim::ETab>(Which))
		{
		case SettingsSim::ETab::Controls: return NSLOCTEXT("Felonious", "SettingsControls", "Controls");
		case SettingsSim::ETab::Sound: return NSLOCTEXT("Felonious", "SettingsSound", "Sound");
		case SettingsSim::ETab::Display: return NSLOCTEXT("Felonious", "SettingsDisplay", "Display");
		case SettingsSim::ETab::Captions: return NSLOCTEXT("Felonious", "SettingsCaptions", "Captions");
		default: return FText::GetEmpty();
		}
	}
}

void SSettingsScreen::Construct(const FArguments& InArgs, UPlayerSettings* InSettings)
{
	Settings = InSettings;
	OnBack = InArgs._OnBack;
	OnFrame = InArgs._OnFrame;
	OpenTab(0);
}

bool SSettingsScreen::IsAsking() const
{
	return Settings.IsValid() && Settings->IsAsking();
}

void SSettingsScreen::OpenTab(int32 Which)
{
	if (IsAsking() && !Rows.IsEmpty())
	{
		return; // the mouse can still reach the tabs beside the question
	}
	Tab = (Which + SettingsScreenParts::TabCount) % SettingsScreenParts::TabCount;
	Rows = Settings.IsValid() ? Settings->RowsOf(static_cast<SettingsSim::ETab>(Tab)) : TArray<FName>();
	Chosen = 0;
	Draw();
}

void SSettingsScreen::Draw()
{
	static const FSlateColorBrush Behind(ScreenKit::Color(0x0d0e10));
	DrawnTextScale = UPlayerSettings::OnScreen().TextScale();
	RowWidgets.Reset();

	const TSharedRef<SScrollBox> Column = SNew(SScrollBox);
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		const TSharedRef<SWidget> Row = DrawRow(Index);
		RowWidgets.Add(Row);
		Column->AddSlot().Padding(FMargin(0.f, 0.f, 16.f, 12.f))[Row];
	}
	List = Column;

	const auto Bottom = [this](const FText& Name, int32 Past, void (SSettingsScreen::*Press)())
	{
		return ScreenKit::Button(Name,
			TAttribute<bool>::CreateLambda([this, Past] { return Chosen == Rows.Num() + Past; }),
			FSimpleDelegate::CreateLambda([this, Past] { Choose(Rows.Num() + Past); }),
			FSimpleDelegate::CreateSP(this, Press));
	};
	const auto Help = [this]
	{
		return Settings.IsValid() && Rows.IsValidIndex(Chosen) ? Settings->HelpOf(Rows[Chosen]) : FText::GetEmpty();
	};

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(&Behind)
		.Padding(FMargin(80.f, 60.f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(FMargin(0.f, 0.f, 60.f, 0.f))
				[
					SNew(SBox).WidthOverride(360.f)
					[
						DrawTabs()
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					[
						Column
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(4.f, 16.f, 0.f, 20.f))
					[
						// As tall as two lines, so that the buttons under it stay where they are.
						SNew(SBox).MinDesiredHeight(64.f * DrawnTextScale)
						[
							ScreenKit::Write(TAttribute<FText>::CreateLambda(Help), SettingsSim::ETextRole::Body, ScreenKit::Quiet, 1300.f)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 16.f, 0.f))
						[
							Bottom(NSLOCTEXT("Felonious", "SettingsDefaults", "Defaults"), 0, &SSettingsScreen::Defaults)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							Bottom(NSLOCTEXT("Felonious", "SettingsBack", "Back"), 1, &SSettingsScreen::Back)
						]
					]
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				DrawQuestion()
			]
		]
	];
}

TSharedRef<SWidget> SSettingsScreen::DrawTabs()
{
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	Column->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 28.f))
	[
		ScreenKit::Write(NSLOCTEXT("Felonious", "SettingsTitle", "Settings"), SettingsSim::ETextRole::Title)
	];
	for (int32 Index = 0; Index < SettingsScreenParts::TabCount; ++Index)
	{
		Column->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 12.f))
		[
			ScreenKit::Button(SettingsScreenParts::TabName(Index), Tab == Index, FSimpleDelegate(), FSimpleDelegate::CreateSP(this, &SSettingsScreen::OpenTab, Index))
		];
	}
	Column->AddSlot().AutoHeight().Padding(FMargin(0.f, 16.f, 0.f, 0.f))
	[
		ScreenKit::Write(NSLOCTEXT("Felonious", "SettingsKeys", "[Q] [E] Switch tab"), SettingsSim::ETextRole::Small, ScreenKit::Quiet, 360.f)
	];
	return Column;
}

TSharedRef<SWidget> SSettingsScreen::DrawArrow(int32 Index, int32 Direction)
{
	return SNew(SBorder)
		.BorderImage(ScreenKit::Card())
		.Padding(FMargin(18.f, 6.f))
		.OnMouseButtonDown_Lambda([this, Index, Direction](const FGeometry&, const FPointerEvent& Event)
		{
			if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
			{
				return FReply::Unhandled();
			}
			Choose(Index);
			Change(Index, Direction);
			return FReply::Handled();
		})
		[
			ScreenKit::Write(FText::FromString(Direction < 0 ? TEXT("\u2039") : TEXT("\u203a")), SettingsSim::ETextRole::Body)
		];
}

TSharedRef<SWidget> SSettingsScreen::DrawRow(int32 Index)
{
	const FName Name = Rows[Index];
	const TWeakObjectPtr<UPlayerSettings> Mine = Settings;
	const SettingsSim::FSetting* Row = Mine->Find(Name);
	const bool bSlider = Row->Kind == SettingsSim::EKind::Slider;
	const double Least = Row->Min;
	const double Most = Row->Max;

	const TSharedRef<SHorizontalBox> Control = SNew(SHorizontalBox);
	Control->AddSlot().AutoWidth().VAlign(VAlign_Center)[DrawArrow(Index, -1)];
	if (bSlider)
	{
		Control->AddSlot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(16.f, 0.f))
		[
			SNew(SSlider)
			.IsFocusable(false)
			.SliderBarColor(ScreenKit::Quiet)
			.SliderHandleColor(ScreenKit::Amber)
			.Value_Lambda([Mine, Name, Least, Most]
			{
				return Mine.IsValid() ? static_cast<float>((Mine->NumberOf(Name) - Least) / (Most - Least)) : 0.f;
			})
			.OnValueChanged_Lambda([this, Mine, Name, Index, Least, Most](float Share)
			{
				Choose(Index);
				if (Mine.IsValid() && !IsAsking())
				{
					Mine->Change(Name, FString::SanitizeFloat(Least + Share * (Most - Least)));
				}
			})
		];
	}
	const TSharedRef<STextBlock> Value = ScreenKit::Write(TAttribute<FText>::CreateLambda([Mine, Name]
	{
		return Mine.IsValid() ? Mine->ValueText(Name) : FText::GetEmpty();
	}), SettingsSim::ETextRole::Body);
	Value->SetJustification(ETextJustify::Center);
	if (bSlider)
	{
		Control->AddSlot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox).WidthOverride(90.f * DrawnTextScale)[Value]];
	}
	else
	{
		Control->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[Value];
	}
	Control->AddSlot().AutoWidth().VAlign(VAlign_Center)[DrawArrow(Index, 1)];

	return SNew(SBorder)
		.BorderImage_Lambda([this, Index] { return ScreenKit::Box(Chosen == Index); })
		.Padding(FMargin(24.f, 10.f))
		.ColorAndOpacity_Lambda([Mine, Name]
		{
			return FLinearColor(1.f, 1.f, 1.f, Mine.IsValid() && Mine->IsEnabled(Name) ? 1.f : 0.4f);
		})
		.OnMouseMove_Lambda([this, Index](const FGeometry&, const FPointerEvent& Event)
		{
			if (!Event.GetCursorDelta().IsNearlyZero())
			{
				Choose(Index);
			}
			return FReply::Unhandled();
		})
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				ScreenKit::Write(Mine->NameOf(Name), SettingsSim::ETextRole::Body, ScreenKit::Words, 640.f)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SBox).WidthOverride(480.f + 80.f * (DrawnTextScale - 1.f))
				[
					Control
				]
			]
		];
}

TSharedRef<SWidget> SSettingsScreen::DrawQuestion()
{
	const auto Words = [this]
	{
		return FText::Format(NSLOCTEXT("Felonious", "SettingsKeep",
			"Keep these settings? They change back by themselves in {0} {0}|plural(one=second,other=seconds)."),
			Settings.IsValid() ? Settings->SecondsToAnswer() : 0);
	};
	const auto Answer = [this](const FText& Name, bool bYes)
	{
		return ScreenKit::Button(Name,
			TAttribute<bool>::CreateLambda([this, bYes] { return bKeep == bYes; }),
			FSimpleDelegate::CreateLambda([this, bYes] { bKeep = bYes; }),
			FSimpleDelegate::CreateSP(this, &SSettingsScreen::PressChosen));
	};
	const TSharedRef<SWidget> Card = SNew(SBorder)
		.BorderImage(ScreenKit::Card())
		.Padding(FMargin(40.f, 32.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 24.f))
			[
				ScreenKit::Write(TAttribute<FText>::CreateLambda(Words), SettingsSim::ETextRole::Body, ScreenKit::Words, 640.f)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.f, 0.f, 16.f, 0.f))
				[
					Answer(NSLOCTEXT("Felonious", "SettingsKeepNo", "Change back"), false)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					Answer(NSLOCTEXT("Felonious", "SettingsKeepYes", "Keep them"), true)
				]
			]
		];
	Card->SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return IsAsking() ? EVisibility::Visible : EVisibility::Collapsed; }));
	return Card;
}

void SSettingsScreen::Choose(int32 Index)
{
	if (IsAsking())
	{
		return;
	}
	Chosen = FMath::Clamp(Index, 0, Rows.Num() + 1);
}

void SSettingsScreen::Change(int32 Index, int32 Direction)
{
	if (Settings.IsValid() && Rows.IsValidIndex(Index) && !IsAsking())
	{
		Settings->Nudge(Rows[Index], Direction);
	}
}

void SSettingsScreen::PressChosen()
{
	if (IsAsking())
	{
		if (bKeep)
		{
			Settings->Keep();
		}
		else
		{
			Settings->Undo();
		}
	}
	else if (Chosen == Rows.Num())
	{
		Defaults();
	}
	else if (Chosen > Rows.Num())
	{
		Back();
	}
	else
	{
		Change(Chosen, 1);
	}
}

void SSettingsScreen::Defaults()
{
	if (Settings.IsValid() && !IsAsking())
	{
		Settings->ResetTab(static_cast<SettingsSim::ETab>(Tab));
	}
}

void SSettingsScreen::Back()
{
	if (IsAsking())
	{
		return;
	}
	OnBack.ExecuteIfBound();
}

void SSettingsScreen::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	OnFrame.ExecuteIfBound();
	if (!Settings.IsValid())
	{
		return;
	}
	Settings->TickQuestion();
	if (IsAsking() != bWasAsking)
	{
		bWasAsking = IsAsking();
		bKeep = false;
	}
	if (DrawnTextScale != Settings->TextScale()) // here and not in the press itself, which came from one of these widgets
	{
		Draw();
	}
}

FReply SSettingsScreen::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const int32 Across = Key == EKeys::Right || Key == EKeys::D ? 1 : Key == EKeys::Left || Key == EKeys::A ? -1 : 0;
	const int32 Along = Key == EKeys::Down || Key == EKeys::S ? 1 : Key == EKeys::Up || Key == EKeys::W ? -1 : 0;
	if (!InKeyEvent.IsRepeat() && (Key == EKeys::Escape || Key == EKeys::P || Key == EKeys::Enter || Key == EKeys::SpaceBar))
	{
		Down = Key;
	}
	else if (IsAsking())
	{
		bKeep = Across != 0 ? Across > 0 : bKeep;
	}
	else if (Along != 0)
	{
		const int32 Count = Rows.Num() + 2;
		Choose((Chosen + Along + Count) % Count);
		if (RowWidgets.IsValidIndex(Chosen))
		{
			List->ScrollDescendantIntoView(RowWidgets[Chosen]);
		}
	}
	else if (Across != 0)
	{
		if (Chosen >= Rows.Num())
		{
			Choose(Rows.Num() + (Across > 0 ? 1 : 0));
		}
		else
		{
			Change(Chosen, Across);
		}
	}
	else if (Key == EKeys::Q || Key == EKeys::E)
	{
		OpenTab(Tab + (Key == EKeys::E ? 1 : -1));
	}
	return FReply::Handled();
}

FReply SSettingsScreen::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (!Down.IsValid() || InKeyEvent.GetKey() != Down)
	{
		return FReply::Handled();
	}
	const bool bEscape = Down == EKeys::Escape || Down == EKeys::P;
	Down = FKey();
	if (!bEscape)
	{
		PressChosen();
	}
	else if (IsAsking())
	{
		Settings->Undo();
	}
	else
	{
		Back();
	}
	return FReply::Handled();
}

FReply SSettingsScreen::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled().SetUserFocus(AsShared());
}
