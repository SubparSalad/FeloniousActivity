// The Unreal side of the case file's data: the row types of the data tables
// DT_CaseRules, DT_CaseEvidence, DT_CaseFeeds, DT_CaseWarrants and
// DT_CaseCharges, and the step that copies them into the plain C++ case file
// (CaseModel.h).
//
// The CSV sources are in Data/Law at the top of the repository. Import them in
// the Content Browser (Import, pick the CSV, choose the row type below) into
// Content/FeloniousActivity/Data, and use Reimport after editing a CSV. The case
// file arrives with stage 2, so version one and the one-room demo don't import
// these tables.
//
// Each property has the same name as a CSV column; Tools/test-sim.sh fails if
// they drift apart. Columns that name something the code knows (a release, a
// source, an evidence kind) are FNames, checked against the case file's names.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Case/CaseModel.h"
#include "CaseDataRows.generated.h"

/** One row of DT_CaseRules: how the police department works, one row per preset (Stage2, Stage3, Update2). */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FCaseRulesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** The release this preset plays: rows of the other case tables from a later release do nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName Release;

	/** Case strength at which a detective opens a case on the leads. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	float OpenCaseAt = 0.f;

	/** An open case weaker than this, for ColdAfterDays reviews in a row, goes cold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	float ColdBelow = 0.f;

	/** Reviews in a row below ColdBelow before the case goes cold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Case")
	int32 ColdAfterDays = 0;

	/** Case strength at which police may follow and briefly detain the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lines")
	float ReasonableSuspicionAt = 0.f;

	/** Case strength at which police may arrest and ask for a search warrant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lines")
	float ProbableCauseAt = 0.f;

	/** Case strength at which a trial would likely be lost and the plea offer gets harsh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Lines")
	float BeyondDoubtAt = 0.f;

	/** A source counts as independent once its evidence adds this much. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	float SourceCountsFrom = 0.f;

	/** Each independent source past the first adds this percent to the whole case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	float CorroborationPercent = 0.f;

	/** Sources past the first beyond this many add nothing more. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	int32 MaxCorroboratingSources = 0;

	/** Share (0 to 1) a tip or statement counts for until a detective confirms it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detective")
	float UnconfirmedShare = 1.f;

	/** Items the detective confirms at each daily review. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detective")
	int32 ConfirmsPerDay = 0;

	/** Hour of the day (0 to 23) of the detective's review. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detective")
	int32 ReviewHour = 9;

	/** Share (0 to 1) an item waiting for the lab counts for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Detective")
	float LabPendingShare = 1.f;

	/** Days the detective waits after a refused warrant or an empty search. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrants")
	int32 RetryWarrantDays = 0;

	/** Hour of the day (0 to 23) police serve a warrant. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrants")
	int32 ServeHour = 6;

	/** A search that finds nothing takes this percent off every item in the case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrants")
	float EmptySearchCutPercent = 0.f;

	/** Chance (0 to 1) a seized item's paperwork skips a step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float SkippedStepChance = 0.f;

	/** Share (0 to 1) of its strength an item with a skipped step keeps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float SkippedStepShare = 1.f;

	/** Chance (0 to 1) a seized item has a gap the defense can show. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Custody")
	float CustodyGapChance = 0.f;

	/** Chance (0 to 1) each review that a true sign of an open case reaches the player. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Whispers")
	float WhisperChancePerDay = 0.f;

	/** Chance (0 to 1) each review, with no case open, of a false sign. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Whispers")
	float FalseWhisperChancePerDay = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CaseEvidence: a kind of evidence. The row name is one the case file knows. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FCaseEvidenceRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Release that adds it: Stage2, Stage3 and so on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName Release;

	/** How it reads in discovery and on the "what gave you away" screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evidence")
	FText DisplayName;

	/** Where it comes from: TipLine, Complaint, Witness, Records, Police, Informant, Undercover, Physical, Digital or Financial. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evidence")
	FName Source;

	/** Street or Money: which case it builds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Evidence")
	FName Track;

	/** Strength of one item police record directly. Kinds made by DT_CaseFeeds get theirs there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	float Strength = 0.f;

	/** The most all items of this kind together add to a case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	float MaxStrength = 0.f;

	/** Game days to fade to nothing, at an even rate. 0 never fades. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	float FadeDays = 0.f;

	/** Game days until the lab confirms it. 0 needs no lab. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	int32 LabDays = 0;

	/** Reports within this many game days of the first merge into one item. 0 never merges. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Strength")
	int32 MergeDays = 0;

	/** Counts for UnconfirmedShare until a detective confirms it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bNeedsConfirming = false;

	/** Sits on file, adding nothing, until a case is open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bNeedsOpenCase = false;

	/** Opens a case by itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bOpensCase = false;

	/** The money it records is marked for seizure. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bSeizes = false;

	/** Police hold it, so its chain of custody can be weak. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bChainOfCustody = false;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CaseFeeds: how a heat event, a money signal or a crew signal (the row name) becomes evidence. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FCaseFeedRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Heat (the row name is a DT_HeatEvents row), Money (a money signal) or Crew (a crew signal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feed")
	FName Feed;

	/** Release from which it feeds the case. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName Release;

	/** Row name in DT_CaseEvidence it becomes, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feed")
	FName Evidence;

	/** Strength per point of heat, or per Size of a money or crew signal. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feed")
	float StrengthPerUnit = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CaseWarrants: what a judge needs to sign a warrant (Search or Arrest). */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FCaseWarrantRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Release that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName Release;

	/** Name on the ruling screen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	FText DisplayName;

	/** The line the affidavit must reach: ReasonableSuspicion, ProbableCause or BeyondReasonableDoubt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	FName NeedsLine;

	/** Independent sources the affidavit needs. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	int32 MinSources = 1;

	/** Evidence older than this many game days counts for StaleShare. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	float FreshDays = 0.f;

	/** Share (0 to 1) stale evidence counts for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	float StaleShare = 1.f;

	/** An affidavit at this share (0 to 1) of the line hears "come back with more". */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	float ComeBackShare = 1.f;

	/** Game days until an approved warrant expires. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	int32 ValidDays = 1;

	/** Must name a place tied to the suspect. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	bool bNamesPlace = false;

	/** Items the detective puts in the affidavit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrant")
	int32 MaxItems = 1;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/** One row of DT_CaseCharges: a charge and the evidence it needs. A new row needs no code. */
USTRUCT(BlueprintType)
struct FELONIOUSSIM_API FCaseChargeRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Release that adds it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Version")
	FName Release;

	/** Name on the charge sheet. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	FText DisplayName;

	/** Charges in one group are tiers of one offense: only the most severe that applies is filed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	FName Group;

	/** Street or Money. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	FName Track;

	/** Row name in DT_CaseEvidence that must be in the case, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	FName NeedsEvidence;

	/** A second kind of evidence it needs, or None. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	FName AlsoNeeds;

	/** Grams of product seized and bought together, at least. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	float MinGrams = 0.f;

	/** The track's own case strength, at least. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	float MinTrackStrength = 0.f;

	/** 1 (minor) to 5 (the most serious). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	int32 Severity = 1;

	/** Bail for this charge before the judge's adjustments, in dollars. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Charge")
	float BailUSD = 0.f;

	/** Designer notes. Not shown to players. */
	UPROPERTY(EditAnywhere, Category = "Notes", meta = (MultiLine = true))
	FString Notes;
};

/**
 * Copies one row of DT_CaseRules (RulesRowName: the CaseRules column of the preset's DT_GameRules
 * row, such as Stage2) and the other four case tables into
 * the case file's data, leaving out rows from a release later than the rules row's. OutChargeNames
 * gets the DT_CaseCharges row names by index, for the charge sheet. Returns false, with a line per
 * problem in OutProblems, if a table or row is missing, has the wrong row type, or names something
 * the case file or the heat model doesn't know. With no rules row (NAME_None, which is how a None
 * cell imports), the case file is switched off: OutData stays empty and the call returns true.
 */
FELONIOUSSIM_API bool BuildCaseData(const UDataTable* RulesTable, FName RulesRowName, const UDataTable* EvidenceTable,
	const UDataTable* FeedsTable, const UDataTable* WarrantsTable, const UDataTable* ChargesTable,
	CaseSim::FData& OutData, TArray<FName>& OutChargeNames, TArray<FString>& OutProblems);
