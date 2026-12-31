#include "UI/Captions.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "UI/PlayerSettings.h"
#include "UI/SettingsRows.h"

namespace
{
	constexpr int32 MostShown = 2;
	constexpr int32 WidestLine = 40;
	constexpr float Highest = 0.5f; // of the screen's height: no caption is drawn over what the player looks at
}

double UCaptionSubsystem::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

void UCaptionSubsystem::Show(const FText& Speaker, const FText& Words)
{
	Add({ Speaker, Words }, SecondsFor(Words));
}

void UCaptionSubsystem::ShowSound(FName Row)
{
	const UPlayerSettings& Settings = UPlayerSettings::Of(this);
	if (!Settings.ShowsSoundCaptions())
	{
		return;
	}
	if (!Sounds)
	{
		Sounds = LoadObject<UDataTable>(nullptr, TEXT("/Game/FeloniousActivity/Data/DT_SoundCaptions.DT_SoundCaptions"));
	}
	const FSoundCaptionRow* Found = Sounds ? Sounds->FindRow<FSoundCaptionRow>(Row, TEXT("ShowSound"), false) : nullptr;
	if (Found && Found->Version <= Settings.DemoVersion())
	{
		Add({ FText::GetEmpty(), Found->Caption, true }, Settings.CaptionSeconds(Found->Caption.ToString(), false));
	}
}

void UCaptionSubsystem::Add(FCaption&& Caption, float Seconds)
{
	if (Caption.Words.IsEmpty())
	{
		return;
	}
	GetShown();
	Caption.Until = Now() + Seconds;
	// Said again while it is still up, it stays longer and pushes nothing off.
	if (FCaption* Same = Shown.FindByPredicate([&](const FCaption& Each) { return Each.Words.EqualTo(Caption.Words) && Each.Speaker.EqualTo(Caption.Speaker); }))
	{
		Same->Until = Caption.Until;
		return;
	}
	if (Shown.Num() >= MostShown)
	{
		// A sound makes room before somebody's words do.
		Shown.RemoveAt(FMath::Max(0, Shown.IndexOfByPredicate([](const FCaption& Each) { return Each.bSound; })));
	}
	Shown.Add(MoveTemp(Caption));
}

const TArray<FCaption>& UCaptionSubsystem::GetShown()
{
	const double Time = Now();
	Shown.RemoveAll([Time](const FCaption& Each) { return Each.Until <= Time; });
	return Shown;
}

float UCaptionSubsystem::SecondsFor(const FText& Words)
{
	return UPlayerSettings::OnScreen().CaptionSeconds(Words.ToString(), true);
}

TArray<FString> UCaptionSubsystem::Wrap(const FString& Words, int32 Widest)
{
	TArray<FString> Each;
	Words.ParseIntoArrayWS(Each);
	TArray<FString> Lines;
	for (const FString& Word : Each)
	{
		if (Lines.IsEmpty() || Lines.Last().Len() + 1 + Word.Len() > Widest)
		{
			Lines.Add(Word);
		}
		else
		{
			Lines.Last() += TEXT(" ") + Word;
		}
	}
	return Lines;
}

void UCaptionSubsystem::Draw(AHUD& Screen, UCanvas& Canvas, bool bNewestOnly)
{
	UCaptionSubsystem* Captions = Screen.GetWorld() ? Screen.GetWorld()->GetSubsystem<UCaptionSubsystem>() : nullptr;
	if (!Captions || Captions->GetShown().IsEmpty())
	{
		return;
	}
	const UPlayerSettings& Settings = UPlayerSettings::Of(&Screen);
	const float Larger = Settings.TextPixels(SettingsSim::ETextRole::Caption) / 28.f; // than the design's Normal
	const float Scale = Canvas.SizeY / 720.f * Larger;
	const float LineHeight = 24.f * Scale;
	const float Edge = 8.f * Scale;
	const UFont* Font = GEngine->GetLargeFont();

	// From the bottom up, so the newest is always in the same place.
	const int32 Oldest = bNewestOnly ? Captions->Shown.Num() - 1 : 0;
	float Bottom = Canvas.SizeY * 0.86f;
	for (int32 Index = Captions->Shown.Num() - 1; Index >= Oldest; --Index)
	{
		const FCaption& Caption = Captions->Shown[Index];
		TArray<FString> Lines = Wrap(Caption.Words.ToString(), WidestLine);
		if (!Caption.Speaker.IsEmpty())
		{
			Lines.Insert(Caption.Speaker.ToUpper().ToString(), 0);
		}
		float Widest = 0.f;
		for (const FString& Line : Lines)
		{
			float Wide = 0.f;
			float High = 0.f;
			Canvas.StrLen(Font, Line, Wide, High);
			Widest = FMath::Max(Widest, Wide * Scale);
		}
		const float Height = LineHeight * Lines.Num();
		const float Top = Bottom - Height;
		if (Index < Captions->Shown.Num() - 1 && Top - Edge < Canvas.SizeY * Highest)
		{
			break; // at the largest text two long lines don't fit, and the newest one matters most
		}
		Screen.DrawRect(FLinearColor(0.f, 0.f, 0.f, Settings.CaptionBoxOpacity()), Canvas.SizeX / 2.f - Widest / 2.f - Edge, Top - Edge, Widest + 2.f * Edge, Height + 2.f * Edge);
		for (int32 Row = 0; Row < Lines.Num(); ++Row)
		{
			FCanvasTextItem Item(FVector2D(Canvas.SizeX / 2.f, Top + LineHeight * Row), FText::FromString(Lines[Row]), Font, FLinearColor::White);
			Item.Scale = FVector2D(Scale, Scale);
			Item.bCentreX = true;
			Canvas.DrawItem(Item);
		}
		Bottom = Top - 3.f * Edge;
	}
}
