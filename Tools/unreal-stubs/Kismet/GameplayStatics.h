// A stand-in for Unreal's Kismet/GameplayStatics.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class UAudioComponent;
class USoundBase;
class USoundConcurrency;
class USaveGame;

// Unreal's comes from UBlueprintFunctionLibrary, which nothing here needs.
class UGameplayStatics : public UObject
{
public:
	static UAudioComponent* SpawnSound2D(const UObject* WorldContextObject, USoundBase* Sound, float VolumeMultiplier = 1.f,
		float PitchMultiplier = 1.f, float StartTime = 0.f, USoundConcurrency* ConcurrencySettings = nullptr,
		bool bPersistAcrossLevelTransition = false, bool bAutoDestroy = true);

	static USaveGame* LoadGameFromSlot(const FString& SlotName, const int32 UserIndex);
	static bool DoesSaveGameExist(const FString& SlotName, const int32 UserIndex);
	static bool DeleteGameInSlot(const FString& SlotName, const int32 UserIndex);
	static bool SaveDataToSlot(const TArray<uint8>& InSaveData, const FString& SlotName, const int32 UserIndex);
	static bool LoadDataFromSlot(TArray<uint8>& OutSaveData, const FString& SlotName, const int32 UserIndex);
	static bool SaveGameToSlot(USaveGame* SaveGameObject, const FString& SlotName, const int32 UserIndex);
};
