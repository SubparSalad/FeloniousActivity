// Every struct of the simulation is on one of the two lists below: saved, with every value it
// holds, or not saved, with the reason that loses nothing. SaveCoverageTests.cpp changes each
// saved value in turn and checks that it comes back from the save. Tools/check-saves.py checks
// that no struct is missing here, so a new system can't be forgotten.
//
// You added a struct to a model and a check sent you here:
//   - It remembers something the player would miss after closing the game: save it (Saving.md,
//     "Adding a section"), list its values with SAVE_FIELDS in the order it declares them, and
//     put one in the examples in SaveSamples.h.
//   - Anything else: add NOT_SAVED with one of the reasons, or a reason of its own, and its values.
//
// You added a value to a struct that isn't saved: does it remember something from one call to the
// next? Then the struct has to be saved after all. If not, add the value to its line.
//
// One value of a saved struct that a save shouldn't hold gets LEFT_OUT and the reason. What a
// component in Unreal holds is at the end of this file.

#pragma once

#include "Room/SeatModel.h"
#include "SaveCoverage.h"

#include "Audio/SoundscapeModel.h"
#include "Case/CaseModel.h"
#include "Crafting/CraftModel.h"
#include "Crafting/CraftTrail.h"
#include "Crafting/RecipeLearning.h"
#include "Crafting/RecipeNotebook.h"
#include "Crew/CrewModel.h"
#include "Crew/CrewSignals.h"
#include "Custody/CaughtKeeps.h"
#include "Custody/CustodyModel.h"
#include "Custody/CustodyPast.h"
#include "Day/BudStory.h"
#include "Day/DayModel.h"
#include "Economy/BiggerBags.h"
#include "Economy/CashBricks.h"
#include "Economy/EconomyModel.h"
#include "Economy/Haggle.h"
#include "Economy/OfferLess.h"
#include "Economy/PreRolls.h"
#include "Economy/RegularsModel.h"
#include "Gear/GearModel.h"
#include "Growing/ClosetPollen.h"
#include "Growing/CrossBook.h"
#include "Growing/GrowLights.h"
#include "Growing/GrowProblems.h"
#include "Growing/GrowRoom.h"
#include "Growing/PlantModel.h"
#include "Growing/PlantModelColumns.h"
#include "Growing/StrainGenetics.h"
#include "Growing/StrainGeneticsColumns.h"
#include "Hallway/DoorLine.h"
#include "Hallway/HallwayModel.h"
#include "Heat/HeatModel.h"
#include "Investigator/InvestigatorModel.h"
#include "Laundering/LaunderingModel.h"
#include "Naming/ProductName.h"
#include "UI/SettingsModel.h"
#include "Phone/PhoneFeed.h"
#include "Phone/PhoneLog.h"
#include "Laundering/MoneySignals.h"
#include "Playtest/SessionLog.h"
#include "Progression/Carryover.h"
#include "Progression/RunEnd.h"
#include "Progression/SkillHooks.h"
#include "Progression/SkillModel.h"
#include "Fronts/FrontModel.h"
#include "Property/PropertyModel.h"
#include "Property/PropertyMoney.h"
#include "Rivals/RivalModel.h"
#include "Rivals/RivalStreet.h"
#include "Road/RoadCase.h"
#include "Road/RoadModel.h"
#include "Saving/BankSaveSections.h"
#include "Saving/BrickSaveSections.h"
#include "Saving/CaseSaveSections.h"
#include "Saving/CrewSaveSections.h"
#include "Saving/CustodySaveSections.h"
#include "Saving/DaySaveSections.h"
#include "Saving/DeputySaveSections.h"
#include "Saving/EconomySaveSections.h"
#include "Saving/FrontSaveSections.h"
#include "Saving/GearSaveSections.h"
#include "Saving/GrowRoomSaveSections.h"
#include "Saving/HeatSaveSections.h"
#include "Saving/PhoneSaveSections.h"
#include "Saving/PlayerSaveSections.h"
#include "Saving/PreRollSaveSections.h"
#include "Saving/ProductSaveSections.h"
#include "Saving/RegularsSave.h"
#include "Saving/PropertySaveSections.h"
#include "Saving/RivalSaveSections.h"
#include "Saving/RoadSaveSections.h"
#include "Saving/SaveSections.h"
#include "Saving/SaveStore.h"
#include "Nerve/NerveModel.h"
#include "Storage/StashModel.h"
#include "Sky/SkyModel.h"
#include "Story/LinePicker.h"
#include "Story/ScenePlayer.h"

// ---------------------------------------------------------------------------
// Saved
// ---------------------------------------------------------------------------

// The run and the clock: sections 1 and 2
SAVE_FIELDS(SaveSim::FRunInfoSave, GameRulesRow, SavedByBuild, Seed)
SAVE_FIELDS(SaveSim::FClockSave, GameMinutes)

// The day's notes and the phone's light: section 3
SAVE_FIELDS(SaveSim::FDaySave, Day, Phone, Closet)
SAVE_FIELDS(DaySim::FDay, WokeDay, TipBurnBefore, LegginessBefore, bWokeSoaked, bWatered, bPlantDied, bShorted, bRentPaid)
SAVE_FIELDS(DaySim::FPhone, bLit, BuzzesLeft, NextBuzz)
SAVE_FIELDS(DaySim::FCloset, bDoorOpen, bSwitchOn, bLitThisHour, LampOnHour, LampOffHour)

// The phone's texts and what became of each order: section 4
SAVE_FIELDS(PhoneSim::FLog, Texts, OnTheWay, Cards)
SAVE_FIELDS(PhoneSim::FText, Thread, Minute, Table, Row, Values, Order, bRead)
SAVE_FIELDS(PhoneSim::FValue, Token, Kind, Whole, Grams, Name)
SAVE_FIELDS(PhoneSim::FCard, Order, Customer, Package, AskedPackage, VisitMinute, bOnCredit, Ended, Price)

// Growing: sections 10 to 12
SAVE_FIELDS(SaveSim::FPlantSave, bHasPlant, StrainRow, RulesRow, Plant, Troubles, Genes, LampLightOutput, LampBestDistanceCm, LampBurnDistanceCm,
	LampHeightAboveSoilCm, bLampOn, Line)
SAVE_FIELDS(PlantSim::FPlantLine, Own, Father, Lot) // what a cross is, beside its plant
SAVE_FIELDS(PlantSim::FBred, Strain, Generation)
SAVE_FIELDS(PlantSim::FPlant, Stage, AgeHours, StageHours, Frame, BudGrams, FlowerProgress, Water, RootWetness, Feed, Health, Stress, TipBurn,
	Legginess, GrowthHours, NightHours, NightTrouble, bMaleFlowers, MaleFlowersOpen, LightHistory, LightHistoryNext, LightHoursRecorded, LastWaterScore, LastFeedScore, LastDailyLight, FlowerStatHours,
	FlowerCareSum, FlowerStressSum, FlowerLightSum, TroubleStress, RipenShift)
SAVE_FIELDS(PlantSim::FPlantGenes, bHasGenome, Line, Genome, Evenness, Luck, Scent, bClone, CloneVigor, MotherFatigue, bSexReversed, bSeeded,
	PollinatedAtProgress, Father, bFatherSexReversed)
LEFT_OUT(PlantSim::FPlantGenes, Line, "it is the strain row's own numbers, and PlantSim::RestoreLine puts them back after loading")
SAVE_FIELDS(PlantSim::FGenome, Copies, AutoflowerCopies, ScentCopies, bMale, FounderStability)
SAVE_FIELDS(PlantSim::FPlantTroubles, Level, bShows, SoilPh, Residue)
SAVE_FIELDS(SaveSim::FBatchSave, bHasBatch, RulesRow, Batch, ProductKey)
SAVE_FIELDS(PlantSim::FBatch, Stage, DryGrams, Moisture, PotencyPercent, Care, AromaPotential, Consistency, TrimQuality, DryingHours, DryProgress,
	DaysToDry, DrySmoothnessScore, AromaKeep, MoldDays, CureHours, Taint, CutRipeness, WorstTrouble, WorstTroubleStress, Light, AmberLoss, bOnRail, Touching, Thickness, Sweat, SweatInside, bLidOff, bAired)
SAVE_FIELDS(PlantSim::FQuality, PotencyPercent, Potency, Aroma, Look, Smoothness, Safety, Consistency, Overall, Grade, bReadyToSell, WeightGrams,
	CutRipeness, WorstTrouble, WorstTroubleStress)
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
SAVE_FIELDS(StashSim::FStash, bBuilt, Finish, BuiltAtMinute, Aged, Bags, NextBagId, Cash, Bricks)
SAVE_FIELDS(StashSim::FStoredBag, Id, Bag)

// Pre-rolls: section 26
SAVE_FIELDS(PreRollSim::FPile, Count, Safety)

// Selling and the regulars: sections 30 to 33
SAVE_FIELDS(EconomySim::FEconomy, Minute, Cash, PricePerGram, Customers, Orders, Bills, Today, Yesterday, NextOrderId, RandomState, bEvicted,
	RegularsRandomState, Regulars, OffersRandomState)
SAVE_FIELDS(EconomySim::FCustomerState, Urge, BudgetLeft, bHasTexted, Visits, Haggle, Bigger)
SAVE_FIELDS(EconomySim::FBiggerBag, Package, FairBags, LastScale, bToSay, bBought)
SAVE_FIELDS(EconomySim::FOrder, Id, Customer, Package, Status, bFirstOrder, TextMinute, VisitMinute, LeaveMinute, Bag, AskPrice, OfferPrice,
	MiddlePrice, KnockMinute, bOnCredit, bWaitingSent, bDoorAnswered, bBringIt, PreRolls, Haggle, Offer)
SAVE_FIELDS(EconomySim::FOrderOffer, Asked, Offered, AnswerMinute, Price)
SAVE_FIELDS(EconomySim::FBag, Grams, Grade, Safety, Score, ShownGrams)
SAVE_FIELDS(HaggleSim::FOrderHaggle, Dice, Reason, Open, Text, bReasonTrue, bByWeight, bTurnedDownExtra)
SAVE_FIELDS(HaggleSim::FCustomerHaggle, bRemembersThinBag, LastGrade, LastScore)
SAVE_FIELDS(EconomySim::FBillState, NextDueDay, DaysLate)
SAVE_FIELDS(EconomySim::FDayLedger, Day, MoneyIn, MoneyOut, BagsSold, GramsSold, OrdersTexted, CustomersLost, CashAtEnd, Tips, CreditGiven, CreditRepaid,
	CustomersSick, PreRollsSold)
SAVE_FIELDS(SaveSim::FRegularsSave, RandomState, Regulars) // CaptureRegulars fills it from FEconomy
SAVE_FIELDS(SaveSim::FRegularSave, CustomerRow, Regular)
SAVE_FIELDS(EconomySim::FRegular, Trust, Memories, bHasBought, LastPaidPerGram, LastGrade, Owed, bAskedCreditThisWeek, bIntroduced, IntroducedDay,
	SickMinute, WellDay, SampleMinute, SampleGrade, bElsewhere)
SAVE_FIELDS(EconomySim::FMemory, Event, Minute, Strength, Detail, LastSaidInTextDay, LastSaidAtDoorDay)

// Money washing: section 34
SAVE_FIELDS(LaunderingSim::FMoney, bEnabled, Minute, Bank, Fronts, Deposits, Payments, Visible, Salary, NextBooksMinute)
SAVE_FIELDS(LaunderingSim::FFront, Type, OpenHoursPerWeek, NextOpenHours, Machines, ThisWeek, LastWeek, Debt, SellerOwed, WorkingMachines, ExtraUncountedPoints,
	ExtraWeeklyCosts)
SAVE_FIELDS(LaunderingSim::FBooks, RealSales, CashThroughTill, ExtraSupplies, CustomerSupplies, Reported, Capacity, SupplySupport, TrafficSupport,
	Believable, FixedCosts, Profit, Tax, PaidToOwner, PaidToSeller, OwnerPaidIn, DebtAfter, ClosedAt)
SAVE_FIELDS(LaunderingSim::FDeposit, Minute, Amount, bDayReported, bCountedInFlag)
SAVE_FIELDS(LaunderingSim::FCashPayment, Minute, Amount, Seller, bReported)
SAVE_FIELDS(LaunderingSim::FDated, Minute, Amount)

// Cash bricks: section 35 for the jar's, and inside a stash's own section
SAVE_FIELDS(CashSim::FBrick, Cash, Finish)

// Heat: section 40
SAVE_FIELDS(SaveSim::FHeatSave, RulesRow, Heat)
SAVE_FIELDS(HeatSim::FHeat, Minute, Marks, MarkCount, RandomState, OnceFired, HighestLevel, LastLevel, Today, LifetimeAdded, InspectionAtMinute)
SAVE_FIELDS(HeatSim::FMark, Event, Heat, AddedAtMinute)
SAVE_FIELDS(HeatSim::FDayLog, Day, StartHeat, Added, Visitors, Responses, ResponseCount)

// The player: section 50
SAVE_FIELDS(SaveSim::FPlayerSave, Skills, Recipes, Nerve, Notebook)
SAVE_FIELDS(SkillSim::FSkills, Skills, Day, DoneToday)
SAVE_FIELDS(SkillSim::FSkillState, Xp, Lessons, LastPracticeDay)
SAVE_FIELDS(CraftSim::FKnownRecipe, Recipe, Lesson, Minute)
SAVE_FIELDS(NerveSim::FNerve, Lasting, Jolt, JoltMinute)
SAVE_FIELDS(CraftSim::FNote, Recipe, ByHand, FromNotes, Good, Best, Usual, UsualGrip)

// The case file: section 60
SAVE_FIELDS(CaseSim::FCase, Minute, RandomState, State, CaseNumber, OpenedAtMinute, ColdReviews, Items, ItemCount, NextItemId, FadedAway, Suspect,
	Tied, TiedCount, Warrant, NextWarrantAtMinute, bHasApproved, LastApproved, bSearchedSinceOpen, Arrests, HeatSeen, Searches,
	SearchCount, bWorkedByPlayer)
SAVE_FIELDS(CaseSim::FItem, Id, CaseNumber, Kind, From, FeedIndex, Strength, Grams, Cents, AddedAtMinute, LastAtMinute, Reports, Links, LinkCount,
	Basis, Custody, Excluded, LedBy, bConfirmed, bWithCourt)
SAVE_FIELDS(CaseSim::FLink, Kind, Id)
SAVE_FIELDS(CaseSim::FWarrant, bActive, Type, Place, ApprovedAtMinute, ServeAtMinute, ExpiresAtMinute, bServed)
SAVE_FIELDS(CaseSim::FRuling, Type, Result, Reason, Strength, Needed, Sources, MinSources, Place, Items, Kinds, Weights, ItemCount)
SAVE_FIELDS(CaseSim::FSearchMade, Item, Ruling)
SAVE_FIELDS(InvestigatorSim::FFile, Minute, FirstDay, UsedThroughDay, Trail, TrailCount, ShownRead, PayRead, Stage, CaseNumber, DueMinute,
	NotBeforeMinute, LetterDay, Amount, Explained, bAccountant, SettledMinute, BooksReadMinute)
SAVE_FIELDS(InvestigatorSim::FDay, Day, Shown, Pay)
SAVE_FIELDS(InvestigatorSim::FRead, Minute, Count)

// The crew: section 61
SAVE_FIELDS(CrewSim::FCrew, Minute, Seed, Workers, NextId, HiredOnce, Places, bBossAway, PolicePressure)
SAVE_FIELDS(CrewSim::FWorker, Id, Hire, Role, Status, Left, RandomState, Post, AvailableFrom, ShiftStartHour, WorkDays, WorkWaiting, ShiftsThisWeek,
	Wage, Asking, Earned, Due, DaysLate, bOnPayroll, bCashForDue, bCashForWeek, Xp, MaxSkill, Loyalty, BaseLoyalty, Nerve, Reliability, Honesty,
	Knows, Met, bUndercover, bInformant,
	NextReportAt, HeldUntil, bLawyer, LeftAt, bAngry, Handled, Short, Skimmed)
SAVE_FIELDS(CrewSim::FPlace, Post, QuietWorkers)

// The road: section 62
SAVE_FIELDS(RoadSim::FRoad, Minute, RandomState, Vehicles, NextVehicle, Deliveries, Travelers)
SAVE_FIELDS(RoadSim::FVehicle, Id, Row, Broken, Meters, BreaksAt, TagUntil, InNameOf)
SAVE_FIELDS(RoadSim::FDelivery, Order, Customer, Place, From, Until, State)
SAVE_FIELDS(RoadSim::FTraveler, bOut, LeftAt, Handed, Late, Stops, bDrove, Stop, NoStopBefore, NoKnownStopBefore, Ticketed)
SAVE_FIELDS(RoadSim::FStop, Step, Reason, Reasons, OnTicket, Vehicle, Minutes, Suspicion, bSuspect, bNamedIt, bPattedDown, Load)
SAVE_FIELDS(RoadSim::FHeld, Grams, ProofGrams, Cash, bTools)
SAVE_FIELDS(RoadSim::FLoad, At)

// An arrest: section 63
SAVE_FIELDS(CustodySim::FCustody, Minute, RandomState, Phase, Convictions, bEverMissedCourt, Photo, Lawyer, Docket, Terms, Took, SlotsOnDay, SlotsUsed,
	DayWorkWeek, DayWorkShifts, RentWaitDays, bBeenHome, ToBank, Collected, Sentence, InsideUntil, FineOwed, FineLate, FinePart, FinePaid, FineDueAt)
SAVE_FIELDS(CustodySim::FDocket, CaseNumber, PriorArrests, ArrestedAt, GaveAway, ChargesBail, WorstCharge, Past, bGuessed, bGuessedRight, Answered,
	bAskedForLawyer, bLied, Call, Explained, Route, Bail, Paid, StillToPay, FromBank, FirstDay, CourtDay, bWentInside, bArrestedOnBail, bMissedCourt, SpotSessions,
	WorkDone, bRentPaid, SeenAgain, bLieFound, bRuled, SmallEvent, SmallEventDay)
SAVE_FIELDS(CustodySim::FPast, bHelps, Ties, Speakers)
SAVE_FIELDS(CustodySim::FTerms, Sets, FirstDay, Days, Strikes, LastKept, Breaks, NoticedOnDay, bCallRinging, CallAt, VisitAt, VisitsPlanned)
// The first rival crew: section 64
SAVE_FIELDS(RivalSim::FRivals, Minute, RandomState, PlayerRandomState, DecidedDay, Blocks, Ties, bTakingNew, DaysSelling, DaysIdle, Reliability, Price, PriceOver, StoryDays, Cash, BrokeDays,
	bFolded, TheirStoryDays, bKnowYou, Step, DaysOnStep, Grudge, Respect, Tolerated, LastDone, Pending, Deal, YouLastDid, LastSitDown, bOffered)
SAVE_FIELDS(RivalSim::FBlock, Row, Yours, Theirs, SoldToday, Sold, Level)
SAVE_FIELDS(RivalSim::FTie, Customer, Strikes, LastStrike, bWarned, bAsked, bAway, DaysAway)
SAVE_FIELDS(RivalSim::FPending, Move, Block, Customer, At, bPutOff)
SAVE_FIELDS(RivalSim::FDeal, bOn, DaysKept, DaysLeft, DaysOver, bRenew)
// The one-hour deputy test: section 70, and section 60 again for its two case files
SAVE_FIELDS(DeputySim::FHour, Phase, Shift, BlocksLeft, AsksLeft, Hide, Notice, bMoved, bKnowsSpot, bWorked, bChecked, Items, bCleared, Patience, bLieCaught,
	SecondsLeft, bPartnerSent, bFound, Ending, Random, Files)
LEFT_OUT(DeputySim::FHour, Files, "each is a case file, with a section 60 of its own that is written in the same action (SaveSim::DeputyChanges)")

// Places around town: section 65
SAVE_FIELDS(PropertySim::FProperty, Minute, Places, Home, InsideUntilDay, PayThisWeek, ProvenPay)
SAVE_FIELDS(PropertySim::FPlace, Row, Hold, SinceDay, Deposit, bHoles, Rooms, Searches, NextBillDay, Owed, LateSinceDay, bFeeAdded, OutDay, LoanLeft,
	LoanPerWeek, bStreetMoney, NotBeforeDay)

// Running a front business: section 66
SAVE_FIELDS(FrontSim::FFronts, Minute, RandomState, PlayerRandomState, Shops, AwayUntilDay)
SAVE_FIELDS(FrontSim::FShop, Front, WordPercent, Care, InUse, Broken, Upgrades, Served, TurnedAway, DaysSeen, CareSum, WorkingSum, GivenAway, bPageWritten, WrittenIn,
	bPageFits, News, NextNews, bHeardNext, Ordered, OnTruck, Pile, OnTable, MoppedOn, LintedOn, FoldedOn, FindsSeen, FindsHeld, WeeksClosed, LastClosedOn, LastWeek,
	WaitingSize, WaitingCents, Visit, LastVisitOn, InOrder)
SAVE_FIELDS(FrontSim::FBroken, Machine, Fault, bOld, FixedOn)
SAVE_FIELDS(FrontSim::FLastWeek, Words, FullPercent, News, TurnedAway)
SAVE_FIELDS(FrontSim::FVisit, Step, LetterDay, Day, Asked)
SAVE_FIELDS(FrontSim::FAsked, Question, Answer)

// ---------------------------------------------------------------------------
// Not saved
// ---------------------------------------------------------------------------

inline constexpr char FromTables[] = "it comes from the data tables every time the game loads, so a save can't hold on to old numbers";
inline constexpr char WorkedOut[] = "it is worked out fresh from what is saved whenever it's asked for";
inline constexpr char HandedOver[] = "a call takes it or gives it back at once, and whoever asked acts on it there and then";
inline constexpr char SaveParts[] = "it is a part of the save code itself";

// Growing
// Sound is only a look: each PC plays its own from the clock and what just happened, and a
// loaded game is heard from where it stands (docs/audio/README.md).
NOT_SAVED(AudioSim::FSound, FromTables)
NOT_SAVED(AudioSim::FRules, FromTables)
NOT_SAVED(AudioSim::FCaption, FromTables)
NOT_SAVED(AudioSim::FSetup, FromTables)
NOT_SAVED(AudioSim::FMoment, HandedOver, Hour, Weather, Tension, bQuiet, bClosetOpen, bFrontDoorOpen, bFanOn, bCallerAtDoor)
NOT_SAVED(AudioSim::FLoopState, WorkedOut, Sound, Volume, FadeSeconds)
NOT_SAVED(AudioSim::FPlay, WorkedOut, Sound, Take, Volume, DelaySeconds)
NOT_SAVED(AudioSim::FCaptionStack, WorkedOut, Shown)
NOT_SAVED(AudioSim::FSoundscape, WorkedOut, Data, Rows, On, MusicQuietUntil, Random)

NOT_SAVED(SkySim::FPlace, WorkedOut, Altitude, Azimuth)
NOT_SAVED(SkySim::FAstronomy, WorkedOut, Sun, Moon, MoonLit, bMoonWaxing, SiderealHours)
NOT_SAVED(SkySim::FWeather, WorkedOut, Cloud, Rain, Fog, Storm, Wind)
NOT_SAVED(SkySim::FSights, WorkedOut, bMeteor, bLightning, Aurora, Comet, Rainbow, SatelliteAt)
NOT_SAVED(DaySim::FPhoneRules, FromTables)
NOT_SAVED(DaySim::FHours, FromTables)
NOT_SAVED(DaySim::FWindow, FromTables)
NOT_SAVED(DaySim::FClosetHour, HandedOver, bLampOn, bRoomLight)
NOT_SAVED(DaySim::FSecondPacket, FromTables) // that it came is the strain's entry in FSuppliesSave::Seeds
NOT_SAVED(DaySim::FPot, HandedOver, bPlanted, Plant, LampCm, SeedsLeft) // a look at the pot, made from what the pot's own section saves
NOT_SAVED(DaySim::FBudStory, WorkedOut, BestScore, ScoreAfter, CareShare, TrimQuality, Cut, Trouble) // told from the batch, which is saved
NOT_SAVED(StorySim::FLine, FromTables)
NOT_SAVED(StorySim::FSceneChoice, FromTables)
NOT_SAVED(StorySim::FSceneLine, FromTables)
NOT_SAVED(StorySim::FSceneBook, FromTables, Lines, Held)
NOT_SAVED(StorySim::FOpening, HandedOver, Speaker, Day, bFirstVisit, bLightBag, bRentDay, bLateNight, bRecordPlaying, bOwnHarvest)
NOT_SAVED(StorySim::FFacts, HandedOver, Package, Visit, WindowStart, WindowEnd, Day, RentDay, Offer, Middle, Price, Rent, PerGram, Grams, RememberedGrams,
	RememberedMinutes, ProductName)
NOT_SAVED(PhoneSim::FFeed, HandedOver, Economy, Setup, Lines, ProductName, BagTextDelay, Roll)
NOT_SAVED(StorySim::FMoment, HandedOver, Speaker, Situation, Channel, Feeling, bBeenBefore, bFirstTime, Values)
NOT_SAVED(StorySim::FSaid, HandedOver, Row, Values) // a text's row and values are saved with the phone log
NOT_SAVED(StorySim::FSlot, WorkedOut, Token, bCapital)
NOT_SAVED(StorySim::FLineBook, FromTables, Lines, LastRow) // the rows, and each moment's last one: after a load it may be said once more
NOT_SAVED(DaySim::FBudPrice, WorkedOut, Usual, Best, Lost, Worth, WorthPerGram) // the story above at the street prices of the tables
NOT_SAVED(PlantSim::FStrain, FromTables)
NOT_SAVED(PlantSim::FRules, FromTables)
NOT_SAVED(PlantSim::FLamp, FromTables) // the last one a pot heard about is in FPlantSave, with its height
NOT_SAVED(PlantSim::FLampChain, FromTables)
NOT_SAVED(PlantSim::FGeneticsRules, FromTables)
NOT_SAVED(PlantSim::FStrainLine, FromTables)
NOT_SAVED(PlantSim::FPotInAir, HandedOver, Pot, Air, Plant, Genes) // a view of a pot for one hour's pollen
NOT_SAVED(PlantSim::FTraitColumns, FromTables)
NOT_SAVED(PlantSim::FHungLamp, HandedOver, Lamp, SideCm, HeightAboveSoilCm, SpreadPercent) // a view of a lamp for one hour's light
NOT_SAVED(PlantSim::FLight, WorkedOut, Intensity, Burn)
NOT_SAVED(PlantSim::FLook, WorkedOut, Stage, Size, HeightCm, BudFill, Droop, Yellowing, TipBurn, Legginess, bMaleFlowers, MaleFlowersOpen, bNightLeaves, bWaitingForNight, WaterLevel, ClearShare, CloudyShare, AmberShare, BrownHairShare)
NOT_SAVED(PlantSim::FRoomRules, FromTables)
NOT_SAVED(PlantSim::FProblemRule, FromTables)
NOT_SAVED(PlantSim::FProblemRules, FromTables)
NOT_SAVED(PlantSim::FRemedy, FromTables)
NOT_SAVED(PlantSim::FRoomGear, WorkedOut, LampWatts, bLampOn, GearWatts, CoolingWatts, Airflow, bDoorOpen) // from the lamp and the gear that is running, which save themselves
NOT_SAVED(PlantSim::FRoomPot, HandedOver, Plant, Troubles, Strain, Light, Events, Appeared, Cured)
NOT_SAVED(PlantSim::FSurroundings, WorkedOut, Condition, WaterUse, bRoomLight)
NOT_SAVED(PlantSim::FSigns, WorkedOut, Shape)

// Crafting, gear and the stash
NOT_SAVED(CraftSim::FStep, FromTables)
NOT_SAVED(CraftSim::FRecipe, FromTables)
NOT_SAVED(CraftSim::FRules, FromTables)
NOT_SAVED(CraftSim::FLesson, FromTables)
NOT_SAVED(CraftSim::FCrafter, "SkillSim::CrafterFor makes it from the player's saved skills and Nerve before every craft", SkillXp, Steadiness)
NOT_SAVED(CraftSim::FStepResult, HandedOver, Value, Target, Miss, Score, bPerfect, bHazard)
NOT_SAVED(CraftSim::FCraftResult, HandedOver, StepCount, Steps, ProcessScore, Finish, bHazard, bRuined, OutputAmount, ByproductAmount, WorkMinutes,
	XpGained, Grip, bFromNotes)
NOT_SAVED(CraftSim::FCraftContext, HandedOver, bKnowsRecipe, bAtStation, bHasTool, InputsOnHand, OrderGrams)
NOT_SAVED(CraftSim::FReveal, WorkedOut, bShowsEdges, bShowsPerfect)
NOT_SAVED(CraftSim::FPage, WorkedOut, bKnown, Made, Best, Usual, GoodOnesToGo, FromNotes, WorkMinutes, bToolShowsSigns, Learned)
NOT_SAVED(CraftSim::FTrailEvent, HandedOver, Type, Amount, HeatEvent) // trim it leaves on the table is a thing in the room: whatever comes to hold that saves it
NOT_SAVED(GearSim::FWear, FromTables)
NOT_SAVED(StashSim::FRules, FromTables)
NOT_SAVED(StashSim::FSpotRow, FromTables)
NOT_SAVED(StashSim::FData, FromTables)
NOT_SAVED(StashSim::FSpot, WorkedOut, SizeLiters, SmellReductionPercent, Concealment)
NOT_SAVED(NerveSim::FRules, FromTables)
NOT_SAVED(NerveSim::FEventRow, FromTables)
NOT_SAVED(NerveSim::FBandRow, FromTables)
NOT_SAVED(NerveSim::FData, FromTables)
NOT_SAVED(StashSim::FFound, HandedOver, bFound, Bags, ProductGrams, Cash)

// Selling and money washing
NOT_SAVED(EconomySim::FRules, FromTables)
NOT_SAVED(EconomySim::FPackageSize, FromTables)
NOT_SAVED(EconomySim::FCustomer, FromTables)
NOT_SAVED(EconomySim::FBill, FromTables)
NOT_SAVED(EconomySim::FSetup, FromTables)
NOT_SAVED(EconomySim::FTrustEventRule, FromTables)
NOT_SAVED(EconomySim::FTrustRules, FromTables)
NOT_SAVED(EconomySim::FTrust, FromTables)
NOT_SAVED(EconomySim::FEvent, HandedOver, Type, Minute, OrderId, Customer, Package, Bill, Amount, Asked, Grams, VisitMinute, bFirstVisit, Line, BagLine,
	MemoryLine, TrustEvent, TrustChange, Friend, bOnCredit, TrustLevel, MemoryDetail, Count, bAway, Offer, Reason, bByText, bFoundAtHome, AskedPackage)
NOT_SAVED(EconomySim::FCharm, WorkedOut, BetterPriceShare, ReferralBonus)
NOT_SAVED(CashSim::FRules, FromTables)
NOT_SAVED(CashSim::FData, FromTables)
NOT_SAVED(HaggleSim::FReason, FromTables)
NOT_SAVED_OTHER(HaggleSim::TWord, "it is a word of the haggling tables next to the value it stands for, fixed in the code")
NOT_SAVED(HaggleSim::FRules, FromTables)
NOT_SAVED(HaggleSim::FPerson, FromTables)
NOT_SAVED(HaggleSim::FData, FromTables)
NOT_SAVED(HaggleSim::FDice, WorkedOut, Push, Where, Bluff, Reason, Hold, Extra, Notice) // from the order's one number, FOrderHaggle::Dice
NOT_SAVED(HaggleSim::FMoment, HandedOver, Ask, Usual, Limit, bByText, bFirstOrder, bOnCredit, bAlreadyPushed, bCouldPushByText, bByWeight, bFairBag, bRemembersThinBag,
	bBoughtSincePayday, Forced, DaysToPayday, Visits, Grade, LastGrade, Score, LastScore)
NOT_SAVED(HaggleSim::FPush, HandedOver, bPushes, Reason, bTrue, Offer, WalkPush)
NOT_SAVED(HaggleSim::FHandover, HandedOver, OrderedGrams, UsualGrams, ChargedGrams, TrueGrams, ToleranceGrams, bSawItWasThin, bPaidWhatItWeighs, bLetThemHaveIt, bReasonWasTrue,
	bTurnedDownExtra)
NOT_SAVED(HaggleSim::FAftermath, HandedOver, bFoundOutAtHome, Urge, ExtraWantUsed, ThinBag)
NOT_SAVED(OfferLessSim::FPerson, FromTables)
NOT_SAVED(BiggerBagSim::FRules, FromTables)
NOT_SAVED(BiggerBagSim::FPerson, FromTables)
NOT_SAVED(BiggerBagSim::FStep, HandedOver, State, bSteppedUp)
NOT_SAVED(PreRollSim::FRules, FromTables)
NOT_SAVED(PreRollSim::FData, FromTables)
NOT_SAVED(LaunderingSim::FLaws, FromTables)
NOT_SAVED(LaunderingSim::FRules, FromTables)
NOT_SAVED(LaunderingSim::FFrontType, FromTables)
NOT_SAVED(LaunderingSim::FSetup, FromTables)
NOT_SAVED(LaunderingSim::FCashPurchase, HandedOver, Amount, Seller, bSellerReports, bVisible)
NOT_SAVED(LaunderingSim::FCoverMeter, WorkedOut, Explained, Visible, Gap, GapShare, Band)
NOT_SAVED(LaunderingSim::FFrontLimit, WorkedOut, Capacity, SupplySupport, TrafficSupport, Believable, ReportedSoFar, Room)
NOT_SAVED(LaunderingSim::FEvent, HandedOver, Type, Minute, Front, Amount)
NOT_SAVED(LaunderingSim::FSignal, HandedOver, Signal, Minute, Size, AmountCents, Link, LinkId)

// Naming a product: the list comes from DT_RefusedNames, and a check's answer is used once. The name that was accepted is saved with the product
NOT_SAVED(NameSim::FRefused, FromTables)
NOT_SAVED(NameSim::FRefusedList, FromTables)
NOT_SAVED(NameSim::FChecked, WorkedOut, Verdict, Name, RefusedBy)

// The settings screen's rules: what the player changed lives in SG_Settings, a save of its own, never in the run's
NOT_SAVED(SettingsSim::FSetting, FromTables)
NOT_SAVED(SettingsSim::FOption, FromTables)
NOT_SAVED(SettingsSim::FSetup, FromTables)
NOT_SAVED(SettingsSim::FTuning, "the numbers the widgets hold, the same for every run", ReadBaseSeconds, ReadCharactersPerSecond, SoundCaptionSeconds,
	ArmedSeconds, KeepSettingsSeconds, HintLearnedAfter, SmallPixels, BodyPixels, CaptionPixels, TitlePixels)
NOT_SAVED_OTHER(FValues, "the player's settings, which SG_Settings keeps as a map of its own")
NOT_SAVED_OTHER(FHintsSeen, "hints the player has finished with, which SG_Settings keeps too")
NOT_SAVED(SettingsSim::FTrial, "a ten second question on this PC, undone if the screen closes", bActive, UndoAt, Before)
NOT_SAVED(SettingsSim::FHold, "a finger on a button, gone when it lifts", bUsing, bArmed, ArmedUntil, Target, Kind)

// The hallway: everyone's day comes from the run's seed and the clock, and both are saved (sections 1 and 2), so it plans the same way again
NOT_SAVED(HallwaySim::FPerson, FromTables)
NOT_SAVED(HallwaySim::FRoutine, FromTables)
NOT_SAVED(HallwaySim::FVisit, FromTables)
NOT_SAVED(HallwaySim::FReaction, FromTables)
NOT_SAVED(HallwaySim::FSetup, FromTables)
NOT_SAVED(HallwaySim::FStay, WorkedOut, Routine, From, To)
NOT_SAVED(HallwaySim::FPlannedVisit, WorkedOut, Visit, Minute)
NOT_SAVED(HallwaySim::FCue, WorkedOut, Cue, Minute)
NOT_SAVED(HallwaySim::FFigure, WorkedOut, Order, Person, Post, Behind, bThere, bLeaving, VisitMinute, LeaveMinute, SteppedUp, KnocksPlayedTo)
NOT_SAVED(HallwaySim::FDoorLine, WorkedOut, Figures, bFollowed)
NOT_SAVED(HallwaySim::FCaller, WorkedOut, Id, Person, VisitMinute, LeaveMinute)
NOT_SAVED(HallwaySim::FScene, HandedOver, WaitedMinutes, Smell, NoiseDb, Others, bGrowInSight, bPolice, bKnock)

// Heat and the case file
NOT_SAVED(HeatSim::FEventRow, FromTables)
NOT_SAVED(HeatSim::FLevelRow, FromTables)
NOT_SAVED(HeatSim::FRules, FromTables)
NOT_SAVED(HeatSim::FResponseRules, FromTables)
NOT_SAVED(HeatSim::FData, FromTables)
NOT_SAVED(HeatSim::FHourConditions, HandedOver, SmellInHallway, LightLeak, NoiseDb, bFoilInWindow)
NOT_SAVED(HeatSim::FHourReport, HandedOver, Heat, Level, PreviousLevel, bNewDay, Response, ResponseLevel, bInspectionNow, bDayEnded, Yesterday)
NOT_SAVED(HeatSim::FBreakdown, WorkedOut, Total, ByEvent, ByWitness)
NOT_SAVED(InvestigatorSim::FRules, FromTables)
NOT_SAVED(InvestigatorSim::FData, FromTables)
NOT_SAVED(InvestigatorSim::FReport, HandedOver, Sign, Amount, DueMinute, ItemId)
NOT_SAVED(CaseSim::FRules, FromTables)
NOT_SAVED(CaseSim::FEvidenceRow, FromTables)
NOT_SAVED(CaseSim::FFeedRow, FromTables)
NOT_SAVED(CaseSim::FWarrantRow, FromTables)
NOT_SAVED(CaseSim::FChargeRow, FromTables)
NOT_SAVED(CaseSim::FData, FromTables)
NOT_SAVED(CaseSim::FHourReport, HandedOver, Strength, Line, PreviousLine, State, bReview, bCaseOpened, bCaseWentCold, Confirmed, LabResults, Rulings,
	RulingCount, bServeWarrant, ServeType, ServePlace, bWarrantExpired, Whisper, bWhisperTrue)
NOT_SAVED(CaseSim::FSearch, HandedOver, Basis, Place, ProductGrams, CashCents, bGrowFound, bPackagingFound, bPhoneFound, bNotebookFound)
NOT_SAVED(CaseSim::FSearchResult, HandedOver, SearchItem, Found, FoundCount, bUsedWarrant, bThrownOut, bEmpty, bCanArrest, Caught)
NOT_SAVED(CaseSim::FFiledCharge, HandedOver, Charge, Severity, BailCents, Evidence, bAwaitingLab)
NOT_SAVED(CaseSim::FArrestReport, HandedOver, CaseNumber, Minute, bHeld, Strength, Line, TrackStrength, Charges, ChargeCount, BailCents,
	CashSeizedCents, AssetsMarkedCents, GramsSeized, GramsBought, TopKinds, TopCount, bByWarrant, Warrant, Challengeable, ChallengeableCount,
	ItemsToCourt, FadedAway, PriorArrests, Caught) // CustodySim::Book keeps what it needs of it, and saves that
NOT_SAVED(CaseSim::FDiscoveryLine, WorkedOut, Item, Kind, Source, From, FeedIndex, Day, Reports, StrengthNow, Grams, Cents, Basis, Custody, Excluded,
	LedBy, Informant, bConfirmed, bAwaitingLab)
NOT_SAVED(CaseSim::FBreakdown, WorkedOut, Total, ByKind, BySource, Sources, CorroborationTimes)
NOT_SAVED(CaseSim::FCourtFile, WorkedOut, Split, bInFile)
NOT_SAVED(CaseSim::FCourtRuling, HandedOver, Before, After, Fell, FellCount)

// An arrest
NOT_SAVED(CustodySim::FRules, FromTables)
NOT_SAVED(CustodySim::FCallRow, FromTables)
NOT_SAVED(CustodySim::FRouteRow, FromTables)
NOT_SAVED(CustodySim::FRuleRow, FromTables)
NOT_SAVED(CustodySim::FSpotRow, FromTables)
NOT_SAVED(CustodySim::FWorkRow, FromTables)
NOT_SAVED(CustodySim::FLawyerRow, FromTables)
NOT_SAVED(CustodySim::FDealRow, FromTables)
NOT_SAVED(CustodySim::FLadderRow, FromTables)
NOT_SAVED(CustodySim::FFactorRow, FromTables)
NOT_SAVED(CustodySim::FEventRow, FromTables)
NOT_SAVED(CustodySim::FData, FromTables)
NOT_SAVED(CustodySim::FHelpers, WorkedOut, bFriend, bSafetyNet, bCrew) // who is playing, and who works for them
NOT_SAVED(CustodySim::FFile, HandedOver, Case, Data)
NOT_SAVED(CustodySim::FEvent, HandedOver, Type, Minute, Index, Number, Rule, Kind, Amount, Before, After, bHelped, bGuilty, From, To)
NOT_SAVED(CustodySim::FBailSheet, WorkedOut, Charges, ForPriors, ForMissedCourt, OffForTies, Total)
NOT_SAVED(CustodySim::FRouteOffer, WorkedOut, Why, Now, Later, Back)
NOT_SAVED(CustodySim::FView, WorkedOut, Times, Points)
NOT_SAVED(CustodySim::FStep, WorkedOut, Factor, Rungs)
NOT_SAVED(CustodySim::FSentence, WorkedOut, Steps, StepCount, AddsUpTo, Rung, Row)
NOT_SAVED(CustodySim::FSentenceAsk, WorkedOut, WorstCharge, Charges, Convictions, ViewPoints, DealRungs, bArrestedOnBail, bLostInCourt)
NOT_SAVED(CustodySim::FDealOffer, WorkedOut, Why, RungsDown, Sentence)
NOT_SAVED(CustodySim::FKnown, "the story keeps these with its own state, and what counted is copied into FPast at the booking", bHelps, Talked)
NOT_SAVED(CustodySim::FHoldings, HandedOver, Economy, Setup, JarBricks, Bags, Stash, StashData, Money, MoneySetup, Crew, CrewData, Property, PropertyData, Fronts, FrontData, bSomebodyStillHome)
NOT_SAVED(CustodySim::FLost, HandedOver, JarCash, StashCash, CleanMoney, Bags, Grams, Regulars, Crew, bFoundStash)
NOT_SAVED(CustodySim::FHeard, HandedOver, Economy, Crew, Property, Fronts)

// The crew
NOT_SAVED(CrewSim::FRules, FromTables)
NOT_SAVED(CrewSim::FRoleRow, FromTables)
NOT_SAVED(CrewSim::FHireRow, FromTables)
NOT_SAVED(CrewSim::FLoyaltyRow, FromTables)
NOT_SAVED(CrewSim::FMistakeRow, FromTables)
NOT_SAVED(CrewSim::FSkillCurve, FromTables)
NOT_SAVED(CrewSim::FData, FromTables)
NOT_SAVED(CrewSim::FEvent, HandedOver, Type, Minute, Worker, Role, Post, Amount, Lost, Cents, Mistake, HeatEvent, HeatTimes, Reason, bEarly)
NOT_SAVED(CrewSim::FCount, HandedOver, Result, Handled, Short, ShortPercent, NormalPercent)
NOT_SAVED(CrewSim::FSignal, HandedOver, Signal, Minute, Size, Grams, Worker, Post, Met, bInside, bOnPayroll)

// The road
NOT_SAVED(RoadSim::FRules, FromTables)
NOT_SAVED(RoadSim::FPlaceRow, FromTables)
NOT_SAVED(RoadSim::FReasonRow, FromTables)
NOT_SAVED(RoadSim::FAnswerRow, FromTables)
NOT_SAVED(RoadSim::FVehicleRow, FromTables)
NOT_SAVED(RoadSim::FData, FromTables)
NOT_SAVED(RoadSim::FEvent, HandedOver, Type, Minute, Order, Customer, Vehicle, Reason)
NOT_SAVED(RoadSim::FSeen, HandedOver, Vehicle, bLightsOn, bPhoneInHand, bSpeeding, bCheckpoint, bSuspect, bCarKnown)
NOT_SAVED(RoadSim::FStopEnd, HandedOver, bOver, Reason, OnTicket, Ticket, bWarning, Vehicle, bPlateRun, bPattedDown, Search, FoundIn, Grams, Cash,
	bTools, bLosesCar, bPassed, bClears, Minutes)
NOT_SAVED(RoadSim::FRunEnd, HandedOver, Result, Minutes, Handed, Late, Stops, bDrove, bClean)
NOT_SAVED(RoadSim::FStopCase, HandedOver, bArrest, bThrownOut, Record)

// The first rival crew
NOT_SAVED(RivalSim::FRules, FromTables)
NOT_SAVED(RivalSim::FCrewRow, FromTables)
NOT_SAVED(RivalSim::FBlockRow, FromTables)
NOT_SAVED(RivalSim::FStepRow, FromTables)
NOT_SAVED(RivalSim::FMoveRow, FromTables)
NOT_SAVED(RivalSim::FDealRow, FromTables)
NOT_SAVED(RivalSim::FStandingRow, FromTables)
NOT_SAVED(RivalSim::FLevelRow, FromTables)
NOT_SAVED(RivalSim::FData, FromTables)
NOT_SAVED(RivalSim::FEvent, HandedOver, Type, Minute, Step, Before, Level, Move, Block, Customer, At, Days, bByThem)
NOT_SAVED(RivalSim::FRegular, WorkedOut, Customer, Block, Trust, Friends) // from the selling model's regulars, who save themselves
NOT_SAVED(RivalSim::FAround, WorkedOut, PlayersOnline, Regulars)
NOT_SAVED(RivalSim::FVisit, HandedOver, How, Block, Customer, Trust)
NOT_SAVED(RivalSim::FBlockPage, WorkedOut, Whose, Yours, Theirs, bTheirHome, bWalkable)
NOT_SAVED(RivalSim::FResident, "the game fills it in when it starts: nobody moves house", Block, bNamed)

// Places around town
NOT_SAVED(PropertySim::FRules, FromTables)
NOT_SAVED(PropertySim::FRoute, FromTables)
NOT_SAVED(PropertySim::FPlaceRow, FromTables)
NOT_SAVED(PropertySim::FRoomRow, FromTables)
NOT_SAVED(PropertySim::FData, FromTables)
NOT_SAVED(PropertySim::FStanding, WorkedOut, Customers, Contacts, Engineering) // from the customers, the contacts and the skills, which save themselves
NOT_SAVED(PropertySim::FQuote, WorkedOut, Now, Money, PerWeek, PaidAheadWeeks, Deposit, Back, Loan, PayNeeded)
NOT_SAVED(PropertySim::FGives, WorkedOut, PlantSpots, CrewSlots, StashLevel, PowerLimitWatts, ParkingSpaces, Rooms, RoomsToFit)
NOT_SAVED(PropertySim::FEvent, HandedOver, Type, Minute, Row, Cents, Day, Why, Money)
NOT_SAVED(PropertySim::FPurse, "it only points at the jar and the bank, which save themselves", Cash, Money, Setup, Signals)

// Running a front business
NOT_SAVED(FrontSim::FKind, FromTables)
NOT_SAVED(FrontSim::FChoreRow, FromTables)
NOT_SAVED(FrontSim::FFaultRow, FromTables)
NOT_SAVED(FrontSim::FFindRow, FromTables)
NOT_SAVED(FrontSim::FRegularRow, FromTables)
NOT_SAVED(FrontSim::FNewsRow, FromTables)
NOT_SAVED(FrontSim::FQuestionRow, FromTables)
NOT_SAVED(FrontSim::FUpgradeRow, FromTables)
NOT_SAVED(FrontSim::FVisitRules, FromTables)
NOT_SAVED(FrontSim::FData, FromTables)
NOT_SAVED(FrontSim::FEvent, HandedOver, Type, Minute, Front, Index, Count, Cents, Day, bByYou, bAudit)
NOT_SAVED(FrontSim::FWorld, "it only points at the tables and at the bank, which saves itself", Data, Money, Setup)
NOT_SAVED(FrontSim::FPage, WorkedOut, bCanWrite, InTheBoxes, SoapFor, Line, BoxesInBack, MostBoxes, BoxPrice, BoxWashes, SellerOwed)
NOT_SAVED(FrontSim::FRoom, WorkedOut, bOpen, People, Machines, Working, Free, Pile, OnTable, Shine, bBagsOnShelf)
// The one-hour deputy test
NOT_SAVED(DeputySim::FRules, FromTables)
NOT_SAVED(DeputySim::FLeadRow, FromTables)
NOT_SAVED(DeputySim::FClaimRow, FromTables)
NOT_SAVED(DeputySim::FSpotRow, FromTables)
NOT_SAVED(DeputySim::FHideRow, FromTables)
NOT_SAVED(DeputySim::FData, FromTables)
NOT_SAVED(DeputySim::FNews, HandedOver, Card, bCantUse, bHolds, bCleared, bTell, bTalk, bLie, bLawyer, bFound, bWentDark, bOver)
NOT_SAVED(DeputySim::FAnswer, HandedOver, Ruling, bThin, Notes, NoteCount)
NOT_SAVED(DeputySim::FPage, WorkedOut, Ending, bCleared, bMissed, Verdict, Argued, bSearchFell, Court, Sentence)

// Skills and getting caught
NOT_SAVED(SkillSim::FContent, FromTables)
NOT_SAVED(RunEndSim::FRunCardRules, FromTables)
NOT_SAVED(RunEndSim::FRunTally, "no save section yet: it comes with the card in the game, and until then nothing keeps a tally", Earned, Bags, Grams,
	CustomersLost, RentsPaid, LateNights, Harvests, BestScore, BestGrade)
NOT_SAVED(RunEndSim::FRunCard, WorkedOut, Ending, Day, Stars, bKeptRoom, bGoodBud, bEarnedEnough, RentsPaid, RentsDue, LateNights, EarnedUSD, TargetUSD,
	CashUSD, Harvests, BestScore, GoodScore, BestGrade, Bags, Grams, CustomersLost, LeftGrams)
NOT_SAVED(RunEndSim::FKeptCard, "no save section yet: it comes with the card in the game, beside the tally", bTaken, Card)
NOT_SAVED(SkillSim::FRules, FromTables)
NOT_SAVED(SkillSim::FSource, FromTables)
NOT_SAVED(SkillSim::FMilestone, FromTables)
NOT_SAVED(SkillSim::FData, FromTables)
NOT_SAVED(SkillSim::FCarryover, FromTables)
NOT_SAVED(SkillSim::FPractice, HandedOver, Skill, Xp, LevelBefore, LevelAfter)
NOT_SAVED(SkillSim::FProgress, WorkedOut, Level, Into, Needs)
NOT_SAVED(SkillSim::FPerks, WorkedOut, ThirstWarningHours, TroubleWarningHours, HarvestGuessError, BetterPriceShare, ReferralBonus)
NOT_SAVED(SkillSim::FLampSetup, HandedOver, Lamp, HeightAboveSoilCm, bOn)
NOT_SAVED(SkillSim::FOutlook, WorkedOut, HoursToThirst, HoursToBurn, HoursToRot)
NOT_SAVED(SkillSim::FHarvestGuess, WorkedOut, bKnows, Grams)

// The playtest log
NOT_SAVED(SessionSim::FLine, "it is a line of the session log, which is a file of its own", RealMs, GameMinute, Player, Kind, Details)
NOT_SAVED(SessionSim::FLog, "it is the session log read back, which is a file of its own", Lines, LineNumbers, Problems, bCutOff, bReadable)

// The save code
NOT_SAVED(SaveSim::FEconomySave, SaveParts)
NOT_SAVED(SaveSim::FRoadNames, FromTables)
NOT_SAVED(SaveSim::FFrontNames, FromTables)
NOT_SAVED(SaveSim::FCustodyNames, FromTables)
NOT_SAVED(SaveSim::FDeputyNames, FromTables)
NOT_SAVED(SaveSim::FRivalNames, FromTables)
NOT_SAVED(SaveSim::FFieldWriter, SaveParts)
NOT_SAVED(SaveSim::FFieldReader, SaveParts)
NOT_SAVED(SaveSim::IStorage, SaveParts)
NOT_SAVED(SaveSim::FSaveStore, SaveParts)
NOT_SAVED(SaveSim::FSectionId, SaveParts)
NOT_SAVED(SaveSim::FSection, SaveParts)
NOT_SAVED(SaveSim::FChange, SaveParts)
NOT_SAVED(SaveSim::FLoadReport, SaveParts)

// ---------------------------------------------------------------------------
// Things that aren't a struct
// ---------------------------------------------------------------------------

// Who is in the room and who holds what (Room/SeatModel.h): only for as long as people are playing.
NOT_SAVED(SeatSim::FRoster, "who is in the room is whoever is there now; a run opens with everybody up", bIn, bLyingDown, IdleMs, LeftMs)
NOT_SAVED(SeatSim::FHolds, "nobody is holding anything when a game is opened again", By)

NOT_SAVED_OTHER(PlantSim::TNumberColumn, "it says which column of a table goes into which number")
NOT_SAVED_OTHER(FBytes, "it is the bytes of the save themselves")
NOT_SAVED_OTHER(Counter, "it gives every open save a number of its own, so a second copy of the game is noticed")
NOT_SAVED_OTHER(TimeSkipper, "the debug room's hook to the clock, set again each time the game loads")
NOT_SAVED_OTHER(List, "the debug room's list of what fa.Look shows, filled again each time the game loads")

// ---------------------------------------------------------------------------
// The parts in Unreal: what each component holds, apart from its settings in the editor
// ---------------------------------------------------------------------------
// Only Tools/check-saves.py reads these, since the tests are built without Unreal. A component
// should keep what it remembers in one model from the lists above, and little else.

UNREAL_SAVES(UPlantGrowthComponent, Model, bHasPlant, Lamp, LampHeightAboveSoilCm, bLampOn)
UNREAL_FORGETS(UPlantGrowthComponent, "it comes from the data tables, or is worked out again from the model", Look, ModelStrain, ModelRules, bRowsLoaded)
UNREAL_FORGETS(UPlantGrowthComponent, "it only matters while the game is open", bToldAboutLamp, bSaveRead, bKeepSaveUntouched, SaveRun, TestClockTimer, OnHourPassed)
UNREAL_FORGETS(UPlantGrowthComponent, "a look into the closet is forgotten if the game closes within the same game hour, until Unreal's day is saved (DaySim::FCloset keeps it)", bRoomLightThisHour)

UNREAL_FORGETS(UPlantGrowthComponent, "a lamp flicked on and off is forgotten if the game closes within the same game hour, under a minute of play", bLampCameOn)
UNREAL_FORGETS(UPlantGrowthComponent, "it says what this Begin Play did, and the next one works it out again", bRestored)

UNREAL_SAVES(UGameClockComponent, Minute, Seed)
UNREAL_FORGETS(UGameClockComponent, "it comes from the data tables", RealMinutesPerGameDay)
UNREAL_FORGETS(UGameClockComponent, "it is under a game minute, less than a second of play", Part)
UNREAL_FORGETS(UGameClockComponent, "it only matters while the game is open", bRunning, bStarted, bKeepSaveUntouched, SaveRun)

UNREAL_SAVES(UProductBatchComponent, Model, ModelRulesRow, ModelProduct, bHasBatch)
UNREAL_FORGETS(UProductBatchComponent, "it comes from the data tables, or is worked out again from the model", View, ModelRules)
UNREAL_FORGETS(UProductBatchComponent, "it only matters while the game is open", bKeepSaveUntouched, SaveRun, TestClockTimer)
UNREAL_FORGETS(UProductBatchComponent, "it says what this Begin Play did, and the next one works it out again", bRestored)

UNREAL_SAVES(UWeighingComponent, Random, BaggiesLeft, Bags)
UNREAL_FORGETS(UWeighingComponent, "the buds on the pan never left their tray or jar, so a load finds the pan empty and every gram where it came from", Pan)
UNREAL_FORGETS(UWeighingComponent, "it comes from the data tables, or is worked out again from the pan and the bags", View, ModelRules, ModelStep, StepGrams, SmellReductionPercent, bRowsLoaded)
UNREAL_FORGETS(UWeighingComponent, "bags are numbered anew each time the game starts", LastBagId)
UNREAL_FORGETS(UWeighingComponent, "it only matters while the game is open", bSealing, bKeepSaveUntouched, SaveRun)

UNREAL_SAVES(UEconomyComponent, Model)
UNREAL_FORGETS(UEconomyComponent, "it comes from the data tables, or is worked out again from the model", View, Setup, bRowsLoaded)
UNREAL_FORGETS(UEconomyComponent, "it only matters while the game is open", bKeepSaveUntouched, SaveRun, TestClockTimer, OnModelEvents)

UNREAL_SAVES(UPhoneComponent, Log)
UNREAL_FORGETS(UPhoneComponent, "it comes from the data tables, or is worked out again from the log", Texts, Cards, Economy, Book, Rules, BagTextDelay)
UNREAL_FORGETS(UPhoneComponent, "it only matters while the game is open: an unread text lights the phone again after loading", Light, Dice, SaveRun, bLoaded, bKeepSaveUntouched, OnChanged, OnBuzz)

UNREAL_FORGETS(FCommand, "it is a console command for testing, not part of the game", Command)
UNREAL_FORGETS(UVoiceLineSubsystem, "it is the sound playing right now and what fa.Look says about it", Current, StopTimer, Result)
NOT_SAVED_OTHER(VoiceReadout, "it adds the voice's line to what fa.Look shows, again each time the game loads")
UNREAL_FORGETS(URoomSoundBook, "it comes from the data tables and the recordings on this computer, read again each time the game starts", Hands, RulesTable, Set, RecordingsFolder, Recordings, Samples)
UNREAL_FORGETS(URoomSoundBook, "which creak comes next and which take was last is only heard, and the next evening may sound different", Scape, Random, LastTake)

UNREAL_FORGETS(USaveGameSubsystem, "it is the save itself while it is open", Storage, Store, LoadReport, OpenFolder, bLoadAttempted,
	bReportedOpenedElsewhere, ActionDepth, PendingChanges, WriteFrame, WritesThisFrame, bSaidManyWrites)
UNREAL_FORGETS(FSaveActionScope, "it lasts for one action", Save)

// The settings are the player's and not the run's: they have a small file of their own (PlayerSettings.h).
UNREAL_SAVES(USettingsSave, Values, HintsSeen)
UNREAL_SAVES(UPlayerSettings, Values, HintsSeen)
UNREAL_FORGETS(UPlayerSettings, "it comes from the data tables", Setup, Words, OptionWords)
UNREAL_FORGETS(UPlayerSettings, "it only matters while the game is open: a window nobody said yes to goes back when the game closes", Trial, Slot, Pc, OnChanged)
UNREAL_FORGETS(UPlayerSettings, "closing the game writes what still waits, and the next start asks the window itself", Writing, HandedToPc)
UNREAL_FORGETS(USaveGameSubsystem, "it counts the Delete Saves of this session, so what began play before one can't save over the new run; the next start counts from nothing again", RunNumber, OldRunWritesRefused)
