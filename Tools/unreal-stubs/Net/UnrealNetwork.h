// A stand-in for Unreal's Net/UnrealNetwork.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "UObject/ObjectMacros.h"

enum ELifetimeCondition : int
{
	COND_None = 0,
	COND_InitialOnly,
	COND_OwnerOnly,
	COND_SkipOwner,
	COND_SimulatedOnly,
	COND_AutonomousOnly,
	COND_SimulatedOrPhysics,
	COND_InitialOrOwner,
	COND_Custom,
	COND_ReplayOrOwner,
	COND_ReplayOnly,
	COND_SimulatedOnlyNoReplay,
	COND_SimulatedOrPhysicsNoReplay,
	COND_SkipReplay,
	COND_Never = 15,
	COND_NetGroup = 16
};

enum ELifetimeRepNotifyCondition { REPNOTIFY_OnChanged = 0, REPNOTIFY_Always = 1 };

struct FDoRepLifetimeParams
{
	ELifetimeCondition Condition = COND_None;
	ELifetimeRepNotifyCondition RepNotifyCondition = REPNOTIFY_OnChanged;
	bool bIsPushBased = false;
};

namespace UnrealStandIn
{
	template <typename PropertyType>
	void RegisterReplicated(uint16 RepIndex, TArray<FLifetimeProperty>& OutLifetimeProps, const FDoRepLifetimeParams& Params);
}

// These only work inside GetLifetimeReplicatedProps: they use its OutLifetimeProps.
#define DOREPLIFETIME_WITH_PARAMS_FAST(c, v, params) \
	{ \
		::UnrealStandIn::RegisterReplicated<decltype(c::v)>(static_cast<uint16>(c::ENetFields_Private::v), OutLifetimeProps, params); \
	}
#define DOREPLIFETIME_WITH_PARAMS(c, v, params) DOREPLIFETIME_WITH_PARAMS_FAST(c, v, params)
#define DOREPLIFETIME(c, v) DOREPLIFETIME_WITH_PARAMS_FAST(c, v, FDoRepLifetimeParams{})
#define DOREPLIFETIME_CONDITION(c, v, cond) \
	{ \
		FDoRepLifetimeParams StandInParams; \
		StandInParams.Condition = cond; \
		DOREPLIFETIME_WITH_PARAMS_FAST(c, v, StandInParams) \
	}
