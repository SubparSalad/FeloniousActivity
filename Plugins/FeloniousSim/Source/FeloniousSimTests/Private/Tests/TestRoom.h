// What the tests in this folder share: the project's own data tables, read straight
// from their CSV files, and an empty room with one pot and one tray in it.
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
class UPlantGrowthComponent;
class UProductBatchComponent;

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

		// Hangs a lamp like the starter one above a pot and switches it on.
		static void HangLamp(UPlantGrowthComponent& Plant);

		// Looks after a pot for some in-game hours as a careful player would: pours when it feels light.
		static void LookAfter(UPlantGrowthComponent& Plant, int32 Hours);

		// Looks after a pot until its plant is ripe, or gives up after 100 in-game days. With this lamp,
		// which never goes off, only an autoflower such as Short Notice gets there.
		static void GrowUntilRipe(UPlantGrowthComponent& Plant);

		UPlantGrowthComponent* Pot = nullptr;
		UProductBatchComponent* Tray = nullptr;

	private:
		FActorTestSpawner Spawner;
	};
}
