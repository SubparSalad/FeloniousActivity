// The row type of DT_GameRules: one preset of whole-game numbers, read by every
// system. It lives in the Felonious Sim plugin so the plugin's components can
// read it (a plugin can't see types in the game module).
//
// The CSV source is Data/Core/DT_GameRules.csv. Import it in the Content Browser
// (Import, pick the CSV, choose Game Rules Row) into Content/FeloniousActivity/Data,
// and use Reimport after editing the CSV. Each property has the same name as a
// CSV column; Data/row-structs.md says what every column means.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameRulesRow.generated.h"

/** Days of the week: the start day, paydays and rent day. */
UENUM(BlueprintType)
enum class EGameWeekday : uint8
{
	Monday,
	Tuesday,
	Wednesday,
	Thursday,
	Friday,
	Saturday,
	Sunday
};

/**
 * One row of DT_GameRules: a preset of whole-game numbers.
 * The game picks one row (VersionOne while stage 1 is built) and loads rows of the other
 * tables whose Version is at or below this row's DemoVersion, and the rows of the slices
 * it lists (Core/PresetRows.h).
 * 0 in any column means "not used in this preset".
 */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FGameRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Highest demo version (1 to 6) this preset plays. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	int32 DemoVersion = 1;

	/** Slices whose rows are in play too, whatever their Version, such as GrowersCut. Several are written "A + B". Empty: none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FString Slices;

	/** What a regular pays moves with the harvest's score, point by point (DT_GradePrices' AtScore), instead of stepping by grade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	bool bPriceFollowsScore = false;

	/** Whether customers push for a discount now and then, and notice a thin bag (Economy/Haggle.h). Off in every preset so far. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	bool bDiscountTries = false;

	/** Whether you can text back a smaller bag than a customer asked for (Economy/OfferLess.h). On where a screen has the button: the browser game's presets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	bool bCanOfferLess = false;

	/** Whether Val buys the bud nobody ordered, on Saturdays, for ContactBuysPerGramUSD a gram (Economy/BulkBuyers.h). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money")
	bool bBuysExtra = false;

	/** The first day regulars can work their way up to bigger bags (Economy/BiggerBags.h). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money", meta = (ClampMin = "0"))
	int32 BiggerBagsFromDay = 0;

	/** How many fair bags in a row before a regular asks for the next size. 0 switches bigger bags off, as in every preset until a screen has them. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money", meta = (ClampMin = "0"))
	int32 BagsToStepUp = 0;

	/** A regular's week of money covers this many bags of the size they're on, once bigger bags are on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Money", meta = (ClampMin = "0"))
	int32 BagsAWeekCovered = 0;

	/** Row name in DT_PlantRules (the plant sim's table): how fast plants grow in this preset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName PlantRules;

	/** Row name in DT_CraftRules: handful sizes and what a skill level does for crafting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName CraftRules;

	/** Row name in DT_SkillRules (Data/Progression): the skill curve and practice limits. VersionOne grows no skill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName SkillRules;

	/** Row name in DT_MoneyRules (dirty and clean money, fronts and Cover), or None: money washing is off in this preset. None in the one-room demo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName MoneyRules;

	/** Row name in DT_CaseRules (the case the police build: evidence, warrants and arrests), or None: the case file is off in this preset. None in the one-room demo; it arrives in stage 2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName CaseRules;

	/** Row name in DT_CrewRules (the people who work for the player: wages, loyalty, mistakes and what they tell police), or None: there is no crew in this preset. None in the one-room demo; it arrives in Update 2. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName CrewRules;

	/** Row name in DT_RoadRules (deliveries, vehicles, carrying things around town and traffic stops), or None: everyone comes to the door in this preset. None in the one-room demo; it arrives in stage 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName RoadRules;

	/** Row name in DT_PropertyRules (renting and buying places around town: deposits, late rent, mortgages and how a place is lost), or None: there is only the studio in this preset. None in the one-room demo; it arrives in stage 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName PropertyRules;

	/** Row name in DT_FrontVisitRules (running a front business: customers, machines, the week's page and the investigator's visit), or None: a front is only its books in this preset. None in the one-room demo; it arrives in stage 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName FrontVisitRules;

	/** Row name in DT_TurfRules (a rival crew, customers who choose between you, and turf), or None: nobody else sells in this preset. None in the one-room demo; it arrives in stage 3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName RivalRules;

	/** Row name in DT_DeputyRules (the one hour played as a sheriff's deputy, to find out whether that is fun), or None: nobody plays the other side in this preset. None in every preset; the test comes after stage 2, in a preset of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName DeputyRules;

	/** Row name in DT_InvestigatorRules (the detective who works the money when the drug evidence is thin), or None: no investigator in this preset. It arrives in stage 3, with the money signals. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName InvestigatorRules;

	/** Real minutes for one whole in-game day, night included. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	float RealMinutesPerGameDay = 15.f;

	/** What the PC game's clock reads when a new game starts, as minutes after midnight on day 1: 260 is 4:20. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 NewRunClockMinute = 0;

	/** Day of the week on day 1. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	EGameWeekday StartDayOfWeek = EGameWeekday::Monday;

	/** Hour (0 to 23) the player wakes up after sleeping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 WakeUpHour = 7;

	/** Hour night starts: visitors after this look suspicious and fan noise counts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 NightStartHour = 22;

	/** Hour night ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 NightEndHour = 6;

	/** Days until the demo ends with a score. 0 means no end: only eviction ends the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 DemoLengthDays = 0;

	/** Cash in the jar on day 1, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	float StartingCashUSD = 0.f;

	/** Row name in DT_Seeds and DT_PlantStrains: the strain in the starter kit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	FName StarterStrain;

	/** Seeds in the starter kit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Start")
	int32 StarterSeedCount = 0;

	/** Row name in DT_Seeds and DT_PlantStrains: the strain of a second seed packet that comes later in the run. None: there isn't one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Second packet")
	FName SecondStrain;

	/** Seeds in the second packet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Second packet")
	int32 SecondSeedCount = 0;

	/** Game day the second packet is on the door handle. 1 is the first day of the run. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Second packet")
	int32 SecondSeedsDay = 0;

	/** Hour of that day it is there from, 0 to 23. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Second packet")
	int32 SecondSeedsHour = 0;

	/** Row name in DT_Equipment: what comes with the packet, such as the lamp's timer. None: nothing does. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Second packet")
	FName SecondSeedsGear;

	/** Lowest price per gram the phone lets you set, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float PlayerMinPricePerGramUSD = 0.f;

	/** Highest price per gram the phone lets you set, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float PlayerMaxPricePerGramUSD = 0.f;

	/** The phone's price per gram on day 1, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float StartingPricePerGramUSD = 0.f;

	/** Order texts arrive from this hour (0 to 23) until VisitFirstHour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 OrderTextFirstHour = 10;

	/** A regular's very first text comes before this hour, so nobody waits half the day for it. 0 means any time in the window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 FirstTextBeforeHour = 0;

	/** Customers knock from this hour until NightStartHour, at least an hour after their text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 VisitFirstHour = 18;

	/** In-game minutes a customer waits at the door before giving up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 DoorWaitMinutes = 60;

	/** The run's very first customer knocks this many in-game hours after their text, so the first sale comes early.
	    0 means they knock in the evening like every other customer. Only the browser game's Phone preset uses it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 FirstVisitHoursAfterText = 0;

	/** Days rent can be late before eviction. 0 means evicted on rent day if the jar can't pay. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 EvictionDaysLate = 0;

	/** A bag whose Safety is below this (0 to 100; mold and leaf spray lower it) is refused at the door: it stays yours. 0 means never. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	float RefuseBelowSafety = 0.f;

	/** One fresh-cut branch the Plumber leaves on your door: what it weighs once dry, in grams. 0 means no branch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float BranchGrams = 0.f;

	/** How well that branch was grown, 0 to 1. Used when Branch Grams is above 0. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float BranchQuality = 0.f;

	/** How many ripe seeds of one harvest go in an envelope. The rest go in the trash. 0: seeds can't be kept. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Breeding")
	int32 SeedsPerEnvelope = 0;

	/** How many envelopes of seeds the shelf holds. One more asks which to tip out. 0: seeds can't be kept. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Breeding")
	int32 EnvelopesKept = 0;

	/** Grams the shady contact fronts you at the start (#266). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float FrontedProductGrams = 0.f;

	/** What you owe the contact for the fronted product, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float FrontedDebtUSD = 0.f;

	/** Game day the debt is due. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	int32 FrontDueDay = 0;

	/** What the contact pays per gram if you sell your harvest to him in bulk, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float ContactBuysPerGramUSD = 0.f;

	/** What an ounce costs from the contact, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float ContactOuncePriceUSD = 0.f;

	/** How much his prices rise each week you keep buying, in percent (#296, a supplier who squeezes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contact")
	float ContactPriceRisePercent = 0.f;

	/** Visitors a day before the neighbors notice the traffic (#156). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	int32 MaxVisitorsPerDay = 0;

	/** Equipment louder than this, in decibels, at night counts as noise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float NightNoiseLimitDb = 0.f;

	/** An electric bill this many percent above normal living counts as a spike (#234). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float PowerSpikePercent = 0.f;

	/** Watts the studio's circuit takes before the breaker trips (one 15 amp, 120 volt circuit at 80%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Heat")
	float CircuitLimitWatts = 0.f;

	/** Cash saved by the last day that earns the good ending. 0 means no such ending. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Endings")
	float MovingUpSavingsUSD = 0.f;

	/** Hour (0 to 23) the sun comes up and the window turns light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 SunriseHour = 6;

	/** Hour (0 to 23) the sun is down and the window goes dark. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 SunsetHour = 20;

	/** Hour after midnight when somebody still up falls asleep where they stand. Earlier than WakeUpHour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Time")
	int32 PassOutHour = 2;

	/** One step of the phone's price slider, in cents. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 PriceStepCents = 25;

	/** The longest name a product can be given, in characters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Selling")
	int32 ProductNameMaxLength = 24;

	/** An unread text buzzes again this many game minutes after the last buzz. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	int32 PhoneRebuzzGameMinutes = 60;

	/** How many times an unread text buzzes again before the phone gives up. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	int32 PhoneRebuzzTimes = 3;

	/** Game minutes after a sale before a buyer who weighed the bag at home texts about it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Phone")
	int32 BagTextDelayGameMinutes = 20;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};
