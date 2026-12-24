// A stand-in for Unreal's Engine/TimerHandle.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"

struct FTimerHandle
{
	bool IsValid() const;
	void Invalidate();
};
