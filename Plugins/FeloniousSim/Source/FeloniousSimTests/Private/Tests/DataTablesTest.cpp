// Every data table (DT_...) in Content/FeloniousActivity, compared with the CSV file of the
// same name in Data/. The CSV is the one we edit, and Unreal only knows about a change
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
	// The files in a folder of the project and the folders inside it, by name without the ending.
	TMap<FString, FString> FilesByName(const FString& Folder, const TCHAR* Ending)
	{
		TArray<FString> Files;
		FPlatformFileManager::Get().GetPlatformFile().FindFilesRecursively(Files, *Folder, Ending);
		TMap<FString, FString> ByName;
		for (const FString& Path : Files)
		{
			ByName.Add(FPaths::GetBaseFilename(Path), Path);
		}
		return ByName;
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
	const TMap<FString, FString> CsvFiles = FilesByName(FPaths::Combine(FPaths::ProjectDir(), TEXT("Data")), TEXT(".csv"));

	int32 Compared = 0;
	const UDataTable* GameRules = nullptr;
	for (const TPair<FString, FString>& Asset : FilesByName(FPaths::Combine(FPaths::ProjectDir(), TEXT("Content/FeloniousActivity")), TEXT(".uasset")))
	{
		const FString& Name = Asset.Key;
		if (!Name.StartsWith(TEXT("DT_")))
		{
			continue;
		}
		// Content/FeloniousActivity/Data/DT_Bills.uasset is /Game/FeloniousActivity/Data/DT_Bills.DT_Bills to Unreal.
		FString Package;
		const UDataTable* Imported = FPackageName::TryConvertFilenameToLongPackageName(Asset.Value, Package)
			? LoadObject<UDataTable>(nullptr, *(Package + TEXT(".") + Name))
			: nullptr;
		if (Imported == nullptr)
		{
			AddError(FString::Printf(TEXT("%s: Unreal can't open it as a data table. Import its CSV again."), *Name));
			continue;
		}
		const FString* Path = CsvFiles.Find(Name);
		if (Path == nullptr)
		{
			AddError(FString::Printf(TEXT("%s: no CSV in Data/ has this name. Rename the table to match its CSV, or delete it if the CSV is gone."), *Name));
			continue;
		}
		if (Name == TEXT("DT_GameRules"))
		{
			GameRules = Imported;
		}
		FString Csv;
		if (!TestTrue(FString::Printf(TEXT("Read %s"), **Path), FFileHelper::LoadFileToString(Csv, **Path)))
		{
			continue;
		}
		++Compared;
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

	AddInfo(FString::Printf(TEXT("Compared %d imported tables with their CSV files."), Compared));

	// The table everything starts from (build week 1, part 4).
	if (!TestTrue(TEXT("DT_GameRules is imported into Content/FeloniousActivity/Data"), GameRules != nullptr))
	{
		return false;
	}
	const FGameRulesRow* VersionOne = GameRules->FindRow<FGameRulesRow>(TEXT("VersionOne"), TEXT("Test"));
	TestTrue(TEXT("DT_GameRules has the row VersionOne, with a day longer than 0 minutes"), VersionOne != nullptr && VersionOne->RealMinutesPerGameDay > 0.f);
	return true;
}
