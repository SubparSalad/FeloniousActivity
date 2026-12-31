// The closet's pot: fill it with soil, sow a seed, water it, and watch it grow or suffer. The growing itself is
// FeloniousSim's UPlantGrowthComponent; this draws the pot and the plant and passes on what the player does.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Growing/PlantDataRows.h"
#include "Interact/FeloniousUsable.h"
#include "PottedPlant.generated.h"

struct FEquipmentRow;
class ALightToggle;
class ASeedBox;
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

	/** The tag of the can that waters this pot, which is in a level of its own. Set, watering needs it in hand; empty, the key waters on its own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FName WateringCanTag;

	virtual FText UsePromptFor(const APawn* User, const FVector& HitAt) const override;
	virtual void UseBy(APawn* User, const FVector& HitAt) override;
	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void Use(const FVector& HitAt) override;

	bool HasSoil() const { return bSoil; }
	UPlantGrowthComponent* GetGrowth() const { return Growth; }
	UStaticMeshComponent* GetPlantMesh() const { return PlantMesh; }
	UStaticMeshComponent* GetStream() const { return Stream; }
	UStaticMeshComponent* GetPuddle() const { return Puddle; }
	/** Whether E here cuts the plant: it is ripe and the tray is free. One still flowering is cut from the tray. */
	bool CanCutNow() const;
	/** Whether the key would water the pot now. */
	bool WouldWater() const;
	/** Whether this player has what watering needs. */
	bool HasCan(const APawn* User) const;
	/** Whether the top is getting close enough to the lamp to burn, and the chain has room to take it higher. */
	bool CanRaiseLamp() const;
	/** Whether what was last sown is the big strain, which is drawn tall and thin-leaved. */
	bool IsTall() const { return bTall; }
	/** Notches the lamp hangs above where the level hung it. Negative is lower. */
	int32 GetLampRaises() const { return LampRaises; }

	/** The pot this thing belongs to: the pot itself, its lamp, or what the lamp hangs from. Null for anything else. */
	static APottedPlant* WithLampPart(const AActor* Thing);
	/** Whether a point is on the pot, its lamp or the hanger, or on the way the lamp travels between them. */
	bool IsLampPartAt(const FVector& Point) const;
	/** Whether the lamp hangs from something and its row gives it notches to move by. */
	bool CanMoveLamp() const;
	/** Raises the lamp by whole notches, or lowers it when negative, within its row's limits. Server only. */
	void MoveLamp(int32 Notches);
	/** From the soil to the lamp. */
	float GetLampHeightCm() const;
	/** The line on screen that says how high the lamp hangs, or empty when it can't be moved. */
	FText LampLine() const;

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

	/** Says which seed to sow. Without it the pot sows the strain its Growth is set to. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<ASeedBox> Seeds;

	/** What the lamp hangs from, stretched down from the ceiling. With it, the pot can raise the lamp. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<AActor> Hanger;

	/** The big strain's models. A seedling looks the same as any. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes TallVegetative;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes TallFlowering;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	FPlantStageMeshes TallRipe;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	TObjectPtr<UStaticMesh> TallOverripe;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant", meta = (RowType = "/Script/FeloniousSim.EquipmentRow"))
	FDataTableRowHandle LampRow;

	/** How high the soil is above the foot of the pot, in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant")
	float SoilHeightCm = 19.f;

	/** How short of light a plant may have been, 0 to 1, before it looks thin. The starter lamp at its best height gives about 0.5. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant", meta = (ClampMin = "0", ClampMax = "1"))
	float StretchShowsFrom = 0.5f;

	/** How wide the most stretched plant is drawn, as a share of its usual width. Its height is the plant's own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant", meta = (ClampMin = "0.1", ClampMax = "1"))
	float StretchedWidth = 0.55f;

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

	/** Puts the pot back as a loaded plant needs it: soil, lamp height and switch. Server only. */
	void PickUpWhereItWas();
	/** Sows the seed the box has picked, with the lamp back low and switched on. Server only. */
	void Sow();
	/** A strain that waits for long nights gets its lamp on a plug timer: 12 hours on, 12 off. Server only. */
	void OnHour();
	const FEquipmentRow* LampNumbers() const;
	/** Works out the notches for a height above the soil and hangs the lamp there. Server only. */
	void HangLampAt(float HeightCm);
	/** Hangs the lamp as high or low as it has been moved. Runs on every machine. */
	UFUNCTION()
	void HangLamp();
	UFUNCTION()
	void OnRep_Tall();

	UPROPERTY(ReplicatedUsing = OnRep_Tall)
	bool bTall = false;

	/** In notches from where the level hung the lamp. Below 0 it hangs lower. */
	UPROPERTY(ReplicatedUsing = HangLamp)
	int32 LampRaises = 0;

	// What this PC has shown already, so that a sound plays once for a change and not again when it's drawn again.
	int32 RaisesHeard = 0;
	bool bSeedShown = false;

	/** Where the level hung the lamp, read before it is first moved. */
	TOptional<float> LampHungZ;

	/** When the plant was last cut, so a second press of E doesn't sow the next seed unasked. Server only. */
	double CutAt = -10.0;

	UPROPERTY(ReplicatedUsing = OnRep_Soil)
	bool bSoil = false;
};
