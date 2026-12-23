// Listens to a pot, a tray or the money side the way a Blueprint does, and notes what it was
// told, so a test can see that everybody hears of a change, and when.
//
// It can also stand in for the phone of build week 14 (docs/guides/build-weeks/weeks-14-18.md),
// which saves an order's text at the moment it hears of the order.

#pragma once

#include "CoreMinimal.h"
#include "Economy/EconomyDataRows.h"
#include "Growing/PlantDataRows.h"
#include "Saving/SaveStore.h"
#include "UObject/Object.h"
#include "TestWatcher.generated.h"

class UEconomyComponent;
class UPlantGrowthComponent;
class UProductBatchComponent;

UCLASS(NotBlueprintable)
class UTestWatcher : public UObject
{
	GENERATED_BODY()

public:
	void WatchPot(UPlantGrowthComponent& Pot);
	void WatchTray(UProductBatchComponent& Tray);

	/** Saves a text for every order this money side hears of from now on, as the phone will. */
	void SaveTextsOf(UEconomyComponent& InEconomy);

	/** What the pot's last On Look Changed said, and the tray's last On View Changed. */
	FPlantLook LastLook;
	FProductBatchView LastView;

	/** How many texts it saved. The section holds that number and nothing else. */
	int32 TextsSaved = 0;

	/** The orders that were in the save when it had just saved a text. */
	SaveSim::FSection OrdersThen;

	/** A part of the save as it is now, or an empty one if the save doesn't have it. */
	SaveSim::FSection SavedNow(uint16 Type) const;

private:
	UFUNCTION()
	void HandleLookChanged(const FPlantLook& Look);

	UFUNCTION()
	void HandleViewChanged(const FProductBatchView& View);

	UFUNCTION()
	void HandleEconomyEvent(const FEconomyEvent& Event);

	UPROPERTY()
	TObjectPtr<UEconomyComponent> Economy;
};
