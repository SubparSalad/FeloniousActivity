// A stand-in for Unreal's Engine/GameInstance.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/ObjectMacros.h"

class UGameInstance : public UObject
{
public:
	virtual UWorld* GetWorld() const final;

	template <typename TSubsystemClass>
		requires std::is_base_of_v<UGameInstanceSubsystem, TSubsystemClass>
	TSubsystemClass* GetSubsystem() const;
};
