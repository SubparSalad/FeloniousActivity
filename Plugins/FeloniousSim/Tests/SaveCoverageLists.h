// Every struct of the simulation is on one of the two lists below: saved, with every value it
// holds, or not saved, with the reason that loses nothing. SaveCoverageTests.cpp changes each
// saved value in turn and checks that it comes back from the save. Tools/check-saves.py checks
// that no struct is missing here, so a new system can't be forgotten.
//
// You added a struct to a model and a check sent you here:
//   - It remembers something the player would miss after closing the game: save it (Saving.md,
//     "Adding a section"), list its values with SAVE_FIELDS in the order it declares them, and
//     put one in the examples in SaveSamples.h.
//   - Anything else: add NOT_SAVED with one of the reasons, or a reason of its own.
//
// One value of a saved struct that a save shouldn't hold gets LEFT_OUT and the reason.

#pragma once

#include "SaveCoverage.h"

#include "Case/CaseModel.h"
#include "Crafting/CraftModel.h"
#include "Crafting/CraftTrail.h"
#include "Crafting/RecipeLearning.h"
#include "Crew/CrewModel.h"
#include "Crew/CrewSignals.h"
#include "Economy/CashBricks.h"
#include "Economy/EconomyModel.h"
#include "Economy/RegularsModel.h"
#include "Gear/GearModel.h"
#include "Growing/GrowProblems.h"
#include "Growing/GrowRoom.h"
#include "Growing/PlantModel.h"
#include "Growing/PlantModelColumns.h"
#include "Growing/StrainGenetics.h"
#include "Growing/StrainGeneticsColumns.h"
#include "Hallway/HallwayModel.h"
#include "Heat/HeatModel.h"
#include "Laundering/LaunderingModel.h"
#include "Laundering/MoneySignals.h"
#include "Playtest/SessionLog.h"
#include "Progression/Carryover.h"
#include "Progression/SkillHooks.h"
#include "Progression/SkillModel.h"
#include "Road/RoadCase.h"
#include "Road/RoadModel.h"
#include "Saving/BankSaveSections.h"
#include "Saving/BrickSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"
#include "Storage/StashModel.h"

// ---------------------------------------------------------------------------
// Saved
// ---------------------------------------------------------------------------

// The run and the clock: sections 1 and 2
SAVE_FIELDS(SaveSim::FRunInfoSave, GameRulesRow, SavedByBuild)
SAVE_FIELDS(SaveSim::FClockSave, GameMinutes)

// Growing: sections 10 to 12
SAVE_FIELDS(SaveSim::FPlantSave, bHasPlant, StrainRow, RulesRow, Plant, Troubles, Genes, LampLightOutput, LampBestDistanceCm, LampBurnDistanceCm,
	LampHeightAboveSoilCm, bLampOn)
SAVE_FIELDS(PlantSim::FPlant, Stage, AgeHours, StageHours, Frame, BudGrams, FlowerProgress, Water, RootWetness, Feed, Health, Stress, TipBurn,
	Legginess, GrowthHours, LightHistory, LightHistoryNext, LightHoursRecorded, LastWaterScore, LastFeedScore, LastDailyLight, FlowerStatHours,
	FlowerCareSum, FlowerStressSum, FlowerLightSum)
SAVE_FIELDS(PlantSim::FPlantGenes, bHasGenome, Line, Genome, Luck, Scent, bClone, CloneVigor, MotherFatigue, bSexReversed, bSeeded,
	PollinatedAtProgress, Father, bFatherSexReversed)
LEFT_OUT(PlantSim::FPlantGenes, Line, "it is the strain row's own numbers, and PlantSim::RestoreLine puts them back after loading")
SAVE_FIELDS(PlantSim::FGenome, Copies, AutoflowerCopies, ScentCopies, bMale, FounderStability)
SAVE_FIELDS(PlantSim::FPlantTroubles, Level, bShows, SoilPh, Residue)
SAVE_FIELDS(SaveSim::FBatchSave, bHasBatch, RulesRow, Batch)
SAVE_FIELDS(PlantSim::FBatch, Stage, DryGrams, Moisture, PotencyPercent, Care, AromaPotential, Consistency, TrimQuality, DryingHours, DryProgress,
	DaysToDry, DrySmoothnessScore, AromaKeep, MoldDays, CureHours, Taint)
SAVE_FIELDS(PlantSim::FQuality, PotencyPercent, Potency, Aroma, Look, Smoothness, Safety, Consistency, Overall, Grade, bReadyToSell, WeightGrams)
SAVE_FIELDS(SaveSim::FGrowRoomSave, RulesRow, Room)
SAVE_FIELDS(PlantSim::FGrowRoom, Air, PotWaterLost, Around, TakenPerDay, WorksDays)
SAVE_FIELDS(PlantSim::FRoomAir, TemperatureC, VaporKpa, Stir)

// Product, supplies, bags and the scale: sections 20 to 23
SAVE_FIELDS(SaveSim::FProductSave, Name, StrainRow)
SAVE_FIELDS(SaveSim::FSuppliesSave, Seeds, Items)
SAVE_FIELDS(SaveSim::FBagsSave, Bags)
SAVE_FIELDS(SaveSim::FBagSave, ProductKey, PackagingRow, Bag)
SAVE_FIELDS(CraftSim::FBag, TrueGrams, ShownGrams, TargetGrams, Verdict, SmellReductionPercent, Quality)
SAVE_FIELDS(SaveSim::FScaleSave, Pan, Random, Gear)
SAVE_FIELDS(CraftSim::FPan, TrueGrams)
SAVE_FIELDS(CraftSim::FRandom, State)

// Gear and the stash: sections 24 and 25
SAVE_FIELDS(SaveSim::FHomeGearSave, Pieces, Random)
SAVE_FIELDS(SaveSim::FGearPieceSave, SaveId, EquipmentRow, Gear)
SAVE_FIELDS(GearSim::FGear, Condition, LifeScale, bStuckOn, Finish, LastUsedDay)
SAVE_FIELDS(SaveSim::FStashSave, Stash, Labels)
SAVE_FIELDS(SaveSim::FStashLabelSave, ProductKey, PackagingRow)
SAVE_FIELDS(StashSim::FStash, bBuilt, Finish, BuiltAtMinute, Bags, NextBagId, Cash, Bricks)
SAVE_FIELDS(StashSim::FStoredBag, Id, Bag)

// Selling and the regulars: sections 30 to 33
SAVE_FIELDS(EconomySim::FEconomy, Minute, Cash, PricePerGram, Customers, Orders, Bills, Today, Yesterday, NextOrderId, RandomState, bEvicted,
	RegularsRandomState, Regulars)
SAVE_FIELDS(EconomySim::FCustomerState, Urge, BudgetLeft, bHasTexted, Visits)
SAVE_FIELDS(EconomySim::FOrder, Id, Customer, Package, Status, bFirstOrder, TextMinute, VisitMinute, LeaveMinute, Bag, AskPrice, OfferPrice,
	MiddlePrice, KnockMinute, bOnCredit, bWaitingSent, bDoorAnswered)
SAVE_FIELDS(EconomySim::FBag, Grams, Grade, Safety)
SAVE_FIELDS(EconomySim::FBillState, NextDueDay, DaysLate)
SAVE_FIELDS(EconomySim::FDayLedger, Day, MoneyIn, MoneyOut, BagsSold, GramsSold, OrdersTexted, CustomersLost, CashAtEnd, Tips, CreditGiven, CreditRepaid,
	CustomersSick)
SAVE_FIELDS(EconomySim::FRegular, Trust, Memories, bHasBought, LastPaidPerGram, LastGrade, Owed, bAskedCreditThisWeek, bIntroduced, IntroducedDay,
	SickMinute, WellDay)
SAVE_FIELDS(EconomySim::FMemory, Event, Minute, Strength, Detail, LastSaidInTextDay, LastSaidAtDoorDay)

// Money washing: section 34
SAVE_FIELDS(LaunderingSim::FMoney, bEnabled, Minute, Bank, Fronts, Deposits, Payments, Visible, Salary, NextBooksMinute)
SAVE_FIELDS(LaunderingSim::FFront, Type, OpenHoursPerWeek, Machines, ThisWeek, LastWeek, Debt)
SAVE_FIELDS(LaunderingSim::FBooks, RealSales, CashThroughTill, ExtraSupplies, CustomerSupplies, Reported, Capacity, SupplySupport, TrafficSupport,
	Believable, FixedCosts, Profit, Tax, PaidToOwner, OwnerPaidIn, DebtAfter, ClosedAt)
SAVE_FIELDS(LaunderingSim::FDeposit, Minute, Amount, bDayReported, bCountedInFlag)
SAVE_FIELDS(LaunderingSim::FCashPayment, Minute, Amount, Seller, bReported)
SAVE_FIELDS(LaunderingSim::FDated, Minute, Amount)

// Cash bricks: section 35 for the jar's, and inside a stash's own section
SAVE_FIELDS(CashSim::FBrick, Cash, Finish)

// Heat: section 40
SAVE_FIELDS(SaveSim::FHeatSave, RulesRow, Heat)
SAVE_FIELDS(HeatSim::FHeat, Minute, Marks, MarkCount, RandomState, OnceFired, HighestLevel, Today, LifetimeAdded, InspectionAtMinute)
SAVE_FIELDS(HeatSim::FMark, Event, Heat, AddedAtMinute)
SAVE_FIELDS(HeatSim::FDayLog, Day, StartHeat, Added, Visitors, Responses, ResponseCount)

// The player: section 50
SAVE_FIELDS(SaveSim::FPlayerSave, Skills, Recipes)
SAVE_FIELDS(SkillSim::FSkills, Skills, Day, DoneToday)
SAVE_FIELDS(SkillSim::FSkillState, Xp, Lessons, LastPracticeDay)
SAVE_FIELDS(CraftSim::FKnownRecipe, Recipe, Lesson, Minute)

// The case file: section 60
SAVE_FIELDS(CaseSim::FCase, Minute, RandomState, State, CaseNumber, OpenedAtMinute, ColdReviews, Items, ItemCount, NextItemId, FadedAway, Suspect,
	Tied, TiedCount, Warrant, NextWarrantAtMinute, bHasApproved, LastApproved, bSearchedSinceOpen, Arrests, HeatSeen)
SAVE_FIELDS(CaseSim::FItem, Id, CaseNumber, Kind, From, FeedIndex, Strength, Grams, Cents, AddedAtMinute, LastAtMinute, Reports, Links, LinkCount,
	Basis, Custody, Excluded, LedBy, bConfirmed, bWithCourt)
SAVE_FIELDS(CaseSim::FLink, Kind, Id)
SAVE_FIELDS(CaseSim::FWarrant, bActive, Type, Place, ApprovedAtMinute, ServeAtMinute, ExpiresAtMinute, bServed)
SAVE_FIELDS(CaseSim::FRuling, Type, Result, Reason, Strength, Needed, Sources, MinSources, Place, Items, Weights, ItemCount)

// The crew: section 61
SAVE_FIELDS(CrewSim::FCrew, Minute, Seed, Workers, NextId, HiredOnce, Places, bBossAway, PolicePressure)
SAVE_FIELDS(CrewSim::FWorker, Id, Hire, Role, Status, Left, RandomState, Post, AvailableFrom, ShiftStartHour, WorkDays, WorkWaiting, ShiftsThisWeek,
	Wage, Asking, Earned, Due, DaysLate, bOnPayroll, Xp, MaxSkill, Loyalty, BaseLoyalty, Nerve, Reliability, Honesty, Knows, Met, bUndercover,
	bInformant, NextReportAt, HeldUntil, bLawyer, LeftAt, bAngry, Handled, Short, Skimmed)
SAVE_FIELDS(CrewSim::FPlace, Post, QuietWorkers)

// The road: section 62
SAVE_FIELDS(RoadSim::FRoad, Minute, RandomState, Vehicles, NextVehicle, Deliveries, Travelers)
SAVE_FIELDS(RoadSim::FVehicle, Id, Row, Broken, Meters, BreaksAt, TagUntil, InNameOf)
SAVE_FIELDS(RoadSim::FDelivery, Order, Customer, Place, From, Until, State)
SAVE_FIELDS(RoadSim::FTraveler, bOut, LeftAt, Handed, Late, Stops, bDrove, Stop, NoStopBefore, NoKnownStopBefore)
SAVE_FIELDS(RoadSim::FStop, Step, Reason, Reasons, OnTicket, Vehicle, Minutes, Suspicion, bSuspect, bNamedIt, bPattedDown)

// ---------------------------------------------------------------------------
// Not saved
// ---------------------------------------------------------------------------

inline constexpr char FromTables[] = "it comes from the data tables every time the game loads, so a save can't hold on to old numbers";
inline constexpr char WorkedOut[] = "it is worked out fresh from what is saved whenever it's asked for";
inline constexpr char HandedOver[] = "a call takes it or gives it back at once, and whoever asked acts on it there and then";
inline constexpr char SaveParts[] = "it is a part of the save code itself";

// Growing
NOT_SAVED(PlantSim::FStrain, FromTables)
NOT_SAVED(PlantSim::FRules, FromTables)
NOT_SAVED(PlantSim::FLamp, FromTables) // its numbers are in FPlantSave until the lamp saves itself
NOT_SAVED(PlantSim::FGeneticsRules, FromTables)
NOT_SAVED(PlantSim::FStrainLine, FromTables)
NOT_SAVED(PlantSim::FTraitColumns, FromTables)
NOT_SAVED(PlantSim::FLight, WorkedOut)
NOT_SAVED(PlantSim::FLook, WorkedOut)
NOT_SAVED(PlantSim::FRoomRules, FromTables)
NOT_SAVED(PlantSim::FProblemRule, FromTables)
NOT_SAVED(PlantSim::FProblemRules, FromTables)
NOT_SAVED(PlantSim::FRemedy, FromTables)
NOT_SAVED(PlantSim::FRoomGear, WorkedOut) // from the lamp and the gear that is running, which save themselves
NOT_SAVED(PlantSim::FRoomPot, HandedOver)
NOT_SAVED(PlantSim::FSurroundings, WorkedOut)
NOT_SAVED(PlantSim::FSigns, WorkedOut)

// Crafting, gear and the stash
NOT_SAVED(CraftSim::FStep, FromTables)
NOT_SAVED(CraftSim::FRecipe, FromTables)
NOT_SAVED(CraftSim::FRules, FromTables)
NOT_SAVED(CraftSim::FLesson, FromTables)
NOT_SAVED(CraftSim::FCrafter, "SkillSim::CrafterFor makes it from the player's saved skills before every craft")
NOT_SAVED(CraftSim::FStepResult, HandedOver)
NOT_SAVED(CraftSim::FCraftResult, HandedOver)
NOT_SAVED(CraftSim::FCraftContext, HandedOver)
NOT_SAVED(CraftSim::FReveal, WorkedOut)
NOT_SAVED(CraftSim::FTrailEvent, HandedOver) // trim it leaves on the table is a thing in the room: whatever comes to hold that saves it
NOT_SAVED(GearSim::FWear, FromTables)
NOT_SAVED(StashSim::FRules, FromTables)
NOT_SAVED(StashSim::FSpotRow, FromTables)
NOT_SAVED(StashSim::FData, FromTables)
NOT_SAVED(StashSim::FSpot, WorkedOut)
NOT_SAVED(StashSim::FFound, HandedOver)

// Selling and money washing
NOT_SAVED(EconomySim::FRules, FromTables)
NOT_SAVED(EconomySim::FPackageSize, FromTables)
NOT_SAVED(EconomySim::FCustomer, FromTables)
NOT_SAVED(EconomySim::FBill, FromTables)
NOT_SAVED(EconomySim::FSetup, FromTables)
NOT_SAVED(EconomySim::FTrustEventRule, FromTables)
NOT_SAVED(EconomySim::FTrustRules, FromTables)
NOT_SAVED(EconomySim::FTrust, FromTables)
NOT_SAVED(EconomySim::FEvent, HandedOver)
NOT_SAVED(EconomySim::FCharm, WorkedOut)
NOT_SAVED(CashSim::FRules, FromTables)
NOT_SAVED(CashSim::FData, FromTables)
NOT_SAVED(LaunderingSim::FLaws, FromTables)
NOT_SAVED(LaunderingSim::FRules, FromTables)
NOT_SAVED(LaunderingSim::FFrontType, FromTables)
NOT_SAVED(LaunderingSim::FSetup, FromTables)
NOT_SAVED(LaunderingSim::FCashPurchase, HandedOver)
NOT_SAVED(LaunderingSim::FCoverMeter, WorkedOut)
NOT_SAVED(LaunderingSim::FFrontLimit, WorkedOut)
NOT_SAVED(LaunderingSim::FEvent, HandedOver)
NOT_SAVED(LaunderingSim::FSignal, HandedOver)

// The hallway: everyone's day comes from the run's seed and the clock, so it plans the same way again
NOT_SAVED(HallwaySim::FPerson, FromTables)
NOT_SAVED(HallwaySim::FRoutine, FromTables)
NOT_SAVED(HallwaySim::FVisit, FromTables)
NOT_SAVED(HallwaySim::FReaction, FromTables)
NOT_SAVED(HallwaySim::FSetup, FromTables)
NOT_SAVED(HallwaySim::FStay, WorkedOut)
NOT_SAVED(HallwaySim::FPlannedVisit, WorkedOut)
NOT_SAVED(HallwaySim::FCue, WorkedOut)
NOT_SAVED(HallwaySim::FCaller, WorkedOut)
NOT_SAVED(HallwaySim::FScene, HandedOver)

// Heat and the case file
NOT_SAVED(HeatSim::FEventRow, FromTables)
NOT_SAVED(HeatSim::FLevelRow, FromTables)
NOT_SAVED(HeatSim::FRules, FromTables)
NOT_SAVED(HeatSim::FResponseRules, FromTables)
NOT_SAVED(HeatSim::FData, FromTables)
NOT_SAVED(HeatSim::FHourConditions, HandedOver)
NOT_SAVED(HeatSim::FHourReport, HandedOver)
NOT_SAVED(HeatSim::FBreakdown, WorkedOut)
NOT_SAVED(CaseSim::FRules, FromTables)
NOT_SAVED(CaseSim::FEvidenceRow, FromTables)
NOT_SAVED(CaseSim::FFeedRow, FromTables)
NOT_SAVED(CaseSim::FWarrantRow, FromTables)
NOT_SAVED(CaseSim::FChargeRow, FromTables)
NOT_SAVED(CaseSim::FData, FromTables)
NOT_SAVED(CaseSim::FHourReport, HandedOver)
NOT_SAVED(CaseSim::FSearch, HandedOver)
NOT_SAVED(CaseSim::FSearchResult, HandedOver)
NOT_SAVED(CaseSim::FFiledCharge, HandedOver)
NOT_SAVED(CaseSim::FArrestReport, HandedOver) // booking and court are a later release: what they keep of it, they save
NOT_SAVED(CaseSim::FDiscoveryLine, WorkedOut)
NOT_SAVED(CaseSim::FBreakdown, WorkedOut)

// The crew
NOT_SAVED(CrewSim::FRules, FromTables)
NOT_SAVED(CrewSim::FRoleRow, FromTables)
NOT_SAVED(CrewSim::FHireRow, FromTables)
NOT_SAVED(CrewSim::FLoyaltyRow, FromTables)
NOT_SAVED(CrewSim::FMistakeRow, FromTables)
NOT_SAVED(CrewSim::FSkillCurve, FromTables)
NOT_SAVED(CrewSim::FData, FromTables)
NOT_SAVED(CrewSim::FEvent, HandedOver)
NOT_SAVED(CrewSim::FCount, HandedOver)
NOT_SAVED(CrewSim::FSignal, HandedOver)

// The road
NOT_SAVED(RoadSim::FRules, FromTables)
NOT_SAVED(RoadSim::FPlaceRow, FromTables)
NOT_SAVED(RoadSim::FReasonRow, FromTables)
NOT_SAVED(RoadSim::FAnswerRow, FromTables)
NOT_SAVED(RoadSim::FVehicleRow, FromTables)
NOT_SAVED(RoadSim::FData, FromTables)
NOT_SAVED(RoadSim::FEvent, HandedOver)
NOT_SAVED(RoadSim::FHeld, WorkedOut) // the server counts it from the items, which their own containers save
NOT_SAVED(RoadSim::FLoad, WorkedOut)
NOT_SAVED(RoadSim::FSeen, HandedOver)
NOT_SAVED(RoadSim::FStopEnd, HandedOver)
NOT_SAVED(RoadSim::FRunEnd, HandedOver)
NOT_SAVED(RoadSim::FStopCase, HandedOver)

// Skills and getting caught
NOT_SAVED(SkillSim::FContent, FromTables)
NOT_SAVED(SkillSim::FRules, FromTables)
NOT_SAVED(SkillSim::FSource, FromTables)
NOT_SAVED(SkillSim::FMilestone, FromTables)
NOT_SAVED(SkillSim::FData, FromTables)
NOT_SAVED(SkillSim::FCarryover, FromTables)
NOT_SAVED(SkillSim::FPractice, HandedOver)
NOT_SAVED(SkillSim::FProgress, WorkedOut)
NOT_SAVED(SkillSim::FPerks, WorkedOut)
NOT_SAVED(SkillSim::FLampSetup, HandedOver)
NOT_SAVED(SkillSim::FOutlook, WorkedOut)
NOT_SAVED(SkillSim::FHarvestGuess, WorkedOut)

// The playtest log
NOT_SAVED(SessionSim::FLine, "it is a line of the session log, which is a file of its own")
NOT_SAVED(SessionSim::FLog, "it is the session log read back, which is a file of its own")

// The save code
NOT_SAVED(SaveSim::FEconomySave, SaveParts)
NOT_SAVED(SaveSim::FRegularsSave, SaveParts) // CaptureRegulars fills it from FEconomy, which is on the saved list
NOT_SAVED(SaveSim::FRegularSave, SaveParts)
NOT_SAVED(SaveSim::FRoadNames, FromTables)
NOT_SAVED(SaveSim::FSectionId, SaveParts)
NOT_SAVED(SaveSim::FSection, SaveParts)
NOT_SAVED(SaveSim::FChange, SaveParts)
NOT_SAVED(SaveSim::FLoadReport, SaveParts)
