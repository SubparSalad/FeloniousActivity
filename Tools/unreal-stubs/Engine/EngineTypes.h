// A stand-in for the few small types from Unreal's Engine/EngineTypes.h and
// Engine/EngineBaseTypes.h that the plugin meets. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"

enum ENetMode { NM_Standalone, NM_DedicatedServer, NM_ListenServer, NM_Client, NM_MAX };
enum ENetRole : int { ROLE_None, ROLE_SimulatedProxy, ROLE_AutonomousProxy, ROLE_Authority, ROLE_MAX };
enum ELevelTick { LEVELTICK_TimeOnly = 0, LEVELTICK_ViewportsOnly = 1, LEVELTICK_All = 2, LEVELTICK_PauseTick = 3 };

namespace EEndPlayReason
{
	enum Type : int { Destroyed, LevelTransition, EndPlayInEditor, RemovedFromWorld, Quit };
}

struct FTickFunction
{
	uint8 bTickEvenWhenPaused : 1;
	uint8 bCanEverTick : 1;
	uint8 bStartWithTickEnabled : 1;
	float TickInterval;
};

struct FActorComponentTickFunction : public FTickFunction
{
};

struct FTimerHandle
{
	bool IsValid() const;
	void Invalidate();
};

class FLifetimeProperty
{
public:
	uint16 RepIndex;
};
