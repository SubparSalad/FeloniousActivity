// Listens to a pot, a tray or the money side, for the tests. See TestWatcher.h.

#include "Tests/TestWatcher.h"

#include "Economy/EconomyComponent.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"

void UTestWatcher::WatchPot(UPlantGrowthComponent& Pot)
{
	Pot.OnLookChanged.AddDynamic(this, &UTestWatcher::HandleLookChanged);
}

void UTestWatcher::WatchTray(UProductBatchComponent& Tray)
{
	Tray.OnViewChanged.AddDynamic(this, &UTestWatcher::HandleViewChanged);
}

void UTestWatcher::SaveTextsOf(UEconomyComponent& InEconomy)
{
	Economy = &InEconomy;
	InEconomy.OnEconomyEvent.AddDynamic(this, &UTestWatcher::HandleEconomyEvent);
}

SaveSim::FSection UTestWatcher::SavedNow(uint16 Type) const
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(Economy.Get());
	const SaveSim::FSection* Found = Save != nullptr ? Save->FindSection(Type, FString()) : nullptr;
	return Found != nullptr ? *Found : SaveSim::FSection();
}

void UTestWatcher::HandleLookChanged(const FPlantLook& Look)
{
	LastLook = Look;
}

void UTestWatcher::HandleViewChanged(const FProductBatchView& View)
{
	LastView = View;
}

void UTestWatcher::HandleEconomyEvent(const FEconomyEvent& Event)
{
	USaveGameSubsystem* Save = USaveGameSubsystem::Get(Economy.Get());
	if (Event.Type != EEconomyEventType::OrderTexted || Save == nullptr)
	{
		return;
	}
	++TextsSaved;
	SaveSim::FSection Texts;
	Texts.Version = SaveSim::PhoneVersion;
	Texts.Payload.push_back(static_cast<std::uint8_t>(TextsSaved));
	Save->WriteSection(SaveSim::Section::Phone, FString(), MoveTemp(Texts), Save->GetRunNumber());
	OrdersThen = SavedNow(SaveSim::Section::Orders);
}
