#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "SeedBox.generated.h"

/** Plumber's box of seeds in the closet. E picks which of its two strains the pot sows next. */
UCLASS()
class FELONIOUSACTIVITY_API ASeedBox : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	ASeedBox();

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual void Use(const FVector& HitAt) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Whether the big strain is picked. */
	bool IsTall() const { return bTall; }
	/** The picked strain's row in DT_PlantStrains. */
	const FDataTableRowHandle& Picked() const { return bTall ? TallSeed : QuickSeed; }
	/** What the player calls a strain. */
	static FText NameOf(const FDataTableRowHandle& Seed);

	/** The quick little one: Northern Lights. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant", meta = (RowType = "/Script/FeloniousSim.PlantStrainRow"))
	FDataTableRowHandle QuickSeed;

	/** The big slow one: Maui Wowie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Plant", meta = (RowType = "/Script/FeloniousSim.PlantStrainRow"))
	FDataTableRowHandle TallSeed;

private:
	UFUNCTION()
	void OnRep_Tall();

	UPROPERTY(ReplicatedUsing = OnRep_Tall)
	bool bTall = false;
};
