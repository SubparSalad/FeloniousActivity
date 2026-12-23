// A stand-in for Unreal's CoreGlobals.h. See CoreMinimal.h in this folder.
// Module: Core

#pragma once

#include "CoreMinimal.h"

// Set while Unreal runs an automated test.
extern bool GIsAutomationTesting;

// Counts the frames drawn since the game started.
extern uint64 GFrameCounter;
