#pragma once

#include "CoreMinimal.h"
#include "Interact/Holdable.h"
#include "Saving/ProductSaveSections.h"
#include "Baggie.generated.h"

class UStaticMesh;
class UTextRenderComponent;
class UWeighingComponent;

/** What anybody can read on a sealed bag. Never what it really weighs: the customer finds that out. */
USTRUCT()
struct FBagLabel
{
	GENERATED_BODY()

	UPROPERTY()
	FText Product;

	/** Such as "an eighth". */
	UPROPERTY()
	FText Size;

	UPROPERTY()
	TObjectPtr<UStaticMesh> Mesh;
};

/** A sealed bag, made by the scale. It can be picked up and carried. */
UCLASS()
class FELONIOUSACTIVITY_API ABaggie : public AHoldable
{
	GENERATED_BODY()

public:
	ABaggie();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server only. InBagId is the scale's number for it, which is how its true weight is found. */
	void Fill(UWeighingComponent* InScale, int32 InBagId, const FBagLabel& InLabel);

	/** What is really in it: its buds, true weight, verdict and quality. Null on every PC but the server's. */
	const SaveSim::FBagSave* GetContents() const;

	/** Whether Hand Over would work right now, for a customer who still has to make up their mind. Server only. */
	bool CanHandOver() const;

	/**
	 * The bag leaves the room, off a table or out of a hand, and out of the save. Says what was in it. False, and it
	 * stays, when it couldn't be saved. Open an FSaveActionScope around this and the sale. Server only.
	 */
	bool HandOver(SaveSim::FBagSave& OutContents);

	int32 GetBagId() const { return BagId; }
	const FBagLabel& GetLabel() const { return Label; }

private:
	UFUNCTION()
	void OnRep_Label();

	UPROPERTY(VisibleAnywhere, Category = "Bag")
	TObjectPtr<UTextRenderComponent> Writing;

	UPROPERTY(ReplicatedUsing = OnRep_Label)
	FBagLabel Label;

	int32 BagId = 0;

	/** The scale that made it, and keeps what is in it. Server only. */
	TWeakObjectPtr<UWeighingComponent> Scale;
};
