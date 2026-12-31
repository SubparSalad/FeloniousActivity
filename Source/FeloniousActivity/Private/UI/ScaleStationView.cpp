#include "ScaleStationView.h"

#include "CanvasItem.h"
#include "Economy/EconomyComponent.h"
#include "Economy/EconomyDataRows.h"
#include "Engine/Canvas.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "GameFramework/GameStateBase.h"
#include "Growing/ProductBatchComponent.h"
#include "Phone/PhoneWords.h"
#include "Products/PocketScale.h"
#include "Products/ScaleUserComponent.h"
#include "UI/PlayerSettings.h"

// Named, because Unreal compiles files together and another screen may well have a White of its own.
namespace ScaleStation
{
	const FLinearColor Panel(0.005f, 0.0065f, 0.0075f, 0.88f);
	const FLinearColor Button(0.05f, 0.056f, 0.066f, 1.f);
	const FLinearColor White(0.89f, 0.91f, 0.93f);
	const FLinearColor Quiet(0.32f, 0.36f, 0.43f);
	const FLinearColor Amber(1.f, 0.55f, 0.09f);

	/** Draws in the sizes of a 1080-high screen, whatever the screen is. */
	struct FPen
	{
		AHUD& Hud;
		UCanvas& Canvas;
		float Scale;

		float Wide(const FText& Words, float Size) const
		{
			float Width = 0.f;
			float Height = 0.f;
			Hud.GetTextSize(Words.ToString(), Width, Height, GEngine->GetLargeFont(), Size);
			return Width;
		}

		float Write(const FText& Words, float X, float Y, float Size, const FLinearColor& Ink) const
		{
			FCanvasTextItem Item(FVector2D(X * Scale, Y * Scale), Words, GEngine->GetLargeFont(), Ink);
			Item.Scale = FVector2D(Size * Scale, Size * Scale);
			Canvas.DrawItem(Item);
			return Wide(Words, Size);
		}

		void Box(const FLinearColor& Color, float X, float Y, float W, float H) const
		{
			Hud.DrawRect(Color, X * Scale, Y * Scale, W * Scale, H * Scale);
		}

		/** A choice with an amber bar under the chosen one. Returns how wide it is. */
		float Choice(const FText& Words, const FText& Key, float X, float Y, bool bChosen) const
		{
			const float KeyWide = Key.IsEmpty() ? 0.f : Wide(Key, 1.f) + 14.f;
			const float W = Wide(Words, 1.5f) + KeyWide + 36.f;
			Box(Button, X, Y, W, 56.f);
			if (!Key.IsEmpty())
			{
				Write(Key, X + 14.f, Y + 18.f, 1.f, Quiet);
			}
			Write(Words, X + 18.f + KeyWide, Y + 12.f, 1.5f, bChosen ? White : Quiet);
			if (bChosen)
			{
				Box(Amber, X, Y + 51.f, W, 5.f);
			}
			return W;
		}
	};

	FText Words(EScaleAnswer Answer)
	{
		switch (Answer)
		{
		case EScaleAnswer::NothingLeft: return NSLOCTEXT("Felonious", "NothingLeft", "Nothing left to weigh");
		case EScaleAnswer::PanNotEmpty: return NSLOCTEXT("Felonious", "PanNotEmpty", "Empty the pan first");
		case EScaleAnswer::PanEmpty: return NSLOCTEXT("Felonious", "PanEmpty", "Nothing on the pan");
		case EScaleAnswer::NoBaggies: return NSLOCTEXT("Felonious", "NoBaggies", "Out of baggies");
		case EScaleAnswer::TooDamp: return NSLOCTEXT("Felonious", "TooDampToBag", "Too damp to bag. The stems still bend");
		case EScaleAnswer::NotBeingSaved: return NSLOCTEXT("Felonious", "NotBeingSaved", "Not being saved");
		default: return FText::GetEmpty();
		}
	}

	struct FKeyHint
	{
		FText Key;
		FText Does;
		EScaleAnswer WhyNot = EScaleAnswer::Done;
	};

	void Draw(AHUD& Hud, UCanvas& Canvas, const UScaleUserComponent& At)
	{
		const APocketScale* Scale = At.GetScale();
		if (!Scale)
		{
			return;
		}
		const UWeighingComponent& Weighing = *Scale->GetWeighing();
		const UProductBatchComponent* Buds = At.GetBuds();
		const FScaleView Seen = Weighing.GetView();
		// Larger text makes everything larger, so nothing runs out of its box: the screen just holds less of it.
		const UPlayerSettings& Settings = UPlayerSettings::Of(&At);
		const FPen Pen{ Hud, Canvas, Canvas.SizeY / 1080.f * Settings.TextScale() };
		const float ScreenWide = Canvas.SizeX / Pen.Scale;
		const float ScreenTall = Canvas.SizeY / Pen.Scale;

		// What they're making.
		const FNumberFormattingOptions Tenth = FNumberFormattingOptions().SetMaximumFractionalDigits(1);
		static const FString Context(TEXT("DrawScaleStation"));
		const TArray<FName> Sizes = Weighing.GetSizes();
		TArray<FText> Orders = ScaleOrderLines(*Scale);
		if (Orders.IsEmpty())
		{
			Orders.Add(NSLOCTEXT("Felonious", "NoOrders", "None right now"));
		}
		constexpr int32 MostOrders = 4; // the soonest first, and the phone has them all
		constexpr float LineTall = 30.f;
		Orders.SetNum(FMath::Min(Orders.Num(), MostOrders));
		const float OrdersEnd = 206.f + LineTall * Orders.Num();
		Pen.Box(Panel, 40.f, 40.f, 440.f, OrdersEnd + 14.f);
		Pen.Write(NSLOCTEXT("Felonious", "Making", "Making"), 68.f, 60.f, 1.2f, Quiet);
		float X = 68.f;
		for (int32 i = 0; i < Sizes.Num(); ++i)
		{
			const FPackageSizeRow* Row = Weighing.PackageSizes->FindRow<FPackageSizeRow>(Sizes[i], Context);
			const FText Grams = FText::Format(NSLOCTEXT("Felonious", "Grams", "{0} g"), FText::AsNumber(Row ? Row->Grams : 0.f, &Tenth));
			X += Pen.Choice(Grams, FText::AsNumber(i + 1), X, 96.f, i == At.GetSizeIndex()) + 12.f;
		}
		Pen.Write(NSLOCTEXT("Felonious", "OrdersToFill", "Orders to fill"), 68.f, 176.f, 1.2f, Quiet);
		for (int32 i = 0; i < Orders.Num(); ++i)
		{
			Pen.Write(Orders[i], 68.f, 206.f + LineTall * i, 1.3f, White);
		}
		Pen.Write(FText::Format(NSLOCTEXT("Felonious", "BagsAndBaggies", "Sealed bags: {0}    Baggies left: {1}"), Seen.SealedBags, Seen.BaggiesLeft),
			68.f, OrdersEnd + 12.f, 1.2f, Quiet);

		// How much at once, and from what.
		const FText Grabs[] = { NSLOCTEXT("Felonious", "Handful", "Handful"), NSLOCTEXT("Felonious", "Pinch", "Pinch"), NSLOCTEXT("Felonious", "Crumb", "Crumb") };
		constexpr float GrabWide = 470.f;
		const float GrabLeft = ScreenWide - 40.f - GrabWide;
		Pen.Box(Panel, GrabLeft, 40.f, GrabWide, 190.f);
		Pen.Write(NSLOCTEXT("Felonious", "Grab", "Grab"), GrabLeft + 28.f, 60.f, 1.2f, Quiet);
		X = GrabLeft + 28.f;
		for (int32 i = 0; i < UE_ARRAY_COUNT(Grabs); ++i)
		{
			X += Pen.Choice(Grabs[i], FText::GetEmpty(), X, 96.f, i == static_cast<int32>(At.GetGrab())) + 12.f;
		}
		if (Buds)
		{
			const FText From = FText::Format(NSLOCTEXT("Felonious", "GrabFrom", "of {0}"), Scale->NameOf(Buds->GetView().Product));
			const float Wide = Pen.Write(From, GrabLeft + 28.f, 176.f, 1.3f, White);
			if (Scale->FindBuds().Num() > 1)
			{
				Pen.Write(NSLOCTEXT("Felonious", "GrabOther", "Tab: the others"), GrabLeft + 28.f + Wide + 24.f, 178.f, 1.2f, Quiet);
			}
		}

		// The keys, each with what it does or why it doesn't.
		const FKeyHint Keys[] = {
			{ NSLOCTEXT("Felonious", "KeyLMB", "LMB"), NSLOCTEXT("Felonious", "KeyAdd", "Add"), Weighing.WhyNotAdd(Buds) },
			{ NSLOCTEXT("Felonious", "KeyRMB", "RMB"), NSLOCTEXT("Felonious", "KeyBack", "Take back"), Weighing.WhyNotTakeBack() },
			{ NSLOCTEXT("Felonious", "KeyWheel", "Wheel"), NSLOCTEXT("Felonious", "KeyGrab", "Grab size") },
			{ Settings.PressesInsteadOfHolds() ? NSLOCTEXT("Felonious", "KeyF", "F") : NSLOCTEXT("Felonious", "KeyHoldF", "Hold F"),
				At.IsSealArmed() ? NSLOCTEXT("Felonious", "KeySealAgain", "Again to seal") : NSLOCTEXT("Felonious", "KeySeal", "Seal bag"),
				Weighing.WhyNotSeal() },
			{ NSLOCTEXT("Felonious", "KeyEsc", "Esc"), NSLOCTEXT("Felonious", "KeyLeave", "Step away") },
		};
		constexpr float Between = 44.f;
		constexpr float KeyGap = 12.f;
		constexpr float RowTall = 48.f;
		constexpr int32 KeyCount = UE_ARRAY_COUNT(Keys);
		float Widths[KeyCount];
		float Total = -Between;
		for (int32 i = 0; i < KeyCount; ++i)
		{
			const FKeyHint& Hint = Keys[i];
			Widths[i] = Pen.Wide(Hint.Key, 1.2f) + KeyGap + Pen.Wide(Hint.WhyNot == EScaleAnswer::Done ? Hint.Does : Words(Hint.WhyNot), 1.4f) + Between;
			Total += Widths[i];
		}
		// One row, or two when the text is too large for that: the first three keys, then the others.
		const float Room = ScreenWide - 120.f;
		const int32 InFirstRow = Total <= Room ? KeyCount : 3;
		const float Tall = InFirstRow == KeyCount ? 64.f : 64.f + RowTall;
		float Top = ScreenTall - 32.f - Tall;
		Pen.Box(Panel, 40.f, Top, ScreenWide - 80.f, Tall);
		const auto RowStart = [&Widths, ScreenWide](int32 From, int32 To)
		{
			float Wide = -Between;
			for (int32 i = From; i < To; ++i)
			{
				Wide += Widths[i];
			}
			return (ScreenWide - Wide) / 2.f;
		};
		X = RowStart(0, InFirstRow);
		for (int32 i = 0; i < KeyCount; ++i)
		{
			const FKeyHint& Hint = Keys[i];
			if (i == InFirstRow)
			{
				X = RowStart(InFirstRow, KeyCount);
				Top += RowTall;
			}
			const bool bCan = Hint.WhyNot == EScaleAnswer::Done;
			const float Left = X;
			X += Pen.Write(Hint.Key, X, Top + 20.f, 1.2f, bCan ? Amber : Quiet) + KeyGap;
			X += Pen.Write(bCan ? Hint.Does : Words(Hint.WhyNot), X, Top + 17.f, 1.4f, bCan ? White : Quiet);
			if (i == 3 && At.GetSealProgress() > 0.f)
			{
				Pen.Box(Amber, Left, Top + 54.f, (X - Left) * At.GetSealProgress(), 5.f);
			}
			X += Between;
		}
	}
}

void DrawScaleStation(AHUD& Hud, UCanvas& Canvas, const UScaleUserComponent& At)
{
	ScaleStation::Draw(Hud, Canvas, At);
}

TArray<FText> ScaleOrderLines(const APocketScale& Scale)
{
	TArray<FText> Lines;
	// The scale's own tables: the money side has its tables on the host's PC only, and a guest is sent just the orders.
	const UDataTable* Sizes = Scale.GetWeighing()->PackageSizes;
	const AGameStateBase* Game = Scale.GetWorld()->GetGameState();
	const UEconomyComponent* Money = Game ? Game->FindComponentByClass<UEconomyComponent>() : nullptr;
	if (!Money || !Scale.Customers || !Sizes)
	{
		return Lines;
	}
	static const FString Context(TEXT("ScaleOrderLines"));
	const FNumberFormattingOptions Tenth = FNumberFormattingOptions().SetMaximumFractionalDigits(1);
	TArray<FEconomyOrderView> Orders = Money->GetView().Orders;
	Orders.Sort([](const FEconomyOrderView& A, const FEconomyOrderView& B) { return A.VisitMinute < B.VisitMinute; });
	for (const FEconomyOrderView& Order : Orders)
	{
		const FCustomerRow* Who = Scale.Customers->FindRow<FCustomerRow>(Order.Customer, Context);
		const FPackageSizeRow* Size = Sizes->FindRow<FPackageSizeRow>(Order.Package, Context);
		const bool bWaitsForABag = Order.Status == EEconomyOrderStatus::Accepted || Order.Status == EEconomyOrderStatus::AtDoor;
		if (bWaitsForABag && Who && Size)
		{
			Lines.Add(FText::Format(NSLOCTEXT("Felonious", "OrderToFill", "{0} · {1} g · around {2}"), Who->DisplayName,
				FText::AsNumber(Size->Grams, &Tenth), PhoneWords::Time(Order.VisitMinute)));
		}
	}
	return Lines;
}
