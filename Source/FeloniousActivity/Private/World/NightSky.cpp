#include "World/NightSky.h"

#include "Day/GameClockComponent.h"
#include "World/DayLight.h"

#include "Sky/SkyModel.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UObjectGlobals.h"

DEFINE_LOG_CATEGORY_STATIC(LogNightSky, Log, All);

namespace NightSky
{
	// Distances in cm. The dome is far enough that the stars and lines are always in front of it.
	constexpr float StarDistance = 1000000.f;
	constexpr float DomeScale = 40000.f; // The engine's sphere has a 50 cm radius.
	constexpr float ShootingLength = 14.f; // degrees
	constexpr float ShootingSeconds = 0.8f;

	// A flat card at Direction, facing the middle of the sky.
	FTransform Card(const FVector& Direction, float Distance, float WidthDegrees, float HeightDegrees, const FVector& Along)
	{
		const FRotator Facing = FRotationMatrix::MakeFromZX(-Direction, Along).Rotator();
		const auto Size = [Distance](float Degrees) { return 2.f * Distance * FMath::Tan(FMath::DegreesToRadians(Degrees) / 2.f) / 100.f; };
		return FTransform(Facing, Direction * Distance, FVector(Size(WidthDegrees), Size(HeightDegrees), 1.f));
	}

	template <typename T>
	void Load(TObjectPtr<T>& Asset, const TCHAR* Name)
	{
		if (!Asset)
		{
			Asset = LoadObject<T>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Environment/Sky/%s.%s"), Name, Name));
		}
	}

	void Quiet(UPrimitiveComponent* Component)
	{
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Component->bAffectDistanceFieldLighting = false;
		Component->bAffectDynamicIndirectLighting = false;
	}
}

ANightSky::ANightSky()
{
	DayLight = CreateDefaultSubobject<UDayLightComponent>(TEXT("DayLight"));
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork; // after the camera has moved

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Celestial = CreateDefaultSubobject<USceneComponent>(TEXT("Celestial"));
	Celestial->SetupAttachment(RootComponent);
	Dome = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Dome"));
	Dome->SetupAttachment(Celestial);
	Stars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Stars"));
	Stars->SetupAttachment(Celestial);
	Stars->NumCustomDataFloats = 5;
	Lines = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Lines"));
	Lines->SetupAttachment(Celestial);
	Shooter = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShootingStar"));
	Shooter->SetupAttachment(RootComponent);
	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Name"));
	Label->SetupAttachment(RootComponent);
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetTextRenderColor(FColor(255, 214, 140));
	for (UPrimitiveComponent* Component : TArray<UPrimitiveComponent*>{ Dome, Stars, Lines, Shooter, Label })
	{
		NightSky::Quiet(Component);
	}
	Shooter->SetVisibility(false);
	Label->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Dome->SetStaticMesh(Sphere.Object);
	Dome->SetRelativeScale3D(FVector(NightSky::DomeScale));
	Stars->SetStaticMesh(Plane.Object);
	Lines->SetStaticMesh(Plane.Object);
	Shooter->SetStaticMesh(Plane.Object);
}

void ANightSky::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Build();
}

void ANightSky::BeginPlay()
{
	Super::BeginPlay();
	Build();
	ShowEngineSky(false);
}

void ANightSky::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ShowEngineSky(true);
	Super::EndPlay(EndPlayReason);
}

void ANightSky::LoadSettings()
{
	if (SettingsTable)
	{
		if (const FSkySettingsRow* Row = SettingsTable->FindRow<FSkySettingsRow>(SettingsRow, TEXT("NightSky")))
		{
			Settings = *Row;
		}
	}
}

void ANightSky::Build()
{
	// Loaded here and not in the constructor: assets a class holds from startup can't be rebuilt
	// by Tools/build-sky.py. DefaultGame.ini has their folder cooked into packaged builds.
	NightSky::Load(StarTable, TEXT("DT_SkyStars"));
	NightSky::Load(FigureTable, TEXT("DT_SkyFigures"));
	NightSky::Load(SettingsTable, TEXT("DT_SkySettings"));
	NightSky::Load(DomeMaterial, TEXT("M_SkyDome"));
	NightSky::Load(StarMaterial, TEXT("M_SkyStar"));
	NightSky::Load(LineMaterial, TEXT("M_SkyLine"));
	NightSky::Load(TextMaterial, TEXT("M_SkyText"));
	if (TextMaterial)
	{
		Label->SetTextMaterial(TextMaterial);
	}
	LoadSettings();
	if (!DomeMaterial || !StarMaterial || !LineMaterial || !StarTable)
	{
		UE_LOG(LogNightSky, Warning, TEXT("The sky's assets are missing. Make them with Tools/build-sky.py."));
		return;
	}
	DomeInstance = UMaterialInstanceDynamic::Create(DomeMaterial, this);
	StarInstance = UMaterialInstanceDynamic::Create(StarMaterial, this);
	LineInstance = UMaterialInstanceDynamic::Create(LineMaterial, this);
	ShooterInstance = UMaterialInstanceDynamic::Create(LineMaterial, this);
	Dome->SetMaterial(0, DomeInstance);
	Stars->SetMaterial(0, StarInstance);
	Lines->SetMaterial(0, LineInstance);
	Shooter->SetMaterial(0, ShooterInstance);

	TArray<FTransform> Cards;
	TArray<float> Data;
	StarTable->ForeachRow<FSkyStarRow>(TEXT("NightSky"), [&](const FName&, const FSkyStarRow& Star)
	{
		if (Star.Magnitude > Settings.FaintestMagnitude)
		{
			return;
		}
		// The same brightness and size as star_look() in Tools/sky/skylib.py.
		const float Flux = FMath::Pow(10.f, -0.4f * (Star.Magnitude - Settings.StarRefMagnitude) * Settings.StarContrast);
		const float Radius = Settings.StarRadius * FMath::Clamp(FMath::Pow(Flux, 0.25f), 0.55f, 3.f);
		const FVector Direction = Star.Direction.GetSafeNormal();
		Cards.Add(NightSky::Card(Direction, NightSky::StarDistance, 2.f * Radius, 2.f * Radius, FVector::UpVector));
		Data.Append({ Star.Color.R, Star.Color.G, Star.Color.B, Flux * Settings.StarBrightness, FMath::Frac(Cards.Num() * 0.618034f) });
	});
	Stars->ClearInstances();
	Stars->AddInstances(Cards, false);
	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		Stars->SetCustomData(Index, MakeArrayView(&Data[Index * 5], 5), false);
	}
	Stars->MarkRenderStateDirty();
	ApplySettings();
}

FVector ANightSky::ToWorld(float Altitude, float Azimuth) const
{
	const float Alt = FMath::DegreesToRadians(Altitude), Az = FMath::DegreesToRadians(Azimuth);
	const FVector NorthEastUp(FMath::Cos(Alt) * FMath::Cos(Az), FMath::Cos(Alt) * FMath::Sin(Az), FMath::Sin(Alt));
	return FRotator(0.f, Settings.NorthYaw, 0.f).RotateVector(NorthEastUp);
}

void ANightSky::ApplySettings()
{
	for (UMaterialInstanceDynamic* Instance : { DomeInstance.Get(), StarInstance.Get(), LineInstance.Get(), ShooterInstance.Get() })
	{
		if (!Instance)
		{
			continue;
		}
		for (TFieldIterator<FFloatProperty> Field(FSkySettingsRow::StaticStruct()); Field; ++Field)
		{
			Instance->SetScalarParameterValue(Field->GetFName(), Field->GetPropertyValue_InContainer(&Settings));
		}
	}
	Update();
}

void ANightSky::Turn(float Sidereal)
{
	// The same matrix as world_matrix() in Tools/sky/skylib.py: where the celestial frame's three
	// axes point as (north, east, up), then turned so north lies along NorthYaw.
	float SinL, CosL, SinP, CosP;
	FMath::SinCos(&SinL, &CosL, FMath::DegreesToRadians(Sidereal));
	FMath::SinCos(&SinP, &CosP, FMath::DegreesToRadians(static_cast<float>(SkySim::Latitude)));
	const FMatrix Sky(FVector(-SinP * CosL, -SinL, CosP * CosL), FVector(SinP * SinL, -CosL, -CosP * SinL),
		FVector(CosP, 0.f, SinP), FVector::ZeroVector);
	Celestial->SetWorldRotation(FRotator(0.f, Settings.NorthYaw, 0.f).Quaternion() * Sky.ToQuat());
}

void ANightSky::SetOnSky(const TCHAR* Name, float Value)
{
	for (UMaterialInstanceDynamic* Instance : { DomeInstance.Get(), StarInstance.Get() })
	{
		if (Instance)
		{
			Instance->SetScalarParameterValue(Name, Value);
		}
	}
}

void ANightSky::Update()
{
	const SkySim::FAstronomy Now = SkySim::Astronomy(GameMinutes);
	const int64 Minute = static_cast<int64>(GameMinutes);
	const SkySim::FWeather Weather = SkySim::Weather(Minute, Seed);
	Turn(static_cast<float>(Now.SiderealHours * 15.0));
	// Only while the game runs: the editor must not save these hours into a level.
	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		DayLight->Apply(ToWorld(Now.Sun.Altitude, Now.Sun.Azimuth), ToWorld(Now.Moon.Altitude, Now.Moon.Azimuth), Now, Weather);
	}

	const FLinearColor Sun(ToWorld(Now.Sun.Altitude, Now.Sun.Azimuth));
	const FLinearColor Moon(ToWorld(Now.Moon.Altitude, Now.Moon.Azimuth));
	for (UMaterialInstanceDynamic* Instance : { DomeInstance.Get(), StarInstance.Get() })
	{
		if (Instance)
		{
			Instance->SetVectorParameterValue(TEXT("SunDir"), Sun);
			Instance->SetVectorParameterValue(TEXT("MoonDir"), Moon);
		}
	}
	SetOnSky(TEXT("MoonLit"), Now.MoonLit);
	SetOnSky(TEXT("CloudCover"), Weather.Cloud);
	// Stars come out as the Sun goes from 4 to 12 degrees under the horizon.
	StarFade = 1.f - FMath::SmoothStep(-12.f, -4.f, static_cast<float>(Now.Sun.Altitude));
	StarFade *= 1.f - static_cast<float>(Weather.Fog); // fog hides them too
	SetOnSky(TEXT("Rain"), Weather.Rain);
	SetOnSky(TEXT("Fog"), Weather.Fog);
	SetOnSky(TEXT("Wind"), Weather.Wind);
	SetOnSky(TEXT("StarFade"), StarFade);
	Stars->SetVisibility(StarFade > 0.f);

	const SkySim::FSights Sights = SkySim::Sights(Minute, Seed);
	SetOnSky(TEXT("Aurora"), Forced == TEXT("Aurora") ? 1.f : static_cast<float>(Sights.Aurora));
	SetOnSky(TEXT("Comet"), Forced == TEXT("Comet") ? 1.f : static_cast<float>(Sights.Comet));
	SetOnSky(TEXT("Rainbow"), Forced == TEXT("Rainbow") ? 1.f : static_cast<float>(Sights.Rainbow));
	if (DomeInstance)
	{
		// The comet hangs low in the north-west while it lasts.
		DomeInstance->SetVectorParameterValue(TEXT("CometDir"), FLinearColor(ToWorld(24.f, 305.f)));
		DomeInstance->SetVectorParameterValue(TEXT("NorthDir"), FLinearColor(ToWorld(0.f, 0.f)));
	}

	if (bClockDriven && Minute != SightsMinute)
	{
		SightsMinute = Minute;
		if (Sights.SatelliteAt == 0.0)
		{
			SatelliteTime = 0.f;
		}
		if (Sights.bMeteor)
		{
			ShootStar();
		}
		if (Sights.bLightning)
		{
			Flash = 1.f;
		}
		// At 4:20 the leaf shows itself, for that minute.
		const bool bNow = Minute % 1440 == 4 * 60 + 20;
		if (bNow && !bFourTwenty)
		{
			Reveal(TEXT("HerbaFelix"));
			bHeld = false;
		}
		bFourTwenty = bNow;
	}
}

void ANightSky::ShowSight(FName Sight)
{
	Forced = Sight;
	SatelliteTime = Sight == TEXT("Satellite") ? 0.f : -1.f;
	Update();
}

void ANightSky::ShowUntilClock(int64 Minute, int64 RunSeed)
{
	GameMinutes = static_cast<double>(FMath::Max<int64>(Minute, 0));
	Seed = static_cast<uint64>(RunSeed);
	bStill = true;
	Update();
}

void ANightSky::FollowClock()
{
	const UGameClockComponent* Clock = bFollowsClock ? UGameClockComponent::Get(this) : nullptr;
	if (Clock == nullptr || Clock->GetSeed() == 0)
	{
		return;
	}
	const double Minute = static_cast<double>(Clock->GetMinute());
	const uint64 RunSeed = static_cast<uint64>(Clock->GetSeed());
	if (!bClockDriven || Minute != GameMinutes || RunSeed != Seed)
	{
		GameMinutes = Minute;
		Seed = RunSeed;
		bClockDriven = true;
		Update();
	}
}

void ANightSky::SetMoment(int64 Minute, int64 RunSeed)
{
	bFollowsClock = false;
	GameMinutes = static_cast<double>(FMath::Max<int64>(Minute, 0));
	Seed = static_cast<uint64>(RunSeed);
	bClockDriven = true;
	Update();
}

void ANightSky::Hold(int64 Minute, int64 RunSeed)
{
	bFollowsClock = false;
	GameMinutes = static_cast<double>(FMath::Max<int64>(Minute, 0));
	Seed = static_cast<uint64>(RunSeed);
	bStill = true;
	Update();
}

void ANightSky::SetClock(float Hours)
{
	SetMoment(FMath::RoundToInt64(FMath::Fmod(Hours + 24.f, 24.f) * 60.f), static_cast<int64>(Seed));
}

void ANightSky::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FollowClock();
	if (!bClockDriven && !bStill && Settings.TurnSpeed > 0.f)
	{
		GameMinutes += DeltaSeconds * Settings.TurnSpeed / 60.f;
		Update();
	}
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Player->PlayerCameraManager || IsHidden())
	{
		return;
	}
	const FVector Eye = Player->PlayerCameraManager->GetCameraLocation();
	SetActorLocation(Eye);
	LookForGaze(DeltaSeconds, Eye, Player->PlayerCameraManager->GetCameraRotation().Vector());
	MoveShootingStar(DeltaSeconds);
	Flash = FMath::Max(0.f, Flash - DeltaSeconds * 4.f);
	SetOnSky(TEXT("Flash"), Flash * (0.6f + 0.4f * FMath::Sin(Flash * 37.f)));
	// A satellite takes forty seconds from west to east, high over the south.
	if (SatelliteTime >= 0.f && DomeInstance)
	{
		SatelliteTime += DeltaSeconds;
		const float Done = SatelliteTime / 40.f;
		const float Altitude = Done < 1.f ? 62.f * FMath::Sin(Done * PI) : -90.f;
		DomeInstance->SetVectorParameterValue(TEXT("SatelliteDir"), FLinearColor(ToWorld(Altitude, 265.f - 170.f * Done)));
		if (Done >= 1.f)
		{
			SatelliteTime = -1.f;
		}
	}
}

void ANightSky::LookForGaze(float DeltaSeconds, const FVector& Eye, const FVector& Forward)
{
	if (!FigureTable || !LineInstance)
	{
		return;
	}
	// Which constellation is in the middle of the view, if the view reaches the sky at all.
	FName Best;
	float BestCosine = FMath::Cos(FMath::DegreesToRadians(Settings.RevealDegrees));
	const FQuat Sky = Celestial->GetComponentQuat();
	if (StarFade > 0.5f && SeesSky(Eye, Forward))
	{
		for (const TPair<FName, uint8*>& Pair : FigureTable->GetRowMap())
		{
			const FSkyFigureRow& Figure = *reinterpret_cast<const FSkyFigureRow*>(Pair.Value);
			FVector Middle = FVector::ZeroVector;
			for (const FVector& Point : Figure.Segments)
			{
				Middle += Point;
			}
			// A made-up figure wins over a real one that's about as close.
			const float Cosine = FVector::DotProduct(Sky.RotateVector(Middle.GetSafeNormal()), Forward) + (Figure.bJoke ? 0.004f : 0.f);
			if (Cosine > BestCosine)
			{
				BestCosine = Cosine;
				Best = Pair.Key;
			}
		}
	}
	GazeTime = (Best == Gazed) ? GazeTime + DeltaSeconds : 0.f;
	Gazed = Best;
	if (!bHeld && !Best.IsNone() && GazeTime >= Settings.RevealSeconds && Best != Shown)
	{
		Reveal(Best);
		bHeld = false;
	}

	const bool bWanted = bHeld || (!Shown.IsNone() && Shown == Gazed) || (bFourTwenty && Shown == TEXT("HerbaFelix"));
	ShownAlpha = FMath::Clamp(ShownAlpha + DeltaSeconds * (bWanted ? 0.9f : -0.4f), 0.f, 1.f);
	LineInstance->SetScalarParameterValue(TEXT("Opacity"), ShownAlpha * StarFade);
	Label->SetVisibility(ShownAlpha * StarFade > 0.15f && !Label->Text.IsEmpty());
	if (ShownAlpha <= 0.f && !bWanted && !Shown.IsNone())
	{
		Shown = NAME_None;
		Lines->ClearInstances();
	}
	if (Label->IsVisible())
	{
		const FSkyFigureRow* Figure = FigureTable->FindRow<FSkyFigureRow>(Shown, TEXT("NightSky"), false);
		if (Figure)
		{
			// Under the figure as it stands now: its lowest point, then a little more.
			FVector Middle = FVector::ZeroVector;
			for (const FVector& Point : Figure->Segments)
			{
				Middle += Point;
			}
			Middle = Sky.RotateVector(Middle.GetSafeNormal());
			float Lowest = Middle.Z;
			for (const FVector& Point : Figure->Segments)
			{
				Lowest = FMath::Min(Lowest, Sky.RotateVector(Point).Z);
			}
			const FVector Under = FVector(Middle.X, Middle.Y, Lowest - 0.03f).GetSafeNormal();
			const float Distance = NightSky::StarDistance * 0.9f;
			Label->SetWorldLocationAndRotation(Eye + Under * Distance, FRotationMatrix::MakeFromXZ(-Under, FVector::UpVector).Rotator());
			Label->SetWorldSize(Distance * FMath::Tan(FMath::DegreesToRadians(1.1f)));
		}
	}
}

bool ANightSky::SeesSky(const FVector& Eye, const FVector& Forward) const
{
	// Window glass doesn't count as being in the way.
	FCollisionQueryParams Query(SCENE_QUERY_STAT(NightSkyGaze), false);
	Query.AddIgnoredActor(GetWorld()->GetFirstPlayerController()->GetPawn());
	for (int32 Panes = 0; Panes < 4; ++Panes)
	{
		FHitResult Hit;
		if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + Forward * 100000.f, ECC_Visibility, Query))
		{
			return true;
		}
		const UPrimitiveComponent* Part = Hit.GetComponent();
		const UMaterialInterface* Material = Part ? Part->GetMaterial(0) : nullptr;
		if (!Material || !IsTranslucentBlendMode(Material->GetBlendMode()))
		{
			return false;
		}
		Query.AddIgnoredComponent(Part);
	}
	return false;
}

void ANightSky::DrawLines(const TArray<const FSkyFigureRow*>& Figures)
{
	TArray<FTransform> Cards;
	for (const FSkyFigureRow* Figure : Figures)
	{
		for (int32 Index = 0; Index + 1 < Figure->Segments.Num(); Index += 2)
		{
			const FVector A = Figure->Segments[Index].GetSafeNormal(), B = Figure->Segments[Index + 1].GetSafeNormal();
			const float Degrees = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(A, B), -1., 1.)));
			const float Gap = FMath::Min(0.7f, Degrees * 0.25f); // leave the stars clear
			const FVector Middle = (A + B).GetSafeNormal();
			Cards.Add(NightSky::Card(Middle, NightSky::StarDistance * 0.99f, Degrees - 2.f * Gap, 0.12f,
				(B - A - Middle * FVector::DotProduct(B - A, Middle)).GetSafeNormal()));
		}
	}
	Lines->ClearInstances();
	Lines->AddInstances(Cards, false);
}

void ANightSky::Reveal(FName Figure)
{
	if (!FigureTable)
	{
		return;
	}
	TArray<const FSkyFigureRow*> Figures;
	FString Words;
	if (Figure == TEXT("All"))
	{
		FigureTable->ForeachRow<FSkyFigureRow>(TEXT("NightSky"), [&](const FName&, const FSkyFigureRow& Row) { Figures.Add(&Row); });
	}
	else if (const FSkyFigureRow* Row = FigureTable->FindRow<FSkyFigureRow>(Figure, TEXT("NightSky"), false))
	{
		Figures.Add(Row);
		Words = Row->DisplayName.ToString() + (Row->Nickname.IsEmpty() ? FString() : TEXT("<br>") + Row->Nickname.ToString());
	}
	bHeld = !Figures.IsEmpty();
	if (Figures.IsEmpty())
	{
		return; // "Off": Tick fades what's there.
	}
	Shown = Figure;
	ShownAlpha = 0.f;
	Label->SetText(FText::FromString(Words));
	DrawLines(Figures);
}

void ANightSky::ShootStar()
{
	ShootFrom = ToWorld(FMath::FRandRange(28.f, 65.f), FMath::FRandRange(0.f, 360.f));
	// Across the sky, and mostly downwards.
	const FVector Random = (FMath::VRand() + FVector(0.f, 0.f, -1.2f)).GetSafeNormal();
	ShootAlong = (Random - ShootFrom * FVector::DotProduct(Random, ShootFrom)).GetSafeNormal();
	ShootingTime = 0.f;
}

void ANightSky::MoveShootingStar(float DeltaSeconds)
{
	if (ShootingTime < 0.f)
	{
		if (!bClockDriven && Settings.ShootingStarSeconds > 0.f && (NextShootingStar -= DeltaSeconds) <= 0.f)
		{
			NextShootingStar = Settings.ShootingStarSeconds * FMath::FRandRange(0.4f, 1.6f);
			ShootStar();
		}
		return;
	}
	ShootingTime += DeltaSeconds;
	const float Done = ShootingTime / NightSky::ShootingSeconds;
	Shooter->SetVisibility(Done < 1.f);
	if (Done >= 1.f || !ShooterInstance)
	{
		ShootingTime = -1.f;
		return;
	}
	const float Head = Done * NightSky::ShootingLength * 1.6f;
	const float Tail = FMath::Max(0.f, Head - NightSky::ShootingLength * FMath::Sin(Done * PI));
	const float Middle = FMath::DegreesToRadians((Head + Tail) / 2.f);
	const FVector Direction = (ShootFrom * FMath::Cos(Middle) + ShootAlong * FMath::Sin(Middle)).GetSafeNormal();
	const FVector Along = (ShootAlong * FMath::Cos(Middle) - ShootFrom * FMath::Sin(Middle)).GetSafeNormal();
	const FTransform Card = NightSky::Card(Direction, NightSky::StarDistance * 0.98f, FMath::Max(Head - Tail, 0.1f), 0.18f, Along);
	Shooter->SetRelativeTransform(Card);
	ShooterInstance->SetScalarParameterValue(TEXT("Opacity"), 4.f * FMath::Sin(Done * PI));
	ShooterInstance->SetScalarParameterValue(TEXT("Streak"), 1.f);
}

void ANightSky::ShowEngineSky(bool bShow)
{
	// A level's own blue atmosphere and clouds would draw over this sky.
	if (bShow)
	{
		for (USceneComponent* Component : HiddenEngineSky)
		{
			if (Component)
			{
				Component->SetVisibility(true);
			}
		}
		HiddenEngineSky.Reset();
		return;
	}
	if (!GetWorld() || !GetWorld()->IsGameWorld() || IsHidden())
	{
		return;
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		for (UActorComponent* Component : It->GetComponents())
		{
			USceneComponent* Scene = Cast<USceneComponent>(Component);
			// So would a sky sphere, which the engine's level templates put far out around everything.
			const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Scene);
			const UMaterialInterface* Material = Mesh && *It != this ? Mesh->GetMaterial(0) : nullptr;
			const bool bSkySphere = Material && Material->GetMaterial() && Material->GetMaterial()->bIsSky;
			if (Scene && Scene->IsVisible() && (bSkySphere || Scene->IsA<USkyAtmosphereComponent>() || Scene->IsA<UVolumetricCloudComponent>()))
			{
				Scene->SetVisibility(false);
				HiddenEngineSky.Add(Scene);
			}
		}
	}
}

bool ANightSky::Tune(const FString& Setting, float Value)
{
	const FFloatProperty* Field = FindFProperty<FFloatProperty>(FSkySettingsRow::StaticStruct(), *Setting);
	if (!Field)
	{
		return false;
	}
	LoadSettings();
	Field->SetPropertyValue_InContainer(&Settings, Value);
	ApplySettings();
	return true;
}

#if !UE_BUILD_SHIPPING
namespace NightSky
{
	ANightSky* Find(UWorld* World)
	{
		TActorIterator<ANightSky> It(World);
		return It ? *It : nullptr;
	}

	ANightSky* FindOrSpawn(UWorld* World)
	{
		ANightSky* Sky = Find(World);
		return Sky ? Sky : World->SpawnActor<ANightSky>();
	}

	FAutoConsoleCommandWithWorld Toggle(TEXT("fa.Sky"), TEXT("Puts the night sky in this level, or takes it away."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (ANightSky* Sky = Find(World))
			{
				Sky->Destroy();
			}
			else
			{
				World->SpawnActor<ANightSky>();
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs Time(TEXT("fa.Sky.Time"), TEXT("fa.Sky.Time <hour> [minute]: the sky at that time."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.Num() > 0)
			{
				FindOrSpawn(World)->SetClock(FCString::Atof(*Args[0]) + (Args.Num() > 1 ? FCString::Atof(*Args[1]) / 60.f : 0.f));
			}
		}));

	FAutoConsoleCommandWithWorldAndArgs Show(TEXT("fa.Sky.Reveal"), TEXT("fa.Sky.Reveal <Impudicus|HerbaFelix|TorusVigilum|Ori|All|Off>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			FindOrSpawn(World)->Reveal(Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("All")));
		}));

	FAutoConsoleCommandWithWorld Shoot(TEXT("fa.Sky.Shoot"), TEXT("A shooting star, now."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { FindOrSpawn(World)->ShootStar(); }));

	FAutoConsoleCommandWithWorldAndArgs Sight(TEXT("fa.Sky.Sight"), TEXT("fa.Sky.Sight <Aurora|Comet|Rainbow|Satellite|Off>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			FindOrSpawn(World)->ShowSight(Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("Off")));
		}));

	FAutoConsoleCommandWithWorldAndArgs Set(TEXT("fa.Sky.Set"), TEXT("fa.Sky.Set <column of DT_SkySettings> <number>: try a value without saving it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (Args.Num() != 2 || !FindOrSpawn(World)->Tune(Args[0], FCString::Atof(*Args[1])))
			{
				UE_LOG(LogNightSky, Warning, TEXT("Use: fa.Sky.Set CloudCover 0.6"));
			}
		}));
}
#endif
