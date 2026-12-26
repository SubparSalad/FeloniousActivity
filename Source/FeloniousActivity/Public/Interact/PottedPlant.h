// The closet's pot: fill it with soil, sow a seed, water it, and watch it grow. The growing itself is
// FeloniousSim's UPlantGrowthComponent; this draws the pot and the plant and passes on what the player does.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Growing/PlantDataRows.h"
#include "Interact/FeloniousUsable.h"
#include "PottedPlant.generated.h"

class ALightToggle;
class UPlantGrowthComponent;
class USoundBase;

/** The plant's meshes for one stage: as it should be, and drooping for water. */
USTRUCT(BlueprintType)
struct FPlantStageMeshes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> Well;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> Thirsty;

	/** The smallest and biggest share of the mesh's own size it is drawn at, so it grows between stages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	float MinScale = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	float MaxScale = 1.f;
};

UCLASS()
class FELONIOUSACTIVITY_API APottedPlant : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	APottedPlant();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void Use(const FVector& HitAt) override;

	bool HasSoil() const { return bSoil; }
	UPlantGrowthComponent* GetGrowth() const { return Growth; }
	UStaticMeshComponent* GetPlantMesh() const { return PlantMesh; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> EmptyPot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> FilledPot;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes Seedling;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes Vegetative;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes Flowering;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes Ripe;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> DeadPlant;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<USoundBase> PourSound;

	/** The lamp over this pot, and its row in DT_Equipment. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<ALightToggle> Lamp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant", meta = (RowType = "/Script/FeloniousSim.EquipmentRow"))
	FDataTableRowHandle LampRow;

	/** How high the soil is above the foot of the pot, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	float SoilHeightCm = 19.f;

	/** One watering, as a share of what the pot holds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	float PourShare = 0.25f;

private:
	UFUNCTION()
	void Draw(const FPlantLook& Look);

	UFUNCTION()
	void OnRep_Soil();

	void TellPlantAboutLamp();

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UPlantGrowthComponent> Growth;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UStaticMeshComponent> PlantMesh;

	UPROPERTY(ReplicatedUsing = OnRep_Soil)
	bool bSoil = false;
};
