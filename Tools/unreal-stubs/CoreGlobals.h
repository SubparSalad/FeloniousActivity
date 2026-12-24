// A stand-in for Unreal's CoreGlobals.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

// Set while Unreal runs an automated test.
extern bool GIsAutomationTesting;

// The log category for messages that have no category of their own.
DECLARE_LOG_CATEGORY_EXTERN(LogTemp, Log, All)

// Counts the frames drawn since the game started.
extern uint64 GFrameCounter;
