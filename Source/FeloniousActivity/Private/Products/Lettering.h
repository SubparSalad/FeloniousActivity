#pragma once

#include "Components/TextRenderComponent.h"
#include "CoreMinimal.h"

/** Words lying flat on a thing on the table, to be read from the side the player works from. */
namespace Lettering
{
	inline void LayFlat(UTextRenderComponent& Text, const FVector& At, float LetterCm)
	{
		// A text faces its own X with its Z up the page. The player stands on the table's +Y side.
		Text.SetRelativeLocationAndRotation(At, FRotationMatrix::MakeFromXZ(FVector::UpVector, FVector(0.f, -1.f, 0.f)).Rotator());
		Text.SetHorizontalAlignment(EHTA_Center);
		Text.SetVerticalAlignment(EVRTA_TextCenter);
		Text.SetWorldSize(LetterCm);
		Text.SetTextRenderColor(FColor(24, 26, 30));
		Text.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Text.SetCastShadow(false);
	}

	/** Squeezed when it would be wider than this. */
	inline void Write(UTextRenderComponent& Text, const FText& Words, float WideCm)
	{
		Text.SetXScale(1.f);
		Text.SetText(Words);
		const float Wide = static_cast<float>(Text.GetTextLocalSize().Y);
		Text.SetXScale(Wide > WideCm ? WideCm / Wide : 1.f);
	}
}
