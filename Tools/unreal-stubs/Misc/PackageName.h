// A stand-in for Unreal's Misc/PackageName.h. See CoreMinimal.h in this folder.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"

class FPackageName
{
public:
	// The name is a path such as /Game/FeloniousActivity/Data/DT_GameRules.
	static bool DoesPackageExist(const FString& LongPackageName, FString* OutFilename = nullptr, bool InAllowTextFormats = true);
};
