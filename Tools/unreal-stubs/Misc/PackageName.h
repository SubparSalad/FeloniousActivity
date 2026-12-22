// A stand-in for Unreal's Misc/PackageName.h. See CoreMinimal.h in this folder.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"

class FPackageName
{
public:
	// From a file on the disk to a name such as /Game/FeloniousActivity/Data/DT_GameRules. A last
	// argument, flags that change how, is left out here.
	static bool TryConvertFilenameToLongPackageName(const FString& InFilename, FString& OutPackageName, FString* OutFailureReason = nullptr);
};
