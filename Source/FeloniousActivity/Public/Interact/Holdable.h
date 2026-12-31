// Something the player can pick up, carry and put down, such as the watering can. The server says who holds it
// and where it rests; a player's own game shows its own pick-up and put-down before the server answers.

#pragma once

#include "CoreMinimal.h"
#include "Engine/StaticMeshActor.h"
#include "Interact/FeloniousUsable.h"
#include "Holdable.generated.h"

class AFeloniousCharacter;

USTRUCT()
struct FHoldState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AFeloniousCharacter> Holder = nullptr;

	/** Where it rests while nobody holds it. Unchanged while held, so it goes back there if its holder leaves the game. */
	UPROPERTY()
	FTransform At;

	/** Counts the server's changes, so a player's game can tell an old state from the answer to its own request. */
	UPROPERTY()
	int32 Change = 0;
};

UCLASS()
class FELONIOUSACTIVITY_API AHoldable : public AStaticMeshActor, public IFeloniousUsable
{
	GENERATED_BODY()

public:
	AHoldable();

	/** What the prompt calls it, after "the". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Holdable")
	FText Name;

	/**
	 * Where it sits on its holder, in cm from the middle of their body: forward, right, up.
	 * It is turned on them as it was placed in the room: what pointed along the room's X points ahead.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Holdable")
	FVector HandOffset = FVector(45.f, 28.f, 5.f);

	virtual FText UsePrompt(const FVector& HitAt) const override;
	virtual FText UsePromptFor(const APawn* User, const FVector& HitAt) const override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** What the server last said. */
	const FHoldState& GetState() const { return State; }

	/** Server only. */
	void SetState(const FHoldState& New);

	/** Shows what this player's game expects the server to say, until the server answers. */
	void Expect(const FHoldState& New);

	/** Back to what the server last said, with nothing expected any more: it answered, or turned a request down. */
	void ShowActual();

	/** Who holds it or where it stands, as this screen shows it. For the log, and the two-player test compares both sides with it. */
	FString Describe() const;

	/** How far its pivot sits above the surface it stands on. */
	float PivotHeight() const;

protected:
	virtual void BeginPlay() override;

private:
	void Show(const FHoldState& New);

	UFUNCTION()
	void OnRep_State();

	UFUNCTION()
	void OnHolderLeft(AActor* Holder);

	UPROPERTY(ReplicatedUsing = OnRep_State)
	FHoldState State;

	/** Who this screen shows holding it. */
	TWeakObjectPtr<AFeloniousCharacter> ShownHolder;

	/** The change that answers this player's latest request. Zero when none is waiting for an answer. */
	int32 ExpectedChange = 0;
};
