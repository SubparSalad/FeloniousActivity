// The game's clock inside Unreal: that time passes, the pot grows with it, and the minute and the
// run's seed are still there after the game is closed. The arithmetic is tested without Unreal
// (Tests/GameClockTests.cpp).

#include "Core/GameRulesRow.h"
#include "Day/GameClockComponent.h"
#include "Economy/EconomyComponent.h"
#include "GameFramework/Actor.h"
#include "Growing/PlantGrowthComponent.h"
#include "Misc/AutomationTest.h"
#include "Saving/SaveGameSubsystem.h"
#include "Saving/SaveSections.h"
#include "Tests/TestRoom.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClockKeepsTheDayTest, "FeloniousActivity.Clock.Time passes, grows the pot and is still there after a restart",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FClockKeepsTheDayTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	const TStrongObjectPtr<UDataTable> Rules = SimTests::ReadTable(*this, TEXT("Core/DT_GameRules.csv"), FGameRulesRow::StaticStruct());
	if (!Tables.Read(*this) || !Rules.IsValid())
	{
		return false;
	}

	int64 Seed = 0;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !SimTests::ClearTestSave(*this, Room))
		{
			return false;
		}
		UGameClockComponent* Clock = Room.AddClock(*this, Rules.Get());
		UPlantGrowthComponent* Pot = Room.AddPot(*this, Tables, TEXT("ShortNotice"), false);
		if (Clock == nullptr || Pot == nullptr)
		{
			return false;
		}
		Seed = Clock->GetSeed();
		TestTrue(TEXT("A new run starts at 4:20 in the morning"), Clock->GetMinute() == static_cast<int64>(260));
		TestTrue(TEXT("The run has a seed for its sky"), Seed != 0);

		Clock->SkipMinutes(40);
		TestTrue(TEXT("40 minutes on, it reads 5:00"), Clock->GetMinute() == static_cast<int64>(300));
		TestTrue(TEXT("The hour that ended grew the pot"), Pot->GetGameHoursSinceSown() == 1);

		Clock->SkipMinutes(24 * 60);
		TestTrue(TEXT("A day later the pot has had every hour of it"), Pot->GetGameHoursSinceSown() == 25);

		// A 15-minute day is 1.6 game minutes a second, so 6.25 seconds are 10 minutes.
		Clock->TickComponent(6.25f, LEVELTICK_All, nullptr);
		TestTrue(TEXT("Time passes by itself"), Clock->GetMinute() == static_cast<int64>(1750));
		Clock->SetRunning(false);
		Clock->TickComponent(6.25f, LEVELTICK_All, nullptr);
		TestTrue(TEXT("A stopped clock stays"), Clock->GetMinute() == static_cast<int64>(1750));

		// Quitting: Unreal ends play, and the minute between two hours is written then.
		Clock->GetOwner()->Destroy();
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Clock, FString()) : nullptr;
		SaveSim::FClockSave Saved;
		std::string Problem;
		TestTrue(TEXT("The save holds the minute play ended on"), Section != nullptr && SaveSim::ReadClock(*Section, Saved, Problem) && Saved.GameMinutes == 1750);
	}

	// The game opened again.
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		UGameClockComponent* Clock = Room.AddClock(*this, Rules.Get());
		if (Clock == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("It is the time it was left at"), Clock->GetMinute() == static_cast<int64>(1750));
		TestTrue(TEXT("The sky has the same seed"), Clock->GetSeed() == Seed);
		SimTests::ClearTestSave(*this, Room);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClockFollowsMoneyTest, "FeloniousActivity.Clock.A save with no clock starts at the time the money had reached",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FClockFollowsMoneyTest::RunTest(const FString& Parameters)
{
	SimTests::FPlantTables Tables;
	SimTests::FMoneyTables MoneyTables;
	if (!Tables.Read(*this) || !MoneyTables.Read(*this))
	{
		return false;
	}
	constexpr int64 Later = 3 * 24 * 60 + 600;
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false) || !SimTests::ClearTestSave(*this, Room))
		{
			return false;
		}
		UEconomyComponent* Money = Room.AddMoney(*this, MoneyTables, true);
		if (Money == nullptr)
		{
			return false;
		}
		Money->AdvanceToMinute(Later);
	}
	{
		SimTests::FRoom Room;
		if (!Room.Open(*this, Tables, TEXT("ShortNotice"), false))
		{
			return false;
		}
		UGameClockComponent* Clock = Room.AddClock(*this, MoneyTables.GameRules.Get());
		if (Clock == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The clock starts where the money is, not back at the start"), Clock->GetMinute() == Later);
		SimTests::ClearTestSave(*this, Room);
	}
	return true;
}
