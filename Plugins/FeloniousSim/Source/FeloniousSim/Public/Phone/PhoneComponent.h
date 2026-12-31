// The room's one phone, on the game state beside the selling model (UEconomyComponent).
//
// The server hears the selling model, keeps the phone's log (Phone/PhoneLog.h), has the regulars'
// lines picked for it (Phone/PhoneFeed.h) and saves it (section 4). Every player is sent the same
// texts and cards, and each PC writes the sentences itself, in its own language. Answering an
// order goes to the selling model: the log only keeps what became of it.

#pragma once

#include "Components/ActorComponent.h"
#include "Crafting/CraftModel.h"
#include "Day/DayModel.h"
#include "Phone/PhoneLog.h"
#include "Story/LinePicker.h"

#include "PhoneComponent.generated.h"

class UDataTable;
class UEconomyComponent;

/** What one {Token} of a line stands for (PhoneSim::FValue). */
USTRUCT()
struct FPhoneValueView
{
	GENERATED_BODY()

	UPROPERTY()
	FString Token;

	/** PhoneSim::EValueKind. */
	UPROPERTY()
	uint8 Kind = 0;

	UPROPERTY()
	int64 Whole = 0;

	UPROPERTY()
	float Grams = 0.f;

	UPROPERTY()
	FString Name;
};

/** One text on the phone. */
USTRUCT()
struct FPhoneTextView
{
	GENERATED_BODY()

	/** Whose thread it is in: a DT_Characters row, which is a customer's name. */
	UPROPERTY()
	FName Thread;

	/** When it arrived, in game minutes. */
	UPROPERTY()
	int64 Minute = 0;

	/** The DT_Barks row of its words, or None: then only the order's card is drawn. */
	UPROPERTY()
	FName Row;

	UPROPERTY()
	TArray<FPhoneValueView> Values;

	/** The order whose card goes under it, or 0. */
	UPROPERTY()
	int32 Order = 0;

	UPROPERTY()
	bool bRead = false;
};

/** A text or a spoken line as it is sent to every player. */
FELONIOUSSIM_API FPhoneTextView ViewOfText(const PhoneSim::FText& Text);

/** The card under an order's text. */
USTRUCT()
struct FPhoneCardView
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Order = 0;

	UPROPERTY()
	FName Customer;

	/** DT_PackageSizes row. */
	UPROPERTY()
	FName Package;

	UPROPERTY()
	int64 VisitMinute = 0;

	UPROPERTY()
	bool bOnCredit = false;

	/** PhoneSim::EEnding: how it ended, or Open. */
	UPROPERTY()
	uint8 Ended = 0;

	/** It waits for a yes or a no, so its card has the two buttons. */
	UPROPERTY()
	bool bNeedsAnswer = false;
};

UCLASS(ClassGroup = (FeloniousActivity), meta = (BlueprintSpawnableComponent))
class FELONIOUSSIM_API UPhoneComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPhoneComponent();

	/** The phone of the world the object is in, or null: a level with another game state has none. */
	static UPhoneComponent* Get(const UObject* WorldContextObject);

	/** The words: DT_Barks. Left empty, the room's own table. */
	UPROPERTY(EditAnywhere, Category = "Phone", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.BarkRow"))
	TObjectPtr<UDataTable> Lines;

	/** The same on every PC. Oldest first. */
	const TArray<FPhoneTextView>& GetTexts() const { return Texts; }
	const TArray<FPhoneCardView>& GetCards() const { return Cards; }
	int32 GetUnread() const;

	/** The texts or cards changed, on this PC. */
	FSimpleMulticastDelegate OnChanged;

	/** The phone buzzes, on this PC. */
	FSimpleMulticastDelegate OnBuzz;

	/** Says yes or no to an order. False if it no longer waits for one. Server only. */
	bool Answer(int32 OrderId, bool bAccept);

	/** A player looked at this thread. Server only. */
	void ReadThread(FName Thread);

	/** What's on sale now, for {ProductName} in a line. Empty when nothing grows. Server only. */
	std::string ProductName() const;

	/** The whole log. Server only. */
	const PhoneSim::FLog& GetLog() const { return Log; }

	virtual void InitializeComponent() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	bool HasServerAuthority() const;
	/** Gives the selling model beside the phone the room's tables, if nobody has. */
	void SetUpEconomy();
	void LoadLines();
	/** Reads the log, once. True if it did so now. */
	bool LoadSave();
	/** Whether a card still shows its two buttons after the order was answered. */
	bool ShowsAnsweredOrder() const;
	void Hear(const EconomySim::FEvents& Events);
	void Save();
	void Publish();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastBuzz();

	UFUNCTION()
	void OnRep_Phone();

	UPROPERTY(ReplicatedUsing = OnRep_Phone)
	TArray<FPhoneTextView> Texts;

	UPROPERTY(ReplicatedUsing = OnRep_Phone)
	TArray<FPhoneCardView> Cards;

	UPROPERTY()
	TObjectPtr<UEconomyComponent> Economy;

	PhoneSim::FLog Log; // server only
	StorySim::FLineBook Book;
	DaySim::FPhone Light; // not saved: after loading, an unread text lights it again
	DaySim::FPhoneRules Rules;
	int64 BagTextDelay = 0;
	CraftSim::FRandom Dice; // which of their lines they use
	int32 SaveRun = -1; // the run it was read in. A write carries it, and is refused once that run has been deleted
	bool bLoaded = false;
	bool bKeepSaveUntouched = false; // the save holds a phone this game couldn't read, or another run than the one playing
};
