#include "World/SkyOverStudio.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sky/SkyModel.h"
#include "World/NightSky.h"

namespace
{
	constexpr int64 WallClockMinute = 4 * 60 + 20; // what a clock reads when a new run starts
}

bool USkyOverStudio::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USkyOverStudio::OnWorldBeginPlay(UWorld& World)
{
	Super::OnWorldBeginPlay(World);
	const FString Map = UWorld::RemovePIEPrefix(World.GetMapName());
	// -NoSky starts the game without it, to compare.
	if ((Map != TEXT("L_Studio") && Map != TEXT("L_TallowStreet")) || TActorIterator<ANightSky>(&World)
		|| FParse::Param(FCommandLine::Get(), TEXT("NoSky")))
	{
		return;
	}

	// The sky follows the game's clock. Until that is there, and in a level without one: a
	// different night each time, but one clear enough to see it.
	uint64 Seed = FPlatformTime::Cycles64();
	for (int32 Try = 0; Try < 200; ++Try, ++Seed)
	{
		const SkySim::FWeather Weather = SkySim::Weather(WallClockMinute, Seed);
		if (Weather.Cloud < 0.45 && Weather.Fog < 0.05 && Weather.Rain <= 0.0)
		{
			break;
		}
	}
	if (ANightSky* Sky = World.SpawnActor<ANightSky>())
	{
		Sky->ShowUntilClock(WallClockMinute, static_cast<int64>(Seed));
	}
}
