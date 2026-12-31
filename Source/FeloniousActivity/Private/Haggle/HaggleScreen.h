// The choice a haggling customer leaves you: hold your price, or meet in the middle. Works with the mouse and with keys:
// 1 holds, 2 meets, E shuts the door on them.

#pragma once

#include "Haggle/HaggleUserComponent.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SHaggleScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SHaggleScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UHaggleUserComponent* InUser, const FText& Name, const FHaggleView& Offer);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	FReply Choose(bool bHold);
	FReply ShutDoor();

	TWeakObjectPtr<UHaggleUserComponent> User;
	int32 OrderId = 0;
	bool bShutting = false; // E went down here, and not to hand over the bag
	double OpenedAt = 0.0;
};
