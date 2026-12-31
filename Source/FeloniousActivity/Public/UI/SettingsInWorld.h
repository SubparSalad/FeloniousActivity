// The settings that act on the whole picture and the whole sound: Brightness and the volume sliders. The others are
// read by whoever follows them, such as the character's camera (UI/PlayerSettings.h).

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SettingsInWorld.generated.h"

class USoundMix;

UCLASS()
class FELONIOUSACTIVITY_API USettingsInWorld : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Apply();

	/** Holds the sliders' volumes over the sound classes of Content/FeloniousActivity/Audio/Classes. */
	UPROPERTY(Transient)
	TObjectPtr<USoundMix> Sliders;

	FDelegateHandle Listening;
};
