// A stand-in for Unreal's Engine/Engine.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

class UGameViewportClient;

enum class EGetWorldErrorMode
{
	ReturnNull,
	LogAndReturnNull,
	Assert
};

class UEngine : public UObject
{
public:
	TObjectPtr<UGameViewportClient> GameViewport;
	UWorld* GetWorldFromContextObject(const UObject* Object, EGetWorldErrorMode ErrorMode) const;
	void AddOnScreenDebugMessage(uint64 Key, float TimeToDisplay, FColor DisplayColor, const FString& DebugMessage, bool bNewerOnTop = true);
	void AddOnScreenDebugMessage(int32 Key, float TimeToDisplay, FColor DisplayColor, const FString& DebugMessage, bool bNewerOnTop = true);
};

extern UEngine* GEngine;
