// The two screens a night can end in, over the whole room: the day's summary, with Wake up and Save and quit, and the
// eviction. Both work with the mouse, and Enter does the first thing: it wakes you up, or starts over.

#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "InputCoreTypes.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class UNightUserComponent;
struct FNightSummary;
struct FPhoneTables;

class SNightSummaryScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SNightSummaryScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UNightUserComponent* InUser, const FNightSummary& Night, const FPhoneTables& Tables);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	FReply WakeUp();
	FReply Quit();

	TWeakObjectPtr<UNightUserComponent> User;
	double OpenedAt = 0.0;
};

class SEvictionScreen : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEvictionScreen) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UNightUserComponent* InUser, const FPhoneTables& Tables);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

private:
	FReply StartOver();
	FReply Quit();

	TWeakObjectPtr<UNightUserComponent> User;
	double OpenedAt = 0.0;
};
