// A stand-in for Unreal's HAL/PlatformFileManager.h. See CoreMinimal.h in this folder.
// As in Unreal, this does not bring IPlatformFile's functions with it: a file that
// calls them includes GenericPlatform/GenericPlatformFile.h as well.
// Module: Core

#pragma once

#include "CoreMinimal.h"

class IPlatformFile;

class FPlatformFileManager
{
public:
	static FPlatformFileManager& Get();
	IPlatformFile& GetPlatformFile();
};
