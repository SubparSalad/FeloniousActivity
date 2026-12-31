#pragma once

#include "CoreMinimal.h"

class AHUD;
class APocketScale;
class UCanvas;
class UScaleUserComponent;

/**
 * What lies over the close-up of the table while a player weighs: the bag they're making, how much they grab at once, and
 * the keys. The weight isn't here. It's on the scale in the room, and nowhere does it say which bag came out light.
 */
void DrawScaleStation(AHUD& Hud, UCanvas& Canvas, const UScaleUserComponent& At);

/** The orders somebody said yes to, soonest first, one line each: who, how much and when. The same on every PC. */
TArray<FText> ScaleOrderLines(const APocketScale& Scale);
