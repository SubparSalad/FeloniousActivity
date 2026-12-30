// The closet's pot: fill it with soil, sow a seed, water it, and watch it grow or suffer. The growing itself is
// FeloniousSim's UPlantGrowthComponent; this draws the pot and the plant and passes on what the player does.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Growing/PlantDataRows.h"
#include "Interact/FeloniousUsable.h"
#include "PottedPlant.generated.h"

class ALightToggle;
class ATrimTray;
class UPlantGrowthComponent;
class UMaterialInstanceDynamic;
class USoundBase;

/** The plant's meshes for one stage: as it should be, and how it looks when something is wrong. */
USTRUCT(BlueprintType)
struct FPlantStageMeshes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> Well;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> Thirsty;

	/** Pale yellow leaves: hungry or in poor health. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> Hungry;

	/** Brown curled tips: too close to the lamp, or too much food. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> Burnt;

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
	UStaticMeshComponent* GetStream() const { return Stream; }
	UStaticMeshComponent* GetPuddle() const { return Puddle; }
	/** Whether E here cuts the plant: it is ripe and the tray is free. One still flowering is cut from the tray. */
	bool CanCutNow() const;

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

	/** A ripe plant that was left too long. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> OverripePlant;

	/** A meter of water hanging from its pivot, shown while a pour runs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> StreamMesh;

	/** Shown at the pot's foot while the soil is soaked and water drains out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> PuddleMesh;

	/** Dry soil is pale and wet soil nearly black (docs/look/visual-style.md, "The soil"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FLinearColor DrySoil = FLinearColor(0.27f, 0.195f, 0.13f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FLinearColor WetSoil = FLinearColor(0.035f, 0.02f, 0.012f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<USoundBase> PourSound;

	/** The lamp over this pot, and its row in DT_Equipment. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<ALightToggle> Lamp;

	/** Where this pot's harvest goes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<ATrimTray> Tray;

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

	/** Every player sees and hears the pour. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPoured();

	void TellPlantAboutLamp();
	void DrawSoil(float WaterLevel);

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UPlantGrowthComponent> Growth;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UStaticMeshComponent> PlantMesh;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UStaticMeshComponent> Stream;

	UPROPERTY(VisibleAnywhere, Category = "Plant")
	TObjectPtr<UStaticMeshComponent> Puddle;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> SoilPaint;

	FTimerHandle PourEnds;

	/** When the plant was last cut, so a second press of E doesn't sow the next seed unasked. Server only. */
	double CutAt = -10.0;

	UPROPERTY(ReplicatedUsing = OnRep_Soil)
	bool bSoil = false;
};
