// What the tests in this folder share: the project's own data tables, read straight
// from their CSV files, and an empty room with one pot and one tray in it. The money side
// comes in when a test asks for it.
//
// The room is a small world of its own that Unreal makes for the test and throws away
// afterwards. No level is opened, and nothing in Content/ is needed.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorTestSpawner.h"
#include "Engine/DataTable.h"
#include "UObject/StrongObjectPtr.h"

class AActor;
class FAutomationTestBase;
class UEconomyComponent;
class UGameClockComponent;
class UPhoneComponent;
class UPlantGrowthComponent;
class UProductBatchComponent;
class UTestHallway;
class UWeighingComponent;
struct FEquipmentRow;

namespace SimTests
{
	// A table made from a CSV file in Data/, such as "Growing/DT_PlantStrains.csv". RenameFrom and
	// RenameTo change words in the text first, for a test about a row that is gone. Fails the test,
	// and says why, when the file can't be read.
	TStrongObjectPtr<UDataTable> ReadTable(FAutomationTestBase& Test, const TCHAR* File, UScriptStruct* RowStruct,
		const TCHAR* RenameFrom = nullptr, const TCHAR* RenameTo = nullptr);

	// The tables a pot needs.
	struct FPlantTables
	{
		TStrongObjectPtr<UDataTable> Strains; // DT_PlantStrains
		TStrongObjectPtr<UDataTable> Rules;   // DT_PlantRules

		bool Read(FAutomationTestBase& Test);
	};

	// The tables the money side needs.
	struct FMoneyTables
	{
		TStrongObjectPtr<UDataTable> GameRules;    // DT_GameRules
		TStrongObjectPtr<UDataTable> Customers;    // DT_Customers
		TStrongObjectPtr<UDataTable> PackageSizes; // DT_PackageSizes
		TStrongObjectPtr<UDataTable> GradePrices;  // DT_GradePrices
		TStrongObjectPtr<UDataTable> Bills;        // DT_Bills
		TStrongObjectPtr<UDataTable> TrustRules;   // DT_TrustRules
		TStrongObjectPtr<UDataTable> TrustEvents;  // DT_TrustEvents

		bool Read(FAutomationTestBase& Test);
	};

	// What is truly in a tray or a jar. Its view says it to a tenth of a gram.
	float TrueGrams(const UProductBatchComponent& Buds);

	// The tables the scale needs.
	struct FScaleTables
	{
		TStrongObjectPtr<UDataTable> GameRules;    // DT_GameRules
		TStrongObjectPtr<UDataTable> PackageSizes; // DT_PackageSizes
		TStrongObjectPtr<UDataTable> CraftRules;   // DT_CraftRules
		TStrongObjectPtr<UDataTable> RecipeSteps;  // DT_RecipeSteps
		TStrongObjectPtr<UDataTable> Equipment;    // DT_Equipment

		bool Read(FAutomationTestBase& Test);
	};

	// A room with a pot and a tray, on the server as in a solo game.
	class FRoom
	{
	public:
		// The pot starts with a seed in it and no lamp. With bSave, the pot and the tray save
		// themselves, and come back in the next room that has it on, as they do when the game is
		// closed and opened again.
		bool Open(FAutomationTestBase& Test, const FPlantTables& Tables, const TCHAR* StrainRow, bool bSave);

		// Another pot in the same room, or null (and a failed test) if it couldn't start. With
		// bLampFirst its lamp speaks before the pot has started, as it can in a level, where actors
		// start in no fixed order.
		UPlantGrowthComponent* AddPot(FAutomationTestBase& Test, const FPlantTables& Tables, const TCHAR* StrainRow, bool bSave, bool bLampFirst = false);

		// Another tray, or null (and a failed test) if it couldn't start.
		UProductBatchComponent* AddTray(FAutomationTestBase& Test, const FPlantTables& Tables, bool bSave);

		// The pocket scale and its pack of baggies. Always the same grabs. Null (and a failed test) if it couldn't start.
		UWeighingComponent* AddScale(FAutomationTestBase& Test, const FScaleTables& Tables, bool bSave);

		// Fills an empty tray the way a new run fills the stash jar.
		static bool FillJar(UProductBatchComponent& Jar, const FPlantTables& Plants, const FScaleTables& Tables, float Grams);

		// The money side: the jar, the regulars and their orders, on day 1 of version one. Always the
		// same week of texts. Null (and a failed test) if it couldn't start.
		UEconomyComponent* AddMoney(FAutomationTestBase& Test, const FMoneyTables& Tables, bool bSave);

		// The money side with the phone beside it, on one actor as they are on the game state. Lines is
		// DT_Barks. Null (and a failed test) if either couldn't start.
		UPhoneComponent* AddMoneyAndPhone(FAutomationTestBase& Test, const FMoneyTables& Tables, UDataTable* Lines, bool bSave);

		/** The two as the game has them: no table set by hand, so the phone hands the money side the built ones. */
		UPhoneComponent* AddPhoneAsTheGameDoes(FAutomationTestBase& Test);

		// The money side and the hallway outside the front door (TestHallway.h). With bHallwayFirst
		// the hallway starts before the money side, as it can in a level, where actors start in no
		// fixed order. AsVersion plays the regulars of another demo version. 0 is version one. Null
		// (and a failed test) if either couldn't start.
		UTestHallway* AddMoneyAndHallway(FAutomationTestBase& Test, const FMoneyTables& Tables, bool bSave, bool bHallwayFirst, int32 AsVersion = 0);

		// Hangs a lamp like the starter one above a pot and switches it on, as BP_GrowLamp does on
		// Begin Play: it asks the pot which notch to start on, then tells it where it hangs.
		static void HangLamp(UPlantGrowthComponent& Plant);

		// Moves that lamp to a notch, 0 being the lowest, as a player does with the mouse wheel.
		static void MoveLamp(UPlantGrowthComponent& Plant, int32 Notch);

		// The starter lamp, with the numbers of Lamp_GC75 in DT_Equipment. Day 1 is notch 11.
		static FEquipmentRow StarterLamp();

		// Looks after a pot for some in-game hours as a careful player would: pours when it feels light.
		static void LookAfter(UPlantGrowthComponent& Plant, int32 Hours);

		// Looks after a pot until its plant is ripe, or gives up after 100 in-game days. With this lamp,
		// which never goes off, only an autoflower such as Northern Lights Auto gets there.
		static void GrowUntilRipe(UPlantGrowthComponent& Plant);

		// The game's clock, running a day as the table says. Null (and a failed test) if it couldn't start.
		UGameClockComponent* AddClock(FAutomationTestBase& Test, UDataTable* GameRules);

		UPlantGrowthComponent* Pot = nullptr;
		UProductBatchComponent* Tray = nullptr;

	private:
		UEconomyComponent& MakeMoney(const FMoneyTables& Tables, bool bSave);

		FActorTestSpawner Spawner;
	};

	// Deletes the tests' own save, so nothing is left from the last test. False if the save
	// subsystem isn't there or isn't using the tests' folder. Add what should save after this.
	bool ClearTestSave(FAutomationTestBase& Test, const FRoom& Room);
}
