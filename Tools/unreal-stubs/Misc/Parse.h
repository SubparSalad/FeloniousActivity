// A stand-in for Unreal's Misc/Parse.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

struct FParse
{
	static bool Param(const TCHAR* Stream, const TCHAR* Switch);
};
