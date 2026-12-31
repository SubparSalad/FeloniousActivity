// The money side of a run: order texts, knocks at the door, your price, one round of
// haggling, the cash jar, rent and the day's summary. From demo version 3, regulars
// who remember what you did (set Trust Rules and Trust Events). Add this component to the game
// state Blueprint, so every player gets it (until there is one, any actor in the level
// with Replicates and Always Relevant ticked will do).
//
// The selling model (EconomyModel.h) lives only on the server. The server runs it
// and sends every player a small FEconomyView (cash, price, open orders, yesterday's
// summary), and an FEconomyEvent for each thing that happens (a buzz, a knock, a
// sale), so each player's game can show the text, play the knock and pick a line
// from DT_Barks.
//
// Player choices reach these functions through server-checked abilities, so a
// player's game can ask but never decide. Money never lives on a player's machine.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Economy/EconomyDataRows.h"
#include "Economy/EconomyModel.h"
#include "Engine/DataTable.h"
#include "EconomyComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEconomyViewChanged, const FEconomyView&, View);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEconomyEvent, const FEconomyEvent&, Event);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnEconomyModelEvents, const EconomySim::FEvents&);

UCLASS(ClassGroup = (FeloniousActivity), meta = (BlueprintSpawnableComponent))
class FELONIOUSSIM_API UEconomyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEconomyComponent();

	/** The whole-game numbers: a row of DT_GameRules, such as VersionOne. Its DemoVersion picks which rows of the other tables load. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RowType = "/Script/FeloniousSim.GameRulesRow"))
	FDataTableRowHandle GameRules;

	/** DT_Customers: the regulars who text orders. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.CustomerRow"))
	TObjectPtr<UDataTable> Customers;

	/** DT_PackageSizes: the bag sizes they order. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.PackageSizeRow"))
	TObjectPtr<UDataTable> PackageSizes;

	/** DT_GradePrices: how product grade changes what they pay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.GradePriceRow"))
	TObjectPtr<UDataTable> GradePrices;

	/** DT_Bills: rent, taken from the jar when its day ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.BillRow"))
	TObjectPtr<UDataTable> Bills;

	/**
	 * Version 3: the Demo row of DT_TrustRules, for regulars who remember. Memory is on only
	 * when this row's Version is at or below the Game Rules row's DemoVersion, so leaving it
	 * set changes nothing in versions 1 and 2.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Regulars", meta = (RowType = "/Script/FeloniousSim.TrustRulesRow"))
	FDataTableRowHandle TrustRules;

	/** Version 3: DT_TrustEvents, what regulars remember and how it changes their trust. Needed once memory is on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Regulars", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.TrustEventRow"))
	TObjectPtr<UDataTable> TrustEvents;

	/**
	 * The Demo row of DT_HaggleRules, for customers who push for a discount. Nobody pushes unless the
	 * Game Rules row has Discount Tries ticked (Phone and GrowersCut do, VersionOne doesn't), so
	 * leaving it set changes nothing on VersionOne.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Haggling", meta = (RowType = "/Script/FeloniousSim.HaggleRulesRow"))
	FDataTableRowHandle HaggleRules;

	/** DT_HaggleReasons: what a customer can say to pay less. Needed once Haggle Rules is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Haggling", meta = (RequiredAssetDataTags = "RowStructure=/Script/FeloniousSim.HaggleReasonRow"))
	TObjectPtr<UDataTable> HaggleReasons;

	/**
	 * For trying a demo version before its Game Rules row exists: loads the customers, bag
	 * sizes, grades and trust rows of this version on top of the Game Rules row (rent stays
	 * the preset's). Set 3 with VersionOne to meet regulars who remember. 0 uses the preset's own.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Debug", meta = (ClampMin = "0"))
	int32 PlayAsDemoVersion = 0;

	/** Starts the random stream (who texts when, who walks). The same seed plays the same week. 0 picks a new one each run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy")
	int32 Seed = 0;

	/**
	 * Keep the cash, the regulars, the orders and the rent in the save (see Plugins/FeloniousSim/Saving.md).
	 * When on, a saved run carries on where it was left, and every change is saved as it happens.
	 * Leave off until the end-of-day save is switched on (build week 20).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Save")
	bool bSaveAndLoad = false;

	/**
	 * For testing before the game clock drives the economy: when on, it moves itself forward
	 * one in-game hour every Real Seconds Per Game Hour. Leave off once the game clock calls
	 * Advance To Minute.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Test Clock")
	bool bRunOwnClock = false;

	/** Real seconds per in-game hour for the test clock. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Economy|Test Clock")
	float RealSecondsPerGameHour = 0.f;

	/** Starts a fresh run at wake-up time on day 1: starting cash, starting price, no orders yet. With Save And Load on, it replaces the saved money side, and starts at the saved clock's time if that is later. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	void StartNewRun();

	/**
	 * Runs the economy forward to an in-game minute (minute 0 is midnight starting day 1):
	 * texts, knocks, customers giving up, paydays, rent and the end of each day, in order.
	 * Call from the game clock as often as you like; a night's sleep is one call. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	void AdvanceToMinute(int64 Minute);

	/** Runs the economy forward by some in-game minutes. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	void AdvanceGameMinutes(int32 Minutes);

	/**
	 * Sets your price per gram, in dollars, kept within the game rules' limits. Returns the price set.
	 * A price that isn't a real number is refused and the price stays as it was. It counts from your
	 * next yes: an order you've already said yes to keeps the price it had then. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	float SetPricePerGram(float PricePerGramUSD);

	/**
	 * Version 3: brings a regular's friend (a DT_Customers row with Referred By set) in now, for a
	 * story scene, as if their friend had just sent them. A Referred event with no line follows (the
	 * scene has its own words); the friend's first text comes from tomorrow at the earliest. Returns
	 * false, changing nothing, before version 3, or if they were already sent. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy|Regulars")
	bool IntroduceFriend(FName Friend);

	/** Accepts or declines a texted order. Returns false if no such order is waiting for an answer. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	bool AnswerOrder(int32 OrderId, bool bAccept);

	/**
	 * Hands a sealed bag through the door chain to the customer of this order. The bag is the
	 * server's own (the one the player holds), so its true weight and sealed grade are what the
	 * customer gets, whatever any player's game says. The handover ability calls this. Server only.
	 */
	EEconomyOfferResult OfferSealedBag(int32 OrderId, const CraftSim::FBag& Bag, bool bByWeight = false);

	/**
	 * Test key: hands over a made-up bag of these grams and grade. In version 3, a Safety below
	 * SickBelowSafety in DT_TrustRules makes whoever buys it sick the next day. Gameplay never calls this,
	 * because a weight passed in from a Blueprint could be anything the player's game says;
	 * the handover uses Offer Sealed Bag. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy|Debug")
	EEconomyOfferResult DebugOfferBag(int32 OrderId, float Grams, EProductGrade Grade = EProductGrade::Good, float Safety = 100.f, bool bByWeight = false);

	/** Answers a counter-offer: hold your price (they may walk) or meet in the middle (they pay). Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	EEconomyOfferResult AnswerHaggle(int32 OrderId, bool bHoldPrice);

	/**
	 * Answers a push for a discount, at the door or by text, with all three answers. A text answer
	 * comes back as Agreed, or Walked Away if holding lost the order. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	EEconomyOfferResult AnswerPush(int32 OrderId, EEconomyHaggleAnswer Answer);

	/**
	 * Test key: this customer's next push uses this reason (a DT_HaggleReasons row name, such as
	 * ShortOnCash), whether it's true or not. Returns false for a name that isn't in the tables, or if
	 * the Game Rules row has no pushes. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy|Debug")
	bool DebugForcePush(FName Customer, FName Reason);

	/** Test key: the price, the limit, the seven rolls and the push of this order, as text. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, BlueprintAuthorityOnly, Category = "Economy|Debug")
	FString DebugDescribeHaggle(int32 OrderId) const;

	/**
	 * Tells the customer of this order that you've opened the door, so they know you're in: if they
	 * leave with nothing after that, they don't text that nobody answered. Call it when the door
	 * opens on somebody, and when somebody steps up to a door that is already open. Returns true the
	 * first time they see it open, which is when they say hello. After that (even if the game was saved
	 * and loaded in between), or if nobody is there, it returns false and changes nothing. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	bool AnswerDoor(int32 OrderId);

	/** Closes the door on the customer of this order without selling. Returns false if nobody is there. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy")
	bool SendAway(int32 OrderId);

	/**
	 * Who is standing at the front door right now, knocking or haggling, first come first. For each
	 * of them you get their Visitor Arrived event again, with their hello. The event itself comes only
	 * once, at the knock, so a game that is loaded with somebody at the door never hears it.
	 *
	 * So let this list decide who stands in the hallway, and let the event only play the knock. Ask on
	 * Begin Play and on every On View Changed. If Get View isn't Ready, wait for the next one. Give every
	 * Order Id on the list one figure, and take away a figure whose Order Id has gone. Whoever is on
	 * the first list was already standing there; anybody new on a later one walks in.
	 *
	 * Empty until the economy has started. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, BlueprintAuthorityOnly, Category = "Economy")
	TArray<FEconomyEvent> GetVisitorsAtDoor() const;

	/** What every player sees of the money side. */
	UFUNCTION(BlueprintPure, Category = "Economy")
	FEconomyView GetView() const { return View; }

	/** A bag's price at a price per gram, in whole dollars, as cash changes hands: for the phone's price screen. */
	UFUNCTION(BlueprintPure, Category = "Economy")
	static float BagPriceUSD(float PricePerGramUSD, float Grams);

	/** Test key for the rent checks: sets the cash in the jar, in dollars. An amount that isn't a real number is refused. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy|Debug")
	void DebugSetCash(float CashUSD);

	/**
	 * Test key for version 3: what a regular (a DT_Customers row name, such as Lenny)
	 * remembers, their trust and what they owe, as text for Print String. Server only.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, BlueprintAuthorityOnly, Category = "Economy|Debug")
	FString DebugDescribeRegular(FName Customer) const;

	/** Test key for version 3: sets a regular's trust (0 to 100), to try how trust changes orders, prices and tips. Server only. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Economy|Debug")
	void DebugSetTrust(FName Customer, float Trust);

	/**
	 * Fires for every player whenever cash, price, orders or the summary change. Update the jar, phone and
	 * summary from it. On the server it comes just before the events of the same moment (On Economy Event).
	 */
	UPROPERTY(BlueprintAssignable, Category = "Economy")
	FOnEconomyViewChanged OnViewChanged;

	/**
	 * Fires for every player, once per thing that happens, in order: a buzz, a knock, a sale,
	 * rent. Show it, play it, or pick a line from DT_Barks by its Line. Only the server should
	 * change anything because of it (Switch Has Authority). Nothing is sent again after loading a
	 * save: what is still going on is in Get View, and who is at the door in Get Visitors At Door.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Economy")
	FOnEconomyEvent OnEconomyEvent;

	/**
	 * For other C++ systems, such as the phone. Server only. Fires with every change of the model,
	 * and every game minute, with what happened (often nothing). It is inside the change's save
	 * action, so what a listener writes down is saved with it.
	 */
	FOnEconomyModelEvents OnModelEvents;

	/** The model's whole state, for other C++ systems. Server only. */
	const EconomySim::FEconomy& GetModel() const { return Model; }

	/** The setup built from the data tables, for other C++ systems. */
	const EconomySim::FSetup& GetSetup() const { return Setup; }

	/**
	 * Whether this run is the one in the save. False with Save And Load off, and when the save holds a
	 * money side that couldn't be read: then a stand-in run plays, and the save is left alone. What
	 * belongs to the same run, such as the phone's texts, must then leave its own part alone too.
	 * Known from the first On Model Events. Server only.
	 */
	bool IsSaving() const { return bSaveAndLoad && !bKeepSaveUntouched; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** What every player sees. Sent from the server. */
	UPROPERTY(ReplicatedUsing = OnRep_View, BlueprintReadOnly, Category = "Economy")
	FEconomyView View;

	UFUNCTION()
	void OnRep_View();

	/** Sends what happened to every player, the server included. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastEvents(const TArray<FEconomyEvent>& Events);

private:
	bool HasServerAuthority() const;
	EEconomyOfferResult OfferModelBag(int32 OrderId, const EconomySim::FBag& Bag, bool bByWeight);
	bool LoadRows();
	void Publish(const EconomySim::FEvents& Events, bool bSave = true);
	FEconomyEvent ToBlueprintEvent(const EconomySim::FEvent& Event) const;
	FName CustomerName(int Index) const;
	FName PackageName(int Index) const;
	FName BillName(int Index) const;
	int CustomerIndex(FName Customer) const;
	void TickTestClock();
	void ReportProblem(const FString& Message) const;
	bool RestoreFromSave();
	void WriteToSave();

	// The model's state and setup. Server only; never sent to players.
	EconomySim::FEconomy Model;
	EconomySim::FSetup Setup;
	bool bRowsLoaded = false;

	// Set when the save holds a money side that couldn't be used: the save is then left
	// alone instead of being overwritten, so the problem can be fixed without losing it.
	bool bKeepSaveUntouched = false;

	// The run of the save this was read from at Begin Play (the save subsystem's Get Run Number).
	// -1 until then. A write carries it, and is refused once that run has been deleted.
	int32 SaveRun = -1;

	FTimerHandle TestClockTimer;
};
