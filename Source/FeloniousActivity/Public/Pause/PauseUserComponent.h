// The pause menu and the settings, on the PC of the player who opened them. It hangs on their player controller from
// the first time they press Esc.
//
// Playing alone, the room stops while the menu is up. With somebody else in the room it never does, and it runs on
// the moment a friend joins: docs/ui/README.md, screen 10.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PauseUserComponent.generated.h"

class APlayerController;
class SWidget;

UCLASS()
class FELONIOUSACTIVITY_API UPauseUserComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPauseUserComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Shows the menu to this player, unless another screen has the keys. */
	static void Open(APlayerController* Player);

	/** Closes it if it is up: for a screen that can't wait, such as an offer at the door. */
	static void CloseFor(const APlayerController* Player);

	static bool IsOpenFor(const APlayerController* Player);

	bool IsOpen() const { return Screen.IsValid(); }
	bool IsAtSettings() const { return bAtSettings; }

	void ShowMenu();
	void ShowSettings();
	void Close();
	void Quit();

	/** Whether somebody else is in the room, so that it runs on. */
	bool HasCompany() const;

	/** Stops the room, or lets it run on if a friend has joined. The screens call it every frame, for a friend who leaves. */
	void KeepPause();

private:
	APlayerController* GetPlayer() const;
	void Show(const TSharedRef<SWidget>& Next);
	void SetPaused(bool bPause);

	TSharedPtr<SWidget> Screen;
	bool bAtSettings = false;
	bool bPausedRoom = false;
	FDelegateHandle Joining;
};
