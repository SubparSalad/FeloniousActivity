#include "UI/SettingsInWorld.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "UI/PlayerSettings.h"

namespace SettingsInWorldParts
{
	constexpr float PlainGamma = 2.2f; // Unreal's own

	struct FGroup
	{
		SettingsSim::EVolume Slider;
		const TCHAR* Class;
	};

	const FGroup Groups[] = {
		{ SettingsSim::EVolume::Music, TEXT("SC_Music") },
		{ SettingsSim::EVolume::Background, TEXT("SC_Background") },
		{ SettingsSim::EVolume::Effects, TEXT("SC_Effects") },
		{ SettingsSim::EVolume::Cues, TEXT("SC_Cues") },
		{ SettingsSim::EVolume::Voices, TEXT("SC_Voices") },
	};
}

bool USettingsInWorld::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USettingsInWorld::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (UPlayerSettings* Settings = UPlayerSettings::Get(this))
	{
		Listening = Settings->OnChanged.AddUObject(this, &USettingsInWorld::Apply);
	}
	Apply();
}

void USettingsInWorld::Deinitialize()
{
	if (UPlayerSettings* Settings = Listening.IsValid() ? UPlayerSettings::Get(this) : nullptr)
	{
		Settings->OnChanged.Remove(Listening);
	}
	if (GEngine)
	{
		GEngine->DisplayGamma = SettingsInWorldParts::PlainGamma; // the editor's own windows use the same number
	}
	Super::Deinitialize();
}

void USettingsInWorld::Apply()
{
	const UPlayerSettings& Settings = UPlayerSettings::Of(this);
	GEngine->DisplayGamma = SettingsInWorldParts::PlainGamma * Settings.Brightness();

	UWorld* World = GetWorld();
	if (!Sliders)
	{
		Sliders = NewObject<USoundMix>(this);
		Sliders->FadeInTime = 0.f;
		Sliders->FadeOutTime = 0.f;
		Sliders->Duration = -1.f; // until the level closes
		UGameplayStatics::PushSoundMixModifier(World, Sliders);
	}
	for (const SettingsInWorldParts::FGroup& Group : SettingsInWorldParts::Groups)
	{
		// A group no sound is in yet has no class, and nothing to turn down.
		const FString Package = FString::Printf(TEXT("/Game/FeloniousActivity/Audio/Classes/%s"), Group.Class);
		USoundClass* Class = FPackageName::DoesPackageExist(Package) ? LoadObject<USoundClass>(nullptr, *(Package + TEXT(".") + Group.Class)) : nullptr;
		if (Class)
		{
			UGameplayStatics::SetSoundMixClassOverride(World, Sliders, Class, Settings.Volume(Group.Slider), 1.f, 0.f, true);
		}
	}
}
