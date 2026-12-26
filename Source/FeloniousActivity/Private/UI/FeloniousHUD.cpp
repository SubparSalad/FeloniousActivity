#include "UI/FeloniousHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Player/FeloniousCharacter.h"

void AFeloniousHUD::Write(const FText& Text, float CenterX, float Y, float Scale)
{
	FCanvasTextItem Item(FVector2D(CenterX, Y), Text, GEngine->GetLargeFont(), FLinearColor::White);
	Item.Scale = FVector2D(Scale, Scale);
	Item.bCentreX = true;
	Item.EnableShadow(FLinearColor::Black);
	Canvas->DrawItem(Item);
}

void AFeloniousHUD::DrawHUD()
{
	Super::DrawHUD();

	const AFeloniousCharacter* Player = Cast<AFeloniousCharacter>(GetOwningPawn());
	if (!Player || !Canvas)
	{
		return;
	}
	const float Width = Canvas->SizeX;
	const float Height = Canvas->SizeY;
	const float Scale = Height / 720.f;

	if (Player->IsPeeping())
	{
		// The round view of a peephole: everything outside the circle is black.
		const float Radius = Height * 0.46f;
		const float Strip = FMath::Max(2.f, Height / 240.f);
		for (float Y = 0.f; Y < Height; Y += Strip)
		{
			const float FromCentre = Y + Strip / 2 - Height / 2;
			const float Half = FMath::Abs(FromCentre) < Radius ? FMath::Sqrt(Radius * Radius - FromCentre * FromCentre) : 0.f;
			DrawRect(FLinearColor::Black, 0.f, Y, Width / 2 - Half, Strip);
			DrawRect(FLinearColor::Black, Width / 2 + Half, Y, Width / 2 - Half, Strip);
		}
		Write(NSLOCTEXT("Felonious", "StepBack", "[E] Step back"), Width / 2, Height * 0.9f, Scale);
		return;
	}

	DrawRect(FLinearColor::White, Width / 2 - 2.f, Height / 2 - 2.f, 4.f, 4.f);
	const FText Prompt = Player->CurrentPrompt();
	if (!Prompt.IsEmpty())
	{
		Write(FText::Format(NSLOCTEXT("Felonious", "Prompt", "[E] {0}"), Prompt), Width / 2, Height * 0.57f, 1.3f * Scale);
	}
	Write(NSLOCTEXT("Felonious", "Keys", "W A S D walk    Mouse look    Space jump    E use"), Width / 2, Height * 0.93f, 0.9f * Scale);
}
