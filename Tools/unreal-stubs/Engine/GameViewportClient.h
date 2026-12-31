// A stand-in for Unreal's Engine/GameViewportClient.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class UGameViewportClient : public UObject
{
public:
	virtual UWorld* GetWorld() const override;
};
