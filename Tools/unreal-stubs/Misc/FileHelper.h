// A stand-in for Unreal's Misc/FileHelper.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

struct FFileHelper
{
	static bool LoadFileToArray(TArray<uint8>& Result, const TCHAR* Filename, uint32 Flags = 0);
	static bool LoadFileToString(FString& Result, const TCHAR* Filename);
	static bool SaveArrayToFile(const TArray<uint8>& Array, const TCHAR* Filename);
	static bool SaveStringToFile(const FString& String, const TCHAR* Filename);
};
