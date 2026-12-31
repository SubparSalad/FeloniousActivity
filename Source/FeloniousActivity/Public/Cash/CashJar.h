// The cash jar on the shelf by the front door. On every player's PC, the cash inside stands as high as the money the
// server says there is. It only draws: nothing here can change the money.

#pragma once

#include "CoreMinimal.h"
#include "Economy/EconomyDataRows.h"
#include "Engine/StaticMeshActor.h"
#include "CashJar.generated.h"

class USoundBase;

UCLASS()
class FELONIOUSACTIVITY_API ACashJar : public AStaticMeshActor
{
	GENERATED_BODY()

public:
	ACashJar();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** The cash inside, SM_CashJar_Fill, with its pivot at the jar's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar")
	TObjectPtr<UStaticMesh> FillMesh;

	/** One of these, picked at random, when a sale's cash lands. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar")
	TArray<TObjectPtr<USoundBase>> CountSounds;

	/** This much cash makes the jar look full. It's how the jar is drawn, not what anything costs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Jar", meta = (ClampMin = "1"))
	float FullAtUSD = 500.f;

	/** The cash inside: hidden when there is none, and scaled on Z from 0 to 1. */
	UStaticMeshComponent* GetFill() const { return Fill; }

private:
	UFUNCTION()
	void Draw(const FEconomyView& View);

	UFUNCTION()
	void Heard(const FEconomyEvent& Event);

	UPROPERTY(VisibleAnywhere, Category = "Jar")
	TObjectPtr<UStaticMeshComponent> Fill;

	/** The money the jar is drawn with, or -1 before the first. */
	int64 ShownCents = -1;
};
