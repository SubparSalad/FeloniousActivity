// A stand-in for Unreal's Misc/CommandLine.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

struct FCommandLine
{
	static const TCHAR* Get();
};
