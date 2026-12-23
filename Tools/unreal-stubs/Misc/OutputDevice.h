// A stand-in for Unreal's Misc/OutputDevice.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

class FOutputDevice
{
public:
	void Log(const TCHAR* String);
};
