// What the tests in this folder share. See TestRoom.h.

#include "Tests/TestRoom.h"

#include "Core/GameRulesRow.h"
#include "Crafting/CraftingRows.h"
#include "Crafting/WeighingComponent.h"
#include "Day/GameClockComponent.h"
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
#include "Phone/PhoneComponent.h"
#include "Saving/SaveGameSubsystem.h"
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

	float TrueGrams(const UProductBatchComponent& Buds)
	{
		return Buds.GetTrueGrams();
	}

	bool FScaleTables::Read(FAutomationTestBase& Test)
	{
		GameRules = ReadTable(Test, TEXT("Core/DT_GameRules.csv"), FGameRulesRow::StaticStruct());
		PackageSizes = ReadTable(Test, TEXT("Economy/DT_PackageSizes.csv"), FPackageSizeRow::StaticStruct());
		CraftRules = ReadTable(Test, TEXT("Crafting/DT_CraftRules.csv"), FCraftRulesRow::StaticStruct());
		RecipeSteps = ReadTable(Test, TEXT("Crafting/DT_RecipeSteps.csv"), FRecipeStepRow::StaticStruct());
		Equipment = ReadTable(Test, TEXT("Growing/DT_Equipment.csv"), FEquipmentRow::StaticStruct());
		return GameRules.IsValid() && PackageSizes.IsValid() && CraftRules.IsValid() && RecipeSteps.IsValid() && Equipment.IsValid();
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

	UWeighingComponent* FRoom::AddScale(FAutomationTestBase& Test, const FScaleTables& Tables, bool bSave)
	{
		AActor& Actor = Spawner.SpawnActor<AActor>();
		UWeighingComponent* Scale = NewObject<UWeighingComponent>(&Actor);
		const auto Row = [](FDataTableRowHandle& Handle, const TStrongObjectPtr<UDataTable>& Table, const TCHAR* Name)
		{
			Handle.DataTable = Table.Get();
			Handle.RowName = FName(Name);
		};
		Row(Scale->GameRules, Tables.GameRules, TEXT("VersionOne"));
		Row(Scale->CraftRules, Tables.CraftRules, TEXT("VersionOne"));
		Row(Scale->WeighStep, Tables.RecipeSteps, TEXT("Bag_Zip_1"));
		Row(Scale->ScaleRow, Tables.Equipment, TEXT("Scale_Pocket"));
		Row(Scale->BaggieRow, Tables.Equipment, TEXT("Baggies_100"));
		Scale->PackageSizes = Tables.PackageSizes.Get();
		Scale->Seed = 7;
		Scale->bSaveAndLoad = bSave;
		Scale->SaveId = TEXT("TestScale");
		return Start(Test, Actor, *Scale) ? Scale : nullptr;
	}

	bool FRoom::FillJar(UProductBatchComponent& Jar, const FPlantTables& Plants, const FScaleTables& Tables, float Grams)
	{
		FDataTableRowHandle Strain;
		Strain.DataTable = Plants.Strains.Get();
		Strain.RowName = FName(TEXT("ShortNotice"));
		FDataTableRowHandle Rules;
		Rules.DataTable = Plants.Rules.Get();
		Rules.RowName = FName(TEXT("VersionOne"));
		FDataTableRowHandle Lamp;
		Lamp.DataTable = Tables.Equipment.Get();
		Lamp.RowName = FName(TEXT("Lamp_GC75"));
		return Jar.FillStartingJar(Strain, Rules, Lamp, Grams, FName(TEXT("PlumbersChoice")));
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

	UPhoneComponent* FRoom::AddMoneyAndPhone(FAutomationTestBase& Test, const FMoneyTables& Tables, UDataTable* Lines, bool bSave)
	{
		UEconomyComponent& Money = MakeMoney(Tables, bSave);
		AActor& Actor = *Money.GetOwner();
		UPhoneComponent* Phone = NewObject<UPhoneComponent>(&Actor);
		Phone->Lines = Lines;
		// On the game state the phone listens before the money side begins play, whichever was added
		// first. Here a component begins play as soon as it is registered, so the phone goes first.
		return Start(Test, Actor, *Phone) && StartMoney(Test, Money) ? Phone : nullptr;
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

	UPhoneComponent* FRoom::AddPhoneAsTheGameDoes(FAutomationTestBase& Test)
	{
		AActor& Actor = Spawner.SpawnActor<AActor>();
		UEconomyComponent* Money = NewObject<UEconomyComponent>(&Actor);
		UPhoneComponent* Phone = NewObject<UPhoneComponent>(&Actor);
		return Start(Test, Actor, *Phone) && StartMoney(Test, *Money) ? Phone : nullptr;
	}

	UGameClockComponent* FRoom::AddClock(FAutomationTestBase& Test, UDataTable* GameRules)
	{
		AActor& Actor = Spawner.SpawnActor<AActor>();
		UGameClockComponent* Clock = NewObject<UGameClockComponent>(&Actor);
		Clock->GameRules.DataTable = GameRules;
		Clock->GameRules.RowName = FName(TEXT("VersionOne"));
		return Start(Test, Actor, *Clock) ? Clock : nullptr;
	}

	// Deletes the tests' own save, so nothing is left from the last test. False if the save
	// subsystem isn't there or isn't using the tests' folder.
	bool ClearTestSave(FAutomationTestBase& Test, const FRoom& Room)
	{
		const FString Folder = USaveGameSubsystem::GetSaveFolder();
		if (!Test.TestTrue(FString::Printf(TEXT("The save folder is the tests' own (%s)"), *Folder), Folder.EndsWith(TEXT("FeloniousTests"))))
		{
			return false;
		}
		USaveGameSubsystem* Save = USaveGameSubsystem::Get(Room.Pot);
		if (!Test.TestTrue(TEXT("The room has a save, and it can be written"), Save != nullptr && Save->CanSave()))
		{
			return false;
		}
		// Deletes nothing unless the save that is open is in that folder too.
		return Test.TestTrue(FString::Printf(TEXT("The open save is the tests' own (%s)"), *Save->GetOpenFolder()), Save->GetOpenFolder() == Folder)
			&& Test.TestTrue(TEXT("The tests' last save can be deleted"), Save->DeleteSave() && Save->CanSave());
	}
}
