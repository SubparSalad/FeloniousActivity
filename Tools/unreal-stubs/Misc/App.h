// A stand-in for Unreal's Misc/App.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

struct FApp
{
	static const TCHAR* GetBuildVersion();
	static const TCHAR* GetProjectName();
};
