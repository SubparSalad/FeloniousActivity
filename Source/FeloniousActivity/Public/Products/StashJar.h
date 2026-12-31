#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Interact/Holdable.h"
#include "StashJar.generated.h"

class UProductBatchComponent;
class UTextRenderComponent;

/** The jar in the closet, with the first buds to sell. Carried to the table, the scale can weigh from it. */
UCLASS()
class FELONIOUSACTIVITY_API AStashJar : public AHoldable
{
	GENERATED_BODY()

public:
	/** What its buds go by in the save. They aren't sold under their strain's name. */
	static const FName Product;
	/** And on a label: Plumber's Choice. */
	static FText ProductName();

	AStashJar();

	virtual void Tick(float DeltaSeconds) override;

	UProductBatchComponent* GetBatch() const { return Batch; }

	/** The preset being played, a row of DT_GameRules: the grams the jar starts with, and their strain. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar", meta = (RowType = "/Script/FeloniousSim.GameRulesRow"))
	FDataTableRowHandle GameRules;

	/** DT_PlantStrains. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar")
	TObjectPtr<UDataTable> Strains;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar", meta = (RowType = "/Script/FeloniousSim.PlantRulesRow"))
	FDataTableRowHandle PlantRules;

	/** The lamp the buds were grown under, a row of DT_Equipment. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar", meta = (RowType = "/Script/FeloniousSim.EquipmentRow"))
	FDataTableRowHandle LampRow;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar")
	TObjectPtr<UStaticMesh> BudsMesh;

protected:
	virtual void BeginPlay() override;

private:
	/** The buds go down as they're taken out. Looks again a few times a second, as the tray does. */
	void Draw();

	UPROPERTY(VisibleAnywhere, Category = "Jar")
	TObjectPtr<UProductBatchComponent> Batch;

	UPROPERTY(VisibleAnywhere, Category = "Jar")
	TObjectPtr<UStaticMeshComponent> Buds;

	UPROPERTY(VisibleAnywhere, Category = "Jar")
	TObjectPtr<UTextRenderComponent> Writing;

	float FullGrams = 0.f;
};
