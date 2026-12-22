// A stand-in for Unreal's Subsystems/GameInstanceSubsystem.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class UGameInstance;

class FSubsystemCollectionBase
{
public:
	template <typename T>
	T* InitializeDependency();
};

class USubsystem : public UObject
{
public:
	enum class ENetFields_Private : uint16 { NETFIELD_REP_START = 0, NETFIELD_REP_END = 0 };

	virtual bool ShouldCreateSubsystem(UObject* Outer) const;
	virtual void Initialize(FSubsystemCollectionBase& Collection);
	virtual void Deinitialize();
};

class UGameInstanceSubsystem : public USubsystem
{
public:
	UGameInstanceSubsystem();
	static UClass* StaticClass();
	UGameInstance* GetGameInstance() const;
};
