#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "NightSky.generated.h"

class UDayLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;
class UTextRenderComponent;

/** One row of DT_SkyStars: a star. Direction is in the celestial frame (Tools/sky/skylib.py). */
USTRUCT()
struct FSkyStarRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere) FVector Direction = FVector::UpVector;
	UPROPERTY(EditAnywhere) float Magnitude = 6.f;
	UPROPERTY(EditAnywhere) FLinearColor Color = FLinearColor::White;
};

/** One row of DT_SkyFigures: a constellation, real or made up. Segments holds pairs of line ends. */
USTRUCT()
struct FSkyFigureRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FText DisplayName;
	UPROPERTY(EditAnywhere)
	FText Nickname;
	UPROPERTY(EditAnywhere) bool bJoke = false;
	UPROPERTY(EditAnywhere) TArray<FVector> Segments;
};

/** One row of DT_SkySettings: the sky's tunable numbers, one row per preset. Every float here that the
 * materials also know goes to them under the same name. */
USTRUCT()
struct FSkySettingsRow : public FTableRowBase
{
	GENERATED_BODY()

	// World yaw of compass north. -90 makes south +Y, where the studio's window looks.
	UPROPERTY(EditAnywhere) float NorthYaw = -90.f;
	// How fast the sky turns while no game clock drives it, as a multiple of the real sky.
	UPROPERTY(EditAnywhere) float TurnSpeed = 8.f;
	UPROPERTY(EditAnywhere) float StarBrightness = 1.f;
	UPROPERTY(EditAnywhere) float StarRefMagnitude = 2.f;
	UPROPERTY(EditAnywhere) float StarContrast = 0.62f;
	// A star's card radius in degrees at the reference magnitude.
	UPROPERTY(EditAnywhere) float StarRadius = 0.11f;
	UPROPERTY(EditAnywhere) float FaintestMagnitude = 6.5f;
	UPROPERTY(EditAnywhere) float Twinkle = 0.22f;
	UPROPERTY(EditAnywhere) float MilkyWayBrightness = 1.f;
	UPROPERTY(EditAnywhere) float MilkyWayContrast = 1.25f;
	UPROPERTY(EditAnywhere) float CityGlow = 0.35f;
	UPROPERTY(EditAnywhere) float CloudSpeed = 0.006f;
	UPROPERTY(EditAnywhere) float MoonDiameter = 1.9f;
	UPROPERTY(EditAnywhere) float MoonBrightness = 1.f;
	// Average seconds between shooting stars; 0 for none.
	UPROPERTY(EditAnywhere) float ShootingStarSeconds = 75.f;
	// How long to stare at a constellation before it draws itself, and how close to its middle.
	UPROPERTY(EditAnywhere) float RevealSeconds = 2.f;
	UPROPERTY(EditAnywhere) float RevealDegrees = 11.f;
	// How bright the whole sky is in Unreal, to match a level's exposure.
	UPROPERTY(EditAnywhere) float EngineBrightness = 1.f;
	UPROPERTY(EditAnywhere)
	FString Note;
};

/**
 * The night sky, for any level: place one, or type fa.Sky in the console.
 * A dome with the Milky Way, Moon and clouds, every naked-eye star as its own twinkling card,
 * shooting stars, and constellations (three of them made up) that draw themselves when the
 * player keeps looking at one. It follows the camera, so it never gets nearer.
 */
UCLASS()
class FELONIOUSACTIVITY_API ANightSky : public AActor
{
	GENERATED_BODY()

public:
	ANightSky();

	// A sky follows the game's clock (UGameClockComponent) where there is one. This shows a moment
	// until that clock is there, and for good in a level without one.
	void ShowUntilClock(int64 Minute, int64 RunSeed);

	// The game's minute and the run's seed, the same for every player: Sun, Moon, stars, weather
	// and rare sights all follow from them (SkySim). Once called, the sky no longer turns on its own,
	// and no longer follows the game's clock: whoever called is in charge of it.
	UFUNCTION(BlueprintCallable, Category = "Night Sky")
	void SetMoment(int64 Minute, int64 RunSeed);

	// A time of day on the first day, in hours (4.333 is 4:20), for trying the sky out.
	// Stays at one moment: nothing turns, while the clouds still drift and stars still shoot.
	UFUNCTION(BlueprintCallable, Category = "Night Sky")
	void Hold(int64 Minute, int64 RunSeed);

	UFUNCTION(BlueprintCallable, Category = "Night Sky")
	void SetClock(float Hours);

	// Draws one constellation by its row name ("Impudicus"), "All" of them, or none ("Off").
	UFUNCTION(BlueprintCallable, Category = "Night Sky")
	void Reveal(FName Figure);

	UFUNCTION(BlueprintCallable, Category = "Night Sky")
	void ShootStar();

	// Puts a rare sight up now: "Aurora", "Comet", "Rainbow" or "Satellite"; "Off" takes them down.
	UFUNCTION(BlueprintCallable, Category = "Night Sky")
	void ShowSight(FName Sight);

	// Changes one column of the settings while the game runs. Returns false for an unknown name.
	bool Tune(const FString& Setting, float Value);

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, Category = "Night Sky")
	FName SettingsRow = TEXT("Demo");

private:
	void LoadSettings();
	void FollowClock();
	void Build();
	void ApplySettings();
	void Update();
	void Turn(float SiderealDegrees);
	void SetOnSky(const TCHAR* Name, float Value);
	void LookForGaze(float DeltaSeconds, const FVector& Eye, const FVector& Forward);
	void DrawLines(const TArray<const FSkyFigureRow*>& Figures);
	void MoveShootingStar(float DeltaSeconds);
	void ShowEngineSky(bool bShow);
	FVector ToWorld(float Altitude, float Azimuth) const;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UDayLightComponent> DayLight;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Celestial;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Dome;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Stars;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Lines;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Shooter;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY() TObjectPtr<UDataTable> StarTable;
	UPROPERTY() TObjectPtr<UDataTable> FigureTable;
	UPROPERTY() TObjectPtr<UDataTable> SettingsTable;
	UPROPERTY() TObjectPtr<UMaterialInterface> DomeMaterial;
	UPROPERTY() TObjectPtr<UMaterialInterface> StarMaterial;
	UPROPERTY() TObjectPtr<UMaterialInterface> LineMaterial;
	UPROPERTY() TObjectPtr<UMaterialInterface> TextMaterial;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DomeInstance;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> StarInstance;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LineInstance;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShooterInstance;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> HiddenEngineSky;

	FSkySettingsRow Settings;
	double GameMinutes = 4 * 60 + 20;
	bool bStill = false;     // set by Hold
	uint64 Seed = 0;
	bool bClockDriven = false;
	bool bFollowsClock = true; // until SetMoment, SetClock or Hold takes it over
	int64 SightsMinute = -1; // the last game minute whose meteor and lightning were shown
	float StarFade = 1.f;    // 0 by day, when no star or line shows
	float Flash = 0.f;       // lightning, fading
	FName Forced;            // a sight put up by hand (ShowSight)
	float SatelliteTime = -1.f; // seconds into a satellite's pass, or -1
	bool bFourTwenty = false; // the clock reads 4:20, and the leaf shows itself

	FName Gazed;
	float GazeTime = 0.f;
	FName Shown;
	float ShownAlpha = 0.f;
	bool bHeld = false; // Reveal() was called: stays until told otherwise.
	bool SeesSky(const FVector& Eye, const FVector& Forward) const;

	float NextShootingStar = 20.f;
	float ShootingTime = -1.f;
	FVector ShootFrom = FVector::ForwardVector;
	FVector ShootAlong = FVector::RightVector;
};
