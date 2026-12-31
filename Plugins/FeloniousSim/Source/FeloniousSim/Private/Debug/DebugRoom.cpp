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
#include "Phone/PhoneComponent.h"
#include "Saving/SaveGameSubsystem.h"
#include "UObject/UObjectIterator.h"

namespace
{
	// Two weeks: every skipped hour can send the players a reliable message, and too many at
	// once would drop a second player.
	constexpr int32 MostHoursAtOnce = 24 * 14;
	constexpr int32 MostHoursWaitingForAnOrder = 24 * 14;
	constexpr int32 MostHoursWaitingForAVisitor = 24 * 14;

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
			// A deleted pot stays in memory for a while; leave it out.
			if (IsValid(*It) && It->IsRegistered() && It->GetWorld() == &World)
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
		if (TimeSkipper && TimeSkipper(World, Hours))
		{
			return;
		}
		for (int32 Hour = 0; Hour < Hours; ++Hour)
		{
			// One save write an hour, with the plant, the jar and the money in step.
			FSaveActionScope SaveAction(USaveGameSubsystem::Get(&World));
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
		case EEconomyOrderStatus::PushedByText: return TEXT("pushing by text");
		case EEconomyOrderStatus::Offered: return TEXT("thinking about a smaller bag");
		}
		return TEXT("?");
	}

	/** The end of a pot's or a tray's line. A pot that isn't being saved can't be harvested, nor a tray emptied or filled. */
	const TCHAR* SavingText(bool bNotBeingSaved)
	{
		return bNotBeingSaved ? TEXT(", NOT being saved") : TEXT("");
	}

	FString ClockText(int64 Minute)
	{
		return FString::Printf(TEXT("day %d, %02d:%02d"), EconomySim::DayOf(Minute), EconomySim::HourOf(Minute),
			static_cast<int32>(Minute % EconomySim::MinutesPerHour));
	}

	/** One line for each customer at the door: who, since when, until when, and if you have opened to them. */
	TArray<FString> DescribeVisitors(const UEconomyComponent& Economy)
	{
		TArray<FString> Lines;
		for (const FEconomyEvent& Visitor : Economy.GetVisitorsAtDoor())
		{
			const EconomySim::FOrder* Order = EconomySim::FindOrder(Economy.GetModel(), Visitor.OrderId);
			if (Order != nullptr)
			{
				Lines.Add(FString::Printf(TEXT("At the door: %s, since %s, until %s, %s"), *Visitor.Customer.ToString(), *ClockText(Visitor.Minute),
					*ClockText(Order->LeaveMinute), Order->bDoorAnswered ? TEXT("you opened to them") : TEXT("not opened yet")));
			}
		}
		return Lines;
	}

	void Look(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		TArray<FString> Lines;
		for (const UPlantGrowthComponent* Plant : FindAll<UPlantGrowthComponent>(World))
		{
			const FPlantLook Seen = Plant->GetLook();
			const FString Name = GetNameSafe(Plant->GetOwner());
			Lines.Add(Seen.bHasPlant
				? FString::Printf(TEXT("Plant in %s: %s, %.0f cm, water %.0f%%, droop %.0f%%%s%s%s%s"), *Name,
					StageName(Seen.Stage), Seen.HeightCm, Seen.WaterLevel * 100.f, Seen.Droop * 100.f,
					Seen.bWaitingForNight ? TEXT(", two white hairs at a joint: ready to flower, waiting for a whole night") : TEXT(""),
					Seen.bNightLeaves ? TEXT(", new leaf among the buds: a broken night") : TEXT(""),
					!Seen.bMaleFlowers ? TEXT("") : Seen.MaleFlowersOpen >= 1.f ? TEXT(", male flowers open") : TEXT(", male flowers"),
					SavingText(Seen.bNotBeingSaved))
				: FString::Printf(TEXT("Plant in %s: empty pot%s"), *Name, SavingText(Seen.bNotBeingSaved)));
			Lines.Add(FString::Printf(TEXT("Lamp over %s: %s"), *Name, *Plant->DebugDescribeLamp()));
		}
		for (const UProductBatchComponent* Batch : FindAll<UProductBatchComponent>(World))
		{
			const FProductBatchView Seen = Batch->GetView();
			Lines.Add(FString::Printf(TEXT("Buds in %s: %s, %.1f g, moisture %.0f%%%s"), *GetNameSafe(Batch->GetOwner()),
				StageName(Seen.Stage), Seen.WeightGrams, Seen.Moisture * 100.f, SavingText(Seen.bNotBeingSaved)));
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
				if (Order.Status == EEconomyOrderStatus::AtDoor || Order.Status == EEconomyOrderStatus::Haggling
					|| Order.Status == EEconomyOrderStatus::PushedByText)
				{
					Lines.Add(Economy->DebugDescribeHaggle(Order.OrderId));
				}
			}
			Lines.Append(DescribeVisitors(*Economy));
			for (const FEconomyRegularView& Regular : Seen.Regulars)
			{
				Lines.Add(Economy->DebugDescribeRegular(Regular.Customer));
			}
		}
		for (const UPhoneComponent* Phone : FindAll<UPhoneComponent>(World))
		{
			for (const std::string& Line : PhoneSim::LookLines(Phone->GetLog()))
			{
				Lines.Add(FString(UTF8_TO_TCHAR(Line.c_str())));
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

	void Flower(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		const TArray<UPlantGrowthComponent*> Plants = FindAll<UPlantGrowthComponent>(World);
		for (UPlantGrowthComponent* Plant : Plants)
		{
			Plant->DebugGrowToFlowering();
			FeloniousDebug::Say(Out, FString::Printf(TEXT("%s is now %s."), *GetNameSafe(Plant->GetOwner()),
				StageName(Plant->GetLook().Stage)));
		}
		if (Plants.Num() == 0)
		{
			FeloniousDebug::Say(Out, TEXT("There's no plant in this level."));
		}
	}

	void Nights(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		if (Args.Num() > 0 && !Args[0].IsNumeric())
		{
			FeloniousDebug::Say(Out, TEXT("Say how many nights to break, 1 to 30, or nothing to only look: fa.Nights 3"));
			return;
		}
		const int32 Break = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, 30) : 0;
		const TArray<UPlantGrowthComponent*> Plants = FindAll<UPlantGrowthComponent>(World);
		for (UPlantGrowthComponent* Plant : Plants)
		{
			if (Break > 0)
			{
				Plant->DebugBreakNights(Break);
			}
			FeloniousDebug::Say(Out, FString::Printf(TEXT("%s: %s"), *GetNameSafe(Plant->GetOwner()), *Plant->DebugDescribeNights()));
		}
		if (Plants.Num() == 0)
		{
			FeloniousDebug::Say(Out, TEXT("There's no plant in this level."));
		}
	}

	void RoomLight(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		const TArray<UPlantGrowthComponent*> Plants = FindAll<UPlantGrowthComponent>(World);
		for (UPlantGrowthComponent* Plant : Plants)
		{
			const FString Name = GetNameSafe(Plant->GetOwner());
			FeloniousDebug::Say(Out, Plant->LetRoomLightIn()
				? FString::Printf(TEXT("%s: the room's light got in during this in-game hour."), *Name)
				: FString::Printf(TEXT("%s: nothing happened. The pot is empty, the plant is dead, or its rules row takes no notice of the room (RoomLightLevel is 0)."), *Name));
		}
		if (Plants.Num() == 0)
		{
			FeloniousDebug::Say(Out, TEXT("There's no plant in this level."));
		}
	}

	void PickFlowers(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		const TArray<UPlantGrowthComponent*> Plants = FindAll<UPlantGrowthComponent>(World);
		for (UPlantGrowthComponent* Plant : Plants)
		{
			const FString Name = GetNameSafe(Plant->GetOwner());
			FeloniousDebug::Say(Out, Plant->PickMaleFlowers()
				? FString::Printf(TEXT("Picked the male flowers off %s."), *Name)
				: FString::Printf(TEXT("%s has no male flowers to pick, or they have already opened."), *Name));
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
		const float Stress = FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 1.f);
		const float Health = FMath::Clamp(FCString::Atof(*Args[1]), 0.f, 1.f);
		int32 Set = 0;
		for (UPlantGrowthComponent* Plant : FindAll<UPlantGrowthComponent>(World))
		{
			if (Plant->GetLook().bHasPlant)
			{
				Plant->DebugSetStressAndHealth(Stress, Health);
				++Set;
			}
		}
		FeloniousDebug::Say(Out, Set > 0
			? FString::Printf(TEXT("Stress %.2f, health %.2f."), Stress, Health)
			: FString(TEXT("There's no plant in this level.")));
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

	void Push(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		UEconomyComponent* Economy = FindEconomy(World, Out);
		if (Economy == nullptr)
		{
			return;
		}
		if (Args.Num() != 2)
		{
			FeloniousDebug::Say(Out, TEXT("Name a customer and a reason from DT_HaggleReasons: fa.Push Lenny ShortOnCash"));
			return;
		}
		FeloniousDebug::Say(Out, Economy->DebugForcePush(FName(*Args[0]), FName(*Args[1]))
			? FString::Printf(TEXT("%s's next push is %s."), *Args[0], *Args[1])
			: FString(TEXT("Nothing changed. Check both names, and that the Game Rules row has Discount Tries ticked (Phone or GrowersCut) and Haggle Rules is set.")));
	}

	void HandBag(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		UEconomyComponent* Economy = FindEconomy(World, Out);
		if (Economy == nullptr)
		{
			return;
		}
		const float Grams = Args.Num() > 0 ? FCString::Atof(*Args[0]) : 0.f;
		if (Grams <= 0.f)
		{
			FeloniousDebug::Say(Out, TEXT("Give the bag's true weight: fa.HandBag 3.1, or fa.HandBag 3.1 weighed to ask for what it weighs."));
			return;
		}
		const TArray<FEconomyEvent> Visitors = Economy->GetVisitorsAtDoor();
		if (Visitors.Num() == 0)
		{
			FeloniousDebug::Say(Out, TEXT("Nobody is at the door. Type fa.NextVisitor first."));
			return;
		}
		const bool bByWeight = Args.Num() > 1 && Args[1] == TEXT("weighed");
		const EEconomyOfferResult Result = Economy->DebugOfferBag(Visitors[0].OrderId, Grams, EProductGrade::Good, 100.f, bByWeight);
		FeloniousDebug::Say(Out, FString::Printf(TEXT("Handed %.2f g to %s: %s"), Grams, *Visitors[0].Customer.ToString(),
			*StaticEnum<EEconomyOfferResult>()->GetNameStringByValue(static_cast<int64>(Result))));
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

	void NextVisitor(const TArray<FString>& Args, UWorld& World, FOutputDevice& Out)
	{
		UEconomyComponent* Economy = FindEconomy(World, Out);
		if (!Economy)
		{
			return;
		}
		// With a name, only that customer's orders are taken.
		const FName Wanted = Args.Num() > 0 ? FName(*Args[0]) : FName();
		const auto bSomebodyThere = [Economy, Wanted]
		{
			return Economy->GetVisitorsAtDoor().ContainsByPredicate([Wanted](const FEconomyEvent& Knock) { return Wanted.IsNone() || Knock.Customer == Wanted; });
		};
		int32 Hours = 0;
		while (!bSomebodyThere() && Hours < MostHoursWaitingForAVisitor)
		{
			const FEconomyView Seen = Economy->GetView();
			for (const FEconomyOrderView& Order : Seen.Orders)
			{
				if (Order.Status == EEconomyOrderStatus::Texted)
				{
					Economy->AnswerOrder(Order.OrderId, Wanted.IsNone() || Order.Customer == Wanted);
				}
			}
			SkipHours(World, 1); // they wait an hour or more (Door Wait Minutes), so nobody comes and goes in between
			++Hours;
		}
		const TArray<FString> Lines = DescribeVisitors(*Economy);
		if (Lines.Num() == 0)
		{
			FeloniousDebug::Say(Out, FString::Printf(TEXT("Nobody came in %d hours. Type fa.Look to see why."), Hours));
			return;
		}
		FString All = Hours > 0 ? FString::Printf(TEXT("After %d hours."), Hours) : FString(TEXT("Somebody is there already."));
		for (const FString& Line : Lines)
		{
			All += TEXT("\n");
			All += Line;
		}
		FeloniousDebug::Say(Out, All);
	}

	void Run(FeloniousDebug::FCommandFunction Function, const TArray<FString>& Args, UWorld* World, FOutputDevice& Out)
	{
		if (!World || !World->IsGameWorld())
		{
			FeloniousDebug::Say(Out, TEXT("Press Play first, then type the command in the game."));
			return;
		}
		if (World->GetNetMode() == NM_Client)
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
	const FeloniousDebug::FCommand FlowerCommand(TEXT("fa.Flower"),
		TEXT("Grows the plant until it starts flowering, watered and fed, without moving the day."), &Flower);
	const FeloniousDebug::FCommand RoomLightCommand(TEXT("fa.RoomLight"),
		TEXT("Lets the room's light reach the plant for the in-game hour that is passing, as a look into the closet does: fa.RoomLight"), &RoomLight);
	const FeloniousDebug::FCommand NightsCommand(TEXT("fa.Nights"),
		TEXT("Shows a flowering plant's night trouble. With a number, breaks that many nights first: fa.Nights 3"), &Nights);
	const FeloniousDebug::FCommand PickFlowersCommand(TEXT("fa.PickFlowers"),
		TEXT("Picks the male flowers off a plant that grew them after broken nights."), &PickFlowers);
	const FeloniousDebug::FCommand PlantCommand(TEXT("fa.Plant"),
		TEXT("Sets the plant's stress and health, 0 to 1: fa.Plant 0.8 0.5"), &SetPlantHealth);
	const FeloniousDebug::FCommand CashCommand(TEXT("fa.Cash"),
		TEXT("Sets the money in the jar, in dollars: fa.Cash 300"), &SetCash);
	const FeloniousDebug::FCommand PushCommand(TEXT("fa.Push"),
		TEXT("Makes a customer's next push use this reason, true or not: fa.Push Lenny ShortOnCash"), &Push);
	const FeloniousDebug::FCommand HandBagCommand(TEXT("fa.HandBag"),
		TEXT("Hands whoever is at the door a bag of this true weight: fa.HandBag 3.1, or fa.HandBag 3.1 weighed"), &HandBag);
	const FeloniousDebug::FCommand NextOrderCommand(TEXT("fa.NextOrder"),
		TEXT("Skips ahead until there is an order. If one is already open, says which."), &NextOrder);
	const FeloniousDebug::FCommand NextVisitorCommand(TEXT("fa.NextVisitor"),
		TEXT("Says yes to every order and skips ahead until somebody is at the door. If somebody already is, says who. With a name, only that customer's orders: fa.NextVisitor Kai"), &NextVisitor);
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
