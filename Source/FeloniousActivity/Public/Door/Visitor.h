// Somebody in the hallway: a customer at your door, waiting behind another one, or on the way to or from the stairs.
// The door's visits component (Door/DoorVisitsComponent.h) makes one for each and sends it where it stands.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interact/FeloniousUsable.h"
#include "Visitor.generated.h"

class UBoxComponent;
class UDoorVisitsComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** A walk in a straight line. Every PC works out from this where they are now, so nothing is sent while they walk. */
USTRUCT()
struct FVisitorWalk
{
	GENERATED_BODY()

	UPROPERTY()
	FVector From = FVector::ZeroVector;

	UPROPERTY()
	FVector To = FVector::ZeroVector;

	/** The way they turn once they are there. */
	UPROPERTY()
	float FaceYaw = 0.f;

	/** In the server's seconds. */
	UPROPERTY()
	double StartedAt = 0.0;

	UPROPERTY()
	float CmPerSecond = 0.f;
};

UCLASS()
class FELONIOUSACTIVITY_API AVisitor : public AActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	AVisitor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	/** Who it is, and for which order. Server only, once, before it is shown. */
	void Become(UDoorVisitsComponent* InVisits, FName InPerson, int32 InOrder);

	/** Starts a walk from where they are now. Speed 0 puts them there at once. Server only. */
	void WalkTo(const FTransform& Post, float CmPerSecond);

	bool HasArrived() const;
	FVector GetGoal() const { return Walk.To; }

	/** Whether a bag can be handed to them through the gap. Server only. */
	void SetTrading(bool bInTrading);
	bool IsTrading() const { return bTrading; }

	FName GetPerson() const { return Person; }
	int32 GetOrder() const { return Order; }

	/** On every PC: the cash comes in through the gap and the bag goes out. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSwap(UStaticMesh* Bag);

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual FText UsePromptFor(const APawn* User, const FVector& HitAt) const override;
	virtual void UseBy(APawn* User, const FVector& HitAt) override;

private:
	UFUNCTION()
	void OnRep_Who();

	UFUNCTION()
	void OnRep_Trading();

	double ServerSeconds() const;
	FVector WhereNow() const;
	void MoveSwap();

	/** The gap by the door, where a look means them and not the door. */
	UPROPERTY(VisibleAnywhere, Category = "Visitor")
	TObjectPtr<UBoxComponent> Gap;

	UPROPERTY(VisibleAnywhere, Category = "Visitor")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Visitor")
	TObjectPtr<UStaticMeshComponent> Head;

	/** What is in their hand while the bag and the cash change hands. */
	UPROPERTY(VisibleAnywhere, Category = "Visitor")
	TObjectPtr<UStaticMeshComponent> Held;

	UPROPERTY(ReplicatedUsing = OnRep_Who)
	TObjectPtr<UDoorVisitsComponent> Visits;

	UPROPERTY(ReplicatedUsing = OnRep_Who)
	FName Person;

	UPROPERTY(Replicated)
	int32 Order = 0;

	UPROPERTY(Replicated)
	FVisitorWalk Walk;

	UPROPERTY(ReplicatedUsing = OnRep_Trading)
	bool bTrading = false;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> SwappedBag;

	double SwapStartedAt = -1.0; // in this PC's seconds; below 0 for no swap going on
};
