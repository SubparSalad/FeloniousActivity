// A stand-in for Unreal's GameFramework/Actor.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "UObject/ObjectMacros.h"

class AActor : public UObject
{
public:
	enum class ENetFields_Private : uint16 { NETFIELD_REP_START = 0, NETFIELD_REP_END = 8 };

	AActor();
	static UClass* StaticClass();

	bool HasAuthority() const;
	ENetRole GetLocalRole() const;
	virtual UWorld* GetWorld() const override final;
	template <class T>
	T* FindComponentByClass() const;

	bool Destroy(bool bNetForce = false, bool bShouldModifyLevel = true);
	bool HasActorBegunPlay() const;
	void DispatchBeginPlay(bool bFromLevelStreaming = false);

protected:
	virtual void BeginPlay();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason);

private:
	TObjectPtr<AActor> Owner;
};
