// The pause menu, over the darkened room: Resume, Settings and Quit, with the keys beside them.
// Up and down pick a button, Enter presses it, and Esc goes back to the room.

#pragma once

#include "InputCoreTypes.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class UPauseUserComponent;

class SPauseMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPauseMenu) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UPauseUserComponent* InUser);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	enum class EButton : uint8 { Resume, Settings, Quit, Count };

	TSharedRef<SVerticalBox> DrawButtons();
	TSharedRef<SWidget> DrawKeys() const;
	void Press(EButton Button);

	TWeakObjectPtr<UPauseUserComponent> User;
	EButton Chosen = EButton::Resume;
	FKey Down; // Esc, Enter or Space, which acts when it comes up
};
