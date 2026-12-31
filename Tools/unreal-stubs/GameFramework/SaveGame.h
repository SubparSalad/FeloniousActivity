// A stand-in for Unreal's GameFramework/SaveGame.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class USaveGame : public UObject
{
public:
	static UClass* StaticClass();
};
