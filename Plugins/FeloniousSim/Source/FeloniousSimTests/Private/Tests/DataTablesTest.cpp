// Every data table in Content/FeloniousActivity/Data, compared with the CSV file in Data/
// it was imported from. The CSV is the one we edit, and Unreal only knows about a change
// after Reimport, so this is the test for "I changed the number and nothing happened".

#include "CoreMinimal.h"
#include "Core/GameRulesRow.h"
#include "Engine/DataTable.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

namespace
{
	UDataTable* FindImported(const FString& Name)
	{
		const FString Package = TEXT("/Game/FeloniousActivity/Data/") + Name;
		return FPackageName::DoesPackageExist(Package) ? LoadObject<UDataTable>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	}

	// The first value that differs between two rows, or empty when they're the same. Two texts
	// are the same when they read the same: Unreal also gives each one a hidden key.
	FString FirstDifference(const UScriptStruct* RowStruct, const uint8* Imported, const uint8* File)
	{
		for (TFieldIterator<FProperty> Property(RowStruct); Property; ++Property)
		{
			const FTextProperty* Text = CastField<FTextProperty>(*Property);
			const bool bSame = Text != nullptr
				? Text->GetPropertyValue_InContainer(Imported).ToString().Equals(Text->GetPropertyValue_InContainer(File).ToString())
				: Property->Identical_InContainer(Imported, File);
			if (!bSame)
			{
				return Property->GetName();
			}
		}
		return FString();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FImportedTablesTest, "FeloniousActivity.Data.Imported tables match their CSV files",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FImportedTablesTest::RunTest(const FString& Parameters)
{
	TArray<FString> Files;
	FPlatformFileManager::Get().GetPlatformFile().FindFilesRecursively(Files, *FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), TEXT(".csv"));

	for (const FString& Path : Files)
	{
		const FString Name = FPaths::GetBaseFilename(Path);
		const UDataTable* Imported = FindImported(Name);
		if (Imported == nullptr)
		{
			continue; // not imported yet: most tables are for later weeks
		}
		FString Csv;
		if (!TestTrue(FString::Printf(TEXT("Read %s"), *Path), FFileHelper::LoadFileToString(Csv, *Path)))
		{
			continue;
		}
		TStrongObjectPtr<UDataTable> File(NewObject<UDataTable>());
		File->RowStruct = Imported->RowStruct;
		for (const FString& Problem : File->CreateTableFromCSVString(Csv))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Name, *Problem));
		}

		const TMap<FName, uint8*>& ImportedRows = Imported->GetRowMap();
		const TMap<FName, uint8*>& FileRows = File->GetRowMap();
		for (const TPair<FName, uint8*>& Row : FileRows)
		{
			const uint8* Old = ImportedRows.FindRef(Row.Key);
			if (Old == nullptr)
			{
				AddError(FString::Printf(TEXT("%s, row %s: it's new in the CSV. Right-click the table and choose Reimport."), *Name, *Row.Key.ToString()));
				continue;
			}
			const FString Column = FirstDifference(Imported->GetRowStruct(), Old, Row.Value);
			if (!Column.IsEmpty())
			{
				AddError(FString::Printf(TEXT("%s, row %s: %s isn't the same as in the CSV. Right-click the table and choose Reimport."), *Name, *Row.Key.ToString(), *Column));
			}
		}
		for (const TPair<FName, uint8*>& Row : ImportedRows)
		{
			if (!FileRows.Contains(Row.Key))
			{
				AddError(FString::Printf(TEXT("%s, row %s: it isn't in the CSV any more. Right-click the table and choose Reimport."), *Name, *Row.Key.ToString()));
			}
		}
	}

	// The table everything starts from (build week 1, part 4).
	const UDataTable* GameRules = FindImported(TEXT("DT_GameRules"));
	if (!TestTrue(TEXT("DT_GameRules is imported into Content/FeloniousActivity/Data"), GameRules != nullptr))
	{
		return false;
	}
	const FGameRulesRow* VersionOne = GameRules->FindRow<FGameRulesRow>(TEXT("VersionOne"), TEXT("Test"));
	TestTrue(TEXT("DT_GameRules has the row VersionOne, with a day longer than 0 minutes"), VersionOne != nullptr && VersionOne->RealMinutesPerGameDay > 0.f);
	return true;
}
