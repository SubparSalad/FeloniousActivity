// The room's pot and its lamp across a restart: the pot comes back as it was left, its lamp hangs
// where it did and its timer carries on by the plant's age. No level is opened.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/ActorTestSpawner.h"
#include "Core/GameRulesRow.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMeshActor.h"
#include "Growing/PlantGrowthComponent.h"
#include "Interact/LightToggle.h"
#include "Interact/PottedPlant.h"
#include "Saving/SaveGameSubsystem.h"

namespace
{
	// A pot that saves, under a lamp 80 cm above its soil, started as Play would. With a hanger the lamp can be moved.
	APottedPlant* Stand(FAutomationTestBase& Test, FActorTestSpawner& Spawner, ALightToggle*& OutLamp, bool bHanger = false)
	{
		UDataTable* Strains = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_PlantStrains.DT_PlantStrains"));
		UDataTable* Rules = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_PlantRules.DT_PlantRules"));
		UDataTable* Equipment = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_Equipment.DT_Equipment"));
		if (!Test.TestTrue(TEXT("The pot's tables are there"), Strains && Rules && Equipment))
		{
			return nullptr;
		}
		OutLamp = &Spawner.SpawnActorAt<ALightToggle>(FVector(0.f, 0.f, 99.f), FRotator::ZeroRotator);
		APottedPlant& Pot = Spawner.SpawnActorAt<APottedPlant>(FVector::ZeroVector, FRotator::ZeroRotator);
		UPlantGrowthComponent* Growth = Pot.GetGrowth();
		Growth->Strain.DataTable = Strains;
		Growth->Strain.RowName = TEXT("QuietNeighbor");
		Growth->Rules.DataTable = Rules;
		Growth->Rules.RowName = TEXT("VersionOne");
		Growth->bSaveAndLoad = true;
		Growth->SaveId = TEXT("TimerPot");
		Pot.Lamp = OutLamp;
		Pot.LampRow.DataTable = Equipment;
		Pot.LampRow.RowName = TEXT("Lamp_GC75");
		if (bHanger)
		{
			AStaticMeshActor& Hanger = Spawner.SpawnActorAt<AStaticMeshActor>(FVector(0.f, 0.f, 260.f), FRotator::ZeroRotator);
			Hanger.SetMobility(EComponentMobility::Movable);
			OutLamp->SetMobility(EComponentMobility::Movable);
			Pot.Hanger = &Hanger;
		}
		OutLamp->DispatchBeginPlay();
		Pot.DispatchBeginPlay();
		return &Pot;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FClockTableTest, "FeloniousActivity.Studio.The clock's table is in the project",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FClockTableTest::RunTest(const FString& Parameters)
{
	// The game state loads this one. Without it no time passes and nothing grows.
	const UDataTable* Rules = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_GameRules.DT_GameRules"));
	const FGameRulesRow* Row = Rules ? Rules->FindRow<FGameRulesRow>(TEXT("VersionOne"), TEXT("FClockTableTest")) : nullptr;
	if (!TestNotNull(TEXT("DT_GameRules has its VersionOne row"), Row))
	{
		return false;
	}
	TestTrue(TEXT("A day takes time"), Row->RealMinutesPerGameDay > 0.f);
	TestEqual(TEXT("A new run starts at 4:20"), Row->NewRunClockMinute, 260);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPotTimerComesBackTest, "FeloniousActivity.Studio.A loaded pot keeps its lamp timer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPotTimerComesBackTest::RunTest(const FString& Parameters)
{
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& Probe = Spawner.SpawnActor<AActor>();
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(&Probe);
		if (!TestTrue(TEXT("The save is the tests' own"), Save != nullptr && Save->CanSave()
				&& Save->GetOpenFolder().EndsWith(TEXT("FeloniousTests")) && Save->DeleteSave()))
		{
			return false;
		}
	}
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ALightToggle* Lamp = nullptr;
		APottedPlant* Pot = Stand(*this, Spawner, Lamp);
		if (Pot == nullptr)
		{
			return false;
		}
		Pot->GetGrowth()->PlantSeed();
		Lamp->SetOn(true);
		Pot->GetGrowth()->AdvanceGameHours(12);
		TestFalse(TEXT("Twelve hours after sowing the timer turns the lamp off"), Lamp->IsOn());
		Pot->GetGrowth()->AdvanceGameHours(6);
	}
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ALightToggle* Lamp = nullptr;
		APottedPlant* Pot = Stand(*this, Spawner, Lamp);
		if (Pot == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The plant came back, in its soil"), Pot->GetGrowth()->WasRestored() && Pot->HasSoil());
		TestFalse(TEXT("The lamp is off, as it was left, though the level starts it on"), Lamp->IsOn());
		Pot->GetGrowth()->AdvanceGameHours(6);
		TestTrue(TEXT("A day after sowing the timer turns it on again"), Lamp->IsOn());
		Pot->GetGrowth()->AdvanceGameHours(12);
		TestFalse(TEXT("And off again twelve hours later"), Lamp->IsOn());

		AActor& Probe = Spawner.SpawnActor<AActor>();
		if (USaveGameSubsystem* Save = USaveGameSubsystem::Get(&Probe))
		{
			Save->DeleteSave();
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPotLampHeightTest, "FeloniousActivity.Studio.A lamp moves by notches and hangs where it was left",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPotLampHeightTest::RunTest(const FString& Parameters)
{
	const auto Hangs = [this](const TCHAR* What, const APottedPlant& Pot, float HeightCm)
	{
		TestTrue(What, FMath::IsNearlyEqual(Pot.GetLampHeightCm(), HeightCm, 0.1f));
		TestTrue(TEXT("The hanger reaches the lamp"), FMath::IsNearlyEqual(
			Pot.Hanger->GetActorLocation().Z - Pot.Hanger->GetActorScale3D().Z * 100.0, Pot.Lamp->GetActorLocation().Z, 0.1));
	};
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& Probe = Spawner.SpawnActor<AActor>();
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(&Probe);
		if (!TestTrue(TEXT("The save is the tests' own"), Save != nullptr && Save->CanSave()
				&& Save->GetOpenFolder().EndsWith(TEXT("FeloniousTests")) && Save->DeleteSave()))
		{
			return false;
		}
	}
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ALightToggle* Lamp = nullptr;
		APottedPlant* Pot = Stand(*this, Spawner, Lamp, true);
		if (Pot == nullptr)
		{
			return false;
		}
		Pot->GetGrowth()->PlantSeed();
		TestTrue(TEXT("The lamp and its hanger lead to the pot"), APottedPlant::WithLampPart(Lamp) == Pot && APottedPlant::WithLampPart(Pot->Hanger) == Pot);
		Pot->MoveLamp(1);
		Hangs(TEXT("One notch up"), *Pot, 85.f);
		Pot->MoveLamp(100);
		Hangs(TEXT("No higher than the row allows"), *Pot, 140.f);
		Pot->MoveLamp(-100);
		Hangs(TEXT("No lower than the row allows"), *Pot, 25.f);
		Pot->MoveLamp(-1);
		Hangs(TEXT("The lowest notch is the last"), *Pot, 25.f);
		Pot->MoveLamp(4);
		Hangs(TEXT("Four notches up again"), *Pot, 45.f);
		TestEqual(TEXT("Lower than it started"), Pot->GetLampRaises(), -7);
		TestTrue(TEXT("The plant is told"), FMath::IsNearlyEqual(Pot->GetGrowth()->GetLampHeightAboveSoilCm(), 45.f, 0.1f));
	}
	{
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ALightToggle* Lamp = nullptr;
		APottedPlant* Pot = Stand(*this, Spawner, Lamp, true);
		if (Pot == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("The plant came back"), Pot->GetGrowth()->WasRestored());
		Hangs(TEXT("The lamp hangs below its start, as it was left"), *Pot, 45.f);

		AActor& Probe = Spawner.SpawnActor<AActor>();
		if (USaveGameSubsystem* Save = USaveGameSubsystem::Get(&Probe))
		{
			Save->DeleteSave();
		}
	}
	return true;
}

#endif
