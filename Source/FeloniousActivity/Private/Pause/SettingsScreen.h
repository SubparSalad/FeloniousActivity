// The settings: four tabs, and a row for each setting of this version, drawn from DT_Settings. Up and down pick a
// row, left and right change it, Q and E switch tabs, Esc goes back. The mouse does it all too.
// It belongs to nobody: whoever shows it says what Back does, so that a title screen can use it as well.

#pragma once

#include "InputCoreTypes.h"
#include "UI/SettingsModel.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SScrollBox;
class UPlayerSettings;

class SSettingsScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SSettingsScreen) {}
		SLATE_EVENT(FSimpleDelegate, OnBack)
		/** Every frame, also while the game is paused. */
		SLATE_EVENT(FSimpleDelegate, OnFrame)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UPlayerSettings* InSettings);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	/** Draws everything again, at the text size asked for now. */
	void Draw();
	TSharedRef<SWidget> DrawTabs();
	TSharedRef<SWidget> DrawRow(int32 Index);
	TSharedRef<SWidget> DrawArrow(int32 Index, int32 Direction);
	TSharedRef<SWidget> DrawQuestion();

	void OpenTab(int32 Which);
	/** Picks a row, or past the rows Defaults and then Back. */
	void Choose(int32 Index);
	void Change(int32 Index, int32 Direction);
	void PressChosen();
	void Defaults();
	void Back();
	bool IsAsking() const;

	TWeakObjectPtr<UPlayerSettings> Settings;
	FSimpleDelegate OnBack;
	FSimpleDelegate OnFrame;

	int32 Tab = 0;
	TArray<FName> Rows;
	TArray<TSharedPtr<SWidget>> RowWidgets;
	TSharedPtr<SScrollBox> List;
	int32 Chosen = 0;
	bool bKeep = false;       // which answer the keys are at: Change back is the safe one
	bool bWasAsking = false;
	float DrawnTextScale = 0.f;
	FKey Down;                // the key that acts when it comes up
};
