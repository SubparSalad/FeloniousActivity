#include "Door/DoorVisitsComponent.h"

#include "Audio/RoomSoundsComponent.h"
#include "Audio/VoiceLineSubsystem.h"
#include "../Phone/PhoneWords.h"
#include "Core/GameRulesRow.h"
#include "Curves/CurveFloat.h"
#include "Debug/DebugRoom.h"
#include "Door/Visitor.h"
#include "Economy/EconomyComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameStateBase.h"
#include "Haggle/HaggleComponent.h"
#include "Hallway/HallwayDataRows.h"
#include "Hallway/HallwayEconomy.h"
#include "Interact/PeepholeDoor.h"
#include "Phone/PhoneFeed.h"
#include "Products/Baggie.h"
#include "Saving/SaveGameSubsystem.h"
#include "Story/BarkBook.h"
#include "Story/StoryRows.h"
#include "UI/Captions.h"

DEFINE_LOG_CATEGORY_STATIC(LogDoorVisits, Log, All);

namespace
{
	constexpr float NextBehindCm = 60.f;     // each further one in line stands this much closer to the stairs
	constexpr float PauseBetweenLines = 0.3f;
	constexpr float SwapSeconds = 1.f;       // the cash in and the bag out
	constexpr float LongestHold = 8.f;       // nobody stands longer than this over their last words
	constexpr float SecondsBetweenOffers = 1.f;
	constexpr float ShakeDegrees = 0.8f;
	constexpr int32 MostSceneLines = 12;     // a scene whose rows point in a circle still ends

	std::string Plain(FName Name)
	{
		return std::string(TCHAR_TO_UTF8(*Name.ToString()));
	}

	FName NameFrom(const std::string& Text)
	{
		return Text.empty() ? FName() : FName(UTF8_TO_TCHAR(Text.c_str()));
	}

	UDataTable* RoomTable(const TCHAR* Name)
	{
		return LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("/Game/FeloniousActivity/Data/%s.%s"), Name, Name));
	}

	bool FindSpot(const UWorld& World, FName Name, FTransform& Out)
	{
		for (TActorIterator<AActor> Each(&World); Each; ++Each)
		{
			if (Each->ActorHasTag(Name))
			{
				Out = Each->GetActorTransform();
				return true;
			}
		}
		UE_LOG(LogDoorVisits, Error, TEXT("There is no %s in the level, so nobody comes to the door."), *Name.ToString());
		return false;
	}

	// Still something to do at the door.
	bool IsHere(const EconomySim::FOrder* Order)
	{
		return Order && (Order->Status == EconomySim::EOrderStatus::AtDoor || Order->Status == EconomySim::EOrderStatus::Haggling);
	}
}

UDoorVisitsComponent::UDoorVisitsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

APeepholeDoor* UDoorVisitsComponent::GetDoor() const
{
	return Cast<APeepholeDoor>(GetOwner());
}

const FVisitorLook* UDoorVisitsComponent::FindLook(FName Person) const
{
	return Looks.FindByPredicate([Person](const FVisitorLook& Each) { return Each.Person == Person; });
}

FText UDoorVisitsComponent::NameOf(FName Person) const
{
	const FStoryCharacterRow* Row = Tables.People ? Tables.People->FindRow<FStoryCharacterRow>(Person, TEXT("DoorVisits"), false) : nullptr;
	return Row && !Row->DisplayName.IsEmpty() ? Row->DisplayName : FText::FromName(Person);
}

// Looked up when first asked: a guest who joins may be sent a visitor before their own game has begun play.
FVector UDoorVisitsComponent::GetHandover() const
{
	FTransform Gap;
	if (Handover.IsZero() && FindSpot(*GetWorld(), TEXT("Spot_Handover"), Gap))
	{
		Handover = Gap.GetLocation();
	}
	return Handover;
}

void UDoorVisitsComponent::BeginPlay()
{
	Super::BeginPlay();
	Tables.Lines = RoomTable(TEXT("DT_Barks"));
	Tables.Sizes = RoomTable(TEXT("DT_PackageSizes"));
	Tables.People = RoomTable(TEXT("DT_Characters"));
	Tables.Rules = RoomTable(TEXT("DT_GameRules"));

	const UWorld& World = *GetWorld();
	bHasSpots = FindSpot(World, TEXT("Spot_VisitorArrive"), StairsSpot) && FindSpot(World, TEXT("Spot_Visitor"), DoorSpot)
		&& FindSpot(World, TEXT("Spot_VisitorWait"), WaitSpot) && !GetHandover().IsZero();
	WalkCentimetres = FVector::Dist(StairsSpot.GetLocation(), DoorSpot.GetLocation());
	if (GetOwner()->HasAuthority())
	{
		Haggle = NewObject<UHaggleComponent>(GetOwner());
		Haggle->RegisterComponent();
	}
}

void UDoorVisitsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	ShakeDoor(DeltaTime);
	if (GetOwner()->HasAuthority() && StartOnServer())
	{
		RunServer();
	}
}

// The selling model reads its tables and the save in its own Begin Play, which may come after the door's.
bool UDoorVisitsComponent::StartOnServer()
{
	if (bStarted || bBroken)
	{
		return bStarted;
	}
	const AGameStateBase* State = GetWorld()->GetGameState();
	Economy = State ? State->FindComponentByClass<UEconomyComponent>() : nullptr;
	if (!Economy || !Economy->HasBegunPlay())
	{
		return false;
	}
	const FGameRulesRow* Rules = Economy->GameRules.GetRow<FGameRulesRow>(TEXT("DoorVisits"));
	TArray<FString> Problems;
	bBroken = !bHasSpots || !Rules || !Tables.Lines || Economy->GetSetup().Customers.empty()
		|| !BuildHallwayData(People, nullptr, nullptr, nullptr, 1, {}, static_cast<int32>(Rules->StartDayOfWeek), Rules->RealMinutesPerGameDay, Hallway, Problems);
	for (const FString& Problem : Problems)
	{
		UE_LOG(LogDoorVisits, Error, TEXT("%s"), *Problem);
	}
	if (bBroken)
	{
		UE_LOG(LogDoorVisits, Error, TEXT("The front door is missing its spots, its tables or its customers, so nobody comes to it."));
		return false;
	}
	Book = MakeBarkBook(*Tables.Lines, *Rules);
	Economy->OnModelEvents.AddUObject(this, &UDoorVisitsComponent::Heard);
	bWasOpen = GetDoor()->IsOpen();
	bStarted = true;
	return true;
}

// Inside the selling model's own change and its save action, so it is only written down here.
void UDoorVisitsComponent::Heard(const EconomySim::FEvents& Events)
{
	Pending.insert(Pending.end(), Events.begin(), Events.end());
	bFollowNow = true;
}

void UDoorVisitsComponent::RunServer()
{
	const EconomySim::FEvents Events = MoveTemp(Pending);
	Pending.clear();
	for (const EconomySim::FEvent& Event : Events)
	{
		Handle(Event);
	}
	if (bFollowNow && GetWorld()->GetTimeSeconds() >= HoldUntil)
	{
		bFollowNow = false;
		FollowOrders();
	}
	SeeWhoArrived();
	WatchDoor();
	SayNext();
}

void UDoorVisitsComponent::Handle(const EconomySim::FEvent& Event)
{
	using EconomySim::EEventType;
	using EconomySim::ELine;
	if (Event.bAway || Event.bByText)
	{
		return;
	}
	switch (Event.Type)
	{
	case EEventType::HaggleStarted:
	case EEventType::WalkedAway:
		ToSay.Reset(); // what they were still going to say is about before
		Say(Event, Event.Line);
		break;
	case EEventType::SaleCompleted:
		ToSay.Reset(); // a haggle line still waiting is about a price that is settled
		Say(Event, Event.Line);
		// What they see at once. What they only find out at home is a text.
		if (Event.BagLine != ELine::None && !Event.bFoundAtHome)
		{
			Say(Event, Event.BagLine);
		}
		break;
	case EEventType::VisitorLeft:
		ToSay.Reset();
		break;
	default:
		return;
	}
	const float Swap = Event.Type == EEventType::SaleCompleted ? SwapSeconds : 0.f;
	HoldUntil = GetWorld()->GetTimeSeconds() + FMath::Min(LongestHold, FMath::Max(Swap, SecondsLeftToSay()));
}

void UDoorVisitsComponent::FollowOrders()
{
	const EconomySim::FEconomy& Selling = Economy->GetModel();
	HallwaySim::Follow(Line, Hallway,
		HallwaySim::CallersFromOrders(Hallway, Selling, Economy->GetSetup(), HallwaySim::LongestWalk(Hallway, WalkCentimetres)),
		Selling.Minute, WalkCentimetres);

	TSet<int32> InLine;
	for (const HallwaySim::FFigure& Figure : Line.Figures)
	{
		InLine.Add(Figure.Order);
		const FTransform Post = PostOf(Figure);
		TObjectPtr<AVisitor>& Visitor = Visitors.FindOrAdd(Figure.Order);
		if (!Visitor)
		{
			const FName Person = PersonOf(Figure);
			if (!FindLook(Person))
			{
				UE_LOG(LogDoorVisits, Error, TEXT("%s has no look on the front door, so nobody sees them."), *Person.ToString());
			}
			Visitor = GetWorld()->SpawnActor<AVisitor>(AVisitor::StaticClass(), StairsSpot);
			Visitor->Become(this, Person, Figure.Order);
			Visitor->WalkTo(Figure.bThere ? Post : StairsSpot, 0.f);
		}
		if (!Visitor->GetGoal().Equals(Post.GetLocation(), 0.1))
		{
			const bool bKnown = Figure.Person >= 0;
			Visitor->WalkTo(Post, bKnown ? Hallway.People[static_cast<size_t>(Figure.Person)].WalkCmPerSec : 130.f);
		}
	}
	for (auto Each = Visitors.CreateIterator(); Each; ++Each)
	{
		if (!InLine.Contains(Each->Key))
		{
			if (Each->Value)
			{
				Each->Value->Destroy();
			}
			Each.RemoveCurrent();
		}
	}
}

FTransform UDoorVisitsComponent::PostOf(const HallwaySim::FFigure& Figure) const
{
	switch (Figure.Post)
	{
	case HallwaySim::EPost::Door:
		return DoorSpot;
	case HallwaySim::EPost::Behind:
	{
		FTransform Post = WaitSpot;
		const FVector ToStairs = (StairsSpot.GetLocation() - DoorSpot.GetLocation()).GetSafeNormal2D();
		Post.AddToTranslation(ToStairs * NextBehindCm * Figure.Behind);
		return Post;
	}
	default:
		return StairsSpot;
	}
}

FName UDoorVisitsComponent::PersonOf(const HallwaySim::FFigure& Figure) const
{
	return Figure.Person >= 0 ? NameFrom(Hallway.People[static_cast<size_t>(Figure.Person)].Name) : FName();
}

void UDoorVisitsComponent::SeeWhoArrived()
{
	TArray<int32> There;
	for (const HallwaySim::FFigure& Figure : Line.Figures)
	{
		const TObjectPtr<AVisitor>* Visitor = Visitors.Find(Figure.Order);
		if (!Figure.bThere && Visitor && *Visitor && (*Visitor)->HasArrived())
		{
			There.Add(Figure.Order);
		}
	}
	for (const int32 OrderId : There)
	{
		HallwaySim::Reached(Line, OrderId);
		bFollowNow = true; // whoever left is taken away
	}
}

const EconomySim::FOrder* UDoorVisitsComponent::FindOpenOrder(int32 OrderId) const
{
	const EconomySim::FOrder* Order = OrderId != 0 ? EconomySim::FindOrder(Economy->GetModel(), OrderId) : nullptr;
	return IsHere(Order) ? Order : nullptr;
}

AVisitor* UDoorVisitsComponent::GetAtDoor() const
{
	const HallwaySim::FFigure* Figure = HallwaySim::AtDoor(Line);
	const TObjectPtr<AVisitor>* Visitor = Figure ? Visitors.Find(Figure->Order) : nullptr;
	return Visitor ? Visitor->Get() : nullptr;
}

void UDoorVisitsComponent::WatchDoor()
{
	const bool bOpen = GetDoor()->IsOpen();
	if (bWasOpen && !bOpen && FindOpenOrder(SeenOrder))
	{
		Economy->SendAway(SeenOrder); // shut in their face
	}
	bWasOpen = bOpen;
	if (!bOpen)
	{
		SeenOrder = 0;
	}

	const HallwaySim::FFigure* Figure = HallwaySim::AtDoor(Line);
	const int32 OrderId = Figure ? Figure->Order : 0;
	const bool bHere = FindOpenOrder(OrderId) != nullptr;
	if (bHere && bOpen && SeenOrder != OrderId)
	{
		SeenOrder = OrderId;
		// Greeted whatever this says: false means the door was opened to them before the game was last closed.
		Economy->AnswerDoor(OrderId);
		Greet(OrderId);
	}
	for (const TPair<int32, TObjectPtr<AVisitor>>& Each : Visitors)
	{
		if (Each.Value)
		{
			Each.Value->SetTrading(bHere && bOpen && Each.Key == OrderId);
		}
	}
	if (bHere && HallwaySim::KnocksNow(Line, Hallway, Economy->GetModel().Minute, bOpen))
	{
		const FName Person = GetAtDoor() ? GetAtDoor()->GetPerson() : FName();
		MulticastKnock(Person, static_cast<uint8>(LastTake++ % 2));
	}
}

void UDoorVisitsComponent::Greet(int32 OrderId)
{
	for (const EconomySim::FEvent& Knock : EconomySim::VisitorsAtDoor(Economy->GetModel(), Economy->GetSetup()))
	{
		if (Knock.OrderId == OrderId && !(Knock.bFirstVisit && SayFirstVisit(Knock)))
		{
			Say(Knock, Knock.Line);
		}
	}
}

bool UDoorVisitsComponent::SayFirstVisit(const EconomySim::FEvent& Event)
{
	const std::string& Name = Economy->GetSetup().Customers[static_cast<size_t>(Event.Customer)].Name;
	FString Row = FString::Printf(TEXT("%s_FirstDoor_01"), UTF8_TO_TCHAR(Name.c_str()));
	int32 Said = 0;
	while (Scenes && !Row.IsEmpty() && Said < MostSceneLines)
	{
		const FStorySceneRow* Scene = Scenes->FindRow<FStorySceneRow>(FName(*Row), TEXT("DoorVisits"), false);
		if (!Scene)
		{
			break;
		}
		FDoorLineView& Next = ToSay.AddDefaulted_GetRef();
		Next.Words.Thread = Scene->Speaker;
		Next.Words.Row = FName(*Row);
		Next.bScene = true;
		Row = Scene->Next;
		++Said;
	}
	return Said > 0;
}

bool UDoorVisitsComponent::Say(const EconomySim::FEvent& Event, EconomySim::ELine Moment)
{
	if (Moment == EconomySim::ELine::None)
	{
		return false;
	}
	const UPhoneComponent* Phone = UPhoneComponent::Get(this);
	const PhoneSim::FFeed Feed{ Economy->GetModel(), Economy->GetSetup(), Book, Phone ? Phone->ProductName() : std::string(), 0,
		[] { return FMath::Min(static_cast<double>(FMath::FRand()), 0.999999); } };
	StorySim::FSaid Said = PhoneSim::SayAtDoor(Event, Moment, Feed);
	if (Said.Row.empty())
	{
		return false;
	}
	PhoneSim::FText Text;
	Text.Thread = Economy->GetSetup().Customers[static_cast<size_t>(Event.Customer)].Name;
	Text.Minute = Event.Minute;
	Text.Row = MoveTemp(Said.Row);
	Text.Values = MoveTemp(Said.Values);
	ToSay.AddDefaulted_GetRef().Words = ViewOfText(Text);
	return true;
}

FText UDoorVisitsComponent::WordsOf(const FDoorLineView& View) const
{
	if (!View.bScene)
	{
		return PhoneWords::Line(View.Words, Tables);
	}
	const FStorySceneRow* Row = Scenes ? Scenes->FindRow<FStorySceneRow>(View.Words.Row, TEXT("DoorVisits"), false) : nullptr;
	return Row ? Row->Line : FText::GetEmpty();
}

float UDoorVisitsComponent::SecondsLeftToSay() const
{
	float Seconds = static_cast<float>(FMath::Max(0.0, NextLineAt - GetWorld()->GetTimeSeconds()));
	for (const FDoorLineView& Each : ToSay)
	{
		Seconds += UCaptionSubsystem::SecondsFor(WordsOf(Each)) + PauseBetweenLines;
	}
	return Seconds;
}

// One after the other, so that nobody talks over themself.
void UDoorVisitsComponent::SayNext()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (ToSay.IsEmpty() || Now < NextLineAt)
	{
		return;
	}
	const FDoorLineView Next = ToSay[0];
	ToSay.RemoveAt(0);
	NextLineAt = Now + UCaptionSubsystem::SecondsFor(WordsOf(Next)) + PauseBetweenLines;
	MulticastSay(Next);
}

void UDoorVisitsComponent::HandBag(AVisitor& To, ABaggie& Bag)
{
	const int32 OrderId = To.GetOrder();
	const double Now = GetWorld()->GetTimeSeconds();
	const EconomySim::FOrder* Order = GetOwner()->HasAuthority() && bStarted ? FindOpenOrder(OrderId) : nullptr;
	// Somebody who haggles already waits for an answer, and not for another bag.
	if (!Order || !To.IsTrading() || Now < NextOfferAt)
	{
		return;
	}
	NextOfferAt = Now + SecondsBetweenOffers;
	if (Order->Status != EconomySim::EOrderStatus::AtDoor)
	{
		if (Order->Status == EconomySim::EOrderStatus::Haggling)
		{
			MulticastRefused(EEconomyOfferResult::AnswerFirst);
		}
		return;
	}
	// With one half of the sale in the save and the other not, the bag or the cash would be gone after loading.
	if (!Bag.CanHandOver() || (Economy->bSaveAndLoad && !Economy->IsSaving()))
	{
		MulticastRefused(EEconomyOfferResult::NotAtDoor);
		return;
	}
	UStaticMesh* const Mesh = Bag.GetLabel().Mesh;
	const FString Which = Bag.GetName();
	EEconomyOfferResult Result;
	{
		// The bag leaving and the cash arriving are saved as one.
		FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
		const CraftSim::FBag Contents = Bag.GetContents()->Bag;
		Result = Economy->OfferSealedBag(OrderId, Contents, false);
		if (Result == EEconomyOfferResult::Haggling)
		{
			Haggle->Begin(To, Bag); // the bag stays in the room until the player has answered
		}
		SaveSim::FBagSave Gone;
		if (Result == EEconomyOfferResult::Sold && !Bag.HandOver(Gone))
		{
			UE_LOG(LogDoorVisits, Error, TEXT("%s was sold for order %d, but it is still in the room."), *Which, OrderId);
		}
	}
	UE_LOG(LogDoorVisits, Log, TEXT("%s offered for order %d: %s"), *Which, OrderId, *UEnum::GetValueAsString(Result));
	switch (Result)
	{
	case EEconomyOfferResult::Sold:
		ToSay.Reset(); // the rest of their hello. What they say about the sale is queued on the next tick
		To.MulticastSwap(Mesh);
		break;
	case EEconomyOfferResult::Haggling:
	case EEconomyOfferResult::WalkedAway: // they say so themselves
		break;
	default:
		MulticastRefused(Result);
		break;
	}
}

void UDoorVisitsComponent::MulticastKnock_Implementation(FName Person, uint8 Take)
{
	++KnocksHeard;
	const FVisitorLook* Look = FindLook(Person);
	if (!Look || Look->Knocks.IsEmpty())
	{
		return;
	}
	RoomSounds::PlayWave(this, Look->Knocks[Take % Look->Knocks.Num()], GetHandover());
	Shaking = GetDoor()->IsOpen() ? nullptr : Look->Shake;
	ShakeSeconds = 0.f;
}

void UDoorVisitsComponent::ShakeDoor(float DeltaTime)
{
	if (!Shaking)
	{
		return;
	}
	APeepholeDoor& Door = *GetDoor();
	float First = 0.f;
	float Last = 0.f;
	Shaking->GetTimeRange(First, Last);
	ShakeSeconds += DeltaTime;
	// Opened in the middle of a knock, the door is already swinging and takes itself from there.
	const bool bOver = ShakeSeconds >= Last;
	if (!Door.IsOpen())
	{
		FRotator Turn = Door.GetActorRotation();
		Turn.Yaw = Door.ShutYaw + (bOver ? 0.f : ShakeDegrees * Shaking->GetFloatValue(ShakeSeconds));
		Door.SetActorRotation(Turn);
	}
	if (bOver || Door.IsOpen())
	{
		Shaking = nullptr;
	}
}

void UDoorVisitsComponent::MulticastSay_Implementation(const FDoorLineView& Said)
{
	LastLine = Said.Words.Row;
	if (UCaptionSubsystem* Captions = GetWorld()->GetSubsystem<UCaptionSubsystem>())
	{
		Captions->Show(NameOf(Said.Words.Thread), WordsOf(Said));
	}
	if (UVoiceLineSubsystem* Voice = GetWorld()->GetSubsystem<UVoiceLineSubsystem>())
	{
		Voice->PlayLine(Said.Words.Thread.ToString(), Said.Words.Row.ToString());
	}
}

void UDoorVisitsComponent::MulticastRefused_Implementation(EEconomyOfferResult Why)
{
	FText Words;
	switch (Why)
	{
	case EEconomyOfferResult::NotAtDoor:
		Words = NSLOCTEXT("Felonious", "CantSellNow", "This can't be sold right now, so the bag stays with you.");
		break;
	case EEconomyOfferResult::BagTooLight:
		Words = NSLOCTEXT("Felonious", "BagTooSmall", "That bag is smaller than what they ordered.");
		break;
	case EEconomyOfferResult::BagMoldy:
		Words = NSLOCTEXT("Felonious", "BagMoldy", "They won't take that. Something is wrong with the buds.");
		break;
	case EEconomyOfferResult::AnswerFirst:
		Words = NSLOCTEXT("Felonious", "AnswerFirst", "Somebody is still waiting for an answer.");
		break;
	default:
		return;
	}
	if (UCaptionSubsystem* Captions = GetWorld()->GetSubsystem<UCaptionSubsystem>())
	{
		Captions->Show(FText::GetEmpty(), Words);
	}
}

void UDoorVisitsComponent::Describe(TArray<FString>& Lines) const
{
	Lines.Add(FString::Printf(TEXT("Hallway: %d there, the door is %s, %d knocks heard, last line %s, %d to say"), static_cast<int32>(Line.Figures.size()),
		GetDoor()->IsOpen() ? TEXT("open") : TEXT("shut"), KnocksHeard, *LastLine.ToString(), ToSay.Num()));
	for (const HallwaySim::FFigure& Figure : Line.Figures)
	{
		static const TCHAR* const Posts[] = { TEXT("the door"), TEXT("the wait"), TEXT("the stairs") };
		Lines.Add(FString::Printf(TEXT("  %s, order %d: %s %s"), *PersonOf(Figure).ToString(), Figure.Order,
			Figure.bLeaving ? TEXT("leaving for") : Figure.bThere ? TEXT("stands at") : TEXT("walking to"), Posts[static_cast<int32>(Figure.Post)]));
	}
}

#if FA_WITH_DEBUG_ROOM
namespace
{
	void HallwayLines(UWorld& World, TArray<FString>& Lines)
	{
		for (TActorIterator<APeepholeDoor> Door(&World); Door; ++Door)
		{
			if (const UDoorVisitsComponent* Visits = Door->FindComponentByClass<UDoorVisitsComponent>())
			{
				Visits->Describe(Lines);
			}
		}
	}

	struct FHallwayReadout
	{
		FHallwayReadout() { FeloniousDebug::AddReadout(&HallwayLines); }
	} HallwayReadout;
}
#endif
