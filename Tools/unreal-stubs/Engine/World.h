// A stand-in for Unreal's Engine/World.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "UObject/ObjectMacros.h"

class FTimerManager;
class UGameInstance;
class UWorldSubsystem;

class UWorld final : public UObject
{
public:
	FTimerManager& GetTimerManager() const;
	ENetMode GetNetMode() const;
	class AGameStateBase* GetGameState() const;
	UGameInstance* GetGameInstance() const;
	template <class T>
	T* GetGameInstance() const;
	virtual UWorld* GetWorld() const override;
	bool IsGameWorld() const;
	const FString GetMapName() const;
	double GetTimeSeconds() const;
	template <typename TSubsystemClass>
		requires std::is_base_of_v<UWorldSubsystem, TSubsystemClass>
	TSubsystemClass* GetSubsystem() const;
};
