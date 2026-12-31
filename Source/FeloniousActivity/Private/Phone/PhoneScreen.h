// The phone's screen, over the room: the threads along the top, the open thread's texts under them, a card
// under each order, and your price at the bottom. Works with the mouse and with keys: 1 accepts, 2 declines,
// 3 lowers the price, 4 raises it, Tab opens the next thread, E closes.

#pragma once

#include "Framework/SlateDelegates.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SScrollBox;
class STextBlock;
class SWrapBox;
class UEconomyComponent;
class UPhoneComponent;
class UPhoneUserComponent;
struct FPhoneCardView;

/** The look of the phone, for other screens over the room to share. */
namespace PhoneScreen
{
	/** From a hex code, such as 0x1a1d23. */
	FLinearColor Color(uint32 Hex);
	TSharedRef<STextBlock> Write(const FText& Words, float Size, const FLinearColor& Ink);
	TSharedRef<SWidget> Button(const FText& Words, const FLinearColor& Fill, const FOnClicked& Clicked);
}

class SPhoneScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPhoneScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UPhoneUserComponent* InUser, UPhoneComponent* InPhone);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	/** Draws everything again, from what the phone holds now. */
	void Draw();
	TSharedRef<SWidget> DrawCard(const FPhoneCardView& Card);

	FReply AnswerOrder(int32 OrderId, bool bAccept);
	FReply StepPrice(bool bHigher);
	FText PriceNow() const;
	FReply ShowThread(FName Thread);
	FReply Close();

	TWeakObjectPtr<UPhoneUserComponent> User;
	TWeakObjectPtr<UPhoneComponent> Phone;
	TWeakObjectPtr<UEconomyComponent> Economy;
	TSharedPtr<SWrapBox> Tabs;
	TSharedPtr<SScrollBox> Feed;

	TArray<FName> Threads; // the one with the newest text first
	FName Shown;
	int32 ShownTexts = 0;
	int32 Waiting = 0; // the order that 1 and 2 answer, or 0
	FKey Closing;      // the key that went down to close it
};
