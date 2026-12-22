// A stand-in for Unreal's UObject/UObjectGlobals.h. See CoreMinimal.h in this folder.
// Module: CoreUObject

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

// Null when there is no such asset.
template <class T>
T* LoadObject(UObject* Outer, const TCHAR* Name);
