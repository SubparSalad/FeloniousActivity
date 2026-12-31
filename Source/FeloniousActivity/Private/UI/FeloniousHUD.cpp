#include "UI/FeloniousHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Haggle/HaggleUserComponent.h"
#include "Misc/ScopeExit.h"
#include "Player/FeloniousCharacter.h"
#include "Products/ScaleUserComponent.h"
#include "ScaleStationView.h"
#include "UI/Captions.h"
#include "UI/PlayerSettings.h"

void AFeloniousHUD::Write(const FText& Text, float CenterX, float Y, float Scale, const FLinearColor& Ink)
{
	FCanvasTextItem Item(FVector2D(CenterX, Y), Text, GEngine->GetLargeFont(), Ink);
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
	// A haggle's choice stands where the prompt and an older caption would be, so only the newest caption is drawn with it.
	const UHaggleUserComponent* Haggle = PlayerOwner->FindComponentByClass<UHaggleUserComponent>();
	const bool bHaggles = Haggle && Haggle->IsOpen();
	ON_SCOPE_EXIT { UCaptionSubsystem::Draw(*this, *Canvas, bHaggles); }; // last, over whatever else the screen shows
	if (bHaggles)
	{
		return;
	}
	const float Width = Canvas->SizeX;
	const float Height = Canvas->SizeY;
	const UPlayerSettings& Settings = UPlayerSettings::Of(this);
	const float Larger = Settings.TextScale();
	const float Scale = Height / 720.f * Larger;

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

	if (Player->GetScaleUser()->GetScale())
	{
		DrawScaleStation(*this, *Canvas, *Player->GetScaleUser());
		return;
	}

	DrawRect(FLinearColor::White, Width / 2 - 2.f, Height / 2 - 2.f, 4.f, 4.f);
	const FText Prompt = Player->CurrentPrompt();
	const FText WhyNot = Player->CurrentWhyNot();
	if (!Prompt.IsEmpty() && !WhyNot.IsEmpty())
	{
		// Why it can't be used always shows: without it a refusal looks like a broken game.
		const FLinearColor Gray(0.4f, 0.4f, 0.4f);
		if (Settings.ShowsHint(AFeloniousCharacter::ActionOf(Prompt)))
		{
			Write(Prompt, Width / 2, Height * 0.57f, 1.3f * Scale, Gray);
		}
		Write(WhyNot, Width / 2, Height * (0.57f + 0.04f * Larger), Scale, FLinearColor(0.75f, 0.75f, 0.75f));
	}
	else if (!Prompt.IsEmpty() && Settings.ShowsHint(AFeloniousCharacter::ActionOf(Prompt)))
	{
		Write(FText::Format(NSLOCTEXT("Felonious", "Prompt", "[E] {0}"), Prompt), Width / 2, Height * 0.57f, 1.3f * Scale);
	}
	const FText LampLine = Player->CurrentLampLine();
	if (!LampLine.IsEmpty())
	{
		Write(LampLine, Width / 2, Height * (0.57f + 0.05f * Larger), Scale);
	}
	if (Settings.ShowsHint(TEXT("Keys")))
	{
		Write(NSLOCTEXT("Felonious", "Keys", "W A S D walk    Mouse look    Space jump    E use    Wheel lamp height    Esc pause"), Width / 2, Height * 0.93f, 0.9f * Scale);
	}
}
