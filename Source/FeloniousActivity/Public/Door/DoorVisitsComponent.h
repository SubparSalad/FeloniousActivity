// What the front door does about customers: it follows the orders, puts a body in the hallway for whoever is on their
// way, plays their knock, says hello when it opens, and passes the bag out and the cash in.
//
// The selling model decides who comes, when they give up and what they pay; Hallway/DoorLine.h decides who stands
// where. Nothing here is saved: after loading, the orders say who is outside.
// The rules are in docs/guides/build-weeks/weeks-14-18.md, "Visitors".

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Economy/EconomyModel.h"
#include "Hallway/DoorLine.h"
#include "Phone/PhoneComponent.h"
#include "Phone/PhoneUserComponent.h"
#include "Story/LinePicker.h"
#include "DoorVisitsComponent.generated.h"

class ABaggie;
class APeepholeDoor;
class AVisitor;
class UCurveFloat;
class UDataTable;
class UEconomyComponent;
class UHaggleComponent;
class USoundBase;
class UStaticMesh;
enum class EEconomyOfferResult : uint8;

/** What a customer looks and sounds like outside. */
USTRUCT(BlueprintType)
struct FVisitorLook
{
	GENERATED_BODY()

	/** The row in DT_HallPeople and DT_Customers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	FName Person;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	TObjectPtr<UStaticMesh> Body;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	TObjectPtr<UStaticMesh> Head;

	/** Where the head and the giving hand are on the body, in the model's own cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	FVector HeadAt = FVector(0.f, 0.f, 148.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	FVector HandAt = FVector(0.f, 20.f, 100.f);

	/** Their knock. One of these, never the same twice in a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	TArray<TObjectPtr<USoundBase>> Knocks;

	/** How the shut door shakes with it, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitor")
	TObjectPtr<UCurveFloat> Shake;
};

/** A line said out loud at the door, as it is sent to every player. */
USTRUCT()
struct FDoorLineView
{
	GENERATED_BODY()

	UPROPERTY()
	FPhoneTextView Words;

	/** The row is in DT_StoryScenes and not in DT_Barks. */
	UPROPERTY()
	bool bScene = false;
};

UCLASS(ClassGroup = (FeloniousActivity))
class FELONIOUSACTIVITY_API UDoorVisitsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDoorVisitsComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** The hallway's people. Set by the level. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitors")
	TArray<FVisitorLook> Looks;

	/** DT_HallPeople: how fast they walk and how often they knock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitors")
	TObjectPtr<UDataTable> People;

	/** DT_StoryScenes: what they say when you open to them on their first visit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitors")
	TObjectPtr<UDataTable> Scenes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visitors")
	TObjectPtr<UStaticMesh> Cash;

	APeepholeDoor* GetDoor() const;
	const FVisitorLook* FindLook(FName Person) const;
	FText NameOf(FName Person) const;

	/** The gap at hand height. */
	FVector GetHandover() const;

	/**
	 * Offers this bag to a visitor. On a sale the bag is gone and the cash is in the jar, saved together. Otherwise
	 * the bag stays with whoever holds it, who is asked to choose if the visitor offers less. Server only.
	 */
	void HandBag(AVisitor& To, ABaggie& Bag);

	/** Whoever stands at the door now, or null. Server only. */
	AVisitor* GetAtDoor() const;
	/** Everybody in the hallway. Server only. */
	const TMap<int32, TObjectPtr<AVisitor>>& GetVisitors() const { return Visitors; }

	/** How many knocks this PC has played, and the last line it showed: for the tests and fa.Look. */
	int32 GetKnocksHeard() const { return KnocksHeard; }
	FName GetLastLine() const { return LastLine; }

	/** One line for each person, for fa.Look. */
	void Describe(TArray<FString>& Lines) const;

private:
	bool StartOnServer();
	void RunServer();
	void Heard(const EconomySim::FEvents& Events);
	void Handle(const EconomySim::FEvent& Event);
	void FollowOrders();
	void SeeWhoArrived();
	void WatchDoor();
	void Greet(int32 OrderId);
	void SayNext();

	/** Queues what the customer says for this moment. False when they have no words for it. */
	bool Say(const EconomySim::FEvent& Event, EconomySim::ELine Moment);
	bool SayFirstVisit(const EconomySim::FEvent& Event);
	const EconomySim::FOrder* FindOpenOrder(int32 OrderId) const;
	FTransform PostOf(const HallwaySim::FFigure& Figure) const;
	FName PersonOf(const HallwaySim::FFigure& Figure) const;
	float SecondsLeftToSay() const;
	FText WordsOf(const FDoorLineView& Said) const;
	void ShakeDoor(float DeltaTime);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastKnock(FName Person, uint8 Take);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastSay(const FDoorLineView& Said);

	/** Why nothing was sold, when the customer has no words for it. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastRefused(EEconomyOfferResult Why);

	UPROPERTY(Transient)
	FPhoneTables Tables;

	FTransform StairsSpot;
	FTransform DoorSpot;
	FTransform WaitSpot;
	mutable FVector Handover = FVector::ZeroVector;
	bool bHasSpots = false;

	// The server's own.
	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<AVisitor>> Visitors; // by order

	UPROPERTY(Transient)
	TObjectPtr<UEconomyComponent> Economy;

	/** Who chooses when a customer offers less, and what their answer does. */
	UPROPERTY(Transient)
	TObjectPtr<UHaggleComponent> Haggle;

	HallwaySim::FSetup Hallway;
	HallwaySim::FDoorLine Line;
	StorySim::FLineBook Book;
	EconomySim::FEvents Pending; // heard, and handled on the next tick: the selling model is in the middle of a change
	TArray<FDoorLineView> ToSay;
	double WalkCentimetres = 0.0;
	double NextLineAt = 0.0;  // in the world's seconds
	double NextOfferAt = 0.0;
	double HoldUntil = 0.0;   // until then nobody walks: the last thing said and the swap are still going on
	int32 SeenOrder = 0;      // whose visitor the door was opened to, and is still open to
	int32 LastTake = 0;
	bool bWasOpen = false;
	bool bFollowNow = true;
	bool bStarted = false;
	bool bBroken = false;     // the level or the tables are missing something, and the log has said so

	// Every PC's own.
	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> Shaking;
	float ShakeSeconds = 0.f;
	int32 KnocksHeard = 0;
	FName LastLine;
};
