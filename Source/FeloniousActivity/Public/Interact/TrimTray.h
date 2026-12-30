#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "TrimTray.generated.h"

class APottedPlant;
class UInstancedStaticMeshComponent;
class UProductBatchComponent;

/**
 * The tray on the table. A cut plant lies on it, E trims it a snip at a time, and the trimmed buds stay here with their
 * weight, drying, for the scale to take.
 */
UCLASS()
class FELONIOUSACTIVITY_API ATrimTray : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	/** How many presses of E trim one plant. */
	static constexpr int32 Snips = 5;

	ATrimTray();

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void Use(const FVector& HitAt) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Whether a plant can be hung or laid here now. Works for every player. */
	bool CanTake() const;
	/** Cuts the plant in this pot onto the tray. Refused while the tray is full or the plant has no buds. Server only. */
	bool TakeCut(APottedPlant& From);

	UProductBatchComponent* GetBatch() const { return Batch; }
	int32 GetSnipsLeft() const { return SnipsLeft; }
	UStaticMeshComponent* GetBranch() const { return Branch; }
	UInstancedStaticMeshComponent* GetBuds() const { return Buds; }

	/** The pot a plant can be cut from early, by using the empty tray. A ripe one is cut at the pot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<APottedPlant> Pot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> TrimPileMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> BudMesh;

private:
	/** Draws what is on the tray. Looks again twice a second, so the order replication arrives in doesn't matter. */
	UFUNCTION()
	void Draw();

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UProductBatchComponent> Batch;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UStaticMeshComponent> Branch;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UStaticMeshComponent> Leaves;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UInstancedStaticMeshComponent> Buds;

	/** The plant as it stood when it was cut. */
	UPROPERTY(ReplicatedUsing = Draw)
	TObjectPtr<UStaticMesh> CutMesh;

	UPROPERTY(ReplicatedUsing = Draw)
	int32 SnipsLeft = 0;

	/** How many buds the harvest shows as, from what it weighed when cut. */
	UPROPERTY(ReplicatedUsing = Draw)
	int32 BudCount = 0;
};
