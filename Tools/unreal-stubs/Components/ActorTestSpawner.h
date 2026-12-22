// A stand-in for Unreal's Components/ActorTestSpawner.h and the Components/SpawnHelper.h
// behind it: a small, empty world for a test to put things in. See CoreMinimal.h in this folder.
// Module: CQTest

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

struct FActorSpawnParameters
{
	FActorSpawnParameters();
	FName Name;
};

class UTestGameInstance;

class FSpawnHelper
{
public:
	virtual ~FSpawnHelper();

	template <typename ActorType>
		requires std::is_base_of_v<AActor, ActorType>
	ActorType& SpawnActor(const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(), UClass* Class = nullptr);

	UWorld& GetWorld();

protected:
	virtual UWorld* CreateWorld() = 0;
};

class FActorTestSpawner : public FSpawnHelper
{
public:
	FActorTestSpawner();
	virtual ~FActorTestSpawner() override;

	void InitializeGameSubsystems();
	UTestGameInstance* GetGameInstance();

protected:
	virtual UWorld* CreateWorld() override;
};
