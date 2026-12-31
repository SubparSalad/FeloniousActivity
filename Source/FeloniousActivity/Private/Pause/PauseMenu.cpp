#include "PauseMenu.h"

#include "../Phone/PhoneWords.h"
#include "../UI/ScreenKit.h"
#include "Brushes/SlateColorBrush.h"
#include "Day/GameClockComponent.h"
#include "Engine/DataTable.h"
#include "Pause/PauseUserComponent.h"
#include "Saving/SaveGameSubsystem.h"
#include "UI/PlayerSettings.h"
#include "UI/ScreenTextRow.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace PauseMenuParts
{
	/** What is wrong with the save, or nothing. */
	FText SaveTrouble(const FName Row)
	{
		const UDataTable* Table = Row.IsNone() ? nullptr
			: LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_ScreenText.DT_ScreenText"));
		const FScreenTextRow* Found = Table ? Table->FindRow<FScreenTextRow>(Row, TEXT("PauseMenu")) : nullptr;
		if (Found)
		{
			return Found->Text;
		}
		return Row.IsNone() ? FText::GetEmpty() : NSLOCTEXT("Felonious", "SaveTrouble", "The save has a problem.");
	}
}

void SPauseMenu::Construct(const FArguments& InArgs, UPauseUserComponent* InUser)
{
	static const FSlateColorBrush Shade(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	User = InUser;

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(&Shade)
		.Padding(0.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			.Padding(FMargin(120.f, 60.f, 0.f, 0.f))
			[
				SNew(SBorder)
				.BorderImage(ScreenKit::Card())
				.Padding(FMargin(40.f, 32.f))
				[
					SNew(SBox)
					.WidthOverride(480.f)
					[
						DrawButtons()
					]
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Top)
			.Padding(FMargin(0.f, 120.f, 120.f, 0.f))
			[
				SNew(SBorder)
				.BorderImage(ScreenKit::Card())
				.Padding(FMargin(40.f, 32.f, 40.f, 14.f))
				[
					DrawKeys()
				]
			]
		]
	];
}

TSharedRef<SVerticalBox> SPauseMenu::DrawButtons()
{
	constexpr float Wide = 480.f;
	const TWeakObjectPtr<UPauseUserComponent> Mine = User;
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	const auto Add = [&Column](const TSharedRef<SWidget>& Widget, float Under)
	{
		Column->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, Under))[Widget];
	};

	Add(ScreenKit::Write(NSLOCTEXT("Felonious", "Paused", "Paused"), SettingsSim::ETextRole::Title), 8.f);
	const auto DayAndTime = [Mine]
	{
		const UGameClockComponent* Clock = Mine.IsValid() ? UGameClockComponent::Get(Mine.Get()) : nullptr;
		return Clock ? PhoneWords::DayAndTime(Clock->GetMinute()) : FText::GetEmpty();
	};
	Add(ScreenKit::Write(TAttribute<FText>::CreateLambda(DayAndTime), SettingsSim::ETextRole::Body, ScreenKit::Quiet, Wide), 28.f);

	const FText Names[] = { NSLOCTEXT("Felonious", "PauseResume", "Resume"), NSLOCTEXT("Felonious", "PauseSettings", "Settings"),
		NSLOCTEXT("Felonious", "PauseQuit", "Quit") };
	for (int32 Index = 0; Index < static_cast<int32>(EButton::Count); ++Index)
	{
		const EButton Each = static_cast<EButton>(Index);
		Add(ScreenKit::Button(Names[Index],
			TAttribute<bool>::CreateLambda([this, Each] { return Chosen == Each; }),
			FSimpleDelegate::CreateLambda([this, Each] { Chosen = Each; }),
			FSimpleDelegate::CreateSP(this, &SPauseMenu::Press, Each)), 16.f);
	}

	const auto Company = [Mine] { return Mine.IsValid() && Mine->HasCompany() ? EVisibility::Visible : EVisibility::Collapsed; };
	const TSharedRef<STextBlock> RunsOn = ScreenKit::Write(
		NSLOCTEXT("Felonious", "PauseCompany", "With two players, the game keeps running."), SettingsSim::ETextRole::Small, ScreenKit::Quiet, Wide);
	RunsOn->SetVisibility(TAttribute<EVisibility>::CreateLambda(Company));
	Add(RunsOn, 12.f);

	// Only the host's PC has the run's save: a guest's says nothing about it.
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(Mine.Get());
	const FText Trouble = PauseMenuParts::SaveTrouble(Save ? Save->GetProblemRow() : FName());
	if (!Trouble.IsEmpty())
	{
		Add(ScreenKit::Write(Trouble, SettingsSim::ETextRole::Body, ScreenKit::Bad, Wide), 0.f);
	}
	else if (Save && Save->CanSave())
	{
		Add(ScreenKit::Write(NSLOCTEXT("Felonious", "PauseSaved", "Your run is saved as you play."), SettingsSim::ETextRole::Small, ScreenKit::Quiet, Wide), 0.f);
	}
	return Column;
}

TSharedRef<SWidget> SPauseMenu::DrawKeys() const
{
	const float Larger = UPlayerSettings::OnScreen().TextScale();
	const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
	Column->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 20.f))
	[
		ScreenKit::Write(NSLOCTEXT("Felonious", "PauseControls", "Controls"), SettingsSim::ETextRole::Caption)
	];
	const TPair<FText, FText> Keys[] = {
		{ NSLOCTEXT("Felonious", "PauseKeyWalk", "W A S D"), NSLOCTEXT("Felonious", "PauseWalk", "Move") },
		{ NSLOCTEXT("Felonious", "PauseKeyMouse", "Mouse"), NSLOCTEXT("Felonious", "PauseLook", "Look around") },
		{ NSLOCTEXT("Felonious", "PauseKeyUse", "E"), NSLOCTEXT("Felonious", "PauseUse", "Pick up, open, put down") },
		{ NSLOCTEXT("Felonious", "PauseKeyWheel", "Wheel"), NSLOCTEXT("Felonious", "PauseLamp", "Raise or lower the lamp") },
		{ NSLOCTEXT("Felonious", "PauseKeyJump", "Space"), NSLOCTEXT("Felonious", "PauseJump", "Jump") },
		{ NSLOCTEXT("Felonious", "PauseKeyEsc", "Esc"), NSLOCTEXT("Felonious", "PausePause", "Pause") },
	};
	for (const TPair<FText, FText>& Key : Keys)
	{
		Column->AddSlot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 18.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(140.f * Larger)
				[
					ScreenKit::Write(Key.Key, SettingsSim::ETextRole::Body, ScreenKit::Amber)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(300.f * Larger)
				[
					ScreenKit::Write(Key.Value, SettingsSim::ETextRole::Body, ScreenKit::Words, 300.f * Larger)
				]
			]
		];
	}
	return Column;
}

void SPauseMenu::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (User.IsValid())
	{
		User->KeepPause();
	}
}

FReply SPauseMenu::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const int32 Count = static_cast<int32>(EButton::Count);
	const int32 Step = Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Tab ? 1 : Key == EKeys::Up || Key == EKeys::W ? Count - 1 : 0;
	if (Step != 0)
	{
		Chosen = static_cast<EButton>((static_cast<int32>(Chosen) + Step) % Count);
	}
	else if (!InKeyEvent.IsRepeat() && (Key == EKeys::Escape || Key == EKeys::P || Key == EKeys::Enter || Key == EKeys::SpaceBar))
	{
		Down = Key;
	}
	// Every key stops here: none of them may reach the room behind the menu.
	return FReply::Handled();
}

FReply SPauseMenu::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// Acts when the key comes up, and only on one that went down here: the room would see the rest of a held key.
	if (Down.IsValid() && InKeyEvent.GetKey() == Down)
	{
		const bool bBack = Down == EKeys::Escape || Down == EKeys::P;
		Down = FKey();
		Press(bBack ? EButton::Resume : Chosen);
	}
	return FReply::Handled();
}

FReply SPauseMenu::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Handled().SetUserFocus(AsShared());
}

void SPauseMenu::Press(EButton Button)
{
	UPauseUserComponent* Mine = User.Get();
	if (!Mine)
	{
		return;
	}
	switch (Button)
	{
	case EButton::Resume: Mine->Close(); break;
	case EButton::Settings: Mine->ShowSettings(); break;
	case EButton::Quit: Mine->Quit(); break;
	default: break;
	}
}
