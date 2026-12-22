#!/usr/bin/env python3
"""Checks the game's data tables (the CSV files under Data/) before Unreal imports them.

Unreal matches each CSV column to a property of the table's row struct by name,
so a typo in a header, an empty number or a stray "$" makes an import fail or
quietly load a zero. This script catches those mistakes, and a few design rules,
while they are still easy to fix.

What it checks:
  1. Every CSV under Data/ reads as UTF-8, has a header, the same number of cells
     on every row, and unique, non-empty row names (the first column).
  2. The tables listed in TABLES below have exactly the expected columns, and
     every cell holds the right kind of value: a whole number, a number, True or
     False, or one of a fixed list of words.
  3. Links between tables point at rows that exist, such as a customer's
     UsualOrder naming a row in DT_PackageSizes, and no row points at a row that
     only arrives in a later demo version.
  4. Design rules, such as every customer being an adult (content rule 5), a
     crafting step's perfect band sitting inside its window, or the character
     creator's rules (Data/Character/README.md).

Tables from other systems (for example Data/Story/ or the plant tables) get the
general checks in step 1 only. The number columns of DT_CraftRules are checked by
the simulation tests (bash Tools/test-sim.sh), the same way as the plant tables.
The progression tables in Data/Progression get steps 2 to 4 here; their design rules
are in check_progression below, and docs/progression.md explains them. The custody
tables in Data/Custody are checked the same way, in check_custody
(docs/after-the-arrest.md); Tools/caught.py plays them and checks their promises.
So are the crew tables in Data/Crew, in check_crew (docs/crew.md), and the road
tables in Data/Road, in check_road (docs/vehicles.md).
The rival crews in Data/Rivals are checked in check_rivals (docs/rivals.md);
Tools/turf.py plays them. The invented products in Data/Products are checked in
check_products (docs/products.md); Tools/products.py plays them.

Run it from anywhere:  python3 Tools/check-data.py
Tools/check-repo.sh runs it too, so GitHub checks every push.
Only the Python standard library is used.
"""

import csv
import io
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"

ROW_NAME = re.compile(r"^[A-Za-z][A-Za-z0-9_]*$")
NUMBER = re.compile(r"^-?\d+(\.\d+)?$")
WHOLE = re.compile(r"^-?\d+$")

# Column kinds:
#   ("int", lo, hi)    whole number in [lo, hi]
#   ("num", lo, hi)    number in [lo, hi]
#   ("bool",)          True or False
#   ("enum", [...])    one of the listed words
#   ("name",)          a row name style word, or None
#   ("text",)          any text, may be empty
VERSION = ("int", 1, 6)
MONEY = ("num", 0, 100000)
PERCENT = ("num", 0, 100)
SHARE = ("num", 0, 1)
WEEKDAYS = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
SCENTS = ["Any", "PepperyCitrus", "EarthyPine", "FruityHerbal"]
EFFECTS = [
    "None", "Airflow", "AutoLightSchedule", "BlocksLightLeak", "CoolingWatts",
    "CureCapacityGrams", "DoorSecurity", "HangDrying", "RevealsClimate",
    "RevealsPh", "RevealsTrichomes", "ScaleStepGrams", "SeesVisitor", "WaterQuality",
    "Concealment",
]
GRADES = ["Exotic", "Loud", "Good", "Mids", "Shake"]
# Heat events, witnesses and responses each need code in the heat model
# (Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatModel.h). A new one is
# a job for Claude: the name goes there and here in the same commit.
HEAT_EVENTS = [
    "SaleAtDoor", "VisitorAtNight", "ExtraVisitor", "NewFaceAtDoor", "SmellLeak", "LightLeakHour",
    "NoiseHour", "PowerBillSpike", "GrowWasteInTrash", "DeliverySeesGrow", "LandlordSmellsGrow",
    "RepairmanSeesGrow", "CustomerInTrouble", "UndercoverSale", "LoudWork", "SmokeAlarm",
]
WITNESSES = ["Neighbor", "Landlord", "Police", "Utility", "DeliveryDriver", "Repairman"]
RESPONSES = ["None", "NeighborComment", "InspectionNotice", "PatrolSlowsDown", "PoliceKnock", "WarningEnding"]
# Things a regular can remember, each raised by code in the regulars' memory
# (Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/RegularsModel.h). A new one
# is a job for Claude: the name goes there and here in the same commit.
TRUST_EVENTS = [
    "FairWeight", "LightBag", "HeavyBag", "OnTime", "Late", "MissedMeeting", "BetterThanUsual",
    "WorseThanUsual", "PriceBelowUsual", "PriceAboveUsual", "GaveCredit", "RefusedCredit",
    "SoldBadBatch", "SlowReply", "NoReply", "SentAway",
]
BARKS = "Story/DT_Barks.csv"
# The case file's names (Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseModel.h).
# An evidence kind needs code that adds it, so a new one is a job for Claude:
# the name goes there and here in the same commit. Charges are data only.
CASE_RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5"]
CASE_SOURCES = [
    "TipLine", "Complaint", "Witness", "Records", "Police", "Informant", "Undercover", "Physical", "Digital", "Financial",
]
CASE_TRACKS = ["Street", "Money"]
CASE_EVIDENCE = [
    "NeighborTip", "SmellComplaint", "WitnessStatement", "UtilityRecords", "TrashPull", "PatrolSighting",
    "CustomerTalks", "UndercoverBuy", "PlainView", "SearchRecord", "ProductSeized", "GrowSeized",
    "PackagingSeized", "CashSeized", "PhoneSeized", "LargeCashReport", "StructuringFlag", "BigCashPurchase",
    "FrontAudit", "NetWorthGap", "KnownAssociates", "CrewArrest", "CrewStatement", "CrewTip",
]
CASE_LINES = ["None", "ReasonableSuspicion", "ProbableCause", "BeyondReasonableDoubt"]
CASE_WARRANTS = ["Search", "Arrest"]
# The money model's signals (Public/Laundering/MoneySignals.h), which DT_CaseFeeds turns into evidence.
CASE_MONEY_SIGNALS = ["LargeCashReport", "StructuringFlag", "BigCashPurchase", "FrontDoesntAddUp", "LifestyleGap"]
# The crew model's signals (Public/Crew/CrewSignals.h), which DT_CaseFeeds turns into evidence too.
CASE_CREW_SIGNALS = ["SeenWithYou", "CrewArrested", "CrewTalked", "CrewTipped"]
# What getting caught means (CaseSim::ECaught, after None). Each is a column of
# DT_CaughtCarryover, so the carryover code can pick its column by name.
CASE_CAUGHT = ["Warning", "Raid", "Bail", "Jail", "Prison"]
CRAFT_FAMILIES = ["Product", "Build", "Repair", "Kitchen", "Lab"]
CRAFT_SKILLS = ["None", "PostHarvest", "Engineering", "Chemistry"]
# Controls a crafting step can score. Weight is a measurement; the rest are performed.
CRAFT_CONTROLS = ["Weight", "Trim", "Force", "Finish", "Time"]
MAX_RECIPE_STEPS = 4
# Laws the money model applies, the Rule column of DT_MoneyLaws. Each needs code in
# Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h (ELaw).
MONEY_LAWS = ["CashDepositReport", "Structuring", "CashPurchaseReport", "IncomeTax"]
# The crew (Data/Crew, docs/crew.md). Each role, loyalty event and way of leaving needs code in
# Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/CrewModel.h. A new one is a job for Claude:
# the name goes there and here in the same commit. Hires and mistakes are data only.
CREW_ROLES = [
    "Runner", "Lookout", "Trimmer", "Grower", "Attendant", "Accountant", "Handyman", "Driver", "Cook", "Breeder",
    "Enforcer", "Manager",
]
CREW_LOYALTY = [
    "PaidOnTime", "MissedPayday", "StillOwed", "PaidUp", "Underpaid", "RaiseGiven", "Promoted", "Overworked",
    "HelpedOut", "CaughtStealing", "WronglyAccused", "RaidAtWork", "BailedOut", "LawyerPaid", "LeftInside",
    "BossCaught", "Fired",
]
MAX_HIRES = 48
MAX_MISTAKES = 64
# The road (Data/Road, docs/vehicles.md). Every name here needs code in Plugins/FeloniousSim/Source/
# FeloniousSim/Public/Road/RoadModel.h, in the same order. A new one is a job for Claude: the name
# goes there and here in the same commit. Vehicles and answers are data only.
ROAD_PLACES = ["OnYou", "Bag", "Loose", "Trunk", "Compartment"]
ROAD_REASONS = [
    "KnownToPolice", "ExpiredTag", "BrokenTailLight", "BrokenHeadlight", "NoLightsAtNight", "PhoneAtWheel", "Speeding",
    "LateNight", "Checkpoint",
]
ROAD_KINDS = ["Case", "Paper", "Fault", "Habit", "Hour", "Place"]
ROAD_APPLIES = ["Anyone", "Ride", "Car"]
ROAD_QUESTIONS = ["Why", "Where", "Look"]
ROAD_EFFECTS = ["None", "NamesReason", "Consents", "Refuses"]
MAX_STOP_ANSWERS = 32
MAX_VEHICLE_ROWS = 16
# Presets of the one-room demo. Money washing, the case file, the crew and the road stay switched off in them.
DEMO_PRESETS = ["VersionOne", "FullDemo"]

# Progression (Data/Progression, docs/progression.md).
# Release: when the full game first uses a row, in roadmap order. Version is the demo
# version (1 to 6) that loads it, or 0 for rows the 14-day demo never loads.
RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later"]
RELEASE = ("enum", RELEASES)
DEMO_VERSION = ("int", 0, 6)
# The stage each demo version folds into (docs/roadmap.md, "Later one-room demo versions").
VERSION_FOLDS = {1: "Stage1", 2: "Stage2", 3: "Stage3", 4: "Stage3", 5: "Stage3", 6: "Stage4"}
SKILL_GROUPS = ["Grow", "Make", "Street", "Business", "Law"]
XP_KINDS = ["Event", "Recipe", "Study", "Lesson", "Teach"]
SKILLS_GROW_FROM_VERSION = 4  # the first demo version where skills grow (docs/progression.md)
MILESTONE_EFFECTS = [
    "RevealInfo", "EarlierWarning", "BetterEstimate", "BetterPrice", "FasterWork", "FewerFailures",
    "DialogueOption", "MoreReferrals", "UnlockRoute", "CanTeach",
]
# Effects that are a yes or no: their Amount is 0. The rest need an Amount above 0.
FLAG_EFFECTS = ["RevealInfo", "DialogueOption", "UnlockRoute", "CanTeach"]
REQ_KINDS = [
    "None", "Cash", "Clean", "Skill", "Contact", "Owns", "Customers", "WeeklySales",
    "Arrests", "Record", "DaysInside", "DaysClean", "Background", "Visits",
]
GRANT_KINDS = ["Equipment", "Recipe", "Room", "Product", "Vehicle", "Crew", "Front", "Territory", "Service", "Path"]
ROUTES = ["People", "Practice", "Purchase", "Milestone"]
MONEY_KINDS = ["None", "Dirty", "Clean", "Either"]
CASE_AGENCIES = ["None", "Sheriff", "CityNarcotics", "StateBureau", "FederalTaskForce"]
STORY_ACTS = ["Prologue", "Act1", "Act2", "Act3", "Act4", "Act5", "Ending"]
BACKGROUND_AXES = ["Place", "Money", "Tie"]
SAFETY_NETS = ["None", "OneSmallBond", "BailOnce", "PrivateLawyer"]
TRAIT_EFFECTS = [
    "None", "NerveGain", "WitnessMemory", "WakeHourShift", "StartingDebtUSD", "TalkRisk",
    "LifestyleHeat", "StartingArrests",
]
OUTCOMES = ["Warning", "Raid", "Bail", "Jail", "Prison", "NewName", "Season", "NextRun"]
# The people outside the door (Data/Hallway, docs/people-at-the-door.md). The words the
# hallway model acts on, in the same order as Plugins/FeloniousSim/Source/FeloniousSim/
# Public/Hallway/HallwayModel.h: a new one needs code, so it's a job for Claude.
HALL_FROM = ["Stairs", "Unit4A"]
HALL_WAITS = ["Behind", "Stairs", "Home"]
HALL_DAYS = [
    "Daily", "Weekdays", "Weekend", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday",
]
HALL_PLACES = ["Home", "Asleep", "Out", "Peephole", "Hallway", "Street"]
HALL_CAUSES = [
    "StoryDay", "RentDue", "DebtDue", "NeighborComment", "InspectionNotice", "PatrolSlowsDown", "PoliceKnock",
    "WarningEnding", "InspectionDay", "ExtraVisitor", "PatrolSlowed", "KnockPassed", "PipeBurst",
]
HALL_MOODS = ["Any", "Friendly", "NotFriendly"]
HALL_SPOTS = ["Door", "UnderDoor", "Inside", "Street"]
HALL_NO_ANSWER = ["Leaves", "Note", "Tomorrow", "OwnKey"]
HALL_TRIGGERS = ["Waited", "Smell", "Noise", "Others", "GrowInSight", "Police", "Knock"]
# Movements the visitor Blueprint plays. Each is a pose or a short animation to make, so
# the list is short on purpose. The model never reads these.
HALL_GESTURES = [
    "None", "ChecksWatch", "CountsEnvelopes", "CoversNose", "DarkensPeephole", "DogSniffs", "GoesHome",
    "HoldsCat", "KnocksOnWall", "LeansOnWall", "LooksAtDoors", "LooksAtPeephole", "LooksPastYou", "NodsHello",
    "OpensOnChain", "PutsToolboxDown", "ReadsCard", "ReadsClipboard", "SitsOnFloor", "SniffsAir", "StandsStill", "TalksOnRadio",
    "WaitsOnStairs", "WalksOff", "WritesItDown",
]

# The world past the one-room demo (Data/World, docs/world/README.md).
RISK_ZONES = ["Low", "Medium", "High"]
# Building kits: the modular sets a block is built from (docs/world/build-plan.csv sizes them).
WORLD_KITS = ["Walkup", "Shopfront", "Terrace", "Slab", "Shed", "Civic", "Strip", "Cottage", "Farm"]
PLACE_KINDS = [
    "Shop", "Food", "Bar", "Bank", "Medical", "School", "Worship", "Park", "Transit", "Crossing", "Home",
    "Police", "Custody", "Court", "Parole", "Government", "Gang", "Casino",
]
PROPERTY_KINDS = ["Home", "Front", "Garage", "GrowSite", "Stash", "Land"]
TENURES = ["Rent", "Buy", "Either", "Assigned"]
# Where a property's opening price lives. One price for one thing (docs/progression.md):
# Here is this table, Unlock is DT_Unlocks, FrontType is DT_FrontTypes, Bills is DT_Bills.
PRICE_SOURCES = ["None", "Here", "Unlock", "FrontType", "Bills"]
RELEASE_OR_NEVER = ("enum", RELEASES + ["Never"])
MAP_METERS = ("num", -10000, 10000)

EVENT_TAG = re.compile(r"^[A-Z][A-Za-z]*(\.[A-Z][A-Za-z]*)+$")
# Content rule 3: using product never pays, so no practice comes from it.
NO_PRACTICE_FROM = ("Use.", "Consume.", "Smoke.", "Dose.", "High.", "Product.Used")
SKILL_LEVEL = ("int", 0, 10)

# After an arrest (Data/Custody, docs/after-the-arrest.md). Each phone effect, place and
# kind below is a word the custody code will know, so a new one is a job for Claude.
CUSTODY_PHASES = ["Custody", "Court", "Prison"]
CUSTODY_PLACES = ["Home", "Van", "BookingHall", "HoldingCell", "InterviewRoom", "Courtroom", "PrisonIntake",
                  "PrisonUnit", "Street"]
PHONE_EFFECTS = ["LawyerEarly", "BondReady", "HomeKept", "MoneyOffer", "ExtraQuestions", "RentWaits",
                 "FriendHelps", "CrewRunsThings", "Comfort", "Nothing"]
ROUTE_NEEDS = ["Nothing", "Friend", "SafetyNet", "Crew"]
# The situations rules can belong to: a way out on bail, or a sentence served at home.
RULE_SETS = ["bPaidInFull", "bBond", "bSupervised", "bProgram", "bProbation", "bHouseArrest", "bParole"]
WORK_KINDS = ["Appointment", "Noticed"]
SENTENCE_KINDS = ["Free", "Program", "Fine", "Probation", "HouseArrest", "County", "Prison"]
FACTOR_KINDS = ["Start", "Add"]
CUSTODY_FACTORS = ["MoreCharges", "Prior", "ArrestedOnBail", "GoodView", "BadView", "LostInCourt"]
CUSTODY_WHERE = ["BailWeek", "County", "Prison", "Parole"]
TRADE_SHELVES = ["Canteen", "Swap", "Contraband"]
# Phone numbers the player dials are from the block kept for fiction (555-0100 to 555-0199).
PHONE_NUMBER = re.compile(r"^555-01\d\d$")
REAL_MINUTES = ("num", 0, 600)
HOUR = ("int", 0, 23)
DAY_OF_WEEK_ON_BAIL = ("int", 0, 31)
ANY_PRIORS = 99   # MaxPriors that lets everyone in

TABLES = {
    "Core/DT_GameRules.csv": {
        "DemoVersion": VERSION,
        "PlantRules": ("name",),
        "CraftRules": ("name",),
        "SkillRules": ("name",),
        "MoneyRules": ("name",),
        "CaseRules": ("name",),
        "CrewRules": ("name",),
        "RoadRules": ("name",),
        "RealMinutesPerGameDay": ("num", 0.5, 240),
        "StartDayOfWeek": ("enum", WEEKDAYS),
        "WakeUpHour": ("int", 0, 23),
        "NightStartHour": ("int", 0, 23),
        "NightEndHour": ("int", 0, 23),
        "DemoLengthDays": ("int", 0, 365),
        "StartingCashUSD": MONEY,
        "StarterStrain": ("name",),
        "StarterSeedCount": ("int", 0, 20),
        "PlayerMinPricePerGramUSD": MONEY,
        "PlayerMaxPricePerGramUSD": MONEY,
        "StartingPricePerGramUSD": MONEY,
        "OrderTextFirstHour": ("int", 0, 23),
        "FirstTextBeforeHour": ("int", 0, 23),
        "VisitFirstHour": ("int", 0, 23),
        "DoorWaitMinutes": ("int", 1, 1440),
        "EvictionDaysLate": ("int", 0, 30),
        "FrontedProductGrams": ("num", 0, 1000),
        "FrontedDebtUSD": MONEY,
        "FrontDueDay": ("int", 0, 365),
        "ContactBuysPerGramUSD": MONEY,
        "ContactOuncePriceUSD": MONEY,
        "ContactPriceRisePercent": PERCENT,
        "MaxVisitorsPerDay": ("int", 0, 100),
        "NightNoiseLimitDb": ("num", 0, 120),
        "PowerSpikePercent": ("num", 0, 1000),
        "CircuitLimitWatts": ("num", 0, 100000),
        "MovingUpSavingsUSD": MONEY,
        "Notes": ("text",),
    },
    "Economy/DT_Customers.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Age": ("int", 18, 99),
        "Occupation": ("text",),
        "Profile": ("enum", ["Occasional", "Regular", "Heavy"]),
        "UsualOrder": ("name",),
        "OrdersPerWeek": ("num", 0, 14),
        "FirstDay": ("int", 1, 365),
        "PaysPerGramUSD": MONEY,
        "HaggleLimitPerGramUSD": MONEY,
        "WalkAwayChanceAtLimit": SHARE,
        "LightBagToleranceGrams": ("num", 0, 28),
        "WeeklyBudgetUSD": MONEY,
        "PayDay": ("enum", WEEKDAYS),
        "PreferredScent": ("enum", SCENTS),
        "PotencyWeight": SHARE,
        "AromaWeight": SHARE,
        "LookWeight": SHARE,
        "PriceElasticity": ("num", 0, 5),
        "MeetingWindowHours": ("num", 0, 24),
        "StartingTrust": PERCENT,
        "ReferralChancePerWeek": SHARE,
        "AsksForCreditChance": SHARE,
        "TalkRisk": SHARE,
        "FakeBillChance": SHARE,
        "ReferredBy": ("name",),
        "bIsUndercover": ("bool",),
        "Notes": ("text",),
    },
    "Economy/DT_PackageSizes.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Grams": ("num", 0.1, 1000),
        "StreetPriceUSD": MONEY,
        "Notes": ("text",),
    },
    "Economy/DT_GradePrices.csv": {
        "Version": VERSION,
        "PriceMultiplier": ("num", 0, 10),
        "Notes": ("text",),
    },
    "Economy/DT_Seeds.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "PriceUSD": MONEY,
        "SoldBy": ("enum", ["None", "Online", "Plumber"]),
        "FemaleChancePercent": PERCENT,
        "ScentFamily": ("enum", SCENTS[1:]),
        "ShopBlurb": ("text",),
        "Notes": ("text",),
    },
    "Economy/DT_Bills.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "PaidTo": ("text",),
        "FixedAmountUSD": MONEY,
        "PricePerUnitUSD": MONEY,
        "Unit": ("name",),
        "BaselineUnitsPerDay": ("num", 0, 10000),
        "IntervalDays": ("int", 1, 365),
        "FirstDueDay": ("int", 1, 365),
        "GraceDays": ("int", 0, 30),
        "LateFeeUSD": MONEY,
        "Notes": ("text",),
    },
    "Economy/DT_TrustEvents.csv": {
        "Version": VERSION,
        "TrustChange": ("num", -100, 100),
        "WordOfMouth": ("num", -1, 1),
        "HalfLifeDays": ("num", 0.1, 365),
        "OrderLine": ("name",),
        "DoorLine": ("name",),
        "Notes": ("text",),
    },
    "Economy/DT_TrustRules.csv": {
        "Version": VERSION,
        "MaxMemories": ("int", 1, 100),
        "ForgetBelow": ("num", 0, 100),
        "LineMinStrength": ("num", 0, 100),
        "LineCooldownDays": ("int", 1, 365),
        "OnTimeMinutes": ("int", 0, 1440),
        "WaitingTextMinutes": ("int", 0, 1440),
        "ReplyWithinMinutes": ("int", 0, 1440),
        "OrdersAtZeroTrust": ("num", 0, 10),
        "OrdersAtFullTrust": ("num", 0, 10),
        "StopsOrderingBelowTrust": PERCENT,
        "PayAtZeroTrust": ("num", 0, 10),
        "PayAtFullTrust": ("num", 0, 10),
        "WalkAwayAtZeroTrust": ("num", 0, 10),
        "WalkAwayAtFullTrust": ("num", 0, 10),
        "TipFromTrust": PERCENT,
        "TipChanceAtFullTrust": SHARE,
        "TipPercent": PERCENT,
        "ReferralFromTrust": PERCENT,
        "ReferralAtFullTrust": ("num", 0, 10),
        "ReferralTrustShare": SHARE,
        "CreditFromTrust": PERCENT,
        "WaryBelowStart": PERCENT,
        "LoyalAboveStart": PERCENT,
        "Notes": ("text",),
    },
    "Growing/DT_Equipment.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Brand": ("text",),
        "Category": ("enum", ["Space", "Light", "Airflow", "Container", "GrowMedium", "Watering",
                              "Tool", "Meter", "Packaging", "Storage", "Security", "Room"]),
        "Kind": ("enum", ["Starter", "Consumable", "Tool", "Upgrade", "Built"]),
        "SoldBy": ("enum", ["None", "Online", "Plumber"]),
        "PriceUSD": MONEY,
        "AvailableFromDay": ("int", 1, 365),
        "PowerWatts": ("num", 0, 10000),
        "NoiseDb": ("num", 0, 120),
        "LightOutput": ("num", 0, 1),
        "BestDistanceCm": ("num", 0, 300),
        "BurnDistanceCm": ("num", 0, 300),
        "SmellReductionPercent": PERCENT,
        "PlantSlots": ("int", 0, 100),
        "SizeLiters": ("num", 0, 1000),
        "Uses": ("int", 0, 10000),
        "Effect": ("enum", EFFECTS),
        "EffectAmount": ("num", 0, 10000),
        "Notes": ("text",),
    },
    "Heat/DT_HeatEvents.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "HeatAdded": ("num", 0, 100),
        "FadeDays": ("num", 0.1, 365),
        "NoticedBy": ("enum", WITNESSES),
        "Notes": ("text",),
    },
    "Hallway/DT_HallPeople.csv": {
        "Version": VERSION,
        "ComesFrom": ("enum", HALL_FROM),
        "WalkCmPerSec": ("num", 40, 300),
        "Knock": ("name",),
        "KnockAgainMinutes": ("int", 0, 240),
        "IfBusy": ("enum", HALL_WAITS),
        "bPolice": ("bool",),
        "Waits": ("enum", HALL_GESTURES),
        "Leaves": ("enum", HALL_GESTURES),
        "FirstVisitWith": ("name",),
        "Peephole": ("text",),
        "Notes": ("text",),
    },
    "Hallway/DT_HallRoutines.csv": {
        "Version": VERSION,
        "Person": ("name",),
        "Days": ("enum", HALL_DAYS),
        "FromHour": ("num", 0, 24),
        "ToHour": ("num", 0, 24),
        "VaryMinutes": ("int", 0, 60),
        "Place": ("enum", HALL_PLACES),
        "FromHeat": ("name",),
        "Doing": ("text",),
        "Notes": ("text",),
    },
    "Hallway/DT_HallVisits.csv": {
        "Version": VERSION,
        "Person": ("name",),
        "With": ("name",),
        "Cause": ("enum", HALL_CAUSES),
        "Day": ("int", 0, 60),
        "Mood": ("enum", HALL_MOODS),
        "AfterMinutes": ("int", 0, 1440),
        "FromHour": ("num", 0, 24),
        "ToHour": ("num", 0, 24),
        "bTodayOnly": ("bool",),
        "Place": ("enum", HALL_SPOTS),
        "WaitMinutes": ("int", 0, 240),
        "IfNoAnswer": ("enum", HALL_NO_ANSWER),
        "Plays": ("text",),
        "Notes": ("text",),
    },
    "Hallway/DT_HallReactions.csv": {
        "Version": VERSION,
        "Person": ("name",),
        "Trigger": ("enum", HALL_TRIGGERS),
        "AtLeast": ("num", 0, 1000),
        "Where": ("enum", ["Any"] + HALL_PLACES),
        "Priority": ("int", 1, 9),
        "Action": ("enum", HALL_GESTURES),
        "Says": ("name",),
        "Caption": ("text",),
        "Notes": ("text",),
    },
    "Crafting/DT_CraftItems.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Kind": ("enum", ["Product", "Packaging", "Material", "Waste", "Food"]),
        "Unit": ("enum", ["Grams", "Count"]),
        "BoughtAs": ("name",),
        "Notes": ("text",),
    },
    "Crafting/DT_Recipes.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Family": ("enum", CRAFT_FAMILIES),
        "Station": ("name",),
        "Tool": ("name",),
        "Skill": ("enum", CRAFT_SKILLS),
        "Input1": ("name",),
        "Input1Amount": ("num", 0, 1000),
        "Input2": ("name",),
        "Input2Amount": ("num", 0, 1000),
        "Output": ("name",),
        "OutputAmount": ("num", 0, 1000),
        "Byproduct": ("name",),
        "ByproductAmount": ("num", 0, 1000),
        "WorkMinutes": ("num", 0, 1440),
        "QualityFloor": SHARE,
        "Xp": ("num", 0, 1000),
        "Notes": ("text",),
    },
    "Crafting/DT_RecipeSteps.csv": {
        "Version": VERSION,
        "Recipe": ("name",),
        "StepOrder": ("int", 1, MAX_RECIPE_STEPS),
        "DisplayName": ("text",),
        "Control": ("enum", CRAFT_CONTROLS),
        "TargetSource": ("enum", ["Fixed", "Order"]),
        "Target": ("num", 0, 1000),
        "PerfectBand": ("num", 0, 1000),
        "Window": ("num", 0, 1000),
        "HazardBeyond": ("num", 0, 1000),
        "Hazard": ("name",),
        "bHazardRuinsOutput": ("bool",),
        "QualityWeight": ("num", 0, 10),
        "Notes": ("text",),
    },
    "Heat/DT_HeatLevels.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "MinHeat": ("num", 0, 100),
        "ResponseEvent": ("enum", RESPONSES),
        "ChancePerDay": SHARE,
        "bOnlyOnce": ("bool",),
        "Notes": ("text",),
    },
    "Law/DT_CaseRules.csv": {
        "Release": ("enum", CASE_RELEASES),
        "OpenCaseAt": ("num", 0.1, 1000),
        "ColdBelow": ("num", 0, 1000),
        "ColdAfterDays": ("int", 1, 365),
        "ReasonableSuspicionAt": ("num", 0, 10000),
        "ProbableCauseAt": ("num", 0, 10000),
        "BeyondDoubtAt": ("num", 0, 10000),
        "SourceCountsFrom": ("num", 0, 1000),
        "CorroborationPercent": ("num", 0, 200),
        "MaxCorroboratingSources": ("int", 0, len(CASE_SOURCES) - 1),
        "UnconfirmedShare": SHARE,
        "ConfirmsPerDay": ("int", 0, 256),
        "ReviewHour": ("int", 0, 23),
        "LabPendingShare": SHARE,
        "RetryWarrantDays": ("int", 0, 60),
        "ServeHour": ("int", 0, 23),
        "EmptySearchCutPercent": PERCENT,
        "SkippedStepChance": SHARE,
        "SkippedStepShare": SHARE,
        "CustodyGapChance": SHARE,
        "WhisperChancePerDay": SHARE,
        "FalseWhisperChancePerDay": SHARE,
        "Notes": ("text",),
    },
    "Law/DT_CaseEvidence.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Source": ("enum", CASE_SOURCES),
        "Track": ("enum", CASE_TRACKS),
        "Strength": ("num", 0, 1000),
        "MaxStrength": ("num", 0, 1000),
        "FadeDays": ("num", 0, 3650),
        "LabDays": ("int", 0, 60),
        "MergeDays": ("int", 0, 60),
        "bNeedsConfirming": ("bool",),
        "bNeedsOpenCase": ("bool",),
        "bOpensCase": ("bool",),
        "bSeizes": ("bool",),
        "bChainOfCustody": ("bool",),
        "Notes": ("text",),
    },
    "Law/DT_CaseFeeds.csv": {
        "Feed": ("enum", ["Heat", "Money", "Crew"]),
        "Release": ("enum", CASE_RELEASES),
        "Evidence": ("enum", CASE_EVIDENCE + ["None"]),
        "StrengthPerUnit": ("num", 0, 100),
        "Notes": ("text",),
    },
    "Law/DT_CaseWarrants.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "NeedsLine": ("enum", CASE_LINES[1:]),
        "MinSources": ("int", 1, len(CASE_SOURCES)),
        "FreshDays": ("num", 0.1, 365),
        "StaleShare": SHARE,
        "ComeBackShare": ("num", 0.01, 1),
        "ValidDays": ("int", 1, 60),
        "bNamesPlace": ("bool",),
        "MaxItems": ("int", 1, 8),
        "Notes": ("text",),
    },
    "Law/DT_CaseCharges.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Group": ("name",),
        "Track": ("enum", CASE_TRACKS),
        "NeedsEvidence": ("enum", CASE_EVIDENCE + ["None"]),
        "AlsoNeeds": ("enum", CASE_EVIDENCE + ["None"]),
        "MinGrams": ("num", 0, 1000000),
        "MinTrackStrength": ("num", 0, 10000),
        "Severity": ("int", 1, 5),
        "BailUSD": ("num", 0, 10000000),
        "Notes": ("text",),
    },
    "Crew/DT_CrewRules.csv": {
        "Release": ("enum", CASE_RELEASES),
        "PayDayOfWeek": ("enum", WEEKDAYS),
        "PayHour": ("int", 0, 23),
        "PayGraceDays": ("int", 0, 6),
        "MaxCrew": ("int", 1, 16),
        "StateBureauCrew": ("int", 1, 100),
        "QuietWorkersPerPost": ("int", 0, 16),
        "LoyaltyDriftPerWeek": PERCENT,
        "WagePerLevelPercent": PERCENT,
        "RaiseAskPercent": PERCENT,
        "PayrollTaxPercent": PERCENT,
        "TiredAfterShifts": ("int", 1, 7),
        "TiredMistakeTimes": ("num", 1, 100),
        "NoShowMaxChance": SHARE,
        "XpPerShift": ("num", 0, 1000),
        "CarePerLevelPercent": ("num", 0, 10),
        "PromoteAtLevel": SKILL_LEVEL,
        "SkimChancePerShift": SHARE,
        "OwedSkimTimes": ("num", 0, 100),
        "AwaySkimTimes": ("num", 0, 100),
        "ManagerSkimShare": SHARE,
        "AwaySpeedPercent": PERCENT,
        "ManagerSpeedPerLevelPercent": PERCENT,
        "QuitBelowLoyalty": PERCENT,
        "QuitChancePerDay": SHARE,
        "ScaredQuitChancePerDay": SHARE,
        "AngryBelowLoyalty": PERCENT,
        "AngryDays": ("int", 0, 365),
        "TalkChancePerDay": SHARE,
        "AngryTalkTimes": ("num", 0, 100),
        "CashTalkTimes": ("num", 0, 100),
        "StopPressureTimes": ("num", 0, 100),
        "HeldDays": ("int", 1, 60),
        "FlipChancePerDay": SHARE,
        "LawyerFlipShare": SHARE,
        "DroppedChancePerDay": SHARE,
        "InformantReportDays": ("int", 1, 60),
        "CaughtHonestyGain": PERCENT,
        "PoachBaseLoyalty": PERCENT,
        "PoachLoyaltyPerDouble": PERCENT,
        "Notes": ("text",),
    },
    "Crew/DT_CrewRoles.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Skill": ("name",),
        "WorkUnit": ("text",),
        "WorkPerShift": ("num", 0.1, 100000),
        "ShiftHours": ("int", 1, 16),
        "ShiftStartHour": ("int", 0, 23),
        "WagePerShiftUSD": ("num", 1, 100000),
        "SpeedPerLevelPercent": PERCENT,
        "NormalLossPercent": PERCENT,
        "SkimMaxPercent": PERCENT,
        "MistakeChance": SHARE,
        "StopChance": SHARE,
        "CarryGrams": ("num", 0, 100000),
        "KnowsPerShift": SHARE,
        "KnowsMax": SHARE,
        "BailUSD": ("num", 0, 10000000),
        "TurfPresence": ("num", 0, 10),
        "bInside": ("bool",),
        "bPromotionOnly": ("bool",),
        "Blurb": ("text",),
        "Notes": ("text",),
    },
    "Crew/DT_CrewHires.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Character": ("name",),
        "DisplayName": ("text",),
        "Age": ("int", 18, 99),
        "Role": ("enum", CREW_ROLES),
        "Through": ("name",),
        "MinTrust": PERCENT,
        "SkillLevel": SKILL_LEVEL,
        "MaxSkill": SKILL_LEVEL,
        "Loyalty": PERCENT,
        "Nerve": PERCENT,
        "Reliability": PERCENT,
        "Honesty": PERCENT,
        "Spread": ("num", 0, 50),
        "WagePercent": ("num", 1, 1000),
        "bIsUndercover": ("bool",),
        "bRepeats": ("bool",),
        "Blurb": ("text",),
        "Notes": ("text",),
    },
    "Crew/DT_CrewLoyalty.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Change": ("num", -100, 100),
        "SeenByCrew": ("num", -100, 100),
        "Notes": ("text",),
    },
    "Crew/DT_CrewMistakes.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Role": ("enum", CREW_ROLES + ["Any"]),
        "Weight": ("num", 0.1, 1000),
        "LostPercent": PERCENT,
        "HeatEvent": ("enum", HEAT_EVENTS + ["None"]),
        "HeatTimes": ("num", 0, 100),
        "Text": ("text",),
        "Notes": ("text",),
    },
    "Road/DT_RoadRules.csv": {
        "Release": ("enum", CASE_RELEASES),
        "SightMeters": ("num", 0, 1000),
        "PatrolSpeedMps": ("num", 0.1, 50),
        "StopAgainHours": ("int", 1, 168),
        "KnownStopAgainDays": ("int", 0, 60),
        "WindowSeconds": ("int", 0, 120),
        "StopMinutes": ("int", 0, 1440),
        "SearchMinutes": ("int", 0, 1440),
        "RefusedMinutes": ("int", 0, 1440),
        "DogMinutes": ("int", 0, 1440),
        "SuspicionStart": PERCENT,
        "NightSuspicion": PERCENT,
        "KnownSuspicion": PERCENT,
        "FumbleSuspicion": PERCENT,
        "WrongNameSuspicion": PERCENT,
        "WarningChance": SHARE,
        "OverstepChance": SHARE,
        "SmellLimitGrams": ("num", 0.1, 100000),
        "SmellProofShare": SHARE,
        "DogLimitGrams": ("num", 0, 100000),
        "DogChance": SHARE,
        "CashQuestionUSD": ("num", 1, 1000000),
        "LitersPer100Grams": ("num", 0.01, 100),
        "EarlyMinutes": ("int", 0, 1440),
        "LateMinutes": ("int", 0, 1440),
        "TagWarnDays": ("int", 0, 60),
        "TagRenewDays": ("int", 1, 3650),
        "Notes": ("text",),
    },
    "Road/DT_Vehicles.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "TravelMode": ("name",),
        "Unlock": ("name",),
        "StartsWith": ("enum", ROAD_REASONS + ["None"]),
        "TagDays": ("int", 0, 3650),
        "bInYourName": ("bool",),
        "WearTimes": ("num", 0, 100),
        "Blurb": ("text",),
        "Notes": ("text",),
    },
    "Road/DT_CarryPlaces.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Liters": ("num", 0, 100000),
        "bNeedsCar": ("bool",),
        "HandOverSeconds": ("num", 0, 600),
        "SmellShare": SHARE,
        "bInSight": ("bool",),
        "bPatDown": ("bool",),
        "bPatDownInCar": ("bool",),
        "FindChance": SHARE,
        "bCostsCar": ("bool",),
        "Blurb": ("text",),
        "Notes": ("text",),
    },
    "Road/DT_StopReasons.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Kind": ("enum", ROAD_KINDS),
        "AppliesTo": ("enum", ROAD_APPLIES),
        "StopChanceDay": SHARE,
        "StopChanceNight": SHARE,
        "TicketUSD": MONEY,
        "FixUSD": MONEY,
        "FixMinutes": ("int", 0, 1440),
        "ChancePerKm": SHARE,
        "Sign": ("text",),
        "OfficerText": ("text",),
        "Notes": ("text",),
    },
    "Road/DT_StopAnswers.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Question": ("enum", ROAD_QUESTIONS),
        "Effect": ("enum", ROAD_EFFECTS),
        "Suspicion": ("num", -100, 100),
        "NeedsSkill": ("name",),
        "NeedsLevel": SKILL_LEVEL,
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Heat/DT_HeatRules.csv": {
        "InspectionDelayDays": ("int", 0, 30),
        "InspectionHour": ("int", 0, 23),
        "InspectionOdorLimit": ("num", 0.1, 10),
        "InspectionGrowSeenTimes": ("num", 0, 10),
        "KnockHideSeconds": ("num", 5, 300),
        "KnockPassedHeatCutPercent": PERCENT,
        "Notes": ("text",),
    },
    "Progression/DT_Skills.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Group": ("enum", SKILL_GROUPS),
        "DisplayName": ("text",),
        "GrowsBy": ("text",),
        "Gives": ("text",),
        "CrewRole": ("name",),
        "Teacher": ("name",),
        "Notes": ("text",),
    },
    "Progression/DT_SkillRules.csv": {
        "SkillXpScale": ("num", 0, 10),
        "XpFirstLevel": ("num", 1, 100000),
        "XpGrowth": ("num", 1, 5),
        "MaxSkillLevel": ("int", 0, 100),
        "RepeatsBeforeFalloff": ("int", 0, 100),
        "RepeatFalloff": SHARE,
        "SelfTaughtCap": ("int", 0, 100),
        "AboveCapShare": SHARE,
        "LessonCapRaise": ("int", 0, 10),
        "RustAfterDays": ("int", 0, 365),
        "RustPercentPerDay": PERCENT,
        "InsideDaysPerYear": ("int", 0, 365),
        "SkippedSentenceShare": SHARE,
        "Notes": ("text",),
    },
    "Progression/DT_SkillXp.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Skill": ("name",),
        "Kind": ("enum", XP_KINDS),
        "Source": ("text",),
        "Xp": ("num", 0, 1000),
        "TypicalPerDay": ("num", 0, 100),
        "bInside": ("bool",),
        "Notes": ("text",),
    },
    "Progression/DT_SkillMilestones.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Skill": ("name",),
        "Level": ("int", 1, 100),
        "Effect": ("enum", MILESTONE_EFFECTS),
        "Amount": ("num", 0, 1000),
        "Target": ("name",),
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Progression/DT_Contacts.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Character": ("name",),
        "DisplayName": ("text",),
        "Blurb": ("text",),
        "Teaches": ("name",),
        "IntroducedBy": ("name",),
        "MeetReqKind": ("enum", REQ_KINDS),
        "MeetReqTarget": ("name",),
        "MeetReqAmount": MONEY,
        "LessonCostUSD": MONEY,
        "LessonFavor": ("text",),
        "TalkRisk": SHARE,
        "Notes": ("text",),
    },
    "Progression/DT_Unlocks.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Grants": ("name",),
        "GrantKind": ("enum", GRANT_KINDS),
        "GrantRow": ("name",),
        "Route": ("enum", ROUTES),
        "Through": ("name",),
        "Level": SKILL_LEVEL,
        "ReqKind": ("enum", REQ_KINDS),
        "ReqTarget": ("name",),
        "ReqAmount": MONEY,
        "CostUSD": MONEY,
        "MoneyKind": ("enum", MONEY_KINDS),
        "Notes": ("text",),
    },
    "Progression/DT_Rungs.csv": {
        "Order": ("int", 1, 20),
        "Release": RELEASE,
        "DisplayName": ("text",),
        "StoryAct": ("enum", STORY_ACTS),
        "TheJob": ("text",),
        "EntryGrant": ("name",),
        "CaseAgency": ("enum", CASE_AGENCIES),
        "SalesStartPerWeekUSD": ("num", 0, 1000000),
        "SalesFullPerWeekUSD": ("num", 0, 1000000),
        "RampWeeks": ("num", 0, 52),
        "MarginPercent": PERCENT,
        "UpkeepPerWeekUSD": ("num", 0, 1000000),
        "MoveUpUSD": ("num", 0, 1000000),
        "MinWeeks": ("num", 0, 52),
        "TargetStartDay": ("int", 0, 2000),
        "Notes": ("text",),
    },
    "Progression/DT_Pacing.csv": {
        "RealMinutesPerGameDay": ("num", 0.5, 240),
        "AwakeShare": SHARE,
        "BiologySpeed": ("num", 0.1, 100),
        "SkillRules": ("name",),
        "StarterStrain": ("name",),
        "Background": ("name",),
        "bDefaultSolo": ("bool",),
        "bDefaultServer": ("bool",),
        "FirstThousandMinHours": ("num", 0, 1000),
        "FirstThousandMaxHours": ("num", 0, 1000),
        "PlayHoursPerWeek": ("num", 1, 100),
        "Notes": ("text",),
    },
    "Progression/DT_CaughtCarryover.csv": dict(
        [("DisplayName", ("text",))] + [(outcome, PERCENT) for outcome in OUTCOMES] + [("Notes", ("text",))]),
    "Progression/DT_Backgrounds.csv": {
        "Release": RELEASE,
        "Axis": ("enum", BACKGROUND_AXES),
        "DisplayName": ("text",),
        "Gives": ("text",),
        "Costs": ("text",),
        "StartingCashUSD": MONEY,
        "TrustUSD": MONEY,
        "AllowancePerMonthUSD": MONEY,
        "CoverPerMonthUSD": MONEY,
        "SafetyNet": ("enum", SAFETY_NETS),
        "RentMultiplier": ("num", 0.1, 5),
        "WholesaleMultiplier": ("num", 0.1, 5),
        "LifestyleHeatMultiplier": ("num", 0.1, 5),
        "StartingContact": ("name",),
        "StartingRegulars": ("int", 0, 20),
        "StartingGrant": ("name",),
        "Skill1": ("name",),
        "Skill1Level": ("int", 0, 3),
        "Skill2": ("name",),
        "Skill2Level": ("int", 0, 3),
        "Notes": ("text",),
    },
    "Progression/DT_Traits.csv": {
        "Release": RELEASE,
        "Kind": ("enum", ["Perk", "Flaw"]),
        "DisplayName": ("text",),
        "Blurb": ("text",),
        "Skill": ("name",),
        "PracticeMultiplier": ("num", 0.5, 2),
        "StartLevelBonus": ("int", 0, 2),
        "Effect": ("enum", TRAIT_EFFECTS),
        "EffectAmount": ("num", -24, 100000),
        "Notes": ("text",),
    },
    "Progression/DT_Titles.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Stat": ("name",),
        "Comparison": ("enum", ["AtLeast", "AtMost"]),
        "Threshold": ("num", 0, 100000),
        "WindowDays": ("int", 0, 365),
        "MinCount": ("int", 0, 1000),
        "ShownTo": ("enum", ["Customers", "Crew", "Everyone"]),
        "Changes": ("text",),
        "Notes": ("text",),
    },
    "Money/DT_MoneyRules.csv": {
        "Jurisdiction": ("name",),
        "StartingBankUSD": ("num", 0, 100000000),
        "BaseCoverPerMonthUSD": ("num", 0, 100000000),
        "CoverAmberPercent": ("num", 0, 1000),
        "BooksDay": ("enum", WEEKDAYS),
        "BooksHour": ("int", 0, 23),
        "Notes": ("text",),
    },
    "Money/DT_MoneyLaws.csv": {
        "Rule": ("enum", MONEY_LAWS),
        "Jurisdiction": ("name",),
        "bInForce": ("bool",),
        "AmountUSD": ("num", 0, 100000000),
        "WindowHours": ("int", 0, 8784),
        "Percent": PERCENT,
        "Notes": ("text",),
    },
    "Money/DT_FrontTypes.csv": {
        "DisplayName": ("text",),
        "PriceUSD": ("num", 0, 100000000),
        "TypicalWeeklySalesUSD": ("num", 1, 100000000),
        "StandardOpenHoursPerWeek": ("int", 1, 168),
        "StandardMachines": ("int", 1, 1000),
        "MaxMachines": ("int", 1, 1000),
        "MachinePriceUSD": ("num", 0, 100000000),
        "SupplyCostPercent": ("num", 0.1, 100),
        "UncountedTradePercent": PERCENT,
        "WeeklyFixedCostsUSD": ("num", 0, 100000000),
        "Notes": ("text",),
    },
    "Custody/DT_CustodyRules.csv": {
        "Release": RELEASE,
        "BailWeekDays": ("int", 1, 31),
        "AppointmentsPerDay": ("int", 1, 6),
        "FirstDayAppointments": ("int", 0, 6),
        "OddJobPayUSD": MONEY,
        "BailPerPriorPercent": ("num", 0, 1000),
        "BailMissedCourtPercent": ("num", 0, 1000),
        "BailPerTiePercent": PERCENT,
        "BailMaxTiesPercent": PERCENT,
        "GuiltyAtProbableCausePercent": PERCENT,
        "GuiltyAtBeyondDoubtPercent": PERCENT,
        "GuiltyMinPercent": PERCENT,
        "GuiltyMaxPercent": PERCENT,
        "ViewPointsPerRung": ("int", 1, 20),
        "ViewMaxRungsDown": ("int", 0, 5),
        "ViewRungUpBelow": ("int", -20, 0),
        "StrikesToRevoke": ("int", 1, 10),
        "FirstArrestMaxRung": ("int", 0, 10),
        "GraceDaysAfterRelease": ("int", 0, 30),
        "RentWeeksOwedAfterStay": ("num", 0, 10),
        "PrisonMinutesPerYear": REAL_MINUTES,
        "PrisonMaxMinutes": REAL_MINUTES,
        "ParoleHearingAtPercent": PERCENT,
        "Notes": ("text",),
    },
    "Custody/DT_CustodyScenes.csv": {
        "Release": RELEASE,
        "Phase": ("enum", CUSTODY_PHASES),
        "Order": ("int", 1, 999),
        "Place": ("enum", CUSTODY_PLACES),
        "DisplayName": ("text",),
        "FirstMinutes": REAL_MINUTES,
        "RepeatMinutes": REAL_MINUTES,
        "YouDo": ("text",),
        "YouChoose": ("text",),
        "ItChanges": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_PhoneCalls.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Character": ("name",),
        "Number": ("text",),
        "bOnTheWall": ("bool",),
        "bRecorded": ("bool",),
        "Effect": ("enum", PHONE_EFFECTS),
        "EffectAmount": ("num", 0, 100000),
        "WhatTheySay": ("text",),
        "WhatItDoes": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_ReleaseRoutes.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Needs": ("enum", ROUTE_NEEDS),
        "PayNowPercent": PERCENT,
        "PayLaterPercent": PERCENT,
        "ReturnedPercent": PERCENT,
        "MaxSeverity": ("int", 1, 5),
        "MaxPriors": ("int", 0, ANY_PRIORS),
        "bGetsYouOut": ("bool",),
        "MinutesInside": REAL_MINUTES,
        "YouRead": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_Conditions.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        **{column: ("bool",) for column in RULE_SETS},
        "TimesPerWeek": ("int", 0, 14),
        "Appointments": ("int", 0, 6),
        "FromHour": HOUR,
        "ToHour": HOUR,
        "NoticedPercent": PERCENT,
        "StrikesIfBroken": ("int", 0, 10),
        "YouRead": ("text",),
        "HowItPlays": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_WeakSpots.csv": {
        "Release": RELEASE,
        "Appointments": ("int", 0, 6),
        "CostUSD": MONEY,
        "KeepsShare": SHARE,
        "KeepsShareHelped": SHARE,
        "HelpedByEvent": ("text",),
        "HelpedByItem": ("name",),
        "FileNote": ("text",),
        "YouDo": ("text",),
        "HelpedLine": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_DefenseWork.csv": {
        "Release": RELEASE,
        "Kind": ("enum", WORK_KINDS),
        "DisplayName": ("text",),
        "Appointments": ("int", 0, 6),
        "CostUSD": MONEY,
        "PaysUSD": MONEY,
        "ViewPoints": ("int", -10, 10),
        "MaxTimes": ("int", 1, 100),
        "AfterWork": ("name",),
        "AfterTimes": ("int", 0, 100),
        "YouDo": ("text",),
        "JudgeLine": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_Lawyers.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "UnlockRow": ("name",),
        "QuestionsAtVisit": ("int", 0, 99),
        "SpotsArgued": ("int", 0, 20),
        "GuiltyCutPercent": PERCENT,
        "YouRead": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_Deals.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "OfferDay": DAY_OF_WEEK_ON_BAIL,
        "ExpiresDay": DAY_OF_WEEK_ON_BAIL,
        "RungsDownWeak": ("int", 0, 10),
        "RungsDownStrong": ("int", 0, 10),
        "MaxSeverity": ("int", 1, 5),
        "bCooperate": ("bool",),
        "YouRead": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_SentenceLadder.csv": {
        "Release": RELEASE,
        "Rung": ("int", 0, 10),
        "Kind": ("enum", SENTENCE_KINDS),
        "DisplayName": ("text",),
        "MaxPriors": ("int", 0, ANY_PRIORS),
        "bConviction": ("bool",),
        "FineUSD": MONEY,
        "DaysOutside": ("int", 0, 10000),
        "Years": ("num", 0, 99),
        "RealMinutes": REAL_MINUTES,
        "YouRead": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_SentenceFactors.csv": {
        "Release": RELEASE,
        "Kind": ("enum", FACTOR_KINDS),
        "Rungs": ("int", -10, 10),
        "MaxTimes": ("int", 1, 10),
        "DisplayName": ("text",),
        "YouRead": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_CustodyEvents.csv": {
        "Release": RELEASE,
        "Where": ("enum", CUSTODY_WHERE),
        "Day": DAY_OF_WEEK_ON_BAIL,
        "Hour": HOUR,
        "Weight": ("num", 0, 100),
        "PaysUSD": MONEY,
        "DisplayName": ("text",),
        "WhatHappens": ("text",),
        "YouChoose": ("text",),
        "ItChanges": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_InsideRoutines.csv": {
        "Release": RELEASE,
        "Where": ("enum", CUSTODY_WHERE),
        "DisplayName": ("text",),
        "PracticeSource": ("name",),
        "SoupsPerBlock": ("num", 0, 100),
        "GoodDaysPerBlock": ("num", 0, 100),
        "OpensDoor": ("text",),
        "YouDo": ("text",),
        "Notes": ("text",),
    },
    "Custody/DT_InsideTrade.csv": {
        "Release": RELEASE,
        "Shelf": ("enum", TRADE_SHELVES),
        "DisplayName": ("text",),
        "PriceSoups": ("num", 0, 1000),
        "MaxHeld": ("int", 1, 100),
        "FoundPercent": PERCENT,
        "YouRead": ("text",),
        "Notes": ("text",),
    },
}

# Tables owned by other threads of work. Checked for references only, when present.
PLANT_STRAINS = "Growing/DT_PlantStrains.csv"
PLANT_RULES = "Growing/DT_PlantRules.csv"
CRAFT_RULES = "Crafting/DT_CraftRules.csv"

# The character creator's tables (Data/Character/README.md). Their colors, asset
# paths and cross-links are checked in check_character() below.
SLOTS = ["Body", "Head", "Hair", "FacialHair", "Brows", "Top", "Bottom", "Shoes", "Glasses"]
REQUIRED_SLOTS = ["Body", "Head", "Brows", "Top", "Bottom", "Shoes"]
PALETTES = ["Skin", "Hair", "Eyes", "Clothing"]
SLEEVES = ["None", "Sleeveless", "Short", "Long"]
HEIGHT_CM = ("num", 150, 220)   # the floor keeps every body adult-sized (content rule 5)
NAME_LENGTH = ("int", 1, 24)
TABLES.update({
    "Character/DT_CreatorRules.csv": {
        "bShowCreator": ("bool",),
        "DefaultLook": ("name",),
        "DefaultPronouns": ("name",),
        "DefaultVoice": ("name",),
        "NameMinLength": NAME_LENGTH,
        "NameMaxLength": NAME_LENGTH,
        "bAllowCustomPronouns": ("bool",),
        "CustomPronounMaxLength": NAME_LENGTH,
        "HeightMinCm": HEIGHT_CM,
        "HeightMaxCm": HEIGHT_CM,
        "BaseHeightCm": HEIGHT_CM,
        "VoicePitchMaxSemitones": ("num", 0, 4),
        "Notes": ("text",),
    },
    "Character/DT_PronounSets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Subject": ("text",),
        "Object": ("text",),
        "PossessiveAdjective": ("text",),
        "PossessivePronoun": ("text",),
        "Reflexive": ("text",),
        "bPluralVerbs": ("bool",),
        "TextGender": ("enum", ["Masculine", "Feminine", "Neuter"]),
        "Notes": ("text",),
    },
    "Character/DT_AppearanceColors.csv": {
        "Version": VERSION,
        "Palette": ("enum", PALETTES),
        "DisplayName": ("text",),
        "ColorHex": ("text",),
        "Notes": ("text",),
    },
    "Character/DT_AppearanceParts.csv": {
        "Version": VERSION,
        "Slot": ("enum", SLOTS),
        "DisplayName": ("text",),
        "Mesh": ("text",),
        "ColorPalette": ("enum", ["None"] + PALETTES),
        "DefaultColor": ("name",),
        "Sleeves": ("enum", SLEEVES),
        "Notes": ("text",),
    },
    "Character/DT_LookPresets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "CombinedMesh": ("text",),
        **{slot: ("name",) for slot in SLOTS},
        "SkinTone": ("name",),
        "HairColor": ("name",),
        "EyeColor": ("name",),
        "TopColor": ("name",),
        "BottomColor": ("name",),
        "ShoesColor": ("name",),
        "Height": SHARE,
        "Frame": SHARE,
        "Build": SHARE,
        "Notes": ("text",),
    },
    "Character/DT_VoiceSets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "VoiceCard": ("text",),
        "VoiceAsset": ("text",),
        "Notes": ("text",),
    },
    "Character/DT_BodySliders.csv": {
        "Version": VERSION,
        "Group": ("enum", ["Body", "Face"]),
        "DisplayName": ("text",),
        "LowLabel": ("text",),
        "HighLabel": ("text",),
        "DefaultValue": SHARE,
        "Notes": ("text",),
    },
})
# The world past the one-room demo, explained in Data/World/README.md. Map columns are in
# meters from apartment 4B, which is the center of the map: X is east and Y is south.
TABLES.update({
    "World/DT_Districts.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Place": ("name",),
        "PatrolAgency": ("enum", CASE_AGENCIES[1:]),
        "WhatFor": ("text",),
        "Notes": ("text",),
    },
    "World/DT_Blocks.csv": {
        "Release": RELEASE,
        "WalkRelease": RELEASE,
        "District": ("name",),
        "DisplayName": ("text",),
        "RiskZone": ("enum", RISK_ZONES),
        "Kit": ("enum", WORLD_KITS),
        "Residents": ("int", 0, 5000),
        "CustomerShare": SHARE,
        "SpendPerCustomerUSD": ("num", 0, 1000),
        "PatrolsPerDay": ("int", 0, 100),
        "CenterXM": MAP_METERS,
        "CenterYM": MAP_METERS,
        "WidthM": ("num", 10, 1000),
        "DepthM": ("num", 10, 1000),
        "WhatFor": ("text",),
        "Notes": ("text",),
    },
    "World/DT_Places.csv": {
        "Release": RELEASE,
        "EnterRelease": RELEASE_OR_NEVER,
        "Block": ("name",),
        "DisplayName": ("text",),
        "Kind": ("enum", PLACE_KINDS),
        "OpenHour": ("int", 0, 23),
        "CloseHour": ("int", 0, 24),
        "Contact": ("name",),
        "Agency": ("enum", CASE_AGENCIES),
        "bProtected": ("bool",),
        "XM": MAP_METERS,
        "YM": MAP_METERS,
        "WhatFor": ("text",),
        "Notes": ("text",),
    },
    "World/DT_Properties.csv": {
        "Release": RELEASE,
        "Block": ("name",),
        "DisplayName": ("text",),
        "Kind": ("enum", PROPERTY_KINDS),
        "Tenure": ("enum", TENURES),
        "BuyRelease": RELEASE_OR_NEVER,
        "PriceFrom": ("enum", PRICE_SOURCES),
        "Grant": ("name",),
        "FrontType": ("name",),
        "Place": ("name",),
        "RentPerWeekUSD": ("num", 0, 100000),
        "UpfrontUSD": ("num", 0, 1000000),
        "PriceUSD": ("num", 0, 10000000),
        "UpkeepPerWeekUSD": ("num", 0, 100000),
        "bMortgage": ("bool",),
        "FloorAreaM2": ("num", 1, 100000),
        "GrowTier": ("int", 0, 5),
        "PowerLimitWatts": ("num", 0, 10000000),
        "bFitsGrowRoom": ("bool",),
        "bFitsLab": ("bool",),
        "bFitsWorkshop": ("bool",),
        "bFitsNewsRoom": ("bool",),
        "StashLevel": ("int", 0, 5),
        "CrewSlots": ("int", 0, 100),
        "SharedWalls": ("int", 0, 20),
        "Exits": ("int", 1, 20),
        "ParkingSpaces": ("int", 0, 200),
        "XM": MAP_METERS,
        "YM": MAP_METERS,
        "Unlocks": ("text",),
        "Notes": ("text",),
    },
    "World/DT_TravelModes.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "SpeedMps": ("num", 0.5, 100),
        "WaitGameMinutes": ("num", 0, 240),
        "FareUSD": MONEY,
        "CarryLiters": ("num", 0, 100000),
        "bHasPlates": ("bool",),
        "bStoppedAtCheckpoints": ("bool",),
        "WhatFor": ("text",),
        "Notes": ("text",),
    },
})
# Look columns that name a color, and the palette each must come from.
LOOK_COLORS = {"SkinTone": "Skin", "HairColor": "Hair", "EyeColor": "Eyes",
               "TopColor": "Clothing", "BottomColor": "Clothing", "ShoesColor": "Clothing"}
HEX_COLOR = re.compile(r"^[0-9A-Fa-f]{6}$")
PRONOUN_FORMS = ["Subject", "Object", "PossessiveAdjective", "PossessivePronoun", "Reflexive"]

# Rival crews and territory (Data/Rivals, docs/rivals.md). Their links and design rules
# are in check_rivals() below; Tools/turf.py plays them for twelve weeks.
WORLD_BLOCKS = "World/DT_Blocks.csv"
WORLD_PLACES = "World/DT_Places.csv"
RIVAL_STYLES = ["Quiet", "Loud", "Supply", "Civic", "Tax"]
WHO_ACTS = ["Rival", "Player", "Both"]
POINTS = ("num", -100, 100)   # grudge and respect both run from 0 to 100
TABLES.update({
    "Rivals/DT_RivalCrews.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Style": ("enum", RIVAL_STYLES),
        "BossName": ("text",),
        "BossAge": ("int", 21, 100),   # content rule 5: adults only
        "Place": ("name",),
        "PlayerText": ("text",),
        "SignatureMove": ("name",),
        "MaxStep": ("name",),
        "bSellsProduct": ("bool",),
        "Grade": ("enum", GRADES + ["None"]),
        "PriceFactor": ("num", 0.5, 2),
        "Reliability": SHARE,
        "Loudness": ("num", 0, 5),
        "StartingCashUSD": ("num", 0, 1000000),
        "MarginPercent": PERCENT,
        "FixedCostPerWeekUSD": MONEY,
        "TributePercent": PERCENT,
        "TaxPercent": ("num", 0, 30),
        "Members": ("int", 1, 100),
        "GrudgeScale": ("num", 0.1, 5),
        "Boldness": SHARE,
        "Caution": SHARE,
        "KeepsWord": SHARE,
        "TalkRisk": SHARE,
        "Notes": ("text",),
    },
    "Rivals/DT_RivalBlocks.csv": {
        "Release": RELEASE,
        "Crew": ("name",),
        "Block": ("name",),
        "StartSharePercent": PERCENT,
        "PostedPoints": ("num", 0, 10),
        "bHome": ("bool",),
        "Notes": ("text",),
    },
    "Rivals/DT_RivalSteps.csv": {
        "Order": ("int", 0, 10),
        "Release": RELEASE,
        "DisplayName": ("text",),
        "MinGrudge": PERCENT,
        "MinDaysOnStepBefore": ("int", 0, 60),
        "LowestRiskZone": ("enum", RISK_ZONES),
        "PlayerSees": ("text",),
        "YouCan": ("text",),
        "bHostile": ("bool",),
        "Notes": ("text",),
    },
    "Rivals/DT_RivalMoves.csv": {
        "Release": RELEASE,
        "Who": ("enum", WHO_ACTS),
        "MinStep": ("name",),
        "DisplayName": ("text",),
        "Target": ("enum", ["Trust", "Customer", "Home", "Price", "Police", "Supply", "Stash", "Crew", "Front", "Sales", "Block"]),
        "CostUSD": MONEY,
        "LastsDays": ("int", 0, 60),
        "CooldownDays": ("int", 1, 90),
        "PriceChangePercent": POINTS,
        "DemandChangePercent": POINTS,
        "ReliabilityChangePercent": POINTS,
        "SharePointsTaken": PERCENT,
        "VictimLosesPercent": ("num", 0, 50),   # no move ever takes everything
        "VictimEvidence": ("name",),
        "VictimStrength": ("num", 0, 100),
        "OwnEvidence": ("name",),
        "OwnStrength": ("num", 0, 100),
        "BlockHeat": PERCENT,
        "StandingIfTraced": ("name",),
        "TraceChance": SHARE,
        "bNeedsSecondKey": ("bool",),
        "Counter": ("text",),
        "Notes": ("text",),
    },
    "Rivals/DT_RivalDeals.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Offer": ("text",),
        "OfferedBy": ("enum", WHO_ACTS),
        "FromStep": ("name",),
        "MinRespect": PERCENT,
        "MaxGrudge": PERCENT,
        "bPaysCrewTax": ("bool",),
        "ShareCapPercent": PERCENT,
        "UpfrontUSD": MONEY,
        "LastsDays": ("int", 1, 365),
        "GrudgeAtSigning": POINTS,
        "GrudgePerDay": ("num", -10, 10),
        "RespectPerWeek": ("num", -20, 20),
        "MeetingsPerWeek": ("num", 0, 7),
        "BreakGrudge": POINTS,
        "BreakRespect": POINTS,
        "bNeedsSecondKey": ("bool",),
        "Notes": ("text",),
    },
    "Rivals/DT_RivalStanding.csv": {
        "Release": RELEASE,
        "GrudgeChange": POINTS,
        "RespectChange": POINTS,
        "WhoHears": ("enum", ["Crew", "Everyone"]),
        "Notes": ("text",),
    },
    # The same columns as Law/DT_CaseEvidence, so a row can move there as it is.
    "Rivals/DT_RivalEvidence.csv": {**TABLES["Law/DT_CaseEvidence.csv"], "Release": RELEASE},
    "Rivals/DT_TurfLevels.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "MinSharePercent": PERCENT,
        "bNeedsPostedCrew": ("bool",),
        "NewCustomersFirstPercent": PERCENT,
        "LookoutWarningMinutes": ("num", 0, 60),
        "StreetTaxPercent": ("num", 0, 30),
        "PatrolSharePercent": PERCENT,
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Rivals/DT_TurfRules.csv": {
        "Release": RELEASE,
        "SalesWindowDays": ("int", 1, 60),
        "FadeClock": ("enum", ["InGame", "Real"]),
        "ShopAroundPercentPerDay": PERCENT,
        "PricePower": ("num", 0, 10),
        "ReliabilityPower": ("num", 0, 10),
        "PresenceSharePercent": PERCENT,
        "PostedPointsForFull": ("num", 0.5, 20),
        "RespectSharePercent": PERCENT,
        "ToleratedSharePercent": PERCENT,
        "ToleranceRisePointsPerWeek": ("num", 0, 20),
        "GrudgePerPointPerDay": ("num", 0, 10),
        "GrudgeFadePerDay": ("num", 0, 10),
        "RespectFadePerWeek": ("num", 0, 20),
        "DecisionHour": ("int", 0, 23),
        "HostileMovesPerWeek": ("int", 0, 7),
        "PlayersPerExtraMove": ("int", 1, 50),
        "WarningSignDays": ("int", 1, 7),       # never 0: every move has a sign first
        "QuietMinutesAfterLoading": ("int", 1, 60),
        "UpkeepPerBlockUSD": MONEY,
        "UpkeepPower": ("num", 1, 3),
        "bOneDetective": ("bool",),
        "CasePerDayAtFullShare": ("num", 0, 100),
        "BlockHeatPerThousandSales": ("num", 0, 100),
        "BlockHeatFadeDays": ("num", 1, 60),
        "CrewRaidCashLossPercent": PERCENT,
        "CrewRaidShareLossPercent": PERCENT,
        "DroughtDays": ("int", 0, 60),
        "DroughtPriceRisePercent": PERCENT,
        "FoldAfterBrokeDays": ("int", 1, 90),
        "Notes": ("text",),
    },
})

# The invented product line (Data/Products, docs/products.md). Links and design rules are in
# check_products() below; Tools/products.py plays the numbers.
PRODUCT_FAMILIES = ["Plant", "Riverwork", "Cellar"]
# How a customer uses a product. Everything invented is worn, held, lit, hung, opened or watched:
# never eaten, smoked or injected (docs/products.md, "The rules every product keeps").
PLANT_USES = ["Plant", "Eaten"]
INVENTED_USES = ["Worn", "Held", "Lit", "Hung", "Opened", "Watched"]
PRODUCT_PROBLEMS = ["Yardstick", "Practice", "Loud", "Compact", "Fake", "Bulky", "Law", "Patience", "Nights"]
# What a product changes about the customer who bought it. There is no player in this list, and there never is
# (content rule 3). All but Mood are columns of DT_Customers or the regulars' memory.
EFFECT_WHEN = ["Evening", "NextDay", "Regulars"]
CUSTOMER_STATS = ["Mood", "OrderSize", "MeetingWindow", "Referrals", "Budget", "TalkRisk", "OrdersPerWeek", "Trust"]
WORSE_WHEN_HIGHER = ["TalkRisk", "OrdersPerWeek"]
LAB_CONTROLS = CRAFT_CONTROLS + ["Heat", "Pour", "Color"]
MARK = ("num", 0, 100)       # the bench's own scale: no lab step ever shows a real unit
TIMES = ("num", 0, 10)
# Words that would turn a made-up product into a real one: what a drug looks like, how it's taken, and a
# chemist's words and units. It never lists a real drug or chemical, because the list would be the mistake.
NOT_IN_PRODUCTS = re.compile(
    r"\b(pills?|powder\w*|crystals?|capsules?|tablets?|needles?|syringes?|snort\w*|inject\w*|swallow\w*|inhal\w*|"
    r"candy|candies|gumm(y|ies)|sweets|toys?|solvents?|acids?|reagents?|precursors?|catalysts?|"
    r"degrees|celsius|fahrenheit|milligrams?|milliliters?|mg|ml)\b|\d\s*°", re.IGNORECASE)
TABLES.update({
    "Products/DT_Products.csv": {
        "Release": RELEASE,
        "MadeFrom": RELEASE,
        "DisplayName": ("text",),
        "UnitName": ("text",),
        "Family": ("enum", PRODUCT_FAMILIES),
        "Use": ("enum", PLANT_USES + INVENTED_USES),
        "Problem": ("enum", PRODUCT_PROBLEMS),
        "Feeling": ("text",),
        "PlayerText": ("text",),
        "Tell": ("text",),
        "CostToRegulars": ("text",),
        "PriceUSD": ("num", 1, 10000),
        "WholesaleUSD": MONEY,
        "BuyInUSD": MONEY,
        "UnitsPerOrder": ("num", 1, 1000),
        "OrderMinutes": ("num", 1, 600),
        "SellerSharePercent": ("num", 0, 60),
        "LitersPerUnit": ("num", 0.001, 100),
        "GramsCountAs": ("num", 0, 1000),
        "LoudnessTimes": TIMES,
        "NewCustomersPer100": PERCENT,
        "HurtPer1000": ("num", 0, 1000),
        "RegularSlipPercent": PERCENT,
        "KeepsDays": ("int", 1, 365),
        "WeighsMost": ("enum", ["Purity", "Consistency", "Look", "Safety"]),
        "Notes": ("text",),
    },
    "Products/DT_ProductEffects.csv": {
        "Release": RELEASE,
        "Product": ("name",),
        "When": ("enum", EFFECT_WHEN),
        "Stat": ("enum", CUSTOMER_STATS),
        "ChangePercent": ("num", -100, 100),
        "LastsHours": ("num", 0, 168),
        "PlayerSees": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_ProductBuyers.csv": {
        "Release": RELEASE,
        "Product": ("name",),
        "DisplayName": ("text",),
        "District": ("name",),
        "Place": ("name",),
        "Channel": ("enum", ["Delivered", "Wholesale", "Party", "Counter"]),
        "Profile": ("enum", ["Occasional", "Regular", "Heavy", "Reseller"]),
        "MinAge": ("int", 21, 100),   # content rule 5: adults only
        "Buyers": ("int", 1, 1000),
        "UnitsPerWeek": ("num", 0.01, 1000),
        "PriceTimes": ("num", 0.5, 2),
        "NewMoneyPercent": PERCENT,
        "BuysWhen": ("text",),
        "Why": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_ProductRivals.csv": {
        "Release": RELEASE,
        "Crew": ("name",),
        "Product": ("name",),
        "Does": ("enum", ["Supplies", "Sells", "Copies", "Taxes"]),
        "PriceTimes": ("num", 0, 2),
        "SharePercent": PERCENT,
        "Move": ("name",),
        "PlayerSees": ("text",),
        "YouCan": ("text",),
        "Notes": ("text",),
    },
    # The same columns as Law/DT_CaseEvidence, so a row can move there as it is.
    "Products/DT_ProductEvidence.csv": {**TABLES["Law/DT_CaseEvidence.csv"], "Release": RELEASE},
    "Products/DT_ProductListing.csv": {
        "Release": RELEASE,
        "Product": ("name",),
        "StepOrder": ("int", 1, 20),
        "DisplayName": ("text",),
        "StartsDay": ("int", 0, 1000),
        "bLegal": ("bool",),
        "PriceTimes": TIMES,
        "DemandTimes": TIMES,
        "LoudnessTimes": TIMES,
        "PlayerSees": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_ProductAging.csv": {
        "Release": RELEASE,
        "Product": ("name",),
        "Week": ("int", 0, 520),
        "PriceTimes": TIMES,
        "BuyersSay": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabItems.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Kind": ("enum", ["Silt", "Starter", "Waste", "Carrier"]),
        "UnitName": ("text",),
        "SoldBy": ("name",),
        "PriceUSD": MONEY,
        "KeepsDays": ("int", 1, 365),
        "SizeLiters": ("num", 0.1, 500),
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabStations.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "SoldBy": ("name",),
        "PriceUSD": MONEY,
        "bWithLabUnlock": ("bool",),
        "PowerWatts": ("num", 0, 100000),
        "NoiseDb": ("num", 0, 120),
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabRecipes.csv": {
        "Release": RELEASE,
        "Product": ("name",),
        "DisplayName": ("text",),
        "Station": ("name",),
        "Skill": ("enum", CRAFT_SKILLS),
        "Input1": ("name",),
        "Input1Amount": ("num", 0, 1000),
        "Input2": ("name",),
        "Input2Amount": ("num", 0, 1000),
        "Output": ("name",),
        "OutputAmount": ("num", 1, 1000),
        "Byproduct": ("name",),
        "ByproductAmount": ("num", 0, 1000),
        "WorkMinutes": ("num", 1, 600),
        "RestHours": ("num", 0, 2000),
        "PowerHours": ("num", 0, 200),
        "QualityFloor": SHARE,
        "Xp": ("num", 0, 100),
        "TaughtBy": ("name",),
        "MinSkillLevel": ("int", 0, 10),
        "SheetUSD": MONEY,
        "Favor": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabSteps.csv": {
        "Release": RELEASE,
        "Recipe": ("name",),
        "StepOrder": ("int", 1, MAX_RECIPE_STEPS),
        "DisplayName": ("text",),
        "Control": ("enum", LAB_CONTROLS),
        "Target": MARK,
        "PerfectBand": MARK,
        "Window": MARK,
        "HazardBeyond": MARK,
        "Hazard": ("name",),
        "QualityWeight": SHARE,
        "WorldShift": ("num", 0, 20),
        "bBlankOnSheet": ("bool",),
        "bCanRework": ("bool",),
        "ReworkYieldCostPercent": PERCENT,
        "Cue": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabHazards.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "BatchLostPercent": PERCENT,
        "HoursLost": ("num", 0, 24),
        "DamageUSD": MONEY,
        "HeatEvent": ("name",),
        "Evidence": ("name",),
        "BecomesProduct": ("name",),
        "PlayerSees": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabSources.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Block": ("name",),
        "Crew": ("name",),
        "BucketsPerWeek": ("num", 0.5, 100),
        "PriceUSD": MONEY,
        "Grade": SHARE,
        "WorkMinutes": ("num", 0, 600),
        "WatchedChance": SHARE,
        "WatchedEvidence": ("name",),
        "HeatEvent": ("name",),
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabBatches.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "MinSkillLevel": ("int", 0, 10),
        "OutputTimes": ("num", 0.1, 10),
        "WindowTimes": ("num", 0.1, 10),
        "WorkTimes": ("num", 0.1, 10),
        "TrailTimes": ("num", 0.1, 10),
        "PlayerText": ("text",),
        "Notes": ("text",),
    },
    "Products/DT_LabRules.csv": {
        "Release": RELEASE,
        "SiltSharePercent": PERCENT,
        "MaxMarketSharePercent": PERCENT,
        "ShareRisePointsPerWeek": PERCENT,
        "MaxNewMoneyPercent": PERCENT,
        "HurtTellsOthers": ("num", 0, 50),
        "RegularsLostPerHurtPercent": PERCENT,
        "JarFeedDays": ("int", 1, 60),
        "JarDiesAfterDays": ("int", 1, 365),
        "JarSplitDays": ("int", 1, 365),
        "JarDriftPercentPerBatch": PERCENT,
        "JarYoursAtPercent": PERCENT,
        "JarNamePricePercent": PERCENT,
        "JarSharedCountsForPercent": PERCENT,
        "NewColorQuietDays": ("int", 0, 365),
        "TapTestSeconds": ("num", 0, 60),
        "SmashMinutes": ("num", 0, 600),
        "Notes": ("text",),
    },
})

# The settings screen and sound captions (Data/UI, docs/settings-and-accessibility.md).
# A new Kind or Store needs code in the settings screen, so it's a job for Claude.
SETTING_TABS = ["Controls", "Sound", "Display", "Captions"]
SETTING_KINDS = ["Slider", "Switch", "Choice", "ChoiceFromPC", "Page"]
SETTING_UNITS = ["None", "Percent", "Degrees", "Times"]
SETTING_STORES = ["SettingsSave", "GameUserSettings", "KeyBindings"]
SOUND_GROUPS = ["Music", "Background", "Effects", "Cues", "Voices"]
SETTING_WORD = re.compile(r"^[A-Za-z0-9]+$")
TABLES.update({
    "UI/DT_Settings.csv": {
        "Version": VERSION,
        "Tab": ("enum", SETTING_TABS),
        "Kind": ("enum", SETTING_KINDS),
        "DisplayName": ("text",),
        "Help": ("text",),
        "MinValue": ("num", 0, 1000),
        "MaxValue": ("num", 0, 1000),
        "Step": ("num", 0, 1000),
        "DefaultValue": ("text",),       # a number, True or False, or an option's Value: check_settings
        "Unit": ("enum", SETTING_UNITS),
        "Store": ("enum", SETTING_STORES),
        "Notes": ("text",),
    },
    "UI/DT_SettingOptions.csv": {
        "Version": VERSION,
        "Setting": ("name",),
        "Value": ("text",),              # one word or number: check_settings
        "DisplayName": ("text",),
        "Notes": ("text",),
    },
    "UI/DT_SoundCaptions.csv": {
        "Version": VERSION,
        "Caption": ("text",),
        "SoundGroup": ("enum", SOUND_GROUPS),
        "Sound": ("name",),
        "SeenAs": ("text",),
        "Notes": ("text",),
    },
})

problems = []
notes = []


# The soundscape: what plays when (docs/audio/README.md). Every sound belongs to one of
# the five groups the settings menu has a volume slider for.
SOUND_KINDS = ["Loop", "Spot", "Cue"]
SOUND_WEATHER = ["Any", "Dry", "Rain", "Storm"]
SOUNDSCAPE = "Audio/DT_Soundscape.csv"
STUDIO_LAYOUT = ROOT / "docs" / "level" / "studio-layout.csv"
SOUND_SOURCES = ROOT / "SourceArt" / "Audio"
EVENT_TAG = re.compile(r"^[A-Z][A-Za-z0-9]*(\.[A-Z][A-Za-z0-9]*)+$")
TABLES[SOUNDSCAPE] = {
    "Version": VERSION,
    "Kind": ("enum", SOUND_KINDS),
    "SoundGroup": ("enum", SOUND_GROUPS),
    "Sound": ("text",),
    "Takes": ("int", 1, 9),
    "Place": ("name",),
    "FromHour": ("num", 0, 24),
    "ToHour": ("num", 0, 24),
    "Weather": ("enum", SOUND_WEATHER),
    "MinTension": ("int", 0, 3),
    "MaxTension": ("int", 0, 3),
    "StartsOn": ("text",),
    "HushedBy": ("text",),
    "HushSeconds": ("num", 0, 600),
    "MinGapSeconds": ("num", 0, 3600),
    "MaxGapSeconds": ("num", 0, 3600),
    "FadeSeconds": ("num", 0, 60),
    "Volume": SHARE,
    "bNeedsPower": ("bool",),
    "Notes": ("text",),
}


def problem(where, message):
    problems.append(f"{where}: {message}")


def read_table(path):
    """Returns (header, rows) where rows maps row name -> {column: text}, or None."""
    where = path.relative_to(ROOT).as_posix()
    try:
        text = path.read_text(encoding="utf-8-sig")
    except UnicodeDecodeError:
        problem(where, "is not saved as UTF-8. Save it again as CSV with UTF-8 encoding.")
        return None
    try:
        lines = list(csv.reader(io.StringIO(text, newline=""), strict=True))
    except csv.Error as error:
        problem(where, f"cannot be read as CSV ({error}). A double quote is probably not closed.")
        return None
    lines = [line for line in lines if any(cell.strip() for cell in line)]
    if not lines:
        problem(where, "is empty. It needs a header row.")
        return None
    header, body = lines[0], lines[1:]
    rows = {}
    for number, line in enumerate(body, start=2):
        if len(line) != len(header):
            problem(where, f"line {number} has {len(line)} cells but the header has {len(header)}. "
                           "A comma inside text needs the whole cell in double quotes.")
            continue
        name = line[0].strip()
        if not name:
            problem(where, f"line {number} has no row name in the first column.")
            continue
        if name in rows:
            problem(where, f"row name {name} is used twice. Row names must be unique.")
            continue
        rows[name] = dict(zip(header, line))
    return header, rows


def check_cell(where, row, column, value, kind):
    tag = kind[0]
    spot = f"{where}, row {row}, {column}"
    if tag == "text":
        return
    if value != value.strip():
        problem(spot, f"'{value}' has spaces at the start or end.")
        return
    if value == "":
        problem(spot, "is empty. Every number and word column needs a value (use 0 or None).")
        return
    if tag in ("int", "num"):
        if value.startswith("$") or "%" in value:
            problem(spot, f"'{value}' should be a plain number, without $ or %.")
            return
        pattern = WHOLE if tag == "int" else NUMBER
        if not pattern.match(value):
            kind_name = "a whole number" if tag == "int" else "a number with a dot for decimals"
            problem(spot, f"'{value}' should be {kind_name}.")
            return
        number = float(value)
        lo, hi = kind[1], kind[2]
        if not lo <= number <= hi:
            problem(spot, f"{value} is outside the allowed range {lo} to {hi}.")
    elif tag == "bool":
        if value not in ("True", "False"):
            problem(spot, f"'{value}' should be True or False.")
    elif tag == "enum":
        if value not in kind[1]:
            problem(spot, f"'{value}' is not one of: {', '.join(kind[1])}.")
    elif tag == "name":
        if value != "None" and not ROW_NAME.match(value):
            problem(spot, f"'{value}' should be a single word of letters, digits and _ (or None).")


def num(row, column):
    try:
        return float(row[column])
    except (KeyError, ValueError):
        return None


def check_reference(where, row_name, column, value, target, target_rows, allow_none=True,
                    version=None):
    if value == "None" and allow_none:
        return
    if target_rows is None:
        return
    if value not in target_rows:
        problem(f"{where}, row {row_name}, {column}", f"'{value}' is not a row in {target}.")
        return
    if version is not None:
        other = num(target_rows[value], "Version")
        if other is not None and other > version:
            problem(f"{where}, row {row_name}, {column}",
                    f"points at {value}, which only arrives in version {other:g}, "
                    f"later than this row's version {version:g}.")


def check_asset_path(where, row_name, column, value, prefix):
    """An asset path is None, or /Game/FeloniousActivity/.../<prefix>_Name.<prefix>_Name."""
    if value == "None":
        return
    match = re.match(r"^/Game/FeloniousActivity/(?:[A-Za-z0-9_]+/)+([A-Za-z0-9_]+)\.([A-Za-z0-9_]+)$", value)
    if not match or match.group(1) != match.group(2) or not match.group(1).startswith(prefix + "_"):
        problem(f"{where}, row {row_name}, {column}",
                f"'{value}' should be None or an asset path like "
                f"/Game/FeloniousActivity/<Folder>/{prefix}_Name.{prefix}_Name (the name twice, "
                f"starting with {prefix}_).")


def check_character(rules, creator, pronouns, colors, parts, looks, voices, sliders):
    """Cross-checks for the character creator's tables, explained in Data/Character/README.md."""
    folder = "Data/Character"

    def color_of(where, row_name, column, value, palette, version):
        check_reference(where, row_name, column, value, "DT_AppearanceColors", colors, version=version)
        if colors and value in colors and colors[value].get("Palette") != palette:
            problem(f"{where}, row {row_name}, {column}",
                    f"'{value}' is a {colors[value].get('Palette')} color; this column needs a {palette} color.")

    if colors:
        where = f"{folder}/DT_AppearanceColors.csv"
        for name, row in colors.items():
            if not HEX_COLOR.match(row.get("ColorHex", "")):
                problem(f"{where}, row {name}, ColorHex",
                        f"'{row.get('ColorHex', '')}' should be six hex digits, like 8D5524 (no #).")

    if parts:
        where = f"{folder}/DT_AppearanceParts.csv"
        for name, row in parts.items():
            version = num(row, "Version")
            check_asset_path(where, name, "Mesh", row.get("Mesh", ""), "SK")
            palette, default = row.get("ColorPalette"), row.get("DefaultColor", "")
            if palette == "None" and default != "None":
                problem(f"{where}, row {name}", "has a DefaultColor but ColorPalette is None.")
            elif palette in PALETTES and default != "None":
                color_of(where, name, "DefaultColor", default, palette, version)
            is_top = row.get("Slot") == "Top"
            if is_top and row.get("Sleeves") == "None":
                problem(f"{where}, row {name}",
                        "a Top needs Sleeves set to Sleeveless, Short or Long, so the first-person arms match it.")
            if not is_top and row.get("Sleeves") != "None":
                problem(f"{where}, row {name}", "only a Top has Sleeves; set it to None.")

    if looks:
        where = f"{folder}/DT_LookPresets.csv"
        for name, row in looks.items():
            version = num(row, "Version")
            check_asset_path(where, name, "CombinedMesh", row.get("CombinedMesh", ""), "SK")
            for slot in SLOTS:
                value = row.get(slot, "")
                if value == "None":
                    if slot in REQUIRED_SLOTS:
                        problem(f"{where}, row {name}, {slot}", f"every look needs a part in {slot}; only Hair, FacialHair and Glasses can be None.")
                    continue
                check_reference(where, name, slot, value, "DT_AppearanceParts", parts, version=version)
                if parts and value in parts and parts[value].get("Slot") != slot:
                    problem(f"{where}, row {name}, {slot}",
                            f"'{value}' is a {parts[value].get('Slot')} part, not a {slot} part.")
            for column, palette in LOOK_COLORS.items():
                color_of(where, name, column, row.get(column, ""), palette, version)

    if pronouns:
        where = f"{folder}/DT_PronounSets.csv"
        for name, row in pronouns.items():
            for column in PRONOUN_FORMS:
                value = row.get(column, "")
                if not re.match(r"^[a-z]+$", value):
                    problem(f"{where}, row {name}, {column}",
                            f"'{value}' should be one lowercase word: the game capitalizes it when needed.")

    if voices:
        where = f"{folder}/DT_VoiceSets.csv"
        for name, row in voices.items():
            check_asset_path(where, name, "VoiceAsset", row.get("VoiceAsset", ""), "DA")
            if "adult" not in row.get("VoiceCard", "").lower():
                problem(f"{where}, row {name}, VoiceCard",
                        "a voice card is a prompt for a generated voice, so it must say the voice is an adult (content rule 5).")

    if sliders is not None:
        for needed in ("Height", "Frame", "Build"):
            if needed not in sliders:
                problem(f"{folder}/DT_BodySliders.csv",
                        f"needs a {needed} row: every look in DT_LookPresets sets it.")

    if creator is not None and rules is not None:
        where = f"{folder}/DT_CreatorRules.csv"
        for name in rules:
            if name not in creator:
                problem(where, f"needs a row named {name}, to match the preset in DT_GameRules.")
        for name, row in creator.items():
            if name not in rules:
                problem(where, f"row {name} has no preset of the same name in DT_GameRules.")
                continue
            version = num(rules[name], "DemoVersion")
            shown = row.get("bShowCreator") == "True"
            for column, target, table in (("DefaultLook", "DT_LookPresets", looks),
                                          ("DefaultPronouns", "DT_PronounSets", pronouns),
                                          ("DefaultVoice", "DT_VoiceSets", voices)):
                value = row.get(column, "")
                if shown and value == "None":
                    problem(f"{where}, row {name}, {column}", "the creator is shown, so it needs a default.")
                check_reference(where, name, column, value, target, table, version=version)
            low, high = num(row, "NameMinLength"), num(row, "NameMaxLength")
            if low is not None and high is not None and low > high:
                problem(f"{where}, row {name}", "NameMinLength is longer than NameMaxLength.")
            low, base, high = num(row, "HeightMinCm"), num(row, "BaseHeightCm"), num(row, "HeightMaxCm")
            if None not in (low, base, high) and not low <= base <= high:
                problem(f"{where}, row {name}", "BaseHeightCm should sit between HeightMinCm and HeightMaxCm.")


def check_settings(settings, options, captions):
    """Every setting can be drawn and reset from its row, and every captioned sound can also be seen."""
    if settings is not None:
        where = "Data/UI/DT_Settings.csv"
        values = {}
        for option in (options or {}).values():
            values.setdefault(option.get("Setting"), []).append(option)
        for name, row in settings.items():
            spot = f"{where}, row {name}"
            kind, default = row.get("Kind"), row.get("DefaultValue", "")
            for column in ("DisplayName", "Help"):
                if not row.get(column, "").strip():
                    problem(spot, f"{column} is empty. The settings screen shows it.")
            low, high, step = (num(row, c) for c in ("MinValue", "MaxValue", "Step"))
            if kind == "Slider":
                if not NUMBER.match(default):
                    problem(spot, f"DefaultValue '{default}' should be a number for a Slider.")
                elif None in (low, high, step):
                    pass    # check_cell already said which number is wrong
                elif not (low < high and step > 0):
                    problem(spot, "a Slider needs MinValue below MaxValue and a Step above 0.")
                else:
                    steps = (float(default) - low) / step
                    if not low <= float(default) <= high or abs(steps - round(steps)) > 0.001:
                        problem(spot, f"DefaultValue {default} is not a stop on a slider from {low:g} to {high:g} in steps of {step:g}.")
            elif low or high or step:
                problem(spot, "only a Slider uses MinValue, MaxValue and Step; use 0 in the others.")
            if kind == "Switch" and default not in ("True", "False"):
                problem(spot, f"DefaultValue '{default}' should be True or False for a Switch.")
            mine = values.get(name, [])
            if kind == "Choice":
                version = num(row, "Version")
                ready = [o.get("Value") for o in mine if None not in (version, num(o, "Version")) and num(o, "Version") <= version]
                if len(ready) < 2:
                    problem(spot, "a Choice needs at least two rows in DT_SettingOptions that arrive no later than it does.")
                if default not in ready:
                    problem(spot, f"DefaultValue '{default}' is not the Value of one of its options in DT_SettingOptions.")
            elif mine:
                problem(spot, f"has options in DT_SettingOptions, but its Kind is {kind}, not Choice.")
        # The biggest text has to reach 38 px from 24 px body text, which Steam's text size tag asks for.
        sizes = [float(o["Value"]) for o in values.get("TextSize", []) if NUMBER.match(o.get("Value", ""))]
        if "TextSize" in settings and sizes and max(sizes) < 159:
            problem(f"{where}, row TextSize", f"the largest option is {max(sizes):g}%. It needs 160% for 24 px body text to reach 38 px.")

    if options is not None:
        where = "Data/UI/DT_SettingOptions.csv"
        seen = set()
        for name, row in options.items():
            spot = f"{where}, row {name}"
            setting, value = row.get("Setting", ""), row.get("Value", "")
            check_reference(where, name, "Setting", setting, "DT_Settings", settings, allow_none=False)
            if not SETTING_WORD.match(value):
                problem(spot, f"Value '{value}' should be one word or a whole number. It's what gets saved; DisplayName is what players read.")
            if not row.get("DisplayName", "").strip():
                problem(spot, "DisplayName is empty. The settings screen shows it.")
            if (setting, value) in seen:
                problem(spot, f"{setting} already has an option with the Value {value}.")
            seen.add((setting, value))

    if captions is not None:
        where = "Data/UI/DT_SoundCaptions.csv"
        for name, row in captions.items():
            spot = f"{where}, row {name}"
            caption = row.get("Caption", "")
            if not (caption.startswith("[") and caption.endswith("]")):
                problem(spot, "Caption should be in square brackets, like [Phone buzzes], so nobody mistakes it for speech.")
            if len(caption) > 40:
                problem(spot, f"Caption is {len(caption)} characters; keep it to one line of 40.")
            if not row.get("SeenAs", "").strip():
                problem(spot, "SeenAs is empty. Say what a player sees when this sound plays, or give the sound something to see.")


def check_soundscape(rows):
    """Links and design rules for DT_Soundscape, explained in docs/audio/README.md."""
    where = f"Data/{SOUNDSCAPE}"
    places = {}
    if STUDIO_LAYOUT.is_file():
        with STUDIO_LAYOUT.open(newline="", encoding="utf-8") as f:
            places = {row["Name"]: row for row in csv.DictReader(f)}
    files = {path.stem for path in SOUND_SOURCES.rglob("*.wav")}
    used = set()
    for name, row in rows.items():
        spot = f"{where}, row {name}"
        version, kind = num(row, "Version"), row.get("Kind")
        sound, takes, event = row.get("Sound", ""), num(row, "Takes") or 1, row.get("StartsOn", "")

        if sound == "None":
            problem(f"{spot}, Sound", "every row needs a sound.")
            continue
        check_asset_path(where, name, "Sound", sound, "MS" if takes > 1 else "SW")
        asset = sound.rpartition(".")[2]
        wanted = [f"SW_{asset.partition('_')[2]}_{take:02d}" for take in range(1, int(takes) + 1)] if takes > 1 else [asset]
        used.update(wanted)
        for missing in sorted(set(wanted) - files):
            problem(f"{spot}, Sound", f"there is no {missing}.wav under SourceArt/Audio.")
        if (kind == "Loop") != asset.endswith("_Loop") and kind != "Spot":
            problem(f"{spot}, Sound", "a Loop needs a file whose name ends in _Loop, and a Cue needs one that doesn't.")

        place = row.get("Place", "")
        if place != "Room" and places:
            if place not in places:
                problem(f"{spot}, Place", f"'{place}' is not Room or a Name in docs/level/studio-layout.csv.")
            elif version is not None and int(places[place]["Version"]) > version:
                problem(f"{spot}, Place", f"{place} only arrives in version {places[place]['Version']}.")

        start, end = num(row, "FromHour"), num(row, "ToHour")
        if None not in (start, end) and start == end:
            problem(spot, "FromHour and ToHour are the same, so it would never play. Use 0 and 24 for all day.")
        low, high = num(row, "MinTension"), num(row, "MaxTension")
        if None not in (low, high) and low > high:
            problem(spot, "MinTension is above MaxTension, so it would never play.")
        if version == 1 and low:
            problem(spot, "version one has no heat, so tension stays at 0 and this would never play. Set MinTension to 0.")

        hush, hush_seconds = row.get("HushedBy", ""), num(row, "HushSeconds")
        for column, value in (("StartsOn", event), ("HushedBy", hush)):
            if value != "None" and not EVENT_TAG.match(value):
                problem(f"{spot}, {column}", f"'{value}' should be None or an event name like Heat.Knock.Police.")
        if hush_seconds is not None and (hush != "None") != (hush_seconds > 0):
            problem(spot, "HushedBy and HushSeconds go together: an event and how long the sound stays off, or None and 0.")
        if kind == "Cue" and event == "None":
            problem(f"{spot}, StartsOn", "a Cue plays once when something happens, so it needs an event.")
        shortest, longest = num(row, "MinGapSeconds"), num(row, "MaxGapSeconds")
        if None not in (shortest, longest):
            if kind == "Spot" and not 0 < shortest <= longest:
                problem(spot, "a Spot needs a MinGapSeconds above 0 and a MaxGapSeconds at least as long.")
            if kind != "Spot" and (shortest or longest):
                problem(spot, "only a Spot has gaps. Leave MinGapSeconds and MaxGapSeconds at 0.")
        if num(row, "Volume") == 0:
            problem(f"{spot}, Volume", "is 0, so nobody would hear it.")
    for unused in sorted(files - used):
        problem(where, f"SourceArt/Audio has {unused}.wav, but no row plays it.")


def check_crafting(equipment, heat_events, items, recipes, steps):
    """Links and design rules for the crafting tables in Data/Crafting."""
    if items is None or recipes is None or steps is None:
        return
    equipment = equipment or {}
    items_where = "Data/Crafting/DT_CraftItems.csv"
    recipes_where = "Data/Crafting/DT_Recipes.csv"
    steps_where = "Data/Crafting/DT_RecipeSteps.csv"

    # Recipes name crafting items and equipment rows alike, so a name must mean one thing.
    for name in items:
        if name in equipment:
            problem(items_where, f"row {name} has the same name as a row in DT_Equipment. "
                                 "Recipes look names up in both tables, so rename one of them.")
    things = {**equipment, **items}

    for name, row in items.items():
        check_reference(items_where, name, "BoughtAs", row.get("BoughtAs", ""), "DT_Equipment",
                        equipment, version=num(row, "Version"))

    steps_by_recipe = {}
    for name, row in steps.items():
        recipe = row.get("Recipe", "")
        spot = f"{steps_where}, row {name}"
        if recipe not in recipes:
            problem(spot, f"Recipe '{recipe}' is not a row in DT_Recipes.")
            continue
        steps_by_recipe.setdefault(recipe, []).append((name, row))
        version, recipe_version = num(row, "Version"), num(recipes[recipe], "Version")
        if version is not None and recipe_version is not None and version != recipe_version:
            problem(spot, f"Version is {version:g} but its recipe {recipe} is version {recipe_version:g}. "
                          "A step arrives with its recipe.")
        check_reference(steps_where, name, "Hazard", row.get("Hazard", ""), "DT_HeatEvents",
                        heat_events, version=version)
        perfect, window = num(row, "PerfectBand"), num(row, "Window")
        hazard_beyond = num(row, "HazardBeyond")
        if perfect is not None and window is not None and not perfect < window:
            problem(spot, "PerfectBand must be smaller than Window: the step scores 1 inside PerfectBand "
                          "and 0 at Window.")
        has_hazard = row.get("Hazard", "None") != "None"
        if has_hazard and not hazard_beyond:
            problem(spot, "Hazard is set but HazardBeyond is 0, so it can never go off.")
        if hazard_beyond and not has_hazard:
            problem(spot, "HazardBeyond is set but Hazard is None. Name the heat event it sets off.")
        if hazard_beyond and perfect is not None and hazard_beyond <= perfect:
            problem(spot, "HazardBeyond must be bigger than PerfectBand, or a perfect step sets off the hazard.")
        if row.get("bHazardRuinsOutput") == "True" and not has_hazard:
            problem(spot, "bHazardRuinsOutput is True but the step has no Hazard.")
        control, source = row.get("Control"), row.get("TargetSource")
        if control == "Weight" and has_hazard:
            problem(spot, "a Weight step is a measurement and can't have a hazard.")
        if source == "Order":
            if control != "Weight":
                problem(spot, "only a Weight step can take its target from the order.")
            if num(row, "Target"):
                problem(spot, "Target must be 0 when TargetSource is Order: the order's grams are the target.")

    for name, row in recipes.items():
        spot = f"{recipes_where}, row {name}"
        version = num(row, "Version")
        check_reference(recipes_where, name, "Station", row.get("Station", ""), "DT_Equipment",
                        equipment, version=version)
        check_reference(recipes_where, name, "Tool", row.get("Tool", ""), "DT_Equipment",
                        equipment, version=version)
        for column in ("Input1", "Input2", "Output", "Byproduct"):
            check_reference(recipes_where, name, column, row.get(column, ""),
                            "DT_CraftItems or DT_Equipment", things, allow_none=column != "Output",
                            version=version)
        recipe_steps = sorted(steps_by_recipe.get(name, []), key=lambda step: num(step[1], "StepOrder") or 0)
        orders = [int(num(step, "StepOrder") or 0) for _, step in recipe_steps]
        if not recipe_steps:
            problem(spot, "has no steps in DT_RecipeSteps. Every recipe needs at least one.")
        elif orders != list(range(1, len(orders) + 1)):
            problem(spot, f"its steps are numbered {', '.join(map(str, orders))}; "
                          "StepOrder should run 1, 2, 3 with no gaps or repeats.")
        weighs_to_order = any(step.get("TargetSource") == "Order" for _, step in recipe_steps)
        for column in ("Input1", "Input2"):
            item, amount = row.get(column, "None"), num(row, column + "Amount")
            if item == "None":
                if amount:
                    problem(spot, f"{column}Amount is set but {column} is None.")
            elif amount == 0:
                unit = things.get(item, {}).get("Unit")
                if unit != "Grams" or not weighs_to_order:
                    problem(spot, f"{column}Amount is 0. Only a Grams item weighed out by a Weight step "
                                  "with TargetSource Order may leave its amount at 0.")
        output, output_amount = row.get("Output", "None"), num(row, "OutputAmount")
        if output_amount == 0 and things.get(output, {}).get("Unit") != "Grams":
            problem(spot, "OutputAmount is 0. Only a Grams output, whose weight comes from somewhere else "
                          "such as the plant sim, may be 0.")
        if row.get("Byproduct", "None") == "None" and num(row, "ByproductAmount"):
            problem(spot, "ByproductAmount is set but Byproduct is None.")
        if row.get("Byproduct", "None") != "None" and not num(row, "ByproductAmount"):
            problem(spot, "Byproduct is set but ByproductAmount is 0.")


def check_progression(rows_of):
    """Links and design rules for the progression tables in Data/Progression."""
    skills = rows_of("Progression/DT_Skills.csv")
    if skills is None:
        return
    skill_rules = rows_of("Progression/DT_SkillRules.csv") or {}
    xp = rows_of("Progression/DT_SkillXp.csv") or {}
    milestones = rows_of("Progression/DT_SkillMilestones.csv") or {}
    contacts = rows_of("Progression/DT_Contacts.csv") or {}
    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    rungs = rows_of("Progression/DT_Rungs.csv") or {}
    pacing = rows_of("Progression/DT_Pacing.csv") or {}
    carryover = rows_of("Progression/DT_CaughtCarryover.csv") or {}
    backgrounds = rows_of("Progression/DT_Backgrounds.csv") or {}
    traits = rows_of("Progression/DT_Traits.csv") or {}
    recipes = rows_of("Crafting/DT_Recipes.csv") or {}
    equipment = rows_of("Growing/DT_Equipment.csv") or {}
    characters = rows_of("Story/DT_Characters.csv")
    craft_rules = rows_of(CRAFT_RULES) or {}
    strains = rows_of(PLANT_STRAINS)
    folder = "Data/Progression/"
    grants = {row["Grants"] for row in unlocks.values()}
    lessons = {row["Source"] for row in xp.values() if row["Kind"] == "Lesson"}

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else None

    def spot(table, name):
        return f"{folder}{table}, row {name}"

    def not_before(table, name, row, column, target_table, target_rows, value):
        """value names a row of target_rows; it must not arrive later than this row."""
        if value == "None" or target_rows is None:
            return
        if value not in target_rows:
            problem(f"{spot(table, name)}, {column}", f"'{value}' is not a row in {target_table}.")
            return
        mine, theirs = release(row), release(target_rows[value])
        if None not in (mine, theirs) and theirs > mine:
            problem(f"{spot(table, name)}, {column}",
                    f"points at {value}, which only arrives in {RELEASES[theirs]}, after this row's {RELEASES[mine]}.")
        version, other = num(row, "Version"), num(target_rows[value], "Version")
        if version and (other == 0 or (other is not None and other > version)):
            problem(f"{spot(table, name)}, {column}",
                    f"points at {value}, which the demo doesn't load by version {version:g}.")

    def requirement(table, name, row, kind_column, target_column, amount_column):
        kind, target, amount = row.get(kind_column), row.get(target_column), num(row, amount_column)
        where = spot(table, name)
        named = {"Skill": ("DT_Skills", skills), "Contact": ("DT_Contacts", contacts),
                 "Background": ("DT_Backgrounds", backgrounds)}
        if kind in named:
            label, rows = named[kind]
            if target not in rows:
                problem(where, f"{kind_column} {kind} needs {target_column} to be a row in {label}, not '{target}'.")
        elif kind == "Owns":
            if target not in grants:
                problem(where, f"{kind_column} Owns needs {target_column} to be something DT_Unlocks grants, not '{target}'.")
        elif kind == "Visits":
            if target == "None":
                problem(where, f"{kind_column} Visits needs {target_column} to name the place.")
        elif target != "None":
            problem(where, f"{kind_column} {kind} takes no {target_column}; use None.")
        if kind == "Skill" and amount is not None and not 1 <= amount <= 10:
            problem(where, f"{amount_column} is a skill level, so it must be 1 to 10.")
        if kind in ("None", "Contact", "Owns", "Background") and amount:
            problem(where, f"{kind_column} {kind} takes no {amount_column}; use 0.")
        if kind not in ("None", "Contact", "Owns", "Background", "Record") and not amount:
            problem(where, f"{kind_column} {kind} needs an {amount_column} above 0.")

    # Every row a demo version loads belongs to the stage that version folds into, or later.
    for table in ("DT_Skills", "DT_SkillXp", "DT_SkillMilestones", "DT_Contacts", "DT_Unlocks"):
        for name, row in (rows_of(f"Progression/{table}.csv") or {}).items():
            version, mine = num(row, "Version"), release(row)
            if version and mine is not None and int(version) in VERSION_FOLDS:
                fold = RELEASES.index(VERSION_FOLDS[int(version)])
                if mine < fold:
                    problem(spot(table, name), f"demo version {version:g} folds into {RELEASES[fold]}, "
                                               f"so Release can't be the earlier {RELEASES[mine]}.")

    # Skills: every crafting skill exists, and each skill's teacher teaches it.
    for skill in CRAFT_SKILLS:
        if skill != "None" and skill not in skills:
            problem(f"{folder}DT_Skills", f"has no row {skill}, which DT_Recipes' Skill column uses.")
    for name, recipe in recipes.items():
        not_before("DT_Recipes (via Skill)", name, {"Release": "Later", "Version": recipe.get("Version", "0")},
                   "Skill", "DT_Skills", skills, recipe.get("Skill", "None"))
    for name, row in skills.items():
        not_before("DT_Skills", name, {"Release": "Later", "Version": "0"}, "Teacher", "DT_Contacts", contacts, row["Teacher"])
        teacher = contacts.get(row["Teacher"])
        if teacher is not None and teacher["Teaches"] != name:
            problem(spot("DT_Skills", name), f"Teacher {row['Teacher']} teaches {teacher['Teaches']} in DT_Contacts, not {name}.")

    # Skill rules: the rows the crafting model and the presets need, and a sane curve.
    for needed in ("VersionOne", "Demo", "Standard"):
        if skill_rules and needed not in skill_rules:
            problem(f"{folder}DT_SkillRules.csv", f"needs a row named {needed}.")
    for name, row in skill_rules.items():
        cap, top = num(row, "SelfTaughtCap"), num(row, "MaxSkillLevel")
        if None not in (cap, top) and cap > top:
            problem(spot("DT_SkillRules", name), "SelfTaughtCap can't be above MaxSkillLevel.")
        if num(row, "RepeatFalloff") == 0 and num(row, "RepeatsBeforeFalloff") == 0:
            problem(spot("DT_SkillRules", name), "with no repeats and a falloff of 0, nothing would ever give practice.")
    for name, row in (rows_of("Core/DT_GameRules.csv") or {}).items():
        check_reference("Data/Core/DT_GameRules.csv", name, "SkillRules", row.get("SkillRules", ""),
                        "DT_SkillRules", skill_rules or None, allow_none=False)
        version, scale = num(row, "DemoVersion"), num(skill_rules.get(row.get("SkillRules"), {}), "SkillXpScale")
        if version and scale and version < SKILLS_GROW_FROM_VERSION:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, SkillRules",
                    f"demo version {version:g} comes before skills grow (version {SKILLS_GROW_FROM_VERSION}), so it needs a "
                    f"DT_SkillRules row with SkillXpScale 0, such as VersionOne. {row['SkillRules']} has {scale:g}.")

    # Practice sources.
    for name, row in xp.items():
        where, kind, source, skill = spot("DT_SkillXp", name), row["Kind"], row["Source"], row["Skill"]
        if skill == "Any":
            if kind != "Teach":
                problem(where, "Skill Any is only for Teach rows: teaching gives practice in whatever you teach.")
        else:
            not_before("DT_SkillXp", name, row, "Skill", "DT_Skills", skills, skill)
            if kind == "Teach":
                problem(where, "a Teach row gives practice in whatever is taught, so its Skill is Any.")
        if source.startswith(NO_PRACTICE_FROM):
            problem(where, f"'{source}' is product use. Content rule 3: using product never gives practice.")
        if kind == "Recipe":
            recipe = recipes.get(source)
            if recipe is None:
                problem(where, f"Recipe rows name a row in DT_Recipes, and '{source}' isn't one.")
            elif recipe.get("Skill") != skill:
                problem(where, f"recipe {source} trains {recipe.get('Skill')} in DT_Recipes, not {skill}.")
            if num(row, "Xp"):
                problem(where, "a Recipe row's Xp lives in DT_Recipes, so it is 0 here.")
        elif kind == "Lesson":
            teacher = contacts.get(source)
            if teacher is None:
                problem(where, f"Lesson rows name a teacher in DT_Contacts, and '{source}' isn't one.")
            elif teacher["Teaches"] != skill:
                problem(where, f"{source} teaches {teacher['Teaches']} in DT_Contacts, not {skill}.")
        elif kind == "Event" or (kind == "Teach" and "." in source):
            if not EVENT_TAG.match(source):
                problem(where, f"'{source}' should be a game event such as Grow.Plant.Harvested.")
        elif not ROW_NAME.match(source):
            problem(where, f"'{source}' should name the place or item as one word.")
        if kind != "Recipe" and not num(row, "Xp"):
            problem(where, "Xp is 0, so this row would never give practice.")

    # Milestones: real skills and levels, honest targets, and one for every practice route.
    top = num(skill_rules.get("Standard", {}), "MaxSkillLevel") or 10
    told = set()
    for name, row in milestones.items():
        where, skill, effect, target = spot("DT_SkillMilestones", name), row["Skill"], row["Effect"], row["Target"]
        level, amount = num(row, "Level"), num(row, "Amount")
        not_before("DT_SkillMilestones", name, row, "Skill", "DT_Skills", skills, skill)
        if level is not None and level > top:
            problem(where, f"Level {level:g} is above the Standard MaxSkillLevel {top:g}.")
        if effect in FLAG_EFFECTS and amount:
            problem(where, f"{effect} is a yes or no, so Amount is 0.")
        if effect not in FLAG_EFFECTS and not amount:
            problem(where, f"{effect} needs an Amount above 0.")
        if effect == "UnlockRoute":
            route = unlocks.get(target)
            if route is None:
                problem(where, f"UnlockRoute needs Target to be a row in DT_Unlocks, not '{target}'.")
            elif (route["Route"], route["Through"], num(route, "Level")) != ("Practice", skill, level):
                problem(where, f"{target} in DT_Unlocks isn't the Practice route through {skill} at level {level:g}.")
            else:
                told.add(target)
        elif target in ("RevealEdgesLevel", "RevealPerfectLevel"):
            standard = craft_rules.get("Standard")
            if skill not in CRAFT_SKILLS:
                problem(where, f"{target} is a crafting number, but {skill} isn't a crafting skill.")
            elif standard is not None and num(standard, target) != level:
                problem(where, f"Level {level:g} must match DT_CraftRules {target} ({standard.get(target)}), "
                               "which is where the crafting model reads it.")
        elif target != "None":
            problem(where, f"Target is only for UnlockRoute and the crafting reveal levels; use None, not '{target}'.")

    # Contacts.
    for name, row in contacts.items():
        if characters is not None:
            not_before("DT_Contacts", name, row, "Character", "DT_Characters", characters, row["Character"])
        if row["Teaches"] != "None":
            not_before("DT_Contacts", name, {"Release": "Later", "Version": "0"}, "Teaches", "DT_Skills", skills, row["Teaches"])
            if xp and name not in lessons:
                problem(spot("DT_Contacts", name), f"teaches {row['Teaches']}, but DT_SkillXp has no Lesson row with the Source {name}, "
                                                   "so the lesson would teach nothing.")
        if row["IntroducedBy"] == name:
            problem(spot("DT_Contacts", name), "a contact can't introduce themselves.")
        not_before("DT_Contacts", name, row, "IntroducedBy", "DT_Contacts", contacts, row["IntroducedBy"])
        requirement("DT_Contacts", name, row, "MeetReqKind", "MeetReqTarget", "MeetReqAmount")

    # Unlock routes: people or practice, never practice alone.
    by_grant = {}
    for name, row in unlocks.items():
        where, route, through, level = spot("DT_Unlocks", name), row["Route"], row["Through"], num(row, "Level")
        by_grant.setdefault(row["Grants"], set()).add(route)
        if route == "People":
            not_before("DT_Unlocks", name, row, "Through", "DT_Contacts", contacts, through)
            if through == "None":
                problem(where, "a People route names the contact in Through.")
        elif route == "Practice":
            not_before("DT_Unlocks", name, row, "Through", "DT_Skills", skills, through)
            if through == "None" or not level:
                problem(where, "a Practice route names the skill in Through and the level in Level.")
            if name not in told:
                problem(where, "no row of DT_SkillMilestones tells the player about this route (Effect UnlockRoute).")
        elif through != "None":
            problem(where, f"a {route} route has no Through; use None.")
        if route != "Practice" and level:
            problem(where, "Level is only for Practice routes; use 0.")
        kind, grant_row = row["GrantKind"], row["GrantRow"]
        if kind == "Equipment":
            not_before("DT_Unlocks", name, row, "GrantRow", "DT_Equipment", equipment, grant_row)
            if route == "Purchase" and num(row, "CostUSD"):
                problem(where, "an Equipment purchase takes its price from DT_Equipment, so CostUSD is 0.")
        elif kind == "Recipe":
            not_before("DT_Unlocks", name, row, "GrantRow", "DT_Recipes", recipes, grant_row)
        elif kind == "Front" and grant_row != "None":
            fronts = rows_of("Money/DT_FrontTypes.csv")
            if fronts is not None and grant_row not in fronts:
                problem(where, f"GrantRow '{grant_row}' is not a row in DT_FrontTypes.")
            if route == "Purchase" and num(row, "CostUSD"):
                problem(where, "a front bought outright takes its price from DT_FrontTypes, so CostUSD is 0.")
        elif kind == "Crew" and row["Grants"] not in CREW_ROLES:
            problem(where, f"Grants '{row['Grants']}' is not a role in DT_CrewRoles.")
        elif kind != "Front" and grant_row != "None":
            problem(where, "GrantRow is only for Equipment, Recipe and Front grants; use None.")
        cost, money = num(row, "CostUSD"), row["MoneyKind"]
        if cost and money == "None":
            problem(where, "CostUSD is set, so MoneyKind says whether it takes Dirty, Clean or Either money.")
        if not cost and money != "None":
            problem(where, "MoneyKind is set but CostUSD is 0.")
        requirement("DT_Unlocks", name, row, "ReqKind", "ReqTarget", "ReqAmount")
    for grant, routes in by_grant.items():
        if routes == {"Practice"}:
            problem(f"{folder}DT_Unlocks.csv", f"{grant} can only be reached by practice. Give it a People or "
                                               "Purchase route too: nothing waits on grinding alone.")

    # The ladder.
    order = sorted(rungs.values(), key=lambda row: num(row, "Order") or 0)
    names = sorted(rungs, key=lambda name: num(rungs[name], "Order") or 0)
    if [num(row, "Order") for row in order] != [float(i) for i in range(1, len(order) + 1)]:
        problem(f"{folder}DT_Rungs.csv", "Order must count 1, 2, 3 and so on with no gaps or repeats.")
    for index, (name, row) in enumerate(zip(names, order)):
        where = spot("DT_Rungs", name)
        if row["EntryGrant"] != "None" and row["EntryGrant"] not in grants:
            problem(where, f"EntryGrant '{row['EntryGrant']}' isn't something DT_Unlocks grants.")
        if index == 0 and num(row, "TargetStartDay") != 0:
            problem(where, "the first rung starts on day 0.")
        if index > 0:
            before = order[index - 1]
            if num(row, "TargetStartDay") <= num(before, "TargetStartDay"):
                problem(where, "TargetStartDay must be later than the rung before.")
            if release(row) is not None and release(before) is not None and release(row) < release(before):
                problem(where, "Release can't be earlier than the rung before.")
        if num(row, "SalesFullPerWeekUSD") < num(row, "SalesStartPerWeekUSD"):
            problem(where, "SalesFullPerWeekUSD is below SalesStartPerWeekUSD.")

    # Pacings.
    if pacing:
        for column in ("bDefaultSolo", "bDefaultServer"):
            chosen = [name for name, row in pacing.items() if row[column] == "True"]
            if len(chosen) != 1:
                problem(f"{folder}DT_Pacing.csv", f"exactly one row needs {column} True, not {len(chosen)}.")
    for name, row in pacing.items():
        where = f"{folder}DT_Pacing.csv"
        check_reference(where, name, "SkillRules", row["SkillRules"], "DT_SkillRules", skill_rules, allow_none=False)
        check_reference(where, name, "StarterStrain", row["StarterStrain"], "DT_PlantStrains", strains, allow_none=False)
        check_reference(where, name, "Background", row["Background"], "DT_Backgrounds", backgrounds, allow_none=False)
        if num(row, "FirstThousandMinHours") >= num(row, "FirstThousandMaxHours"):
            problem(spot("DT_Pacing", name), "FirstThousandMinHours must be below FirstThousandMaxHours.")

    # Getting caught takes holdings, never skills (#215); the secure stash survives arrest (#116).
    for name, outcomes in (("Skills", OUTCOMES[:6]), ("SecureStash", OUTCOMES[:6])):
        row = carryover.get(name)
        if carryover and row is None:
            problem(f"{folder}DT_CaughtCarryover.csv", f"needs a row named {name}.")
        elif row is not None:
            for outcome in outcomes:
                if num(row, outcome) != 100:
                    problem(spot("DT_CaughtCarryover", name), f"{outcome} must keep 100: "
                            + ("getting caught never takes a skill (#215)." if name == "Skills"
                               else "the secure stash survives arrest (#116)."))

    # Backgrounds and traits.
    for name, row in backgrounds.items():
        where = spot("DT_Backgrounds", name)
        for column, level in (("Skill1", "Skill1Level"), ("Skill2", "Skill2Level")):
            if row[column] == "None":
                if num(row, level):
                    problem(where, f"{level} is set but {column} is None.")
            else:
                not_before("DT_Backgrounds", name, row, column, "DT_Skills", skills, row[column])
                if not num(row, level):
                    problem(where, f"{column} is set but {level} is 0.")
        if row["StartingContact"] != "None":
            not_before("DT_Backgrounds", name, row, "StartingContact", "DT_Contacts", contacts, row["StartingContact"])
        if row["StartingGrant"] != "None" and row["StartingGrant"] not in grants:
            problem(where, f"StartingGrant '{row['StartingGrant']}' isn't something DT_Unlocks grants.")
        if row["Axis"] != "Place" and any(num(row, c) != 1 for c in
                                          ("RentMultiplier", "WholesaleMultiplier", "LifestyleHeatMultiplier")):
            problem(where, "only Place backgrounds change rent, wholesale or lifestyle heat; keep them at 1.")
        if row["Axis"] != "Money" and any(num(row, c) for c in
                                          ("StartingCashUSD", "TrustUSD", "AllowancePerMonthUSD", "CoverPerMonthUSD")):
            problem(where, "only Money backgrounds set money; keep it at 0.")
    for name, row in traits.items():
        where = spot("DT_Traits", name)
        if row["Skill"] == "None":
            if num(row, "PracticeMultiplier") != 1 or num(row, "StartLevelBonus"):
                problem(where, "with no Skill, PracticeMultiplier is 1 and StartLevelBonus is 0.")
        else:
            not_before("DT_Traits", name, row, "Skill", "DT_Skills", skills, row["Skill"])
        if row["Effect"] == "None" and num(row, "EffectAmount"):
            problem(where, "EffectAmount is set but Effect is None.")
        if row["Effect"] != "None" and not num(row, "EffectAmount"):
            problem(where, f"{row['Effect']} needs an EffectAmount.")
        if row["Kind"] == "Perk" and num(row, "PracticeMultiplier") < 1:
            problem(where, "a perk can't slow practice down.")
        if row["Kind"] == "Flaw" and num(row, "PracticeMultiplier") > 1:
            problem(where, "a flaw can't speed practice up.")


def check_money(game_rules, money_rules, laws, fronts):
    """Links and design rules for the money tables in Data/Money (stage 3 and later)."""
    if game_rules:
        where = "Data/Core/DT_GameRules.csv"
        for name, row in game_rules.items():
            value = row.get("MoneyRules", "")
            check_reference(where, name, "MoneyRules", value, "DT_MoneyRules", money_rules)
            if name in DEMO_PRESETS and value != "None":
                problem(f"{where}, row {name}, MoneyRules",
                        "must be None: money washing stays switched off in the one-room demo. "
                        "It arrives with the stage 3 slice, in a preset of its own.")
    if money_rules is None or laws is None:
        return
    rules_where = "Data/Money/DT_MoneyRules.csv"
    laws_where = "Data/Money/DT_MoneyLaws.csv"
    in_force = {}
    for name, row in laws.items():
        if row.get("bInForce") != "True":
            continue
        key = (row.get("Jurisdiction", ""), row.get("Rule", ""))
        if key in in_force:
            problem(laws_where, f"rows {in_force[key]} and {name} are both in force for {key[1]} in {key[0]}. "
                                "Switch one off (bInForce False).")
        in_force[key] = name
    for name, row in money_rules.items():
        place = row.get("Jurisdiction", "")
        if not any(key[0] == place for key in in_force):
            problem(f"{rules_where}, row {name}, Jurisdiction",
                    f"no row of DT_MoneyLaws is in force for {place}, so no law would apply.")
        if (place, "Structuring") in in_force and (place, "CashDepositReport") not in in_force:
            problem(f"{rules_where}, row {name}",
                    f"Structuring is in force in {place} but CashDepositReport isn't, so there is no limit to split deposits under.")
    if fronts:
        where = "Data/Money/DT_FrontTypes.csv"
        for name, row in fronts.items():
            standard, most = num(row, "StandardMachines"), num(row, "MaxMachines")
            if standard is not None and most is not None and most < standard:
                problem(f"{where}, row {name}", "MaxMachines must be at least StandardMachines.")


def check_world(rows_of):
    """Links and design rules for the world tables in Data/World (stage 2 and later).
    Tools/make-world-map.py checks the geometry: overlaps, distances, demand and build weeks."""
    districts = rows_of("World/DT_Districts.csv") or {}
    blocks = rows_of("World/DT_Blocks.csv") or {}
    places = rows_of("World/DT_Places.csv") or {}
    properties = rows_of("World/DT_Properties.csv") or {}
    backgrounds = rows_of("Progression/DT_Backgrounds.csv") or {}
    contacts = rows_of("Progression/DT_Contacts.csv") or {}
    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    fronts = rows_of("Money/DT_FrontTypes.csv") or {}
    game_rules = rows_of("Core/DT_GameRules.csv") or {}
    folder = "Data/World/"

    def when(value):
        return RELEASES.index(value) if value in RELEASES else len(RELEASES)

    def link(where, row, column, target, rows, allow_none=True):
        """The cell names a row of rows, and that row doesn't arrive later than this one."""
        value = row.get(column, "")
        if value == "None" and allow_none:
            return
        if value not in rows:
            problem(f"{where}, {column}", f"'{value}' is not a row in {target}.")
        elif when(rows[value].get("Release")) > when(row.get("Release")):
            problem(f"{where}, {column}", f"points at {value}, which only arrives in {rows[value].get('Release')}, "
                                          f"after this row's {row.get('Release')}.")

    for name, row in districts.items():
        where = f"{folder}DT_Districts.csv, row {name}"
        place = row.get("Place", "")
        if backgrounds and backgrounds.get(place, {}).get("Axis") != "Place":
            problem(f"{where}, Place", f"'{place}' must be a Place row in DT_Backgrounds: its "
                                       "WholesaleMultiplier applies to what you buy in this district.")
        first = min((when(block.get("Release")) for block in blocks.values() if block.get("District") == name), default=None)
        if first is None:
            problem(where, "has no blocks in DT_Blocks.")
        elif first != when(row.get("Release")):
            problem(f"{where}, Release", "should be the release of the district's first block in DT_Blocks.")

    for name, row in blocks.items():
        where = f"{folder}DT_Blocks.csv, row {name}"
        link(where, row, "District", "DT_Districts", districts, allow_none=False)
        if when(row.get("WalkRelease")) < when(row.get("Release")):
            problem(f"{where}, WalkRelease", "a block's people exist (Release) before or when you can walk there.")
        people, share, spend = (num(row, c) for c in ("Residents", "CustomerShare", "SpendPerCustomerUSD"))
        if people and not (share and spend):
            problem(where, "has residents, so it needs a CustomerShare and a SpendPerCustomerUSD above 0.")

    for name, row in places.items():
        where = f"{folder}DT_Places.csv, row {name}"
        # A set, such as the county jail in stage 2, may open before the block around it does.
        if row.get("Block") != "None" and row.get("Block") not in blocks:
            problem(f"{where}, Block", f"'{row.get('Block')}' is not a row in DT_Blocks.")
        if when(row.get("EnterRelease")) < when(row.get("Release")):
            problem(f"{where}, EnterRelease", "you can't go inside before the place exists (Release).")
        if row.get("Contact") != "None" and row.get("Contact") not in contacts:
            problem(f"{where}, Contact", f"'{row.get('Contact')}' is not a row in DT_Contacts.")
        if row.get("Kind") == "School" and row.get("EnterRelease") != "Never":
            problem(f"{where}, EnterRelease", "a school stays shut to the player: use Never (content rule 5).")

    # Everyone you can meet or visit is somewhere on the map by the time you can meet them.
    # The Plumber is the exception: the demo's first contact lives in your phone.
    for name, row in contacts.items():
        homes = [place for place in places.values() if place.get("Contact") == name]
        if name != "Plumber" and not any(when(place.get("Release")) <= when(row.get("Release")) for place in homes):
            problem(f"Data/Progression/DT_Contacts.csv, row {name}",
                    f"has no place in DT_Places by {row.get('Release')}. Name the contact in the row of the place they're found.")
    for table, kind, target in (("DT_Contacts", "MeetReqKind", "MeetReqTarget"), ("DT_Unlocks", "ReqKind", "ReqTarget")):
        for name, row in (rows_of(f"Progression/{table}.csv") or {}).items():
            if row.get(kind) == "Visits" and row.get(target) not in places:
                problem(f"Data/Progression/{table}.csv, row {name}, {target}",
                        f"'{row.get(target)}' is not a row in DT_Places, so the visit could never happen.")

    waiting = set()
    for name, row in properties.items():
        where = f"{folder}DT_Properties.csv, row {name}"
        if row.get("Release") == "Stage1":  # the demo's room exists before the block around it does
            check_reference(f"{folder}DT_Properties.csv", name, "Block", row.get("Block", ""), "DT_Blocks", blocks,
                            allow_none=False)
        else:
            link(where, row, "Block", "DT_Blocks", blocks, allow_none=False)
        link(where, row, "Place", "DT_Places", places)
        tenure, source, grant = row.get("Tenure"), row.get("PriceFrom"), row.get("Grant", "")
        front_type = row.get("FrontType", "")
        rent, upfront, price = (num(row, c) or 0 for c in ("RentPerWeekUSD", "UpfrontUSD", "PriceUSD"))
        routes = [route for route in unlocks.values() if route.get("Grants") == grant]
        if grant != "None":
            if not routes:
                problem(f"{where}, Grant", f"'{grant}' is not something DT_Unlocks grants.")
            elif min(when(route.get("Release")) for route in routes) > when(row.get("Release")):
                problem(f"{where}, Grant", f"{grant} only arrives after this row's {row.get('Release')}.")

        # One price for one thing: an amount that lives in another table is 0 here.
        if source == "Unlock":
            costs = [num(route, "CostUSD") for route in routes if num(route, "CostUSD")]
            move_in = rent * 52 / 12 * 2
            if not costs:
                problem(f"{where}, PriceFrom", "Unlock needs a Grant whose DT_Unlocks row has a CostUSD.")
            elif tenure in ("Rent", "Either") and abs(move_in - min(costs)) > 0.1 * min(costs):
                problem(f"{where}, RentPerWeekUSD",
                        f"a month's deposit and the first month's rent come to ${move_in:,.0f}, but DT_Unlocks charges "
                        f"${min(costs):,.0f} for {grant}. Bring them within 10%.")
        if source == "FrontType" and front_type not in fronts:
            if front_type == "None" or when(row.get("Release")) <= when("Stage3"):
                problem(f"{where}, FrontType", f"'{front_type}' is not a row in DT_FrontTypes, which holds this front's price.")
            else:
                waiting.add(front_type)
        if source != "Here" and (upfront or (price and tenure == "Buy") or (rent and source != "Unlock")):
            problem(where, f"PriceFrom is {source}, so the price lives there: use 0 here, or the two could disagree.")
        if source == "Here" and not (rent if tenure == "Rent" else price):
            problem(where, f"PriceFrom is Here, so a {tenure} property needs its price in this row.")
        if (tenure in ("Buy", "Either")) != (row.get("BuyRelease") != "Never"):
            problem(f"{where}, BuyRelease", "is the release you can buy it in: set it for Buy and Either, and use Never for the rest.")
        elif when(row.get("BuyRelease")) < when(row.get("Release")):
            problem(f"{where}, BuyRelease", "you can't buy it before it exists (Release).")
        if row.get("bMortgage") == "True" and not price:
            problem(f"{where}, bMortgage", "a bank lends against a price: set PriceUSD.")

        # The front you buy is the shop on the map, open the hours its believable takings count on.
        front, place = fronts.get(front_type), places.get(row.get("Place"))
        if front and place:
            hours = 7 * ((num(place, "CloseHour") or 0) - (num(place, "OpenHour") or 0))
            standard = num(front, "StandardOpenHoursPerWeek")
            if standard is not None and hours != standard:
                problem(f"{where}, Place", f"{row.get('Place')} is open {hours:g} hours a week, but DT_FrontTypes counts on {standard:g}.")

    room = properties.get("Halcyon_4B")
    if room and game_rules and num(room, "PowerLimitWatts") not in {num(row, "CircuitLimitWatts") for row in game_rules.values()}:
        problem(f"{folder}DT_Properties.csv, row Halcyon_4B, PowerLimitWatts", "must match CircuitLimitWatts in DT_GameRules.")
    if waiting:
        notes.append("Front sites on the map whose numbers still have to join Data/Money/DT_FrontTypes.csv (Update 2): "
                     + ", ".join(sorted(waiting)) + ".")


def check_law(game_rules, evidence, feeds, warrants, charges, rules):
    """Links and design rules for the case file's tables in Data/Law (stage 2 and later)."""
    for outcome in CASE_CAUGHT:
        if outcome not in OUTCOMES:
            problem("Tools/check-data.py, CASE_CAUGHT",
                    f"{outcome} is an outcome of the case file but not a column of DT_CaughtCarryover (OUTCOMES): "
                    "the carryover code couldn't find what getting caught takes.")
    if game_rules:
        where = "Data/Core/DT_GameRules.csv"
        for name, row in game_rules.items():
            value = row.get("CaseRules", "")
            check_reference(where, name, "CaseRules", value, "DT_CaseRules", rules)
            if name in DEMO_PRESETS and value != "None":
                problem(f"{where}, row {name}, CaseRules",
                        "must be None: the case file stays switched off in the one-room demo. "
                        "It arrives with stage 2, heat and AI cops, in a preset of its own.")
    evidence_where = "Data/Law/DT_CaseEvidence.csv"
    feeds_where = "Data/Law/DT_CaseFeeds.csv"
    release = {name: index for index, name in enumerate(CASE_RELEASES)}

    def later_than(row, other):
        mine, theirs = release.get(row.get("Release")), release.get(other.get("Release"))
        return mine is not None and theirs is not None and theirs > mine

    if evidence is not None:
        for name in evidence:
            if name not in CASE_EVIDENCE:
                problem(evidence_where, f"row {name} is not evidence the case file adds, so nothing would ever add it. "
                                        "A new kind of evidence needs code: ask Claude to add it to the case file.")
        for name in CASE_EVIDENCE:
            if name not in evidence:
                problem(evidence_where, f"has no row {name}. The case file adds this evidence, so it needs its numbers here.")
        for name, row in evidence.items():
            strength, cap = num(row, "Strength"), num(row, "MaxStrength")
            if strength is not None and cap is not None and cap < strength:
                problem(f"{evidence_where}, row {name}", "MaxStrength must be at least Strength.")
            if row.get("bOpensCase") == "True" and row.get("bNeedsOpenCase") == "True":
                problem(f"{evidence_where}, row {name}", "evidence can't both open a case and wait for one.")

    if feeds is not None:
        heat = [name for name, row in feeds.items() if row.get("Feed") == "Heat"]
        money = [name for name, row in feeds.items() if row.get("Feed") == "Money"]
        crew = [name for name, row in feeds.items() if row.get("Feed") == "Crew"]
        for name in heat:
            if name not in HEAT_EVENTS:
                problem(feeds_where, f"row {name} is a Heat feed, but not a heat event the heat model has.")
        for name in money:
            if name not in CASE_MONEY_SIGNALS:
                problem(feeds_where, f"row {name} is a Money feed, but not a signal the money model sends.")
        for name in crew:
            if name not in CASE_CREW_SIGNALS:
                problem(feeds_where, f"row {name} is a Crew feed, but not a signal the crew model sends.")
        for name in HEAT_EVENTS:
            if name not in heat:
                problem(feeds_where, f"has no Heat row {name}. Give every heat event a row (Evidence None if police never hear of it).")
        for name in CASE_MONEY_SIGNALS:
            if name not in money:
                problem(feeds_where, f"has no Money row {name}. Give every money signal a row.")
        for name in CASE_CREW_SIGNALS:
            if name not in crew:
                problem(feeds_where, f"has no Crew row {name}. Give every crew signal a row.")
        for name, row in feeds.items():
            target = row.get("Evidence", "")
            if evidence is not None and target in evidence and later_than(row, evidence[target]):
                problem(f"{feeds_where}, row {name}", f"feeds {target}, which only arrives in a later release.")
            if target == "None" and num(row, "StrengthPerUnit"):
                problem(f"{feeds_where}, row {name}", "StrengthPerUnit is set but Evidence is None.")

    if warrants is not None:
        for name in CASE_WARRANTS:
            if name not in warrants:
                problem("Data/Law/DT_CaseWarrants.csv", f"has no row {name}. The detective asks for this warrant.")
        for name in warrants:
            if name not in CASE_WARRANTS:
                problem("Data/Law/DT_CaseWarrants.csv", f"row {name} is not a warrant the case file knows.")

    if charges is not None:
        where = "Data/Law/DT_CaseCharges.csv"
        for name, row in charges.items():
            needs = [row.get(column, "None") for column in ("NeedsEvidence", "AlsoNeeds")]
            for column, target in zip(("NeedsEvidence", "AlsoNeeds"), needs):
                if evidence is not None and target in evidence and later_than(row, evidence[target]):
                    problem(f"{where}, row {name}, {column}", f"needs {target}, which only arrives in a later release.")
            if needs[0] == "None" and not num(row, "MinTrackStrength"):
                problem(f"{where}, row {name}", "a charge needs some evidence (NeedsEvidence) or a MinTrackStrength.")

    if rules is not None:
        where = "Data/Law/DT_CaseRules.csv"
        if "Stage2" not in rules:
            problem(where, "needs a row named Stage2: the case file switches on with it in stage 2.")
        for name, row in rules.items():
            lines = [num(row, c) for c in ("OpenCaseAt", "ReasonableSuspicionAt", "ProbableCauseAt", "BeyondDoubtAt")]
            if None not in lines and not lines[0] <= lines[1] < lines[2] < lines[3]:
                problem(f"{where}, row {name}", "the lines must go OpenCaseAt, then ReasonableSuspicionAt, "
                                                "ProbableCauseAt and BeyondDoubtAt, each above the last.")
            cold = num(row, "ColdBelow")
            if cold is not None and lines[0] is not None and not cold < lines[0]:
                problem(f"{where}, row {name}", "ColdBelow must be below OpenCaseAt, or a new case would go cold at once.")
            chances = [num(row, c) for c in ("SkippedStepChance", "CustodyGapChance")]
            if None not in chances and sum(chances) > 1:
                problem(f"{where}, row {name}", "SkippedStepChance and CustodyGapChance add up to more than 1.")


def check_crew(rows_of):
    """Links and design rules for the crew's tables in Data/Crew (Update 2; docs/crew.md)."""
    folder = "Data/Crew/"
    rules, roles, hires = (rows_of(f"Crew/DT_Crew{name}.csv") for name in ("Rules", "Roles", "Hires"))
    loyalty, mistakes = (rows_of(f"Crew/DT_Crew{name}.csv") for name in ("Loyalty", "Mistakes"))
    skills = rows_of("Progression/DT_Skills.csv") or {}
    contacts = rows_of("Progression/DT_Contacts.csv") or {}
    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    characters = rows_of("Story/DT_Characters.csv") or {}
    order = {name: index for index, name in enumerate(RELEASES)}

    def later(row, other):
        mine, theirs = order.get(row.get("Release")), order.get(other.get("Release"))
        return mine is not None and theirs is not None and theirs > mine

    game_rules = rows_of("Core/DT_GameRules.csv")
    if game_rules:
        where = "Data/Core/DT_GameRules.csv"
        for name, row in game_rules.items():
            value = row.get("CrewRules", "")
            check_reference(where, name, "CrewRules", value, "DT_CrewRules", rules)
            if name in DEMO_PRESETS and value != "None":
                problem(f"{where}, row {name}, CrewRules",
                        "must be None: there is no crew in the one-room demo. It arrives in Update 2, in a preset of its own.")

    for table, names, rows, what in (("DT_CrewRoles", CREW_ROLES, roles, "role"),
                                     ("DT_CrewLoyalty", CREW_LOYALTY, loyalty, "loyalty event")):
        where = f"{folder}{table}.csv"
        if rows is None:
            continue
        for name in rows:
            if name not in names:
                problem(where, f"row {name} is not a {what} the crew model knows. A new one needs code: ask Claude.")
        for name in names:
            if name not in rows:
                problem(where, f"has no row {name}. The crew model uses this {what}, so it needs its numbers here.")

    if roles is not None:
        hired = {row.get("Role") for row in (hires or {}).values()}
        by_mistake = {row.get("Role") for row in (mistakes or {}).values()}
        opened = {row.get("Grants") for row in unlocks.values() if row.get("GrantKind") == "Crew"}
        for name, row in roles.items():
            where = f"{folder}DT_CrewRoles.csv, row {name}"
            skill = row.get("Skill", "")
            if skills and skill not in skills:
                problem(where, f"Skill '{skill}' is not a row in DT_Skills.")
            elif skill in skills and later(row, skills[skill]):
                problem(where, f"uses {skill}, a skill that only arrives in a later release.")
            loss, skim = num(row, "NormalLossPercent"), num(row, "SkimMaxPercent")
            if None not in (loss, skim) and skim and not loss:
                problem(where, "SkimMaxPercent is set but NormalLossPercent is 0: with no honest loss to hide in, "
                               "the first short count would prove who took it.")
            if row.get("bPromotionOnly") == "True":
                if name in hired:
                    problem(where, "is a promotion only, but a DT_CrewHires row is hired straight into it.")
                continue
            if name not in hired:
                problem(where, "has nobody in DT_CrewHires who can fill it.")
            if unlocks and name not in opened:
                problem(where, "has no route in DT_Unlocks (GrantKind Crew), so the player could never hire one.")
            if name not in by_mistake:
                problem(where, "has no row in DT_CrewMistakes: give every job a way to go wrong that players will recognize.")
        for name, row in skills.items():
            role = row.get("CrewRole", "None")
            if role != "None" and role not in roles:
                problem(f"Data/Progression/DT_Skills.csv, row {name}, CrewRole", f"'{role}' is not a row in DT_CrewRoles.")
            elif role in roles and roles[role].get("Skill") != name:
                problem(f"Data/Progression/DT_Skills.csv, row {name}, CrewRole",
                        f"{role} uses {roles[role].get('Skill')} in DT_CrewRoles, so the two tables disagree.")

    if hires is not None:
        where = f"{folder}DT_CrewHires.csv"
        if len(hires) > MAX_HIRES:
            problem(where, f"has {len(hires)} rows; the crew model holds {MAX_HIRES}. Ask Claude to raise MaxHires.")
        for name, row in hires.items():
            spot = f"{where}, row {name}"
            person = row.get("Character", "None")
            if person != "None":
                if characters and person not in characters:
                    problem(f"{spot}, Character", f"'{person}' is not a row in DT_Characters.")
                elif person in characters:
                    for column in ("Age", "DisplayName"):
                        if row.get(column) != characters[person].get(column):
                            problem(f"{spot}, {column}", f"must match DT_Characters ({characters[person].get(column)}).")
                if row.get("bRepeats") == "True" or num(row, "Spread"):
                    problem(spot, "a person from the cast is hired once and is always themselves: bRepeats False and Spread 0.")
            through = row.get("Through", "None")
            if through != "None":
                if contacts and through not in contacts:
                    problem(f"{spot}, Through", f"'{through}' is not a row in DT_Contacts.")
                elif through in contacts and later(row, contacts[through]):
                    problem(f"{spot}, Through", f"{through} only arrives in a later release.")
            elif person == "None":
                problem(f"{spot}, Through", "somebody has to vouch for a stranger: name the contact who sends them.")
            level, top = num(row, "SkillLevel"), num(row, "MaxSkill")
            if None not in (level, top) and level > top:
                problem(spot, "SkillLevel can't be above MaxSkill.")
            role = row.get("Role")
            if roles is not None and role in roles and later(row, roles[role]):
                problem(spot, f"{role} only arrives in a later release.")

    if mistakes is not None and len(mistakes) > MAX_MISTAKES:
        problem(f"{folder}DT_CrewMistakes.csv", f"has {len(mistakes)} rows; the crew model holds {MAX_MISTAKES}. "
                                                "Ask Claude to raise MaxMistakes.")
    for name, row in (mistakes or {}).items():
        if row.get("HeatEvent") == "None" and num(row, "HeatTimes"):
            problem(f"{folder}DT_CrewMistakes.csv, row {name}", "HeatTimes is set but HeatEvent is None.")
        if row.get("HeatEvent") != "None" and not num(row, "HeatTimes"):
            problem(f"{folder}DT_CrewMistakes.csv, row {name}", "HeatEvent is set but HeatTimes is 0, so nobody would notice.")
        if row.get("HeatEvent") == "None" and not num(row, "LostPercent"):
            problem(f"{folder}DT_CrewMistakes.csv, row {name}", "costs nothing: give it a LostPercent or a HeatEvent.")

    if rules is not None and "Update2" not in rules:
        problem(f"{folder}DT_CrewRules.csv", "needs a row named Update2: the crew switches on with it in Update 2.")


def check_road(rows_of):
    """Links and design rules for the road's tables in Data/Road (stage 3; docs/vehicles.md)."""
    folder = "Data/Road/"
    rules, vehicles, places, reasons, answers = (
        rows_of(f"Road/DT_{name}.csv") for name in ("RoadRules", "Vehicles", "CarryPlaces", "StopReasons", "StopAnswers"))
    modes = rows_of("World/DT_TravelModes.csv") or {}
    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    skills = rows_of("Progression/DT_Skills.csv") or {}
    milestones = rows_of("Progression/DT_SkillMilestones.csv") or {}
    order = {name: index for index, name in enumerate(RELEASES)}

    def later(row, other):
        mine, theirs = order.get(row.get("Release")), order.get(other.get("Release"))
        return mine is not None and theirs is not None and theirs > mine

    game_rules = rows_of("Core/DT_GameRules.csv")
    if game_rules:
        where = "Data/Core/DT_GameRules.csv"
        for name, row in game_rules.items():
            value = row.get("RoadRules", "")
            check_reference(where, name, "RoadRules", value, "DT_RoadRules", rules)
            if name in DEMO_PRESETS and value != "None":
                problem(f"{where}, row {name}, RoadRules",
                        "must be None: everyone comes to your door in the one-room demo. Deliveries and the car arrive "
                        "in stage 3, in a preset of their own.")
    if rules is not None and "Stage3" not in rules:
        problem(f"{folder}DT_RoadRules.csv", "needs a row named Stage3: deliveries and the car switch on with it in stage 3.")
    for name, row in (rules or {}).items():
        dog = [num(row, column) for column in ("DogLimitGrams", "DogChance", "DogMinutes")]
        if None not in dog and any(dog) and not all(dog):
            problem(f"{folder}DT_RoadRules.csv, row {name}",
                    "DogLimitGrams, DogChance and DogMinutes go together: all 0 without dogs, all above 0 with them.")

    for table, names, rows, what in (("DT_CarryPlaces", ROAD_PLACES, places, "place to carry things"),
                                     ("DT_StopReasons", ROAD_REASONS, reasons, "reason to be stopped")):
        where = f"{folder}{table}.csv"
        if rows is None:
            continue
        for name in rows:
            if name not in names:
                problem(where, f"row {name} is not a {what} the road model knows. A new one needs code: ask Claude.")
        for name in names:
            if name not in rows:
                problem(where, f"has no row {name}. The road model uses this {what}, so it needs its numbers here.")
    if reasons is not None and [name for name in reasons if name in ROAD_REASONS] != [name for name in ROAD_REASONS if name in reasons]:
        problem(f"{folder}DT_StopReasons.csv", "the rows are out of order. Officers act on the first reason that catches "
                                               "their eye, so the order is part of the design: " + ", ".join(ROAD_REASONS) + ".")

    for name, row in (places or {}).items():
        where = f"{folder}DT_CarryPlaces.csv, row {name}"
        if row.get("bNeedsCar") == "True" and row.get("bPatDown") == "True":
            problem(where, "a pat-down reaches what someone is wearing, never into a car.")
        if num(row, "FindChance") == 0:
            problem(where, "FindChance is 0: nowhere is safe forever.")

    for name, row in (reasons or {}).items():
        where = f"{folder}DT_StopReasons.csv, row {name}"
        # Fairness (docs/vehicles.md): a stop the player couldn't have seen coming would feel like bad luck.
        for column in ("Sign", "OfficerText"):
            if not row.get(column, "").strip():
                problem(where, f"{column} is empty. Every reason needs a sign the player could have noticed and the words the officer uses.")
        kind, fix, wear = row.get("Kind"), num(row, "FixUSD"), num(row, "ChancePerKm")
        if None not in (fix, wear):
            if (kind in ("Fault", "Paper")) != bool(fix):
                problem(where, "a Fault or Paper reason has a FixUSD to put it right, and no other kind does.")
            if (kind == "Fault") != bool(wear):
                problem(where, "a Fault has a ChancePerKm, how often it goes, and no other kind does.")
        if row.get("AppliesTo") != "Car" and kind in ("Fault", "Paper", "Place"):
            problem(where, f"a {kind} reason is about a car, so AppliesTo is Car.")

    where = f"{folder}DT_StopAnswers.csv"
    if answers is not None:
        if len(answers) > MAX_STOP_ANSWERS:
            problem(where, f"has {len(answers)} rows; the road model holds {MAX_STOP_ANSWERS}. Ask Claude to raise MaxAnswers.")
        anyone = {(row.get("Question"), row.get("Effect")) for row in answers.values() if row.get("NeedsSkill") == "None"}
        for question in ROAD_QUESTIONS:
            if question not in {asked for asked, _ in anyone}:
                problem(where, f"has no answer to {question} that anyone can give, so the player would be stuck.")
        if ("Look", "Refuses") not in anyone:
            problem(where, "has no way for anyone to refuse a search. \"No\" is always allowed.")
        for name, row in answers.items():
            spot = f"{where}, row {name}"
            if (row.get("Question") == "Look") != (row.get("Effect") in ("Consents", "Refuses")):
                problem(spot, "an answer to Look says yes or no (Consents or Refuses), and no other answer does.")
            if row.get("Effect") == "NamesReason" and row.get("Question") != "Why":
                problem(spot, "only an answer to Why names a reason.")
            if not row.get("PlayerText", "").strip():
                problem(spot, "PlayerText is empty: it's the line the player picks.")
            skill, level = row.get("NeedsSkill", "None"), num(row, "NeedsLevel")
            if (skill == "None") != (not level):
                problem(spot, "NeedsSkill and NeedsLevel go together: None and 0, or a skill and a level.")
            elif skill != "None":
                if skills and skill not in skills:
                    problem(f"{spot}, NeedsSkill", f"'{skill}' is not a row in DT_Skills.")
                elif not any(mark.get("Skill") == skill and num(mark, "Level") == level and mark.get("Effect") == "DialogueOption"
                             for mark in milestones.values()):
                    problem(spot, f"no row of DT_SkillMilestones tells the player that {skill} {row.get('NeedsLevel')} opens an "
                                  "answer (Effect DialogueOption).")

    where = f"{folder}DT_Vehicles.csv"
    if vehicles is not None:
        if len(vehicles) > MAX_VEHICLE_ROWS:
            problem(where, f"has {len(vehicles)} rows; the road model holds {MAX_VEHICLE_ROWS}. Ask Claude to raise MaxVehicleRows.")
        for name, row in vehicles.items():
            spot = f"{where}, row {name}"
            mode = row.get("TravelMode", "")
            if modes and mode not in modes:
                problem(f"{spot}, TravelMode", f"'{mode}' is not a row in DT_TravelModes.")
            elif mode in modes:
                if later(row, modes[mode]):
                    problem(spot, f"{mode} only arrives in a later release.")
                if modes[mode].get("bHasPlates") != "True" and (
                        row.get("StartsWith") != "None" or num(row, "TagDays") or num(row, "WearTimes") or row.get("bInYourName") == "True"):
                    problem(spot, "has no plates (DT_TravelModes), so it has no tag, no lights to go out and no name on it: "
                                  "StartsWith None, TagDays 0, bInYourName False, WearTimes 0.")
            unlock = row.get("Unlock", "")
            if unlocks and unlock not in unlocks:
                problem(f"{spot}, Unlock", f"'{unlock}' is not a row in DT_Unlocks, so nobody could buy it. Its price lives there.")
            elif unlock in unlocks:
                if unlocks[unlock].get("GrantKind") != "Vehicle" or unlocks[unlock].get("Grants") != mode:
                    problem(f"{spot}, Unlock", f"{unlock} doesn't grant a {mode} (GrantKind Vehicle).")
                if later(row, unlocks[unlock]):
                    problem(spot, f"{unlock} only arrives in a later release.")
            starts = row.get("StartsWith", "None")
            if starts != "None" and reasons is not None and reasons.get(starts, {}).get("Kind") != "Fault":
                problem(f"{spot}, StartsWith", f"{starts} is not a Fault in DT_StopReasons.")
        sold = {row.get("Unlock") for row in vehicles.values()}
        for name, row in unlocks.items():
            if row.get("GrantKind") == "Vehicle" and row.get("Grants") in modes and name not in sold:
                problem(f"Data/Progression/DT_Unlocks.csv, row {name}", "sells a vehicle that has no row in DT_Vehicles.")


def check_hallway(rows_of):
    """Links between the hallway tables and the story, heat, bills and customers (docs/people-at-the-door.md).
    Hours that clash with a routine are caught by the simulation tests (bash Tools/test-sim.sh)."""
    people = rows_of("Hallway/DT_HallPeople.csv")
    routines = rows_of("Hallway/DT_HallRoutines.csv") or {}
    visits = rows_of("Hallway/DT_HallVisits.csv") or {}
    reactions = rows_of("Hallway/DT_HallReactions.csv") or {}
    if people is None:
        return
    where = "Data/Hallway/DT_HallPeople.csv"
    characters = rows_of("Story/DT_Characters.csv")
    customers = rows_of("Economy/DT_Customers.csv") or {}
    for name, row in people.items():
        version = num(row, "Version")
        check_reference(where, name, "the row name", name, "DT_Characters", characters, allow_none=False, version=version)
        check_reference(where, name, "FirstVisitWith", row.get("FirstVisitWith", ""), "DT_HallPeople", people, version=version)
        if row.get("Knock") == "None" and num(row, "KnockAgainMinutes"):
            problem(f"{where}, row {name}", "KnockAgainMinutes is set but Knock is None: they never knock.")
    for name, row in customers.items():
        if name not in people:
            problem(where, f"has no row {name}. Every customer in DT_Customers walks to your door, so each needs one.")
        elif num(people[name], "Version") != num(row, "Version"):
            problem(f"{where}, row {name}", "Version must match the customer's in DT_Customers.")

    # What plays when a visit happens: a story tag, a scene, or the start of a bark situation.
    scenes = rows_of("Story/DT_StoryScenes.csv")
    barks = rows_of("Story/DT_Barks.csv")
    tags = rows_of("Story/DT_StoryTags.csv")
    scene_days = {}
    if scenes is not None:
        for row in scenes.values():
            days = scene_days.setdefault(row["Scene"], set())
            if row["Day"]:
                days.add(row["Day"])
    tag_names = {row["Tag"] for row in tags.values()} if tags else set()

    where = "Data/Hallway/DT_HallRoutines.csv"
    levels = rows_of("Heat/DT_HeatLevels.csv")
    for name, row in routines.items():
        version = num(row, "Version")
        check_reference(where, name, "Person", row.get("Person", ""), "DT_HallPeople", people, allow_none=False, version=version)
        check_reference(where, name, "FromHeat", row.get("FromHeat", ""), "DT_HeatLevels", levels, version=version)

    where = "Data/Hallway/DT_HallVisits.csv"
    heat_rules = (rows_of("Heat/DT_HeatRules.csv") or {}).get("Demo", {})
    full = max((rows_of("Core/DT_GameRules.csv") or {}).values(), key=lambda row: num(row, "DemoVersion") or 0, default={})
    for name, row in visits.items():
        version = num(row, "Version")
        check_reference(where, name, "Person", row.get("Person", ""), "DT_HallPeople", people, allow_none=False, version=version)
        check_reference(where, name, "With", row.get("With", ""), "DT_HallPeople", people, version=version)
        plays = row.get("Plays", "")
        speaker = row.get("Person")
        bark = barks is not None and any(line["Speaker"] == speaker and line["Situation"].startswith(plays) for line in barks.values())
        if None not in (scenes, barks, tags) and not (plays and (plays in tag_names or plays in scene_days or bark)):
            problem(f"{where}, row {name}, Plays", f"'{plays}' is not a tag in DT_StoryTags, a scene in DT_StoryScenes, "
                                                    f"or the start of a situation {speaker} has lines for in DT_Barks.")
        days = scene_days.get(plays, set())
        if row.get("Cause") == "StoryDay" and days and row.get("Day") not in days:
            problem(f"{where}, row {name}, Day", f"is {row.get('Day')}, but the scene {plays} plays on day {', '.join(sorted(days))}.")
        if row.get("Cause") == "InspectionDay" and num(row, "FromHour") != num(heat_rules, "InspectionHour"):
            problem(f"{where}, row {name}, FromHour", "must be InspectionHour in DT_HeatRules: the heat model decides when the inspector knocks.")
        hide, day = num(heat_rules, "KnockHideSeconds"), num(full, "RealMinutesPerGameDay")
        if row.get("Cause") == "PoliceKnock" and None not in (hide, day) and num(row, "WaitMinutes") != round(hide * 24 / day):
            problem(f"{where}, row {name}, WaitMinutes", f"must be {round(hide * 24 / day)}: KnockHideSeconds in DT_HeatRules, in game "
                                                          "minutes at the full demo's day length, or he'd leave before the time to hide runs out.")

    where = "Data/Hallway/DT_HallReactions.csv"
    for name, row in reactions.items():
        version = num(row, "Version")
        check_reference(where, name, "Person", row.get("Person", ""), "DT_HallPeople", people, allow_none=False, version=version)
        says = row.get("Says", "None")
        if says != "None" and barks is not None and not any(
                line["Speaker"] == row.get("Person") and line["Situation"] == says and (num(line, "Version") or 0) <= version
                for line in barks.values()):
            problem(f"{where}, row {name}, Says", f"{row.get('Person')} has no {says} line in DT_Barks by version {version:g}.")
    # Signs that promise something: if the number behind one moves, the sign has to move with it.
    for name, line, source in (("Inspector_Smell", num(heat_rules, "InspectionOdorLimit"), "InspectionOdorLimit in DT_HeatRules"),
                               ("Doreen_Noise", num(full, "NightNoiseLimitDb"), "NightNoiseLimitDb in DT_GameRules")):
        if name in reactions and line is not None and num(reactions[name], "AtLeast") != line:
            problem(f"{where}, row {name}, AtLeast", f"must be {line:g}, the same as {source}, or the sign would lie.")


def check_rivals(rows_of):
    """Links and design rules for the rival crews in Data/Rivals (docs/rivals.md)."""
    folder = "Rivals/DT_Rival"
    crews, held, steps, moves, deals, standing, extra = (
        rows_of(f"{folder}{name}.csv") or {}
        for name in ("Crews", "Blocks", "Steps", "Moves", "Deals", "Standing", "Evidence"))
    levels, rules = rows_of("Rivals/DT_TurfLevels.csv") or {}, rows_of("Rivals/DT_TurfRules.csv") or {}
    evidence = rows_of("Law/DT_CaseEvidence.csv") or {}
    blocks, places = rows_of(WORLD_BLOCKS), rows_of(WORLD_PLACES)
    for path, rows in ((WORLD_BLOCKS, blocks), (WORLD_PLACES, places)):
        if rows is None:
            notes.append(f"Data/{path} is not in the repository yet, so the rival crews were not matched to it.")

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else -1

    def link(table, name, row, column, target, rows, allow_none=False):
        """The cell must name a row of target that is already in the game when this row arrives."""
        if rows is None or (allow_none and row.get(column) == "None"):
            return
        value = row.get(column, "")
        if value not in rows:
            problem(f"Data/Rivals/{table}.csv, row {name}, {column}", f"'{value}' is not a row in {target}.")
        elif release(rows[value]) > release(row):
            problem(f"Data/Rivals/{table}.csv, row {name}, {column}",
                    f"points at {value}, which only arrives in {rows[value]['Release']}, later than this row's {row['Release']}.")

    where = "Data/Rivals/DT_RivalCrews.csv"
    for name, row in crews.items():
        link("DT_RivalCrews", name, row, "Place", "DT_Places", places, allow_none=True)
        if row.get("SignatureMove") not in moves:
            problem(f"{where}, row {name}, SignatureMove", f"'{row.get('SignatureMove')}' is not a row in DT_RivalMoves.")
        elif release(moves[row["SignatureMove"]]) > release(row):
            problem(f"{where}, row {name}, SignatureMove", "the crew's own move arrives after the crew does.")
        if row.get("MaxStep") not in steps:
            problem(f"{where}, row {name}, MaxStep", f"'{row.get('MaxStep')}' is not a row in DT_RivalSteps.")
        if (row.get("bSellsProduct") == "True") == (row.get("Grade") == "None"):
            problem(f"{where}, row {name}, Grade", "a crew that sells needs a Grade, and one that doesn't has None.")

        mine = [b for b in held.values() if b.get("Crew") == name]
        homes = [b for b in mine if b.get("bHome") == "True"]
        if mine and len(homes) != 1:
            problem(f"{where}, row {name}", f"has {len(homes)} home blocks in DT_RivalBlocks; a crew with blocks has exactly one.")
        zones = [blocks[b["Block"]].get("RiskZone") for b in mine if blocks and b.get("Block") in blocks]
        zones = [RISK_ZONES.index(zone) for zone in zones if zone in RISK_ZONES]
        needs = steps.get(row.get("MaxStep"), {}).get("LowestRiskZone")
        if zones and needs in RISK_ZONES and max(zones) < RISK_ZONES.index(needs):
            problem(f"{where}, row {name}, MaxStep", f"{row['MaxStep']} only happens in {needs} risk districts, and this crew has no block in one.")

    totals = {}
    for name, row in held.items():
        link("DT_RivalBlocks", name, row, "Crew", "DT_RivalCrews", crews)
        link("DT_RivalBlocks", name, row, "Block", "DT_Blocks", blocks)
        if crews.get(row.get("Crew"), {}).get("bSellsProduct") == "True":
            totals[row.get("Block")] = totals.get(row.get("Block"), 0) + (num(row, "StartSharePercent") or 0)
    for block, total in totals.items():
        if total > 95:
            problem("Data/Rivals/DT_RivalBlocks.csv", f"crews start with {total:g}% of {block}. Leave at least 5% for a newcomer.")

    where = "Data/Rivals/DT_RivalSteps.csv"
    ladder = sorted(steps, key=lambda name: num(steps[name], "Order") or 0)
    if [num(steps[name], "Order") for name in ladder] != list(range(len(ladder))):
        problem(where, "Order must count 0, 1, 2 and so on, with no gap: no step is ever skipped.")
    for before, after in zip(ladder, ladder[1:]):
        if (num(steps[after], "MinGrudge") or 0) <= (num(steps[before], "MinGrudge") or 0):
            problem(f"{where}, row {after}, MinGrudge", f"must be above {before}'s.")
        if release(steps[after]) < release(steps[before]):
            problem(f"{where}, row {after}, Release", f"arrives before {before}, the step below it.")
    for name in ladder[:2]:
        if steps[name].get("bHostile") == "True":
            problem(f"{where}, row {name}, bHostile", "the first two steps are only words: nothing hostile comes before a notice.")

    where = "Data/Rivals/DT_RivalMoves.csv"
    for name, row in moves.items():
        spot = f"{where}, row {name}"
        if not row.get("Counter", "").strip():
            problem(f"{spot}, Counter", "is empty. Every move needs something the player can do about it.")
        link("DT_RivalMoves", name, row, "MinStep", "DT_RivalSteps", steps)
        if steps.get(row.get("MinStep"), {}).get("bHostile") == "False":
            problem(f"{spot}, MinStep", "moves only start at a hostile step.")
        link("DT_RivalMoves", name, row, "StandingIfTraced", "DT_RivalStanding", standing, allow_none=True)
        for kind, strength in (("VictimEvidence", "VictimStrength"), ("OwnEvidence", "OwnStrength")):
            link("DT_RivalMoves", name, row, kind, "DT_CaseEvidence or DT_RivalEvidence", {**evidence, **extra}, allow_none=True)
            if (row.get(kind) == "None") != (num(row, strength) == 0):
                problem(f"{spot}, {strength}", f"{kind} and {strength} go together: set both, or None and 0.")
        if row.get("MinStep") in ("Robbery", "War") and row.get("OwnEvidence") == "None":
            problem(f"{spot}, OwnEvidence", "robbery and violence always leave evidence against whoever does it.")

    where = "Data/Rivals/DT_RivalDeals.csv"
    for name, row in deals.items():
        if row.get("FromStep") not in steps:
            problem(f"{where}, row {name}, FromStep", f"'{row.get('FromStep')}' is not a row in DT_RivalSteps.")
        if (num(row, "GrudgeAtSigning") or 0) >= 0:
            problem(f"{where}, row {name}, GrudgeAtSigning", "must be below 0: agreeing to something always cools things down.")
    if not any(row.get("Release") == "Stage3" for row in deals.values()):
        problem(where, "needs a deal from Stage3: there is a peaceful answer from the first rival on.")

    for name in extra:
        if name in CASE_EVIDENCE or name in evidence:
            problem(f"Data/Rivals/DT_RivalEvidence.csv, row {name}", "is in DT_CaseEvidence now, so take it out of here.")

    where = "Data/Rivals/DT_TurfLevels.csv"
    shares = [num(row, "MinSharePercent") for row in levels.values()]
    if None not in shares and (shares != sorted(set(shares)) or (shares and shares[0] != 0)):
        problem(where, "rows go from the lowest MinSharePercent to the highest, starting at 0.")
    where = "Data/Rivals/DT_TurfRules.csv"
    if rules and "Stage3" not in rules:
        problem(where, "needs a row named Stage3: the first rival arrives with it.")
    for name, row in rules.items():
        if row.get("FadeClock") == "Real" and row.get("Release") != "Update4":
            problem(f"{where}, row {name}, FadeClock", "real days are for community servers: solo and co-op turf waits while nobody plays.")


def check_products(rows_of):
    """Links and design rules for the invented product line in Data/Products (docs/products.md).
    Tools/products.py plays the numbers; this only checks that the tables fit together."""
    names = ("Products", "ProductEffects", "ProductBuyers", "ProductRivals", "ProductEvidence", "ProductListing", "ProductAging",
             "LabItems", "LabStations", "LabRecipes", "LabSteps", "LabHazards", "LabSources", "LabBatches", "LabRules")
    all_rows = {name: rows_of(f"Products/DT_{name}.csv") or {} for name in names}
    (products, effects, buyers, rivals, extra, listing, aging,
     items, stations, recipes, steps, hazards, sources, batches, rules) = all_rows.values()
    evidence, heat_events = rows_of("Law/DT_CaseEvidence.csv") or {}, rows_of("Heat/DT_HeatEvents.csv") or {}
    blocks, places = rows_of(WORLD_BLOCKS) or {}, rows_of(WORLD_PLACES) or {}
    crews, moves = rows_of("Rivals/DT_RivalCrews.csv") or {}, rows_of("Rivals/DT_RivalMoves.csv") or {}
    gear, craft_items = rows_of("Growing/DT_Equipment.csv") or {}, rows_of("Crafting/DT_CraftItems.csv") or {}

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else -1   # demo tables have a Version instead: always earlier

    def spot(table, name, column=None):
        return f"Data/Products/{'DT_' + table}.csv, row {name}" + (f", {column}" if column else "")

    def link(table, name, row, column, target, rows, allow_none=False):
        """The cell must name a row of target that is already in the game when this row arrives."""
        value = row.get(column, "")
        if allow_none and value == "None":
            return
        if value not in rows:
            problem(spot(table, name, column), f"'{value}' is not a row in {target}.")
        elif release(rows[value]) > release(row):
            problem(spot(table, name, column),
                    f"points at {value}, which only arrives in {rows[value]['Release']}, later than this row's {row['Release']}.")

    # Every line of text: filled in, and free of the words that would make a product real.
    for table, rows in all_rows.items():
        written = [column for column, kind in TABLES[f"Products/DT_{table}.csv"].items() if kind[0] == "text"]
        for name, row in rows.items():
            for column in written:
                text = row.get(column, "")
                if not text.strip():
                    problem(spot(table, name, column), "is empty. Write the line, or None in Notes.")
                word = NOT_IN_PRODUCTS.search(text) if column != "Notes" else None
                if word:
                    problem(spot(table, name, column), f"says '{word.group(0)}'. Invented products never look like, get taken like or get made "
                                                       "like a real drug, so find another word (docs/products.md).")

    made = {row.get("Product") for row in recipes.values()} | {row.get("BecomesProduct") for row in hazards.values()}
    supplied = {row.get("Product") for row in rivals.values() if row.get("Does") == "Supplies"}
    for name, row in products.items():
        where = spot("Products", name)
        plant = row.get("Family") == "Plant"
        if (row.get("Use") in PLANT_USES) != plant:
            problem(f"{where}, Use", f"a {row.get('Family')} product can't be {row.get('Use')}. Only the plant is eaten or smoked; "
                                     f"everything invented is one of: {', '.join(INVENTED_USES)}.")
        starts, from_when = row.get("Release"), row.get("MadeFrom")
        if starts in RELEASES and from_when in RELEASES and RELEASES.index(from_when) < RELEASES.index(starts):
            problem(f"{where}, MadeFrom", "can't be made before it's in the game.")
        if row.get("Problem") == "Yardstick":
            continue
        if starts != from_when and name not in supplied:
            problem(where, "can only be bought until " + str(from_when) + ", so it needs a crew that Supplies it in DT_ProductRivals.")
        if row.get("Family") != "Cellar" and name not in made:
            problem(where, "has no row in DT_LabRecipes, and no hazard turns into it, so nobody could make one.")
        price, wholesale, buy_in = (num(row, column) for column in ("PriceUSD", "WholesaleUSD", "BuyInUSD"))
        if None not in (price, wholesale, buy_in) and not buy_in < wholesale < price:
            problem(where, "prices should climb from BuyInUSD to WholesaleUSD to PriceUSD.")
        mine = [effect for effect in effects.values() if effect.get("Product") == name]
        if not any(effect.get("When") == "Evening" for effect in mine):
            problem(where, "has no Evening row in DT_ProductEffects: what does it do?")
        costs = [effect for effect in mine if effect.get("When") != "Evening"
                 and ((num(effect, "ChangePercent") or 0) > 0) == (effect.get("Stat") in WORSE_WHEN_HIGHER)]
        if not costs:
            problem(where, "costs the people who buy it nothing in DT_ProductEffects. Every product has a price somebody else pays: "
                           "add a NextDay or Regulars row that hurts.")
        worth = 1.0
        for effect in mine:
            if effect.get("When") == "Regulars" and effect.get("Stat") in ("OrdersPerWeek", "OrderSize", "Budget"):
                worth *= 1 + (num(effect, "ChangePercent") or 0) / 100
        if worth > 1:
            problem(where, f"makes a regular who's slipping worth {worth:.0%} of a steady one. Somebody's trouble is never a sales bonus: "
                           "add a Regulars row that takes their Budget down by more.")
        if not any(b.get("Product") == name and b.get("Release") == starts for b in buyers.values()):
            problem(where, "has nobody to buy it in DT_ProductBuyers when it arrives.")

    for name, row in effects.items():
        link("ProductEffects", name, row, "Product", "DT_Products", products)
        if (row.get("When") == "Regulars") != (num(row, "LastsHours") == 0):
            problem(spot("ProductEffects", name, "LastsHours"), "is 0 for a Regulars row, which lasts as long as they keep buying, and above 0 for the rest.")
        if num(row, "ChangePercent") == 0:
            problem(spot("ProductEffects", name, "ChangePercent"), "is 0, so this row does nothing.")

    districts = rows_of("World/DT_Districts.csv") or {}
    for name, row in buyers.items():
        link("ProductBuyers", name, row, "Product", "DT_Products", products)
        link("ProductBuyers", name, row, "District", "DT_Districts", districts)
        link("ProductBuyers", name, row, "Place", "DT_Places", places, allow_none=True)
        home = blocks.get(places.get(row.get("Place"), {}).get("Block"), {}).get("District")
        if home and home != row.get("District"):
            problem(spot("ProductBuyers", name, "Place"), f"{row['Place']} is in {home}, not {row.get('District')}.")
        if (row.get("Channel") == "Wholesale") != (row.get("Profile") == "Reseller"):
            problem(spot("ProductBuyers", name, "Channel"), "Wholesale and Reseller go together.")
        if row.get("Channel") == "Party" and not num(products.get(row.get("Product"), {}), "SellerSharePercent"):
            problem(spot("ProductBuyers", name, "Channel"), "a party's host keeps a share, so the product needs a SellerSharePercent.")

    held = {}
    for name, row in rivals.items():
        link("ProductRivals", name, row, "Crew", "DT_RivalCrews", crews)
        link("ProductRivals", name, row, "Product", "DT_Products", products)
        link("ProductRivals", name, row, "Move", "DT_RivalMoves", moves, allow_none=True)
        sells = row.get("Does") in ("Sells", "Copies")
        if sells != bool(num(row, "SharePercent")):
            problem(spot("ProductRivals", name, "SharePercent"), "a crew that Sells or Copies needs a share of the buyers, and the others have 0.")
        held[row.get("Product")] = held.get(row.get("Product"), 0) + (num(row, "SharePercent") or 0)
    for row in rules.values():
        for product, share in held.items():
            if share + (num(row, "MaxMarketSharePercent") or 0) > 100:
                problem("Data/Products/DT_ProductRivals.csv", f"rivals hold {share:g}% of {product}'s buyers, which leaves less than the "
                                                              f"{num(row, 'MaxMarketSharePercent'):g}% you can reach (DT_LabRules).")

    everything = {**gear, **craft_items, **items, **products}
    for name in items:
        if name in gear or name in craft_items or name in products:
            problem(spot("LabItems", name), "has the same name as a row in DT_CraftItems, DT_Equipment or DT_Products. Recipes look names up in all of them.")
    for name, row in items.items():
        link("LabItems", name, row, "SoldBy", "DT_Places", places, allow_none=True)
        if (row.get("SoldBy") == "None") != (num(row, "PriceUSD") == 0):
            problem(spot("LabItems", name, "PriceUSD"), "a price and a shop go together: set both, or 0 and None.")

    rooms = [row for row in (rows_of("World/DT_Properties.csv") or {}).values() if row.get("bFitsLab") == "True"]
    for name, row in stations.items():
        link("LabStations", name, row, "SoldBy", "DT_Places", places)
        if rooms and not any(release(room) <= release(row) and (num(room, "PowerLimitWatts") or 0) >= (num(row, "PowerWatts") or 0) for room in rooms):
            problem(spot("LabStations", name, "PowerWatts"), "no property that fits a lab by then has the power to run it (DT_Properties).")

    contacts = rows_of("Progression/DT_Contacts.csv") or {}
    for name, row in recipes.items():
        where = spot("LabRecipes", name)
        link("LabRecipes", name, row, "Product", "DT_Products", products, allow_none=True)
        link("LabRecipes", name, row, "Station", "DT_LabStations or DT_Equipment", {**gear, **stations})
        link("LabRecipes", name, row, "TaughtBy", "DT_Contacts", contacts, allow_none=True)
        for column in ("Input1", "Input2", "Output", "Byproduct"):
            link("LabRecipes", name, row, column, "DT_LabItems, DT_Products, DT_CraftItems or DT_Equipment", everything, allow_none=column != "Output")
            item, amount = row.get(column), num(row, column + "Amount")
            starter = items.get(item, {}).get("Kind") == "Starter"      # needed, and never used up
            if (item == "None" or starter) != (amount == 0):
                problem(f"{where}, {column}Amount", "is 0 for None and for a starter, which isn't used up, and above 0 for everything else.")
        if row.get("Product") not in ("None", row.get("Output")):
            problem(f"{where}, Output", f"makes {row.get('Output')}, but its Product is {row.get('Product')}.")
        mine = sorted((step for step in steps.values() if step.get("Recipe") == name), key=lambda step: num(step, "StepOrder") or 0)
        if [num(step, "StepOrder") for step in mine] != list(range(1, len(mine) + 1)) or not mine:
            problem(where, "needs steps in DT_LabSteps numbered 1, 2, 3 with no gap.")
        weights = [num(step, "QualityWeight") for step in mine]
        if mine and None not in weights and abs(sum(weights) - 1) > 0.001:
            problem(where, f"its steps' QualityWeight add up to {sum(weights):g}. They should add up to 1.")
    for name, row in steps.items():
        where = spot("LabSteps", name)
        link("LabSteps", name, row, "Recipe", "DT_LabRecipes", recipes)
        link("LabSteps", name, row, "Hazard", "DT_LabHazards", hazards, allow_none=True)
        perfect, window, beyond = (num(row, column) for column in ("PerfectBand", "Window", "HazardBeyond"))
        if None in (perfect, window, beyond):
            continue
        if not perfect < window:
            problem(where, "PerfectBand must be smaller than Window: the step scores 1 inside PerfectBand and 0 at Window.")
        if (row.get("Hazard") == "None") != (beyond == 0):
            problem(where, "Hazard and HazardBeyond go together: set both, or None and 0.")
        elif beyond and beyond <= perfect:
            problem(where, "HazardBeyond must be bigger than PerfectBand, or a perfect step sets off the hazard.")
        if row.get("Control") == "Weight" and row.get("Hazard") != "None":
            problem(where, "a Weight step is a measurement and can't have a hazard.")
        if row.get("bCanRework") == "False" and num(row, "ReworkYieldCostPercent"):
            problem(where, "ReworkYieldCostPercent is set but the step can't be done again.")

    known = {**evidence, **extra}
    for name, row in hazards.items():
        link("LabHazards", name, row, "HeatEvent", "DT_HeatEvents", heat_events, allow_none=True)
        link("LabHazards", name, row, "Evidence", "DT_CaseEvidence or DT_ProductEvidence", known, allow_none=True)
        link("LabHazards", name, row, "BecomesProduct", "DT_Products", products, allow_none=True)
    for name, row in sources.items():
        link("LabSources", name, row, "Block", "DT_Blocks", blocks)
        link("LabSources", name, row, "Crew", "DT_RivalCrews", crews, allow_none=True)
        link("LabSources", name, row, "WatchedEvidence", "DT_CaseEvidence or DT_ProductEvidence", known, allow_none=True)
        link("LabSources", name, row, "HeatEvent", "DT_HeatEvents", heat_events, allow_none=True)

    lines = [num(row, "ProbableCauseAt") for row in (rows_of("Law/DT_CaseRules.csv") or {}).values()]
    lowest = min((line for line in lines if line), default=None)
    for name, row in extra.items():
        if name in CASE_EVIDENCE or name in evidence:
            problem(spot("ProductEvidence", name), "is in DT_CaseEvidence now, so take it out of here.")
        strength, most = num(row, "Strength"), num(row, "MaxStrength")
        if None not in (strength, most) and strength > most:
            problem(spot("ProductEvidence", name, "Strength"), "is above its own MaxStrength.")
        if None not in (lowest, most) and most >= lowest:
            problem(spot("ProductEvidence", name, "MaxStrength"), f"one kind of evidence should never reach probable cause ({lowest:g}) by itself.")

    phases = sorted(listing.values(), key=lambda row: num(row, "StepOrder") or 0)
    for name, row in listing.items():
        link("ProductListing", name, row, "Product", "DT_Products", products)
        if row["bLegal"] == "True" and num(row, "LoudnessTimes"):
            problem(spot("ProductListing", name, "LoudnessTimes"), "a sale that's legal can't add to the case. Set it to 0.")
    days = [num(row, "StartsDay") for row in phases]
    if phases and ([num(row, "StepOrder") for row in phases] != list(range(1, len(phases) + 1)) or days != sorted(set(days)) or days[0] != 0):
        problem("Data/Products/DT_ProductListing.csv", "steps run 1, 2, 3 with no gap, and their days climb from 0.")
    for name, row in aging.items():
        link("ProductAging", name, row, "Product", "DT_Products", products)
    weeks = [num(row, "Week") for row in aging.values()]
    if weeks != sorted(set(weeks)):
        problem("Data/Products/DT_ProductAging.csv", "rows go from the youngest week to the oldest.")

    for name in ("OutputTimes", "WindowTimes", "WorkTimes", "TrailTimes"):
        if batches and num(batches.get("Full", {}), name) != 1:
            problem("Data/Products/DT_LabBatches.csv, row Full", f"{name} is 1: the full batch is what the other sizes are measured against.")
    if "Standard" not in rules:
        problem("Data/Products/DT_LabRules.csv", "needs a row named Standard: Tools/products.py reads that row.")
    for name, row in rules.items():
        feed, dies = num(row, "JarFeedDays"), num(row, "JarDiesAfterDays")
        if None not in (feed, dies) and dies < 2 * feed:
            problem(spot("LabRules", name, "JarDiesAfterDays"), "should be at least twice JarFeedDays: one missed feeding never kills the jar.")


def check_custody(rows_of):
    """Links and design rules for what happens after an arrest (Data/Custody, docs/after-the-arrest.md).
    Tools/caught.py plays the numbers; this only checks that the tables fit together."""
    folder = "Data/Custody/"

    def table(name):
        return rows_of(f"Custody/{name}.csv") or {}

    def spot(name, row, column=None):
        return f"{folder}{name}.csv, row {row}" + (f", {column}" if column else "")

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else None

    def not_later(name, row_name, row, column, other, target):
        mine, theirs = release(row), release(other)
        if None not in (mine, theirs) and theirs > mine:
            problem(spot(name, row_name, column),
                    f"needs {target}, which only arrives in {RELEASES[theirs]}, after this row's {RELEASES[mine]}.")

    rules, scenes, calls = table("DT_CustodyRules"), table("DT_CustodyScenes"), table("DT_PhoneCalls")
    routes, conditions, spots = table("DT_ReleaseRoutes"), table("DT_Conditions"), table("DT_WeakSpots")
    work, lawyers, deals = table("DT_DefenseWork"), table("DT_Lawyers"), table("DT_Deals")
    ladder, factors, events = table("DT_SentenceLadder"), table("DT_SentenceFactors"), table("DT_CustodyEvents")
    routines = table("DT_InsideRoutines")
    if not rules:
        return

    # The rules: one row for each way the police department works, so an arrest always has one.
    for name, row in (rows_of("Law/DT_CaseRules.csv") or {}).items():
        if name not in rules:
            problem(f"{folder}DT_CustodyRules.csv", f"has no row {name}. DT_CaseRules has one, so an arrest under it would have no rules.")
        elif rules[name].get("Release") != row.get("Release"):
            problem(spot("DT_CustodyRules", name, "Release"), f"must be {row.get('Release')}, the same as in DT_CaseRules.")
    rent = (rows_of("Economy/DT_Bills.csv") or {}).get("Rent")
    for name, row in rules.items():
        week, every = num(row, "BailWeekDays"), num(rent, "IntervalDays") if rent else None
        if None not in (week, every) and week < every:
            problem(spot("DT_CustodyRules", name, "BailWeekDays"),
                    f"must be at least the {every:g} days between rents: a rent day always falls in the week on bail.")
        odds = [num(row, c) for c in ("GuiltyMinPercent", "GuiltyAtProbableCausePercent", "GuiltyAtBeyondDoubtPercent", "GuiltyMaxPercent")]
        if None not in odds and not odds[0] <= odds[1] < odds[2] <= odds[3]:
            problem(spot("DT_CustodyRules", name), "the odds must go GuiltyMinPercent, GuiltyAtProbableCausePercent, "
                                                   "GuiltyAtBeyondDoubtPercent, GuiltyMaxPercent, from low to high.")
    strikes = min((num(row, "StrikesToRevoke") or 1 for row in rules.values()), default=1)
    last_day = max((num(row, "BailWeekDays") or 0 for row in rules.values()), default=0) + 1

    orders = {}
    for name, row in scenes.items():
        first, repeat = num(row, "FirstMinutes"), num(row, "RepeatMinutes")
        if None not in (first, repeat) and repeat > first:
            problem(spot("DT_CustodyScenes", name, "RepeatMinutes"), "can't be longer than the first time.")
        if row.get("Order") in orders:
            problem(spot("DT_CustodyScenes", name, "Order"), f"{row.get('Order')} is already used by {orders[row.get('Order')]}.")
        orders.setdefault(row.get("Order"), name)

    characters, numbers = rows_of("Story/DT_Characters.csv"), {}
    for name, row in calls.items():
        check_reference(f"{folder}DT_PhoneCalls.csv", name, "Character", row.get("Character", ""), "DT_Characters", characters)
        dialed = row.get("Number", "")
        if dialed and not PHONE_NUMBER.match(dialed):
            problem(spot("DT_PhoneCalls", name, "Number"), f"'{dialed}' should be from 555-0100 to 555-0199, the numbers kept for fiction.")
        if dialed and dialed in numbers:
            problem(spot("DT_PhoneCalls", name, "Number"), f"{dialed} is already {numbers[dialed]}'s number.")
        numbers.setdefault(dialed, name)
        if row.get("Effect") == "LawyerEarly" and row.get("bRecorded") == "True":
            problem(spot("DT_PhoneCalls", name, "bRecorded"), "a call to a lawyer is never recorded.")

    for name, row in routes.items():
        now, later, back = (num(row, c) for c in ("PayNowPercent", "PayLaterPercent", "ReturnedPercent"))
        if None not in (now, later, back) and (now + later > 100 or back > now + later):
            problem(spot("DT_ReleaseRoutes", name), "can't ask for more than the whole bail, or give back more than was paid.")
        if row.get("bGetsYouOut") == "True" and num(row, "MinutesInside"):
            problem(spot("DT_ReleaseRoutes", name, "MinutesInside"), "is for waiting inside; use 0 when bGetsYouOut is True.")

    for name, row in conditions.items():
        if all(row.get(column) != "True" for column in RULE_SETS):
            problem(spot("DT_Conditions", name), "belongs to nothing: set at least one of the yes/no columns to True.")
        broken = num(row, "StrikesIfBroken")
        if broken is not None and broken > strikes:
            problem(spot("DT_Conditions", name, "StrikesIfBroken"), f"can't be more than StrikesToRevoke ({strikes:g}).")

    # Weak spots: one row for each kind of evidence, so the discovery screen never has a blank.
    evidence = rows_of("Law/DT_CaseEvidence.csv") or {}
    tags = {row.get("Tag") for row in (rows_of("Story/DT_StoryTags.csv") or {}).values()}
    equipment = rows_of("Growing/DT_Equipment.csv")
    for kind in CASE_EVIDENCE:
        if kind not in spots:
            problem(f"{folder}DT_WeakSpots.csv", f"has no row {kind}. Every kind of evidence needs one, even if it says there's no weak spot.")
    for name, row in spots.items():
        if name not in CASE_EVIDENCE:
            problem(f"{folder}DT_WeakSpots.csv", f"row {name} is not a kind of evidence the case file adds.")
        elif name in evidence and row.get("Release") != evidence[name].get("Release"):
            problem(spot("DT_WeakSpots", name, "Release"), f"must be {evidence[name].get('Release')}, the same as in DT_CaseEvidence.")
        event, item = row.get("HelpedByEvent", ""), row.get("HelpedByItem", "")
        if event != "None" and tags and event not in tags:
            problem(spot("DT_WeakSpots", name, "HelpedByEvent"), f"'{event}' is not a Tag in DT_StoryTags, so it could never help.")
        check_reference(f"{folder}DT_WeakSpots.csv", name, "HelpedByItem", item, "DT_Equipment", equipment)
        keeps, helped, slots = (num(row, c) for c in ("KeepsShare", "KeepsShareHelped", "Appointments"))
        if None in (keeps, helped, slots):
            continue
        if helped > keeps:
            problem(spot("DT_WeakSpots", name), "KeepsShareHelped must not be above KeepsShare: help never makes evidence stronger.")
        if (helped < keeps) != (event != "None" or item != "None"):
            problem(spot("DT_WeakSpots", name), "a lower KeepsShareHelped and something that helps (HelpedByEvent or HelpedByItem) go together.")
        if helped < keeps and not row.get("HelpedLine"):
            problem(spot("DT_WeakSpots", name, "HelpedLine"), "is empty. The player should read why it went better.")
        if (slots == 0) != (keeps == 1):
            problem(spot("DT_WeakSpots", name), "no weak spot means Appointments 0 and KeepsShare 1; a weak spot needs both to change.")

    for name, row in work.items():
        noticed = row.get("Kind") == "Noticed"
        if noticed and any(num(row, c) for c in ("Appointments", "CostUSD", "PaysUSD")):
            problem(spot("DT_DefenseWork", name), "the judge notices this by itself, so Appointments, CostUSD and PaysUSD must be 0.")
        if not noticed and not num(row, "Appointments"):
            problem(spot("DT_DefenseWork", name, "Appointments"), "an appointment takes at least 1.")
        check_reference(f"{folder}DT_DefenseWork.csv", name, "AfterWork", row.get("AfterWork", ""), "DT_DefenseWork", work)
        if (row.get("AfterWork") != "None") != bool(num(row, "AfterTimes")):
            problem(spot("DT_DefenseWork", name), "AfterWork and AfterTimes go together.")

    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    for name, row in lawyers.items():
        unlock = row.get("UnlockRow", "")
        check_reference(f"{folder}DT_Lawyers.csv", name, "UnlockRow", unlock, "DT_Unlocks", unlocks, allow_none=False)
        if unlock in unlocks:
            not_later("DT_Lawyers", name, row, "UnlockRow", unlocks[unlock], unlock)
            if unlocks[unlock].get("Grants") != "Lawyer":
                problem(spot("DT_Lawyers", name, "UnlockRow"), f"{unlock} doesn't grant a Lawyer in DT_Unlocks.")

    for name, row in deals.items():
        offer, ends = num(row, "OfferDay"), num(row, "ExpiresDay")
        if None not in (offer, ends) and not offer <= ends <= last_day:
            problem(spot("DT_Deals", name), f"OfferDay must not be after ExpiresDay, and court is on day {last_day:g}.")

    # The ladder: no missing rung, and a row on every rung that takes anyone.
    where = f"{folder}DT_SentenceLadder.csv"
    rungs = {int(num(row, "Rung")) for row in ladder.values() if num(row, "Rung") is not None}
    if rungs and rungs != set(range(max(rungs) + 1)):
        problem(where, "skips a rung. Rungs go 0, 1, 2 and so on, so one step always means one rung.")
    for rung in sorted(rungs):
        if not any(num(row, "Rung") == rung and num(row, "MaxPriors") == ANY_PRIORS for row in ladder.values()):
            problem(where, f"rung {rung} has no row with MaxPriors {ANY_PRIORS}, so someone with a record would have no sentence there.")
    for name, row in ladder.items():
        prison = row.get("Kind") == "Prison"
        if prison != bool(num(row, "Years")):
            problem(spot("DT_SentenceLadder", name, "Years"), "is for prison rows, and every prison row needs it.")
        if row.get("Kind") == "Program" and row.get("bConviction") == "True":
            problem(spot("DT_SentenceLadder", name, "bConviction"), "finishing the program leaves no conviction, so it must be False.")
    top = max(rungs, default=0)
    for name, row in rules.items():
        highest = num(row, "FirstArrestMaxRung")
        if highest is not None and any(num(r, "Rung") is not None and num(r, "Rung") <= highest and r.get("Kind") == "Prison"
                                       for r in ladder.values()):
            problem(spot("DT_CustodyRules", name, "FirstArrestMaxRung"), "reaches a prison row: a first arrest never ends in prison.")

    where = f"{folder}DT_SentenceFactors.csv"
    starts = []
    for severity in range(1, 6):
        row = factors.get(f"Severity{severity}")
        if row is None:
            problem(where, f"has no row Severity{severity}, the rung a charge that serious starts on.")
            continue
        starts.append(num(row, "Rungs"))
        for charge, charge_row in (rows_of("Law/DT_CaseCharges.csv") or {}).items():
            if num(charge_row, "Severity") == severity:
                not_later("DT_SentenceFactors", f"Severity{severity}", charge_row, "Release", row, f"row Severity{severity} (charge {charge})")
    if None not in starts and (starts != sorted(starts) or any(not 0 < start <= top for start in starts)):
        problem(where, "Severity1 to Severity5 must go up in order and stay on the ladder.")
    for name in CUSTODY_FACTORS:
        if name not in factors:
            problem(where, f"has no row {name}. The sentence adds it up, so it needs its rungs here.")
    for name, row in factors.items():
        if name not in CUSTODY_FACTORS and not re.match(r"^Severity[1-5]$", name):
            problem(where, f"row {name} is not something the sentence adds up. A new one needs code: ask Claude.")
        if (row.get("Kind") == "Start") != name.startswith("Severity"):
            problem(spot("DT_SentenceFactors", name, "Kind"), "is Start for the Severity rows and Add for the rest.")

    for name, row in events.items():
        day, weight = num(row, "Day"), num(row, "Weight")
        if None not in (day, weight) and (day > 0) == (weight > 0):
            problem(spot("DT_CustodyEvents", name), "an event has either a fixed Day (Weight 0) or a Weight to be picked by (Day 0).")
        if row.get("Where") == "BailWeek" and day is not None and day > last_day:
            problem(spot("DT_CustodyEvents", name, "Day"), f"is after court, which is on day {last_day:g}.")

    inside = {row.get("Source") for row in (rows_of("Progression/DT_SkillXp.csv") or {}).values() if row.get("bInside") == "True"}
    for name, row in routines.items():
        source = row.get("PracticeSource", "")
        if source != "None" and source not in inside:
            problem(spot("DT_InsideRoutines", name, "PracticeSource"), f"'{source}' is not an inside Source in DT_SkillXp, so it would teach nothing.")


def main():
    if not DATA.is_dir():
        print("No Data/ folder, nothing to check.")
        return 0

    tables = {}
    for path in sorted(DATA.rglob("*.csv")):
        relative = path.relative_to(DATA).as_posix()
        result = read_table(path)
        if result is not None:
            tables[relative] = result

    # Known tables: exact columns and cell values.
    for relative, columns in TABLES.items():
        where = f"Data/{relative}"
        if relative not in tables:
            problem(where, "is missing.")
            continue
        header, rows = tables[relative]
        expected = list(columns)
        actual = header[1:]
        missing = [c for c in expected if c not in actual]
        extra = [c for c in actual if c not in expected]
        if missing:
            problem(where, f"is missing column(s): {', '.join(missing)}.")
        if extra:
            problem(where, f"has column(s) the row struct does not have: {', '.join(extra)}. "
                           "Check the spelling, or add the property to the struct and to this script.")
        for name, row in rows.items():
            if not ROW_NAME.match(name):
                problem(where, f"row name '{name}' should be a single word of letters, digits and _.")
            for column, kind in columns.items():
                if column in row:
                    check_cell(where, name, column, row[column], kind)

    def rows_of(relative):
        return tables[relative][1] if relative in tables else None

    rules = rows_of("Core/DT_GameRules.csv")
    customers = rows_of("Economy/DT_Customers.csv")
    sizes = rows_of("Economy/DT_PackageSizes.csv")
    grades = rows_of("Economy/DT_GradePrices.csv")
    seeds = rows_of("Economy/DT_Seeds.csv")
    equipment = rows_of("Growing/DT_Equipment.csv")
    levels = rows_of("Heat/DT_HeatLevels.csv")
    heat_events = rows_of("Heat/DT_HeatEvents.csv")
    craft_items = rows_of("Crafting/DT_CraftItems.csv")
    recipes = rows_of("Crafting/DT_Recipes.csv")
    recipe_steps = rows_of("Crafting/DT_RecipeSteps.csv")
    craft_rules = rows_of(CRAFT_RULES)
    plant_strains = rows_of(PLANT_STRAINS)
    plant_rules = rows_of(PLANT_RULES)

    if plant_strains is None:
        notes.append(f"Data/{PLANT_STRAINS} is not in the repository yet, so seed rows were not matched to strains.")
    if plant_rules is None:
        notes.append(f"Data/{PLANT_RULES} is not in the repository yet, so PlantRules was not matched.")

    if rules:
        for name, row in rules.items():
            where = "Data/Core/DT_GameRules.csv"
            version = num(row, "DemoVersion")
            check_reference(where, name, "StarterStrain", row.get("StarterStrain", ""),
                            "DT_Seeds", seeds, version=version)
            check_reference(where, name, "PlantRules", row.get("PlantRules", ""),
                            "DT_PlantRules", plant_rules, allow_none=False)
            check_reference(where, name, "CraftRules", row.get("CraftRules", ""),
                            "DT_CraftRules", craft_rules, allow_none=False)
            low, high = num(row, "PlayerMinPricePerGramUSD"), num(row, "PlayerMaxPricePerGramUSD")
            if low is not None and high is not None and low >= high:
                problem(f"{where}, row {name}", "PlayerMinPricePerGramUSD must be below PlayerMaxPricePerGramUSD.")
            start = num(row, "StartingPricePerGramUSD")
            if None not in (low, high, start) and not low <= start <= high:
                problem(f"{where}, row {name}",
                        "StartingPricePerGramUSD must be between PlayerMinPricePerGramUSD and PlayerMaxPricePerGramUSD.")
            texts, visits, night = (num(row, c) for c in ("OrderTextFirstHour", "VisitFirstHour", "NightStartHour"))
            if None not in (texts, visits, night) and not texts < visits < night:
                problem(f"{where}, row {name}",
                        "the hours must go OrderTextFirstHour, then VisitFirstHour, then NightStartHour: "
                        "texts come first, knocks in the evening, and everyone is gone by night.")
            first_text = num(row, "FirstTextBeforeHour")
            if None not in (first_text, texts, visits) and first_text != 0 and not texts < first_text <= visits:
                problem(f"{where}, row {name}",
                        "FirstTextBeforeHour must be later than OrderTextFirstHour and no later than VisitFirstHour, "
                        "or 0 for not used: a regular's very first text comes between the two.")

    if customers:
        where = "Data/Economy/DT_Customers.csv"
        for name, row in customers.items():
            version = num(row, "Version")
            check_reference(where, name, "UsualOrder", row.get("UsualOrder", ""),
                            "DT_PackageSizes", sizes, allow_none=False, version=version)
            check_reference(where, name, "ReferredBy", row.get("ReferredBy", ""),
                            "DT_Customers", customers, version=version)
            weights = [num(row, c) for c in ("PotencyWeight", "AromaWeight", "LookWeight")]
            if None not in weights and abs(sum(weights) - 1) > 0.011:
                problem(f"{where}, row {name}",
                        f"PotencyWeight, AromaWeight and LookWeight add up to {sum(weights):.2f}; they should add up to 1.")
            pays, limit = num(row, "PaysPerGramUSD"), num(row, "HaggleLimitPerGramUSD")
            if pays is not None and limit is not None and limit < pays:
                problem(f"{where}, row {name}", "HaggleLimitPerGramUSD is below PaysPerGramUSD.")
            if row.get("ReferredBy") == name:
                problem(f"{where}, row {name}", "a customer cannot refer themselves.")

    if grades is not None and sorted(grades) != sorted(GRADES):
        problem("Data/Economy/DT_GradePrices.csv",
                f"needs exactly one row for each grade the plant sim gives: {', '.join(GRADES)}.")

    if seeds and plant_strains is not None:
        for name in seeds:
            if name not in plant_strains:
                problem("Data/Economy/DT_Seeds.csv", f"row {name} has no matching strain in Data/{PLANT_STRAINS}.")

    if equipment:
        where = "Data/Growing/DT_Equipment.csv"
        for name, row in equipment.items():
            light = num(row, "LightOutput")
            best, burn = num(row, "BestDistanceCm"), num(row, "BurnDistanceCm")
            if row.get("Category") == "Light":
                if not light:
                    problem(f"{where}, row {name}", "a Light needs a LightOutput above 0.")
                if best is not None and burn is not None and not burn < best:
                    problem(f"{where}, row {name}", "BurnDistanceCm must be shorter than BestDistanceCm.")
            elif light:
                problem(f"{where}, row {name}", "only Light rows should have a LightOutput.")
            if row.get("Effect") == "None" and num(row, "EffectAmount"):
                problem(f"{where}, row {name}", "EffectAmount is set but Effect is None.")

    trust_events = rows_of("Economy/DT_TrustEvents.csv")
    if trust_events is not None:
        where = "Data/Economy/DT_TrustEvents.csv"
        barks = rows_of(BARKS)
        situations = {row.get("Situation") for row in barks.values()} if barks else set()
        for name, row in trust_events.items():
            if name not in TRUST_EVENTS:
                problem(where, f"row {name} is not something the regulars' memory knows, so nothing would ever raise it. "
                               "A new one needs code: ask Claude to add it to the regulars' memory.")
            for column in ("OrderLine", "DoorLine"):
                line = row.get(column, "None")
                if line != "None" and barks is not None and line not in situations:
                    problem(f"{where}, row {name}",
                            f"{column} {line} is not a Situation in Data/{BARKS}, so the usual line would always play.")
        for name in TRUST_EVENTS:
            if name not in trust_events:
                problem(where, f"has no row {name}. The regulars' memory raises this event, so it needs its numbers here.")
    trust_rules = rows_of("Economy/DT_TrustRules.csv")
    if trust_rules is not None and "Demo" not in trust_rules:
        problem("Data/Economy/DT_TrustRules.csv", "needs a row named Demo: the one-room demo plays by it.")

    heat_events = rows_of("Heat/DT_HeatEvents.csv")
    if heat_events is not None:
        where = "Data/Heat/DT_HeatEvents.csv"
        for name in heat_events:
            if name not in HEAT_EVENTS:
                problem(where, f"row {name} is not a heat event the game adds, so it would never happen. "
                               "A new heat event needs code: ask Claude to add it to the heat model.")
        for name in HEAT_EVENTS:
            if name not in heat_events:
                problem(where, f"has no row {name}. The heat model adds this event, so it needs its numbers here.")
    check_crafting(equipment, heat_events, craft_items, recipes, recipe_steps)
    soundscape = rows_of(SOUNDSCAPE)
    if soundscape:
        check_soundscape(soundscape)
    check_progression(rows_of)

    check_law(rows_of("Core/DT_GameRules.csv"), rows_of("Law/DT_CaseEvidence.csv"), rows_of("Law/DT_CaseFeeds.csv"), rows_of("Law/DT_CaseWarrants.csv"),
              rows_of("Law/DT_CaseCharges.csv"), rows_of("Law/DT_CaseRules.csv"))

    heat_rules = rows_of("Heat/DT_HeatRules.csv")
    if heat_rules is not None and "Demo" not in heat_rules:
        problem("Data/Heat/DT_HeatRules.csv", "needs a row named Demo: the heat model reads that row.")

    check_hallway(rows_of)
    check_custody(rows_of)

    check_money(rules, rows_of("Money/DT_MoneyRules.csv"), rows_of("Money/DT_MoneyLaws.csv"),
                rows_of("Money/DT_FrontTypes.csv"))
    check_world(rows_of)

    check_crew(rows_of)
    check_road(rows_of)

    check_rivals(rows_of)
    check_products(rows_of)

    if levels:
        where = "Data/Heat/DT_HeatLevels.csv"
        thresholds = [num(row, "MinHeat") for row in levels.values()]
        if None not in thresholds:
            if thresholds != sorted(thresholds):
                problem(where, "rows should go from the lowest MinHeat to the highest.")
            if thresholds and thresholds[0] != 0:
                problem(where, "the first level should start at MinHeat 0.")

    check_character(rules,
                    rows_of("Character/DT_CreatorRules.csv"),
                    rows_of("Character/DT_PronounSets.csv"),
                    rows_of("Character/DT_AppearanceColors.csv"),
                    rows_of("Character/DT_AppearanceParts.csv"),
                    rows_of("Character/DT_LookPresets.csv"),
                    rows_of("Character/DT_VoiceSets.csv"),
                    rows_of("Character/DT_BodySliders.csv"))

    check_settings(rows_of("UI/DT_Settings.csv"), rows_of("UI/DT_SettingOptions.csv"), rows_of("UI/DT_SoundCaptions.csv"))

    checked = len(tables)
    for line in notes:
        print(f"  - {line}")
    if problems:
        for line in problems:
            print(f"  ✗ {line}")
        print(f"\nFound {len(problems)} problem(s) in the data tables.")
        return 1
    print(f"  ✓ Data tables: {checked} CSV file(s) read, columns and values look right.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
