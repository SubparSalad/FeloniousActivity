// A stand-in for Unreal's Subsystems/WorldSubsystem.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/ObjectMacros.h"

// USubsystem, its base, is declared beside UGameInstanceSubsystem.
class UWorldSubsystem : public USubsystem
{
public:
	UWorldSubsystem();
	static UClass* StaticClass();
	virtual UWorld* GetWorld() const override;
};
