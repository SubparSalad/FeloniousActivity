// What the tests in this folder share. See TestRoom.h.

#include "Tests/TestRoom.h"

#include "Core/GameRulesRow.h"
#include "Economy/EconomyComponent.h"
#include "Economy/EconomyDataRows.h"
#include "GameFramework/Actor.h"
#include "Growing/EquipmentRow.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tests/TestHallway.h"

namespace
{
	// Adds a component that was just made to its actor, and starts it as Play would.
	template <typename ComponentType>
	bool Start(FAutomationTestBase& Test, AActor& Actor, ComponentType& Component)
	{
		Component.RegisterComponent();
		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
		return Test.TestTrue(TEXT("The test room started the component (Begin Play ran)"), Component.HasBegunPlay());
	}

	bool StartMoney(FAutomationTestBase& Test, UEconomyComponent& Money)
	{
		return Start(Test, *Money.GetOwner(), Money) && Test.TestTrue(TEXT("The money side found its tables"), Money.GetView().bReady);
	}
}

namespace SimTests
{
	TStrongObjectPtr<UDataTable> ReadTable(FAutomationTestBase& Test, const TCHAR* File, UScriptStruct* RowStruct,
		const TCHAR* RenameFrom, const TCHAR* RenameTo)
	{
		const FString Path = FPaths::Combine(FPaths::ProjectDir(), TEXT("Data"), File);
		FString Csv;
		if (!Test.TestTrue(FString::Printf(TEXT("Read %s"), *Path), FFileHelper::LoadFileToString(Csv, *Path)))
		{
			return TStrongObjectPtr<UDataTable>();
		}
		if (RenameFrom != nullptr && RenameTo != nullptr)
		{
			Csv = Csv.Replace(RenameFrom, RenameTo);
		}

		TStrongObjectPtr<UDataTable> Table(NewObject<UDataTable>());
		Table->RowStruct = RowStruct;
		const TArray<FString> Problems = Table->CreateTableFromCSVString(Csv);
		for (const FString& Problem : Problems)
		{
			Test.AddError(FString::Printf(TEXT("%s: %s"), File, *Problem));
		}
		return Problems.IsEmpty() ? Table : TStrongObjectPtr<UDataTable>();
	}

	bool FPlantTables::Read(FAutomationTestBase& Test)
	{
		Strains = ReadTable(Test, TEXT("Growing/DT_PlantStrains.csv"), FPlantStrainRow::StaticStruct());
		Rules = ReadTable(Test, TEXT("Growing/DT_PlantRules.csv"), FPlantRulesRow::StaticStruct());
		return Strains.IsValid() && Rules.IsValid();
	}

	bool FMoneyTables::Read(FAutomationTestBase& Test)
	{
		GameRules = ReadTable(Test, TEXT("Core/DT_GameRules.csv"), FGameRulesRow::StaticStruct());
		Customers = ReadTable(Test, TEXT("Economy/DT_Customers.csv"), FCustomerRow::StaticStruct());
		PackageSizes = ReadTable(Test, TEXT("Economy/DT_PackageSizes.csv"), FPackageSizeRow::StaticStruct());
		GradePrices = ReadTable(Test, TEXT("Economy/DT_GradePrices.csv"), FGradePriceRow::StaticStruct());
		Bills = ReadTable(Test, TEXT("Economy/DT_Bills.csv"), FBillRow::StaticStruct());
		TrustRules = ReadTable(Test, TEXT("Economy/DT_TrustRules.csv"), FTrustRulesRow::StaticStruct());
		TrustEvents = ReadTable(Test, TEXT("Economy/DT_TrustEvents.csv"), FTrustEventRow::StaticStruct());
		return GameRules.IsValid() && Customers.IsValid() && PackageSizes.IsValid() && GradePrices.IsValid()
			&& Bills.IsValid() && TrustRules.IsValid() && TrustEvents.IsValid();
	}

	bool FRoom::Open(FAutomationTestBase& Test, const FPlantTables& Tables, const TCHAR* StrainRow, bool bSave)
	{
		// The save lives on the game instance, so the room needs one, as the real game has.
		Spawner.InitializeGameSubsystems();

		Pot = AddPot(Test, Tables, StrainRow, bSave);

		Tray = AddTray(Test, Tables, bSave);
		return Pot != nullptr && Tray != nullptr;
	}

	UPlantGrowthComponent* FRoom::AddPot(FAutomationTestBase& Test, const FPlantTables& Tables, const TCHAR* StrainRow, bool bSave, bool bLampFirst)
	{
		AActor& Actor = Spawner.SpawnActor<AActor>();
		UPlantGrowthComponent* Plant = NewObject<UPlantGrowthComponent>(&Actor);
		Plant->Strain.DataTable = Tables.Strains.Get();
		Plant->Strain.RowName = FName(StrainRow);
		Plant->Rules.DataTable = Tables.Rules.Get();
		Plant->Rules.RowName = FName(TEXT("VersionOne"));
		Plant->bSaveAndLoad = bSave;
		Plant->SaveId = TEXT("TestPot");
		if (bLampFirst)
		{
			HangLamp(*Plant);
		}
		return Start(Test, Actor, *Plant) ? Plant : nullptr;
	}

	UProductBatchComponent* FRoom::AddTray(FAutomationTestBase& Test, const FPlantTables& Tables, bool bSave)
	{
		AActor& Actor = Spawner.SpawnActor<AActor>();
		UProductBatchComponent* Batch = NewObject<UProductBatchComponent>(&Actor);
		Batch->RulesTable = Tables.Rules.Get();
		Batch->bSaveAndLoad = bSave;
		Batch->SaveId = TEXT("TestTray");
		return Start(Test, Actor, *Batch) ? Batch : nullptr;
	}

	UEconomyComponent& FRoom::MakeMoney(const FMoneyTables& Tables, bool bSave)
	{
		UEconomyComponent* Money = NewObject<UEconomyComponent>(&Spawner.SpawnActor<AActor>());
		Money->GameRules.DataTable = Tables.GameRules.Get();
		Money->GameRules.RowName = FName(TEXT("VersionOne"));
		Money->Customers = Tables.Customers.Get();
		Money->PackageSizes = Tables.PackageSizes.Get();
		Money->GradePrices = Tables.GradePrices.Get();
		Money->Bills = Tables.Bills.Get();
		Money->TrustRules.DataTable = Tables.TrustRules.Get();
		Money->TrustRules.RowName = FName(TEXT("Demo"));
		Money->TrustEvents = Tables.TrustEvents.Get();
		Money->Seed = 7;
		Money->bSaveAndLoad = bSave;
		return *Money;
	}

	UEconomyComponent* FRoom::AddMoney(FAutomationTestBase& Test, const FMoneyTables& Tables, bool bSave)
	{
		UEconomyComponent& Money = MakeMoney(Tables, bSave);
		return StartMoney(Test, Money) ? &Money : nullptr;
	}

	UTestHallway* FRoom::AddMoneyAndHallway(FAutomationTestBase& Test, const FMoneyTables& Tables, bool bSave, bool bHallwayFirst, int32 AsVersion)
	{
		UEconomyComponent& Money = MakeMoney(Tables, bSave);
		Money.PlayAsDemoVersion = AsVersion;
		AActor& Actor = Spawner.SpawnActor<AActor>();
		UTestHallway* Hallway = NewObject<UTestHallway>(&Actor);
		Hallway->Economy = &Money;
		const bool bStarted = bHallwayFirst
			? Start(Test, Actor, *Hallway) && StartMoney(Test, Money)
			: StartMoney(Test, Money) && Start(Test, Actor, *Hallway);
		return bStarted ? Hallway : nullptr;
	}

	void FRoom::HangLamp(UPlantGrowthComponent& Plant)
	{
		MoveLamp(Plant, Plant.GetLampStartNotch(StarterLamp()));
	}

	void FRoom::MoveLamp(UPlantGrowthComponent& Plant, int32 Notch)
	{
		const FEquipmentRow Row = StarterLamp();
		FGrowLampLight Lamp;
		Lamp.LightOutput = Row.LightOutput;
		Lamp.BestDistanceCm = Row.BestDistanceCm;
		Lamp.BurnDistanceCm = Row.BurnDistanceCm;
		Plant.SetLamp(Lamp, Row.HangMinCm + static_cast<float>(Notch) * Row.HangStepCm, true);
	}

	FEquipmentRow FRoom::StarterLamp()
	{
		FEquipmentRow Row;
		Row.LightOutput = 0.35f;
		Row.BestDistanceCm = 40.f;
		Row.BurnDistanceCm = 25.f;
		Row.HangStartCm = 80.f;
		Row.HangMinCm = 25.f;
		Row.HangMaxCm = 140.f;
		Row.HangStepCm = 5.f;
		return Row;
	}

	void FRoom::LookAfter(UPlantGrowthComponent& Plant, int32 Hours)
	{
		for (int32 Hour = 0; Hour < Hours; ++Hour)
		{
			if (Plant.GetLook().WaterLevel < 0.4f)
			{
				Plant.AddWater(0.4f);
			}
			Plant.AdvanceGameHours(1);
		}
	}

	void FRoom::GrowUntilRipe(UPlantGrowthComponent& Plant)
	{
		for (int32 Hour = 0; Hour < 100 * 24 && Plant.GetLook().Stage != EPlantStage::Ripe; ++Hour)
		{
			LookAfter(Plant, 1);
		}
	}
}
