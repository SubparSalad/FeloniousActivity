// The debug room's console commands. See DebugRoom.h.

#include "Debug/DebugRoom.h"

#if FA_WITH_DEBUG_ROOM

#include "Economy/EconomyComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Growing/PlantGrowthComponent.h"
#include "Growing/ProductBatchComponent.h"
#include "Misc/OutputDevice.h"
#include "UObject/UObjectIterator.h"

namespace
{
	constexpr int32 MostHoursAtOnce = 24 * 100;
	constexpr int32 MostHoursWaitingForAnOrder = 24 * 14;

	FeloniousDebug::FTimeSkipper TimeSkipper = nullptr;

	TArray<FeloniousDebug::FReadoutFunction>& Readouts()
	{
		static TArray<FeloniousDebug::FReadoutFunction> List;
		return List;
	}

	template <class ComponentClass>
	TArray<ComponentClass*> FindAll(UWorld& World)
	{
		TArray<ComponentClass*> Found;
		for (TObjectIterator<ComponentClass> It; It; ++It)
		{
			if (It->GetWorld() == &World)
			{
				Found.Add(*It);
			}
		}
		return Found;
	}

	UEconomyComponent* FindEconomy(UWorld& World, FOutputDevice& Out)
	{
		const TArray<UEconomyComponent*> Found = FindAll<UEconomyComponent>(World);
		if (Found.Num() == 0)
		{
			FeloniousDebug::Say(Out, TEXT("Nothing in this level has an Economy component yet."));
			return nullptr;
		}
		return Found[0];
	}

	/** Without a clock, every plant, jar and phone is pushed on an hour at a time. */
	void SkipHours(UWorld& World, int32 Hours)
	{
		if (TimeSkipper)
		{
			TimeSkipper(World, Hours);
			return;
		}
		for (int32 Hour = 0; Hour < Hours; ++Hour)
		{
			for (UPlantGrowthComponent* Plant : FindAll<UPlantGrowthComponent>(World))
			{
				Plant->AdvanceGameHours(1);
			}
			for (UProductBatchComponent* Batch : FindAll<UProductBatchComponent>(World))
			{
				Batch->AdvanceGameHours(1);
			}
			for (UEconomyComponent* Economy : FindAll<UEconomyComponent>(World))
			{
				Economy->AdvanceGameMinutes(60);
			}
		}
	}

	const TCHAR* StageName(EPlantStage Stage)
	{
		switch (Stage)
		{
		case EPlantStage::Seed: return TEXT("seed");
		case EPlantStage::Seedling: return TEXT("seedling");
		case EPlantStage::Vegetative: return TEXT("growing leaves");
		case EPlantStage::Flowering: return TEXT("flowering");
		case EPlantStage::Ripe: return TEXT("ripe");
		case EPlantStage::Overripe: return TEXT("overripe");
		case EPlantStage::Dead: return TEXT("dead");
		}
		return TEXT("?");
	}

	const TCHAR* StageName(EProductBatchStage Stage)
	{
		switch (Stage)
		{
		case EProductBatchStage::Empty: return TEXT("empty");
		case EProductBatchStage::Drying: return TEXT("drying");
		case EProductBatchStage::Curing: return TEXT("curing");
		}
		return TEXT("?");
	}

	const TCHAR* StatusName(EEconomyOrderStatus Status)
	{
		switch (Status)
		{
		case EEconomyOrderStatus::Planned: return TEXT("planned");
		case EEconomyOrderStatus::Texted: return TEXT("texted, not answered");
		case EEconomyOrderStatus::Accepted: return TEXT("accepted, on the way");
		case EEconomyOrderStatus::AtDoor: return TEXT("at the door");
		case EEconomyOrderStatus::Haggling: return TEXT("haggling");
		}
		return TEXT("?");
	}

	void Look(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		TArray<FString> Lines;
		for (const UPlantGrowthComponent* Plant : FindAll<UPlantGrowthComponent>(World))
		{
			const FPlantLook Seen = Plant->GetLook();
			const FString Name = GetNameSafe(Plant->GetOwner());
			Lines.Add(Seen.bHasPlant
				? FString::Printf(TEXT("Plant in %s: %s, %.0f cm, water %.0f%%, droop %.0f%%"), *Name,
					StageName(Seen.Stage), Seen.HeightCm, Seen.WaterLevel * 100.f, Seen.Droop * 100.f)
				: FString::Printf(TEXT("Plant in %s: empty pot"), *Name));
		}
		for (const UProductBatchComponent* Batch : FindAll<UProductBatchComponent>(World))
		{
			const FProductBatchView Seen = Batch->GetView();
			Lines.Add(FString::Printf(TEXT("Buds in %s: %s, %.1f g, moisture %.0f%%"), *GetNameSafe(Batch->GetOwner()),
				StageName(Seen.Stage), Seen.WeightGrams, Seen.Moisture * 100.f));
		}
		for (const UEconomyComponent* Economy : FindAll<UEconomyComponent>(World))
		{
			const FEconomyView Seen = Economy->GetView();
			Lines.Add(FString::Printf(TEXT("Day %d: $%.2f in the jar, $%.2f a gram, rent $%.2f in %d days%s"), Seen.Day,
				Seen.CashUSD, Seen.PricePerGramUSD, Seen.RentUSD, Seen.DaysUntilRent,
				Seen.bEvicted ? TEXT(", evicted") : TEXT("")));
			for (const FEconomyOrderView& Order : Seen.Orders)
			{
				Lines.Add(FString::Printf(TEXT("Order %d from %s: %s, asks $%.2f"), Order.OrderId,
					*Order.Customer.ToString(), StatusName(Order.Status), Order.AskUSD));
			}
			for (const FEconomyRegularView& Regular : Seen.Regulars)
			{
				Lines.Add(Economy->DebugDescribeRegular(Regular.Customer));
			}
		}
		for (const FeloniousDebug::FReadoutFunction Readout : Readouts())
		{
			Readout(World, Lines);
		}
		if (Lines.Num() == 0)
		{
			Lines.Add(TEXT("Nothing to look at: no plant, buds or economy in this level."));
		}

		// One message, so the screen shows the lines in order.
		FString All;
		for (const FString& Line : Lines)
		{
			All += Line;
			All += TEXT("\n");
		}
		FeloniousDebug::Say(Out, All);
	}

	void SkipHoursCommand(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		const int32 Hours = Args.Num() > 0 && Args[0].IsNumeric() ? FCString::Atoi(*Args[0]) : 0;
		if (Hours < 1 || Hours > MostHoursAtOnce)
		{
			FeloniousDebug::Say(Out, FString::Printf(TEXT("Say how many hours, 1 to %d: fa.SkipHours 8"), MostHoursAtOnce));
			return;
		}
		SkipHours(World, Hours);
		FeloniousDebug::Say(Out, FString::Printf(TEXT("Skipped %d hours."), Hours));
	}

	void Grow(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		const TArray<UPlantGrowthComponent*> Plants = FindAll<UPlantGrowthComponent>(World);
		for (UPlantGrowthComponent* Plant : Plants)
		{
			Plant->DebugGrowToRipe();
			FeloniousDebug::Say(Out, FString::Printf(TEXT("%s is now %s."), *GetNameSafe(Plant->GetOwner()),
				StageName(Plant->GetLook().Stage)));
		}
		if (Plants.Num() == 0)
		{
			FeloniousDebug::Say(Out, TEXT("There's no plant in this level."));
		}
	}

	void SetPlantHealth(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		if (Args.Num() < 2 || !Args[0].IsNumeric() || !Args[1].IsNumeric())
		{
			FeloniousDebug::Say(Out, TEXT("Give stress and health, each 0 to 1: fa.Plant 0.8 0.5"));
			return;
		}
		const float Stress = FCString::Atof(*Args[0]);
		const float Health = FCString::Atof(*Args[1]);
		for (UPlantGrowthComponent* Plant : FindAll<UPlantGrowthComponent>(World))
		{
			Plant->DebugSetStressAndHealth(Stress, Health);
		}
		FeloniousDebug::Say(Out, FString::Printf(TEXT("Stress %.2f, health %.2f."), Stress, Health));
	}

	void SetCash(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		if (Args.Num() < 1 || !Args[0].IsNumeric())
		{
			FeloniousDebug::Say(Out, TEXT("Say how many dollars: fa.Cash 300"));
			return;
		}
		if (UEconomyComponent* Economy = FindEconomy(World, Out))
		{
			Economy->DebugSetCash(FCString::Atof(*Args[0]));
			FeloniousDebug::Say(Out, FString::Printf(TEXT("$%.2f in the jar."), Economy->GetView().CashUSD));
		}
	}

	void NextOrder(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		const UEconomyComponent* Economy = FindEconomy(World, Out);
		if (!Economy)
		{
			return;
		}
		int32 Hours = 0;
		while (Economy->GetView().Orders.Num() == 0 && Hours < MostHoursWaitingForAnOrder)
		{
			SkipHours(World, 1);
			++Hours;
		}
		if (Economy->GetView().Orders.Num() == 0)
		{
			FeloniousDebug::Say(Out, FString::Printf(TEXT("No order in %d hours. Type fa.Look to see why."), Hours));
			return;
		}
		const FEconomyOrderView Order = Economy->GetView().Orders[0];
		FeloniousDebug::Say(Out, FString::Printf(TEXT("After %d hours: order %d from %s, %s."), Hours, Order.OrderId,
			*Order.Customer.ToString(), StatusName(Order.Status)));
	}

	void Run(FeloniousDebug::FCommandFunction Function, const TArray<FString>& Args, UWorld* World, FOutputDevice& Out)
	{
		if (!World || World->GetNetMode() == NM_Client)
		{
			FeloniousDebug::Say(Out, TEXT("Debug commands run on the server. Type this in the host's window."));
			return;
		}
		Function(Args, *World, Out);
	}

	const FeloniousDebug::FCommand LookCommand(TEXT("fa.Look"),
		TEXT("Shows what the plant, the buds, the money and the orders are doing."), &Look);
	const FeloniousDebug::FCommand SkipCommand(TEXT("fa.SkipHours"),
		TEXT("Moves the game on by this many in-game hours: fa.SkipHours 8"), &SkipHoursCommand);
	const FeloniousDebug::FCommand GrowCommand(TEXT("fa.Grow"),
		TEXT("Grows the plant to ripe, watered and fed, without moving the day."), &Grow);
	const FeloniousDebug::FCommand PlantCommand(TEXT("fa.Plant"),
		TEXT("Sets the plant's stress and health, 0 to 1: fa.Plant 0.8 0.5"), &SetPlantHealth);
	const FeloniousDebug::FCommand CashCommand(TEXT("fa.Cash"),
		TEXT("Sets the money in the jar, in dollars: fa.Cash 300"), &SetCash);
	const FeloniousDebug::FCommand NextOrderCommand(TEXT("fa.NextOrder"),
		TEXT("Skips ahead until a customer texts."), &NextOrder);
}

namespace FeloniousDebug
{
	FCommand::FCommand(const TCHAR* Name, const TCHAR* Help, FCommandFunction Function)
		: Command(Name, Help, FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda(
			[Function](const TArray<FString>& Args, UWorld* World, FOutputDevice& Out)
			{
				Run(Function, Args, World, Out);
			}), ECVF_Cheat)
	{
	}

	void AddReadout(FReadoutFunction Readout)
	{
		Readouts().AddUnique(Readout);
	}

	void SetTimeSkipper(FTimeSkipper Skipper)
	{
		TimeSkipper = Skipper;
	}

	void Say(FOutputDevice& Out, const FString& Line)
	{
		Out.Log(*Line);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 8.f, FColor::Cyan, Line);
		}
	}
}

#endif
