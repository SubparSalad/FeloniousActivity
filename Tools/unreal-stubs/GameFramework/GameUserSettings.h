// A stand-in for Unreal's GameFramework/GameUserSettings.h. See CoreMinimal.h in this folder.
// Module: Engine

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectMacros.h"

#include "GenericPlatform/GenericWindow.h"

class UGameUserSettings : public UObject
{
public:
	static UClass* StaticClass();
	static UGameUserSettings* GetGameUserSettings();

	FIntPoint GetScreenResolution() const;
	void SetScreenResolution(FIntPoint Resolution);
	FIntPoint GetDesktopResolution() const;
	EWindowMode::Type GetFullscreenMode() const;
	void SetFullscreenMode(EWindowMode::Type InFullscreenMode);
	void SetVSyncEnabled(bool bEnable);
	bool IsVSyncEnabled() const;
	void SetFrameRateLimit(float NewLimit);
	float GetFrameRateLimit() const;
	void SetResolutionScaleValueEx(float NewScaleValue);
	void GetResolutionScaleInformationEx(float& CurrentScaleNormalized, float& CurrentScaleValue, float& MinScaleValue, float& MaxScaleValue) const;

	void ConfirmVideoMode();
	virtual void ApplyNonResolutionSettings();
	void ApplyResolutionSettings(bool bCheckForCommandLineOverrides);
	virtual void SaveSettings();
	virtual void SetToDefaults();
};
