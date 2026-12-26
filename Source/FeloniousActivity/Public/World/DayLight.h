// The level's own lights follow the sky: the Sun or Moon, the sky's fill, the daylight at the room's
// window, the street lamps and the lit windows across the street. Lamps the player switches are not touched.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "Sky/SkyModel.h"
#include "DayLight.generated.h"

class ADirectionalLight;
class ALight;
class ARectLight;
class ASkyLight;
class UMaterialInterface;
class UStaticMeshComponent;

/** One row of DT_DayLight: the light when the Sun stands SunAltitude degrees up. Between rows it blends. */
USTRUCT()
struct FDayLightRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) float SunAltitude = 0.f;
	// Sunlight in lux, on a clear day, and its colour.
	UPROPERTY(EditAnywhere) float SunLux = 0.f;
	UPROPERTY(EditAnywhere) float SunKelvin = 5500.f;
	// What full cloud leaves of it, 0 to 1.
	UPROPERTY(EditAnywhere) float CloudSunLeft = 0.2f;
	// Moonlight in lux from a full Moon that is up.
	UPROPERTY(EditAnywhere) float MoonLux = 0.f;
	UPROPERTY(EditAnywhere) float MoonKelvin = 9000.f;
	// How strongly the sky lights the shade.
	UPROPERTY(EditAnywhere) float SkyScale = 1.f;
	// The daylight coming in at the studio's window, and its colour.
	UPROPERTY(EditAnywhere) float WindowLumens = 0.f;
	UPROPERTY(EditAnywhere) float WindowKelvin = 7000.f;
	// What full cloud leaves of the window's light, 0 to 1.
	UPROPERTY(EditAnywhere) float CloudWindowLeft = 0.6f;
	// 1 lights the street lamps as placed and the windows where someone is up, 0 puts them out.
	UPROPERTY(EditAnywhere) float StreetLamps = 0.f;
};

/** A window across the street with someone up: the slot of its glass, and the glow it wears at night. */
USTRUCT()
struct FLitPane
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Pane;
	UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
	int32 Slot = 0;
};

UCLASS()
class FELONIOUSACTIVITY_API UDayLightComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Sets the level's lights for this Sun, Moon and weather. SunToward and MoonToward point at them. */
	void Apply(const FVector& SunToward, const FVector& MoonToward, const SkySim::FAstronomy& Sky,
		const SkySim::FWeather& Weather);

	/** The table's light for one height of the Sun. False when the table is empty. */
	bool RowAt(float SunAltitude, FDayLightRow& Out) const;

private:
	void FindLights();

	UPROPERTY() TObjectPtr<UDataTable> Table;
	UPROPERTY() TObjectPtr<ADirectionalLight> Sun;
	UPROPERTY() TObjectPtr<ASkyLight> Fill;
	UPROPERTY() TObjectPtr<ARectLight> Window;
	UPROPERTY() TArray<TObjectPtr<ALight>> Lamps;
	UPROPERTY() TArray<FLitPane> LitPanes;
	TArray<float> LampLumens; // as each lamp was placed
	int32 LevelsSeen = 0;     // the street is a level of its own, so look again when one arrives
};
