#include "World/DayLight.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Light.h"
#include "Engine/RectLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"

bool UDayLightComponent::RowAt(float SunAltitude, FDayLightRow& Out) const
{
	if (!Table)
	{
		return false;
	}
	const FDayLightRow* Below = nullptr;
	const FDayLightRow* Above = nullptr;
	Table->ForeachRow<FDayLightRow>(TEXT("DayLight"), [&](const FName&, const FDayLightRow& Row)
	{
		if (Row.SunAltitude <= SunAltitude && (!Below || Row.SunAltitude > Below->SunAltitude))
		{
			Below = &Row;
		}
		if (Row.SunAltitude >= SunAltitude && (!Above || Row.SunAltitude < Above->SunAltitude))
		{
			Above = &Row;
		}
	});
	if (!Below && !Above)
	{
		return false;
	}
	// Past either end of the table, its last row holds.
	Below = Below ? Below : Above;
	Above = Above ? Above : Below;
	const float Span = Above->SunAltitude - Below->SunAltitude;
	const float Along = Span > 0.f ? (SunAltitude - Below->SunAltitude) / Span : 0.f;
	Out = *Below;
	for (TFieldIterator<FFloatProperty> Column(FDayLightRow::StaticStruct()); Column; ++Column)
	{
		Column->SetPropertyValue_InContainer(&Out, FMath::Lerp(Column->GetPropertyValue_InContainer(Below),
			Column->GetPropertyValue_InContainer(Above), Along));
	}
	return true;
}

void UDayLightComponent::FindLights()
{
	UWorld* World = GetWorld();
	if (LevelsSeen == World->GetLevels().Num())
	{
		return;
	}
	LevelsSeen = World->GetLevels().Num();
	for (TActorIterator<ADirectionalLight> It(World); It; ++It)
	{
		Sun = *It;
	}
	for (TActorIterator<ASkyLight> It(World); It; ++It)
	{
		Fill = *It;
	}
	for (TActorIterator<ARectLight> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Window_Light")))
		{
			Window = *It;
		}
	}
	for (TActorIterator<ALight> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("StreetLamp")) && !Lamps.Contains(*It))
		{
			Lamps.Add(*It);
			LampLumens.Add(It->GetLightComponent()->Intensity);
		}
	}
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		UStaticMeshComponent* Mesh = It->GetStaticMeshComponent();
		if (!It->ActorHasTag(TEXT("NightWindow")) || LitPanes.ContainsByPredicate([Mesh](const FLitPane& Lit) { return Lit.Pane == Mesh; }))
		{
			continue;
		}
		// The level wears the glow on the glass; the mesh's own material is the glass by day.
		for (int32 Slot = 0; Slot < Mesh->OverrideMaterials.Num(); ++Slot)
		{
			if (Mesh->OverrideMaterials[Slot])
			{
				LitPanes.Add({ Mesh, Mesh->OverrideMaterials[Slot], Slot });
			}
		}
	}
}

void UDayLightComponent::Apply(const FVector& SunToward, const FVector& MoonToward, const SkySim::FAstronomy& Sky,
	const SkySim::FWeather& Weather)
{
	if (!Table)
	{
		Table = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Environment/DayLight/DT_DayLight.DT_DayLight"));
	}
	FDayLightRow Now;
	if (!RowAt(static_cast<float>(Sky.Sun.Altitude), Now))
	{
		return;
	}
	FindLights();

	const float Cloud = static_cast<float>(Weather.Cloud);
	const float Clear = 1.f - 0.7f * static_cast<float>(Weather.Fog);
	if (Sun)
	{
		// One light does for both: whichever of the Sun and Moon is giving more.
		const float SunLux = Now.SunLux * FMath::Lerp(1.f, Now.CloudSunLeft, Cloud) * Clear;
		const float MoonUp = FMath::SmoothStep(0.f, 10.f, static_cast<float>(Sky.Moon.Altitude));
		const float MoonLux = Now.MoonLux * static_cast<float>(Sky.MoonLit) * MoonUp
			* FMath::Lerp(1.f, Now.CloudSunLeft, Cloud) * Clear;
		const bool bSun = SunLux >= MoonLux;
		UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
		Sun->SetActorRotation((-(bSun ? SunToward : MoonToward)).Rotation());
		Light->SetIntensity(bSun ? SunLux : MoonLux);
		Light->SetTemperature(bSun ? Now.SunKelvin : Now.MoonKelvin);
		Light->SetUseTemperature(true);
		Light->SetVisibility(FMath::Max(SunLux, MoonLux) > 0.001f);
	}
	if (Fill)
	{
		Fill->GetLightComponent()->SetIntensity(Now.SkyScale);
	}
	if (Window)
	{
		URectLightComponent* Light = Window->RectLightComponent;
		Light->SetIntensity(Now.WindowLumens * FMath::Lerp(1.f, Now.CloudWindowLeft, Cloud) * Clear);
		Light->SetTemperature(Now.WindowKelvin);
	}
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		Lamps[Index]->GetLightComponent()->SetIntensity(LampLumens[Index] * Now.StreetLamps);
		Lamps[Index]->GetLightComponent()->SetVisibility(Now.StreetLamps > 0.f);
	}
	for (const FLitPane& Lit : LitPanes)
	{
		Lit.Pane->SetMaterial(Lit.Slot, Now.StreetLamps > 0.f ? Lit.Glow.Get() : nullptr);
	}
}
