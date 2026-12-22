// A stand-in for Unreal's TimerManager.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

class FTimerManager
{
public:
	template <class UserClass>
		requires std::is_base_of_v<UObject, UserClass>
	void SetTimer(FTimerHandle& InOutHandle, UserClass* InObj, void (std::type_identity_t<UserClass>::*InTimerMethod)(), float InRate, bool InbLoop = false, float InFirstDelay = -1.f);
	template <class UserClass>
		requires std::is_base_of_v<UObject, UserClass>
	void SetTimer(FTimerHandle& InOutHandle, const UserClass* InObj, void (std::type_identity_t<UserClass>::*InTimerMethod)() const, float InRate, bool InbLoop = false, float InFirstDelay = -1.f);
	void ClearTimer(FTimerHandle& InHandle);
	bool IsTimerActive(FTimerHandle InHandle) const;
};
