// A stand-in for Unreal's Engine/DataTable.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

struct FTableRowBase
{
	FTableRowBase();
	virtual ~FTableRowBase();
	static UScriptStruct* StaticStruct();
};

class UDataTable : public UObject
{
public:
	TObjectPtr<UScriptStruct> RowStruct;

	// Replaces every row with the ones in this text. Returns what it couldn't read.
	TArray<FString> CreateTableFromCSVString(const FString& InString);

	virtual const TMap<FName, uint8*>& GetRowMap() const;
	const UScriptStruct* GetRowStruct() const;
	TArray<FName> GetRowNames() const;

	template <class T>
		requires std::is_base_of_v<FTableRowBase, T>
	T* FindRow(FName RowName, const TCHAR* ContextString, bool bWarnIfRowMissing = true) const;
	template <class T>
		requires std::is_base_of_v<FTableRowBase, T>
	T* FindRow(FName RowName, const FString& ContextString, bool bWarnIfRowMissing = true) const;
	template <class T>
		requires std::is_base_of_v<FTableRowBase, T>
	void GetAllRows(const TCHAR* ContextString, TArray<T*>& OutRowArray) const;
};

struct FDataTableRowHandle
{
	FDataTableRowHandle();

	TObjectPtr<const UDataTable> DataTable;
	FName RowName;

	bool IsNull() const;

	template <class T>
		requires std::is_base_of_v<FTableRowBase, T>
	T* GetRow(const TCHAR* ContextString) const;
	template <class T>
		requires std::is_base_of_v<FTableRowBase, T>
	T* GetRow(const FString& ContextString) const;
};
