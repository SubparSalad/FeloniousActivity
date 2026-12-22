// What the tests in this folder share. See TestRoom.h.

#include "Tests/TestRoom.h"

#include "GameFramework/Actor.h"
#include "Growing/PlantDataRows.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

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

	bool FRoom::Open(FAutomationTestBase& Test, const FPlantTables& Tables, const TCHAR* StrainRow, bool bSave)
	{
		// The save lives on the game instance, so the room needs one, as the real game has.
		Spawner.InitializeGameSubsystems();

		Pot = AddPot(Test, Tables, StrainRow, bSave);

		AActor& TrayActor = Spawner.SpawnActor<AActor>();
		Tray = NewObject<UProductBatchComponent>(&TrayActor);
		Tray->RulesTable = Tables.Rules.Get();
		Tray->bSaveAndLoad = bSave;
		Tray->SaveId = TEXT("TestTray");
		return Start(Test, TrayActor, *Tray) && Pot != nullptr;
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

	void FRoom::HangLamp(UPlantGrowthComponent& Plant)
	{
		// The numbers only have to grow a plant: the real lamp's are in DT_Equipment, whose row
		// type is the game's and not this plugin's.
		FGrowLampLight Lamp;
		Lamp.LightOutput = 0.35f;
		Lamp.BestDistanceCm = 40.f;
		Lamp.BurnDistanceCm = 25.f;
		Plant.SetLamp(Lamp, 80.f, true);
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
