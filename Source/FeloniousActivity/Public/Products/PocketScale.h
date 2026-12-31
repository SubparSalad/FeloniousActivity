#pragma once

#include "CoreMinimal.h"
#include "Crafting/WeighingComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "PocketScale.generated.h"

class ABaggie;
class AFeloniousCharacter;
class UCameraComponent;
class UInstancedStaticMeshComponent;
class UProductBatchComponent;
class USoundBase;
class UTextRenderComponent;

/**
 * The pocket scale on the table. E moves the player's view close to it, where buds go on its pan and into bags
 * (UScaleUserComponent has the keys). One player at a time. The reading is on the scale itself, so both see the same one.
 */
UCLASS()
class FELONIOUSACTIVITY_API APocketScale : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	APocketScale();

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual FText WhyNot(const APawn* User, const FVector& HitAt) const override;
	virtual void UseBy(APawn* User, const FVector& HitAt) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UWeighingComponent* GetWeighing() const { return Weighing; }

	/** Who is weighing, or null. */
	AFeloniousCharacter* GetUser() const { return User; }

	/** The buds that can go on the pan: the trimmed ones on the tray, then every jar standing by the scale. Works for every player. */
	TArray<UProductBatchComponent*> FindBuds() const;

	/** What buds are called on a label: their strain, or the stash jar's own name. */
	FText NameOf(FName Product) const;

	/** What the screen says a jar or a tray has on a scale's pan, so it can be drawn with that much less in it. */
	static float GramsOnPan(const UProductBatchComponent& Buds);

	// Asked for by the player who is weighing. Server only.
	void Add(UProductBatchComponent* From, EScaleGrab Grab);
	void TakeBack(EScaleGrab Grab);
	/** Seals the pan's buds in a bag, and lays it right of the scale. */
	void Seal(FName Size, float SeenGrams);
	void Free();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scale")
	TObjectPtr<UStaticMesh> BudMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scale")
	TObjectPtr<UStaticMesh> BagMesh;

	/** DT_Customers, for the names beside the orders to fill. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scale")
	TObjectPtr<UDataTable> Customers;

	/** DT_PlantStrains, for the names on the labels. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scale")
	TObjectPtr<UDataTable> Strains;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scale")
	TArray<TObjectPtr<USoundBase>> TapSounds;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scale")
	TArray<TObjectPtr<USoundBase>> SealSounds;


protected:
	virtual void BeginPlay() override;

private:
	bool IsBeside(const AActor& Thing) const;
	void SetUser(AFeloniousCharacter* Now);
	void LayBag(int32 BagId);
	FVector FindBagSpot() const;
	void Draw(const FScaleView& Seen);
	void Play(const TArray<TObjectPtr<USoundBase>>& Sounds) const;
	void Beep();

	UFUNCTION()
	void HandleView(const FScaleView& Seen);

	UFUNCTION()
	void OnRep_User();

	UPROPERTY(VisibleAnywhere, Category = "Scale")
	TObjectPtr<UWeighingComponent> Weighing;

	UPROPERTY(VisibleAnywhere, Category = "Scale")
	TObjectPtr<UInstancedStaticMeshComponent> PanBuds;

	UPROPERTY(VisibleAnywhere, Category = "Scale")
	TObjectPtr<UTextRenderComponent> Readout;

	/** The close-up: the tray on the left, the scale in the middle, the bags on the right. */
	UPROPERTY(VisibleAnywhere, Category = "Scale")
	TObjectPtr<UCameraComponent> CloseUp;

	UPROPERTY(ReplicatedUsing = OnRep_User)
	TObjectPtr<AFeloniousCharacter> User;

	/** Who this screen last showed at the scale. */
	TWeakObjectPtr<AFeloniousCharacter> ShownUser;

	/** What was last drawn, to hear what changed. */
	FScaleView Shown;
	bool bDrawn = false;
	FTimerHandle BeepTimer;
};
