#!/usr/bin/env python3
"""Checks the game's data tables (the CSV files under Data/) before Unreal imports them.

Unreal matches each CSV column to a property of the table's row struct by name,
so a typo in a header, an empty number or a stray "$" makes an import fail or
quietly load a zero. This script finds those mistakes, says which file, row and
column each one is in, and what to put instead.

Run it from anywhere:  python3 Tools/check-data.py
Tools/check-repo.sh runs it too, so GitHub checks every push.
Data/README.md explains how to read what it prints.

How it works, in this order:
  1. Every file: is it there, saved as UTF-8 with commas, with the right column
     names, the same number of cells on every line, and no row name used twice?
  2. Every cell, against its column in TABLES: a number between two limits, True
     or False, a word from a list, text, or the name of a row in another table
     that is in the game by the time this row is. And the rows in NEEDED, which
     version one can't do without.
  3. The design rules, which compare cells with each other: the columns in CLIMBS
     that go up in order, then the check_... functions, one for each folder. They
     wait until steps 1 and 2 find nothing, because they need numbers to compare.
  4. Cells that changed a lot since the last commit, or to or from 0. An extra zero
     still fits its column, so this only asks about them and never fails.

TABLES is the one list of every table and column. Tools/check-structs.py compares it
with the C++ row structs and Tools/story.py reads the story tables through it, so a
new table or column is added there and in its struct, and nowhere else.
The simulation tests (bash Tools/test-sim.sh) read the word lists of the heat, case,
crew, road, hallway and regulars models from this file and compare them with the C++.
Only the Python standard library is used.
"""

import argparse
import csv
import datetime
import difflib
import math
import re
import struct
import subprocess
import sys
import unicodedata
from pathlib import Path
from typing import NamedTuple

ROOT = Path(__file__).resolve().parent.parent
DATA = ROOT / "Data"

ROW_NAME = re.compile(r"^[A-Za-z][A-Za-z0-9_]*\Z")
NUMBER = re.compile(r"^-?\d+(\.\d+)?$", re.ASCII)     # Unreal reads 0 to 9 and no other alphabet's digits
WHOLE = re.compile(r"^-?\d+$", re.ASCII)

# The kinds a column in TABLES can be. cell_problem() checks a cell against its kind and says what to put instead.
#   ("int", lo, hi)         whole number in [lo, hi]
#   ("num", lo, hi)         number in [lo, hi]
#   ("bool",)               True or False
#   ("enum", [...])         one of the listed words
#   row_of("DT_Table")      the name of a row in that table: see below
#   ("name",)               a row name style word, or None, that a rule further down checks
#   ("event",)              an event name such as Heat.Knock.Police, or None
#   ("asset", "SW", ...)    an asset path whose name starts with one of the prefixes, or None
#   ("text",)               text that has to be filled in
#   MAY_BE_BLANK            text that can be left empty
#   ("vector",)             (X=,Y=,Z=)   ("vectors",) a list of them   ("color",) (R=,G=,B=,A=)
#   ("maybe", kind)         an empty cell, or that kind
MAY_BE_BLANK = ("text", "may be blank")
# The slice a row belongs to (Core/PresetRows.h). Blank on almost every row; check_slices has the rules.
SLICE = MAY_BE_BLANK


def row_of(*tables, none=True, any_time=False, also=()):
    """A link: the cell names a row in one of these tables. `none` lets it be None, and `also` adds words that aren't rows.
    The row has to be in the game by the time this one is (Version and Release), unless `any_time`."""
    return ("row", tables, none, any_time, also)


VERSION = ("int", 1, 6)
MONEY = ("num", 0, 100000)
PRICE = ("num", 0.01, 100000)    # money the game won't take a 0 for
PERCENT = ("num", 0, 100)
SHARE = ("num", 0, 1)
WEEKDAYS = ["Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"]
SCENTS = ["Any", "PepperyCitrus", "EarthyPine", "FruityHerbal"]
EFFECTS = [
    "None", "Airflow", "AutoLightSchedule", "BlocksLightLeak", "CoolingWatts",
    "CureCapacityGrams", "DoorSecurity", "HangDrying", "RevealsClimate",
    "RevealsPh", "RevealsTrichomes", "ScaleStepGrams", "SeesVisitor", "WaterQuality",
    "Concealment", "PlantFood",
]
GRADES = ["Exotic", "Loud", "Good", "Mids", "Shake"]
# Heat events, witnesses and responses each need code in the heat model
# (Plugins/FeloniousSim/Source/FeloniousSim/Public/Heat/HeatModel.h). A new one is
# a job for Claude: the name goes there and here in the same commit.
HEAT_EVENTS = [
    "SaleAtDoor", "VisitorAtNight", "ExtraVisitor", "NewFaceAtDoor", "SmellLeak", "LightLeakHour",
    "NoiseHour", "PowerBillSpike", "GrowWasteInTrash", "DeliverySeesGrow", "LandlordSmellsGrow",
    "RepairmanSeesGrow", "CustomerInTrouble", "UndercoverSale", "LoudWork", "SmokeAlarm",
    "FoilWindowHour", "CustomerSick",
]
WITNESSES = ["Neighbor", "Landlord", "Police", "Utility", "DeliveryDriver", "Repairman"]
RESPONSES = ["None", "NeighborComment", "InspectionNotice", "PatrolSlowsDown", "PoliceKnock", "WarningEnding"]
# Things a regular can remember, each raised by code in the regulars' memory
# (Plugins/FeloniousSim/Source/FeloniousSim/Public/Economy/RegularsModel.h). A new one
# is a job for Claude: the name goes there and here in the same commit.
TRUST_EVENTS = [
    "FairWeight", "LightBag", "HeavyBag", "OnTime", "Late", "MissedMeeting", "BetterThanUsual",
    "WorseThanUsual", "PriceBelowUsual", "PriceAboveUsual", "GaveCredit", "RefusedCredit",
    "SoldBadBatch", "SlowReply", "NoReply", "SentAway", "LikedSample", "DislikedSample",
    "BroughtLate", "NeverBrought", "LeftTheirDoor",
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
    "NotebookSeized", "NetWorthAnalysis",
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
# How gear wears out and quits (Plugins/FeloniousSim/Source/FeloniousSim/Public/Gear/GearModel.h).
GEAR_WEARS_BY = ["Days", "Uses", "DaysUsed"]
GEAR_FAILS = ["None", "Stops", "Sticks"]
# What can go wrong with a plant, and the shape each one shows
# (Plugins/FeloniousSim/Source/FeloniousSim/Public/Growing/GrowProblems.h). Both need code, so a new one is a
# job for Claude. There is no sign called None: a color alone can't be seen by everyone.
GROW_PROBLEMS = [
    "Hungry", "FeedBurn", "PhLockout", "HeatStress", "SpiderMites", "FungusGnats", "PowderyMildew", "BudRot", "RootRot",
]
GROW_SIGNS = [
    "LowerLeafDrop", "TipCurl", "NewLeafTwist", "EdgeCurl", "Webbing", "Flies", "PowderPatches", "FuzzyBud", "WetCollapse",
]
# The numbers a row of DT_GrowRoomRules can't do without once it switches grow problems on, and why.
GROW_ROOM_NEEDS = {
    "OutsideTempC": "the rest of the apartment isn't freezing",
    "OutsideHumidity": "the air outside the closet is never bone dry",
    "RoomCubicMeters": "a closet has some room in it",
    "HeatLossShut": "the lamp would heat a shut closet without end",
    "AirSwapsShut": "damp air would never leave a shut closet",
    "FullAirflow": "no fan could ever move enough air",
    "SoilDryingKpa": "soil needs a normal drying speed to compare with",
    "SoilDryingMost": "soil would never dry",
    "BudDryingKpa": "buds need a normal drying speed to compare with",
    "ProblemPressure": "no pest or mold would ever grow",
    "ProblemSpeed": "pests and mold would stand still",
    "PhLow": "a plant can't feed from soil that sour",
    "PhLockoutSpan": "the soil needs some way to go from fine to useless",
    "TapWaterPh": "tap water has a pH",
    "ResidueFadePerDay": "leaf spray would never wear off",
    "JarDampActivity": "every jar would smell damp",
    "JarMoldPace": "a damp jar would never mold",
}
CRAFT_FAMILIES = ["Product", "Build", "Repair", "Kitchen", "Lab"]
CRAFT_SKILLS = ["None", "PostHarvest", "Engineering", "Chemistry"]
# Controls a crafting step can score. Weight is a measurement; the rest are performed.
CRAFT_CONTROLS = ["Weight", "Trim", "Force", "Finish", "Time"]
MAX_RECIPE_STEPS = 4
# How a recipe is learned (Plugins/FeloniousSim/Source/FeloniousSim/Public/Crafting/RecipeLearning.h).
RECIPE_LEARNED_FROM = ["Start", "Room", "Person"]
# Laws the money model applies, the Rule column of DT_MoneyLaws. Each needs code in
# Plugins/FeloniousSim/Source/FeloniousSim/Public/Laundering/LaunderingModel.h (ELaw).
MONEY_LAWS = ["CashDepositReport", "Structuring", "CashPurchaseReport", "IncomeTax"]
# The crew (Data/Crew, docs/design/crew.md). Each role, loyalty event and way of leaving needs code in
# Plugins/FeloniousSim/Source/FeloniousSim/Public/Crew/CrewModel.h. A new one is a job for Claude:
# the name goes there and here in the same commit. Hires and mistakes are data only.
CREW_ROLES = [
    "Runner", "Lookout", "Trimmer", "Grower", "Attendant", "Accountant", "Handyman", "Driver", "Cook", "Breeder",
    "Enforcer", "Manager",
]
CREW_LOYALTY = [
    "PaidOnTime", "MissedPayday", "StillOwed", "PaidUp", "Underpaid", "RaiseGiven", "PayCut", "Promoted", "Overworked",
    "HelpedOut", "CaughtStealing", "WronglyAccused", "RaidAtWork", "BailedOut", "LawyerPaid", "LeftInside",
    "BossCaught", "Fired",
]
MAX_HIRES = 48
MAX_MISTAKES = 64
# The road (Data/Road, docs/design/vehicles.md). Every name here needs code in Plugins/FeloniousSim/Source/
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
# Presets of the one-room demo. Money washing, the case file, the crew, the road and the rival crew stay switched off in them.
DEMO_PRESETS = ["VersionOne", "GrowersCut", "FullDemo", "Phone"]
# The Phone preset is GrowersCut, the browser game's new runs, at a phone's pace: these columns may differ, and no others.
PHONE_PACE = ["RealMinutesPerGameDay", "DoorWaitMinutes", "FirstVisitHoursAfterText", "Notes"]

# Progression (Data/Progression, docs/design/progression.md).
# Release: when the full game first uses a row, in roadmap order. Version is the demo
# version (1 to 6) that loads it, or 0 for rows the 14-day demo never loads.
RELEASES = ["Stage1", "Stage2", "Stage3", "Stage4", "Update1", "Update2", "Update3", "Update4", "Update5", "Later"]
RELEASE = ("enum", RELEASES)
DEMO_VERSION = ("int", 0, 6)
# The stage each demo version folds into (docs/roadmap.md, "Later one-room demo versions").
VERSION_FOLDS = {1: "Stage1", 2: "Stage2", 3: "Stage3", 4: "Stage3", 5: "Stage3", 6: "Stage4"}
SKILL_GROUPS = ["Grow", "Make", "Street", "Business", "Law"]
XP_KINDS = ["Event", "Recipe", "Study", "Lesson", "Teach"]
SKILLS_GROW_FROM_VERSION = 4  # the first demo version where skills grow (docs/design/progression.md)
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
# The milestones the skills look up by name (MilestoneRow in SkillModel.h).
MILESTONES_READ = ["Hort_Thirst", "Hort_Yield", "Hort_Trouble", "Hort_RipeByEye", "Hort_Master", "Eng_Load",
                   "Charm_Haggle", "Charm_Referral", "Charm_Master"]
# Everything an arrest can take (EHolding in Carryover.h).
HOLDINGS = ["Skills", "Unlocks", "Contacts", "Regulars", "Standing", "DirtyCash", "SecureStash", "CleanMoney",
            "Product", "RoomsAndGear", "Vehicles", "Crew", "Fronts", "Turf", "Record", "OpenCases"]
OUTCOMES = ["Warning", "Raid", "Bail", "Jail", "Prison", "NewName", "Season", "NextRun"]
# The people outside the door (Data/Hallway, docs/demo/people-at-the-door.md). The words the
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
    "Delivery", "PowerOutage",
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
# Where a property's opening price lives. One price for one thing (docs/design/progression.md):
# Here is this table, Unlock is DT_Unlocks, FrontType is DT_FrontTypes, Bills is DT_Bills.
PRICE_SOURCES = ["None", "Here", "Unlock", "FrontType", "Bills"]
RELEASE_OR_NEVER = ("enum", RELEASES + ["Never"])
MAP_METERS = ("num", -10000, 10000)

# The part after a dot can be a row name, and some of those have a _: Gear.Installed.Kit_pH.
EVENT_TAG = re.compile(r"^[A-Z][A-Za-z0-9]*(\.[A-Z][A-Za-z0-9_]*)+$")
# Content rule 3: using product never pays, so no practice comes from it.
NO_PRACTICE_FROM = ("Use.", "Consume.", "Smoke.", "Dose.", "High.", "Product.Used")
SKILL_LEVEL = ("int", 0, 10)

# After an arrest (Data/Custody, docs/design/after-the-arrest.md). Each phone effect, place and
# kind below is a word the custody code will know, so a new one is a job for Claude.
CUSTODY_CALENDAR = ["TheOffer", "RulingsCall", "CourtDay"]  # events the custody code acts on by itself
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

# Achievements and the stats behind them (docs/design/achievements.md).
# Steam gives a new game room for 100 achievements until it has sold enough to get profile features.
STEAM_ACHIEVEMENTS = 100
LAUNCH_ACHIEVEMENTS = 60        # by Early Access, so every update has room for its own
MONEY_PATH_SHARE = 0.2          # money is one way to play out of eight, so at most a fifth of the list
ACHIEVEMENT_PATHS = ["Grower", "FairDealing", "People", "Quiet", "StayingSmall", "GettingBy", "Money", "TheRoom"]
# Averages go up and down, so they suit titles. An achievement needs one that stays reached.
STAT_KINDS = ["Count", "Sum", "Highest", "Lowest", "Streak", "Flag", "Average"]
STAT_UNITS = ["Bags", "Days", "Grade", "Heat", "HeatLevel", "People", "Plants", "Share", "Strains", "Times", "USD", "Weeks"]
# Where a stat comes from: a name in one of the simulation's headers, or a story event (or a family of them).
SIM_HEADERS = ROOT / "Plugins/FeloniousSim/Source/FeloniousSim/Public"
RECORDED_IN_CODE = re.compile(r"^([A-Z][A-Za-z]*/[A-Z][A-Za-z]*\.h):([A-Za-z_]\w*)$")
RECORDED_IN_STORY = re.compile(r"^Story:([A-Z]\w*(?:\.[A-Z]\w*)+)$")
# Nothing pays for cheating people, selling to someone in trouble or losing the place (docs/design/achievements.md).
NEVER_REWARDED = ("LightBag", "SoldBadBatch", "UndercoverSale", "Story.Lenny.SoldAnyway", "Product.Batch.Kept")
# Steam asks for names and icons that suit all ages. The description sits right next to the name, so it follows too.
NOT_ALL_AGES = re.compile(r"\b(weed|drugs?|dope|cannabis|marijuana|joints?|blunts?|bongs?|stoned|high|kush|buds?|pots?|dealers?|dealing|"
                          r"smok\w*|kill\w*|hell|damn|guns?)\b", re.I)
REAL_MINUTES = ("num", 0, 600)
HOUR = ("int", 0, 23)
DAY_OF_WEEK_ON_BAIL = ("int", 0, 31)
ANY_PRIORS = 99   # MaxPriors that lets everyone in

TABLES = {
    "Core/DT_RunCard.csv": {
        "GoodBudScore": ("num", 1, 100),
        "EarnedUSD": PRICE,
        "Notes": MAY_BE_BLANK,
    },
    "Core/DT_GameRules.csv": {
        "DemoVersion": VERSION,
        "Slices": MAY_BE_BLANK,
        "bPriceFollowsScore": ("bool",),
        "bDiscountTries": ("bool",),
        "bCanOfferLess": ("bool",),
        "bBuysExtra": ("bool",),
        "BiggerBagsFromDay": ("int", 0, 365),
        "BagsToStepUp": ("int", 0, 20),
        "BagsAWeekCovered": ("int", 0, 14),
        "PlantRules": row_of("DT_PlantRules", none=False),
        "CraftRules": row_of("DT_CraftRules", none=False),
        "SkillRules": row_of("DT_SkillRules", none=False),
        "MoneyRules": row_of("DT_MoneyRules"),
        "CaseRules": row_of("DT_CaseRules"),
        "CrewRules": row_of("DT_CrewRules"),
        "RoadRules": row_of("DT_RoadRules"),
        "PropertyRules": row_of("DT_PropertyRules"),
        "FrontVisitRules": row_of("DT_FrontVisitRules"),
        "RivalRules": row_of("DT_TurfRules"),
        "DeputyRules": row_of("DT_DeputyRules"),
        "InvestigatorRules": row_of("DT_InvestigatorRules"),
        "RealMinutesPerGameDay": ("num", 0.5, 240),
        "NewRunClockMinute": ("int", 0, 1439),
        "StartDayOfWeek": ("enum", WEEKDAYS),
        "WakeUpHour": ("int", 0, 23),
        "NightStartHour": ("int", 0, 23),
        "NightEndHour": ("int", 0, 23),
        "DemoLengthDays": ("int", 0, 365),
        "StartingCashUSD": MONEY,
        "StarterStrain": row_of("DT_Seeds"),
        "StarterSeedCount": ("int", 0, 20),
        "SecondStrain": row_of("DT_Seeds"),
        "SecondSeedCount": ("int", 0, 20),
        "SecondSeedsDay": ("int", 0, 365),
        "SecondSeedsHour": HOUR,
        "SecondSeedsGear": row_of("DT_Equipment"),
        "PlayerMinPricePerGramUSD": PRICE,
        "PlayerMaxPricePerGramUSD": MONEY,
        "StartingPricePerGramUSD": MONEY,
        "OrderTextFirstHour": ("int", 0, 23),
        "FirstTextBeforeHour": ("int", 0, 23),
        "VisitFirstHour": ("int", 0, 23),
        "DoorWaitMinutes": ("int", 1, 1440),
        "FirstVisitHoursAfterText": ("int", 0, 12),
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
        "SunriseHour": ("int", 0, 23),
        "SunsetHour": ("int", 0, 23),
        "PassOutHour": ("int", 0, 23),
        "PriceStepCents": ("int", 1, 1000),
        "ProductNameMaxLength": ("int", 1, 64),
        "PhoneRebuzzGameMinutes": ("int", 1, 1440),
        "PhoneRebuzzTimes": ("int", 0, 20),
        "BagTextDelayGameMinutes": ("int", 0, 1440),
        "RefuseBelowSafety": ("num", 0, 100),
        "BranchGrams": ("num", 0, 1000),
        "BranchQuality": ("num", 0, 1),
        "SeedsPerEnvelope": ("int", 0, 100),
        "EnvelopesKept": ("int", 0, 20),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_Customers.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Age": ("int", 18, 99),
        "Occupation": ("text",),
        "Profile": ("enum", ["Occasional", "Regular", "Heavy"]),
        "UsualOrder": row_of("DT_PackageSizes", none=False),
        "OrdersPerWeek": ("num", 0, 14),
        "FirstDay": ("int", 1, 365),
        "PaysPerGramUSD": PRICE,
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
        "ReferredBy": row_of("DT_Customers"),
        "bIsUndercover": ("bool",),
        "DiscountTryChance": SHARE,
        "BluffShare": SHARE,
        "TakesExtraChance": SHARE,
        "NoticesAtHomeChance": SHARE,
        "bNeverHaggles": ("bool",),
        "TakesHalfChance": SHARE,
        "TopOrder": row_of("DT_PackageSizes", any_time=True),  # a size that isn't in yet counts as none
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_PackageSizes.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Grams": ("num", 0.1, 1000),
        "StreetPriceUSD": MONEY,
        "Slice": SLICE,
        "PriceShare": ("num", 0.05, 1),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_GradePrices.csv": {
        "Version": VERSION,
        "Slice": SLICE,
        "AtScore": ("num", 0, 100),
        "PriceMultiplier": ("num", 0, 10),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_Seeds.csv": {
        "Version": VERSION,
        "Slice": SLICE,
        "DisplayName": ("text",),
        "Strain": row_of("DT_PlantStrains", none=False),
        "PriceUSD": MONEY,
        "SoldBy": ("enum", ["None", "Online", "Plumber"]),
        "FemaleChancePercent": PERCENT,
        "bMixed": ("bool",),
        "ScentFamily": ("enum", SCENTS[1:]),
        "HiddenScent": ("enum", SCENTS),
        "Lineage": ("text",),
        "PeopleReport": ("text",),
        "ShopBlurb": ("text",),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_TrustEvents.csv": {
        "Version": VERSION,
        "TrustChange": ("num", -100, 100),
        "WordOfMouth": ("num", -1, 1),
        "HalfLifeDays": ("num", 0.1, 365),
        "OrderLine": ("name",),
        "DoorLine": ("name",),
        "Notes": MAY_BE_BLANK,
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
        "SickBelowSafety": PERCENT,
        "SickAfterHours": ("int", 0, 168),
        "SickDays": ("int", 0, 30),
        "SampleMinGrams": ("num", 0.05, 10),
        "SampleAfterHours": ("int", 0, 168),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_CashRules.csv": {
        "Version": VERSION,
        "BrickLitersPer1000USD": ("num", 0.01, 10),
        "CountMinutesPer1000USD": ("num", 0.1, 1000),
        "CountMinutesPerBrick": ("num", 0, 60),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_BulkBuyers.csv": {
        "Version": VERSION,
        "Slice": SLICE,
        "Character": ("name",),  # a name only: her DT_Characters row comes with her words (step 4b)
        "Weekday": ("enum", WEEKDAYS),
        "FirstDay": ("int", 1, 365),
        "TextFirstHour": ("int", 0, 23),
        "TextLastHour": ("int", 0, 23),
        "VisitFirstHour": ("int", 0, 23),
        "VisitLastHour": ("int", 0, 23),
        "MinSpareGrams": ("num", 0.1, 1000),
        "MostGramsPerVisit": ("num", 0.1, 1000),
        "RefuseBelowSafety": PERCENT,
        "CheapTalkGrams": ("num", 0, 1000),
        "CheapTalkDays": ("int", 0, 365),
        "TalkRisk": SHARE,
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_PreRollRules.csv": {
        "Version": VERSION,
        "PriceUSD": ("num", 0.01, 1000),
        "MostPerVisit": ("int", 1, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_HaggleReasons.csv": {
        "Version": VERSION,
        "Where": ("enum", ["Door", "Text", "Either"]),
        "TrueWhen": ("enum", ["PaydayNear", "VisitsAtLeast", "BagLooksThin", "LastBagThin", "WorseBud", "OverRoundTen"]),
        "Amount": ("num", 0, 100),
        "bCanBluff": ("bool",),
        "Offer": ("enum", ["Share", "RoundTen"]),
        "OfferOff": ("num", 0, 0.9),
        "WalkPush": ("num", 0, 20),
        "Weight": ("num", 0, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Economy/DT_HaggleRules.csv": {
        "Version": VERSION,
        "TextShare": SHARE,
        "AfterThinBag": SHARE,
        "BluffWalkShare": SHARE,
        "CaughtWalkPush": ("num", 0, 20),
        "MostWalkChance": SHARE,
        "FairBagGrams": ("num", 0, 5),
        "EyeNoticeShare": ("num", 0.01, 1),
        "MostExtraShare": ("num", 0, 5),
        "FullGiftShare": ("num", 0.01, 5),
        "ThinBagUrge": ("num", -1, 0),
        "FatBagUrge": SHARE,
        "KindUrge": SHARE,
        "NamesPriceUpToShare": ("num", 0, 5),
        "NamedPriceShare": ("num", 0.1, 1),
        "Notes": MAY_BE_BLANK,
    },
    "Growing/DT_Equipment.csv": {
        "Version": VERSION,
        "Slice": SLICE,
        "DisplayName": ("text",),
        "Brand": MAY_BE_BLANK,
        "Category": ("enum", ["Space", "Light", "Airflow", "Container", "GrowMedium", "Watering",
                              "Tool", "Meter", "Packaging", "Storage", "Security", "Room"]),
        "Kind": ("enum", ["Starter", "Consumable", "Tool", "Upgrade", "Built"]),
        "SoldBy": ("enum", ["None", "Online", "Plumber", "PawnShop"]),
        "PriceUSD": MONEY,
        "AvailableFromDay": ("int", 1, 365),
        "PowerWatts": ("num", 0, 10000),
        "NoiseDb": ("num", 0, 120),
        "LightOutput": ("num", 0, 1.1),
        "BestDistanceCm": ("num", 0, 300),
        "BurnDistanceCm": ("num", 0, 300),
        "LightSpreadPercent": ("num", 0, 1000),
        "SmellReductionPercent": PERCENT,
        "PlantSlots": ("int", 0, 100),
        "SizeLiters": ("num", 0, 1000),
        "Uses": ("int", 0, 10000),
        "Effect": ("enum", EFFECTS),
        "EffectAmount": ("num", 0, 10000),
        "PourPotSharePerSecond": ("num", 0, 10),
        "HangStartCm": ("num", 0, 300),
        "HangMinCm": ("num", 0, 300),
        "HangMaxCm": ("num", 0, 300),
        "HangStepCm": ("num", 0, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Growing/DT_GrowSpots.csv": {
        "Version": VERSION,
        "Slice": SLICE,
        "Space": row_of("DT_Equipment", none=False),
        "Kind": ("enum", ["Pot", "Hook"]),
        "SideCm": ("num", -300, 300),
        "LampsHung": ("int", 0, 2),
        "Notes": MAY_BE_BLANK,
    },
    "Growing/DT_GearCatalog.csv": {
        "DisplayName": ("text",),
        "Brand": ("text",),
        "Category": ("enum", ["Space", "Light", "Airflow", "Container", "GrowMedium", "Watering",
                              "Tool", "Meter", "Packaging", "Storage", "Security", "Room"]),
        "Kind": ("enum", ["Consumable", "Tool", "Upgrade"]),
        "PriceUSD": ("num", 1, 100000),
        "RealUSD": MONEY,
        "PriceLike": row_of("DT_Equipment"),
        "PowerWatts": ("num", 0, 10000),
        "NoiseDb": ("num", 0, 120),
        "WidthCm": ("num", 0, 1000),
        "DepthCm": ("num", 0, 1000),
        "HeightCm": ("num", 0, 1000),
        "SizeLiters": ("num", 0, 1000),
        "AirflowM3h": ("num", 0, 10000),
        "Uses": ("int", 0, 10000),
        "Description": ("text",),
        "SourceUrl": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Growing/DT_GearWear.csv": {
        "Version": VERSION,
        "WearsBy": ("enum", GEAR_WEARS_BY),
        "Fails": ("enum", GEAR_FAILS),
        "Life": ("num", 0.1, 10000),
        "LifeVariation": ("num", 0, 0.9),
        "WornShare": SHARE,
        "DriftGrams": ("num", 0, 1),
        "SignsFrom": SHARE,
        "RepairsTo": SHARE,
        "SignsLine": ("text",),
        "FailedLine": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Heat/DT_HeatEvents.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "HeatAdded": ("num", 0, 100),
        "FadeDays": ("num", 0.1, 365),
        "NoticedBy": ("enum", WITNESSES),
        "Notes": MAY_BE_BLANK,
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
        "FirstVisitWith": row_of("DT_HallPeople"),
        "Peephole": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Hallway/DT_HallRoutines.csv": {
        "Version": VERSION,
        "Person": row_of("DT_HallPeople", none=False),
        "Days": ("enum", HALL_DAYS),
        "FromHour": ("num", 0, 24),
        "ToHour": ("num", 0, 24),
        "VaryMinutes": ("int", 0, 60),
        "Place": ("enum", HALL_PLACES),
        "FromHeat": row_of("DT_HeatLevels"),
        "Doing": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Hallway/DT_HallVisits.csv": {
        "Version": VERSION,
        "Person": row_of("DT_HallPeople", none=False),
        "With": row_of("DT_HallPeople"),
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
        "Notes": MAY_BE_BLANK,
    },
    "Hallway/DT_HallReactions.csv": {
        "Version": VERSION,
        "Person": row_of("DT_HallPeople", none=False),
        "Trigger": ("enum", HALL_TRIGGERS),
        "AtLeast": ("num", 0.01, 1000),
        "Where": ("enum", ["Any"] + HALL_PLACES),
        "Priority": ("int", 1, 9),
        "Action": ("enum", HALL_GESTURES),
        "Says": ("name",),
        "Caption": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Crafting/DT_CraftItems.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Kind": ("enum", ["Product", "Packaging", "Material", "Waste", "Food", "Cash"]),
        "Unit": ("enum", ["Grams", "Count", "Dollars"]),
        "BoughtAs": row_of("DT_Equipment"),
        "HeatIfBinned": row_of("DT_HeatEvents", any_time=True),   # trim is in version 1, and its heat starts in 2
        "Notes": MAY_BE_BLANK,
    },
    "Crafting/DT_Recipes.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "Family": ("enum", CRAFT_FAMILIES),
        "Station": row_of("DT_Equipment"),
        "Tool": row_of("DT_Equipment"),
        "Skill": ("enum", CRAFT_SKILLS),
        "Input1": row_of("DT_CraftItems", "DT_Equipment"),
        "Input1Amount": ("num", 0, 1000),
        "Input2": row_of("DT_CraftItems", "DT_Equipment"),
        "Input2Amount": ("num", 0, 1000),
        "Output": row_of("DT_CraftItems", "DT_Equipment", none=False),
        "OutputAmount": ("num", 0, 1000),
        "Byproduct": row_of("DT_CraftItems", "DT_Equipment"),
        "ByproductAmount": ("num", 0, 1000),
        "WorkMinutes": ("num", 0, 1440),
        "QualityFloor": SHARE,
        "Xp": ("num", 0, 1000),
        "Notes": MAY_BE_BLANK,
    },
    "Crafting/DT_RecipeSteps.csv": {
        "Version": VERSION,
        "Recipe": row_of("DT_Recipes", none=False),
        "StepOrder": ("int", 1, MAX_RECIPE_STEPS),
        "DisplayName": ("text",),
        "Control": ("enum", CRAFT_CONTROLS),
        "TargetSource": ("enum", ["Fixed", "Order"]),
        "Target": ("num", 0, 1000),
        "PerfectBand": ("num", 0, 1000),
        "Window": ("num", 0.0001, 1000),
        "HazardBeyond": ("num", 0, 1000),
        "Hazard": row_of("DT_HeatEvents"),
        "bHazardRuinsOutput": ("bool",),
        "QualityWeight": ("num", 0, 10),
        "Repeats": ("int", 0, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Crafting/DT_RecipeLearning.csv": {
        "Version": VERSION,
        "Recipe": row_of("DT_Recipes", none=False),
        "LearnedFrom": ("enum", RECIPE_LEARNED_FROM),
        "Event": ("event",),
        "Teacher": row_of("DT_Contacts"),
        "Notes": MAY_BE_BLANK,
    },
    "Heat/DT_HeatLevels.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "MinHeat": ("num", 0, 100),
        "ResponseEvent": ("enum", RESPONSES),
        "ChancePerDay": SHARE,
        "bOnlyOnce": ("bool",),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Law/DT_CaseFeeds.csv": {
        "Feed": ("enum", ["Heat", "Money", "Crew"]),
        "Release": ("enum", CASE_RELEASES),
        "Evidence": ("enum", CASE_EVIDENCE + ["None"]),
        "StrengthPerUnit": ("num", 0, 100),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Crew/DT_CrewRoles.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Skill": row_of("DT_Skills", none=False),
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
        "Notes": MAY_BE_BLANK,
    },
    "Crew/DT_CrewHires.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Character": row_of("DT_Characters"),
        "DisplayName": ("text",),
        "Age": ("int", 18, 99),
        "Role": ("enum", CREW_ROLES),
        "Through": row_of("DT_Contacts"),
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
        "Notes": MAY_BE_BLANK,
    },
    "Crew/DT_CrewLoyalty.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Change": ("num", -100, 100),
        "SeenByCrew": ("num", -100, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Crew/DT_CrewMistakes.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Role": ("enum", CREW_ROLES + ["Any"]),
        "Weight": ("num", 0.1, 1000),
        "LostPercent": PERCENT,
        "HeatEvent": ("enum", HEAT_EVENTS + ["None"]),
        "HeatTimes": ("num", 0, 100),
        "Text": ("text",),
        "Notes": MAY_BE_BLANK,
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
        "TalkSeconds": ("num", 0, 600),
        "Notes": MAY_BE_BLANK,
    },
    "Road/DT_Vehicles.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "TravelMode": row_of("DT_TravelModes", none=False),
        "Unlock": row_of("DT_Unlocks", none=False),
        "StartsWith": ("enum", ROAD_REASONS + ["None"]),
        "TagDays": ("int", 0, 3650),
        "bInYourName": ("bool",),
        "WearTimes": ("num", 0, 100),
        "ParkSeconds": ("num", 0, 600),
        "Blurb": ("text",),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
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
        "Sign": ("text",),      # never blank: a stop the player couldn't have seen coming would feel like bad luck
        "OfficerText": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Road/DT_StopAnswers.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Question": ("enum", ROAD_QUESTIONS),
        "Effect": ("enum", ROAD_EFFECTS),
        "Suspicion": ("num", -100, 100),
        "NeedsSkill": row_of("DT_Skills"),
        "NeedsLevel": SKILL_LEVEL,
        "PlayerText": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Heat/DT_HeatRules.csv": {
        "InspectionDelayDays": ("int", 0, 30),
        "InspectionHour": ("int", 0, 23),
        "InspectionOdorLimit": ("num", 0.1, 10),
        "InspectionGrowSeenTimes": ("num", 0, 10),
        "KnockHideSeconds": ("num", 5, 300),
        "KnockPassedHeatCutPercent": PERCENT,
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_Skills.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Group": ("enum", SKILL_GROUPS),
        "DisplayName": ("text",),
        "GrowsBy": ("text",),
        "Gives": ("text",),
        "CrewRole": row_of("DT_CrewRoles", any_time=True),
        "Teacher": row_of("DT_Contacts", any_time=True),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_SkillXp.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Skill": row_of("DT_Skills", none=False, also=("Any",)),
        "Kind": ("enum", XP_KINDS),
        "Source": ("text",),     # a recipe, a teacher or an event, by Kind: check_progression knows which
        "Xp": ("num", 0, 1000),
        "TypicalPerDay": ("num", 0, 100),
        "bInside": ("bool",),
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_SkillMilestones.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Skill": row_of("DT_Skills", none=False),
        "Level": ("int", 1, 100),
        "Effect": ("enum", MILESTONE_EFFECTS),
        "Amount": ("num", 0, 1000),
        "Target": ("name",),
        "PlayerText": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_Contacts.csv": {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Character": row_of("DT_Characters"),
        "DisplayName": ("text",),
        "Blurb": ("text",),
        "Teaches": row_of("DT_Skills", any_time=True),
        "IntroducedBy": row_of("DT_Contacts"),
        "MeetReqKind": ("enum", REQ_KINDS),
        "MeetReqTarget": ("name",),
        "MeetReqAmount": MONEY,
        "LessonCostUSD": MONEY,
        "LessonFavor": ("text",),
        "TalkRisk": SHARE,
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_Pacing.csv": {
        "RealMinutesPerGameDay": ("num", 0.5, 240),
        "AwakeShare": SHARE,
        "BiologySpeed": ("num", 0.1, 100),
        "SkillRules": row_of("DT_SkillRules", none=False),
        "StarterStrain": row_of("DT_PlantStrains", none=False),
        "Background": row_of("DT_Backgrounds", none=False),
        "bDefaultSolo": ("bool",),
        "bDefaultServer": ("bool",),
        "FirstThousandMinHours": ("num", 0, 1000),
        "FirstThousandMaxHours": ("num", 0, 1000),
        "PlayHoursPerWeek": ("num", 1, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_CaughtCarryover.csv": dict(
        [("DisplayName", ("text",))] + [(outcome, PERCENT) for outcome in OUTCOMES] + [("Notes", MAY_BE_BLANK)]),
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
        "StartingContact": row_of("DT_Contacts"),
        "StartingRegulars": ("int", 0, 20),
        "StartingGrant": ("name",),
        "Skill1": row_of("DT_Skills"),
        "Skill1Level": ("int", 0, 3),
        "Skill2": row_of("DT_Skills"),
        "Skill2Level": ("int", 0, 3),
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_Traits.csv": {
        "Release": RELEASE,
        "Kind": ("enum", ["Perk", "Flaw"]),
        "DisplayName": ("text",),
        "Blurb": ("text",),
        "Skill": row_of("DT_Skills"),
        "PracticeMultiplier": ("num", 0.5, 2),
        "StartLevelBonus": ("int", 0, 2),
        "Effect": ("enum", TRAIT_EFFECTS),
        "EffectAmount": ("num", -24, 100000),
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_Titles.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Stat": row_of("DT_TrackedStats", none=False),
        "Comparison": ("enum", ["AtLeast", "AtMost"]),
        "Threshold": ("num", 0, 100000),
        "WindowDays": ("int", 0, 365),
        "MinCount": ("int", 0, 1000),
        "ShownTo": ("enum", ["Customers", "Crew", "Everyone"]),
        "Changes": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_TrackedStats.csv": {
        "Release": RELEASE,
        "Version": DEMO_VERSION,
        "DisplayName": ("text",),
        "Kind": ("enum", STAT_KINDS),
        "Unit": ("enum", STAT_UNITS),
        "bOnEndCard": ("bool",),
        "RecordedBy": MAY_BE_BLANK,
        "Missing": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Progression/DT_Achievements.csv": {
        "Release": RELEASE,
        "Version": DEMO_VERSION,
        "DisplayName": ("text",),
        "Description": ("text",),
        "Path": ("enum", ACHIEVEMENT_PATHS),
        "Stat": row_of("DT_TrackedStats", none=False),
        "Comparison": ("enum", ["AtLeast", "AtMost"]),
        "Threshold": ("num", 0, 1000000),
        "CountedOver": ("enum", ["Run", "AllRuns"]),
        "JudgedAt": ("enum", ["DayEnd", "MoveUp"]),
        "CreditTo": ("enum", ["Everyone", "Doer"]),
        "bSpoiler": ("bool",),
        "Notes": MAY_BE_BLANK,
    },
    "Money/DT_MoneyRules.csv": {
        "Jurisdiction": ("name",),
        "StartingBankUSD": ("num", 0, 100000000),
        "BaseCoverPerMonthUSD": ("num", 0, 100000000),
        "CoverAmberPercent": ("num", 0, 1000),
        "BooksDay": ("enum", WEEKDAYS),
        "BooksHour": ("int", 0, 23),
        "Notes": MAY_BE_BLANK,
    },
    "Money/DT_MoneyLaws.csv": {
        "Rule": ("enum", MONEY_LAWS),
        "Jurisdiction": ("name",),
        "bInForce": ("bool",),
        "AmountUSD": ("num", 0, 100000000),
        "WindowHours": ("int", 0, 8784),
        "Percent": PERCENT,
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_CustodyRules.csv": {
        "Release": ("enum", CASE_RELEASES),
        "BailWeekDays": ("int", 1, 31),
        "AppointmentsPerDay": ("int", 1, 6),
        "AppointmentHours": ("int", 1, 12),
        "FirstDayAppointments": ("int", 0, 6),
        "GuessAppointments": ("int", 0, 6),
        "SmallEventsPerWeek": ("int", 0, 6),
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
        "RentWeeksOwedAfterStay": ("int", 0, 1),  # the rent book holds one week at a time
        "FineParts": ("int", 1, 20),
        "DaysPerFinePart": ("int", 1, 31),
        "CourtCostsUSD": MONEY,
        "FineLateFeePercent": PERCENT,
        "BrokeBelowUSD": MONEY,
        "DayWorkPerWeek": ("int", 0, 14),
        "RegularBackDays": ("int", 0, 100),  # 0 means a regular an arrest scared off never comes back
        "RegularBackTrustPercent": PERCENT,
        "PrisonMinutesPerYear": REAL_MINUTES,
        "PrisonMaxMinutes": REAL_MINUTES,
        "ParoleHearingAtPercent": PERCENT,
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_PhoneCalls.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Character": row_of("DT_Characters"),
        "Number": MAY_BE_BLANK,
        "bOnTheWall": ("bool",),
        "bRecorded": ("bool",),
        "Effect": ("enum", PHONE_EFFECTS),
        "EffectAmount": ("num", 0, 100000),
        "WhatTheySay": MAY_BE_BLANK,
        "WhatItDoes": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_ReleaseRoutes.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "Needs": ("enum", ROUTE_NEEDS),
        "PayNowPercent": PERCENT,
        "PayLaterPercent": PERCENT,
        "PayLaterByDay": DAY_OF_WEEK_ON_BAIL,
        "ReturnedPercent": PERCENT,
        "MaxSeverity": ("int", 1, 5),
        "MaxPriors": ("int", 0, ANY_PRIORS),
        "bGetsYouOut": ("bool",),
        "MinutesInside": REAL_MINUTES,
        "YouRead": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_Conditions.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        **{column: ("bool",) for column in RULE_SETS},
        "TimesPerWeek": ("int", 0, 14),
        "Appointments": ("int", 0, 6),
        "FromHour": HOUR,
        "ToHour": HOUR,
        "NoticedPercent": PERCENT,
        "MissesPerStrike": ("int", 1, 14),
        "StrikesIfBroken": ("int", 0, 10),
        "YouRead": ("text",),
        "HowItPlays": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_WeakSpots.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Appointments": ("int", 0, 6),
        "CostUSD": MONEY,
        "KeepsShare": SHARE,
        "KeepsShareHelped": SHARE,
        "HelpedByEvent": ("text",),
        "HelpedByItem": row_of("DT_Equipment"),
        "FileNote": ("text",),
        "YouDo": ("text",),
        "HelpedLine": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_DefenseWork.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Kind": ("enum", WORK_KINDS),
        "DisplayName": ("text",),
        "Appointments": ("int", 0, 6),
        "CostUSD": MONEY,
        "PaysUSD": MONEY,
        "ViewPoints": ("int", -10, 10),
        "MaxTimes": ("int", 1, 100),
        "AfterWork": row_of("DT_DefenseWork", any_time=True),
        "AfterTimes": ("int", 0, 100),
        "YouDo": MAY_BE_BLANK,
        "JudgeLine": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_Lawyers.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "UnlockRow": row_of("DT_Unlocks", none=False),
        "QuestionsAtVisit": ("int", 0, 99),
        "SpotsArgued": ("int", 0, 20),
        "GuiltyCutPercent": PERCENT,
        "YouRead": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_Deals.csv": {
        "Release": ("enum", CASE_RELEASES),
        "DisplayName": ("text",),
        "OfferDay": DAY_OF_WEEK_ON_BAIL,
        "ExpiresDay": DAY_OF_WEEK_ON_BAIL,
        "RungsDownWeak": ("int", 0, 10),
        "RungsDownStrong": ("int", 0, 10),
        "MaxSeverity": ("int", 1, 5),
        "bCooperate": ("bool",),
        "YouRead": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_SentenceLadder.csv": {
        "Release": ("enum", CASE_RELEASES),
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
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_SentenceFactors.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Kind": ("enum", FACTOR_KINDS),
        "Rungs": ("int", -10, 10),
        "MaxTimes": ("int", 1, 10),
        "DisplayName": ("text",),
        "YouRead": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_CustodyEvents.csv": {
        "Release": ("enum", CASE_RELEASES),
        "Where": ("enum", CUSTODY_WHERE),
        "Day": DAY_OF_WEEK_ON_BAIL,
        "Hour": HOUR,
        "Weight": ("num", 0, 100),
        "OnlyWith": ("name",),
        "PaysUSD": MONEY,
        "DisplayName": ("text",),
        "WhatHappens": ("text",),
        "YouChoose": ("text",),
        "ItChanges": ("text",),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Custody/DT_InsideTrade.csv": {
        "Release": RELEASE,
        "Shelf": ("enum", TRADE_SHELVES),
        "DisplayName": ("text",),
        "PriceSoups": ("num", 0, 1000),
        "MaxHeld": ("int", 1, 100),
        "FoundPercent": PERCENT,
        "YouRead": ("text",),
        "Notes": MAY_BE_BLANK,
    },
}

PLANT_STRAINS = "Growing/DT_PlantStrains.csv"
PLANT_RULES = "Growing/DT_PlantRules.csv"
CRAFT_RULES = "Crafting/DT_CraftRules.csv"
STASH_RULES = "Crafting/DT_StashRules.csv"
NERVE_RULES = "Nerve/DT_NerveRules.csv"
STASH_SPOT = "Stash_Floorboard"     # the row of DT_Equipment the stash model reads
QUALITY_WEIGHTS = ["WeightPotency", "WeightAroma", "WeightLook", "WeightSmoothness", "WeightSafety", "WeightConsistency"]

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
        "DefaultLook": row_of("DT_LookPresets"),
        "DefaultPronouns": row_of("DT_PronounSets"),
        "DefaultVoice": row_of("DT_VoiceSets"),
        "NameMinLength": NAME_LENGTH,
        "NameMaxLength": NAME_LENGTH,
        "bAllowCustomPronouns": ("bool",),
        "CustomPronounMaxLength": NAME_LENGTH,
        "HeightMinCm": HEIGHT_CM,
        "HeightMaxCm": HEIGHT_CM,
        "BaseHeightCm": HEIGHT_CM,
        "VoicePitchMaxSemitones": ("num", 0, 4),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Character/DT_AppearanceColors.csv": {
        "Version": VERSION,
        "Palette": ("enum", PALETTES),
        "DisplayName": ("text",),
        "ColorHex": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Character/DT_AppearanceParts.csv": {
        "Version": VERSION,
        "Slot": ("enum", SLOTS),
        "DisplayName": ("text",),
        "Mesh": ("asset", "SK"),
        "ColorPalette": ("enum", ["None"] + PALETTES),
        "DefaultColor": row_of("DT_AppearanceColors"),
        "Sleeves": ("enum", SLEEVES),
        "Notes": MAY_BE_BLANK,
    },
    "Character/DT_LookPresets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "CombinedMesh": ("asset", "SK"),
        **{slot: row_of("DT_AppearanceParts", none=slot not in REQUIRED_SLOTS) for slot in SLOTS},
        "SkinTone": row_of("DT_AppearanceColors"),
        "HairColor": row_of("DT_AppearanceColors"),
        "EyeColor": row_of("DT_AppearanceColors"),
        "TopColor": row_of("DT_AppearanceColors"),
        "BottomColor": row_of("DT_AppearanceColors"),
        "ShoesColor": row_of("DT_AppearanceColors"),
        "Height": SHARE,
        "Frame": SHARE,
        "Build": SHARE,
        "Notes": MAY_BE_BLANK,
    },
    "Character/DT_VoiceSets.csv": {
        "Version": VERSION,
        "DisplayName": ("text",),
        "VoiceCard": ("text",),
        "VoiceAsset": ("asset", "DA"),
        "Notes": MAY_BE_BLANK,
    },
    "Character/DT_BodySliders.csv": {
        "Version": VERSION,
        "Group": ("enum", ["Body", "Face"]),
        "DisplayName": ("text",),
        "LowLabel": ("text",),
        "HighLabel": ("text",),
        "DefaultValue": SHARE,
        "Notes": MAY_BE_BLANK,
    },
})
# The world past the one-room demo, explained in Data/World/README.md. Map columns are in
# meters from apartment 4B, which is the center of the map: X is east and Y is south.
TABLES.update({
    "World/DayLight/DT_DayLight.csv": {
        "SunAltitude": ("num", -90, 90),
        "SunLux": ("num", 0, 200),
        "SunKelvin": ("num", 1700, 15000),
        "CloudSunLeft": ("num", 0, 1),
        "MoonLux": ("num", 0, 5),
        "MoonKelvin": ("num", 1700, 15000),
        "SkyScale": ("num", 0, 10),
        "WindowLumens": ("num", 0, 5000),
        "WindowKelvin": ("num", 1700, 15000),
        "CloudWindowLeft": ("num", 0, 1),
        "StreetLamps": ("num", 0, 1),
    },
})

TABLES.update({
    "World/DT_Districts.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Place": row_of("DT_Backgrounds", none=False, any_time=True),
        "PatrolAgency": ("enum", CASE_AGENCIES[1:]),
        "WhatFor": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "World/DT_Blocks.csv": {
        "Release": RELEASE,
        "WalkRelease": RELEASE,
        "District": row_of("DT_Districts", none=False),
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
        "Notes": MAY_BE_BLANK,
    },
    "World/DT_Places.csv": {
        "Release": RELEASE,
        "EnterRelease": RELEASE_OR_NEVER,
        "Block": row_of("DT_Blocks", any_time=True),   # a set such as the county jail may open before the block around it
        "DisplayName": ("text",),
        "Kind": ("enum", PLACE_KINDS),
        "OpenHour": ("int", 0, 23),
        "CloseHour": ("int", 0, 24),
        "Contact": row_of("DT_Contacts", any_time=True),
        "Agency": ("enum", CASE_AGENCIES),
        "bProtected": ("bool",),
        "XM": MAP_METERS,
        "YM": MAP_METERS,
        "WhatFor": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "World/DT_Properties.csv": {
        "Release": RELEASE,
        "Block": row_of("DT_Blocks", none=False, any_time=True),   # check_world says when: the demo's room comes before its block
        "DisplayName": ("text",),
        "Kind": ("enum", PROPERTY_KINDS),
        "Tenure": ("enum", TENURES),
        "BuyRelease": RELEASE_OR_NEVER,
        "PriceFrom": ("enum", PRICE_SOURCES),
        "Grant": ("name",),
        "FrontType": ("name",),
        "Place": row_of("DT_Places"),
        "RentPerWeekUSD": ("num", 0, 100000),
        "UpfrontUSD": ("num", 0, 1000000),
        "PriceUSD": ("num", 0, 10000000),
        "UpkeepPerWeekUSD": ("num", 0, 100000),
        "bMortgage": ("bool",),
        "FloorAreaM2": ("num", 1, 100000),
        "GrowTier": ("int", 0, 5),
        "PlantSpots": ("int", 0, 10000),
        "PlantSpotsWired": ("int", 0, 10000),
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
        "Notes": MAY_BE_BLANK,
    },
    "World/DT_PropertyRules.csv": {
        "Release": ("enum", CASE_RELEASES),
        "BillHour": HOUR,
        "DepositPercent": PERCENT,
        "LateFeeAfterDays": ("int", 0, 365),
        "LateFeeUSD": MONEY,
        "RentNoticeAfterDays": ("int", 1, 365),
        "RentOutAfterDays": ("int", 1, 365),
        "LoanNoticeAfterDays": ("int", 1, 365),
        "LoanOutAfterDays": ("int", 1, 365),
        "RefusedWeeks": ("int", 0, 520),
        "SearchesToLose": ("int", 2, 100),
        "DownPaymentPercent": PERCENT,
        "LoanYears": ("int", 1, 50),
        "LoanInterestPercent": ("num", 0, 50),
        "LoanPaymentPercent": ("num", 1, 100),
        "ProvenWeeks": ("int", 1, 104),
        "LoanContact": row_of("DT_Contacts"),
        "SellAfterWeeks": ("int", 0, 520),
        "SellFeePercent": PERCENT,
        "ForeclosurePercent": PERCENT,
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
})
# The invented names and the words on the walls (docs/world/town-guide.md). check_signs() has their rules.
BRANDS = "World/DT_Brands.csv"
SIGNS = "World/DT_Signs.csv"
BRAND_KINDS = ["Product", "Service", "Shop", "Bank", "News"]
# How many letters fit on each kind of sign, so the words can be read from the sidewalk.
SIGN_LETTERS = {"ShopSign": 32, "Painted": 32, "Window": 45, "Notice": 50, "Poster": 40}
SMALL_LETTERS = 70
NO_SIGN_NEEDED = ["Transit", "Home", "Crossing"]   # kinds of place that nobody hangs a name over
PHONE = re.compile(r"\b\d{3}-\d{4}\b")
MADE_UP_PHONE = re.compile(r"555-01\d\d")   # the numbers kept for fiction, so nobody real gets a call
TABLES.update({
    BRANDS: {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Kind": ("enum", BRAND_KINDS),
        "Sells": ("text",),
        "Slogan": ("text",),
        "Place": row_of("DT_Places", any_time=True),   # a shop can be on the radio before you can stand outside it
        "CheckedOn": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    SIGNS: {
        "Release": RELEASE,
        "ComesDown": RELEASE_OR_NEVER,
        "Block": row_of("DT_Blocks"),
        "Place": row_of("DT_Places"),
        "Brand": row_of("DT_Brands"),
        "Kind": ("enum", list(SIGN_LETTERS)),
        "Text": ("text",),
        "SmallText": MAY_BE_BLANK,
        "Where": ("text",),
        "Notes": MAY_BE_BLANK,
    },
})
# Look columns that name a color, and the palette each must come from.
LOOK_COLORS = {"SkinTone": "Skin", "HairColor": "Hair", "EyeColor": "Eyes",
               "TopColor": "Clothing", "BottomColor": "Clothing", "ShoesColor": "Clothing"}
HEX_COLOR = re.compile(r"^[0-9A-Fa-f]{6}$")
PRONOUN_FORMS = ["Subject", "Object", "PossessiveAdjective", "PossessivePronoun", "Reflexive"]

# Rival crews and territory (Data/Rivals, docs/design/rivals.md). Their links and design rules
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
        "Place": row_of("DT_Places"),
        "PlayerText": ("text",),
        "SignatureMove": row_of("DT_RivalMoves", none=False),
        "MaxStep": row_of("DT_RivalSteps", none=False, any_time=True),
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
        "Notes": MAY_BE_BLANK,
    },
    "Rivals/DT_RivalBlocks.csv": {
        "Release": RELEASE,
        "Crew": row_of("DT_RivalCrews", none=False),
        "Block": row_of("DT_Blocks", none=False),
        "StartSharePercent": PERCENT,
        "PostedPoints": ("num", 0, 10),
        "bHome": ("bool",),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Rivals/DT_RivalMoves.csv": {
        "Release": RELEASE,
        "Who": ("enum", WHO_ACTS),
        "MinStep": row_of("DT_RivalSteps", none=False),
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
        "VictimEvidence": row_of("DT_CaseEvidence", "DT_RivalEvidence"),
        "VictimStrength": ("num", 0, 100),
        "OwnEvidence": row_of("DT_CaseEvidence", "DT_RivalEvidence"),
        "OwnStrength": ("num", 0, 100),
        "BlockHeat": PERCENT,
        "StandingIfTraced": row_of("DT_RivalStanding"),
        "TraceChance": SHARE,
        "bNeedsSecondKey": ("bool",),
        "Counter": ("text",),   # never blank: every move needs something the player can do about it
        "Sign": ("text",),      # never blank: what the player notices the day before
        "PlayerSees": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Rivals/DT_RivalDeals.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Offer": ("text",),
        "OfferedBy": ("enum", WHO_ACTS),
        "FromStep": row_of("DT_RivalSteps", none=False, any_time=True),
        "MinRespect": PERCENT,
        "MaxGrudge": PERCENT,
        "bPaysCrewTax": ("bool",),
        "ShareCapPercent": PERCENT,
        "ShareCapSlackPercent": PERCENT,
        "OverCapDays": ("int", 2, 365),   # at least one day to pull back
        "UpfrontUSD": MONEY,
        "LastsDays": ("int", 1, 365),
        "GrudgeAtSigning": POINTS,
        "GrudgePerDay": ("num", -10, 10),
        "RespectPerWeek": ("num", -20, 20),
        "MeetingsPerWeek": ("num", 0, 7),
        "BreakGrudge": POINTS,
        "BreakRespect": POINTS,
        "bNeedsSecondKey": ("bool",),
        "Notes": MAY_BE_BLANK,
    },
    "Rivals/DT_RivalStanding.csv": {
        "Release": RELEASE,
        "GrudgeChange": POINTS,
        "RespectChange": POINTS,
        "EveryDays": ("int", 0, 365),
        "WhoHears": ("enum", ["Crew", "Everyone"]),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
    "Rivals/DT_TurfRules.csv": {
        "Release": RELEASE,
        "SalesWindowDays": ("int", 1, 60),
        "FadeClock": ("enum", ["InGame", "Real"]),
        "ShopAroundPercentPerDay": PERCENT,
        "PricePower": ("num", 0, 10),
        "ReliabilityPower": ("num", 0, 10),
        "ReachStartPercent": PERCENT,
        "ReachDays": ("int", 1, 365),
        "StartingReliability": SHARE,
        "RememberedVisits": ("int", 1, 1000),
        "LoyalTrust": PERCENT,
        "StrikesToLeave": ("int", 2, 10),       # never 1: nobody leaves without a warning
        "StrikeDays": ("int", 1, 365),
        "AwayDays": ("int", 1, 365),
        "SecondChanceDays": ("int", 1, 365),
        "PresenceSharePercent": PERCENT,
        "PostedPointsForFull": ("num", 0.5, 20),
        "RespectSharePercent": PERCENT,
        "ToleratedSharePercent": PERCENT,
        "ToleranceRisePointsPerWeek": ("num", 0, 20),
        "GrudgePerPointPerDay": ("num", 0, 10),
        "GrudgeFadePerDay": ("num", 0, 10),
        "RespectFadePerWeek": ("num", 0, 20),
        "StepDownGrudge": PERCENT,
        "DecisionHour": ("int", 0, 23),
        "HostileMovesPerWeek": ("int", 0, 7),
        "PlayersPerExtraMove": ("int", 1, 50),
        "WarningSignDays": ("int", 1, 7),       # never 0: every move has a sign first
        "QuietMinutesAfterLoading": ("int", 1, 60),
        "SignatureTimes": ("num", 1, 100),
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
        "Notes": MAY_BE_BLANK,
    },
})

# While you're away (Data/Away, docs/mechanics/13-while-youre-away.md): community servers, from Update 4. The limits are
# the ones in Public/Away/AwayModelColumns.h.
TABLES.update({
    "Away/DT_AwayRules.csv": {
        "Release": RELEASE,
        "PaperRaids": ("int", 0, 1),
        "FullSearchIfSignedOnline": ("int", 0, 1),
        "OfflineAfterMinutes": ("num", 1, 59),
        "RunWindowDays": ("num", 1, 60),
        "RegularsWaitDays": ("num", 0, 60),
        "RegularsDriftPercentPerDay": PERCENT,
        "RegularsDriftMostPercent": ("num", 0, 99),
        "WinBackTimes": ("num", 1, 10),
        "TurfHalfLifeDays": ("num", 1, 365),
        "VacationMostDays": ("int", 1, 365),
        "VacationCooldownDays": ("num", 0, 365),
        "DormantAfterDays": ("num", 1, 365),
        "WarrantWaitHours": ("num", 1, 168),
        "LoginGraceMinutes": ("num", 0, 120),
        "LogOffArrestSeconds": ("num", 0, 3600),
        "SecureCashUSD": MONEY,
        "SecureBags": ("int", 0, 100),
        "Notes": MAY_BE_BLANK,
    },
})

# The invented product line (Data/Products, docs/design/products.md). Links and design rules are in
# check_products() below; Tools/products.py plays the numbers.
DEPUTY_SPOT = row_of("DT_DeputySpots", none=False)
TABLES.update({     # the one-hour deputy test
    "Law/DT_InvestigatorRules.csv": {
        "Release": RELEASE,
        "AssignAtMoneyStrength": ("num", 0.1, 1000),
        "DrugThinBelow": ("num", 0, 1000),
        "RecordsDays": ("int", 1, 60),
        "AnswerDays": ("int", 1, 60),
        "LookbackWeeks": ("int", 1, 26),
        "MinUnexplainedUSD": ("num", 0.01, 1000000000),
        "AccountantFeeUSD": ("num", 0, 1000000000),
        "AccountantExplainsPercent": ("num", 0, 100),
        "SettleTaxPercent": ("num", 0, 100),
        "SettlePenaltyPercent": ("num", 0, 100),
        "FindingUnitUSD": ("num", 0.01, 1000000000),
        "CooldownDays": ("int", 0, 365),
        "Notes": MAY_BE_BLANK,
    },
    "Deputy/DT_DeputyRules.csv": {
        "CaseRules": row_of("DT_CaseRules", none=False),
        "CustodyRules": row_of("DT_CustodyRules", none=False),
        "Shifts": ("int", 1, 10),
        "BlocksPerShift": ("int", 1, 8),
        "ShiftStartHour": HOUR,
        "BlockHours": ("int", 1, 6),
        "NightNoteHour": HOUR,
        "JudgeAsksPerShift": ("int", 1, 10),
        "SearchSecondsPerBlock": ("int", 1, 600),
        "TalkPatience": ("int", 1, 10),
        "ShowCardNotice": ("int", 0, 100),
        "WarrantNightNotice": ("int", 0, 100),
        "NoticeWaryAt": ("int", 1, 1000),
        "NoticeMovesAt": ("int", 1, 1000),
        "ProductGrams": ("num", 1, 100000),
        "CashUSD": ("num", 1, 100000),
        "Notes": MAY_BE_BLANK,
    },
    "Deputy/DT_DeputyLeads.csv": {
        "How": ("enum", ["InFile", "Legwork", "Knock", "Lie"]),
        "Door": ("enum", ["2C", "1B"]),
        "Evidence": row_of("DT_CaseEvidence"),
        "Times": ("num", 0, 10),
        "Shows": ("enum", ["None", "Holds", "Clears"]),
        "bFirstBlockOnly": ("bool",),
        "bAfterClearing": ("bool",),
        "Notice": ("int", 0, 100),
        "Who": MAY_BE_BLANK,
        "WhoAge": ("int", 0, 120),
        "DisplayName": ("text",),
        "Card": ("text",),
        "FollowUp": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Deputy/DT_DeputyClaims.csv": {
        "BrokenBy": row_of("DT_DeputyLeads"),
        "Says": ("text",),
        "Caught": MAY_BE_BLANK,
        "Shrug": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Deputy/DT_DeputySpots.csv": {
        "DisplayName": ("text",),
        "Seconds": ("int", 1, 600),
        "Concealment": ("num", 0, 99),
        "bPlants": ("bool",),
        "YouDo": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Deputy/DT_DeputyHides.csv": {
        "ProductSpot": DEPUTY_SPOT,
        "PackagingSpot": DEPUTY_SPOT,
        "CashSpot": DEPUTY_SPOT,
        "MovesTo": DEPUTY_SPOT,
        "ToldBy": row_of("DT_DeputyLeads", none=False),
        "Tell": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Deputy/DT_DeputyJudge.csv": {
        "Kind": ("enum", ["Ruling", "Card"]),
        "Line": ("text",),
        "Notes": MAY_BE_BLANK,
    },
})

PRODUCT_FAMILIES = ["Plant", "Riverwork", "Cellar"]
# How a customer uses a product. Everything invented is worn, held, lit, hung, opened or watched:
# never eaten, smoked or injected (docs/design/products.md, "The rules every product keeps").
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
LAB_THING = row_of("DT_LabItems", "DT_Products", "DT_CraftItems", "DT_Equipment")
LAB_OUTPUT = row_of("DT_LabItems", "DT_Products", "DT_CraftItems", "DT_Equipment", none=False)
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
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_ProductEffects.csv": {
        "Release": RELEASE,
        "Product": row_of("DT_Products", none=False),
        "When": ("enum", EFFECT_WHEN),
        "Stat": ("enum", CUSTOMER_STATS),
        "ChangePercent": ("num", -100, 100),
        "LastsHours": ("num", 0, 168),
        "PlayerSees": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_ProductBuyers.csv": {
        "Release": RELEASE,
        "Product": row_of("DT_Products", none=False),
        "DisplayName": ("text",),
        "District": row_of("DT_Districts", none=False),
        "Place": row_of("DT_Places"),
        "Channel": ("enum", ["Delivered", "Wholesale", "Party", "Counter"]),
        "Profile": ("enum", ["Occasional", "Regular", "Heavy", "Reseller"]),
        "MinAge": ("int", 21, 100),   # content rule 5: adults only
        "Buyers": ("int", 1, 1000),
        "UnitsPerWeek": ("num", 0.01, 1000),
        "PriceTimes": ("num", 0.5, 2),
        "NewMoneyPercent": PERCENT,
        "BuysWhen": ("text",),
        "Why": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_ProductRivals.csv": {
        "Release": RELEASE,
        "Crew": row_of("DT_RivalCrews", none=False),
        "Product": row_of("DT_Products", none=False),
        "Does": ("enum", ["Supplies", "Sells", "Copies", "Taxes"]),
        "PriceTimes": ("num", 0, 2),
        "SharePercent": PERCENT,
        "Move": row_of("DT_RivalMoves"),
        "PlayerSees": ("text",),
        "YouCan": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    # The same columns as Law/DT_CaseEvidence, so a row can move there as it is.
    "Products/DT_ProductEvidence.csv": {**TABLES["Law/DT_CaseEvidence.csv"], "Release": RELEASE},
    "Products/DT_ProductListing.csv": {
        "Release": RELEASE,
        "Product": row_of("DT_Products", none=False),
        "StepOrder": ("int", 1, 20),
        "DisplayName": ("text",),
        "StartsDay": ("int", 0, 1000),
        "bLegal": ("bool",),
        "PriceTimes": TIMES,
        "DemandTimes": TIMES,
        "LoudnessTimes": TIMES,
        "PlayerSees": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_ProductAging.csv": {
        "Release": RELEASE,
        "Product": row_of("DT_Products", none=False),
        "Week": ("int", 0, 520),
        "PriceTimes": TIMES,
        "BuyersSay": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_LabItems.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Kind": ("enum", ["Silt", "Starter", "Waste", "Carrier"]),
        "UnitName": ("text",),
        "SoldBy": row_of("DT_Places"),
        "PriceUSD": MONEY,
        "KeepsDays": ("int", 1, 365),
        "SizeLiters": ("num", 0.1, 500),
        "PlayerText": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_LabStations.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "SoldBy": row_of("DT_Places", none=False),
        "PriceUSD": MONEY,
        "bWithLabUnlock": ("bool",),
        "PowerWatts": ("num", 0, 100000),
        "NoiseDb": ("num", 0, 120),
        "PlayerText": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_LabRecipes.csv": {
        "Release": RELEASE,
        "Product": row_of("DT_Products"),
        "DisplayName": ("text",),
        "Station": row_of("DT_LabStations", "DT_Equipment", none=False),
        "Skill": ("enum", CRAFT_SKILLS),
        "Input1": LAB_THING,
        "Input1Amount": ("num", 0, 1000),
        "Input2": LAB_THING,
        "Input2Amount": ("num", 0, 1000),
        "Output": LAB_OUTPUT,
        "OutputAmount": ("num", 1, 1000),
        "Byproduct": LAB_THING,
        "ByproductAmount": ("num", 0, 1000),
        "WorkMinutes": ("num", 1, 600),
        "RestHours": ("num", 0, 2000),
        "PowerHours": ("num", 0, 200),
        "QualityFloor": SHARE,
        "Xp": ("num", 0, 100),
        "TaughtBy": row_of("DT_Contacts"),
        "MinSkillLevel": ("int", 0, 10),
        "SheetUSD": MONEY,
        "Favor": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_LabSteps.csv": {
        "Release": RELEASE,
        "Recipe": row_of("DT_LabRecipes", none=False),
        "StepOrder": ("int", 1, MAX_RECIPE_STEPS),
        "DisplayName": ("text",),
        "Control": ("enum", LAB_CONTROLS),
        "Target": MARK,
        "PerfectBand": MARK,
        "Window": MARK,
        "HazardBeyond": MARK,
        "Hazard": row_of("DT_LabHazards"),
        "QualityWeight": SHARE,
        "WorldShift": ("num", 0, 20),
        "bBlankOnSheet": ("bool",),
        "bCanRework": ("bool",),
        "ReworkYieldCostPercent": PERCENT,
        "Cue": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_LabHazards.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "BatchLostPercent": PERCENT,
        "HoursLost": ("num", 0, 24),
        "DamageUSD": MONEY,
        "HeatEvent": row_of("DT_HeatEvents"),
        "Evidence": row_of("DT_CaseEvidence", "DT_ProductEvidence"),
        "BecomesProduct": row_of("DT_Products"),
        "PlayerSees": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Products/DT_LabSources.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Block": row_of("DT_Blocks", none=False),
        "Crew": row_of("DT_RivalCrews"),
        "BucketsPerWeek": ("num", 0.5, 100),
        "PriceUSD": MONEY,
        "Grade": SHARE,
        "WorkMinutes": ("num", 0, 600),
        "WatchedChance": SHARE,
        "WatchedEvidence": row_of("DT_CaseEvidence", "DT_ProductEvidence"),
        "HeatEvent": row_of("DT_HeatEvents"),
        "PlayerText": ("text",),
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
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
        "Notes": MAY_BE_BLANK,
    },
})

# Running a front business (Data/Fronts, docs/design/fronts.md). Links and design rules are in check_fronts() below;
# Tools/fronts.py plays the numbers through the money code.
FRONT_FIND_PLACES = ["Drain", "Dryer", "CoinSlot", "Pocket"]
# What the investigator can see, which is what decides whether an answer holds up (Data/Fronts/README.md, "Conditions").
FRONT_CONDITIONS = ["Always", "Never", "LateCard", "AllMachinesWork", "NoOldFaults", "NoSparePile", "TableHasSoap", "ChairsBusy", "BagsOnShelf",
                    "WeekWasBusy", "WeekHadNews"]
# When each line is said, and by whom.
FRONT_MOMENTS = {
    "HonestQuiet": "Lorna", "HonestBusy": "Lorna", "Under": "Lorna", "Edge": "Lorna", "Over": "Lorna", "FarOver": "Lorna", "NoPage": "Lorna",
    "SoapPile": "Lorna", "BestWeek": "Lorna", "Asks": "Lorna", "LetterRoutine": "Letter", "LetterAudit": "Letter",
    "Arrives": "Ledbetter", "Folds": "Ledbetter", "InOrder": "Ledbetter", "Noted": "Ledbetter", "OffDuty": "Ledbetter",
}
CHORE_SECONDS = ("int", 1, 300)
TABLES.update({
    "Fronts/DT_FrontRules.csv": {
        "Release": RELEASE,
        "SpendPerVisitUSD": PRICE,
        "MachinesPerVisit": ("int", 1, 10),
        "HoursPerVisit": ("int", 1, 12),
        "StartWordPercent": PERCENT,
        "WordMoveShare": SHARE,
        "WordUntendedPercent": PERCENT,
        "WordPerCare": ("num", 0, 5),
        "WordLostPerWalkout": ("num", 0, 5),
        "WordPerTableBox": ("num", 0, 5),
        "AttendantCare": PERCENT,
        "CareFadePerDay": PERCENT,
        "BrokenAtStart": ("int", 0, 1000),
        "NewFaultsPerWeek": ("num", 0, 7),
        "AttendantFixDays": ("int", 1, 28),
        "BoxPriceUSD": PRICE,
        "MostBoxesAnOrder": ("int", 1, 100),
        "TableBoxes": ("int", 0, 100),
        "TableTakenPerDay": ("int", 0, 100),
        "EdgeFromShare": SHARE,
        "FarOverFromShare": ("num", 1, 10),
        "DownPaymentUSD": MONEY,
        "SellerSharePercent": PERCENT,
        "OffPerOldMachineUSD": MONEY,
        "ExtraHourCostUSD": MONEY,
        "WalkThereSeconds": ("int", 0, 600),
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontHours.csv": {
        "Release": RELEASE,
        "FrontType": row_of("DT_FrontRules", none=False),
        "Hour": HOUR,
        **{f"{day}Percent": PERCENT for day in WEEKDAYS},
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontChores.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Seconds": CHORE_SECONDS,
        "TimesAWeek": ("int", 1, 7),
        "CarePoints": PERCENT,
        "FixesMachines": ("int", 0, 1),
        "PartsUSD": MONEY,
        "BoxesGivenAway": ("int", 0, 100),
        "bCalms": ("bool",),
        "FindsIn": ("enum", ["None", *FRONT_FIND_PLACES]),
        "FindPercent": PERCENT,
        "Does": ("text",),
        "PlayerText": ("text",),
        "WhoElseDoesIt": ("text",),   # never blank: no chore is one only you can do for ever
        "StopsWhen": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontFaults.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Weight": ("num", 0.1, 100),
        "Seconds": CHORE_SECONDS,
        "PartUSD": MONEY,
        "RepairmanUSD": PRICE,
        "RepairmanDays": ("int", 1, 28),
        "bHoldsFind": ("bool",),
        "WhatYouSee": ("text",),
        "WhatYouDo": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontFinds.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "FoundIn": ("enum", FRONT_FIND_PLACES),
        "Regular": row_of("DT_FrontRegulars"),
        "WordIfReturned": ("num", 0, 20),
        "CashIfKeptUSD": MONEY,
        "bRepeats": ("bool",),
        "Needs": ("enum", ["None", "Pressers"]),   # Pressers: only once the rival crew knows your name
        "FindText": ("text",),
        "ReturnText": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontRegulars.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Age": ("int", 21, 100),   # content rule 5: adults only
        "DayOfWeek": ("enum", WEEKDAYS),
        "Hour": HOUR,
        "Basket": ("text",),
        "HearsAbout": row_of("DT_FrontWeeks", none=False),
        "FoldOne": ("text",),
        "FoldTwo": ("text",),
        "FoldThree": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontWeeks.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Weight": ("num", 0.1, 100),
        "VisitsPercent": ("num", 0, 300),
        "HeardFrom": row_of("DT_FrontRegulars"),
        "HeardLine": MAY_BE_BLANK,
        "RoomLooks": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontLines.csv": {
        "Release": RELEASE,
        "Speaker": ("enum", sorted(set(FRONT_MOMENTS.values()))),
        "Moment": ("enum", list(FRONT_MOMENTS)),
        "Line": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontVisitRules.csv": {
        "Release": RELEASE,
        "OfficeName": ("text",),
        "VisitorName": ("text",),
        "FirstVisitWeek": ("int", 1, 52),
        "RoutineEveryWeeks": ("int", 1, 52),
        "LetterAfterDays": ("int", 0, 28),
        "VisitAfterLetterDays": ("int", 1, 28),   # never 0: a visit is always announced
        "LeastWeeksBetween": ("int", 1, 52),
        "VisitHour": HOUR,
        "QuestionsToYou": ("int", 0, 10),
        "QuestionsToAttendant": ("int", 0, 10),
        "GoodAnswerShare": SHARE,
        "CaughtLieShare": SHARE,
        "SparePileBoxes": ("int", 0, 1000),
        "ChairsBusyFrom": ("int", 1, 100),
        "BusyWeekPercent": PERCENT,
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontVisit.csv": {
        "Release": RELEASE,
        "Order": ("int", 1, 100),
        "DisplayName": ("text",),
        "Seconds": CHORE_SECONDS,
        "Reads": ("enum", ["Nothing", "Hours", "Machines", "Supplies", "Customers", "Books", "Sheet"]),
        "WhatHeDoes": ("text",),
        "WhatYouCanDo": ("text",),   # never blank: there's always something to do about it
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontQuestions.csv": {
        "Release": RELEASE,
        "AsksAbout": ("enum", ["Hours", "Machines", "Supplies", "Customers", "Books"]),
        "AskedOf": ("enum", ["You", "Attendant"]),
        "Question": ("text",),
        "TrueAnswer": ("text",),
        "TrueHelpsWhen": ("enum", FRONT_CONDITIONS),
        "Story": MAY_BE_BLANK,
        "StoryHoldsWhen": ("enum", FRONT_CONDITIONS),
        "GivenAwayLine": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    "Fronts/DT_FrontUpgrades.csv": {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "PriceUSD": PRICE,
        "VisitsPercentAdded": ("num", 0, 50),
        "UncountedPointsAdded": ("num", -100, 100),
        "WeeklyCostUSD": MONEY,
        "Saves": ("text",),       # the three questions of docs/mechanics/08-hours-in-the-day.md: what it saves,
        "AlsoCosts": ("text",),   # what it costs besides money,
        "FailsAs": ("text",),     # and how it fails
        "PlayerText": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    # Fronts from later releases, waiting in DT_FrontTypes' own columns: a row moves there when its release is built.
    "Fronts/DT_FrontPlans.csv": {"Release": RELEASE, **TABLES["Money/DT_FrontTypes.csv"]},
})

TABLES.update({     # the night sky (Source/FeloniousActivity/Public/World/NightSky.h)
    "World/Sky/DT_SkyStars.csv": {
        "Direction": ("vector",),
        "Magnitude": ("num", -2, 8),
        "Color": ("color",),
    },
    "World/Sky/DT_SkyFigures.csv": {
        "DisplayName": ("text",),
        "Nickname": MAY_BE_BLANK,
        "bJoke": ("bool",),
        "Segments": ("vectors",),
    },
    "World/Sky/DT_SkySettings.csv": {
        "NorthYaw": ("num", -180, 180),
        "TurnSpeed": ("num", 0, 1000),
        "StarBrightness": ("num", 0, 50),
        "StarRefMagnitude": ("num", -2, 8),
        "StarContrast": ("num", 0, 1),
        "StarRadius": ("num", 0.01, 2),
        "FaintestMagnitude": ("num", 0, 8),
        "Twinkle": ("num", 0, 1),
        "MilkyWayBrightness": ("num", 0, 10),
        "MilkyWayContrast": ("num", 0.2, 3),
        "CityGlow": ("num", 0, 5),
        "CloudSpeed": ("num", 0, 1),
        "MoonDiameter": ("num", 0.1, 20),
        "MoonBrightness": ("num", 0, 10),
        "ShootingStarSeconds": ("num", 0, 3600),
        "RevealSeconds": ("num", 0, 60),
        "RevealDegrees": ("num", 0, 90),
        "EngineBrightness": ("num", 0, 100),
        "Note": MAY_BE_BLANK,
    },
})

# The settings screen and sound captions (Data/UI, docs/demo/settings-and-accessibility.md).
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
        "Notes": MAY_BE_BLANK,
    },
    "UI/DT_SettingOptions.csv": {
        "Version": VERSION,
        "Setting": row_of("DT_Settings", none=False, any_time=True),
        "Value": ("text",),              # one word or number: check_settings
        "DisplayName": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "UI/DT_SoundCaptions.csv": {
        "Version": VERSION,
        "Caption": ("text",),
        "SoundGroup": ("enum", SOUND_GROUPS),
        "Sound": ("name",),
        "SeenAs": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    "UI/DT_ScreenText.csv": {
        "Version": VERSION,
        "Kind": ("enum", ["Verb", "Reason", "Hint", "Screen", "Tip"]),
        "Text": ("text",),
        "Notes": MAY_BE_BLANK,
    },
})

# Names a player may not give their product (version one, feature 10), and the nudges for a
# player who stalls (docs/demo/first-ten-minutes.md). The name check itself is NameSim, in
# Plugins/FeloniousSim/Source/FeloniousSim/Public/Naming/ProductName.h: REFUSED_MATCHES are
# its EMatch, and CONTAINS_KEY_MIN is its ContainsKeyMin.
REFUSED_NAMES = "Core/DT_RefusedNames.csv"
REFUSED_MATCHES = ["Whole", "Contains"]
REFUSED_KINDS = ["Brand", "Own"]
CONTAINS_KEY_MIN = 6
ONBOARDING = "Core/DT_Onboarding.csv"
ONBOARDING_CLOCKS = ["RealSeconds", "GameMinutes", "Phone", "Door"]
ONBOARDING_PLAYS = ["OncePerDay", "OncePerQuietStretch", "UntilDone"]
# What can start a step's timer, besides the step before it.
ONBOARDING_STARTS = ["Awake", "NothingPending", "NightStart", "TextArrives", "Knock"]
# The steps version one's first ten minutes teach. The prototype and the session log use these names.
ONBOARDING_STEPS = ["OpenCloset", "FillPot", "PlantSeed", "FirstWatering", "SkipQuiet", "GoToBed", "ReadText", "AnswerDoor"]
TABLES.update({
    REFUSED_NAMES: {
        "Refused": ("text",),
        "Match": ("enum", REFUSED_MATCHES),
        "Kind": ("enum", REFUSED_KINDS),
        "Version": VERSION,
        "Notes": MAY_BE_BLANK,
    },
    ONBOARDING: {
        "Version": VERSION,
        "Order": ("int", 1, 99),
        "CompletesOn": ("event",),
        "StartsAfter": ("name",),
        "Clock": ("enum", ONBOARDING_CLOCKS),
        "StallFor": ("num", 0, 3600),
        "Plays": ("enum", ONBOARDING_PLAYS),
        "NudgeTarget": ("name",),
        "NudgeSound": ("name",),
        "NudgeMotion": ("name",),
        "Notes": MAY_BE_BLANK,
    },
})

problems = []
notes = []
tables_read = {}      # what read_tables() found: "Economy/DT_Bills.csv" -> its Table


# The soundscape: what plays when (docs/audio/README.md). Every sound belongs to one of
# the five groups the settings menu has a volume slider for.
SOUND_KINDS = ["Loop", "Spot", "Cue"]
SOUND_WEATHER = ["Any", "Dry", "Rain", "Storm"]
SOUNDSCAPE = "Audio/DT_Soundscape.csv"
STUDIO_LAYOUT = ROOT / "docs" / "level" / "studio-layout.csv"
ART = ROOT / "SourceArt"
SOUND_SOURCES = ART / "Audio"
TABLES[SOUNDSCAPE] = {
    "Version": VERSION,
    "Kind": ("enum", SOUND_KINDS),
    "SoundGroup": ("enum", SOUND_GROUPS),
    "Sound": ("asset", "SW", "MS"),
    "Takes": ("int", 1, 9),
    "Place": ("name",),
    "FromHour": ("num", 0, 24),
    "ToHour": ("num", 0, 24),
    "Weather": ("enum", SOUND_WEATHER),
    "MinTension": ("int", 0, 3),
    "MaxTension": ("int", 0, 3),
    "StartsOn": ("event",),
    "HushedBy": ("event",),
    "HushSeconds": ("num", 0, 600),
    "MinGapSeconds": ("num", 0, 3600),
    "MaxGapSeconds": ("num", 0, 3600),
    "FadeSeconds": ("num", 0, 60),
    "Volume": SHARE,
    "bNeedsPower": ("bool",),
    "bUpClose": ("bool",),
    "Notes": MAY_BE_BLANK,
}
# The sound numbers that aren't one row of the soundscape (Audio/SoundscapeModel.h).
TABLES["Audio/DT_SoundRules.csv"] = {
    "Version": VERSION,
    "LampHumOpenTimes": ("num", 1, 10),
    "HallwayOpenTimes": ("num", 1, 10),
    "HushFadeSeconds": ("num", 0, 0.5),
    "PoliceRadioDelaySeconds": ("num", 0, 10),
    "KnockLouderAfterSeconds": ("num", 1, 300),
    "KnockLastSeconds": ("num", 1, 300),
    "CaptionSeconds": ("num", 0.5, 30),
    "CaptionLines": ("int", 1, 6),
    "DuckTo": SHARE,
    "DuckInSeconds": ("num", 0, 2),
    "DuckOutSeconds": ("num", 0, 10),
    "BackgroundNearCm": ("num", 0, 2000),
    "BackgroundFadeCm": ("num", 1, 5000),
    "HandNearCm": ("num", 0, 2000),
    "HandFadeCm": ("num", 1, 5000),
    "Notes": MAY_BE_BLANK,
}
# The sounds of your own hands and the things you use (Audio/RoomSoundsComponent.h).
HAND_SOUNDS = "Audio/DT_HandSounds.csv"
TABLES[HAND_SOUNDS] = {
    "Version": VERSION,
    "SoundGroup": ("enum", SOUND_GROUPS),
    "Sound": ("asset", "SW", "MS"),
    "Takes": ("int", 1, 9),
    "Volume": SHARE,
    "Notes": MAY_BE_BLANK,
}

# The plant and crafting numbers (Data/Growing, Data/Crafting). The structs in the plugin say what each one does.
RATE = ("num", 0, 50)        # a change per day at its worst or best
MOISTURE = ("num", 0, 0.95)  # the share of a bud that is water
HOURS = ("num", 0, 24)
SPREAD = SHARE               # how far a trait varies between two seeds: 0.25 is about a quarter
TABLES.update({
    "Growing/DT_PlantStrains.csv": {
        "DisplayName": ("text",),
        "FloweringType": ("enum", ["Photoperiod", "Autoflower"]),
        "GerminationDays": ("num", 0.1, 30),
        "SeedlingDays": ("num", 0.5, 60),
        "VegDays": ("num", 0.5, 180),
        "FloweringDays": ("num", 5, 200),
        "RipeWindowDays": ("num", 0.5, 60),
        "FrameGrowthPerDay": ("num", 0.01, 3),
        "HeightAtFullFrameCm": ("num", 5, 500),
        "MaxDryYieldGrams": ("num", 1, 5000),
        "PotencyPercent": ("num", 0, 40),
        "AromaPotential": PERCENT,
        "Stability": PERCENT,
        "Hardiness": PERCENT,
        "WaterUsePerGameDay": ("num", 0, 5),
        "FeedUsePerGameDay": ("num", 0, 5),
    },
    "Growing/DT_PlantRules.csv": {
        "BiologySpeed": ("num", 0.1, 100),
        "StartWater": SHARE,
        "StartFeed": ("num", 0, 5),
        "SeedlingStartFrame": ("num", 0.001, 0.5),
        "WaterWiltPoint": SHARE,
        "WaterComfortMin": SHARE,
        "WaterComfortMax": SHARE,
        "WaterSoggyScore": SHARE,
        "SoggyAverageGameHours": ("num", 1, 240),
        "SoilDryingPerGameDay": ("num", 0, 5),
        "FlushFeedLoss": SHARE,
        "FeedStarvedScore": SHARE,
        "FeedComfortMin": ("num", 0.001, 5),
        "FeedComfortMax": ("num", 0.001, 5),
        "FeedBurnMax": ("num", 0.001, 10),
        "FeedUseMultiplier": ("num", 0, 10),
        "FeedPerCapful": ("num", 0, 10),
        "VegLightHours": ("num", 1, 24),
        "FlowerLightHours": ("num", 1, 24),
        "FlowerTriggerLightHours": HOURS,
        "LightStarvationBelow": SHARE,
        "LowLightStretch": ("num", 0, 3),
        "BrokenNightsToMaleFlowers": ("num", 0, 30),
        "UnstableStrainNightShare": SHARE,
        "GoodNightFade": ("num", 0, 5),
        "MaleFlowersOpenGameDays": ("num", 0, 30),
        "FullNightTroubleBudGrowth": SHARE,
        "OpenMaleFlowersBudGrowth": SHARE,
        "RoomLightLevel": ("num", 0, 0.01),
        "StressThreshold": ("num", 0.01, 1),
        "DamageThreshold": SHARE,
        "StressGainPerGameDay": RATE,
        "StressRecoveryPerGameDay": RATE,
        "HealthLossPerGameDay": RATE,
        "HealthRecoveryPerGameDay": RATE,
        "PotencyScorePerPercent": ("num", 0, 20),
        "EarlyHarvestPotency": SHARE,
        "OverripePotencyLossPerDay": SHARE,
        "AmberPotencyLoss": SHARE,
        "RipeBudGrowthLoss": SHARE,
        "RipeningSpreadGameHours": ("num", 0, 48),
        "HairsTurnRipeness": ("num", 0, 2),
        "HairsBrownRipeness": ("num", 0, 2),
        "HairsSpreadGameHours": ("num", 0, 48),
        "PotencyStressPenalty": SHARE,
        "PotencyLowLightPenalty": SHARE,
        "AromaCareWeight": SHARE,
        "LookTrimWeight": SHARE,
        "DefaultTrimQuality": SHARE,
        "WetMoisture": MOISTURE,
        "DryMoisture": MOISTURE,
        "MinMoisture": MOISTURE,
        "IdealDryDays": ("num", 0.1, 60),
        "HarshDryDays": ("num", 0, 60),
        "MoldDryDays": ("num", 0.1, 120),
        "FastDryAromaKeep": SHARE,
        "OverDryAromaLossPerDay": SHARE,
        "DrySmoothness": PERCENT,
        "SellableMaxMoisture": MOISTURE,
        "JarActivityAtDry": SHARE,
        "JarActivityPerMoisture": ("num", 0, 20),
        "JarMoldActivity": SHARE,
        "JarDryActivity": SHARE,
        "RoomMoisture": MOISTURE,
        "BurpExchange": SHARE,
        "CureSmoothnessMax": PERCENT,
        "CureHalfDays": ("num", 0.1, 120),
        "DryJarAromaLossPerDay": SHARE,
        "MoldSafetyLossPerDay": PERCENT,
        "RailDryingSpeed": ("num", 0.1, 10),
        "UsualHarvestGrams": ("num", 0, 10000),
        "FatBudDrying": ("num", 0, 0.9),
        "TouchingMoldPerDay": ("num", 0, 10),
        "SnapDays": ("num", 0, 60),
        "JarDryingPace": SHARE,
        "DampJarMoldPace": SHARE,
        "SweatAtSnap": ("num", 0, 20),
        "SweatRisePerDay": ("num", 0, 24),
        "SweatAirPerDay": ("num", 0, 24),
        "SweatAromaLossPerDay": SHARE,
        "LidOffAromaLossPerDay": SHARE,
        "SmellAtRipe": ("num", 0, 10),
        "SmellVegFactor": SHARE,
        "WeightPotency": ("num", 0, 100),
        "WeightAroma": ("num", 0, 100),
        "WeightLook": ("num", 0, 100),
        "WeightSmoothness": ("num", 0, 100),
        "WeightSafety": ("num", 0, 100),
        "WeightConsistency": ("num", 0, 100),
        "GradeExoticMin": PERCENT,
        "GradeLoudMin": PERCENT,
        "GradeGoodMin": PERCENT,
        "GradeMidsMin": PERCENT,
    },
    "Growing/DT_GrowRoomRules.csv": {
        "Version": VERSION,
        "bGrowProblems": ("bool",),
        "OutsideTempC": ("num", 0, 45),
        "OutsideHumidity": SHARE,
        "RoomCubicMeters": ("num", 0, 1000),
        "HeatLossShut": ("num", 0, 1000),
        "HeatLossOpen": ("num", 0, 1000),
        "HeatHeld": ("num", 0, 1000),
        "AirSwapsShut": ("num", 0, 200),
        "AirSwapsOpen": ("num", 0, 200),
        "AirSwapsPerCoolingWatt": ("num", 0, 10),
        "FullAirflow": ("num", 0, 100),
        "PotLiters": ("num", 0, 200),
        "SoilDryingKpa": ("num", 0, 10),
        "SoilDryingLeast": SHARE,
        "SoilDryingMost": ("num", 0, 10),
        "BudDryingKpa": ("num", 0, 10),
        "StillAirDrying": SHARE,
        "ProblemPressure": ("num", 0, 5),
        "ProblemSpeed": ("num", 0, 5),
        "HardinessHelps": SHARE,
        "StressHelps": ("num", 0, 5),
        "StartPh": ("num", 0, 9),
        "PhLow": ("num", 0, 9),
        "PhHigh": ("num", 0, 9),
        "PhLockoutSpan": ("num", 0, 5),
        "TapWaterPh": ("num", 0, 9),
        "GoodWaterPh": ("num", 0, 9),
        "PhPerPot": SHARE,
        "PhDropPerFeed": ("num", 0, 5),
        "ResidueFadePerDay": ("num", 0, 5),
        "ResidueTaint": ("num", 0, 100),
        "SoakedHarvestVersion": ("int", 3, 6),
        "SoakedHarvestMoldDays": ("num", 0, 30),
        "MoldSpread": ("num", 0, 5),
        "PickOverLoss": SHARE,
        "PickOverLeaves": SHARE,
        "JarDampActivity": SHARE,
        "JarMoldPace": SHARE,
        "BadBatchSafety": PERCENT,
    },
    "Growing/DT_GrowProblems.csv": {
        "Version": ("int", 4, 6),
        "DisplayName": ("text",),
        "ShapeSign": ("enum", GROW_SIGNS),
        "LooksLike": ("text",),
        "ColorHelp": ("text",),
        "bLiving": ("bool",),
        "GrowthPerDay": ("num", 0.01, 12),
        "FadePerDay": ("num", 0.01, 12),
        "TempFromC": ("num", 0, 60),
        "TempFullC": ("num", 0, 60),
        "HumidityFrom": SHARE,
        "HumidityFull": SHARE,
        "WetSoilFrom": SHARE,
        "WetSoilFull": SHARE,
        "StillAirShare": SHARE,
        "NeedsBuds": SHARE,
        "AlwaysAround": ("num", 0, 0.2),
        "Sheds": SHARE,
        "LingersDays": ("num", 0, 100),
        "SeenFrom": ("num", 0.01, 0.9),
        "LoupeFrom": ("num", 0.01, 0.9),
        "GoneBelow": ("num", 0, 0.9),
        "CareLoss": SHARE,
        "BudLossPerDay": ("num", 0, 5),
        "HarvestMoldDays": ("num", 0, 30),
        "HarvestCareLoss": SHARE,
    },
    "Growing/DT_GrowRemedies.csv": {
        "Version": ("int", 4, 6),
        "DisplayName": ("text",),
        "Item": row_of("DT_Equipment"),
        "SpiderMites": ("num", 0, 10),
        "FungusGnats": ("num", 0, 10),
        "PowderyMildew": ("num", 0, 10),
        "BudRot": ("num", 0, 10),
        "RootRot": ("num", 0, 10),
        "WorksDays": ("num", 0, 60),
        "BudsLost": ("num", 0, 5),
        "Residue": SHARE,
        "FixesPh": SHARE,
        "CleansRoom": SHARE,
        "Notes": MAY_BE_BLANK,
    },
    "Growing/DT_GeneticsRules.csv": {
        "Version": VERSION,
        "bStrainGenetics": ("bool",),
        "bPlayerBreeding": ("bool",),
        "bTrueToType": ("bool",),
        "GerminationDaysSpread": SPREAD,
        "SeedlingDaysSpread": SPREAD,
        "VegDaysSpread": SPREAD,
        "FloweringDaysSpread": SPREAD,
        "RipeWindowDaysSpread": SPREAD,
        "FrameGrowthPerDaySpread": SPREAD,
        "HeightAtFullFrameCmSpread": SPREAD,
        "MaxDryYieldGramsSpread": SPREAD,
        "PotencyPercentSpread": SPREAD,
        "AromaPotentialSpread": SPREAD,
        "HardinessSpread": SPREAD,
        "WaterUsePerGameDaySpread": SPREAD,
        "FeedUsePerGameDaySpread": SPREAD,
        "PhenotypeNoise": ("num", 0, 0.5),
        "InbreedingVigorLoss": SHARE,
        "AutoflowerYieldShare": SHARE,
        "RegularFemaleChancePercent": PERCENT,
        "FeminizedFemaleChancePercent": PERCENT,
        "DominancePepperyCitrus": ("num", 0, 10),
        "DominanceEarthyPine": ("num", 0, 10),
        "DominanceFruityHerbal": ("num", 0, 10),
        "PollenFromFlowerProgress": SHARE,
        "SeededYieldLoss": SHARE,
        "SeededPotencyLoss": SHARE,
        "SeedsPerSeededGram": ("num", 0, 50),
        "SeedRipeDays": ("num", 0, 60),
        "CloneRootDays": ("num", 0, 60),
        "CloneSeedlingShare": SHARE,
        "CloneFatiguePerCut": SHARE,
        "MotherRecoveryPerDay": ("num", 0, 10),
        "TiredMotherVigorLoss": SHARE,
    },
    CRAFT_RULES: {
        "WindowScale": ("num", 0.1, 5),
        "HandfulGrams": ("num", 0.1, 50),
        "PinchGrams": ("num", 0.01, 5),
        "CrumbGrams": ("num", 0.001, 1),
        "GrabVariation": ("num", 0, 0.95),
        "WindowBonusPerLevel": SHARE,
        "SpeedBonusPerLevel": SHARE,
        "RevealEdgesLevel": ("int", 0, 100),
        "RevealPerfectLevel": ("int", 0, 100),
        "NotebookVersion": VERSION,
        "NotebookUsualOver": ("int", 1, 100),
        "NotebookGoodFinish": SHARE,
        "NotebookMasterMinutes": ("num", 1, 10000),
        "NotebookLoss": ("num", 0, 0.5),
    },
    STASH_RULES: {
        "Version": VERSION,
        "LitersPer100Grams": ("num", 0.1, 10),
        "LitersPer1000USD": ("num", 0.01, 10),
        "FreshDays": ("num", 0, 30),
        "FreshConcealmentPercent": PERCENT,
        "Notes": MAY_BE_BLANK,
    },
    NERVE_RULES: {
        "Version": VERSION,
        "SettleMinutes": ("num", 1, 1440),
        "FullNightHours": ("num", 1, 12),
        "Notes": MAY_BE_BLANK,
    },
    "Nerve/DT_NerveEvents.csv": {
        "Version": VERSION,
        "Event": ("event",),
        "NerveChange": ("num", -50, 50),
        "Jolt": ("num", 0, 100),
        "Notes": MAY_BE_BLANK,
    },
    "Nerve/DT_NerveBands.csv": {
        "Version": VERSION,
        "MinNerve": ("num", 0, 99),
        "Steadiness": ("num", 0.1, 1),
        "SleepRestore": ("num", 1, 100),
        "Notes": MAY_BE_BLANK,
    },
})

# The dialogue (Data/Story/README.md). Tools/story.py checks how the lines fit together, and what each channel is.
STORY_CHANNELS = ["Text", "Call", "Voicemail", "Radio", "Door", "Note", "Inspect", "Thought", "Goal", "Prompt", "Summary", "Ending"]
STORY_LINE = ("maybe", row_of("DT_StoryScenes", none=False, any_time=True))
SPEAKER = row_of("DT_Characters", none=False, any_time=True)
STORY_EVENT = ("maybe", ("event",))
TABLES.update({
    "Story/DT_Characters.csv": {
        "DisplayName": MAY_BE_BLANK,        # the narrator has none
        "ContactName": MAY_BE_BLANK,
        "Role": ("text",),
        "Age": ("maybe", ("int", 18, 120)),     # content rule 5: adults only. Blank for the narrator
        "Version": VERSION,
        "Voice": ("text",),
    },
    "Story/DT_StoryScenes.csv": {
        "Scene": ("name",),
        "Channel": ("enum", STORY_CHANNELS),
        "Speaker": SPEAKER,
        "Line": ("text",),
        "Next": STORY_LINE,
        "Choice1": MAY_BE_BLANK,
        "Choice1Next": STORY_LINE,
        "Choice2": MAY_BE_BLANK,
        "Choice2Next": STORY_LINE,
        "Choice3": MAY_BE_BLANK,
        "Choice3Next": STORY_LINE,
        "Event": STORY_EVENT,
        "Day": ("maybe", ("int", 0, 60)),
        "StartsOn": STORY_EVENT,
        "OnlyIf": STORY_EVENT,
        "Version": VERSION,
        "Note": MAY_BE_BLANK,
    },
    BARKS: {
        "Slice": SLICE,
        "Speaker": SPEAKER,
        "Situation": ("name",),
        "Channel": ("enum", STORY_CHANNELS),
        "Line": ("text",),
        "Version": VERSION,
        "Note": MAY_BE_BLANK,
    },
    "Story/DT_StoryTags.csv": {
        "Tag": ("event",),
        "DevComment": ("text",),
    },
    "Story/Tokens.csv": {
        "Meaning": ("text",),
        "FilledFrom": ("text",),
    },
})

# The story after an arrest (docs/story/caught-story.md). DT_StoryScenes and DT_Barks only know the demo's versions, so stage 2's is in
# three tables of its own. Tools/caught_story.py has the rules only it has.
CAUGHT_CAST, CAUGHT_SCENES, CAUGHT_LINES = (f"Story/DT_Caught{part}.csv" for part in ("Cast", "Scenes", "Lines"))
CAUGHT_CHANNELS = [*STORY_CHANNELS, "Talk"]      # face to face, away from the player's own door
CAUGHT_SPEAKER = row_of("DT_Characters", "DT_CaughtCast", none=False, any_time=True)
CAUGHT_LINE = ("maybe", row_of("DT_CaughtScenes", none=False, any_time=True))
CAUGHT_BUILD = ("enum", ["Smallest", "Full"])   # section 10 of docs/design/after-the-arrest.md
TABLES.update({
    CAUGHT_CAST: {
        "DisplayName": ("text",),
        "ContactName": MAY_BE_BLANK,
        "Role": ("text",),
        "Age": ("int", 18, 120),     # content rule 5: adults only
        "Release": RELEASE,
        "Voice": ("text",),
    },
    CAUGHT_SCENES: {
        "Scene": ("name",),
        "Channel": ("enum", CAUGHT_CHANNELS),
        "Speaker": CAUGHT_SPEAKER,
        "Line": ("text",),
        "Next": CAUGHT_LINE,
        "Choice1": MAY_BE_BLANK,
        "Choice1Next": CAUGHT_LINE,
        "Choice2": MAY_BE_BLANK,
        "Choice2Next": CAUGHT_LINE,
        "Choice3": MAY_BE_BLANK,
        "Choice3Next": CAUGHT_LINE,
        "Event": STORY_EVENT,
        "StartsOn": STORY_EVENT,
        "OnlyIf": STORY_EVENT,
        "Release": RELEASE,
        "Build": CAUGHT_BUILD,
        "bOnce": ("bool",),
        "Note": MAY_BE_BLANK,
    },
    CAUGHT_LINES: {
        "Speaker": CAUGHT_SPEAKER,
        "Situation": ("name",),
        "Channel": ("enum", CAUGHT_CHANNELS),
        "Line": ("text",),
        "Release": RELEASE,
        "Build": CAUGHT_BUILD,
        "Note": MAY_BE_BLANK,
    },
})

# The rival crews' story (docs/story/rival-story.md), from stage 3 on, in three tables of its own for the same reason.
# Tools/rival_story.py has the rules only it has.
RIVAL_CAST, RIVAL_SCENES, RIVAL_LINES = (f"Story/DT_Rival{part}.csv" for part in ("Cast", "Scenes", "Lines"))
RIVAL_SPEAKER = row_of("DT_Characters", "DT_RivalCast", none=False, any_time=True)
RIVAL_LINE = ("maybe", row_of("DT_RivalScenes", none=False, any_time=True))
RIVAL_STANDING = ("enum", ["Any", "Open", "Quiet", "Deal", "Trouble", "Gone"])   # how things stand between the crew and the player
TABLES.update({
    RIVAL_CAST: {
        "DisplayName": ("text",),
        "ContactName": MAY_BE_BLANK,
        "Crew": row_of("DT_RivalCrews", none=False),
        "Role": ("text",),
        "Age": ("int", 21, 120),     # content rule 5, and nobody in a crew is under 21
        "Release": RELEASE,
        "Wants": ("text",),
        "Because": ("text",),
        "Look": ("text",),
        "Voice": ("text",),
    },
    RIVAL_SCENES: {
        "Scene": ("name",),
        "Channel": ("enum", CAUGHT_CHANNELS),
        "Speaker": RIVAL_SPEAKER,
        "Line": ("text",),
        "Next": RIVAL_LINE,
        "Choice1": MAY_BE_BLANK,
        "Choice1Next": RIVAL_LINE,
        "Choice2": MAY_BE_BLANK,
        "Choice2Next": RIVAL_LINE,
        "Choice3": MAY_BE_BLANK,
        "Choice3Next": RIVAL_LINE,
        "Event": STORY_EVENT,
        "StartsOn": STORY_EVENT,
        "DaysLater": ("int", 0, 60),
        "Place": row_of("DT_Places"),
        "Standing": RIVAL_STANDING,
        "OnlyIf": STORY_EVENT,
        "Unless": STORY_EVENT,
        "Release": RELEASE,
        "bOnce": ("bool",),
        "Note": MAY_BE_BLANK,
    },
    RIVAL_LINES: {
        "Speaker": RIVAL_SPEAKER,
        "Situation": ("name",),
        "Channel": ("enum", CAUGHT_CHANNELS),
        "Line": ("text",),
        "Release": RELEASE,
        "Standing": RIVAL_STANDING,
        "Note": MAY_BE_BLANK,
    },
})

# What the crew says, from Update 2 (docs/story/crew-story.md). Tools/crew_story.py has the rules only it has.
CREW_CAST, CREW_SCENES, CREW_LINES, CREW_NAMES = (f"Story/DT_Crew{part}.csv" for part in ("Cast", "Scenes", "Lines", "Names"))
TITLES = {"Mr.", "Ms.", "Mrs.", "Dr.", "Judge", "Officer", "Detective", "Deputy", "Sheriff"}
FAMILIES = {"Marsh"}    # surnames that two people share on purpose: Billie, and her mother at the dry cleaner's
CREW_VOICE = row_of("DT_CrewCast", none=False, any_time=True)
CREW_LINE = ("maybe", row_of("DT_CrewScenes", none=False, any_time=True))
TABLES.update({
    CREW_CAST: {
        "Hire": row_of("DT_CrewHires"),             # None for a spare voice
        "DisplayName": ("text",),
        "ContactName": MAY_BE_BLANK,
        "Age": ("maybe", ("int", 18, 120)),         # content rule 5: adults only. Blank for a spare voice
        "Release": RELEASE,
        "SlipsAfter": PERCENT,                      # points of loyalty under their own start. 0 is never
        "WarmsAfter": PERCENT,                      # points over it. 0 is never
        "Role": ("text",),
        "Voice": ("text",),
        "Slips": ("text",),
    },
    CREW_SCENES: {
        "Scene": ("name",),
        "Channel": ("enum", CAUGHT_CHANNELS),
        "Speaker": row_of("DT_CrewCast", "DT_Characters", none=False, any_time=True),
        "Line": ("text",),
        "Next": CREW_LINE,
        "Choice1": MAY_BE_BLANK,
        "Choice1Next": CREW_LINE,
        "Choice2": MAY_BE_BLANK,
        "Choice2Next": CREW_LINE,
        "Choice3": MAY_BE_BLANK,
        "Choice3Next": CREW_LINE,
        "Event": STORY_EVENT,
        "StartsOn": STORY_EVENT,
        "OnlyIf": STORY_EVENT,
        "Release": RELEASE,
        "bOnce": ("bool",),
        "Note": MAY_BE_BLANK,
    },
    CREW_LINES: {
        "Speaker": CREW_VOICE,
        "Situation": ("name",),
        "Channel": ("enum", CAUGHT_CHANNELS),
        "Line": ("text",),
        "Release": RELEASE,
        "Note": MAY_BE_BLANK,
    },
    CREW_NAMES: {
        "Release": RELEASE,
        "DisplayName": ("text",),
        "Notes": MAY_BE_BLANK,
    },
})

# The radio (docs/audio/radio.md). The demo's lines are in DT_Barks with the rest of its dialogue; later stages' lines are in
# DT_RadioLines, because DT_Barks only knows the demo's versions. check_radio() has the rules.
RADIO_ITEMS = "Radio/DT_RadioItems.csv"
RADIO_LINES = "Radio/DT_RadioLines.csv"
RADIO_READERS = {"Calm": "NewsCalm", "Angry": "NewsAngry"}
# How many words fit, by what the item is. Two stories, the weather and both ends come to about 20 to 30 seconds at 170 words a minute.
RADIO_WORDS = {"Open": 20, "Close": 12, "Weather": 23, "Story": 20, "Ad": 25, "Ident": 20, "Song": 22}
# What an item can answer to: the table whose rows it names. None and Weather have no table, and StoryEvent is a tag.
RADIO_REACTS = {
    "None": None, "Weather": None, "StoryEvent": "Story/DT_StoryTags.csv",
    "HeatEvent": "Heat/DT_HeatEvents.csv", "HeatFell": "Heat/DT_HeatLevels.csv", "TrustEvent": "Economy/DT_TrustEvents.csv",
    "FrontWeek": "Fronts/DT_FrontWeeks.csv", "RivalMove": "Rivals/DT_RivalMoves.csv", "StopReason": "Road/DT_StopReasons.csv",
    "ProductListing": "Products/DT_ProductListing.csv",
}
# Things the game knows and the news can't: nobody saw them, or saying so would spoil something.
RADIO_SECRETS = {
    ("HeatEvent", "UndercoverSale"): "the player would learn from the radio who they had just sold to",
    ("RivalMove", "SpreadWord"): "it's gossip, and the player should hear it from a regular",
    ("RivalMove", "LeanOnRegular"): "it's a private offer, and only that regular can tell the player",
    ("RivalMove", "LandlordWord"): "it's a quiet word, and the inspection notice is how the player finds out",
    ("RivalMove", "PoachCrew"): "it's a private offer, and only the crew member can tell the player",
    ("RivalMove", "CallItIn"): "it's only a tip, so nothing has happened yet that anyone could report, and it would give the caller away",
}
# The same for events in the story, by how their tags start. RADIO_PUBLIC has the ones the whole neighborhood saw anyway.
RADIO_PRIVATE = {
    "Story.": "it was said between two people",
    "Customer.": "it's between the player and one regular",
    "Visitor.": "only the player knows who came to the door",
    "Room.Gift.": "it's something left in the player's own room",
}
RADIO_PUBLIC = ["Room.Gift.Tomato"]     # it won a prize
# The player hears most things from somebody first. These are the ones the radio says at once: the power is back on for everybody,
# and a checkpoint or a new law is no use to hear about late.
RADIO_AT_ONCE_TAGS = ["Power.Restored"]
RADIO_AT_ONCE = ["StopReason", "ProductListing"]
RADIO_NAMES = {"Open": "News_", "Close": "News_", "Weather": "News_", "Story": "News_", "Ad": "Ad_", "Ident": "Ident_", "Song": "Song_"}
RADIO_FIRST_VERSION = 5     # the demo version the radio arrives in
# The day's summary says these first, so the radio waits until the morning after.
RADIO_AFTER_SUMMARY = ["HeatEvent", "HeatFell", "TrustEvent"]
RADIO_SHOUT = re.compile(r"\b(?!TV\b)[A-Z]{2,}\b")
RADIO_MOST_SHOUTS = 3
TABLES.update({
    RADIO_ITEMS: {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Kind": ("enum", list(RADIO_WORDS)),
        "Station": ("enum", ["Both", *RADIO_READERS]),
        "ReactsTo": ("enum", list(RADIO_REACTS)),
        "Trigger": ("text",),
        "WaitDays": ("int", 0, 14),
        "FreshDays": ("int", 0, 30),
        "Follows": row_of("DT_RadioItems"),
        "bOnce": ("bool",),
        "bSerious": ("bool",),
        "Brand": row_of("DT_Brands"),
        "Notes": MAY_BE_BLANK,
    },
    RADIO_LINES: {
        "Speaker": SPEAKER,
        "Situation": row_of("DT_RadioItems", none=False),
        "Channel": ("enum", ["Radio"]),
        "Line": ("text",),
        "Release": RELEASE,
        "Note": MAY_BE_BLANK,
    },
})

# The phone (docs/story/phone.md): how everybody writes, and every text and voicemail that isn't an order or part of a scene.
# check_phone() has the rules.
PHONE_CONTACTS = "Phone/DT_PhoneContacts.csv"
PHONE_ITEMS = "Phone/DT_PhoneItems.csv"
PHONE_LINES = "Phone/DT_PhoneLines.csv"
PHONE_RULES = "Phone/DT_PhoneRules.csv"
PHONE_CALLS = "Custody/DT_PhoneCalls.csv"
# Who can send what. Strangers and ads are on the phone's Other list, and everybody else is on the main one.
PHONE_KINDS = {
    "Warning": ["Known"], "Tip": ["Known", "Town"], "Notice": ["Known", "Town"], "Chat": ["Known"], "WrongNumber": ["Stranger"], "Spam": ["Ad", "Known"],
}
PHONE_LIMITS = ["AnyExtra", "SameContact"]      # the two rows of DT_PhoneRules that aren't a kind
PHONE_KNOWS_NOTHING = ["Town", "Stranger", "Ad"]     # they've never heard of the player, or of anybody the player knows
PHONE_CASES = ["Sentence", "Small", "Capitals"]
PHONE_REACTS = {
    "None": None, "Weather": None, "Likes": None, "StoryEvent": "Story/DT_StoryTags.csv", "HeatEvent": "Heat/DT_HeatEvents.csv",
    "RivalStep": "Rivals/DT_RivalSteps.csv", "RivalMove": "Rivals/DT_RivalMoves.csv", "StopReason": "Road/DT_StopReasons.csv",
    "PhoneCall": PHONE_CALLS,
}
# The game knows about these before they happen, so a message about one can come some days early.
PHONE_AHEAD = [("StopReason", "ExpiredTag"), ("RivalMove", "StashRobbery")]
# What the phone never says, because something else does, or because it would spoil it.
PHONE_LEAVES = {
    ("Weather", "Storm"): "the radio is the only warning before a storm, so that listening is worth something",
    ("StopReason", "Checkpoint"): "the radio is what tells the player about the bridge, so that listening is worth something",
    ("HeatEvent", "UndercoverSale"): "the player would learn from a text who they had just sold to",
    ("RivalMove", "LandlordWord"): "it's a quiet word, and the inspection notice is how the player finds out",
    ("RivalMove", "CallItIn"): "it's only a tip, and knowing about it would give the caller away",
}
# What another table says the player hears from somebody on the phone, so there has to be a message about it.
PHONE_PROMISES = {
    ("RivalMove", "SpreadWord"): "The radio leaves it to a regular, so nobody would tell the player",
    ("RivalMove", "StashRobbery"): "A wrong number the day before is one of its signs (DT_RivalSteps)",
    ("RivalStep", "Watching"): "Kai says somebody asked about the player (DT_RivalSteps)",
    ("RivalStep", "War"): "The regulars text that they'll be back when it's over (DT_RivalSteps)",
    ("StopReason", "ExpiredTag"): "The phone reminds the player (DT_StopReasons)",
    ("StopReason", "KnownToPolice"): "People tell the player that somebody has been asking (DT_StopReasons)",
}
PHONE_FIRST_VERSION = 3     # the demo version with the voicemail page, and the first with more than orders to read
PHONE_FIRST_RELEASE = "Stage3"
PHONE_VOICE_LETTERS = 195   # one part of a voicemail
PHONE_CHOICE_LETTERS = 40
PHONE_HOME = re.compile(r"\b(Halcyon|4B|four B)\b|\{PlayerName\}", re.I)
PHONE_EVERYDAY = ["None", "Likes", "Weather"]   # what the phone can plan in the morning. Anything else happens during the day.
# Whoever the event is about is the only one who can write about it.
PHONE_ABOUT_ONE = [("RivalMove", "LeanOnRegular")]
PHONE_VISITS = [("HeatEvent", "VisitorAtNight"), ("HeatEvent", "ExtraVisitor")]     # the ones somebody at the door causes
PHONE_NEVER = {"Nadia": ("!", "an exclamation mark"), "Pruitt": ("?", "a question mark")}   # the parts of Never a program can see
PHONE_NO_COMPANY = ["Prizes"]   # the ad that never says who it's from. Every other one is a row in DT_Brands, where its name was looked up.
PHONE_COME_AGAIN = 3    # wrong numbers that can come more than once, so the one before a robbery is never the only one
# Two digits in a row are a unit or a time. More could be somebody's number, with or without the spaces, dots and brackets.
LONG_NUMBER = re.compile(r"\(?\d(?:[ .()/-]{0,2}\d){2,}")
ANY_ADDRESS = re.compile(r"\w\.[A-Za-z]")     # a letter, a dot and a letter, with no space
WEB_ADDRESS = re.compile(r"\bwww\.|https?:|\b[\w-]+\.(?:com|net|org|co|io|gov|info|biz|app|shop)\b|\S@\S", re.I)
NOT_HOME_YET = re.compile(r"\bmy (own )?place\b", re.I)    # story.py's NEVER_SAID: the room isn't called that until the player does
SENTENCE_START = re.compile(r"(?:^|[.!?]\s+)([A-Z][a-z]+)")
TABLES.update({
    PHONE_CONTACTS: {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Character": row_of("DT_Characters", "DT_RivalCast"),
        "Brand": row_of("DT_Brands"),
        "ShownAs": ("text",),
        "Kind": ("enum", ["Known", "Town", "Stranger", "Ad"]),
        "Age": ("maybe", ("int", 18, 120)),     # content rule 5: adults only
        "FromDay": ("int", 0, 60),
        "Case": ("enum", PHONE_CASES),
        "Ending": ("text",),
        "MostLetters": ("int", 40, 180),
        "MostInARow": ("int", 1, 5),
        "ReplyMinutes": ("int", 0, 120),
        "Style": ("text",),
        "Never": ("text",),
        "Notes": MAY_BE_BLANK,
    },
    PHONE_ITEMS: {
        "Version": DEMO_VERSION,
        "Release": RELEASE,
        "Kind": ("enum", list(PHONE_KINDS)),
        "Contact": row_of("DT_PhoneContacts", none=False),
        "ReactsTo": ("enum", list(PHONE_REACTS)),
        "Trigger": ("text",),
        "WaitDays": ("int", -7, 14),
        "FreshDays": ("int", 0, 30),
        "FromDay": ("int", 0, 60),
        "TimeOfDay": ("enum", ["Any", "Morning", "Evening", "Night"]),
        "Follows": row_of("DT_PhoneItems"),
        "OnlyIf": ("event",),
        "Unless": row_of("DT_Equipment"),
        "Who": ("enum", ["Anyone", "CameByToday", "Them", "NotTheirFriend"]),
        "AgainDays": ("int", 0, 365),
        "Helps": MAY_BE_BLANK,
        "Notes": MAY_BE_BLANK,
    },
    PHONE_LINES: {
        "Item": row_of("DT_PhoneItems", none=False),
        "Channel": ("enum", ["Text", "Voicemail"]),
        "Line": ("text",),
        "Next": ("maybe", row_of("DT_PhoneLines", none=False)),
        "Choice1": MAY_BE_BLANK,
        "Choice1Next": ("maybe", row_of("DT_PhoneLines", none=False)),
        "Choice2": MAY_BE_BLANK,
        "Choice2Next": ("maybe", row_of("DT_PhoneLines", none=False)),
        "Note": MAY_BE_BLANK,
    },
    PHONE_RULES: {
        "MostPerDay": ("int", 1, 10),
        "DaysBetween": ("int", 0, 30),
        "FromDay": ("int", 1, 60),
        "Buzz": ("enum", ["Full", "Soft", "None"]),
        "bCounts": ("bool",),
        "KeepDays": ("int", 0, 60),
        "Notes": MAY_BE_BLANK,
    },
})

TABLE_PATHS = {Path(relative).stem: relative for relative in TABLES}

# Rows version one can't do without, and what each one is. Nothing else in the tables points at them, so without this
# list a deleted one would go unnoticed until the game is played.
STARTER_GEAR = "part of the gear the player starts with"
NEEDED = {
    "Economy/DT_Bills.csv": {"Rent": "the bill that can end the run"},
    "Economy/DT_Customers.csv": {"Lenny": "the first customer to text"},
    "Growing/DT_Equipment.csv": dict.fromkeys(["ClosetSpot", "Lamp_GC75", "Pot_11L", "Soil_50L", "WateringCan", "ChainLock"], STARTER_GEAR),
}

# Rows the code looks up by name, for versions after the first, and what plays by them. Like the ones above, nothing in the
# tables points at them.
LOOKED_UP = {
    "Law/DT_CaseRules.csv": {"Stage3": "the case file plays by it in stage 3", "Update2": "the case file plays by it once there is a crew"},
    "Law/DT_InvestigatorRules.csv": {"Stage3": "the financial investigator plays by it in stage 3"},
    "Money/DT_MoneyRules.csv": {"Standard": "money washing plays by it"},
    "Progression/DT_SkillRules.csv": {"Arcade": "it's the preset with faster practice", "Hardcore": "it's the preset with rust"},
    "Progression/DT_SkillMilestones.csv": dict.fromkeys(MILESTONES_READ, "the skills look it up to know what you can do"),
    "Road/DT_RoadRules.csv": {"Update1": "the dog and the checkpoint arrive with it in Update 1"},
    "World/DT_PropertyRules.csv": {"Stage3": "renting the house plays by it in stage 3", "Update1": "the lock-up and the grow house arrive with it in Update 1"},
    "World/DT_TravelModes.csv": {"Walk": "you can always go on foot"},
    "Core/DT_GameRules.csv": {"VersionOne": "the one-room demo plays by it"},
    "Economy/DT_Bills.csv": {"Electricity": "the products page counts its price per unit"},
    "Law/DT_CaseCharges.csv": {"SaleToUndercover": "it's the charge for a sale to an undercover officer"},
    "Custody/DT_CustodyRules.csv": {"Update3": "the checks on getting caught play it"},
    "Custody/DT_CustodyEvents.csv": {"HomeAgain": "it's the day you come home"},
    "Custody/DT_Conditions.csv": {"ShowUp": "it holds the hour court opens", "BondCalls": "the calls on bail play by it",
                                  "DeputyVisits": "the deputy's visits play by it", "Curfew": "appointments have to end before it",
                                  **dict.fromkeys(["NoNewArrests", "StayAway", "Classes", "AnkleMonitor", "StayHome", "HoldAJob"],
                                                  "it's a rule the custody code knows")},
    "Custody/DT_DefenseWork.csv": dict.fromkeys(["RentPaid", "SteadyWork", "NoStrikes", "Strike", "CaughtLying", "SeenAgain"],
                                                "it's something the custody code counts"),
    "Fronts/DT_FrontChores.csv": dict.fromkeys(["CoinRun", "SayHello", "TakeOne"], "the checks on the laundromat play it"),
    "Progression/DT_Pacing.csv": {"RealPace": "the checks on the laundromat play by it"},
    "Progression/DT_Rungs.csv": dict.fromkeys(["Delivery", "Supplier", "Operator", "Boss"], "the products page and the rival checks use it"),
    "Products/DT_LabBatches.csv": {"Double": "the products page compares against it"},
    "Products/DT_LabSources.csv": dict.fromkeys(["BrickyardPit", "HarborDredge", "QuarryPond"], "the products page plays it"),
    "Products/DT_ProductEvidence.csv": {"HospitalReport": "the products page plays it"},
    "Products/DT_ProductListing.csv": {"OnTheCounter": "the products page plays it"},
    "Rivals/DT_RivalEvidence.csv": dict.fromkeys(["RivalTalks", "SeenWithCrew"], "the checks on the rival crews play it"),
    "Rivals/DT_RivalMoves.csv": {"CallItIn": "the checks on the rival crews play it"},
    "Rivals/DT_RivalStanding.csv": {"SaidNoToTerms": "the checks on the rival crews play it"},
    "Rivals/DT_TurfRules.csv": {"Update1": "the rival crews arrive with it in Update 1", "Update2": "the rival crews play by it in Update 2"},
    "Custody/DT_Deals.csv": dict.fromkeys(["Today", "Midweek", "CourthouseSteps", "Cooperate"], "it's an offer the custody code makes"),
    "Custody/DT_Lawyers.csv": {"PublicDefender": "it's the lawyer everybody gets", "Retained": "it's the lawyer you pay for"},
    "Custody/DT_ReleaseRoutes.csv": dict.fromkeys(["PayInFull", "Bondsman", "Supervised"], "it's a way out that the checks play"),
    "Products/DT_Products.csv": {"Flower": "every other product is measured against it"},
    "Rivals/DT_RivalDeals.csv": {"KeepYourSide": "the rival crews and their story play by it", "PayTheTax": "the checks on the rival crews play it"},
    "Away/DT_AwayRules.csv": {"CommunityServer": "the rules for while you're away play by it on community servers"},
    "Deputy/DT_DeputyRules.csv": {"TestHour": "the one-hour deputy test plays by it"},
    "Deputy/DT_DeputyJudge.csv": dict.fromkeys(
        ["Approved", "ApprovedThin", "ComeBackWithMore", "TooWeak", "NotCorroborated", "Stale", "Tainted", "NoPlaceNamed",
         "Counts", "NotConfirmed", "OtherDoor", "OldNews", "CantUse"], "the judge can answer that"),
}

# Columns that go up in order on every row, and why. The last step can be a number.
CLIMBS = {
    "Core/DT_GameRules.csv": [
        ("PlayerMinPricePerGramUSD <= PlayerMaxPricePerGramUSD", "The two are the ends of the price slider on the phone."),
        ("PlayerMinPricePerGramUSD <= StartingPricePerGramUSD <= PlayerMaxPricePerGramUSD", "The price starts somewhere on its slider."),
        ("OrderTextFirstHour < VisitFirstHour < NightStartHour",
         "Texts come first, knocks in the evening, and everyone is gone by night."),
    ],
    "Economy/DT_Customers.csv": [
        ("PaysPerGramUSD <= HaggleLimitPerGramUSD", "The limit is the most they'll go up to from what they usually pay."),
    ],
    PLANT_RULES: [
        ("WaterWiltPoint < WaterComfortMin < WaterComfortMax < 1", "A pot goes from wilting to comfortable to too wet, and 1 is full."),
        ("FeedComfortMin < FeedComfortMax < FeedBurnMax", "A pot goes from hungry to comfortable to burnt."),
        ("DamageThreshold <= StressThreshold", "A plant is stressed before it's hurt."),
        ("MinMoisture < DryMoisture <= WetMoisture", "Buds go from wet to dry to bone dry."),
        ("DryMoisture <= SellableMaxMoisture", "Buds that are dry enough for the jar are dry enough to sell."),
        ("HarshDryDays <= IdealDryDays < MoldDryDays", "Too fast turns harsh and too slow turns moldy. Equal to IdealDryDays, anything quicker than the line costs."),
        ("JarDryActivity < JarMoldActivity", "A jar goes from too dry to right to moldy."),
        ("GradeMidsMin < GradeGoodMin < GradeLoudMin < GradeExoticMin", "Each grade needs a higher score than the one below it."),
    ],
    "Growing/DT_GrowRoomRules.csv": [
        ("HeatLossShut <= HeatLossOpen", "An open door lets out more heat than a shut one."),
        ("AirSwapsShut <= AirSwapsOpen", "An open door lets in more fresh air than a shut one."),
    ],
    "Growing/DT_GrowProblems.csv": [
        ("GoneBelow < SeenFrom", "Otherwise it would be cured the moment it shows."),
        ("LoupeFrom <= SeenFrom", "A loupe never sees less than the eye does."),
    ],
    CRAFT_RULES: [
        ("CrumbGrams < PinchGrams < HandfulGrams", "The three grabs onto the scale go from small to big."),
        ("RevealEdgesLevel <= RevealPerfectLevel", "The window's edges show before its perfect middle."),
    ],
    "Crafting/DT_RecipeSteps.csv": [
        ("PerfectBand < Window", "The step scores 1 inside PerfectBand and 0 at Window."),
    ],
    "Law/DT_CaseRules.csv": [
        ("SourceCountsFrom <= OpenCaseAt", "One source alone can open a case, so it has to count by then."),
    ],
    "Road/DT_RoadRules.csv": [
        ("DogLimitGrams <= SmellLimitGrams", "A dog's nose is better than an officer's."),
        ("TagWarnDays < TagRenewDays", "The warning comes before the tag runs out."),
    ],
    "World/DT_PropertyRules.csv": [
        ("LateFeeAfterDays <= RentNoticeAfterDays", "A landlord adds the fee before the letter with a date on it."),
        ("RentNoticeAfterDays <= LoanNoticeAfterDays", "A bank waits longer than a landlord."),
    ],
    "Away/DT_AwayRules.csv": [
        ("LoginGraceMinutes < OfflineAfterMinutes", "Leaving just after logging in must not turn a waiting search into an easier one."),
        ("RunWindowDays <= DormantAfterDays", "The businesses shut before the property does."),
    ],
    "Deputy/DT_DeputyRules.csv": [
        ("NoticeWaryAt < NoticeMovesAt", "2C looks wary before everything moves, so there's a warning first."),
    ],
    "Hallway/DT_HallRoutines.csv": [
        ("FromHour < ToHour", "A routine starts and ends on the same day."),
    ],
    "Hallway/DT_HallVisits.csv": [
        ("FromHour <= ToHour < 24", "A visit starts and ends on the same day."),
    ],
    "Progression/DT_SkillRules.csv": [
        ("SelfTaughtCap <= MaxSkillLevel", "Nobody teaches themselves past the top level."),
    ],
}

# How a message is put together: see problem() and print_problems().
WHERE = re.compile(r"^(Data/[\w/]+\.csv)(?:, row ([^,]+))?(?:, (\w+))?$")
UNREAL_TEXT = re.compile(r"^(NSLOCTEXT|LOCTEXT|INVTEXT|LOCTABLE)\s*\(")
CELL_END = re.compile(r"[,\r\n]")
LETTER_FOR_DIGIT = re.compile(r"\d[OolI](?![A-Za-z])|(?<![A-Za-z])[OolI]\d")
TYPED_NUMBER = re.compile(r"^\s*(?:[$€£]\s*)?([-+]?)\s*(?:[$€£]\s*)?((?=[.,]?\d)[\d.,' ]*?)\s*(%|[A-Za-z$€£/ ]{0,20})\s*$")
ASSET_PATH = re.compile(r"^/Game/FeloniousActivity/(?:[A-Za-z0-9_]+/)+([A-Za-z0-9_]+)\.([A-Za-z0-9_]+)$")
COUNTS = {1: "one", 2: "two", 3: "three"}
WRONG_LETTERS = re.compile("[\u00c2\u00c3][\u0080-\u00bf\u0152-\u0192\u02c6-\u02dc\u2013-\u203a\u20ac\u2122]|\u00e2\u20ac|\ufffd")   # é read as Ã©
GIT_CONFLICT = re.compile(r"^<{7} ", re.M)
CLOCK = re.compile(r"^\s*(\d{1,2}):([0-5]\d)\s*$")
POWER_OF_TEN = re.compile(r"^\s*[-+]?\d+(\.\d+)?[eE][-+]?\d{1,2}\s*$")
BETWEEN_CELLS = re.compile(r"[.;:/ ]")      # what gets typed where a comma goes
CURLY = "“”„"
MOST_CHOICES = 14       # a longer list of words is cut to the closest few
MOST_PER_COLUMN = 3     # the same column wrong in more rows than this is summed up in one line
MOST_CHANGES = 10
MOST_GUESSES = 3
BIG_CHANGE = 5          # times as much, or a fifth: worth asking about
NEVER_CLOSES = ('a double quote opens here and never closes. Text in quotes needs one at each end: put the missing " at the end '
                "of this cell.")
SAVE_AS_CSV = ("In LibreOffice, use File → Save As, tick Edit filter settings, and pick Character set Unicode (UTF-8) and "
               "Field delimiter , (a comma).")
BRING_BACK = "Bring it back: in VS Code's Source Control panel, right-click it and pick Discard Changes."
SEE_CHANGES = "In VS Code's Source Control panel, click the file to see what changed since the last commit."
OPEN_WITH_COMMAS = "When LibreOffice asks how to open the file, leave Detected picked, or pick Separated by and tick only Comma."


class Cell(NamedTuple):
    text: str
    line: int       # where the cell starts in the file, as VS Code counts: both from 1
    column: int
    quoted: bool = False


class Line(NamedTuple):
    number: int
    cells: list


class Table:
    """One CSV file: its rows, and where every cell is, so a message can point at it."""

    def __init__(self, relative):
        self.relative = relative
        self.where = f"Data/{relative}"
        self.name = Path(relative).stem
        self.header = []            # the header's cells
        self.rows = {}              # row name -> {column: text}
        self.places = {}            # row name -> {column: Cell}, with the row name's own cell under ""
        self.unread = False         # whether some of its lines couldn't be read, so a row that seems missing may be there


class CsvMistake(Exception):
    def __init__(self, line, column, message):
        super().__init__(message)
        self.line, self.column = line, column


class Problem(NamedTuple):
    file: str
    line: int
    column: int
    about: str                      # "Row Eighth, column StreetPriceUSD", or "" for the whole file
    message: str


def problem(where, message):
    """Adds a problem. `where` is "Data/<folder>/<table>.csv", then ", row Name" and ", Column" where there is one."""
    match = WHERE.match(where)
    if not match:
        problems.append(Problem(where, 0, 0, "", message))
        return
    file, row, column = match.groups()
    table = tables_read.get(file.removeprefix("Data/"))
    places = table.places.get(row, {}) if table else {}
    cell = places.get(column) or places.get("") or Cell("", 0, 0)
    about = f"Row {row}, column {column}" if column else f"Row {row}" if row else ""
    problems.append(Problem(file, cell.line, cell.column, about, message))


def parse_csv(text):
    """The lines of a CSV file that aren't blank, each cell with where it starts. Raises CsvMistake when a quote is wrong."""
    lines, cells = [], []
    line = column = 1
    at, end = 0, len(text)
    while at < end:
        start_line, start_column, quoted = line, column, text[at] == '"'
        if quoted:
            pieces, at, column = [], at + 1, column + 1
            while True:
                close = text.find('"', at)
                if close < 0:
                    raise CsvMistake(start_line, start_column, NEVER_CLOSES)
                inside = text[at:close]
                breaks = inside.count("\n")
                line += breaks
                column = len(inside) - inside.rfind("\n") if breaks else column + len(inside)
                pieces.append(inside)
                at, column = close + 1, column + 1
                if text[at:at + 1] != '"':
                    break
                pieces.append('"')
                at, column = at + 1, column + 1
            if at < end and text[at] not in ",\r\n":
                if line != start_line or inside.endswith(","):      # it ran on, and met the quote that opens another cell
                    raise CsvMistake(start_line, start_column, NEVER_CLOSES)
                after = text[at:].split("\n", 1)[0].split(",")
                name = after[0].strip()
                if len(after) > 1 and ROW_NAME.match(name):
                    raise CsvMistake(line, column - 1, f"a double quote ends the cell here, and {name} follows it. If {name} starts "
                                                       f"the next row, a line break is missing: click in front of {name} and press Enter.")
                raise CsvMistake(line, column - 1, "a double quote ends the cell here, but more text follows. "
                                                   'Type a quote inside text twice, like ""this"", or use \' instead.')
            value = "".join(pieces)
        else:
            stop = CELL_END.search(text, at)
            stop = stop.start() if stop else end
            value = text[at:stop]
            if value.lstrip()[:1] == '"':
                raise CsvMistake(start_line, start_column, "there is a space before the opening quote here, so the quote doesn't count. "
                                                           "Delete the space.")
            at, column = stop, column + len(value)
        cells.append(Cell(value, start_line, start_column, quoted))
        if at < end and text[at] == ",":
            at, column = at + 1, column + 1
            if at < end and text[at] not in "\r\n":
                continue
            cells.append(Cell("", line, column))
        if len(cells) > 1 or cells[0].text or text[at - 1:at] == '"':
            lines.append(Line(cells[0].line, cells))
        cells = []
        if text[at:at + 2] == "\r\n":
            at += 1
        at, line, column = at + 1, line + 1, 1
    return lines


def read_table(path, relative=None):
    """Reads one file into a Table and says what's wrong with its shape. None if nothing in it can be used."""
    table = Table(relative or path.relative_to(DATA).as_posix())
    where = table.where

    def wrong(cell, message, about=""):
        problems.append(Problem(where, cell.line, cell.column, about, message))

    top = Cell("", 1, 1)
    try:
        text = path.read_text(encoding="utf-8-sig")
    except UnicodeDecodeError:
        wrong(top, "is not saved as UTF-8, so letters such as é would break. " + SAVE_AS_CSV)
        return None
    conflict = GIT_CONFLICT.search(text)
    if conflict:
        wrong(Cell("", text.count("\n", 0, conflict.start()) + 1, 1), "Git left two versions of the same lines here, from <<<<<<< to >>>>>>>, "
              "because they changed in two places. Ask Claude to sort it out.")
        return None
    try:
        lines = parse_csv(text)
    except CsvMistake as mistake:
        name = text.split("\n")[mistake.line - 1].split(",")[0]
        wrong(mistake, str(mistake), f"Row {name}" if mistake.line > 1 and ROW_NAME.match(name) else "")
        return None
    if not lines:
        wrong(top, f"is empty. It needs a first line with its column names. {SEE_CHANGES}")
        return None

    kinds = TABLES.get(relative or table.relative)
    table.header = lines[0].cells
    header = [cell.text for cell in table.header]
    if len(header) == 1:
        for sign, name in ((";", "semicolons"), ("\t", "tabs")):
            if sign in header[0]:
                wrong(top, f"has {name} between its cells, and Unreal needs commas. " + SAVE_AS_CSV)
                return None
    if not check_header(table, kinds, wrong, lines[1:]):
        table.unread = True     # every line would seem wrong next to a first line with cells missing
        return table

    first_line, lower = {}, {}
    for line in lines[1:]:
        start = line.cells[0]
        name = start.text
        if len(line.cells) == 1 and (not name.strip() or name.lstrip().startswith(("#", "//"))):
            wrong(start, "this line has only spaces. Delete it." if not name.strip() else
                  "a table has no comments: Unreal reads every line as a row. Delete this one, or put the words in a row's Notes.")
            continue
        if len(line.cells) != len(header):
            table.unread = True
            wrong(start, wrong_count(header, kinds, line.cells), f"Row {name.strip() or '(no name)'}")
            continue
        if not name.strip():
            table.unread = True
            wrong(start, "this line has no row name in its first cell. Put a name, or delete the line if nothing is on it.")
            continue
        if not ROW_NAME.match(name) or name.lower() == "none":
            fixed = re.sub(r"\W+", "_", re.sub(r"\s+", "", name), flags=re.ASCII).strip("_")
            wrong(start, f'the row name "{name}" has to be one word of letters, digits and _, starting with a letter.'
                  + (f" Put {fixed}." if ROW_NAME.match(fixed) and fixed.lower() != "none" else ""), f"Row {name.strip()}")
            table.unread = True
            continue
        if name.lower() in lower:
            other = lower[name.lower()]
            wrong(start, f"line {first_line[other]} is called {other} too"
                  + (", and Unreal's row names ignore capitals" if other != name else "")
                  + ". Every row needs its own name, so rename one of them.", f"Row {name}")
            continue
        lower[name.lower()], first_line[name] = name, start.line
        for column, cell in zip(header, line.cells):
            stray = stray_quote(cell)
            if stray:
                wrong(cell, stray, f"Row {name}, column {column}")
        table.rows[name] = dict(zip(header, (cell.text for cell in line.cells)))
        table.places[name] = {**dict(zip(header, line.cells)), "": start}
    if not lines[1:]:
        table.unread = True     # everything that points at it would seem wrong too
        wrong(top, f"has its column names and no rows, so the game would find nothing in it. Bring the rows back. {SEE_CHANGES}")
    return table


def strange_letters(value):
    """Characters that nobody can see or that lost their meaning: the game reads or shows them all the same. None if there are none."""
    if WRONG_LETTERS.search(value):
        try:
            meant = f"Put {value.encode('cp1252').decode('utf-8')}."
        except UnicodeError:
            meant = "Type the strange letters again."
        return f'"{value}" was saved in the wrong character set once, and some letters turned into others. {meant}'
    hidden = [letter for letter in value if letter != "\n" and unicodedata.category(letter) in ("Cc", "Cf", "Co", "Cn")]
    if not hidden:
        return None
    clean = "".join(" " if letter == "\t" else "" if letter in hidden else letter for letter in value).strip()
    before = value[:value.index(hidden[0])].split()
    return (f"has a character nobody can see{f' after {before[-1]}' if before else ' at the start'} (U+{ord(hidden[0]):04X}), and the game would "
            f"read it. {f'Put {clean}.' if clean and len(clean) <= 40 else 'Type that part again.'}")


def stray_quote(cell):
    """A quote that only one end of a cell has, or a curly one: the game would show it to the player. None if there is none."""
    if cell.quoted:
        return None
    if cell.text[:1] in CURLY and cell.text[-1:] in CURLY and cell.text:
        return f'has curly quotes around it, and they would show in the game. Put "{cell.text.strip(CURLY)}" with plain ones.'
    if cell.text.endswith('"') and cell.text.count('"') == 1:
        return f'the opening quote is missing. Put "{cell.text}'
    if '"' in cell.text:
        return "has a double quote in the middle, which breaks a table. Use ' instead."
    return None


def cut_by_a_spreadsheet(header, lines):
    """The rows with text past the last column, in a file whose every line ends in as many cells as the first line has
    empty column names at its end. A spreadsheet saves that after it cut a cell in two: LibreOffice does so at each
    semicolon outside quotes when Semicolon is ticked next to Comma as the file opens. Empty if the file isn't like that."""
    named = max((index + 1 for index, cell in enumerate(header) if cell.text.strip()), default=0)
    if named == len(header) or any(len(line.cells) != len(header) for line in lines):
        return []
    return [line.cells[0].text for line in lines if any(cell.text.strip() for cell in line.cells[named:])]


def check_header(table, kinds, wrong, lines=()):
    """The first line: the right column names, spelled the way the C++ spells them. False if the lines under it can't be
    read by it."""
    if kinds is None:
        return True
    key = "Token" if table.name == "Tokens" else "Name"
    first, *rest = table.header
    if not any(cell.text in kinds for cell in rest):
        every = [key, *kinds]
        wrong(first, "the first line has to hold the column names, and it doesn't. Put this line above the rows: "
              f"{','.join(every)}" if len(every) <= MOST_CHOICES else f"the first line has to hold the column names, and it doesn't. {BRING_BACK}")
        return False
    if first.text != key:
        wrong(first, f'the first column is "{first.text}", and it holds the row names. Put {key}.')
    cut = cut_by_a_spreadsheet(table.header, lines)
    if cut:
        while not rest[-1].text.strip():
            unnamed = rest.pop()
        wrong(unnamed, f"a spreadsheet pushed text past the last column in {f'row {cut[0]}' if len(cut) == 1 else f'{len(cut)} rows, {cut[0]} first'}, "
                       "and put this empty column name above it. It cut a cell in two there, most likely at a semicolon: LibreOffice does "
                       f"that when Semicolon is ticked as the file opens. {BRING_BACK} Then make your change again. {OPEN_WITH_COMMAS}")
    names = [cell.text for cell in rest]
    missing = [column for column in kinds if column not in names]
    for index, cell in enumerate(rest):
        if cell.text in names[:index]:
            wrong(cell, f"the column {cell.text} is here twice. Delete one of them, with its cells.")
        elif not cell.text.strip():
            wrong(cell, "there is a comma too many between the column names. Delete the comma in front of this.")
        elif cell.text not in kinds:
            meant, _ = closest(cell.text, missing)
            if meant is None and len(missing) == 1:
                meant = missing[0]
            if meant:
                missing.remove(meant)
                wrong(cell, f'"{cell.text}" is not a column of this table. Put {meant}.')
            else:
                wrong(cell, f'"{cell.text}" is not a column of this table, so Unreal would ignore it. Take it out, or ask Claude '
                            "to add it to the C++ and to TABLES in Tools/check-data.py.")
    if missing:
        wrong(first, f"the column{'s' if len(missing) > 1 else ''} {in_words(missing, 'and')} {'are' if len(missing) > 1 else 'is'} "
                     f"missing. {SEE_CHANGES}")
    return not cut and len(rest) == len(kinds)


def wrong_count(header, kinds, cells):
    """What to say about a line with too many or too few cells. One slip is usually the reason, so this looks for the one
    that makes every other cell fit its column."""
    extra = len(cells) - len(header)
    count = COUNTS.get(abs(extra), str(abs(extra)))
    much = f"has {count} cell{'' if abs(extra) == 1 else 's'} too {'many' if extra > 0 else 'few'}"
    usual = 'Text with a comma in it needs double quotes around it, and decimals use a dot.' if extra > 0 else "A comma is missing."
    texts = [cell.text for cell in cells]

    def fits(row):
        return kinds is not None and all(column in kinds and not cell_problem(kinds[column], text) for column, text in zip(header[1:], row[1:]))

    if extra > 0:
        text, column, why = quotes_that_dont_count(header, cells, extra)
        if text:
            return f'{much}, because {why}. Put "{text}" in {column}.'
        if len(header) > 3 and extra == len(header) - 1 and ROW_NAME.match(texts[extra]):
            return f"this line holds two rows, because a line break is missing. Click in front of {texts[extra]} and press Enter."
    if extra == 1:
        found = {}
        for index in range(1, len(header)):
            for fix in without_comma((kinds or {}).get(header[index], ("",)), *texts[index:index + 2]):
                if fits(texts[:index] + [fix] + texts[index + 2:]):
                    found.setdefault(header[index], []).append(f'"{fix}"' if "," in fix else fix)
        if len(found) == 1:
            (column, fixes), = found.items()
            return f"{much}, because {column} has a comma in it. Put {in_words(fixes)} in {column}."
        if 1 < len(found) <= MOST_GUESSES:
            return f"{much}. {usual} Put {in_words(f'{in_words(fixes)} in {column}' for column, fixes in found.items())}."
        if found:
            return f"{much}. {usual} Look between {list(found)[0]} and {list(found)[-1]}."
        doubled = [index for index in range(1, len(cells) - 1) if not texts[index] and fits(texts[:index] + texts[index + 1:])]
        if doubled:
            return f"{much}. Delete one of the two commas after {(header + [''])[doubled[0] - 1]}."
        if not texts[-1] and fits(texts[:-1]):
            return f"{much}. Delete the comma at the end of the line."
    if extra == -1:
        for index in range(1, len(cells)):
            if kinds is None or header[index] not in kinds or not cell_problem(kinds[header[index]], texts[index]):
                continue        # the cell is fine as it is, so the slip is somewhere else
            pairs = [(texts[index][:slip.start()], texts[index][slip.end():]) for slip in BETWEEN_CELLS.finditer(texts[index])]
            pairs = [pair for pair in pairs if fits([*texts[:index], *pair, *texts[index + 1:]])]
            if pairs:
                return (f'{much}. "{texts[index]}" holds both {header[index]} and {header[index + 1]}, and a comma goes between them. '
                        f"Put {in_words(','.join(pair) for pair in pairs)}.")
        found = [header[index] for index in range(1, len(header)) if fits(texts[:index] + [filler(kinds, header[index])] + texts[index:])]
        if found:
            return f"{much}. {usual} " + (f"Look between {found[0]} and {found[-1]}." if len(found) > 1 else f"Look at {found[0]}.")
    return f"{much}: it has {len(cells)}, and the first line has {len(header)}. {usual}"


def quotes_that_dont_count(header, cells, extra):
    """Text with commas whose quotes are curly, or which lost its opening quote: what it should say, its column, and why."""
    for index, cell in enumerate(cells[1:len(header)], 1):
        text = ",".join(part.text for part in cells[index:index + extra + 1])
        if any(part.quoted for part in cells[index:index + extra + 1]):
            continue
        if text[0:1] in CURLY and text[-1:] in CURLY and text:
            return text.strip(CURLY), header[index], "only plain quotes count, and the text has curly quotes"
        if text.endswith('"') and text.count('"') == 1:
            return text[:-1], header[index], "the opening quote is missing"
    return None, None, None


def without_comma(kind, left, right):
    """What a cell of this kind may have said before a comma split it in two."""
    kind = kind[1] if kind[0] == "maybe" else kind
    if kind[0] in ("int", "num"):
        if not left or "." in left or not re.match(r"\d+$|\d{3}\.\d", right):      # two numbers with a dot are two cells
            return []
        return [text for text, _ in read_number(f"{left},{right}", kind[0] == "int")]
    return [f"{left},{right}"] if kind[0] == "text" and right[:1] == " " else []      # in a sentence, a space follows a comma


def filler(kinds, column):
    """Any value that fits a column, to try in place of a missing cell."""
    kind = (kinds or {}).get(column, ("text",))
    return {"int": lambda: str(kind[1]), "num": lambda: str(kind[1]), "bool": lambda: "True", "enum": lambda: kind[1][0],
            "text": lambda: "text"}.get(kind[0], lambda: "None")()


def in_words(items, last="or"):
    items = list(items)
    return items[0] if len(items) == 1 else f"{', '.join(items[:-1])} {last} {items[-1]}"


def closest(value, options):
    """The option somebody most likely meant, and whether only capitals, spaces or signs differ. (None, False) if none is close."""
    def plain(text):
        return re.sub(r"[^a-z0-9]", "", text.lower())
    by_plain = {}
    for option in options:
        by_plain.setdefault(plain(option), option)
    wanted = plain(value)
    if wanted in by_plain:
        return by_plain[wanted], True
    near = difflib.get_close_matches(wanted, by_plain, 1, 0.6)
    return (by_plain[near[0]], False) if near else (None, False)


def choices(options, value=""):
    """A list to pick from: all of them if it's short, otherwise the closest few."""
    options = list(options)
    if len(options) <= MOST_CHOICES:
        return in_words(options)
    near = difflib.get_close_matches(value, options, 5, 0.3) or options[:5]
    return f"{in_words(near)} (there are {len(options)})"


def pick(value, options, blank=""):
    """The end of a message about a word that isn't there: what to put instead."""
    if not options:
        return "Put None." if blank else "That table has no rows to pick from yet."
    meant, sure = closest(value, options)
    if sure:
        return f"Put {meant}."
    return (f"Did you mean {meant}? It can be " if meant else "Put ") + f"{choices(options, value)}{blank}."


def read_number(value, whole=False):
    """The numbers somebody may have meant by a cell that isn't a plain one, such as $35, 12,50, 40% or 7:00, each with its %
    or : if it had one."""
    value = value.replace("−", "-").replace("–", "-")
    clock = CLOCK.match(value)
    if clock:
        return [(f"{int(clock[1]) + int(clock[2]) / 60:g}", ":")]
    if POWER_OF_TEN.match(value):
        return [(f"{float(value):f}".rstrip("0").rstrip("."), "")]
    match = TYPED_NUMBER.match(value)
    if not match:
        return []
    sign, digits, unit = match.groups()
    digits = digits.replace(" ", "").replace("'", "")
    thousands = re.match(r"^[1-9]\d{0,2}(,\d{3})+$", digits)
    if "," in digits and "." in digits:
        point = max(digits.rfind(","), digits.rfind("."))
        found = [re.sub(r"[.,]", "", digits[:point]) + "." + digits[point + 1:]]
    elif "," in digits:
        found = [digits.replace(",", ".")] if digits.count(",") == 1 and not (whole and thousands) else []
        if thousands:
            found.append(digits.replace(",", ""))
    else:
        found = [digits]
    numbers = []
    for text in found:
        text = ("0" if text.startswith(".") else "") + text.rstrip(".")
        if NUMBER.match(text):
            text = ("-" if sign == "-" else "") + text
            numbers.append((text, unit if unit == "%" else ""))
    return numbers


def number_problem(kind, value):
    tag, lo, hi = kind
    whole = tag == "int"
    pattern = WHOLE if whole else NUMBER
    span = f"Put a {'whole ' if whole else ''}number from {lo} to {hi}."
    share = lo == 0 and 0.5 <= hi <= 1.1 and not whole
    if value == "":
        return f"is empty. {span}" + (" 0 means it's not used." if lo <= 0 <= hi else "")
    if not pattern.match(value):
        if LETTER_FOR_DIGIT.search(value):
            return f'"{value}" has a letter where a digit should be: O and l look like 0 and 1. {span}'
        meant = []
        for text, sign in read_number(value, whole):
            if sign == ":" and hi not in (23, 24):      # only an hour of the day can be a time
                continue
            if sign == "%" and hi <= 10:                # 1 is all of it there, and 100 in a column that counts in percent
                text = f"{float(text) / 100:g}"
            if whole and "." in text and not float(text) % 1:
                text = text.split(".")[0]
            if lo <= float(text) <= hi:
                meant.append(text)
        if whole and len(meant) == 1 and "." in meant[0]:
            below = math.floor(float(meant[0]))
            return f'"{value}" has to be a whole number. Put {below} or {below + 1}.'
        meant = [text for text in meant if pattern.match(text)]
        if not meant:
            return f'"{value}" is not a plain number. {span}'
        why = "has to be a plain number" + (", and decimals use a dot" if "," in value else ", with no $, %, units or spaces")
        return f'"{value}" {why}. Put {in_words(meant)}.'
    number = float(value)
    if lo <= number <= hi:
        return None
    much = "high" if number > hi else "low"
    if share and 2 <= number <= 100:
        return f"{value} is too high. Put a number from {lo} to {hi}: it's a share, so {value}% is {number / 100:g}."
    return f"{value} is too {much}. {span}"


def arrives_too_late(row, other):
    """When a row this one points at only comes later, in the demo or in the full game: how to say so. Otherwise None.
    A preset can point at a later row whose slice it plays."""
    if other.get("Slice") and other["Slice"] in slices_of(row):
        return None
    mine, theirs = num(row, "DemoVersion" if "DemoVersion" in row else "Version"), num(other, "Version")
    if mine and theirs is not None and (theirs == 0 or theirs > mine):
        return ("never comes in the demo" if theirs == 0 else f"only arrives in demo version {theirs:g}"), f"is in version {mine:g}"
    mine, theirs = row.get("Release"), other.get("Release")
    if mine in RELEASES and theirs in RELEASES and RELEASES.index(theirs) > RELEASES.index(mine):
        return f"only arrives in {theirs}", f"is in {mine}"
    return None


def link_problem(kind, value, row, tables):
    _, targets, none, any_time, also = kind
    if value in also or (value == "None" and none):
        return None
    if value == "":
        return f"is empty. Put the name of a row in {in_words(targets)}" + (", or None." if none else ".")
    if tables is None:
        return None if ROW_NAME.match(value.strip()) else f'"{value}" has to be the name of a row in {in_words(targets)}.'
    found = [tables.get(TABLE_PATHS[target]) for target in targets]
    if None in found:
        return None         # the message about that file comes first
    rows = {name: other for table in found for name, other in table.rows.items()}
    if value not in rows and any(table.unread for table in found):
        return None         # it may be on the line that can't be read
    ready = [name for name, other in rows.items() if any_time or not arrives_too_late(row, other)]
    if value not in rows:
        return f'there is no row "{value}" in {in_words(targets)}. {pick(value, [*ready, *also], ", or None" if none else "")}'
    if value in ready:
        return None
    late, here = arrives_too_late(row, rows[value])
    if not ready:
        return (f"{value} {late}, and this row {here}. No row is there by then, so give {value} an earlier one in {in_words(targets)}.")
    return f"{value} {late}, and this row {here}. Put one that's there by then: {choices(ready, value)}{', or None' if none else ''}."


XYZ = r"\(X=-?\d+\.?\d*,Y=-?\d+\.?\d*,Z=-?\d+\.?\d*\)"
SHAPES = {"vector": re.compile(XYZ), "vectors": re.compile(rf"\({XYZ}(,{XYZ})*\)"),
          "color": re.compile(r"\(R=[\d.]+,G=[\d.]+,B=[\d.]+,A=[\d.]+\)")}


def cell_problem(kind, value, row=None, tables=None):
    """What's wrong with a cell and what to put instead, or None. Links need the row and every table; without them only
    the way the name is written is checked."""
    tag = kind[0]
    if len(value) > 10_000:
        return f"is {len(value):,} letters long, and 10,000 is the most a cell takes. Cut it."
    strange = strange_letters(value)
    if strange:
        return strange
    if tag == "maybe":
        if value.strip() == "None":
            return "is None. Leave the cell empty when there isn't one."
        return cell_problem(kind[1], value, row, tables) if value else None
    if tag in SHAPES:
        return None if SHAPES[tag].fullmatch(value) else f"is not written as Unreal writes {tag}. Copy the shape of another row."
    if "\n" in value:
        return "has a line break inside. Keep every row on one line: put a space there instead."
    if tag == "text":
        if value != value.strip():
            return f"has a space at the {'start' if value[0] == ' ' else 'end'} of the text. Delete it."
        if UNREAL_TEXT.match(value):
            return "is written the way Unreal exports text. Put just the words, without NSLOCTEXT, the codes and the brackets."
        return "is empty. Write its text." if not value and kind != MAY_BE_BLANK else None
    if value != value.strip() and not cell_problem(kind, value.strip(), row, tables):
        return f'"{value}" has a space at the {"start" if value[0] == " " else "end"}. Put {value.strip()}.'
    if tag in ("int", "num"):
        return number_problem(kind, value)
    if tag == "bool":
        if value in ("True", "False"):
            return None
        meant = {**dict.fromkeys(("true", "yes", "y", "1", "on"), "True"), **dict.fromkeys(("false", "no", "n", "0", "off"), "False")}
        said = f'"{value}" has to be True or False' if value else "is empty"
        return f"{said}. Put {meant.get(value.strip().lower(), 'True or False')}."
    if tag == "enum":
        if value in kind[1]:
            return None
        return (f'"{value}" is not one of the words this column knows. ' if value else "is empty. ") + pick(value, kind[1])
    if tag == "row":
        return link_problem(kind, value, row or {}, tables)
    if value == "":
        return "is empty. Put a name, or None."
    if tag == "name":
        return None if ROW_NAME.match(value) else f'"{value}" has to be one word of letters, digits and _. Put None if there isn\'t one.'
    if tag == "event":
        return None if value == "None" or EVENT_TAG.match(value) else f'"{value}" is not an event name. Put one such as Heat.Knock.Police, or None.'
    if tag == "asset":
        match = ASSET_PATH.match(value)
        if value == "None" or (match and match[1] == match[2] and match[1].startswith(tuple(f"{prefix}_" for prefix in kind[1:]))):
            return None
        name = f"{kind[1]}_Name"
        return (f'"{value}" is not an asset path. Put None, or a path like /Game/FeloniousActivity/Folder/{name}.{name}: '
                f"the name twice, starting with {in_words(f'{prefix}_' for prefix in kind[1:])}.")
    raise ValueError(f"unknown kind of column: {kind}")


def read_tables():
    """Reads every CSV under Data/, and says which are missing or unknown."""
    on_disk = {path.relative_to(DATA).as_posix(): path for path in sorted(DATA.rglob("*.csv"))}
    for relative in [*TABLES, *(name for name in on_disk if name not in TABLES)]:
        where = f"Data/{relative}"
        if relative not in on_disk:
            problem(where, f"is missing. {BRING_BACK}")
        elif relative in TABLES and not on_disk[relative].is_file():
            problem(where, f"is a folder or a broken link, not a table. Delete it, then bring the table back. {BRING_BACK}")
        elif relative not in TABLES:
            problem(where, "is not a table the game knows, so nothing would read or check it. If it's a copy, move it out of Data/. "
                           "If it's a new table, ask Claude to add it to TABLES in Tools/check-data.py.")
        else:
            table = read_table(on_disk[relative], relative)
            if table is not None:
                tables_read[relative] = table
    return tables_read


def check_names(tables, before):
    """Rows that aren't there any more under the name somebody looks them up by: version one (NEEDED), or a row that points
    at them. Says it once, at the row that lost its name, because the rows that use it are right. Returns the names it said."""
    lost = {}       # (table, row name) -> who looks for it
    for relative, rows in NEEDED.items():
        table = tables.get(relative)
        for name, what in rows.items() if table and not table.unread else ():
            if name not in table.rows:
                lost[relative, name] = [f"version one needs it: it's {what}"]
            elif (num(table.rows[name], "Version") or 1) > 1:
                problem(f"{table.where}, row {name}, Version", f"is {table.rows[name]['Version']}, and version one needs this row: it's {what}. Put 1.")
    for table in tables.values():
        for name, row in table.rows.items():
            for column, kind in TABLES[table.relative].items():
                targets = [TABLE_PATHS[target] for target in kind[1]] if kind[0] == "row" else []
                value = row.get(column)
                if any(target not in tables or tables[target].unread or value in tables[target].rows for target in targets):
                    continue
                for target in targets:
                    if value in before.get(target, {}):
                        lost.setdefault((target, value), []).append(f"{name} in {table.name} points at it")

    for (relative, name), users in lost.items():
        table, old = tables[relative], list(before.get(relative, {}))
        now = None
        if name in old:
            new = [row for row in table.rows if row not in old]
            same_place = [row for row in new if list(table.rows).index(row) == old.index(name)]
            now = closest(name, new)[0] or (same_place[0] if same_place else None)
        who = users[0] + (f", and so {'does' if len(users) == 2 else 'do'} {len(users) - 1} more" if len(users) > 1 else "")
        if now:
            problem(f"{table.where}, row {now}", f"was called {name} at the last commit, and {who}. Put {name} back.")
        elif name in old:
            problem(table.where, f"Row {name} is gone since the last commit, and {who}. Bring the row back. {SEE_CHANGES}")
        else:
            problem(table.where, f"has no row {name}, and {who}. If that row has another name now, put {name} back. {SEE_CHANGES}")
    return set(lost)


def check_cells(tables, folder="", said=()):
    """Every cell of every table against its column in TABLES, links to other tables included. `said` holds the rows that
    check_names already missed."""
    for relative, table in tables.items():
        if not relative.startswith(folder):
            continue
        for name, row in table.rows.items():
            for column, kind in TABLES[relative].items():
                wrong = cell_problem(kind, row[column], row, tables) if column in row else None
                if wrong and not (kind[0] == "row" and any((TABLE_PATHS[target], row[column]) in said for target in kind[1])):
                    problem(f"{table.where}, row {name}, {column}", wrong)


def check_climbs(tables):
    """The columns that have to go up in order, from CLIMBS."""
    for relative, rules in CLIMBS.items():
        table = tables[relative]
        for rule, why in rules:
            *steps, last = re.findall(r"(\w+)(?: (<=?))?", rule)
            for (low, sign), (high, _) in zip(steps, [*steps[1:], last]):
                for name, row in table.rows.items():
                    below, above = num(row, low), float(high) if high.isdigit() else num(row, high)
                    if not (below < above or (sign == "<=" and below == above)):
                        problem(f"{table.where}, row {name}, {low}", f"{row[low]} has to be below {high}"
                                f"{'' if high.isdigit() else f' ({row[high]})'}{'' if sign == '<' else ', or the same'}. {why}")


def last_commit(tables):
    """What the tables that changed since the last commit held then: {table: {row name: {column: text}}}."""
    def git(*arguments):
        try:
            return subprocess.run(["git", *arguments], cwd=ROOT, capture_output=True, encoding="utf-8", errors="replace").stdout
        except OSError:
            return ""

    before = {}
    for path in git("diff", "--name-only", "HEAD", "--", "Data").splitlines():
        relative = path.removeprefix("Data/")
        if relative not in tables:
            continue
        try:
            header, *lines = [[cell.text for cell in line.cells] for line in parse_csv(git("show", f"HEAD:{path}"))]
        except (CsvMistake, ValueError):
            continue
        before[relative] = {line[0]: dict(zip(header, line)) for line in lines}
    return before


def big_changes(tables, before, said=()):
    """Cells that changed a lot since the last commit, and rows that are gone. An extra zero is still a good number, so no
    rule can catch one: this asks about it instead. `said` holds the rows that check_names already missed."""
    found = []
    for relative, rows in before.items():
        table = tables[relative]
        for name, old in rows.items():
            if name not in table.rows:
                if not table.unread and (relative, name) not in said:
                    found.append((table.where, 0, 0, f"Row {name} is gone. The game or another table may look it up by that name."))
                continue
            for column, kind in TABLES[relative].items():
                was, now = num(old, column), num(table.rows[name], column)
                if kind[0] not in ("int", "num") or column in ("Version", "Release") or None in (was, now) or was == now:
                    continue
                times = max(now / was, was / now) if was and now else 0
                if times <= 0 or times >= BIG_CHANGE:       # to or from 0, from plus to minus, or an extra zero
                    cell = table.places[name][column]
                    found.append((table.where, cell.line, cell.column, f"Row {name}, column {column}: was {old[column]} and is now {cell.text}."))
    return found


def print_problems(found):
    """Each problem with a place VS Code's terminal opens on Ctrl+click. The same column going wrong in many rows, which is
    what a spreadsheet does, is only spelled out for the first few."""
    shown, held_back = {}, {}
    for item in found:
        column = (item.file, item.about.partition(", column ")[2] or item.about or item.message)
        shown[column] = shown.get(column, 0) + 1
        if shown[column] > MOST_PER_COLUMN and ", column " in item.about:
            held_back.setdefault(column, []).append(item.about.removeprefix("Row ").partition(",")[0])
            continue
        print(f"  ✗ {place(item.file, item.line, item.column)}")
        print(f"      {item.about or Path(item.file).stem}: {item.message}")
    for (file, column), rows in held_back.items():
        print(f"  … {file}: 1 more row has a problem in column {column}: {rows[0]}." if len(rows) == 1 else
              f"  … {file}: {len(rows)} more rows have a problem in column {column}, such as {in_words(rows[:3], 'and')}.")


def place(file, line, column):
    return f"{file}:{line}:{column}" if line else file


SLICED_TABLES = ["Economy/DT_GradePrices.csv", "Economy/DT_Seeds.csv", "Growing/DT_Equipment.csv", "Growing/DT_GrowSpots.csv", BARKS]
# Slices no preset lists, because a run adds them to its own list after something happens in it.
RUN_SLICES = {"Breeding": "the morning after the second pot arrives (docs/proposals/your-own-cross.md)"}


def slices_of(row):
    """The slices a preset lists: "GrowersCut" or "GrowersCut + Another"."""
    # Only plain spaces come off, as in Core/PresetRows.h: with any other space the game wouldn't find the slice.
    return [name.strip(" ") for name in (row.get("Slices") or "").split("+") if name.strip(" ")]


def check_second_packet(rules):
    """A second seed packet comes whole or not at all."""
    for name, preset in (rules or {}).items():
        at = f"Data/Core/DT_GameRules.csv, row {name}"
        strain, gear = preset.get("SecondStrain") or "None", preset.get("SecondSeedsGear") or "None"
        numbers = {column: num(preset, column) or 0 for column in ("SecondSeedCount", "SecondSeedsDay", "SecondSeedsHour")}
        if strain == "None":
            for column, value in numbers.items():
                if value:
                    problem(f"{at}, {column}", "SecondStrain is None, so there is no second packet. Put 0.")
            if gear != "None":
                problem(f"{at}, SecondSeedsGear", "SecondStrain is None, so there is no second packet. Put None.")
            continue
        for column in ("SecondSeedCount", "SecondSeedsDay"):
            if numbers[column] < 1:
                problem(f"{at}, {column}", f"has to be 1 or more, or the {strain} packet never comes. For no packet, put None in SecondStrain.")
        last = num(preset, "DemoLengthDays") or 0
        if last and numbers["SecondSeedsDay"] > last:
            problem(f"{at}, SecondSeedsDay", f"the run is over after day {last:g}, so the packet never comes.")
        if strain == preset.get("StarterStrain"):
            problem(f"{at}, SecondStrain", f"{strain} is in the starter kit already. The second packet has to be another strain.")


def check_envelopes(rules):
    """Seeds are kept in envelopes on a shelf, or not at all."""
    for name, preset in (rules or {}).items():
        at = f"Data/Core/DT_GameRules.csv, row {name}"
        seeds, kept = num(preset, "SeedsPerEnvelope") or 0, num(preset, "EnvelopesKept") or 0
        if kept and not seeds:
            problem(f"{at}, SeedsPerEnvelope", f"the shelf keeps {kept:g} envelopes, and nothing would go in them. For no envelopes, put 0 in both.")
        if seeds and not kept:
            problem(f"{at}, EnvelopesKept", f"there is no place for the envelopes of {seeds:g} seeds. For no envelopes, put 0 in both.")


def check_slices(rows_of, rules, grades):
    """A slice has to be on both ends, and a price that follows the score needs points that rise with the grade."""
    used = {}
    for table in SLICED_TABLES:
        for name, row in (rows_of(table) or {}).items():
            if row.get("Slice"):
                used.setdefault(row["Slice"], f"Data/{table}, row {name}, Slice")
                if table != "Economy/DT_GradePrices.csv" and (num(row, "Version") or 0) < 2:
                    problem(f"Data/{table}, row {name}, Version",
                            f"has to be 2 or more, because the row is only for the slice {row['Slice']}: version one would play it too.")
    listed = {}
    for name, row in (rules or {}).items():
        for one in slices_of(row):
            listed.setdefault(one, f"Data/Core/DT_GameRules.csv, row {name}, Slices")
    for one, where in used.items():
        if rules is not None and one not in listed and one not in RUN_SLICES:
            problem(where, f"no preset in DT_GameRules lists the slice {one}, so this row would never be in play. "
                           f"Check the spelling{', or add it to a preset' if not listed else ': ' + ', '.join([*listed, *RUN_SLICES])}.")
    for one, where in listed.items():
        if one not in used:
            problem(where, f"no row of {', '.join(sorted(t.split('/')[1][:-4] for t in SLICED_TABLES))} is in the slice {one}. Check the spelling.")

    check_second_packet(rules)
    check_envelopes(rules)

    for name, preset in (rules or {}).items():
        if preset.get("bPriceFollowsScore") != "True" or not grades:
            continue
        points = [(grade, num(grades[grade], "AtScore")) for grade in GRADES if grade in grades
                  and (num(grades[grade], "Version") <= num(preset, "DemoVersion") or grades[grade].get("Slice") in slices_of(preset))]
        points = [(grade, at) for grade, at in points if at]
        if not points:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, bPriceFollowsScore",
                    "the price follows the score, so DT_GradePrices needs an AtScore on at least one row this preset plays.")
        for (higher, high), (lower, low) in zip(points, points[1:]):
            if high <= low:
                problem(f"Data/Economy/DT_GradePrices.csv, row {higher}, AtScore",
                        f"{high:g} has to be above {lower}'s {low:g}: a better grade is paid at a higher score.")
            more, less = num(grades[higher], "PriceMultiplier"), num(grades[lower], "PriceMultiplier")
            if more is not None and less is not None and more <= less:
                problem(f"Data/Economy/DT_GradePrices.csv, row {higher}, PriceMultiplier",
                        f"{more:g} has to be above {lower}'s {less:g}, because the price follows the score: a better bud can't sell for less.")
        if points and (len(points) < 2 or "Good" not in dict(points) or num(grades["Good"], "PriceMultiplier") != 1):
            problem(f"Data/Core/DT_GameRules.csv, row {name}, bPriceFollowsScore",
                    "the price follows the score, so DT_GradePrices needs an AtScore on Good, with a PriceMultiplier of 1 (a "
                    "regular's usual), and on at least one other row this preset plays.")


def num(row, column):
    try:
        return float(row[column])
    except (KeyError, ValueError):
        return None


def check_character(rules, creator, pronouns, colors, parts, looks, voices, sliders):
    """Cross-checks for the character creator's tables, explained in Data/Character/README.md."""
    folder = "Data/Character"

    def color_of(where, row_name, column, value, palette):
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
            palette, default = row.get("ColorPalette"), row.get("DefaultColor", "")
            if palette == "None" and default != "None":
                problem(f"{where}, row {name}", "has a DefaultColor but ColorPalette is None.")
            elif palette in PALETTES and default != "None":
                color_of(where, name, "DefaultColor", default, palette)
            is_top = row.get("Slot") == "Top"
            if is_top and row.get("Sleeves") == "None":
                problem(f"{where}, row {name}",
                        "a Top needs Sleeves set to Sleeveless, Short or Long, so the first-person arms match it.")
            if not is_top and row.get("Sleeves") != "None":
                problem(f"{where}, row {name}", "only a Top has Sleeves; set it to None.")

    if looks:
        where = f"{folder}/DT_LookPresets.csv"
        for name, row in looks.items():
            for slot in SLOTS:
                value = row.get(slot, "")
                if parts and value in parts and parts[value].get("Slot") != slot:
                    problem(f"{where}, row {name}, {slot}",
                            f"'{value}' is a {parts[value].get('Slot')} part, not a {slot} part.")
            for column, palette in LOOK_COLORS.items():
                color_of(where, name, column, row.get(column, ""), palette)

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
                problem(f"{where}, row {name}", "has no preset of the same name in DT_GameRules.")
                continue
            version = num(rules[name], "DemoVersion")
            shown = row.get("bShowCreator") == "True"
            for column, target, table in (("DefaultLook", "DT_LookPresets", looks),
                                          ("DefaultPronouns", "DT_PronounSets", pronouns),
                                          ("DefaultVoice", "DT_VoiceSets", voices)):
                value = row.get(column, "")
                if shown and value == "None":
                    problem(f"{where}, row {name}, {column}", "the creator is shown, so it needs a default.")
                late = arrives_too_late({"Version": version}, (table or {}).get(value, {}))
                if late:
                    problem(f"{where}, row {name}, {column}", f"{value} {late[0]}, and the {name} preset {late[1]}. Put an earlier row of {target}.")
            low, high = num(row, "NameMinLength"), num(row, "NameMaxLength")
            if low is not None and high is not None and low > high:
                problem(f"{where}, row {name}", "NameMinLength is longer than NameMaxLength.")
            low, base, high = num(row, "HeightMinCm"), num(row, "BaseHeightCm"), num(row, "HeightMaxCm")
            if None not in (low, base, high) and not low <= base <= high:
                problem(f"{where}, row {name}", "BaseHeightCm should sit between HeightMinCm and HeightMaxCm.")


# The longest text that still fits its box at the largest text size. Screen rows wrap, so they have no limit.
SCREEN_TEXT_FITS = {"Verb": 24, "Reason": 40, "Hint": 40, "Tip": 110}    # docs/ui/screen-text.md, "How long a row may be"


def prototype_names():
    """The stash jar's name and the names the name screen suggests, from Tools/prototype/names.csv."""
    stash, suggestions = None, []
    path = ROOT / "Tools/prototype/names.csv"
    if path.is_file():
        try:
            with path.open(newline="", encoding="utf-8") as file:
                for row in csv.DictReader(file):
                    if row.get("Use") == "Stash":
                        stash = row.get("Name")
                    elif row.get("Use") == "Suggestion":
                        suggestions.append(row.get("Name") or "")
        except (UnicodeError, csv.Error):
            problem("Tools/prototype/names.csv", f"can't be read as a table. {BRING_BACK}")
    return stash, suggestions


def check_screen_text(rows):
    """The words on the screens: each fits its box, and the code finds each by its name."""
    where = "Data/UI/DT_ScreenText.csv"
    for name, row in rows.items():
        kind, text, most = row["Kind"], row["Text"], SCREEN_TEXT_FITS.get(row["Kind"])
        if kind != "Screen" and not name.startswith(f"{kind}_"):
            problem(f"{where}, row {name}", f"is a {kind}, so its name has to start with {kind}_, such as {kind}_{name.rpartition('_')[2]}.")
        if most and len(text) > most:
            problem(f"{where}, row {name}, Text", f"is {len(text)} characters, and a {kind} only has room for {most}. Shorten it.")
        if most and "{" in text:
            problem(f"{where}, row {name}, Text", f"has a {{Token}}, and nothing fills those in for a {kind}. Write the words out.")
        plain = name.removesuffix("_Pad").removesuffix("_Press")
        if kind == "Hint" and plain != name and plain not in rows:
            problem(f"{where}, row {name}", f"needs a row {plain} too, for a mouse and keyboard.")
    for day in WEEKDAYS:
        for name in (f"Day_{day}", f"DayShort_{day}"):
            if name not in rows:
                problem(where, f"has no row {name}. The screens show every weekday, so each needs both names.")


def name_words(text):
    """What NameSim makes of a name: its key (small letters without accents, and digits), and where in the key a word starts."""
    plain = {"ø": "o", "đ": "d", "ð": "d", "ħ": "h", "ı": "i", "ĸ": "k", "ŀ": "l", "ł": "l", "ŉ": "n", "ŋ": "n", "ß": "s", "ŧ": "t"}
    made, starts, new_word = [], set(), True
    for char in text:
        if not ("0" <= char <= "9" or "a" <= char.lower() <= "z" or ("\u00c0" <= char <= "\u017e" and char not in "×÷")):
            new_word = new_word or char in " -"
            continue
        if new_word:
            starts.add(len(made))
        new_word = False
        small = unicodedata.normalize("NFD", char)[0].lower()
        made.append(plain.get(small, small))
    return "".join(made), starts


def name_key(text):
    return name_words(text)[0]


def name_refused(refused, match, typed):
    """NameSim::Refuses: Whole is the whole name, Contains is whole words anywhere in it."""
    key, (typed_key, starts) = name_key(refused), name_words(typed)
    if not key or match == "Whole":
        return bool(key) and typed_key == key
    at = typed_key.find(key)
    while at >= 0:
        if at in starts and (at + len(key) == len(typed_key) or at + len(key) in starts):
            return True
        at = typed_key.find(key, at + 1)
    return False


def check_refused_names(rows, stash_name, suggestions):
    """The list of names nobody may take refuses what it should, once, and no ordinary word by accident."""
    where = f"Data/{REFUSED_NAMES}"
    sound = {}      # the rows that refuse something: a row with a problem can't make a later one a repeat
    for name, row in rows.items():
        spot, words, key = f"{where}, row {name}", row["Refused"], name_key(row["Refused"])
        if not name.startswith(f"{row['Kind']}_"):
            problem(spot, f"is a name of the kind {row['Kind']}, so its row name has to start with {row['Kind']}_.")
        if re.search(r"[^0-9A-Za-z\u00c0-\u00d6\u00d8-\u00f6\u00f8-\u017e '-]", words) or words != " ".join(words.split()):
            problem(f"{spot}, Refused", f'"{words}" has a character a player can\'t type in the name box, or a space too many. '
                                        "Use letters, digits, single spaces, hyphens and straight apostrophes.")
        if not key:
            problem(f"{spot}, Refused", "has no letters or digits, so it would refuse nothing.")
            continue
        if row["Match"] == "Contains" and len(key) < CONTAINS_KEY_MIN:
            problem(f"{spot}, Match", f'is Contains, but "{words}" is only {len(key)} letters: it would refuse ordinary words. '
                                      f"Put Whole, which refuses the name only by itself.")
            continue
        other = next((other for other, (refused, match) in sound.items() if name_refused(refused, match, words)), None)
        if other:
            problem(f"{spot}, Refused", f"is already refused by the row {other}: capitals, accents, spaces, hyphens and apostrophes "
                                        "don't count. Delete one of the two.")
            continue
        sound[name] = (words, row["Match"])

    def refused_by(typed):
        return next((name for name, (refused, match) in sound.items() if name_refused(refused, match, typed)), None)

    if stash_name and not refused_by(stash_name):
        problem(where, f'has no row that refuses "{stash_name}", the stash jar\'s name (ProductName in Data/Story/Tokens.csv is '
                       "always that for the jar). Add an Own_ row for it.")
    for suggestion in suggestions:
        if refused_by(suggestion):
            problem(f"{where}, row {refused_by(suggestion)}", f'refuses "{suggestion}", which the name screen suggests '
                                                             "(Tools/prototype/names.csv). Narrow the row or change the suggestion.")


def check_onboarding(rows):
    """The nudges for a player who stalls: every step of the first ten minutes, in an order that can happen."""
    where = f"Data/{ONBOARDING}"
    orders = {}
    for name, row in rows.items():
        spot, order = f"{where}, row {name}", num(row, "Order")
        if order in orders:
            problem(f"{spot}, Order", f"is {row['Order']}, the same as the row {orders[order]}. Give each step its own place.")
        orders[order] = name
        after = row["StartsAfter"]
        if after in rows:
            if num(rows[after], "Order") >= order:
                problem(f"{spot}, StartsAfter", f"is {after}, which comes later in the Order column. A step can only wait for one before it.")
            if num(rows[after], "Version") > num(row, "Version"):
                problem(f"{spot}, StartsAfter", f"is {after}, which only arrives in version {rows[after]['Version']}.")
        elif after not in ONBOARDING_STARTS:
            problem(f"{spot}, StartsAfter", f'"{after}" is not another step and not one of {", ".join(ONBOARDING_STARTS)}. '
                                            f"{pick(after, [*rows, *ONBOARDING_STARTS])}")
        timed_here = row["Clock"] in ("RealSeconds", "GameMinutes")
        if timed_here and num(row, "StallFor") <= 0:
            problem(f"{spot}, StallFor", f"is {row['StallFor']}, so the nudge would play at once. Put how long to wait, in {row['Clock']}.")
        if not timed_here and num(row, "StallFor"):
            problem(f"{spot}, StallFor", f"is {row['StallFor']}, but the Clock is {row['Clock']}: its timing lives in that system's own "
                                         "table, and two copies of a number drift apart. Put 0.")
        if (row["Plays"] == "UntilDone") == timed_here:
            problem(f"{spot}, Plays", f"is {row['Plays']}, and the Clock is {row['Clock']}. A step timed by this table plays once a day or "
                                      "once a quiet stretch; only the phone and the door repeat until it's done.")
        if row["CompletesOn"] == "None":
            problem(f"{spot}, CompletesOn", "is None, so the step could never be finished and would nudge every day for good.")
        if row["NudgeTarget"] == "None":
            problem(f"{spot}, NudgeTarget", "is None. A nudge happens at the thing that comes next, so name its Blueprint.")
        if row["NudgeSound"] == "None" and row["NudgeMotion"] == "None" and timed_here:
            problem(f"{spot}, NudgeSound", "and NudgeMotion are both None, so nothing would happen. A nudge is a sound, a small movement, or both.")
    for step in ONBOARDING_STEPS:
        if step not in rows:
            problem(where, f"has no row {step}. Version one's first ten minutes teach it without words, so it needs a nudge.")
        elif num(rows[step], "Version") != 1:
            problem(f"{where}, row {step}, Version", f"is {rows[step]['Version']}. The first ten minutes are version one's, so put 1.")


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
            low, high, step = (num(row, c) for c in ("MinValue", "MaxValue", "Step"))
            if kind == "Slider":
                if not NUMBER.match(default):
                    problem(spot, f"DefaultValue '{default}' should be a number for a Slider.")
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
            if not SETTING_WORD.match(value):
                problem(spot, f"Value '{value}' should be one word or a whole number. It's what gets saved; DisplayName is what players read.")
            if (setting, value) in seen:
                problem(spot, f"{setting} already has an option with the Value {value}.")
            seen.add((setting, value))

    if captions is not None:
        where = "Data/UI/DT_SoundCaptions.csv"
        made = {path.stem for path in ART.rglob("SW_*.wav")}
        for name, row in captions.items():
            spot = f"{where}, row {name}"
            caption = row.get("Caption", "")
            if not (caption.startswith("[") and caption.endswith("]")):
                problem(spot, "Caption should be in square brackets, like [Phone buzzes], so nobody mistakes it for speech.")
            if len(caption) > 40:
                problem(spot, f"Caption is {len(caption)} characters; keep it to one line of 40.")
            sound = row.get("Sound", "")
            wanted = f"SW_{sound.partition('_')[2]}_01" if sound.startswith("MS_") else sound
            if sound != "None" and ART.is_dir() and wanted not in made:
                problem(f"{spot}, Sound", f"there is no {wanted}.wav under SourceArt. An MS_ sound needs its takes, from _01 up.")


def check_soundscape(rows):
    """Links and design rules for DT_Soundscape, explained in docs/audio/README.md."""
    where = f"Data/{SOUNDSCAPE}"
    places = {}
    if STUDIO_LAYOUT.is_file():
        try:
            with STUDIO_LAYOUT.open(newline="", encoding="utf-8") as f:
                places = {row["Name"]: row for row in csv.DictReader(f)}
        except (UnicodeError, csv.Error, KeyError):
            problem("docs/level/studio-layout.csv", f"can't be read as a table. {BRING_BACK}")
    files = {path.stem for path in SOUND_SOURCES.rglob("*.wav")}
    used = set()
    for name, row in rows.items():
        spot = f"{where}, row {name}"
        version, kind = num(row, "Version"), row.get("Kind")
        sound, takes, event = row.get("Sound", ""), num(row, "Takes") or 1, row.get("StartsOn", "")

        if sound == "None":
            problem(f"{spot}, Sound", "every row needs a sound.")
            continue
        asset, prefix = sound.rpartition(".")[2], "MS_" if takes > 1 else "SW_"
        if not asset.startswith(prefix):
            problem(f"{spot}, Sound", f"with Takes {row['Takes']}, its name has to start with {prefix}.")
        wanted = [f"SW_{asset.partition('_')[2]}_{take:02d}" for take in range(1, int(takes) + 1)] if takes > 1 else [asset]
        used.update(wanted)
        for missing in sorted(set(wanted) - files):
            problem(f"{spot}, Sound", f"there is no {missing}.wav under SourceArt/Audio.")
        if (kind == "Loop") != asset.endswith("_Loop") and kind != "Spot":
            problem(f"{spot}, Sound", "a Loop needs a file whose name ends in _Loop, and a Cue needs one that doesn't.")

        place = row.get("Place", "")
        if place != "Room" and places:
            if place not in places:
                problem(f"{spot}, Place", f'"{place}" is not a Name in docs/level/studio-layout.csv. {pick(place, ["Room", *places])}')
            elif version is not None and int(places[place]["Version"]) > version:
                problem(f"{spot}, Place", f"{place} only arrives in version {places[place]['Version']}.")

        start, end = num(row, "FromHour"), num(row, "ToHour")
        if None not in (start, end) and start == end:
            problem(f"{spot}, ToHour", "is the same as FromHour, so it would never play. Put 24, with 0 in FromHour, for all day.")
        low, high = num(row, "MinTension"), num(row, "MaxTension")
        if None not in (low, high) and low > high:
            problem(f"{spot}, MinTension", f"{row['MinTension']} is above MaxTension ({row['MaxTension']}), so it would never play. Put a lower number.")
        if version == 1 and low:
            problem(f"{spot}, MinTension", "version one has no heat, so tension stays at 0 and this would never play. Put 0.")

        hush, hush_seconds = row.get("HushedBy", ""), num(row, "HushSeconds")
        if hush_seconds is not None and (hush != "None") != (hush_seconds > 0):
            problem(f"{spot}, HushSeconds", "goes together with HushedBy: put an event and how long the sound stays off, or None and 0.")
        if kind == "Cue" and event == "None":
            problem(f"{spot}, StartsOn", "a Cue plays once when something happens, so it needs an event.")
        shortest, longest = num(row, "MinGapSeconds"), num(row, "MaxGapSeconds")
        if None not in (shortest, longest):
            if kind == "Spot" and not 0 < shortest <= longest:
                problem(f"{spot}, MinGapSeconds", "a Spot needs a MinGapSeconds above 0 and a MaxGapSeconds at least as long.")
            if kind != "Spot" and (shortest or longest):
                problem(f"{spot}, MinGapSeconds", "only a Spot has gaps. Put 0 in MinGapSeconds and MaxGapSeconds.")
        if num(row, "Volume") == 0:
            problem(f"{spot}, Volume", "is 0, so nobody would hear it.")
    for unused in sorted(files - used):
        problem(where, f"SourceArt/Audio has {unused}.wav, but no row plays it.")


def check_hand_sounds(rows, captions):
    """Links for DT_HandSounds: every take of every sound is a file in the folder the row names."""
    where = f"Data/{HAND_SOUNDS}"
    # The game shows a caption by the row's name, so a captioned sound has the same name in both tables.
    for name, row in rows.items():
        spot = f"{where}, row {name}"
        path, _, asset = row.get("Sound", "").rpartition(".")
        captioned = [caption for caption, words in captions.items() if words["Sound"] == asset]
        if captioned and name not in captioned:
            problem(f"{spot}, Name", f"has to be {captioned[0]}, the name of its caption in Data/UI/DT_SoundCaptions.csv.")
        takes = int(num(row, "Takes") or 1)
        if not asset.startswith("MS_" if takes > 1 else "SW_"):
            problem(f"{spot}, Sound", f"with Takes {takes}, its name has to start with {'MS_' if takes > 1 else 'SW_'}.")
            continue
        folder = ART.joinpath(*path.split("/")[3:-1])
        wanted = [f"SW_{asset[3:]}_{take:02d}" for take in range(1, takes + 1)] if takes > 1 else [asset]
        for missing in (file for file in wanted if not (folder / f"{file}.wav").is_file()):
            problem(f"{spot}, Sound", f"there is no {missing}.wav in {folder.relative_to(ROOT).as_posix()}.")
        if num(row, "Volume") == 0:
            problem(f"{spot}, Volume", "is 0, so nobody would hear it.")


def check_crafting(equipment, items, recipes, steps):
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
            problem(f"{items_where}, row {name}", "has the same name as a row in DT_Equipment. "
                                                     "Recipes look names up in both tables, so rename one of them.")
    for name, row in items.items():
        each = {"Grams": "gram", "Dollars": "dollar"}.get(row.get("Unit"))
        if row.get("HeatIfBinned", "None") != "None" and each:
            problem(f"{items_where}, row {name}, HeatIfBinned", f"is {row['HeatIfBinned']}, but {name} is measured in {each}s, and every {each} in the bin "
                                                                "would raise that heat again. Put None, or Count in Unit.")
    things = {**equipment, **items}

    steps_by_recipe = {}
    for name, row in steps.items():
        recipe = row.get("Recipe", "")
        spot = f"{steps_where}, row {name}"
        steps_by_recipe.setdefault(recipe, []).append((name, row))
        version, recipe_version = num(row, "Version"), num(recipes[recipe], "Version")
        if version is not None and recipe_version is not None and version != recipe_version:
            problem(f"{spot}, Version", f"is {version:g}, but its recipe {recipe} is version {recipe_version:g}. "
                          "A step arrives with its recipe.")
        perfect, hazard_beyond = num(row, "PerfectBand"), num(row, "HazardBeyond")
        has_hazard = row.get("Hazard", "None") != "None"
        if has_hazard and not hazard_beyond:
            problem(f"{spot}, HazardBeyond", "is 0, so the Hazard can never go off. Put how far off target sets it off.")
        if hazard_beyond and not has_hazard:
            problem(f"{spot}, Hazard", "is None, but HazardBeyond is set. Put the heat event it sets off, or 0 in HazardBeyond.")
        if hazard_beyond and perfect is not None and hazard_beyond <= perfect:
            problem(f"{spot}, HazardBeyond", "has to be bigger than PerfectBand, or a perfect step sets off the hazard.")
        if row.get("bHazardRuinsOutput") == "True" and not has_hazard:
            problem(f"{spot}, bHazardRuinsOutput", "is True, but the step has no Hazard. Put False.")
        control, source = row.get("Control"), row.get("TargetSource")
        if control == "Trim" and num(row, "Repeats") == 0:
            problem(f"{spot}, Repeats", "is 0, so the trim mini-game would ask for no cuts. Put how many cuts it asks for.")
        if control == "Weight" and has_hazard:
            problem(f"{spot}, Hazard", "a Weight step is a measurement and can't have a hazard. Put None, and 0 in HazardBeyond.")
        if source == "Order":
            if control != "Weight":
                problem(f"{spot}, TargetSource", "only a Weight step can take its target from the order. Put Fixed.")
            if num(row, "Target"):
                problem(f"{spot}, Target", "has to be 0 when TargetSource is Order: the order's grams are the target. Put 0.")

    for name, row in recipes.items():
        spot = f"{recipes_where}, row {name}"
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
                    problem(f"{spot}, {column}Amount", f"is set, but {column} is None. Put 0, or name the {column}.")
            elif amount == 0:
                unit = things.get(item, {}).get("Unit")
                if unit != "Grams" or not weighs_to_order:
                    problem(f"{spot}, {column}Amount", f"is 0, but the recipe uses {item}. Put how many. Only a Grams item weighed out by a Weight step "
                                  "with TargetSource Order may leave its amount at 0.")
        output, output_amount = row.get("Output", "None"), num(row, "OutputAmount")
        if output_amount == 0 and things.get(output, {}).get("Unit") != "Grams":
            problem(f"{spot}, OutputAmount", "is 0, so the recipe makes nothing. Put how many. Only a Grams output, whose weight comes from somewhere else "
                          "such as the plant sim, may be 0.")
        if row.get("Byproduct", "None") == "None" and num(row, "ByproductAmount"):
            problem(f"{spot}, ByproductAmount", "is set, but Byproduct is None. Put 0, or name the Byproduct.")
        if row.get("Byproduct", "None") != "None" and not num(row, "ByproductAmount"):
            problem(f"{spot}, ByproductAmount", "is 0, but Byproduct is set. Put how many, or None in Byproduct.")


def check_learning(rows_of):
    """Every recipe can be learned as soon as it arrives, and every lesson is one that really happens (C14)."""
    lessons, recipes = rows_of("Crafting/DT_RecipeLearning.csv"), rows_of("Crafting/DT_Recipes.csv")
    if lessons is None or recipes is None:
        return
    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    scenes = rows_of("Story/DT_StoryScenes.csv")
    from_start = {row["Recipe"]: name for name, row in lessons.items() if row["LearnedFrom"] == "Start"}
    for name, row in recipes.items():
        versions = [num(lesson, "Version") for lesson in lessons.values() if lesson["Recipe"] == name]
        spot = f"Data/Crafting/DT_Recipes.csv, row {name}"
        if not versions:
            problem(spot, "has no row in DT_RecipeLearning, so no player could ever learn it. Add one: LearnedFrom Start if they simply know it.")
        elif min(versions) > num(row, "Version"):
            problem(spot, f"arrives in version {row['Version']}, but DT_RecipeLearning only teaches it from version {min(versions):g}. "
                          "Make the two the same.")

    # The people who teach a recipe in the demo, as DT_Unlocks has them.
    taught = {(row["GrantRow"], row["Through"], row["Version"]) for row in unlocks.values()
              if row["GrantKind"] == "Recipe" and row["Route"] == "People" and num(row, "Version")}
    for name, row in lessons.items():
        spot = f"Data/Crafting/DT_RecipeLearning.csv, row {name}"
        source, event, teacher = row["LearnedFrom"], row["Event"], row["Teacher"]
        if source == "Start":
            if event != "None":
                problem(f"{spot}, Event", "is set, but the recipe is known from the start, so nothing has to happen. Put None.")
        elif row["Recipe"] in from_start:
            problem(f"{spot}, Recipe", f"{row['Recipe']} is already known from the start (row {from_start[row['Recipe']]}), so this would never "
                                       "teach it. Delete one of the two rows.")
        if source != "Person":
            if teacher != "None":
                problem(f"{spot}, Teacher", "only a Person has a teacher. Put None, or Person in LearnedFrom.")
            if source == "Room" and not event.startswith("Room."):
                problem(f"{spot}, Event", "has to be the event the room sends when the player finds it, such as Room.Floorboard.Opened.")
            continue
        if teacher == "None":
            problem(f"{spot}, Teacher", "is None. Put who teaches it: a row of DT_Contacts.")
            continue
        sent = {line["Event"] for line in (scenes or {}).values() if line["Event"] and num(line, "Version") <= num(row, "Version")}
        if not event.startswith(f"Contact.{teacher}."):
            problem(f"{spot}, Event", f"has to start with Contact.{teacher}., so it's {teacher} who teaches it.")
        elif scenes is not None and event not in sent:
            theirs = sorted(tag for tag in sent if tag.startswith(f"Contact.{teacher}."))
            problem(f"{spot}, Event", f"no line of dialogue sends {event} by version {row['Version']}, so nobody would ever teach it. "
                                      + (f"Put {in_words(theirs)}." if theirs else "Add the scene to DT_StoryScenes."))
        if (row["Recipe"], teacher, row["Version"]) not in taught:
            problem(f"{spot}, Teacher", f"DT_Unlocks has no People route to {row['Recipe']} through {teacher} in version {row['Version']}. "
                                        "The two tables have to agree on who teaches what, and when.")
    lessons_from_people = {(row["Recipe"], row["Teacher"], row["Version"]) for row in lessons.values() if row["LearnedFrom"] == "Person"}
    for name, row in unlocks.items():
        route = (row["GrantRow"], row["Through"], row["Version"])
        # A lesson with no teacher has been reported above. Saying it twice wouldn't help.
        if route in taught - lessons_from_people and (row["GrantRow"], "None", row["Version"]) not in lessons_from_people:
            problem(f"Data/Progression/DT_Unlocks.csv, row {name}, Through", f"says {row['Through']} teaches {row['GrantRow']} in version "
                    f"{row['Version']}, but no Person row in DT_RecipeLearning does.")


def check_gear_catalog(catalog, equipment):
    """The catalogue is gear the game can't sell yet, so nothing in it may already be a row of DT_Equipment."""
    for name in catalog:
        if name in equipment:
            problem(f"Growing/DT_GearCatalog.csv, row {name}", "is also a row of DT_Equipment. Once an item is in the game, "
                    "delete its row from the catalogue.")


def check_stash(rows_of):
    """Design rules for hiding spots: their rows in DT_Equipment, and what fits in them and how long they look new in DT_StashRules."""
    equipment = rows_of("Growing/DT_Equipment.csv") or {}
    if equipment.get(STASH_SPOT, {}).get("Effect", "Concealment") != "Concealment":
        problem(f"Data/Growing/DT_Equipment.csv, row {STASH_SPOT}, Effect",
                f"is {equipment[STASH_SPOT]['Effect']}, and the stash model reads how well this spot hides things from it. Put Concealment.")
    spots = {name: row for name, row in equipment.items() if row["Effect"] == "Concealment"}
    for name, row in spots.items():
        where = f"Data/Growing/DT_Equipment.csv, row {name}"
        best = num(row, "EffectAmount")
        if not num(row, "SizeLiters"):
            problem(f"{where}, SizeLiters", "is 0, so this hiding spot holds nothing. Put how many liters it holds.")
        if not best:
            problem(f"{where}, EffectAmount", "is 0, so this hiding spot hides nothing. Put its concealment with a perfect build, below 100.")
        elif best >= 100:
            problem(f"{where}, EffectAmount", f"{row['EffectAmount']} has to be below 100, or no search could ever find this hiding spot.")

    rules = rows_of(STASH_RULES)
    if rules is None:
        return
    if "Demo" not in rules:
        problem(f"Data/{STASH_RULES}", "needs a row named Demo: the stash model reads that row.")
    # A recipe that takes a hiding spot in and gives the same one back takes its new look off.
    aged = {row["Output"] for row in (rows_of("Crafting/DT_Recipes.csv") or {}).values()
            if row["Family"] == "Build" and row["Output"] in (row["Input1"], row["Input2"])}
    if any(num(row, "FreshDays") for row in rules.values()):
        for name in sorted(set(spots) - aged):
            problem(f"Data/Growing/DT_Equipment.csv, row {name}", "looks new for FreshDays (DT_StashRules), but no Build recipe takes it in and gives it back, "
                                                                  "so nobody could take the new look off. Add one, like Age_FloorStash.")
    first = min(spots, key=lambda name: num(spots[name], "Version"), default=None)
    road = rows_of("Road/DT_RoadRules.csv") or {}
    for name, row in rules.items():
        where = f"Data/{STASH_RULES}, row {name}"
        if first and num(row, "Version") > num(spots[first], "Version"):
            arrives = spots[first]["Version"]
            problem(f"{where}, Version", f"is {row['Version']}, but {first} arrives in version {arrives}. Put {arrives}, or nothing fits in it until then.")
        if num(row, "FreshDays") and num(row, "FreshConcealmentPercent") == 100:
            problem(f"{where}, FreshConcealmentPercent", "is 100, so new work is as hard to find as old work. Put less, or 0 in FreshDays.")
        differ = [other for other in road if num(road[other], "LitersPer100Grams") != num(row, "LitersPer100Grams")]
        if differ:
            theirs = road[differ[0]]["LitersPer100Grams"]
            problem(f"{where}, LitersPer100Grams", f"is {row['LitersPer100Grams']}, but DT_RoadRules ({in_words(differ, 'and')}) says {theirs}. "
                                                   f"Put {theirs}, or change them together: a bag takes the same room under the floor as in a car.")


def words_of(name):
    """The words in a row name or an event tag, in small letters: Room.QuietNeighbor.Tried is room, quiet, neighbor, tried."""
    return [word.lower() for word in re.findall(r"[A-Z]+(?![a-z])|[A-Z]?[a-z0-9]+", name)]


def product_named_in(name, products):
    """The first of these products whose words are in the name, one after the other, or None."""
    words = words_of(name)
    for product in sorted(products):
        theirs = words_of(product)
        if any(words[start:start + len(theirs)] == theirs for start in range(len(words))):
            return product
    return None


def check_nerve(rows_of):
    """The player's Nerve (C13 and M9): real events, bands that climb, and nothing the player grows or sells that calms (content rule 3)."""
    rules, events, bands = (rows_of(table) for table in (NERVE_RULES, "Nerve/DT_NerveEvents.csv", "Nerve/DT_NerveBands.csv"))
    if rules is not None and "Demo" not in rules:
        problem(f"Data/{NERVE_RULES}", "needs a row named Demo: the Nerve model reads that row.")

    products = {name for name, row in (rows_of("Crafting/DT_CraftItems.csv") or {}).items() if row["Kind"] == "Product"}
    products.update(rows_of("Growing/DT_PlantStrains.csv") or {}, rows_of("Products/DT_Products.csv") or {})
    tags = {row["Tag"] for row in (rows_of("Story/DT_StoryTags.csv") or {}).values()}
    listed = {}
    for name, row in (events or {}).items():
        where, event = f"Data/Nerve/DT_NerveEvents.csv, row {name}", row["Event"]
        change, jolt = num(row, "NerveChange"), num(row, "Jolt")
        if change < 0:
            product = product_named_in(name, products) or product_named_in(event, products)
            if product or event.startswith((*NO_PRACTICE_FROM, "Product.")):
                problem(f"{where}, NerveChange", f"{row['NerveChange']} would let {product or event} calm the player. Using product never helps "
                                                 "them (content rule 3): only ordinary life calms, such as sleep, a meal or a call home. Delete the row.")
                continue
            if jolt:
                problem(f"{where}, Jolt", f"is {row['Jolt']}, but NerveChange is below 0, so this is something calming, and that never startles anyone. Put 0.")
        elif not change and not jolt:
            problem(f"{where}, NerveChange", "is 0 and so is Jolt, so this row does nothing. Put how much it rattles the player, or delete the row.")
        if tags and event not in tags:
            problem(f"{where}, Event", f"'{event}' is not a Tag in DT_StoryTags, so it would never happen. {pick(event, sorted(tags))}")
        if event in listed:
            problem(f"{where}, Event", f"{event} is already in row {listed[event]}, and only the first one counts. Keep one of the two.")
        listed.setdefault(event, name)

    before = None
    for name, row in (bands or {}).items():
        where = f"Data/Nerve/DT_NerveBands.csv, row {name}"
        if before is None:
            if num(row, "MinNerve"):
                problem(f"{where}, MinNerve", f"{row['MinNerve']} has to start at 0, so there's a row for a calm player.")
            if num(row, "Steadiness") != 1:
                problem(f"{where}, Steadiness", f"{row['Steadiness']} has to be 1 in the first row: calm hands are steady.")
            for rule in (rules or {}).values():
                if num(row, "Version") > num(rule, "Version"):
                    problem(f"{where}, Version", f"is {row['Version']}, but Nerve arrives in version {rule['Version']}. Put {rule['Version']}.")
        else:
            if num(row, "MinNerve") <= num(bands[before], "MinNerve"):
                problem(f"{where}, MinNerve", f"{row['MinNerve']} has to be above {before} ({bands[before]['MinNerve']}): the rows go from calm to rattled.")
            if num(row, "Steadiness") > num(bands[before], "Steadiness"):
                problem(f"{where}, Steadiness", f"{row['Steadiness']} can't be above {before} ({bands[before]['Steadiness']}): "
                                                "more Nerve never makes hands steadier.")
        before = name


def check_cash(rows_of):
    """Design rules for cash banded into bricks: a brick has to take less room and less counting than the same cash loose."""
    rules, recipes = rows_of("Economy/DT_CashRules.csv"), rows_of("Crafting/DT_Recipes.csv")
    if rules is None or recipes is None:
        return
    if "Demo" not in rules:
        problem("Data/Economy/DT_CashRules.csv", "needs a row named Demo: the cash bricks read that row.")
    banding = recipes.get("Band_Cash")
    if banding is None:
        problem("Data/Crafting/DT_Recipes.csv", "needs a recipe named Band_Cash: its Input1Amount is how much cash goes in a brick.")
        return
    if banding["Input1"] != "LooseCash":
        problem("Data/Crafting/DT_Recipes.csv, row Band_Cash, Input1", f"is {banding['Input1']}, but a brick is made of cash. Put LooseCash.")
    dollars, arrives = num(banding, "Input1Amount"), num(banding, "Version")
    stash = (rows_of(STASH_RULES) or {}).get("Demo", {})
    for name, row in rules.items():
        where = f"Data/Economy/DT_CashRules.csv, row {name}"
        if num(row, "Version") > arrives:
            problem(f"{where}, Version", f"is {row['Version']}, but Band_Cash arrives in version {arrives:g}. Put {arrives:g}, or banding does nothing until then.")
        loose_liters = num(stash, "LitersPer1000USD")
        if loose_liters is not None and num(row, "BrickLitersPer1000USD") >= loose_liters:
            problem(f"{where}, BrickLitersPer1000USD", f"is {row['BrickLitersPer1000USD']}, but the same cash takes {loose_liters:g} loose (DT_StashRules), "
                                                       "so banding it saves no room. Put less.")
        loose_minutes = num(row, "CountMinutesPer1000USD") * dollars / 1000
        if dollars and num(row, "CountMinutesPerBrick") >= loose_minutes:
            problem(f"{where}, CountMinutesPerBrick", f"is {row['CountMinutesPerBrick']}, but the ${dollars:g} in a brick takes {loose_minutes:g} minutes loose, "
                                                      "so banding it saves no counting. Put less.")


def check_samples(rows_of):
    """Design rules for free samples: one weighed out right is one a regular will take, and it uses up what is weighed."""
    trust, recipes, steps = rows_of("Economy/DT_TrustRules.csv"), rows_of("Crafting/DT_Recipes.csv"), rows_of("Crafting/DT_RecipeSteps.csv")
    if trust is None or recipes is None or steps is None:
        return
    bagging = recipes.get("Bag_Sample")
    if bagging is None:
        problem("Data/Crafting/DT_Recipes.csv", "needs a recipe named Bag_Sample: it's how a free sample is made.")
        return
    weigh = next((row for row in steps.values() if row["Recipe"] == "Bag_Sample" and row["Control"] == "Weight"), None)
    if weigh is None:
        problem("Data/Crafting/DT_Recipes.csv, row Bag_Sample", "has no Weight step in DT_RecipeSteps, so nothing says how much goes in a sample.")
        return
    target = num(weigh, "Target")
    if num(bagging, "Input1Amount") != target:
        problem("Data/Crafting/DT_Recipes.csv, row Bag_Sample, Input1Amount", f"is {bagging['Input1Amount']}, but the Weigh step in DT_RecipeSteps "
                                                                             f"aims for {target:g}, and that is what comes out of the jar. Put {target:g}.")
    lightest = round(target - num(weigh, "PerfectBand"), 4)
    for name, row in trust.items():
        if num(row, "SampleMinGrams") > lightest:
            problem(f"Data/Economy/DT_TrustRules.csv, row {name}, SampleMinGrams", f"is {row['SampleMinGrams']}, but Bag_Sample aims for {target:g} g, so a "
                                                                                   f"well-weighed sample could be refused at the door. Put {lightest:g} or less.")


def check_pre_rolls(rows_of):
    """Design rules for pre-rolls (C22): worth more than the same Shake in a bag, and less than the next grade up."""
    rules, recipes = rows_of("Economy/DT_PreRollRules.csv"), rows_of("Crafting/DT_Recipes.csv")
    if rules is None or recipes is None:
        return
    if "Demo" not in rules:
        problem("Data/Economy/DT_PreRollRules.csv", "needs a row named Demo: selling pre-rolls reads that row.")
    rolling = recipes.get("Roll_PreRolls")
    if rolling is None:
        problem("Data/Crafting/DT_Recipes.csv", "needs a recipe named Roll_PreRolls: without it there are no pre-rolls to sell.")
        return
    spot = "Data/Crafting/DT_Recipes.csv, row Roll_PreRolls"
    for column, item in (("Input1", "Buds"), ("Output", "PreRoll")):
        if rolling[column] != item:
            problem(f"{spot}, {column}", f"is {rolling[column]}, but the game takes the buds and hands over pre-rolls by these names. Put {item}.")
    grams, count, arrives = num(rolling, "Input1Amount"), num(rolling, "OutputAmount"), num(rolling, "Version")
    grades = rows_of("Economy/DT_GradePrices.csv") or {}
    # What a gram brings in a bag, from the regulars. An undercover buyer pays anything, so he doesn't count.
    pays = [num(row, "PaysPerGramUSD") for row in (rows_of("Economy/DT_Customers.csv") or {}).values() if row["bIsUndercover"] != "True"]
    for name, row in rules.items():
        where = f"Data/Economy/DT_PreRollRules.csv, row {name}"
        if num(row, "Version") != arrives:
            problem(f"{where}, Version", f"is {row['Version']}, but Roll_PreRolls arrives in version {arrives:g}. Make the two the same.")
        if not (grams and count and pays and "Shake" in grades and "Mids" in grades):
            continue
        per_gram = num(row, "PriceUSD") * count / grams
        shake, mids = (num(grades[grade], "PriceMultiplier") for grade in ("Shake", "Mids"))
        if per_gram <= max(pays) * shake:
            problem(f"{where}, PriceUSD", f"is {row['PriceUSD']}, which is ${per_gram:g} for a gram of Shake. A regular pays up to ${max(pays) * shake:g} "
                                          "for it in a bag, so nobody would roll any. Put more.")
        if per_gram >= min(pays) * mids:
            problem(f"{where}, PriceUSD", f"is {row['PriceUSD']}, which is ${per_gram:g} for a gram of Shake. Mids bring ${min(pays) * mids:g} in a bag, "
                                          "so it would pay to grow bad buds on purpose. Put less.")


def check_push_lines(reasons, customers, barks):
    """The regulars of version one have words for every reason they can give, and say their real payday, or nobody could check it."""
    lines = {}
    for bark in barks:
        lines.setdefault((bark["Speaker"], bark["Channel"], bark["Situation"]), []).append(bark["Line"])
    for name, customer in customers.items():
        if num(customer, "Version") > 1 or num(customer, "DiscountTryChance") <= 0:
            continue
        for reason, row in reasons.items():
            about_bag = row["TrueWhen"] == "BagLooksThin"
            if about_bag and num(customer, "BluffShare") <= 0:
                continue  # it's only ever a bluff
            for channel, ending in (("Door", ""), ("Text", "Text")):
                if row["Where"] not in (channel, "Either") or (about_bag and channel == "Text"):
                    continue
                situation = f"Push_{reason}{ending}"
                said = lines.get((name, channel, situation), [])
                if not said:
                    problem(f"Data/{BARKS}", f"needs a {name} line with Situation {situation} and Channel {channel}: a reason in DT_HaggleReasons they can give.")
                if row["TrueWhen"] == "PaydayNear" and any(customer["PayDay"].lower() not in line.lower() for line in said):
                    problem(f"Data/{BARKS}", f"has a {name} line for {situation} that doesn't say {customer['PayDay']}, their PayDay in DT_Customers.")


def check_bigger_bags(rows_of):
    """Design rules for bigger bags: they go up from the usual size, and a bigger one never costs more a gram."""
    sizes, customers = rows_of("Economy/DT_PackageSizes.csv"), rows_of("Economy/DT_Customers.csv")
    if sizes is None or customers is None:
        return
    order = sorted(sizes.items(), key=lambda size: num(size[1], "Grams"))
    for (smaller, less), (bigger, more) in zip(order, order[1:]):
        if num(more, "PriceShare") > num(less, "PriceShare"):
            problem(f"Data/Economy/DT_PackageSizes.csv, row {bigger}, PriceShare",
                    f"is {more['PriceShare']}, above {smaller}'s {less['PriceShare']}: a bigger bag would cost more a gram.")
    for name, row in customers.items():
        where = f"Data/Economy/DT_Customers.csv, row {name}, TopOrder"
        top, usual = sizes.get(row["TopOrder"]), sizes.get(row["UsualOrder"])
        if top and usual and num(top, "Grams") <= num(usual, "Grams"):
            problem(where, f"is {row['TopOrder']}, no bigger than their usual {row['UsualOrder']}. Put a bigger size, or None.")
        if top and row["bIsUndercover"] == "True":
            problem(where, "has to be None for an undercover buyer: he comes for the evidence, not for more of it.")
    for name, preset in (rows_of("Core/DT_GameRules.csv") or {}).items():
        if (num(preset, "BagsToStepUp") or 0) <= 0:
            continue
        missing = sorted({row["TopOrder"] for row in customers.values() if not arrives_too_late(preset, row)
                          and row["TopOrder"] in sizes and arrives_too_late(preset, sizes[row["TopOrder"]])})
        if missing:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, BagsToStepUp",
                    f"is on, but {' and '.join(missing)} isn't in this preset, so regulars who go up to it would stay on their usual size. "
                    "Give its row in DT_PackageSizes a Slice this preset plays.")
        if (num(preset, "BagsAWeekCovered") or 0) < 1:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, BagsAWeekCovered",
                    "is 0, so regulars who step up to a bigger bag could never pay for it. Put 1 or more, or 0 in BagsToStepUp to switch it off.")


def check_haggling(rows_of):
    """Design rules for pushes for a discount (M16): every push asks for something, and the tables can't contradict themselves."""
    reasons, customers = rows_of("Economy/DT_HaggleReasons.csv"), rows_of("Economy/DT_Customers.csv")
    if reasons is not None:
        for name, row in reasons.items():
            where = f"Data/Economy/DT_HaggleReasons.csv, row {name}"
            if row["Offer"] == "Share" and num(row, "OfferOff") <= 0:
                problem(f"{where}, OfferOff", f"is {row['OfferOff']}, so they'd push for nothing. A Share offer needs more than 0.")
            if row["TrueWhen"] == "BagLooksThin":
                for column, wanted in (("bCanBluff", "True"), ("Where", "Door")):
                    if row[column] != wanted:
                        problem(f"{where}, {column}", f"is {row[column]}, but a bag that shows it's thin never needs a push, so BagLooksThin "
                                                      f"is only ever a bluff at the door. Put {wanted}.")
        if not any(num(row, "Weight") > 0 and row["TrueWhen"] != "BagLooksThin" for row in reasons.values()):
            problem("Data/Economy/DT_HaggleReasons.csv", "needs a reason with a Weight above 0 that can be true (not BagLooksThin), "
                                                         "or nobody honest would ever push.")
    for name, preset in (rows_of("Core/DT_GameRules.csv") or {}).items():
        if preset.get("bDiscountTries") != "True":
            continue
        where = f"Data/Core/DT_GameRules.csv, row {name}, bDiscountTries"
        version = num(preset, "DemoVersion")
        if not any(num(row, "Version") <= version for row in (reasons or {}).values()):
            problem(where, f"is True, but no reason in DT_HaggleReasons is in demo version {version:g}, so there is nothing to push with.")
        if not any(num(row, "Version") <= version and (num(row, "DiscountTryChance") or 0) > 0 for row in (customers or {}).values()):
            problem(where, f"is True, but no customer in demo version {version:g} has the haggling columns of DT_Customers filled "
                           "(a DiscountTryChance above 0), so nobody would ever push.")
    check_push_lines(reasons or {}, customers or {}, (rows_of(BARKS) or {}).values())
    for name, row in (customers or {}).items():
        where = f"Data/Economy/DT_Customers.csv, row {name}"
        if row["bNeverHaggles"] == "True" and num(row, "DiscountTryChance") != 0:
            problem(f"{where}, DiscountTryChance", f"is {row['DiscountTryChance']}, but bNeverHaggles is True. Put 0.")
        if row["bIsUndercover"] == "True" and row["bNeverHaggles"] != "True":
            problem(f"{where}, bNeverHaggles", "has to be True for an undercover buyer: never haggling is how the player can tell.")


def check_grow_spots(spots, equipment):
    """Design rules for DT_GrowSpots: where pots stand and lamps hang, in the closet and the tent."""
    if spots is None or equipment is None:
        return
    pots, pairs, taken = {}, {}, {}
    for name, row in spots.items():
        where = f"Data/Growing/DT_GrowSpots.csv, row {name}"
        space, kind, hung, side = row.get("Space"), row.get("Kind"), num(row, "LampsHung"), num(row, "SideCm")
        if space in equipment and equipment[space].get("Category") != "Space":
            problem(f"{where}, Space", f"{space} is a {equipment[space].get('Category')}, not a place to grow in. "
                                       "Name a row of DT_Equipment whose Category is Space.")
        if kind == "Pot":
            pots[space] = pots.get(space, 0) + 1
            if hung:
                problem(f"{where}, LampsHung", "is set, and no lamp hangs where a pot stands. Put 0.")
            if side is not None:
                first = taken.setdefault((space, side), name)
                if first != name:
                    problem(f"{where}, SideCm", f"{first} is a pot {side:g} cm along {space} already, and two pots can't stand in one place.")
        elif kind == "Hook":
            if hung == 0:
                problem(f"{where}, LampsHung", "is 0, and a hook is there for a lamp. Put 1 for a single lamp's hook, or 2 for one of a pair's.")
            elif hung == 2:
                pairs[space] = pairs.get(space, 0) + 1
    for name, row in equipment.items():
        if row.get("Category") != "Space":
            continue
        slots, have = num(row, "PlantSlots"), pots.get(name, 0)
        if slots is not None and have != slots:
            problem(f"Data/Growing/DT_Equipment.csv, row {name}, PlantSlots",
                    f"is {slots:g}, and DT_GrowSpots has {have} Pot rows for it. Make the two the same.")
        if pairs.get(name, 0) != 2:
            problem("Data/Growing/DT_GrowSpots.csv",
                    f"{name} needs two hooks for a pair of lamps, and has {pairs.get(name, 0)}. A pair's hooks are rows with Kind Hook and LampsHung 2.")


def check_gear(equipment, wear, items, recipes):
    """Gear that wears out, and the home repairs for it: cheaper than new, and sooner to fail. And scales, which drift."""
    if not equipment or wear is None:
        return
    repair_versions = {}        # gear: the demo versions its repairs arrive in
    for row in (recipes or {}).values():
        if row.get("Family") == "Repair":
            repair_versions.setdefault(row["Output"], []).append(num(row, "Version"))
    for name, row in wear.items():
        spot = f"Data/Growing/DT_GearWear.csv, row {name}"
        if name not in equipment:
            problem(spot, f"isn't a row of DT_Equipment, and a wear row has its gear's name. {pick(name, equipment)}")
            continue
        sold = num(equipment[name], "Version")
        if num(row, "Version") < sold:
            problem(f"{spot}, Version", f"is {row['Version']}, but {name} only arrives in version {sold:g}. Put that, or a later one.")
        if num(row, "DriftGrams"):
            if equipment[name]["Effect"] != "ScaleStepGrams":
                problem(f"{spot}, DriftGrams", f"is {row['DriftGrams']}, but {name} isn't a scale (its Effect in DT_Equipment is {equipment[name]['Effect']}). Put 0.")
            elif row["WearsBy"] != "DaysUsed":
                problem(f"{spot}, WearsBy", f"is {row['WearsBy']}, but a scale drifts with the days it is used on. Put DaysUsed.")
            elif not any(version <= num(row, "Version") for version in repair_versions.get(name, [])):
                problem(f"{spot}, DriftGrams", f"makes it drift from version {row['Version']}, and no Repair recipe in DT_Recipes sets it right by then. "
                                               "Add one that calibrates it, or let it drift from a later version.")
        if row["Fails"] == "None":
            if num(row, "WornShare") == 1 and not num(row, "DriftGrams"):
                problem(f"{spot}, WornShare", "is 1 on gear that never quits, so wearing out would change nothing. "
                                              "Put a number below 1 (a scale can drift instead: put the grams in DriftGrams).")
            continue
        variation = num(row, "LifeVariation")
        most = (1 - variation) / (1 + variation)
        if num(row, "RepairsTo") >= most:
            problem(f"{spot}, RepairsTo", f"is {row['RepairsTo']}, so a lucky home repair could outlast an unlucky new one. With a LifeVariation "
                                          f"of {row['LifeVariation']} it has to stay below {most:.3g}.")
        if not num(row, "SignsFrom"):
            problem(f"{spot}, SignsFrom", "is 0, so it would quit without a sign. Put the condition its signs start at, such as 0.25.")
        if not row["FailedLine"]:
            problem(f"{spot}, FailedLine", "is empty, and this gear can quit. Put what the player reads when they look at it then.")

    for name, row in (recipes or {}).items():
        gear = row.get("Output")
        if row.get("Family") != "Repair" or gear not in equipment:
            continue
        spot = f"Data/Crafting/DT_Recipes.csv, row {name}"
        if gear not in wear:
            problem(f"{spot}, Output", f"{gear} has no row in DT_GearWear, so it never wears out and there is nothing to repair.")
            continue
        if num(wear[gear], "Version") > num(row, "Version"):
            problem(f"{spot}, Version", f"is {row['Version']}, and {gear} only wears out from version {wear[gear]['Version']}.")
        if row["Input1"] != gear or num(row, "Input1Amount") != 1:
            problem(f"{spot}, Input1", f"a repair or a clean starts from the worn gear and gives the same piece back. Put {gear}, and 1 in Input1Amount.")
        if num(row, "Xp"):
            problem(f"{spot}, Xp", "a repair's practice comes from the Gear.Repaired event (DT_SkillXp), so it would count twice. Put 0.")
        if wear[gear]["Fails"] == "None":
            continue        # cleaning it or fitting a new pad isn't meant to compete with buying new
        box = (items or {}).get(row["Input2"], {}).get("BoughtAs")
        uses = num(equipment.get(box, {}), "Uses")
        if uses:
            boxes = math.ceil(num(row, "Input2Amount") / uses)
            cost, new = boxes * num(equipment[box], "PriceUSD"), num(equipment[gear], "PriceUSD")
            if cost >= new:
                problem(f"{spot}, Input2Amount", f"needs {boxes} of {box}, which cost ${cost:g}, and a new {gear} is ${new:g}. "
                                                 "A home repair has to be cheaper than new.")


def check_built(equipment, recipes):
    """Things the player builds: a recipe makes each one, by the time it arrives, and no shop sells it."""
    if not equipment or recipes is None:
        return
    made_by = {}
    for name, row in recipes.items():
        # One that takes the thing in too works on it, such as Age_FloorStash. It doesn't make it.
        if row["Family"] == "Build" and row["Output"] not in (row["Input1"], row["Input2"]):
            made_by.setdefault(row["Output"], []).append(name)
    for name, row in equipment.items():
        if row["Kind"] != "Built":
            continue
        spot = f"Data/Growing/DT_Equipment.csv, row {name}"
        makers = made_by.get(name)
        if not makers:
            problem(f"{spot}, Kind", f"is Built, but no Build recipe in DT_Recipes has {name} as its Output, so nobody could make it.")
        else:
            first = min(makers, key=lambda recipe: num(recipes[recipe], "Version"))
            if num(recipes[first], "Version") > num(row, "Version"):
                problem(f"{spot}, Version", f"is {row['Version']}, but the recipe that makes it, {first}, only arrives in version {recipes[first]['Version']}.")
        if row["SoldBy"] != "None":
            problem(f"{spot}, SoldBy", "is set, but Built things are made and not bought. Put None.")
        if num(row, "PriceUSD"):
            problem(f"{spot}, PriceUSD", "is set, but Built things cost their parts. Put 0.")


def check_grow_room(plant_rules, rooms, problems_table, remedies, trust_rules, equipment):
    """The closet's air, what goes wrong with a plant and what the player can do about it."""
    if rooms is not None:
        where = "Data/Growing/DT_GrowRoomRules.csv"
        for name in plant_rules or {}:
            if name not in rooms:
                problem(where, f"has no row {name}. DT_PlantRules has one, and the two go together.")
        for name in rooms:
            if plant_rules is not None and name not in plant_rules:
                problem(f"{where}, row {name}", f"isn't a row of DT_PlantRules, so nothing would use it. {pick(name, plant_rules)}")
        sick = max((num(row, "SickBelowSafety") for row in (trust_rules or {}).values()), default=0)
        for name, row in rooms.items():
            spot = f"{where}, row {name}"
            if num(row, "BadBatchSafety") < sick:
                problem(f"{spot}, BadBatchSafety", f"is {row['BadBatchSafety']}, below SickBelowSafety ({sick:g}) in DT_TrustRules, so a batch could "
                                                   "make customers sick and look fine to the player. Put that, or a higher number.")
            if not num(row, "SoakedHarvestMoldDays"):
                problem(f"{spot}, SoakedHarvestMoldDays", "is 0, so cutting a soaked plant would do no harm. Put a number above 0, such as 6.")
            if row["bGrowProblems"] != "True":
                continue
            if num(row, "Version") < 4:
                problem(f"{spot}, bGrowProblems", f"is True on a row for version {row['Version']}, and problems only start in version 4. Put False.")
                continue
            for column, why in GROW_ROOM_NEEDS.items():
                if not num(row, column):
                    problem(f"{spot}, {column}", f"is 0, and {why}. Put a number above 0.")
            low, high = num(row, "PhLow"), num(row, "PhHigh")
            if low >= high:
                problem(f"{spot}, PhLow", f"{row['PhLow']} has to be below PhHigh ({row['PhHigh']}). A plant can feed between the two.")
                continue
            for column, what in (("StartPh", "fresh soil"), ("GoodWaterPh", "filtered water")):
                if not low <= num(row, column) <= high:
                    problem(f"{spot}, {column}", f"is {row[column]}, and {what} has to let a plant feed. "
                                                 f"Put a number between PhLow ({low:g}) and PhHigh ({high:g}).")
            if 0 < num(row, "SoilDryingMost") < 1:
                problem(f"{spot}, SoilDryingMost", f"is {row['SoilDryingMost']}, so soil could never dry at its normal speed. Put 1 or more.")

    if problems_table is not None:
        where = "Data/Growing/DT_GrowProblems.csv"
        for name in problems_table:
            if name not in GROW_PROBLEMS:
                problem(f"{where}, row {name}", "is not a problem a plant can have, so it would never happen. "
                                                f"A new one needs code: ask Claude to add it. {pick(name, GROW_PROBLEMS)}")
        for name in GROW_PROBLEMS:
            if name not in problems_table:
                problem(where, f"has no row {name}. A plant can have this problem, so it needs its numbers here.")

    if equipment is not None and problems_table and "Hungry" in problems_table:
        version = num(problems_table["Hungry"], "Version")
        if not any(row["Effect"] == "PlantFood" and 0 < num(row, "Version") <= version for row in equipment.values()):
            problem("Data/Growing/DT_GrowProblems.csv, row Hungry",
                    f"plants go hungry from version {version:g}, and there is no plant food to buy by then. "
                    "Give DT_Equipment a row with Effect PlantFood in that version or earlier.")

    for name, row in (problems_table or {}).items():
        if row["bLiving"] != "True":
            continue
        spot = f"Data/Growing/DT_GrowProblems.csv, row {name}"
        around, gone = num(row, "AlwaysAround"), num(row, "GoneBelow")
        if not around:
            problem(f"{spot}, AlwaysAround", "is 0, and a pest or mold needs a little to grow from, so it could never start. Put a small number, such as 0.01.")
        elif around >= gone:
            problem(f"{spot}, AlwaysAround", f"{row['AlwaysAround']} has to be below GoneBelow ({row['GoneBelow']}), or it could never be cured.")
        if num(row, "Sheds") and not num(row, "LingersDays"):
            problem(f"{spot}, LingersDays", "is 0, but it sheds into the closet, so that would do nothing. Put how many days it stays there.")

    for name, row in (remedies or {}).items():
        spot = f"Data/Growing/DT_GrowRemedies.csv, row {name}"
        living = {column: num(row, column) for column in GROW_PROBLEMS if column in row}
        most = max(living, key=living.get)
        if not living[most] and not num(row, "FixesPh") and not num(row, "CleansRoom"):
            problem(spot, f"does nothing: every number is 0. Put a number above 0 under what it helps with: {in_words([*living, 'FixesPh', 'CleansRoom'])}.")
        if living[most] > 1 and not num(row, "WorksDays"):
            problem(f"{spot}, WorksDays", f"is 0, so it's used at once, and {most} is {row[most]}: more than all of it. "
                                          "Put how many days it works, or 1 or less there.")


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
    craft_rules = rows_of(CRAFT_RULES) or {}
    folder = "Data/Progression/"
    grants = {row["Grants"] for row in unlocks.values()}
    lessons = {row["Source"] for row in xp.values() if row["Kind"] == "Lesson"}

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else None

    def spot(table, name):
        return f"{folder}{table}.csv, row {name}"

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
    for table in ("DT_Skills", "DT_SkillXp", "DT_SkillMilestones", "DT_Contacts", "DT_Unlocks", "DT_TrackedStats", "DT_Achievements"):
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
            problem(f"{folder}DT_Skills.csv", f"has no row {skill}, which DT_Recipes' Skill column uses.")
    for name, recipe in recipes.items():
        late = arrives_too_late(recipe, skills.get(recipe["Skill"], {}))
        if late:
            problem(f"Data/Crafting/DT_Recipes.csv, row {name}, Skill", f"{recipe['Skill']} {late[0]}, and this recipe {late[1]}.")
    for name, row in skills.items():
        teacher = contacts.get(row["Teacher"])
        if teacher is not None and teacher["Teaches"] != name:
            problem(spot("DT_Skills", name), f"Teacher {row['Teacher']} teaches {teacher['Teaches']} in DT_Contacts, not {name}.")

    # Skill rules: the rows the crafting model and the presets need, and a sane curve.
    for needed in ("VersionOne", "Demo", "Standard"):
        if skill_rules and needed not in skill_rules:
            problem(f"{folder}DT_SkillRules.csv", f"needs a row named {needed}.")
    for name, row in skill_rules.items():
        if num(row, "RepeatFalloff") == 0 and num(row, "RepeatsBeforeFalloff") == 0:
            problem(spot("DT_SkillRules", name), "with no repeats and a falloff of 0, nothing would ever give practice.")
    for name, row in (rows_of("Core/DT_GameRules.csv") or {}).items():
        version, scale = num(row, "DemoVersion"), num(skill_rules.get(row.get("SkillRules"), {}), "SkillXpScale")
        if version and scale and version < SKILLS_GROW_FROM_VERSION:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, SkillRules",
                    f"demo version {version:g} comes before skills grow (version {SKILLS_GROW_FROM_VERSION}), so it needs a "
                    f"DT_SkillRules row with SkillXpScale 0, such as VersionOne. {row['SkillRules']} has {scale:g}.")

    # Practice sources.
    for name, row in xp.items():
        where, kind, source, skill = spot("DT_SkillXp", name), row["Kind"], row["Source"], row["Skill"]
        if skill == "Any" and kind != "Teach":
            problem(where, "Skill Any is only for Teach rows: teaching gives practice in whatever you teach.")
        if skill != "Any" and kind == "Teach":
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
    highest = max(milestones, key=lambda name: num(milestones[name], "Level") or 0, default=None)
    reach = num(milestones[highest], "Level") if highest else 0
    for name, row in skill_rules.items():
        if name != "Standard" and num(row, "MaxSkillLevel") < reach <= top:
            problem(f"{spot('DT_SkillRules', name)}, MaxSkillLevel", f"{row['MaxSkillLevel']} is below {reach:g}, the Level of {highest} in "
                                                                  f"DT_SkillMilestones, so nobody could reach it. Put {reach:g} or more.")
    told = set()
    for name, row in milestones.items():
        where, skill, effect, target = spot("DT_SkillMilestones", name), row["Skill"], row["Effect"], row["Target"]
        level, amount = num(row, "Level"), num(row, "Amount")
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
        if row["Teaches"] != "None" and xp and name not in lessons:
            problem(spot("DT_Contacts", name), f"teaches {row['Teaches']}, but DT_SkillXp has no Lesson row with the Source {name}, "
                                               "so the lesson would teach nothing.")
        if row["IntroducedBy"] == name:
            problem(spot("DT_Contacts", name), "a contact can't introduce themselves.")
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
            for route in unlocks.values():
                if (route["Grants"] == row["EntryGrant"] and route["ReqKind"] == "Cash"
                        and num(route, "ReqAmount") != num(before, "MoveUpUSD")):
                    problem(where, f"DT_Unlocks asks for ${num(route, 'ReqAmount'):,.0f} saved to get "
                            f"{row['EntryGrant']}, but the rung before moves up at ${num(before, 'MoveUpUSD'):,.0f}.")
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
        if num(row, "FirstThousandMinHours") >= num(row, "FirstThousandMaxHours"):
            problem(spot("DT_Pacing", name), "FirstThousandMinHours must be below FirstThousandMaxHours.")

    # Getting caught takes holdings, never skills (#215); the secure stash survives arrest (#116).
    for name in HOLDINGS:
        if carryover and name not in carryover:
            problem(f"{folder}DT_CaughtCarryover.csv", f"needs a row named {name}: an arrest has to know what becomes of it.")
    for name in carryover:
        if name not in HOLDINGS:
            problem(spot("DT_CaughtCarryover", name), "is not something an arrest knows how to take. A new one needs code: ask Claude.")
    for name, outcomes in (("Skills", OUTCOMES[:6]), ("SecureStash", OUTCOMES[:6])):
        row = carryover.get(name)
        if row is not None:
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
            elif not num(row, level):
                problem(where, f"{column} is set but {level} is 0.")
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
        if row["Skill"] == "None" and (num(row, "PracticeMultiplier") != 1 or num(row, "StartLevelBonus")):
            problem(where, "with no Skill, PracticeMultiplier is 1 and StartLevelBonus is 0.")
        if row["Effect"] == "None" and num(row, "EffectAmount"):
            problem(where, "EffectAmount is set but Effect is None.")
        if row["Effect"] != "None" and not num(row, "EffectAmount"):
            problem(where, f"{row['Effect']} needs an EffectAmount.")
        if row["Kind"] == "Perk" and num(row, "PracticeMultiplier") < 1:
            problem(where, "a perk can't slow practice down.")
        if row["Kind"] == "Flaw" and num(row, "PracticeMultiplier") > 1:
            problem(where, "a flaw can't speed practice up.")


def not_recorded(source, tags):
    """What's wrong with one name in RecordedBy, or None. `tags` holds the story's events, or None when that table can't be read."""
    if match := RECORDED_IN_STORY.match(source):
        tag = match[1]
        if tags is None or any(other == tag or other.startswith(f"{tag}.") for other in tags):
            return None
        return f'there is no event "{tag}" in DT_StoryTags. {pick(tag, sorted(tags))}'
    if match := RECORDED_IN_CODE.match(source):
        header = SIM_HEADERS / match[1]
        if not header.is_file():
            return f'the simulation has no header "{match[1]}". Name the one that records this, from {SIM_HEADERS.relative_to(ROOT)}.'
        if not re.search(rf"\b{match[2]}\b", header.read_text(encoding="utf-8")):
            return f'"{match[2]}" is not in {match[1]} any more. Put the name it has there now.'
        return None
    return f'"{source}" is not a place a stat can come from. Write Folder/Header.h:Name or Story:Event.Name, with " + " between two.'


def check_achievements(rows_of):
    """The stats the game keeps and the achievements made from them (docs/design/achievements.md)."""
    stats, achievements = rows_of("Progression/DT_TrackedStats.csv"), rows_of("Progression/DT_Achievements.csv")
    if not stats or not achievements:
        return
    folder = "Data/Progression/"
    titles = rows_of("Progression/DT_Titles.csv") or {}
    story = rows_of("Story/DT_StoryTags.csv")
    tags = {row["Tag"] for row in story.values()} if story else None

    used = {row["Stat"] for row in (*achievements.values(), *titles.values())}
    for name, row in stats.items():
        where = f"{folder}DT_TrackedStats.csv, row {name}"
        if not row["RecordedBy"] and not row["Missing"]:
            problem(f"{where}, Missing", "is empty, and so is RecordedBy. Say what the simulation still has to record.")
        for source in row["RecordedBy"].split(" + ") if row["RecordedBy"] else []:
            wrong = not_recorded(source, tags)
            if wrong:
                problem(f"{where}, RecordedBy", wrong)
        if name not in used and row["bOnEndCard"] != "True":
            problem(where, "is kept but never used. Point an achievement or a title at it, put it on the end card, or delete the row.")

    names = {}
    for name, row in achievements.items():
        where = f"{folder}DT_Achievements.csv, row {name}"
        stat, threshold = stats[row["Stat"]], num(row, "Threshold")
        at_most = row["Comparison"] == "AtMost"
        if stat["Kind"] == "Average":
            problem(f"{where}, Stat", f"{row['Stat']} is an average, which goes up and down. Averages are for titles: use a count, a streak or a best.")
        if stat["Kind"] == "Flag" and (at_most or threshold != 1):
            problem(f"{where}, Threshold", f"{row['Stat']} is a yes or no, so this has to be AtLeast 1.")
        if stat["Kind"] == "Lowest" and not at_most:
            problem(f"{where}, Comparison", f"{row['Stat']} keeps the lowest, so this has to be AtMost.")
        if at_most and stat["Kind"] != "Lowest" and row["JudgedAt"] != "MoveUp":
            problem(f"{where}, JudgedAt", f"has to be MoveUp: {row['Stat']} starts at 0, so AtMost would be earned on the first night.")
        if not at_most and not threshold:
            problem(f"{where}, Threshold", "is 0, and that's reached before anybody plays. Put a number above 0.")
        if row["JudgedAt"] == "MoveUp" and num(row, "Version") != 6:
            problem(f"{where}, Version", "has to be 6: moving up is an ending, and the endings arrive in demo version 6.")
        if not at_most:
            for source in stat["RecordedBy"].split(" + "):
                last = source.rpartition(":")[2]
                if last in NEVER_REWARDED or last.startswith(NO_PRACTICE_FROM):
                    problem(f"{where}, Stat", f"counts {last}, and no achievement is ever given for that (docs/design/achievements.md, the rules).")
        other = names.setdefault(row["DisplayName"].casefold(), name)
        if other != name:
            problem(f"{where}, DisplayName", f'"{row["DisplayName"]}" is also the name of {other}. Give one of them another name.')
        for column, longest in (("DisplayName", 32), ("Description", 100)):
            text = row[column]
            if len(text) > longest:
                problem(f"{where}, {column}", f"is {len(text)} characters long, and {longest} is the most that fits.")
            if word := NOT_ALL_AGES.search(text):
                problem(f"{where}, {column}", f'says "{word[0]}". Steam asks for achievement names that suit all ages. Say it another way.')

    table = f"{folder}DT_Achievements.csv"
    launch = [row for row in achievements.values() if RELEASES.index(row["Release"]) <= RELEASES.index("Stage4")]
    if len(achievements) > STEAM_ACHIEVEMENTS:
        problem(table, f"has {len(achievements)} rows, and Steam gives a new game {STEAM_ACHIEVEMENTS} achievements at first.")
    if len(launch) > LAUNCH_ACHIEVEMENTS:
        problem(table, f"has {len(launch)} achievements by Early Access. {LAUNCH_ACHIEVEMENTS} is the most, so the updates have room for theirs.")
    for path in ACHIEVEMENT_PATHS:
        count = sum(row["Path"] == path for row in launch)
        if path == "Money" and count > MONEY_PATH_SHARE * len(launch):
            problem(table, f"has {count} Money achievements out of {len(launch)}. At most {MONEY_PATH_SHARE:.0%} are for money: "
                           "add some for another way to play, or take some out.")
        if path != "Money" and count < 4:
            problem(table, f"has only {count} achievements for {path} by Early Access. Every way to play needs at least 4.")


def check_money(game_rules, money_rules, laws, fronts):
    """Links and design rules for the money tables in Data/Money (stage 3 and later)."""
    if game_rules:
        where = "Data/Core/DT_GameRules.csv"
        for name, row in game_rules.items():
            value = row.get("MoneyRules", "")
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
    for (place, rule), name in in_force.items():
        if rule == "CashDepositReport" and (place, "Structuring") in in_force and not num(laws[name], "AmountUSD"):
            problem(f"{laws_where}, row {name}, AmountUSD", f"is 0, and Structuring is in force in {place}: it catches deposits split to stay "
                                                            "under this amount. Put a number above 0.")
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
    planned = rows_of("Fronts/DT_FrontPlans.csv") or {}   # fronts from later releases, until their stage is built
    game_rules = rows_of("Core/DT_GameRules.csv") or {}
    folder = "Data/World/"

    def when(value):
        return RELEASES.index(value) if value in RELEASES else len(RELEASES)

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
        if when(row.get("WalkRelease")) < when(row.get("Release")):
            problem(f"{where}, WalkRelease", "a block's people exist (Release) before or when you can walk there.")
        people, share, spend = (num(row, c) for c in ("Residents", "CustomerShare", "SpendPerCustomerUSD"))
        if people and not (share and spend):
            problem(where, "has residents, so it needs a CustomerShare and a SpendPerCustomerUSD above 0.")

    for name, row in places.items():
        where = f"{folder}DT_Places.csv, row {name}"
        if when(row.get("EnterRelease")) < when(row.get("Release")):
            problem(f"{where}, EnterRelease", "you can't go inside before the place exists (Release).")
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

    rules = rows_of("World/DT_PropertyRules.csv")
    for name in DEMO_PRESETS:
        if game_rules.get(name, {}).get("PropertyRules", "None") != "None":
            problem(f"Data/Core/DT_GameRules.csv, row {name}, PropertyRules",
                    "must be None: the one-room demo has one room. Other places arrive in stage 3, in a preset of their own.")
    deposit = max((num(row, "DepositPercent") or 0 for row in (rules or {}).values()), default=None)
    waiting = set()
    for name, row in properties.items():
        where = f"{folder}DT_Properties.csv, row {name}"
        late = arrives_too_late(row, blocks.get(row.get("Block"), {}))
        if late and row.get("Release") != "Stage1":     # the demo's room exists before the block around it does
            problem(f"{where}, Block", f"{row['Block']} {late[0]}, and this row {late[1]}.")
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
            elif front_type not in planned:
                waiting.add(front_type)
        if source != "Here" and (upfront or (price and tenure == "Buy") or (rent and source != "Unlock")):
            problem(where, f"PriceFrom is {source}, so the price lives there: use 0 here, or the two could disagree.")
        if source == "Here" and not (rent if tenure == "Rent" else price):
            problem(where, f"PriceFrom is Here, so a {tenure} property needs its price in this row.")
        if (tenure in ("Buy", "Either")) != (row.get("BuyRelease") != "Never"):
            problem(f"{where}, BuyRelease", "is the release you can buy it in: set it for Buy and Either, and use Never for the rest.")
        elif when(row.get("BuyRelease")) < when(row.get("Release")):
            problem(f"{where}, BuyRelease", "you can't buy it before it exists (Release).")
        # What grows there: nothing without a grow space, and more once it's wired only where a grow room fits.
        spots, wired = num(row, "PlantSpots"), num(row, "PlantSpotsWired")
        if None not in (spots, wired):
            if (num(row, "GrowTier") == 0) != (wired == 0):
                problem(f"{where}, PlantSpots", "goes with GrowTier: tier 0 is nowhere to grow, so 0 plants, and every other tier has room for some.")
            if wired < spots or (wired > spots and row.get("bFitsGrowRoom") != "True"):
                problem(f"{where}, PlantSpotsWired", "is how many plants fit with a grow room: more than PlantSpots where bFitsGrowRoom is True, "
                                                     "and the same number where it isn't.")
        if source == "Here" and rent and deposit is not None and upfront * (1 - deposit / 100) < rent:
            problem(f"{where}, UpfrontUSD", f"leaves less than a week's rent after the deposit (DT_PropertyRules DepositPercent, {deposit:g}). "
                                            f"Ask for ${rent / (1 - deposit / 100):,.0f} or more." if deposit < 100 else "is all deposit, so the first rent is never paid.")
        if row.get("bMortgage") == "True" and not price:
            problem(f"{where}, bMortgage", "a bank lends against a price: set PriceUSD.")

        # The front you buy is the shop on the map, open the hours its believable takings count on.
        front, place = fronts.get(front_type) or planned.get(front_type), places.get(row.get("Place"))
        if front and place:
            hours = 7 * (((num(place, "CloseHour") or 0) - (num(place, "OpenHour") or 0)) % 24 or 24)   # a bar shuts after midnight
            standard = num(front, "StandardOpenHoursPerWeek")
            if standard is not None and hours != standard:
                table = "DT_FrontTypes" if front_type in fronts else "DT_FrontPlans"
                problem(f"{where}, Place", f"{row.get('Place')} is open {hours:g} hours a week, but {table} counts on {standard:g}.")

    room = properties.get("Halcyon_4B")
    if room and game_rules and num(room, "PowerLimitWatts") not in {num(row, "CircuitLimitWatts") for row in game_rules.values()}:
        problem(f"{folder}DT_Properties.csv, row Halcyon_4B, PowerLimitWatts", "must match CircuitLimitWatts in DT_GameRules.")
    if waiting:
        notes.append("Front sites on the map with no numbers yet, in Data/Fronts/DT_FrontPlans.csv or Data/Money/DT_FrontTypes.csv: "
                     + ", ".join(sorted(waiting)) + ".")


def check_signs(rows_of):
    """The invented names and the words on the walls (docs/world/town-guide.md)."""
    brands, signs = rows_of(BRANDS) or {}, rows_of(SIGNS) or {}
    places, blocks = rows_of("World/DT_Places.csv") or {}, rows_of("World/DT_Blocks.csv") or {}
    equipment, seeds = rows_of("Growing/DT_Equipment.csv") or {}, rows_of("Economy/DT_Seeds.csv") or {}
    strains = {row["DisplayName"].lower().removesuffix(" auto"): name for name, row in seeds.items()}
    calls = rows_of("Custody/DT_PhoneCalls.csv") or {}

    def when(value):
        return RELEASES.index(value) if value in RELEASES else len(RELEASES)

    named = {}
    for name, row in brands.items():
        where = f"Data/{BRANDS}, row {name}"
        show = row["DisplayName"]
        if show.lower() in named:
            problem(f"{where}, DisplayName", f'"{show}" is already the name in row {named[show.lower()]}. One name, one brand.')
        named.setdefault(show.lower(), name)
        if show.lower() in strains:
            problem(f"{where}, DisplayName", f'"{show}" is already a strain (DT_Seeds, row {strains[show.lower()]}). Give the brand another name.')
        place = places.get(row["Place"])
        if place and place["DisplayName"] != show:
            problem(f"{where}, DisplayName", f'is "{show}", but the shop on the map (DT_Places, row {row["Place"]}) is called '
                                             f'"{place["DisplayName"]}". Make them the same.')
        try:
            checked = datetime.date.fromisoformat(row["CheckedOn"])
        except ValueError:
            checked = None
        # A day ahead is let through: it's already tomorrow somewhere.
        if checked is None or checked > datetime.date.today() + datetime.timedelta(days=1):
            problem(f"{where}, CheckedOn", "is the day somebody searched the web and found no real company with this name, such as 2026-12-22. "
                                           "A name nobody has checked doesn't go in the game (content rule 6).")
    if brands:
        gear = {}
        for name, row in equipment.items():
            if row.get("Brand"):
                gear.setdefault(row["Brand"], name)
        for brand, item in gear.items():
            if brand.lower() not in named:
                problem(f"Data/Growing/DT_Equipment.csv, row {item}, Brand",
                        f'"{brand}" has no row in DT_Brands. Check that no real company has the name, then add one.')

    hung = {}   # each place, and the first release it has a sign in
    for name, row in signs.items():
        where = f"Data/{SIGNS}, row {name}"
        block, place = blocks.get(row["Block"]), places.get(row["Place"])
        if when(row["ComesDown"]) <= when(row["Release"]):
            problem(f"{where}, ComesDown", f"is {row['ComesDown']}, and the sign only goes up in {row['Release']}. Put a later one, or Never.")
        if block and when(row["Release"]) < when(block["WalkRelease"]):
            problem(f"{where}, Release", f"is {row['Release']}, but nobody can walk on {row['Block']} to read it before {block['WalkRelease']}. "
                                         f"Put {block['WalkRelease']} or later.")
        if place and place["Block"] != row["Block"]:
            problem(f"{where}, Block", f"is {row['Block']}, but {row['Place']} stands on {place['Block']} (DT_Places). Put {place['Block']}.")
        if place:
            hung[row["Place"]] = min(when(row["Release"]), hung.get(row["Place"], len(RELEASES)))
        brand = brands.get(row["Brand"])
        if brand and row["Kind"] == "ShopSign":
            says, called = row["Text"].upper().removeprefix("THE "), brand["DisplayName"].upper().removeprefix("THE ")
            if not called.startswith(says):
                problem(f"{where}, Text", f'is "{row["Text"]}", and the brand is called "{brand["DisplayName"]}" (DT_Brands, row {row["Brand"]}). '
                                          "The sign over a shop is its name, or the first words of it.")
        for number in PHONE.findall(f"{row['Text']} {row['SmallText']}"):
            owner = next((call for call in calls.values() if brand and call["DisplayName"] == brand["DisplayName"]), None)
            if owner and number != owner["Number"]:
                problem(f"{where}, SmallText", f"has the number {number}, and {brand['DisplayName']} answers {owner['Number']} (DT_PhoneCalls).")
            elif not MADE_UP_PHONE.fullmatch(number):
                problem(f"{where}, SmallText", f"has the number {number}, which could be somebody's. Use one from 555-0100 to 555-0199.")
        for column, most in (("Text", SIGN_LETTERS[row["Kind"]]), ("SmallText", SMALL_LETTERS)):
            if len(row[column]) > most:
                problem(f"{where}, {column}", f"is {len(row[column])} letters long, and {most} is what fits on a {row['Kind']} "
                                              "somebody has to read in passing. Make it shorter.")
    for name, row in places.items():
        block = blocks.get(row["Block"])
        if not signs or not block or row["Kind"] in NO_SIGN_NEEDED:
            continue
        seen = max(when(row["Release"]), when(block["WalkRelease"]))
        if hung.get(name, len(RELEASES)) > seen:
            problem(f"Data/World/DT_Places.csv, row {name}", f"can be seen from the street in {RELEASES[seen]}, and has no sign in DT_Signs by then. "
                                                             f"Add one with Place {name}.")


def people_in(rows_of):
    """Everybody with a name of their own: (where it's written, the name, their age or nothing), oldest tables first."""
    casts = sorted(relative for relative in TABLES if re.fullmatch(r"Story/DT_\w+Cast\.csv", relative))
    for relative, name_column, age_column in (("Story/DT_Characters.csv", "DisplayName", "Age"), ("Economy/DT_Customers.csv", "DisplayName", "Age"),
                                              ("Fronts/DT_FrontRegulars.csv", "DisplayName", "Age"), ("Rivals/DT_RivalCrews.csv", "BossName", "BossAge"),
                                              ("Deputy/DT_DeputyLeads.csv", "Who", "WhoAge")):
        for row_name, row in (rows_of(relative) or {}).items():
            yield f"Data/{relative}, row {row_name}, {name_column}", row[name_column], row[age_column]
    guide = ROOT / "docs" / "world" / "town-guide.md"
    if guide.is_file():
        for name, age in re.findall(r"\*\*([^*]+)\*\*, (\d+)\b", guide.read_text(encoding="utf-8")):
            yield "docs/world/town-guide.md", name, age
    for relative in casts:
        for row_name, row in (rows_of(relative) or {}).items():
            if row.get("Hire") != "None":       # a spare voice's DisplayName is a label for the script
                yield f"Data/{relative}, row {row_name}, DisplayName", row["DisplayName"], row["Age"]
    for row_name, row in (rows_of(CREW_NAMES) or {}).items():
        yield f"Data/{CREW_NAMES}, row {row_name}, DisplayName", row["DisplayName"], ""


def check_people(rows_of):
    """Two people in one town never share a first name or a surname, or a player takes one for the other."""
    taken = {}
    for where, name, age in people_in(rows_of):
        words = [word for word in name.split() if word not in TITLES]
        if not words or any(not word[0].isupper() for word in words) or words[0] == "The":
            continue        # "The night desk" or "Unknown number" isn't a name
        for word in words:
            other_where, other, other_age = taken.setdefault(word, (where, name, age))
            same = other == name and age and other_age == age
            if other_where != where and not same and word not in FAMILIES:
                problem(where, f"{name} shares a name with {other} ({other_where}). Give one of them another name. If they're the same person, "
                               "make the name and the age the same. If they're family, add the name to FAMILIES in Tools/check-data.py.")
                break


def check_radio_lines(rows_of):
    """The radio's words: every item is read out by the right station, in its own voice (docs/audio/radio.md). story.py uses it too."""
    items = rows_of(RADIO_ITEMS)
    barks, later = rows_of(BARKS), rows_of(RADIO_LINES)
    if None in (items, barks, later):
        return      # the message about that file comes first
    readers = {reader: station for station, reader in RADIO_READERS.items()}
    has_line = set()   # each item, and who reads it out
    # Nobody on the radio knows the player or their regulars. A brand can be a character too (Nowish), and that one is fine.
    brands = {row["DisplayName"] for row in (rows_of(BRANDS) or {}).values()}
    people = {word for name, row in (rows_of("Story/DT_Characters.csv") or {}).items() if name not in readers and row["DisplayName"] not in brands
              for word in re.findall(r"\b[A-Z][a-z]{2,}\b", row["DisplayName"])} - {"The", "Deputy", "Unknown", "Narrator"}
    known = re.compile(rf"\b({'|'.join(sorted(map(re.escape, people)))}|Halcyon|4B|[Ff]our B)\b")
    for table, rows in ((BARKS, barks), (RADIO_LINES, later)):
        for name, row in rows.items():
            where, reader, situation = f"Data/{table}, row {name}", row["Speaker"], row["Situation"]
            if (row["Channel"] == "Radio") != (reader in readers):
                problem(f"{where}, Speaker", f"{reader} and Channel {row['Channel']} don't go together: only "
                                             f"{in_words(readers, 'and')} are on the radio, and that's the only place they talk.")
                continue
            if reader not in readers:
                continue
            item = items.get(situation)
            if item is None:
                if table == BARKS:      # in DT_RadioLines the column itself is a link
                    problem(f"{where}, Situation", f"there is no row {situation} in DT_RadioItems, so the game wouldn't know when to play it. "
                                                   f"{pick(situation, items)}")
                continue
            has_line.add((situation, reader))
            demo = num(item, "Version")
            if (table == BARKS) != bool(demo):
                problem(where, f"{situation} is {f'in demo version {demo:g}' if demo else 'not in the demo'} (DT_RadioItems), so its lines go in "
                               f"{'DT_Barks' if demo else 'DT_RadioLines'}.")
            if item["Station"] not in ("Both", readers[reader]):
                problem(f"{where}, Speaker", f"{situation} is only on the {item['Station']} station (DT_RadioItems), and {reader} reads the other one.")
            column = "Version" if table == BARKS else "Release"
            if row[column] != item[column] and (table == BARKS) == bool(demo):
                problem(f"{where}, {column}", f"is {row[column]}, and {situation} is {item[column]} in DT_RadioItems. Make them the same.")
            named = known.search(row["Line"])
            if named:
                problem(f"{where}, Line", f"names {named[0]}. The news never knows who it was, or which door.")
            words, most = len(row["Line"].split()), RADIO_WORDS[item["Kind"]]
            shouts = RADIO_SHOUT.findall(row["Line"])
            if words > most:
                problem(f"{where}, Line", f"is {words} words, and {most} is the most for {item['Kind']}, or the bulletin runs over 30 seconds.")
            if "{" in row["Line"]:
                problem(f"{where}, Line", "has a word in braces. The radio is recorded once, so the game can't fill anything in.")
            if re.search(r"\d", row["Line"]):
                problem(f"{where}, Line", "has a number in digits. Write it in words, the way it's said.")
            quiet = readers[reader] == "Calm" or item["bSerious"] == "True"
            if quiet and (shouts or "!" in row["Line"]):
                problem(f"{where}, Line", f"has {f'{shouts[0]} in capitals' if shouts else 'an exclamation mark'}. " + ("This one is serious, so nobody shouts." if item["bSerious"] == "True" else
                                                                             "The calm station never raises its voice."))
            elif not quiet and not 1 <= len(shouts) <= RADIO_MOST_SHOUTS:
                problem(f"{where}, Line", f"has {len(shouts)} words in capitals. Buck shouts one or two, and never more than {RADIO_MOST_SHOUTS}.")

    for name, item in items.items():
        for station, reader in RADIO_READERS.items():
            if item["Station"] in ("Both", station) and (name, reader) not in has_line:
                problem(f"Data/{RADIO_ITEMS}, row {name}", f"has no line for {reader}. Every item needs one in {'DT_Barks' if num(item, 'Version') else 'DT_RadioLines'}, "
                               f"with Situation {name}" + (": both stations read the same news." if item["Station"] == "Both" else "."))


def tags_first_used(rows_of):
    """Each event in the story, and the first demo version that has it."""
    first = {}
    for scene in (rows_of("Story/DT_StoryScenes.csv") or {}).values():
        for tag in (scene["Event"], scene["StartsOn"], scene["OnlyIf"]):
            if tag:
                first[tag] = min(num(scene, "Version"), first.get(tag, 99))
    return first


def check_radio(rows_of):
    """What may be on the radio, and when (docs/audio/radio.md)."""
    items = rows_of(RADIO_ITEMS)
    if items is None:
        return      # the message about that file comes first
    tags = {row["Tag"] for row in (rows_of("Story/DT_StoryTags.csv") or {}).values()}
    answered = set()   # everything in the game that has something on the radio about it
    first_used = tags_first_used(rows_of)
    for name, item in items.items():
        where = f"Data/{RADIO_ITEMS}, row {name}"
        kind, reacts, trigger = item["Kind"], item["ReactsTo"], item["Trigger"]
        if kind == "Story" and item["Station"] != "Both":
            problem(f"{where}, Station", "is a story, and both stations read the same news. Put Both.")
        if kind == "Ad" and item["Brand"] == "None" and reacts == "None":
            problem(f"{where}, Brand", "is empty. An ad is for a brand in DT_Brands.")
        version = num(item, "Version")
        if not name.startswith(RADIO_NAMES[kind]):
            problem(where, f"is a {kind}, so its name starts with {RADIO_NAMES[kind]}. Change the name or the Kind.")
        if version and version < RADIO_FIRST_VERSION:
            problem(f"{where}, Version", f"is {version:g}, and the radio arrives in version {RADIO_FIRST_VERSION}. Put {RADIO_FIRST_VERSION} or later, or 0.")
        elif version and item["Release"] != VERSION_FOLDS[version]:
            problem(f"{where}, Release", f"has to be {VERSION_FOLDS[version]}, the stage demo version {version:g} belongs to.")
        first = items.get(item["Follows"])
        if first and first["ReactsTo"] != "None":
            problem(f"{where}, Follows", f"{item['Follows']} only plays if something happens, so this one might never be heard. "
                                         "Follow an everyday story, or put None.")
        if first and (name == item["Follows"] or kind != "Story" or first["Kind"] != "Story"):
            problem(f"{where}, Follows", "is the story this one picks up from, so both have to be stories, and not the same one. Put None if there isn't one.")
        if item["bSerious"] == "True" and kind != "Story":
            problem(f"{where}, bSerious", "only a story can be serious. Put False.")
        if (kind == "Weather") != (reacts == "Weather"):
            problem(f"{where}, ReactsTo", "Weather goes with Kind Weather, and with nothing else.")
            continue
        wait, fresh = num(item, "WaitDays"), num(item, "FreshDays")
        if reacts in ("None", "Weather"):
            sky = SOUND_WEATHER[1:]
            if reacts == "None" and trigger != "None":
                problem(f"{where}, Trigger", "has to be None when ReactsTo is None.")
            elif reacts == "Weather" and trigger not in sky:
                problem(f"{where}, Trigger", f"{trigger} isn't a kind of weather the game has. {pick(trigger, sky)}")
            if wait or fresh:
                problem(f"{where}, {'WaitDays' if wait else 'FreshDays'}", "only counts for something the item reacts to. Put 0.")
            continue
        table = RADIO_REACTS[reacts]
        rows = rows_of(table)
        if rows is None:
            continue
        if trigger not in (tags if reacts == "StoryEvent" else rows):
            problem(f"{where}, Trigger", f"there is no {trigger} in {Path(table).stem}. {pick(trigger, tags if reacts == 'StoryEvent' else rows)}")
            continue
        late = arrives_too_late(item, rows[trigger]) if reacts != "StoryEvent" else None
        if late:
            problem(f"{where}, Trigger", f"{trigger} {late[0]}, and this row {late[1]}.")
        if reacts == "StoryEvent" and version and first_used.get(trigger, 0) > version:
            problem(f"{where}, Trigger", f"{trigger} first happens in demo version {first_used[trigger]:g}, and this row is in {version:g}.")
        secret = RADIO_SECRETS.get((reacts, trigger))
        if reacts == "StoryEvent" and trigger not in RADIO_PUBLIC:
            secret = next((why for start, why in RADIO_PRIVATE.items() if trigger.startswith(start)), None)
        if secret:
            problem(f"{where}, Trigger", f"{trigger} can never be on the news: {secret}.")
        if not fresh:
            problem(f"{where}, FreshDays", "is 0, so the story would be old before it's read. Put how many days it stays news.")
        if reacts in RADIO_AFTER_SUMMARY and not wait:
            problem(f"{where}, WaitDays", "has to be at least 1: the day's summary tells the player first, and the radio is never the one to spoil it.")
        if reacts == "StoryEvent" and trigger not in RADIO_AT_ONCE_TAGS and not wait:
            problem(f"{where}, WaitDays", "has to be at least 1, so the player sees it for themselves before the radio says it.")
        if reacts in RADIO_AT_ONCE and wait:
            problem(f"{where}, WaitDays", "has to be 0: the player needs to know this while there's still time to do something about it.")
        if reacts == "FrontWeek" and rows[trigger]["HeardFrom"] != "None" and not wait:
            problem(f"{where}, WaitDays", f"has to be at least 1: {rows[trigger]['HeardFrom']} tells the player about this week (DT_FrontWeeks), "
                                          "and knowing them is worth nothing if the radio says it first.")
        if reacts == "FrontWeek" and rows[trigger]["HeardFrom"] == "None" and wait:
            problem(f"{where}, WaitDays", "has to be 0: nobody else warns the player about this week, so the radio has to.")
        answered.add((reacts, trigger))

    # What the news can't leave out.
    where = f"Data/{RADIO_ITEMS}"
    start = [item for item in items.values() if num(item, "Version") == RADIO_FIRST_VERSION]
    for kind in ("Open", "Close"):
        if not any(item["Kind"] == kind for item in start):
            problem(where, f"has no row with Kind {kind} in version {RADIO_FIRST_VERSION}. Every bulletin needs one.")
    for sky in SOUND_WEATHER[1:]:
        if not any(item["Kind"] == "Weather" and item["Trigger"] == sky for item in start):
            problem(where, f"has nothing to say about the weather when it's {sky}. Every bulletin has the weather, from version {RADIO_FIRST_VERSION}.")
    for name in rows_of("Heat/DT_HeatEvents.csv") or {}:
        if ("HeatEvent", name) not in answered and ("HeatEvent", name) not in RADIO_SECRETS:
            problem(where, f"has no story for the heat event {name}. Whatever the block notices, the news has something to say about.")
    for name, week in (rows_of("Fronts/DT_FrontWeeks.csv") or {}).items():
        if week["HeardFrom"] == "None" and name != "Ordinary" and ("FrontWeek", name) not in answered:
            problem(where, f"has no story for the week {name}. No regular warns the player about it (DT_FrontWeeks), so the radio has to.")
    last_legal = {}
    for name, step in (rows_of("Products/DT_ProductListing.csv") or {}).items():
        if step["bLegal"] == "True" and (num(step, "StepOrder") or 0) >= last_legal.get(step["Product"], (0, ""))[0]:
            last_legal[step["Product"]] = (num(step, "StepOrder"), name)
    for product, (_, step) in last_legal.items():
        if ("ProductListing", step) not in answered:
            problem(where, f"has no story for {step} (DT_ProductListing), the last days {product} is legal. The player is always told the date.")


def phone_style_problem(contact, line, channel, names):
    """What's wrong with how somebody writes, by their row in DT_PhoneContacts. None if it sounds like them."""
    most = int(contact["MostLetters"]) if channel == "Text" else PHONE_VOICE_LETTERS
    if len(line) > most:
        return f"is {len(line)} letters long, and {most} is the most for " + ("them (MostLetters)" if channel == "Text" else "one part of a voicemail") + ". Split it, or cut it."
    never, called = PHONE_NEVER.get(contact["Character"], (None, None))
    if never and never in line:
        return f"has {called} in it, and they never use one."
    if channel != "Text":
        return None
    if contact["Ending"] != "None" and not line.endswith(f" {contact['Ending']}"):
        return f'has to end in " {contact["Ending"]}". Every one of their texts does.'
    own = re.sub(r"\{\w+\}", "", line)      # what the game fills in follows its own rule
    if contact["Case"] == "Capitals" and re.search(r"[a-z]", own):
        return "has small letters in it, and they only write in capitals."
    if contact["Case"] == "Small":
        big = next((word for word in SENTENCE_START.findall(own) if word not in names), None)
        if big:
            return f"starts a sentence with {big}, and they write in small letters. Only a name keeps its capital."
    return None


def check_phone(rows_of):
    """The texts and voicemails between the scenes: who writes, how, what about, and when (docs/story/phone.md)."""
    contacts, items, lines, limits = (rows_of(table) for table in (PHONE_CONTACTS, PHONE_ITEMS, PHONE_LINES, PHONE_RULES))
    if None in (contacts, items, lines, limits):
        return      # the message about that file comes first
    characters, brands = {**(rows_of("Story/DT_Characters.csv") or {}), **(rows_of(RIVAL_CAST) or {})}, rows_of(BRANDS) or {}
    calls, customers = rows_of(PHONE_CALLS) or {}, rows_of("Economy/DT_Customers.csv") or {}
    scenes, barks = rows_of("Story/DT_StoryScenes.csv") or {}, rows_of(BARKS) or {}
    tokens = rows_of("Story/Tokens.csv") or {}
    tags = {row["Tag"] for row in (rows_of("Story/DT_StoryTags.csv") or {}).values()}
    first_used = tags_first_used(rows_of)
    demo_days = max((num(row, "DemoLengthDays") for row in (rows_of("Core/DT_GameRules.csv") or {}).values()), default=0) or 1000
    equipment = rows_of("Growing/DT_Equipment.csv") or {}
    # A name keeps its capital even for somebody who never uses one.
    names = {word for row in [*characters.values(), *(rows_of("World/DT_Districts.csv") or {}).values()] for word in row["DisplayName"].split()}

    for name, contact in contacts.items():
        where = f"Data/{PHONE_CONTACTS}, row {name}"
        kind, shown, character = contact["Kind"], contact["ShownAs"], characters.get(contact["Character"])
        if (kind == "Known") != bool(character):
            problem(f"{where}, Character", "is None, and somebody the player knows has a row in DT_Characters." if kind == "Known"
                    else f"is {contact['Character']}, and a {kind} is nobody the player knows. Put None, or make the Kind Known.")
        if character and contact["Character"] == name:
            if character["ContactName"] and character["ContactName"] != shown:
                problem(f"{where}, ShownAs", f"is {shown}, and DT_Characters calls that contact {character['ContactName']}. Make them the same.")
            when, their_table = ("Version", "DT_Characters") if "Version" in character else ("Release", "DT_RivalCast")
            if contact[when] != character[when]:
                problem(f"{where}, {when}", f"is {contact[when]}, and {name} arrives in {character[when]} ({their_table}). Make them the same.")
        if (kind == "Stranger") != bool(contact["Age"]):
            problem(f"{where}, Age", "is empty. A stranger is an adult, so say how old. For a machine, it's the recorded voice's." if kind == "Stranger"
                    else "is only for a stranger. Leave it empty: anybody the player knows has their age in DT_Characters.")
        version = num(contact, "Version")
        if version and contact["Release"] != VERSION_FOLDS[version]:
            problem(f"{where}, Release", f"has to be {VERSION_FOLDS[version]}, the stage demo version {version:g} belongs to.")
        brand = brands.get(contact["Brand"])
        if kind == "Ad" and not brand and name not in PHONE_NO_COMPANY:
            problem(f"{where}, Brand", "is None. An ad is from a company in DT_Brands, where somebody has looked its name up. Add the company there first.")
        if version and num(contact, "FromDay") > demo_days:
            problem(f"{where}, FromDay", f"is {contact['FromDay']}, and the demo is over after day {demo_days:g}. Put an earlier day, or Version 0.")
        if ANY_ADDRESS.search(shown):
            problem(f"{where}, ShownAs", "looks like a web address, and it could be somebody's. Leave it out.")
        if brand and brand["DisplayName"] != shown:
            problem(f"{where}, ShownAs", f"is {shown}, and the brand is called {brand['DisplayName']} (DT_Brands). Make them the same.")
        if re.search(r"\d", shown):
            wrote_after = {items[item]["Trigger"] for item in items if items[item]["Contact"] == name and items[item]["ReactsTo"] == "PhoneCall"}
            owner = next((call for call, row in calls.items() if row["Number"] == shown and call not in wrote_after), None)
            twin = next((other for other in contacts if other != name and contacts[other]["ShownAs"] == shown), None)
            if not MADE_UP_PHONE.fullmatch(shown):
                problem(f"{where}, ShownAs", f"is {shown}, which could be somebody's number. Use one from 555-0100 to 555-0199.")
            elif owner or twin:
                problem(f"{where}, ShownAs", f"is {shown}, and that's {owner or twin}'s number ({'DT_PhoneCalls' if owner else 'another row here'}). Pick another.")

    # Everybody who writes in the story has a style, and keeps to it there too.
    for table, rows in (("Story/DT_StoryScenes.csv", scenes), (BARKS, barks)):
        for name, row in rows.items():
            if row["Channel"] not in ("Text", "Voicemail") or row["Speaker"] == "Player":
                continue
            if row["Speaker"] not in contacts:
                problem(f"Data/{PHONE_CONTACTS}", f"has no row {row['Speaker']}, and they write to the player in Data/{table}, row {name}. "
                                                  "Add one that says how they text.")
                break
            wrong = phone_style_problem(contacts[row["Speaker"]], row["Line"], row["Channel"], names)
            if wrong:
                problem(f"Data/{table}, row {name}, Line", f"{wrong} Their style is in DT_PhoneContacts, row {row['Speaker']}.")

    answered = set()    # everything in the game that somebody writes about
    teller = set()      # and who does
    for name, item in items.items():
        where = f"Data/{PHONE_ITEMS}, row {name}"
        contact, kind = contacts.get(item["Contact"]), item["Kind"]
        version, reacts, trigger = num(item, "Version"), item["ReactsTo"], item["Trigger"]
        if not name.startswith(f"{item['Contact']}_"):
            problem(where, f"is from {item['Contact']}, so its name starts with {item['Contact']}_. Change the name or the Contact.")
        if contact and contact["Kind"] not in PHONE_KINDS[kind]:
            problem(f"{where}, Kind", f"is {kind}, and {item['Contact']} is a {contact['Kind']} (DT_PhoneContacts). "
                                      f"They can send {in_words([some for some, who in PHONE_KINDS.items() if contact['Kind'] in who])}.")
        if version and version < PHONE_FIRST_VERSION:
            problem(f"{where}, Version", f"is {version:g}, and until version {PHONE_FIRST_VERSION} the phone only has orders on it. Put {PHONE_FIRST_VERSION} or later, or 0.")
        elif version and item["Release"] != VERSION_FOLDS[version]:
            problem(f"{where}, Release", f"has to be {VERSION_FOLDS[version]}, the stage demo version {version:g} belongs to.")
        elif not version and RELEASES.index(item["Release"]) < RELEASES.index(PHONE_FIRST_RELEASE):
            problem(f"{where}, Release", f"is {item['Release']}, and these messages start in {PHONE_FIRST_RELEASE}. Put that, or a later one.")
        wait, fresh = num(item, "WaitDays"), num(item, "FreshDays")
        if kind in ("Tip", "Warning") and (reacts in PHONE_EVERYDAY or not item["Helps"]):
            problem(f"{where}, {'ReactsTo' if reacts in PHONE_EVERYDAY else 'Helps'}",
                    f"is {reacts if reacts in PHONE_EVERYDAY else 'empty'}. A {kind} is about something that happened, so say what "
                    f"{'makes it true, or make it Chat' if reacts in PHONE_EVERYDAY else 'it tells the player'}.")
        if version and num(item, "FromDay") > demo_days:
            problem(f"{where}, FromDay", f"is {item['FromDay']}, and the demo is over after day {demo_days:g}. Put an earlier day, or Version 0.")
        if reacts not in PHONE_EVERYDAY and wait == 0 and item["TimeOfDay"] == "Morning":
            problem(f"{where}, TimeOfDay", "is Morning, and this is sent as soon as it happens. Put Any, or WaitDays 1 for the next morning.")
        fix = next((word for word in re.findall(r"\((\w+)\)", item["Helps"]) if word in equipment), None)
        if fix and item["Unless"] != fix:
            problem(f"{where}, Unless", f"is {item['Unless']}, and the text says to get {fix}. Put {fix}, so nobody who has one is told to get it.")
        who, about = item["Who"], (reacts, trigger)
        if (who == "Them") != (about in PHONE_ABOUT_ONE):
            problem(f"{where}, Who", f"has to be Them: {trigger} happens to one regular, and only that one can say so." if about in PHONE_ABOUT_ONE
                    else "is Them, and this doesn't happen to one regular. Put Anyone.")
        elif who == "CameByToday" and (item["Contact"] not in customers or reacts in PHONE_EVERYDAY or wait):
            problem(f"{where}, Who", "is CameByToday, which is for a regular who saw something at the door that day. Put Anyone.")
        elif who == "NotTheirFriend" and (about not in PHONE_VISITS or not any(row["ReferredBy"] == item["Contact"] for row in customers.values())):
            problem(f"{where}, Who", "is NotTheirFriend, which is for a visit, and for somebody who sent the player a friend (ReferredBy in DT_Customers). Put Anyone.")
        seen, first = {name}, item["Follows"]
        while first in items and first not in seen:
            seen.add(first)
            first = items[first]["Follows"]
        before = items.get(item["Follows"])
        if first in seen:
            problem(f"{where}, Follows", "goes round in a circle, so none of them would ever be sent. The first one follows None.")
        elif before and (before["ReactsTo"] != "None" or before["OnlyIf"] not in ("None", item["OnlyIf"])):
            problem(f"{where}, Follows", f"{item['Follows']} is only sent if something happens, so this one might never be. Follow an everyday one, or put None.")
        if item["OnlyIf"] != "None":
            if item["OnlyIf"] not in tags:
                problem(f"{where}, OnlyIf", f"there is no {item['OnlyIf']} in DT_StoryTags. {pick(item['OnlyIf'], tags, ', or None')}")
            elif version and first_used.get(item["OnlyIf"], 0) > version and not item["OnlyIf"].startswith("Customer."):   # the regulars' memory has those
                problem(f"{where}, OnlyIf", f"{item['OnlyIf']} first happens in demo version {first_used[item['OnlyIf']]:g}, and this row is in {version:g}.")
        if wait < 0 and (reacts, trigger) not in PHONE_AHEAD:
            problem(f"{where}, WaitDays", f"is {wait:g}, and nobody can write about {trigger} before it happens. Put 0 or more.")
        if reacts in ("None", "Likes") and (wait or fresh):
            problem(f"{where}, {'WaitDays' if wait else 'FreshDays'}", "only counts for something that happens on a day. Put 0.")
        if reacts == "None" and trigger != "None":
            problem(f"{where}, Trigger", "has to be None when ReactsTo is None.")
        elif reacts == "Weather" and trigger not in SOUND_WEATHER[1:]:
            problem(f"{where}, Trigger", f"{trigger} isn't a kind of weather the game has. {pick(trigger, SOUND_WEATHER[1:])}")
        elif reacts == "Likes":
            likes = customers.get(item["Contact"], {}).get("PreferredScent", "Any")
            if trigger != likes or likes == "Any":
                problem(f"{where}, Trigger", f"is {trigger}, and {item['Contact']}'s PreferredScent is {likes} (DT_Customers). The text would send the player the wrong way.")
        elif PHONE_REACTS[reacts]:
            rows = rows_of(PHONE_REACTS[reacts])
            there = tags if reacts == "StoryEvent" else rows or {}
            if rows is None:
                continue
            if trigger not in there:
                problem(f"{where}, Trigger", f"there is no {trigger} in {Path(PHONE_REACTS[reacts]).stem}. {pick(trigger, there)}")
                continue
            late = arrives_too_late(item, rows[trigger]) if reacts != "StoryEvent" else None
            if late:
                problem(f"{where}, Trigger", f"{trigger} {late[0]}, and this row {late[1]}.")
            if reacts == "StoryEvent" and version and first_used.get(trigger, 0) > version:
                problem(f"{where}, Trigger", f"{trigger} first happens in demo version {first_used[trigger]:g}, and this row is in {version:g}.")
        if (reacts, trigger) in PHONE_LEAVES:
            problem(f"{where}, Trigger", f"{trigger} is never on the phone: {PHONE_LEAVES[reacts, trigger]}.")
        answered.add((reacts, trigger))
        teller.add((item["Contact"], reacts, trigger))

    where = f"Data/{PHONE_ITEMS}"
    for (reacts, trigger), why in PHONE_PROMISES.items():
        if (reacts, trigger) not in answered:
            problem(where, f"has nothing about {trigger}. {why}. Add a row with ReactsTo {reacts} and Trigger {trigger}.")
    for name, customer in customers.items():
        if customer["PreferredScent"] != "Any" and (name, "Likes", customer["PreferredScent"]) not in teller:
            problem(where, f"has no hint about the smell {name} likes, {customer['PreferredScent']} (DT_Customers). Plumber says they'll tell the player which: "
                           f"add a Chat from {name} with ReactsTo Likes.")
        if customer["bIsUndercover"] != "True" and name in contacts and (name, "RivalMove", "LeanOnRegular") not in teller:
            problem(where, f"has nothing from {name} about another crew courting them. Only that regular can tell the player: add a Tip from {name} with "
                           "ReactsTo RivalMove and Trigger LeanOnRegular.")

    again = [name for name, item in items.items() if item["Kind"] == "WrongNumber" and item["ReactsTo"] == "None" and num(item, "AgainDays")]
    if ("RivalMove", "StashRobbery") in answered and len(again) < PHONE_COME_AGAIN:
        problem(where, f"has {len(again)} everyday wrong numbers that can come again, and it needs {PHONE_COME_AGAIN}. With fewer, the one before a robbery "
                       "ends up being the only one, and everybody knows what it means. Give more of them AgainDays.")

    where = f"Data/{PHONE_RULES}"
    for name in [*PHONE_LIMITS, *PHONE_KINDS]:
        if name not in limits:
            problem(where, f"has no row {name}. " + ("Every kind of message needs its limits." if name in PHONE_KINDS else "It's what keeps the phone from filling up."))
    for name, limit in limits.items():
        if name not in PHONE_KINDS and name not in PHONE_LIMITS:
            problem(f"{where}, row {name}", f"isn't a kind of message. {pick(name, [*PHONE_LIMITS, *PHONE_KINDS])}")
            continue
        buzz = {"Warning": ["Full"], "Tip": ["Soft"], "Chat": ["Soft", "None"]}.get(name, ["None"])
        if limit["Buzz"] not in buzz:
            problem(f"{where}, row {name}, Buzz", f"is {limit['Buzz']}. Put {in_words(buzz)}: a full buzz means somebody needs an answer, and the player has to be able to trust that.")
        if (limit["bCounts"] == "True") == (name == "Warning"):
            problem(f"{where}, row {name}, bCounts", "has to be False: nothing may crowd out a warning." if name == "Warning"
                    else "has to be True, or the day's limit wouldn't hold.")

    # The words.
    strangers = {word for row in characters.values() for word in re.findall(r"\b[A-Z][a-z]{2,}\b", row["DisplayName"])} - {"The", "Unknown", "Nowish", "Old"}
    words_too = {"Mom", "Plumber", "Deputy"}    # in small letters, these are only words
    known = re.compile(rf"\b((?i:{'|'.join(sorted(map(re.escape, strangers - words_too)))})|{'|'.join(sorted(words_too))})\b") if strangers - words_too else None
    by_item = {}
    for name, line in lines.items():
        by_item.setdefault(line["Item"], {})[name] = line
    for name in items:
        if name not in by_item:
            problem(f"Data/{PHONE_ITEMS}, row {name}", f"has no words. Add a row to DT_PhoneLines with Item {name}.")
    for item_name, own in by_item.items():
        item = items.get(item_name)
        contact = contacts.get(item["Contact"]) if item else None
        if not contact:
            continue
        leads = {}      # each line, and the lines it can lead to
        for name, line in own.items():
            where = f"Data/{PHONE_LINES}, row {name}"
            text, channel = line["Line"], line["Channel"]
            picks = [number for number in "12" if line[f"Choice{number}"]]
            leads[name] = [line[column] for column in ("Next", *(f"Choice{number}Next" for number in "12")) if line[column]]
            if not name.startswith(f"{item_name}_"):
                problem(where, f"is one of {item_name}'s, so its name starts with {item_name}_.")
            if channel != next(iter(own.values()))["Channel"]:
                problem(f"{where}, Channel", "isn't the same as the first line's. A message is all texts or all voicemail.")
            for number in "12":
                if line[f"Choice{number}Next"] and number not in picks:
                    problem(f"{where}, Choice{number}", f"is empty, and Choice{number}Next isn't. Write what the player answers.")
                if len(line[f"Choice{number}"]) > PHONE_CHOICE_LETTERS:
                    problem(f"{where}, Choice{number}", f"is {len(line[f'Choice{number}'])} letters long, and {PHONE_CHOICE_LETTERS} fit on a button.")
            if picks and (line["Next"] or channel == "Voicemail"):
                problem(f"{where}, Next" if line["Next"] else f"{where}, Choice1", "nobody can answer a voicemail with a button." if channel == "Voicemail"
                        else "has to be empty when there are answers to pick from.")
            for target in leads[name]:
                if target in lines and target not in own:
                    problem(where, f"leads to {target}, which belongs to {lines[target]['Item']}. A message stays inside its own item. For a later one, use Follows.")
            for column, words in (("Line", text), *((f"Choice{number}", line[f"Choice{number}"]) for number in picks)):
                missing = next((word for word in re.findall(r"\{(\w+)\}", words) if word not in tokens), None)
                if missing:
                    problem(f"{where}, {column}", f"{{{missing}}} is not in Tokens.csv. {pick(missing, tokens)}")
                if NOT_HOME_YET.search(words):
                    problem(f"{where}, {column}", "calls the room somebody's place. No line says it before the player does.")
                if WEB_ADDRESS.search(words) or ANY_ADDRESS.search(words):
                    problem(f"{where}, {column}", "has a web or mail address in it, and it could be somebody's. Leave it out.")
                owner = next((row for row in calls.values() if row["DisplayName"] == contact["ShownAs"]), None)
                for number in LONG_NUMBER.findall(words):
                    if MADE_UP_PHONE.fullmatch(number) and (not owner or owner["Number"] == number):
                        continue
                    problem(f"{where}, {column}", f"has the number {number}, " + (f"and {contact['ShownAs']} answers {owner['Number']} (DT_PhoneCalls)." if owner
                                                                                         else "which could be somebody's. Use one from 555-0100 to 555-0199."))
            wrong = phone_style_problem(contact, text, channel, names)
            if wrong:
                problem(f"{where}, Line", f"{wrong} Their style is in DT_PhoneContacts, row {item['Contact']}.")
            named = PHONE_HOME.search(text) or (known and known.search(text))
            if named and contact["Kind"] in PHONE_KNOWS_NOTHING:
                problem(f"{where}, Line", f"says {named[0]}, and {contact['ShownAs']} has never heard of the player or of anybody they know.")
        first = next(iter(own))
        reached, waiting = set(), [(first, 1)]
        while waiting:
            name, run = waiting.pop()
            if run > num(contact, "MostInARow"):
                problem(f"Data/{PHONE_LINES}, row {name}", f"is number {run} in a row, and {item['Contact']} sends {contact['MostInARow']} at most (DT_PhoneContacts).")
                break
            if name in reached:
                continue
            reached.add(name)
            answers = own[name]["Choice1"] or own[name]["Choice2"]
            waiting += [(target, 1 if answers else run + 1) for target in leads[name] if target in own]
        lost = next((name for name in own if name not in reached), None)
        if lost:
            problem(f"Data/{PHONE_LINES}, row {lost}", f"is never reached from {first}. Put it in the Next of the line before it, or in the answer that leads to it.")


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
                problem(f"{evidence_where}, row {name}", "is not evidence the case file adds, so nothing would ever add it. "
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
                problem(f"{feeds_where}, row {name}", "is a Heat feed, but not a heat event the heat model has.")
        for name in money:
            if name not in CASE_MONEY_SIGNALS:
                problem(f"{feeds_where}, row {name}", "is a Money feed, but not a signal the money model sends.")
        for name in crew:
            if name not in CASE_CREW_SIGNALS:
                problem(f"{feeds_where}, row {name}", "is a Crew feed, but not a signal the crew model sends.")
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
                problem(f"Data/Law/DT_CaseWarrants.csv, row {name}", "is not a warrant the case file knows.")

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
    """Links and design rules for the crew's tables in Data/Crew (Update 2; docs/design/crew.md)."""
    folder = "Data/Crew/"
    rules, roles, hires = (rows_of(f"Crew/DT_Crew{name}.csv") for name in ("Rules", "Roles", "Hires"))
    loyalty, mistakes = (rows_of(f"Crew/DT_Crew{name}.csv") for name in ("Loyalty", "Mistakes"))
    skills = rows_of("Progression/DT_Skills.csv") or {}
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
                problem(f"{where}, row {name}", f"is not a {what} the crew model knows. A new one needs code: ask Claude.")
        for name in names:
            if name not in rows:
                problem(where, f"has no row {name}. The crew model uses this {what}, so it needs its numbers here.")

    if roles is not None:
        hired = {row.get("Role") for row in (hires or {}).values()}
        by_mistake = {row.get("Role") for row in (mistakes or {}).values()}
        opened = {row.get("Grants") for row in unlocks.values() if row.get("GrantKind") == "Crew"}
        for name, row in roles.items():
            where = f"{folder}DT_CrewRoles.csv, row {name}"
            loss, skim = num(row, "NormalLossPercent"), num(row, "SkimMaxPercent")
            if None not in (loss, skim) and skim and not loss:
                problem(where, "SkimMaxPercent is set but NormalLossPercent is 0: with no honest loss to hide in, "
                               "the first short count would prove who took it.")
            if None not in (loss, skim) and 2 * loss + skim > 50:
                problem(f"{where}, NormalLossPercent", f"twice this ({loss:g}) plus SkimMaxPercent ({skim:g}) is more than 50, so over half "
                                                       "of a shift's work could go missing. Lower one of the two.")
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
            if role in roles and roles[role].get("Skill") != name:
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
                if person in characters:
                    for column in ("Age", "DisplayName"):
                        if row.get(column) != characters[person].get(column):
                            problem(f"{spot}, {column}", f"must match DT_Characters ({characters[person].get(column)}).")
                if row.get("bRepeats") == "True" or num(row, "Spread"):
                    problem(spot, "a person from the cast is hired once and is always themselves: bRepeats False and Spread 0.")
            if row.get("Through") == "None" and person == "None":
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
    top = num((rows_of("Progression/DT_SkillRules.csv") or {}).get("Standard", {}), "MaxSkillLevel")
    for name, row in (rules or {}).items():
        care = num(row, "CarePerLevelPercent")
        if top and care and care * top > 100:
            problem(f"{folder}DT_CrewRules.csv, row {name}, CarePerLevelPercent",
                    f"{care:g} a level makes {care * top:g} at the top skill level ({top:g}, MaxSkillLevel in DT_SkillRules), and nobody can be "
                    "more than 100 percent careful. Lower one of the two.")


def check_road(rows_of):
    """Links and design rules for the road's tables in Data/Road (stage 3; docs/design/vehicles.md)."""
    folder = "Data/Road/"
    rules, vehicles, places, reasons, answers = (
        rows_of(f"Road/DT_{name}.csv") for name in ("RoadRules", "Vehicles", "CarryPlaces", "StopReasons", "StopAnswers"))
    modes = rows_of("World/DT_TravelModes.csv") or {}
    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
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

    # What has to be there from the first day on the road: the first of the rules rows.
    first = min((row["Release"] for row in (rules or {}).values() if row.get("Release") in order), key=order.get, default=None)

    def from_the_start(row):
        return first is None or order.get(row.get("Release"), 0) <= order[first]

    if places and not from_the_start(places.get("OnYou", {})):
        problem(f"{folder}DT_CarryPlaces.csv, row OnYou, Release",
                f"is {places['OnYou']['Release']}, and the road starts in {first}: you have pockets from the first day. Put {first}.")

    for table, names, rows, what in (("DT_CarryPlaces", ROAD_PLACES, places, "place to carry things"),
                                     ("DT_StopReasons", ROAD_REASONS, reasons, "reason to be stopped")):
        where = f"{folder}{table}.csv"
        if rows is None:
            continue
        for name in rows:
            if name not in names:
                problem(f"{where}, row {name}", f"is not a {what} the road model knows. A new one needs code: ask Claude.")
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
        anyone = {(row.get("Question"), row.get("Effect")) for row in answers.values()
                  if row.get("NeedsSkill") == "None" and from_the_start(row)}
        for question in ROAD_QUESTIONS:
            if question not in {asked for asked, _ in anyone}:
                problem(where, f"has no answer to {question} that anyone can give from {first} on, so the player would be stuck.")
        if ("Look", "Refuses") not in anyone:
            problem(where, f"has no way for anyone to refuse a search from {first} on. \"No\" is always allowed.")
        for name, row in answers.items():
            spot = f"{where}, row {name}"
            if (row.get("Question") == "Look") != (row.get("Effect") in ("Consents", "Refuses")):
                problem(spot, "an answer to Look says yes or no (Consents or Refuses), and no other answer does.")
            if row.get("Effect") == "NamesReason" and row.get("Question") != "Why":
                problem(spot, "only an answer to Why names a reason.")
            skill, level = row.get("NeedsSkill", "None"), num(row, "NeedsLevel")
            if (skill == "None") != (not level):
                problem(spot, "NeedsSkill and NeedsLevel go together: None and 0, or a skill and a level.")
            elif skill != "None" and not any(mark.get("Skill") == skill and num(mark, "Level") == level
                                             and mark.get("Effect") == "DialogueOption" for mark in milestones.values()):
                problem(spot, f"no row of DT_SkillMilestones tells the player that {skill} {row.get('NeedsLevel')} opens an "
                              "answer (Effect DialogueOption).")

    used = {"Walk", *(row.get("TravelMode") for row in (vehicles or {}).values())}
    for name, mode in modes.items():
        if name in used and not num(mode, "CarryLiters"):
            problem(f"Data/World/DT_TravelModes.csv, row {name}, CarryLiters",
                    "is 0, and you carry things yourself this way, so it needs room. Put how many liters fit.")

    where = f"{folder}DT_Vehicles.csv"
    if vehicles is not None:
        if len(vehicles) > MAX_VEHICLE_ROWS:
            problem(where, f"has {len(vehicles)} rows; the road model holds {MAX_VEHICLE_ROWS}. Ask Claude to raise MaxVehicleRows.")
        for name, row in vehicles.items():
            spot = f"{where}, row {name}"
            mode = row.get("TravelMode", "")
            if mode in modes:
                if modes[mode].get("bHasPlates") != "True" and (
                        row.get("StartsWith") != "None" or num(row, "TagDays") or num(row, "WearTimes") or row.get("bInYourName") == "True"):
                    problem(spot, "has no plates (DT_TravelModes), so it has no tag, no lights to go out and no name on it: "
                                  "StartsWith None, TagDays 0, bInYourName False, WearTimes 0.")
            unlock = row.get("Unlock", "")
            if unlock in unlocks and (unlocks[unlock].get("GrantKind") != "Vehicle" or unlocks[unlock].get("Grants") != mode):
                problem(f"{spot}, Unlock", f"{unlock} doesn't grant a {mode} (GrantKind Vehicle).")
            starts = row.get("StartsWith", "None")
            if starts != "None" and reasons is not None and reasons.get(starts, {}).get("Kind") != "Fault":
                problem(f"{spot}, StartsWith", f"{starts} is not a Fault in DT_StopReasons.")
        sold = {row.get("Unlock") for row in vehicles.values()}
        for name, row in unlocks.items():
            if row.get("GrantKind") == "Vehicle" and row.get("Grants") in modes and name not in sold:
                problem(f"Data/Progression/DT_Unlocks.csv, row {name}", "sells a vehicle that has no row in DT_Vehicles.")


def game_minute(hour):
    """An hour from a table as a minute of the day, rounded the way the game rounds it: in single precision, halves up."""
    def single(value):
        return struct.unpack("f", struct.pack("f", value))[0]
    return math.floor(single(single(single(hour) * 60) + 0.5))


def check_visit_clash(spot, visit, routine, person, away):
    """Says if a visit meets a time its person is away. Both are (from, to) in minutes since midnight. A visit that runs
    past midnight also meets the next day's routines, whatever weekday they're on."""
    (start, end), (begins, ends) = visit, away
    day = 24 * 60
    if begins < end and start < ends:
        problem(spot, f"{person} can be away then, in the routine {routine}. Move the visit.")
    elif end > day and begins + day < end and start < ends + day:
        problem(spot, f"the wait runs past midnight, and {person} can be away then, in the routine {routine}. Move the visit.")


def check_hallway(rows_of):
    """Links between the hallway tables and the story, heat, bills and customers (docs/demo/people-at-the-door.md), and nobody
    in two places at once."""
    people = rows_of("Hallway/DT_HallPeople.csv")
    visits = rows_of("Hallway/DT_HallVisits.csv") or {}
    reactions = rows_of("Hallway/DT_HallReactions.csv") or {}
    if people is None:
        return
    where = "Data/Hallway/DT_HallPeople.csv"
    characters = rows_of("Story/DT_Characters.csv")
    customers = rows_of("Economy/DT_Customers.csv") or {}
    captions = rows_of("UI/DT_SoundCaptions.csv")
    for name, row in people.items():
        if characters is not None and name not in characters:
            problem(f"{where}, row {name}", f"there is nobody called {name} in DT_Characters. {pick(name, characters)}")
        elif characters and arrives_too_late(row, characters[name]):
            problem(f"{where}, row {name}, Version", f"is {row['Version']}, but in DT_Characters {name} "
                                                     f"{arrives_too_late(row, characters[name])[0]}.")
        if (row["IfBusy"] == "Home") != (row["ComesFrom"] == "Unit4A"):
            problem(f"{where}, row {name}, IfBusy", f"is {row['IfBusy']}, but ComesFrom is {row['ComesFrom']}: only somebody who lives in 4A "
                    f"can wait at Home, and they never wait anywhere else. Put {'Home' if row['ComesFrom'] == 'Unit4A' else 'Behind or Stairs'}.")
        if row.get("Knock") == "None" and num(row, "KnockAgainMinutes"):
            problem(f"{where}, row {name}, KnockAgainMinutes", "is set, but Knock is None: they never knock. Put 0.")
        caption = f"Knock_{row.get('Knock')}"
        if captions is not None and caption != "Knock_None":
            if caption not in captions:
                problem(f"{where}, row {name}, Knock", f"needs a row {caption} in DT_SoundCaptions, for players who can't hear it. "
                                                       f"{pick(caption, [n for n in captions if n.startswith('Knock_')])}")
            elif arrives_too_late(row, captions[caption]):
                problem(f"{where}, row {name}, Knock", f"in DT_SoundCaptions {caption} {arrives_too_late(row, captions[caption])[0]}.")
    for name, row in customers.items():
        if name not in people:
            problem(where, f"has no row {name}. Every customer in DT_Customers walks to your door, so each needs one.")
        elif num(people[name], "Version") != num(row, "Version"):
            problem(f"{where}, row {name}, Version", f"has to be {row['Version']}, the same as this customer's in DT_Customers.")

    # Nobody in two places at once. A routine can start and end VaryMinutes earlier or later.
    def days(row):
        return {"Daily": set(WEEKDAYS), "Weekdays": set(WEEKDAYS[:5]), "Weekend": set(WEEKDAYS[5:])}.get(row["Days"], {row["Days"]})

    def minutes(row, slack=0):
        return game_minute(num(row, "FromHour")) - slack, game_minute(num(row, "ToHour")) + slack

    where = "Data/Hallway/DT_HallRoutines.csv"
    routines = rows_of("Hallway/DT_HallRoutines.csv") or {}
    for index, (name, row) in enumerate(routines.items()):
        vary = num(row, "VaryMinutes")
        start, end = minutes(row, vary)
        if start < 0 or end > 24 * 60:
            problem(f"{where}, row {name}, VaryMinutes", f"{row['VaryMinutes']} minutes earlier or later goes past midnight. Put a smaller number, "
                                                         "or move the hours.")
        for other in list(routines)[:index]:
            others = routines[other]
            begins, ends = minutes(others, num(others, "VaryMinutes"))
            if others["Person"] == row["Person"] and days(others) & days(row) and start < ends and begins < end:
                problem(f"{where}, row {name}, FromHour", f"this overlaps {other}, which would put {row['Person']} in two places. VaryMinutes "
                                                          "counts too: leave room for both.")
    where = "Data/Hallway/DT_HallVisits.csv"
    for name, row in visits.items():
        if row["Place"] == "Door" and not num(row, "WaitMinutes"):
            problem(f"{where}, row {name}, WaitMinutes", "is 0, so there's no time to answer the door. Put how many game minutes they wait.")
        if row["Cause"] != "StoryDay" and num(row, "Day"):
            problem(f"{where}, row {name}, Day", f"is set, but Cause is {row['Cause']}, and only a StoryDay has a day. Put 0.")
        if row["Cause"] == "StoryDay" and not num(row, "Day"):
            problem(f"{where}, row {name}, Day", "is 0, and Cause is StoryDay. Put the day it happens.")
        start, end = minutes(row)
        # Even a note takes a minute to slide under the door, after the wait if there is one.
        at_the_end = 1 if row["IfNoAnswer"] in ("Note", "OwnKey") else 0
        end += max(num(row, "WaitMinutes") + at_the_end, 1)
        for other, others in routines.items():
            if others["Person"] in (row["Person"], row["With"]) and others["Place"] in ("Out", "Asleep"):
                check_visit_clash(f"{where}, row {name}, FromHour", (start, end), other, others["Person"],
                                  minutes(others, num(others, "VaryMinutes")))
    for name, row in reactions.items():
        if row["Where"] in ("Out", "Asleep"):
            problem(f"Data/Hallway/DT_HallReactions.csv, row {name}, Where", f"is {row['Where']}, and nobody notices anything there. "
                                                                             "Pick another place.")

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

    where = "Data/Hallway/DT_HallVisits.csv"
    heat_rules = (rows_of("Heat/DT_HeatRules.csv") or {}).get("Demo", {})
    full = max((rows_of("Core/DT_GameRules.csv") or {}).values(), key=lambda row: num(row, "DemoVersion") or 0, default={})
    for name, row in visits.items():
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


def check_investigator(rows_of):
    """The financial investigator (Data/Law/DT_InvestigatorRules): it works the case file and reads the money."""
    for name, row in (rows_of("Core/DT_GameRules.csv") or {}).items():
        if row.get("InvestigatorRules", "None") != "None" and "None" in (row.get("CaseRules", "None"), row.get("MoneyRules", "None")):
            problem(f"Data/Core/DT_GameRules.csv, row {name}, InvestigatorRules",
                    "needs CaseRules and MoneyRules too: there is no paper trail to read, or no case file to add to.")


def check_deputy(rows_of):
    """The one-hour deputy test in Data/Deputy (docs/proposals/solo-cop-career.md). bash Tools/test-sim.sh plays it."""
    for name, row in (rows_of("Core/DT_GameRules.csv") or {}).items():
        if row.get("DeputyRules", "None") != "None":
            problem(f"Data/Core/DT_GameRules.csv, row {name}, DeputyRules",
                    "must be None: nobody plays the other side in the game itself. The one-hour test comes after stage 2, in a preset of its own.")

    for name, row in (rows_of("Deputy/DT_DeputyRules.csv") or {}).items():
        start, hours = num(row, "ShiftStartHour"), (num(row, "BlocksPerShift") or 0) * (num(row, "BlockHours") or 0)
        if start is not None and start + hours > 24:
            problem(f"Data/Deputy/DT_DeputyRules.csv, row {name}, ShiftStartHour",
                    f"makes a shift end at {start + hours:g}:00. It has to end the day it starts: put {24 - hours:g} or earlier.")

    where = "Data/Deputy/DT_DeputyLeads.csv"
    for name, row in (rows_of("Deputy/DT_DeputyLeads.csv") or {}).items():
        age = num(row, "WhoAge") or 0
        if row.get("Who") and age < 18:
            problem(f"{where}, row {name}, WhoAge", "Everybody in the game is an adult (content rule 5). Put 18 or more.")
        elif age and not row.get("Who"):
            problem(f"{where}, row {name}, WhoAge", "is somebody's age, and Who is empty. Put 0, or say who it is.")
        if (row.get("Shows") != "None" and row.get("How") != "Knock") != bool(row.get("FollowUp")):
            problem(f"{where}, row {name}, FollowUp", "is what checking it finds, so it goes with a card that can be checked: "
                                                      "one where Shows is Holds or Clears, and How isn't Knock.")

    spots, hides = rows_of("Deputy/DT_DeputySpots.csv") or {}, rows_of("Deputy/DT_DeputyHides.csv") or {}
    told, held = {}, {}
    for name, row in hides.items():
        where = f"Data/Deputy/DT_DeputyHides.csv, row {name}"
        for column in ("ProductSpot", "PackagingSpot", "CashSpot", "MovesTo"):
            if spots.get(row.get(column), {}).get("bPlants") == "True":
                problem(f"{where}, {column}", "is in with the plants, and nobody misses those. Pick another spot.")
        if row.get("MovesTo") == row.get("ProductSpot"):
            problem(f"{where}, MovesTo", "has to be somewhere else than ProductSpot, or nothing moves.")
        for column, taken, verb in (("ToldBy", told, "gives away"), ("ProductSpot", held, "is where")):
            other = taken.setdefault(row.get(column), name)
            if other != name:
                problem(f"{where}, {column}", f"{row.get(column)} already {verb} {other}{'' if column == 'ToldBy' else ' hides it'}. Every row needs its own.")

    # The board in the floor is the one the player builds, so a deputy misses it as often as police miss the player's.
    board = num((rows_of("Growing/DT_Equipment.csv") or {}).get("Stash_Floorboard", {}), "EffectAmount")
    hidden = num(spots.get("Floorboard", {}), "Concealment")
    if None not in (board, hidden) and 0 < board < 100 and board != hidden:     # a board that makes no sense has a message of its own
        problem("Data/Deputy/DT_DeputySpots.csv, row Floorboard, Concealment",
                f"is {hidden:g}, and the same board hides {board:g} for the player (Stash_Floorboard in DT_Equipment, EffectAmount). Put {board:g}.")


def check_rivals(rows_of):
    """Links and design rules for the rival crews in Data/Rivals (docs/design/rivals.md)."""
    folder = "Rivals/DT_Rival"
    crews, held, steps, moves, deals, extra = (
        rows_of(f"{folder}{name}.csv") or {} for name in ("Crews", "Blocks", "Steps", "Moves", "Deals", "Evidence"))
    levels, rules = rows_of("Rivals/DT_TurfLevels.csv") or {}, rows_of("Rivals/DT_TurfRules.csv") or {}
    standing = rows_of("Rivals/DT_RivalStanding.csv") or {}
    evidence = rows_of("Law/DT_CaseEvidence.csv") or {}
    blocks = rows_of(WORLD_BLOCKS)

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else -1

    for name, row in (rows_of("Core/DT_GameRules.csv") or {}).items():
        if name in DEMO_PRESETS and row.get("RivalRules", "") != "None":
            problem(f"Data/Core/DT_GameRules.csv, row {name}, RivalRules",
                    "must be None: nobody else sells in the one-room demo. The first rival crew arrives in stage 3, in a preset of its own.")

    where = "Data/Rivals/DT_RivalCrews.csv"
    for name, row in crews.items():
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
        if steps.get(row.get("MinStep"), {}).get("bHostile") == "False":
            problem(f"{spot}, MinStep", "moves only start at a hostile step.")
        for kind, strength in (("VictimEvidence", "VictimStrength"), ("OwnEvidence", "OwnStrength")):
            if (row.get(kind) == "None") != (num(row, strength) == 0):
                problem(f"{spot}, {strength}", f"{kind} and {strength} go together: set both, or None and 0.")
        if row.get("MinStep") in ("Robbery", "War") and row.get("OwnEvidence") == "None":
            problem(f"{spot}, OwnEvidence", "robbery and violence always leave evidence against whoever does it.")

        if row.get("Release") == "Stage3" and (num(row, "CooldownDays") or 0) < 7:
            problem(f"{spot}, CooldownDays", "must be at least 7: the limit of moves a week counts each kind once.")

    where = "Data/Rivals/DT_RivalDeals.csv"
    for name, row in deals.items():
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
        away, again = num(row, "AwayDays"), num(row, "SecondChanceDays")
        if None not in (away, again) and again < away:
            problem(f"{where}, row {name}, SecondChanceDays",
                    f"is {again:g}, less than AwayDays ({away:g}). A regular who left stays away that long at least.")
        cap = num(deals.get("KeepYourSide", {}), "ShareCapPercent")
        tolerated = num(row, "ToleratedSharePercent")
        if None not in (cap, tolerated) and cap <= tolerated:
            problem(f"{where}, row {name}, ToleratedSharePercent",
                    f"is {tolerated:g}, and keeping to your side allows {cap:g} (DT_RivalDeals). Keep it under that, or there is nothing to sign for.")
    for name in ("KeptADeal", "AskedForASitDown", "LeftTheBlock"):
        if name in standing and not num(standing[name], "EveryDays"):
            problem(f"Data/Rivals/DT_RivalStanding.csv, row {name}, EveryDays", "must be above 0: it counts once in so many days, or after so many.")


def check_fronts(rows_of):
    """Links and design rules for running a front business in Data/Fronts (docs/design/fronts.md)."""
    rules, hours, chores, faults, finds, regulars, weeks, lines, visits, stops, questions, plans = (
        rows_of(f"Fronts/DT_Front{name}.csv") or {}
        for name in ("Rules", "Hours", "Chores", "Faults", "Finds", "Regulars", "Weeks", "Lines", "VisitRules", "Visit", "Questions", "Plans"))
    fronts, places = rows_of("Money/DT_FrontTypes.csv") or {}, rows_of("World/DT_Places.csv") or {}

    for name in DEMO_PRESETS:
        if (rows_of("Core/DT_GameRules.csv") or {}).get(name, {}).get("FrontVisitRules", "None") != "None":
            problem(f"Data/Core/DT_GameRules.csv, row {name}, FrontVisitRules",
                    "must be None: nobody runs a front in the one-room demo. The laundromat opens in stage 3, in a preset of its own.")

    def spot(table, name, column=None):
        return f"Data/Fronts/{'DT_Front' + table}.csv, row {name}" + (f", {column}" if column else "")

    for name, row in rules.items():
        front = fronts.get(name) or plans.get(name)
        if front is None:
            problem(spot("Rules", name), "is not a row in DT_FrontTypes or DT_FrontPlans, so there is no such front to run.")
            continue
        if num(row, "BrokenAtStart") >= num(front, "StandardMachines"):
            problem(spot("Rules", name, "BrokenAtStart"), f"has to leave some of its {front['StandardMachines']} machines working.")
        if num(row, "DownPaymentUSD") > num(front, "PriceUSD"):
            problem(spot("Rules", name, "DownPaymentUSD"), f"is more than the whole price, ${num(front, 'PriceUSD'):,.0f}.")
        elif num(row, "OffPerOldMachineUSD") * num(row, "BrokenAtStart") >= num(front, "PriceUSD") - num(row, "DownPaymentUSD"):
            problem(spot("Rules", name, "OffPerOldMachineUSD"), "fixing the old machines would pay off everything that's owed. Make it smaller.")
        if len(finds) < num(row, "BrokenAtStart"):
            problem("Data/Fronts/DT_FrontFinds.csv", f"has {len(finds)} things to find for {name}'s {row['BrokenAtStart']} old machines, so they'd repeat before they're all fixed.")

        # Customers by the hour: a full week while the door is open, and what the night would add.
        mine = {num(line, "Hour"): line for line in hours.values() if line.get("FrontType") == name}
        if sorted(mine) != list(range(24)):
            problem("Data/Fronts/DT_FrontHours.csv", f"{name} needs one row for each hour from 0 to 23, and has {len(mine)}.")
            continue
        place = places.get(name)
        if place:
            opens, closes = num(place, "OpenHour"), num(place, "CloseHour")
            total = sum(num(line, f"{day}Percent") for hour, line in mine.items() if opens <= hour < closes for day in WEEKDAYS)
            if abs(total - 100) > 0.05:
                problem("Data/Fronts/DT_FrontHours.csv", f"{name} is open {opens:g} to {closes:g}, and those hours add up to {total:g}% of a full week's customers. They should add up to 100.")
            for regular, line in regulars.items():
                if not opens <= num(line, "Hour") < closes:
                    problem(spot("Regulars", regular, "Hour"), f"comes at {line['Hour']}, when {name} is shut.")
            for visit, line in visits.items():
                if not opens <= num(line, "VisitHour") <= closes - num(row, "HoursPerVisit"):
                    problem(spot("VisitRules", visit, "VisitHour"), f"is {line['VisitHour']}, and his wash takes {row['HoursPerVisit']} hours. {name} is open {opens:g} to {closes:g}.")

    # News: every week is heard about from somebody who really is in there, and the quiet ones and busy ones even out.
    for name, row in regulars.items():
        if weeks.get(row.get("HearsAbout"), {}).get("HeardFrom") != name:
            problem(spot("Regulars", name, "HearsAbout"), f"{row.get('HearsAbout')} isn't heard from {name} in DT_FrontWeeks. The two have to name each other.")
    seen = {}
    for name, row in regulars.items():
        when = (row.get("DayOfWeek"), row.get("Hour"))
        if when in seen:
            problem(spot("Regulars", name, "Hour"), f"comes at the same hour as {seen[when]}. Give each their own, so there's somebody in on more days.")
        seen[when] = name
    if weeks and "Ordinary" not in weeks:
        problem("Data/Fronts/DT_FrontWeeks.csv", "needs a row named Ordinary: the first weeks are always ordinary ones.")
    for name, row in weeks.items():
        if (name == "Ordinary") == bool(row.get("HeardLine")):
            problem(spot("Weeks", name, "HeardLine"), "is what somebody says about it: every week but Ordinary needs one.")
    weight = sum(num(row, "Weight") for row in weeks.values())
    if weight:
        usual = sum(num(row, "Weight") * num(row, "VisitsPercent") for row in weeks.values()) / weight
        if not 95 <= usual <= 105:
            problem("Data/Fronts/DT_FrontWeeks.csv", f"the average week brings {usual:.0f}% of the usual customers. Keep it between 95 and 105, or news quietly changes the balance.")

    # Doing it yourself always beats paying, and something is always inside.
    for name, row in faults.items():
        if num(row, "RepairmanUSD") <= num(row, "PartUSD"):
            problem(spot("Faults", name, "RepairmanUSD"), "should cost more than the part: paying is for when you'd rather not come.")
    if faults and not any(row.get("bHoldsFind") == "True" for row in faults.values()):
        problem("Data/Fronts/DT_FrontFaults.csv", "needs a fault with bHoldsFind: what you pull out is the reason to fix the next one.")
    for name, row in finds.items():
        if not row.get("ReturnText") and (row.get("Regular") != "None" or num(row, "WordIfReturned")):
            problem(spot("Finds", name, "ReturnText"), "is what happens when you give it back, and this one belongs to somebody.")
    for need, why in (("SundayPage", "the week's page is the one decision that matters"), ("Lint", "the code looks it up"), ("Fold", "the code looks it up"), ("Repair", "machines that work are what a visitor counts"), ("Mop", "the shop has to be able to get cleaner")):
        if chores and need not in chores:
            problem("Data/Fronts/DT_FrontChores.csv", f"needs a row named {need}: {why}.")

    for name, row in chores.items():
        if (row.get("FindsIn") == "None") != (num(row, "FindPercent") == 0):
            problem(spot("Chores", name, "FindPercent"), "is how often something turns up in FindsIn. Give both, or None and 0.")

    # Lines: every moment has something to say, said by the right person.
    for moment, speaker in FRONT_MOMENTS.items():
        said = [name for name, row in lines.items() if row.get("Moment") == moment]
        if lines and not said:
            problem("Data/Fronts/DT_FrontLines.csv", f"has no line for {moment}, so {speaker} would say nothing.")
        for name in said:
            if lines[name].get("Speaker") != speaker:
                problem(spot("Lines", name, "Speaker"), f"{moment} is {speaker}'s moment.")

    # The visit: a fixed order, about as long as one wash, and questions a true answer can never make worse.
    order = sorted(num(row, "Order") for row in stops.values())
    if order != list(range(1, len(order) + 1)):
        problem("Data/Fronts/DT_FrontVisit.csv", "Order must count 1, 2, 3 and so on, with no gap: the visit goes the same way every time, so it can be learned.")
    for name, row in visits.items():
        asked = [line for line in questions.values() if line.get("AskedOf") == "You"]
        subjects = {line.get("AsksAbout") for line in asked}
        if len(subjects) < num(row, "QuestionsToYou"):
            problem(spot("VisitRules", name, "QuestionsToYou"), f"asks about {row['QuestionsToYou']} different things, and DT_FrontQuestions only has {len(subjects)}.")
        total = num(row, "QuestionsToYou") + num(row, "QuestionsToAttendant")
        if total * num(row, "GoodAnswerShare") >= 1:
            problem(spot("VisitRules", name, "GoodAnswerShare"), f"{total:g} good answers would make a bad page disappear. They should only make it smaller.")
    for name, row in questions.items():
        yours = row.get("AskedOf") == "You"
        if yours != bool(row.get("Story")) or yours != bool(row.get("GivenAwayLine")):
            problem(spot("Questions", name, "Story"), "a question to you needs a Story and what gives it away. The attendant never lies, so theirs has neither.")
        if not yours and row.get("StoryHoldsWhen") != "Never":
            problem(spot("Questions", name, "StoryHoldsWhen"), "is Never for the attendant, who has no story.")

    for name, row in plans.items():
        if name in fronts:
            problem(spot("Plans", name), "is in Data/Money/DT_FrontTypes.csv now, so take it out of here: one price for one thing.")
        if num(row, "MaxMachines") < num(row, "StandardMachines"):
            problem(spot("Plans", name, "MaxMachines"), "must be at least StandardMachines.")


def check_products(rows_of):
    """Links and design rules for the invented product line in Data/Products (docs/design/products.md).
    Tools/products.py plays the numbers; this only checks that the tables fit together."""
    names = ("Products", "ProductEffects", "ProductBuyers", "ProductRivals", "ProductEvidence", "ProductListing", "ProductAging",
             "LabItems", "LabStations", "LabRecipes", "LabSteps", "LabHazards", "LabSources", "LabBatches", "LabRules")
    all_rows = {name: rows_of(f"Products/DT_{name}.csv") or {} for name in names}
    (products, effects, buyers, rivals, extra, listing, aging,
     items, stations, recipes, steps, hazards, sources, batches, rules) = all_rows.values()
    evidence = rows_of("Law/DT_CaseEvidence.csv") or {}
    blocks, places = rows_of(WORLD_BLOCKS) or {}, rows_of(WORLD_PLACES) or {}
    gear, craft_items = rows_of("Growing/DT_Equipment.csv") or {}, rows_of("Crafting/DT_CraftItems.csv") or {}

    def release(row):
        value = row.get("Release")
        return RELEASES.index(value) if value in RELEASES else -1   # demo tables have a Version instead: always earlier

    def spot(table, name, column=None):
        return f"Data/Products/{'DT_' + table}.csv, row {name}" + (f", {column}" if column else "")

    # Every line of text: filled in, and free of the words that would make a product real.
    for table, rows in all_rows.items():
        written = [column for column, kind in TABLES[f"Products/DT_{table}.csv"].items() if kind[0] == "text"]
        for name, row in rows.items():
            for column in written:
                text = row.get(column, "")
                word = NOT_IN_PRODUCTS.search(text) if column != "Notes" else None
                if word:
                    problem(spot(table, name, column), f"says '{word.group(0)}'. Invented products never look like, get taken like or get made "
                                                       "like a real drug, so find another word (docs/design/products.md).")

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
        if (row.get("When") == "Regulars") != (num(row, "LastsHours") == 0):
            problem(spot("ProductEffects", name, "LastsHours"), "is 0 for a Regulars row, which lasts as long as they keep buying, and above 0 for the rest.")
        if num(row, "ChangePercent") == 0:
            problem(spot("ProductEffects", name, "ChangePercent"), "is 0, so this row does nothing.")

    for name, row in buyers.items():
        home = blocks.get(places.get(row.get("Place"), {}).get("Block"), {}).get("District")
        if home and home != row.get("District"):
            problem(spot("ProductBuyers", name, "Place"), f"{row['Place']} is in {home}, not {row.get('District')}.")
        if (row.get("Channel") == "Wholesale") != (row.get("Profile") == "Reseller"):
            problem(spot("ProductBuyers", name, "Channel"), "Wholesale and Reseller go together.")
        if row.get("Channel") == "Party" and not num(products.get(row.get("Product"), {}), "SellerSharePercent"):
            problem(spot("ProductBuyers", name, "Channel"), "a party's host keeps a share, so the product needs a SellerSharePercent.")

    held = {}
    for name, row in rivals.items():
        sells = row.get("Does") in ("Sells", "Copies")
        if sells != bool(num(row, "SharePercent")):
            problem(spot("ProductRivals", name, "SharePercent"), "a crew that Sells or Copies needs a share of the buyers, and the others have 0.")
        held[row.get("Product")] = held.get(row.get("Product"), 0) + (num(row, "SharePercent") or 0)
    for row in rules.values():
        for product, share in held.items():
            if share + (num(row, "MaxMarketSharePercent") or 0) > 100:
                problem("Data/Products/DT_ProductRivals.csv", f"rivals hold {share:g}% of {product}'s buyers, which leaves less than the "
                                                              f"{num(row, 'MaxMarketSharePercent'):g}% you can reach (DT_LabRules).")

    for name in items:
        if name in gear or name in craft_items or name in products:
            problem(spot("LabItems", name), "has the same name as a row in DT_CraftItems, DT_Equipment or DT_Products. Recipes look names up in all of them.")
    for name, row in items.items():
        if (row.get("SoldBy") == "None") != (num(row, "PriceUSD") == 0):
            problem(spot("LabItems", name, "PriceUSD"), "a price and a shop go together: set both, or 0 and None.")

    rooms = [row for row in (rows_of("World/DT_Properties.csv") or {}).values() if row.get("bFitsLab") == "True"]
    for name, row in stations.items():
        if rooms and not any(release(room) <= release(row) and (num(room, "PowerLimitWatts") or 0) >= (num(row, "PowerWatts") or 0) for room in rooms):
            problem(spot("LabStations", name, "PowerWatts"), "no property that fits a lab by then has the power to run it (DT_Properties).")

    for name, row in recipes.items():
        where = spot("LabRecipes", name)
        for column in ("Input1", "Input2", "Output", "Byproduct"):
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
        if row["bLegal"] == "True" and num(row, "LoudnessTimes"):
            problem(spot("ProductListing", name, "LoudnessTimes"), "a sale that's legal can't add to the case. Set it to 0.")
    days = [num(row, "StartsDay") for row in phases]
    if phases and ([num(row, "StepOrder") for row in phases] != list(range(1, len(phases) + 1)) or days != sorted(set(days)) or days[0] != 0):
        problem("Data/Products/DT_ProductListing.csv", "steps run 1, 2, 3 with no gap, and their days climb from 0.")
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


def check_bond_discount(calls):
    """As ValidateData in CustodyModel.h: BondReady takes a percentage off the bail."""
    for name, row in calls.items():
        if row.get("Effect") == "BondReady" and (num(row, "EffectAmount") or 0) > 100:
            problem(f"Data/{PHONE_CALLS}, row {name}, EffectAmount",
                    f"is {row['EffectAmount']}, and BondReady takes at most 100 percent off the bail. Put 100 or less.")


def check_condition_hours(conditions):
    """As ValidateData in CustodyModel.h: the two conditions that happen between two hours of one day."""
    for name in ("BondCalls", "DeputyVisits"):
        row = conditions.get(name, {})
        start, end = num(row, "FromHour"), num(row, "ToHour")
        if None not in (start, end) and not start < end:
            problem(f"Data/Custody/DT_Conditions.csv, row {name}, FromHour",
                    f"is {row['FromHour']}, and it has to be before ToHour ({row['ToHour']}) on the same day.")


def check_custody(rows_of):
    """Links and design rules for what happens after an arrest (Data/Custody, docs/design/after-the-arrest.md).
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
    check_bond_discount(calls)
    check_condition_hours(conditions)
    if not rules:
        return

    # The rules: one row for each way the police department works, so an arrest always has one.
    for name, row in (rows_of("Law/DT_CaseRules.csv") or {}).items():
        if name not in rules:
            problem(f"{folder}DT_CustodyRules.csv", f"has no row {name}. DT_CaseRules has one, so an arrest under it would have no rules.")
        elif rules[name].get("Release") != row.get("Release"):
            problem(spot("DT_CustodyRules", name, "Release"), f"must be {row.get('Release')}, the same as in DT_CaseRules.")
    # The week on bail comes after version one, so it can't stop anybody trying another rent there.
    every = num((rows_of("Economy/DT_Bills.csv") or {}).get("Rent", {}), "IntervalDays") or 0
    short = [name for name, row in rules.items() if num(row, "BailWeekDays") < every]
    if short:
        notes.append(f"Rent in Data/Economy/DT_Bills.csv is due every {every:g} days, longer than the week on bail (BailWeekDays in "
                     "Data/Custody/DT_CustodyRules.csv), so that week can pass without a rent day. It's fine for version one.")
    for name, row in rules.items():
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

    numbers = {}
    for name, row in calls.items():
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
        by = num(row, "PayLaterByDay") or 0
        if bool(later) != bool(by):
            problem(spot("DT_ReleaseRoutes", name, "PayLaterByDay"), "and PayLaterPercent go together: a second payment needs its last day.")
        elif by and not by < last_day:
            problem(spot("DT_ReleaseRoutes", name, "PayLaterByDay"), f"must be before court, which is on day {last_day:g}.")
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
    for kind in CASE_EVIDENCE:
        if kind not in spots:
            problem(f"{folder}DT_WeakSpots.csv", f"has no row {kind}. Every kind of evidence needs one, even if it says there's no weak spot.")
    for name, row in spots.items():
        if name not in CASE_EVIDENCE:
            problem(f"{folder}DT_WeakSpots.csv, row {name}", "is not a kind of evidence the case file adds.")
        elif name in evidence and row.get("Release") != evidence[name].get("Release"):
            problem(spot("DT_WeakSpots", name, "Release"), f"must be {evidence[name].get('Release')}, the same as in DT_CaseEvidence.")
        event, item = row.get("HelpedByEvent", ""), row.get("HelpedByItem", "")
        if event != "None" and tags and event not in tags:
            problem(spot("DT_WeakSpots", name, "HelpedByEvent"), f"'{event}' is not a Tag in DT_StoryTags, so it could never help.")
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
        if (row.get("AfterWork") != "None") != bool(num(row, "AfterTimes")):
            problem(spot("DT_DefenseWork", name), "AfterWork and AfterTimes go together.")

    unlocks = rows_of("Progression/DT_Unlocks.csv") or {}
    for name, row in lawyers.items():
        unlock = row.get("UnlockRow", "")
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
            problem(f"{where}, row {name}", "is not something the sentence adds up. A new one needs code: ask Claude.")
        if (row.get("Kind") == "Start") != name.startswith("Severity"):
            problem(spot("DT_SentenceFactors", name, "Kind"), "is Start for the Severity rows and Add for the rest.")

    for name, row in events.items():
        day, weight = num(row, "Day"), num(row, "Weight")
        if None not in (day, weight) and (day > 0) == (weight > 0):
            problem(spot("DT_CustodyEvents", name), "an event has either a fixed Day (Weight 0) or a Weight to be picked by (Day 0).")
        if row.get("Where") == "BailWeek" and day is not None and day > last_day:
            problem(spot("DT_CustodyEvents", name, "Day"), f"is after court, which is on day {last_day:g}.")
        only = row.get("OnlyWith", "None")
        if only != "None" and only not in conditions and only not in CASE_EVIDENCE:
            problem(spot("DT_CustodyEvents", name, "OnlyWith"), f"'{only}' is not a rule in DT_Conditions or a kind of evidence, so it would never happen.")
        elif only != "None" and day:
            problem(spot("DT_CustodyEvents", name, "OnlyWith"), "is for the small events picked at random; one with a fixed Day always happens.")
    # The custody code acts on these three itself, so they need their day.
    for name in CUSTODY_CALENDAR:
        if name not in events:
            problem(f"{folder}DT_CustodyEvents.csv", f"has no row {name}. The custody code reads its day and hour.")
        elif events[name].get("Where") != "BailWeek" or not num(events[name], "Day"):
            problem(spot("DT_CustodyEvents", name), "must be in the BailWeek with a fixed Day: the custody code acts on it.")
    offer, rulings, court = (num(events.get(name, {}), "Day") or 0 for name in CUSTODY_CALENDAR)
    if offer and rulings and court and not offer < rulings < court:
        problem(f"{folder}DT_CustodyEvents.csv", "the week must go TheOffer, RulingsCall, CourtDay, in that order.")
    midweek = deals.get("Midweek", {})
    if offer and num(midweek, "OfferDay") not in (None, offer):
        problem(spot("DT_Deals", "Midweek", "OfferDay"), f"must be {offer:g}, the Day of TheOffer in DT_CustodyEvents, when the phone rings.")
    if rulings and (num(midweek, "ExpiresDay") or 0) >= rulings:
        problem(spot("DT_Deals", "Midweek", "ExpiresDay"), "must be before the rulings (RulingsCall in DT_CustodyEvents), so taking it is a bet on your own work.")
    for name, row in rules.items():
        if court and num(row, "BailWeekDays") not in (None, court - 1):
            problem(spot("DT_CustodyRules", name, "BailWeekDays"), f"must be {court - 1:g}: court (CourtDay in DT_CustodyEvents) is the morning after.")

    inside = {row.get("Source") for row in (rows_of("Progression/DT_SkillXp.csv") or {}).values() if row.get("bInside") == "True"}
    for name, row in routines.items():
        source = row.get("PracticeSource", "")
        if source != "None" and source not in inside:
            problem(spot("DT_InsideRoutines", name, "PracticeSource"), f"'{source}' is not an inside Source in DT_SkillXp, so it would teach nothing.")


def main():
    argparse.ArgumentParser(description="Check the game's data tables before Unreal imports them.").parse_args()
    if not DATA.is_dir():
        print(f"  ✗ The Data folder is missing, with every table in it. {BRING_BACK}")
        return 1
    tables = read_tables()
    before = last_commit(tables)
    said = check_names(tables, before)
    check_cells(tables, said=said)
    waiting = bool(problems)
    if not waiting:     # the rules that compare cells need every cell to be readable
        check_rules(tables)

    changes = big_changes(tables, before, said)
    if changes:
        print("  ? Big changes since the last commit. If you meant them, carry on:")
        for file, line, column, message in changes[:MOST_CHANGES]:
            print(f"      {place(file, line, column)}  {message}")
        if len(changes) > MOST_CHANGES:
            print(f"      and {len(changes) - MOST_CHANGES} more.")
    if not problems:
        for line in notes:
            print(f"  - {line}")
        print(f"  ✓ Data tables: {len(tables)} CSV files read, and every cell fits its column, its links and the design rules.")
        return 0
    print_problems(problems)
    print(f"\nFound {len(problems)} problem{'s' if len(problems) > 1 else ''} in the data tables. In VS Code's terminal, "
          "Ctrl+click a file name to jump to the cell. Fix it, save, and run this again.")
    if waiting:
        print("Links to a table with a broken line, and the rules that compare one cell with another, are checked once that's fixed.")
    return 1


def check_planning_tables():
    """Three tables outside Data are what other checks compare with. Emptied, there is nothing left to compare, and every check
    would still pass."""
    for table, column, value, lost in (
        ("docs/level/studio-layout.csv", "Name", None, "has no row with a Name, so no sound's Place can be checked"),
        ("Tools/prototype/names.csv", "Use", "Stash", "has no Stash row, so the stash jar's name can't be checked"),
        ("Tools/prototype/names.csv", "Use", "Suggestion", "has no Suggestion row, so no suggested name can be checked"),
        ("Tools/playtest/targets.csv", "TargetReal", None, "has no row with a TargetReal, so no playtest time can be checked"),
    ):
        path = ROOT / table
        if not path.is_file():
            continue
        try:
            with path.open(newline="", encoding="utf-8") as file:
                cells = [row.get(column) for row in csv.DictReader(file)]
        except (UnicodeError, csv.Error):
            continue    # the check that reads the table says so
        if not any(cell == value if value else cell for cell in cells):
            problem(table, f"{lost}. {BRING_BACK}")


def check_rules(tables):
    """The design rules: what has to be true between cells, rows and tables. Every cell fits its column by now."""
    check_climbs(tables)
    check_planning_tables()

    def rows_of(relative):
        return tables[relative].rows if relative in tables else None

    for relative, needed in LOOKED_UP.items():
        for name, why in needed.items():
            if relative in tables and name not in tables[relative].rows:
                problem(f"Data/{relative}", f"needs a row named {name}: {why}.")

    rules = rows_of("Core/DT_GameRules.csv")
    customers = rows_of("Economy/DT_Customers.csv")
    grades = rows_of("Economy/DT_GradePrices.csv")
    seeds = rows_of("Economy/DT_Seeds.csv")
    equipment = rows_of("Growing/DT_Equipment.csv")
    levels = rows_of("Heat/DT_HeatLevels.csv")
    heat_events = rows_of("Heat/DT_HeatEvents.csv")
    craft_items = rows_of("Crafting/DT_CraftItems.csv")
    recipes = rows_of("Crafting/DT_Recipes.csv")
    recipe_steps = rows_of("Crafting/DT_RecipeSteps.csv")
    plant_strains = rows_of(PLANT_STRAINS)
    plant_rules = rows_of(PLANT_RULES)

    for name, row in (rules or {}).items():
        texts, first_text, visits = (num(row, column) for column in ("OrderTextFirstHour", "FirstTextBeforeHour", "VisitFirstHour"))
        if first_text and not texts < first_text <= visits:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, FirstTextBeforeHour",
                    f"{row['FirstTextBeforeHour']} has to be later than OrderTextFirstHour ({row['OrderTextFirstHour']}) and no later than "
                    f"VisitFirstHour ({row['VisitFirstHour']}): a regular's very first text comes between the two. Put 0 for not used.")
        soon, night = (num(row, column) for column in ("FirstVisitHoursAfterText", "NightStartHour"))
        if soon and (first_text or visits) + soon > night:
            problem(f"Data/Core/DT_GameRules.csv, row {name}, FirstVisitHoursAfterText",
                    f"{row['FirstVisitHoursAfterText']} hours after a text that can come at {int(first_text or visits)}:00 is after NightStartHour "
                    f"({row['NightStartHour']}). Make it smaller, or put 0 for not used.")
    if "Phone" in (rules or {}) and "GrowersCut" in rules:
        for column, value in rules["Phone"].items():
            if column != "Name" and column not in PHONE_PACE and value != rules["GrowersCut"].get(column):
                problem(f"Data/Core/DT_GameRules.csv, row Phone, {column}",
                        f"{value} differs from GrowersCut's {rules['GrowersCut'].get(column)}. The Phone row is GrowersCut at a phone's pace: "
                        f"only {', '.join(PHONE_PACE[:-1])} may differ.")

    if customers:
        where = "Data/Economy/DT_Customers.csv"
        for name, row in customers.items():
            total = sum(num(row, c) for c in ("PotencyWeight", "AromaWeight", "LookWeight"))
            if abs(total - 1) > 0.011:
                problem(f"{where}, row {name}, PotencyWeight",
                        f"PotencyWeight, AromaWeight and LookWeight add up to {total:.3g}, and they have to add up to 1. "
                        f"{'Take' if total > 1 else 'Add'} {abs(total - 1):.2g} {'off' if total > 1 else 'to'} one of them.")
            if row.get("ReferredBy") == name:
                problem(f"{where}, row {name}, ReferredBy", "a customer can't refer themselves. Put another customer, or None.")

    for name, row in (rows_of("Economy/DT_Bills.csv") or {}).items():
        if num(row, "Version") == 1 and num(row, "PricePerUnitUSD"):
            problem(f"Data/Economy/DT_Bills.csv, row {name}, PricePerUnitUSD",
                    "bills by the unit only come in version 2, so the game refuses this one. Put 0, and the price in FixedAmountUSD.")

    for name in grades or {}:
        if name not in GRADES:
            problem(f"Data/Economy/DT_GradePrices.csv, row {name}", f"the plant sim gives no grade called {name}. {pick(name, GRADES)}")
    for name in GRADES:
        if grades is not None and name not in grades:
            problem("Data/Economy/DT_GradePrices.csv", f"has no row {name}. The plant sim gives that grade, so it needs a price here.")

    check_slices(rows_of, rules, grades)

    for name, row in (seeds or {}).items():
        if row["bMixed"] != "True" and (num(row, "FemaleChancePercent") or 0) < 90:
            problem(f"Data/Economy/DT_Seeds.csv, row {name}, bMixed",
                    f"is False, and FemaleChancePercent is {row['FemaleChancePercent']}: where packets come true to type (DT_GeneticsRules' "
                    f"bTrueToType) this one would still be all female. Put True for loose or regular seed.")
        elif row["bMixed"] != "True" and row["Strain"] != name:
            problem(f"Data/Economy/DT_Seeds.csv, row {name}, Strain",
                    f"is {row['Strain']}, and bMixed is False. A packet that comes true to type is named after its strain: put {name}. "
                    f"Only loose or regular seed (bMixed True) can share another row's strain.")
    for name, row in (rules or {}).items():
        for column in ("StarterStrain", "SecondStrain"):
            packet = row.get(column)
            if packet in (seeds or {}) and seeds[packet]["Strain"] != packet:
                problem(f"Data/Core/DT_GameRules.csv, row {name}, {column}",
                        f"{packet} grows {seeds[packet]['Strain']}, and a preset's packets are named after their strain. Put {seeds[packet]['Strain']}.")
    genetics = rows_of("Growing/DT_GeneticsRules.csv")
    for name in plant_rules or {}:
        if genetics is not None and name not in genetics:
            problem("Data/Growing/DT_GeneticsRules.csv", f"has no row {name}. DT_PlantRules has one, and the two go together.")

    for name, row in (plant_rules or {}).items():
        spot = f"Data/{PLANT_RULES}, row {name}"
        brown = num(row, "HairsBrownRipeness")
        if brown and not num(row, "HairsTurnRipeness") < brown:     # 0 means the hairs never brown
            problem(f"{spot}, HairsTurnRipeness", f"{row['HairsTurnRipeness']} has to be below HairsBrownRipeness "
                                                  f"({row['HairsBrownRipeness']}): the hairs start browning before they have all browned.")
        room, dry = num(row, "RoomMoisture"), num(row, "DryMoisture")
        if room >= dry and dry != num(row, "WetMoisture"):      # the two are the same where buds don't have to dry
            problem(f"{spot}, RoomMoisture", f"{row['RoomMoisture']} has to be below DryMoisture ({row['DryMoisture']}), or opening a jar "
                                             "could never dry the buds in it.")
        if not sum(num(row, column) for column in QUALITY_WEIGHTS):
            problem(f"{spot}, {QUALITY_WEIGHTS[0]}", f"is 0, and so are the other weights, so nothing would count toward quality. Put a number "
                                                     f"above 0 in one of {in_words(QUALITY_WEIGHTS)}.")
    for name, row in (genetics or {}).items():
        spot = f"Data/Growing/DT_GeneticsRules.csv, row {name}"
        if row["bStrainGenetics"] != "True":
            if row["bPlayerBreeding"] == "True":
                problem(f"{spot}, bPlayerBreeding", "is True, and breeding needs bStrainGenetics, which is False. Make both the same.")
            if row["bTrueToType"] == "True":
                problem(f"{spot}, bTrueToType", "is True, and only plants with genes can come true to type, but bStrainGenetics is False. Make both the same.")
            continue
        for column, why in (("AutoflowerYieldShare", "the game reads 0 as switched off, which is written as 1"), ("CloneRootDays", "a cutting takes time to root"), ("CloneSeedlingShare", "a clone starts as a small plant"),
                            ("RegularFemaleChancePercent", "crosses would only ever give males")):
            if not num(row, column):
                problem(f"{spot}, {column}", f"is 0, and {why}. Put a number above 0.")
        if num(row, "RegularFemaleChancePercent") == 100:
            problem(f"{spot}, RegularFemaleChancePercent", "is 100, and crosses would only ever give females. Put a number below 100.")
        if num(row, "PollenFromFlowerProgress") == 1:
            problem(f"{spot}, PollenFromFlowerProgress", "is 1, and males would never shed pollen. Put a number below 1.")

    if equipment:
        where = "Data/Growing/DT_Equipment.csv"
        for name, row in equipment.items():
            light = num(row, "LightOutput")
            best, burn = num(row, "BestDistanceCm"), num(row, "BurnDistanceCm")
            if row.get("Category") == "Light":
                if not light:
                    problem(f"{where}, row {name}, LightOutput", "is 0, and a lamp has to give light. Put a share above 0, up to 1.1.")
                if not num(row, "LightSpreadPercent"):
                    problem(f"{where}, row {name}, LightSpreadPercent", "is 0, and a lamp's light has to spread. Put 100 for the normal spread.")
                if not burn < best:
                    problem(f"{where}, row {name}, BurnDistanceCm",
                            f"{burn:g} has to be below BestDistanceCm ({best:g}): a lamp burns the plant closer than its best distance.")
            elif light:
                problem(f"{where}, row {name}, LightOutput", f"only a Light gives light, and this is a {row['Category']}. Put 0.")
            if row.get("Category") != "Light" and num(row, "LightSpreadPercent"):
                problem(f"{where}, row {name}, LightSpreadPercent", f"only a Light spreads light, and this is a {row['Category']}. Put 0.")
            if row.get("Effect") == "None" and num(row, "EffectAmount"):
                problem(f"{where}, row {name}, EffectAmount", "is set, but Effect is None. Put 0, or name the Effect.")
            hang = {column: num(row, column) or 0 for column in ("HangStartCm", "HangMinCm", "HangMaxCm", "HangStepCm")}
            if row.get("Category") == "Light":
                if not hang["HangMinCm"] < hang["HangMaxCm"]:
                    problem(f"{where}, row {name}, HangMaxCm",
                            f"{hang['HangMaxCm']:g} has to be above HangMinCm ({hang['HangMinCm']:g}): a lamp hangs on a chain with some travel.")
                elif not hang["HangMinCm"] <= hang["HangStartCm"] <= hang["HangMaxCm"]:
                    problem(f"{where}, row {name}, HangStartCm",
                            f"{hang['HangStartCm']:g} has to be from HangMinCm ({hang['HangMinCm']:g}) to HangMaxCm ({hang['HangMaxCm']:g}).")
                if not hang["HangStepCm"]:
                    problem(f"{where}, row {name}, HangStepCm", "is 0, so the chain's buttons would do nothing. Put the size of one notch.")
                elif any((hang[column] - hang["HangMinCm"]) % hang["HangStepCm"] for column in ("HangStartCm", "HangMaxCm")):
                    problem(f"{where}, row {name}, HangStepCm",
                            f"{hang['HangStepCm']:g} doesn't go a whole number of times into the chain's travel. HangStartCm and HangMaxCm "
                            "each have to be a whole number of notches above HangMinCm.")
            else:
                for column, value in hang.items():
                    if value:
                        problem(f"{where}, row {name}, {column}", f"only a Light hangs on a chain, and this is a {row['Category']}. Put 0.")
            pour = num(row, "PourPotSharePerSecond")
            if pour and row.get("Category") != "Watering":
                problem(f"{where}, row {name}, PourPotSharePerSecond", f"only Watering gear pours, and this is a {row['Category']}. Put 0.")
            if name == "WateringCan" and pour == 0:
                problem(f"{where}, row {name}, PourPotSharePerSecond", "is 0, so the can would never water the pot. Put a share above 0.")

    for name, row in (rows_of("Core/DT_GameRules.csv") or {}).items():
        spot = f"Data/Core/DT_GameRules.csv, row {name}"
        rise, down, out, wake = (num(row, column) for column in ("SunriseHour", "SunsetHour", "PassOutHour", "WakeUpHour"))
        if rise is not None and down is not None and not rise < down:
            problem(f"{spot}, SunsetHour", f"{down:g} has to be later than SunriseHour ({rise:g}).")
        if out is not None and wake is not None and not out < wake:
            problem(f"{spot}, PassOutHour", f"{out:g} has to be earlier than WakeUpHour ({wake:g}): it is the hour after midnight "
                    "when somebody still up falls asleep, and it comes before the morning.")

    trust_events = rows_of("Economy/DT_TrustEvents.csv")
    if trust_events is not None:
        where = "Data/Economy/DT_TrustEvents.csv"
        barks = rows_of(BARKS)
        situations = {row.get("Situation") for row in barks.values()} if barks else set()
        for name, row in trust_events.items():
            if name not in TRUST_EVENTS:
                problem(f"{where}, row {name}", "is not something the regulars' memory knows, so nothing would ever raise it. "
                               "A new one needs code: ask Claude to add it to the regulars' memory.")
            for column in ("OrderLine", "DoorLine"):
                line = row.get(column, "None")
                if line != "None" and barks is not None and line not in situations:
                    problem(f"{where}, row {name}, {column}",
                            f'there is no Situation "{line}" in DT_Barks, so the usual line would always play. '
                            f"{pick(line, situations, ', or None')}")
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
                problem(f"{where}, row {name}", "is not a heat event the game adds, so it would never happen. "
                               "A new heat event needs code: ask Claude to add it to the heat model.")
        for name in HEAT_EVENTS:
            if name not in heat_events:
                problem(where, f"has no row {name}. The heat model adds this event, so it needs its numbers here.")
    check_crafting(equipment, craft_items, recipes, recipe_steps)
    check_learning(rows_of)
    check_stash(rows_of)
    catalog, equipment = rows_of("Growing/DT_GearCatalog.csv"), rows_of("Growing/DT_Equipment.csv")
    if catalog is not None and equipment is not None:
        check_gear_catalog(catalog, equipment)
    check_nerve(rows_of)
    check_cash(rows_of)
    check_samples(rows_of)
    check_pre_rolls(rows_of)
    check_haggling(rows_of)
    check_bigger_bags(rows_of)
    check_grow_spots(rows_of("Growing/DT_GrowSpots.csv"), equipment)
    check_gear(equipment, rows_of("Growing/DT_GearWear.csv"), craft_items, recipes)
    check_built(equipment, recipes)
    check_grow_room(plant_rules, rows_of("Growing/DT_GrowRoomRules.csv"), rows_of("Growing/DT_GrowProblems.csv"),
                    rows_of("Growing/DT_GrowRemedies.csv"), trust_rules, rows_of("Growing/DT_Equipment.csv"))
    soundscape = rows_of(SOUNDSCAPE)
    if soundscape:
        check_soundscape(soundscape)
    hand_sounds = rows_of(HAND_SOUNDS)
    if hand_sounds:
        check_hand_sounds(hand_sounds, rows_of("UI/DT_SoundCaptions.csv") or {})
    check_progression(rows_of)
    check_achievements(rows_of)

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
    check_signs(rows_of)
    check_people(rows_of)
    check_radio_lines(rows_of)
    check_radio(rows_of)
    check_phone(rows_of)

    check_crew(rows_of)
    check_road(rows_of)

    check_rivals(rows_of)
    check_deputy(rows_of)
    check_investigator(rows_of)
    check_fronts(rows_of)
    check_products(rows_of)

    if levels:
        where = "Data/Heat/DT_HeatLevels.csv"
        lowest, *_ = levels
        if num(levels[lowest], "MinHeat"):
            problem(f"{where}, row {lowest}, MinHeat", "is the first level, so it starts at no heat at all. Put 0.")
        for (below, under), (name, row) in zip(levels.items(), [*levels.items()][1:]):
            if num(row, "MinHeat") <= num(under, "MinHeat"):
                problem(f"{where}, row {name}, MinHeat", f"{row['MinHeat']} has to be above {below}'s ({under['MinHeat']}): the rows go from "
                                                         "the lowest heat to the highest.")
            if num(row, "Version") < num(levels[lowest], "Version"):
                problem(f"{where}, row {name}, Version", f"is {row['Version']}, and heat starts at {lowest}, which only arrives in version "
                                                         f"{levels[lowest]['Version']}. Put that, or a later one.")

    check_character(rules,
                    rows_of("Character/DT_CreatorRules.csv"),
                    rows_of("Character/DT_PronounSets.csv"),
                    rows_of("Character/DT_AppearanceColors.csv"),
                    rows_of("Character/DT_AppearanceParts.csv"),
                    rows_of("Character/DT_LookPresets.csv"),
                    rows_of("Character/DT_VoiceSets.csv"),
                    rows_of("Character/DT_BodySliders.csv"))

    check_settings(rows_of("UI/DT_Settings.csv"), rows_of("UI/DT_SettingOptions.csv"), rows_of("UI/DT_SoundCaptions.csv"))
    check_screen_text(rows_of("UI/DT_ScreenText.csv"))
    if rows_of(REFUSED_NAMES) is not None:
        check_refused_names(rows_of(REFUSED_NAMES), *prototype_names())
    if rows_of(ONBOARDING) is not None:
        check_onboarding(rows_of(ONBOARDING))


if __name__ == "__main__":
    sys.exit(main())
