# Saving and loading

The save keeps a run going between play sessions: the plant, the harvested buds, the clock, the product's name, the sealed bags, the seeds and baggies left, the cash jar and the regulars, and the heat around the home. It is written for the end-of-day save in build week 20 (feature 16 of the [one-room demo plan](../../docs/demo/one-room-demo.md)): *after a day, a sleep and a quit, a fresh start shows the plant, jar, product, name and day exactly as you left them.*

**Status:** the save code is written and tested without Unreal (`bash Tools/test-sim.sh`). The Unreal parts (the save subsystem and the save tick boxes on the pot, the tray and the economy) haven't been built in Unreal yet. They stay switched off until week 20.

## How a save works, in plain words

- **One section per thing.** The save is a set of sections: one for the clock, one per pot, one per tray of buds, one for the cash jar, one for heat and so on ([the full list](#what-is-saved)). Each part of the game writes its own section whenever it changes: the pot every in-game hour, the jar on every sale.
- **Changes are saved as they happen.** Each change is added to the end of a journal file straight away, so a crash or a power cut loses seconds, not a day. When the player sleeps, everything is tidied into one fresh snapshot file and the journal starts empty again. A journal that grows past 1 MB, or past four times the snapshot in a big save, is tidied the same way without waiting.
- **Labelled values.** Inside a section, every value has a field number, like a labelled box. Adding a new value later never breaks an old save: old saves just don't have that box, and the value starts at its default.
- **Checksums.** Every change and every snapshot carries a checksum. If the power goes out halfway through writing, the half-written change is noticed and dropped, and everything before it is kept. If the journal is damaged further back, everything before the damage is kept, the log says how many changes were lost, and the journal is copied to `Run.fajournal.damaged` for a bug report, if there is room for it. The same goes for a journal that can't be used because the main save file is damaged.
- **All or nothing.** When one action changes two things, such as a harvest (the pot empties, the tray fills) or a sale (cash in, bag out), both changes go into the journal as one. After a crash either both are in the save or neither is, so a crash can never duplicate buds or cash.
- **Never overwrite what can't be read.** A save made by a newer version of the game, or one that is damaged with no good backup, is refused and left exactly as it is, with a message on screen. The same goes for a save file that is there but can't be opened just now, because a virus scan or a cloud-sync program has it, or the disk gave an error: it is never taken for "no save yet". Close the game and start it again.
- **Keep what you don't know, unless it says not to.** A section this version of the game has never heard of is kept as it is and written back, so an older game can open a newer save and lose nothing. A section numbered 1000 to 1999 is the exception: its feature has said that an older game must not play past it, so a game that doesn't know it refuses the save, the same way it refuses a newer version of a section it does know (`IsMustKnowSection` in `SaveSections.h`; [the save plan](../../docs/proposals/save-plan.md) says which feature gets such a number).
- **Only the server, and only one copy, writes.** On a client (a guest in co-op, or the second window of the editor's two-player test) the save is never opened: **Save Now**, **Delete Save** and the rest return false or nothing there. If two copies of the game that are both servers open the same save (two **Play Standalone** windows, say), the one that opened it last keeps saving and the other stops, with a message on screen, so neither can write over the other.
- **Save state, not numbers.** Growth rates, prices and heat amounts are never saved. They come from the data tables when the game loads, so a balance change reaches old saves too.

## The files

The save lives in `Saved/SaveGames/Felonious/` inside the project while playing in the editor (a build for players uses `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious/`, and a test build for yourself keeps it [inside its own folder](../../docs/guides/builds-and-releases.md#two-kinds-of-build)). Version one has one save:

| File | What it holds |
| --- | --- |
| `Run.fasave` | The snapshot: every section at the last tidy-up |
| `Run.fajournal` | Every change since then, one after another. It starts with a mark that says which snapshot they go on from |
| `Run.fasave.backup` | The snapshot before that, in case the newest is damaged |
| `Run.fasave.next` | Only while a new snapshot is being written |
| `Run.fajournal.damaged` | Only after more than the last change was lost, or after another copy's journal turned out to hold newer changes than `Run.fasave`: a copy of the journal, to send with a bug report. The game never reads it, and **Delete Save** deletes it |
| `Run.fasave.other` | Only after files from two copies of the save got mixed: the other copy's spare snapshot, which loading passed over. The game never reads it, and **Delete Save** deletes it. *When files from two copies get mixed anyway*, further down, says how to go back to it |
| `Run.faowner` | A number that says which copy of the game opened the save last. Not part of the save itself: **Delete Save** leaves it, and the next save takes it over |

To keep a copy of a run, or go back to one, follow [Backups and recovery](../../docs/guides/backups-and-recovery.md#your-games-save): always the whole folder, with the game closed. To start a fresh run while testing, close the game and delete the `Felonious` folder. The game itself calls **Delete Save** (for example on the eviction screen). **Delete Save** also ends the run being played: whatever had already begun play (the pot, the tray, the money side) is refused every save from then on, so a fade, a customer walking off or the clock's next hour can't write the old run back, and can't write over the new one either. Nothing is wrong, so **Can Save** stays true and **Get Problem Row** stays None, and what begins play after the delete saves as the new run. Open the level again right after it. In the debug room, `fa.DeleteSave` does the same from the console, and `fa.Look` says how many saves of the old run have been refused since. If another program has one of the files open, **Delete Save** returns false and stops there, so the old run still loads at the next start and can be deleted again; the run being played is ended all the same. Until then **Get Problem Row** gives `Save_CantRead`: another program is using the save.

**Has Loaded Save** is what the title screen's **Continue** goes by. It is true when the save holds a run: anything besides the note about which build opened it, which the game writes at every start. A first start that was closed at the title, or a **Delete Save** with nothing saved since, leaves files in the folder and nothing to continue. A run begun in this session counts as soon as its first part is saved, so going back to the title offers it.

## What is saved

| Section | Number | Key | What | Written by |
| --- | --- | --- | --- | --- |
| Run info | 1 | none | The `DT_GameRules` row the run plays by, the build that last saved, and the run's seed: the one number the hallway plans everybody's days from, so a reload keeps every plan. It is left out until something sets it | Save subsystem |
| Clock | 2 | none | In-game minutes since the run began (see below) | The clock, build week 4 |
| Day | 3 | none | The notes the day's summary is picked from (which day the player woke on, what the plant's burn and stretch are measured from, whether it was watered, a light bag, the rent), the phone's light with its buzzes still to come, and the closet: its door, the room's switch, whether light got in during the hour that is running, and the hours on the lamp's dial (`DaySaveSections.h`). The closet is only written once something in it has moved. Without it a game closed after midnight would let the player stay up a night longer | Sleep and the phone, build weeks 14 and 20 |
| Phone | 4 | none | The phone's log: its newest texts, each as the row of its line and the raw values that go in it, never a finished sentence; which of them were read; any still on their way; and how each order they are about ended, with the price, and the size they first asked for if they took a smaller one (`PhoneSaveSections.h`). Without it the phone would open empty beside orders that came back | The phone log, build week 14 |
| Plant | 10 | the pot's Save Id | The whole plant model, its strain and rules rows, and the lamp it was last told about, with its height. The lamp has no section of its own: when the level starts it asks the pot which notch it was left on (**Get Lamp Start Notch**) and hangs itself there before it calls **Set Lamp**, because what Set Lamp says wins over the save. From the release where strains differ (demo version 2), also the plant's own genes: every gene, the luck of its seed, how tired a mother is, and the pollen it caught; and from version 4 what is wrong with it, by `DT_GrowProblems` row name, the soil's pH and the leaf spray still on it. It also saves the stress each grow trouble has added since the plant began to flower (dry, soaked, hungry, burnt, dim), once there is any. For a plant the player bred, or one that pollen reached, also which cross it is, whose pollen it was and the number its seeds are rolled from | `UPlantGrowthComponent` |
| Batch | 11 | the tray's Save Id | The harvested buds, drying or curing, their rules row, and what the harvest remembers: how ripe it was cut (`CutRipeness`) and its worst trouble (`WorstTrouble`, `WorstTroubleStress`), and the light its buds got (`Light`); in the grower's cut also [how they hung and their sweat](#drying-and-jars-in-the-save-the-growers-cut). The bud of a cross also has the key of its product | `UProductBatchComponent` |
| Grow room | 12 | the room's save id (`Closet` in the demo) | The closet's air, how much of each pest and mold is around, and the traps and helpful bugs still at work, by `DT_GrowProblems` row name | The grow room, demo version 4 only: not written before it |
| Cross book | 13 | none | What the player bred: each cross with its two parents and its newest generation, each envelope of seeds with its mother's and father's genes and how many of its seeds are planted, how many loose seeds of each `DT_Seeds` row were planted, and how many lot numbers were given out, so the next seed is the same plant after a reload. A cross's name is in Product, under the cross's key. Left out until something is bred | The page's breeding steps (P1 to P6 of [your own cross](../../docs/proposals/your-own-cross.md)), demo version 4 |
| Lamps | 15 | none | Where there is more than one lamp: each one's DT_Equipment row, the DT_GrowSpots row it hangs at, its height and its switch | The browser game |
| Product | 20 | the product's save id (`Product1` in version one) | The product's name, empty until the player names it, and the strain it is made from | Feature 10 |
| Supplies | 21 | none | Seeds left by `DT_Seeds` row, and supplies left by `DT_Equipment` row, such as empty baggies | The starter kit, then feature 9 |
| Bags | 22 | the container's save id | Every sealed bag in it, in order: its product, its packaging row, its true weight, what the scale showed, the order it was made for, light, heavy or exact, and its report card, which carries the harvest's memory | Feature 9 |
| Scale | 23 | the scale's save id | The buds on the pan and the scale's random stream, so a reload can't re-roll the next pinch. From demo version 4 also how far it has drifted, so a reload can't undo that; a scale that reads true adds nothing | Feature 9 |
| Gear | 24 | the home's save id (`Home` in the demo) | Every piece of gear that wears out or that the player built, by `DT_Equipment` row: how worn it is, its luck, a timer that stuck with the lamp on, how well it was built; and the random stream a new piece's luck comes from, so a reload can't roll a better fan | The gear code, demo versions 3 and 5 |
| Stash | 25 | the spot's save id (`FloorStash`) | One hiding spot the player built: how well, when, how much of its new look was taken off, the bags in it with their product and packaging, and the cash. From version 3 also which part of that cash is in bricks | The stash code, demo version 2 |
| Pre-rolls | 26 | the save id of what holds them | How many pre-rolls there are, and how safe the worst buds in them were. Left out with none | The crafting component, demo version 4 |
| Money | 30 | none | The cash jar, your price per gram, and today's and yesterday's money for the summary (from version 3 with the day's tips, credit given and paid back, and customers who got sick) | `UEconomyComponent` |
| Orders | 31 | none | Each regular by name (how much they want to buy, budget left, visits), the open orders, and the economy's random stream. From version 3 each open order also saves whether it is on credit, when its customer knocked, how safe the bag handed over was, and whether the waiting text went and the door was answered, and from version 4 how many pre-rolls they bought this visit. Where the price follows the bud (the `GrowersCut` row), also the score of the bag they were offered. From stage 3, whether you said you would bring it. Where haggling is on, a regular or an order with something of it to keep also holds one object at number 200, listed in `HaggleSave.h`: the offer waiting, its reason by `DT_HaggleReasons` row name, the order's one random number, what the scale read, and what the regular remembers of the last bag. An order you offered less on holds one object at number 220: the size they asked for and, while they think about it, the size you offered, when they answer and the price. Once somebody was offered less, the section also holds those answers' own random stream. Where regulars order bigger bags, each regular with something of it to keep holds one object at number 260: the size they're on by its row name, their fair bags in a row, what the bud in their last bag was worth to them, whether their next text says they've gone up, and whether they've bought since payday | `UEconomyComponent` |
| Bills | 32 | none | Each bill by name (when it is next due, how late it is), and whether the run ended in eviction | `UEconomyComponent` |
| Regulars | 33 | none | What the regulars remember (version 3): each regular by `DT_Customers` row name, with their trust, their memories (by `DT_TrustEvents` row name, with when, how vivid and when last mentioned), what they last paid and got, what they owe, when a bad bag will make them sick and when they are well again, and whether a friend has sent them; and the regulars' own random stream. A memory the game no longer knows is dropped on load, not refused | `UEconomyComponent`, demo version 3 only: saved in the same action as 30 to 32, and not written before version 3 |
| Bank | 34 | the player's save id | The clean side of the money: the bank, each front by `DT_FrontTypes` row name with this week's and last week's books and what is still owed to its seller, the deposits, payments and spending police could look at, and when the books close next | The laundering code, stage 3 |
| Val, who buys the extra | 36 | none | Her next text and knock, whether she has texted, been told yes or is at the door and until when, what she took last time and on which day, and her own random stream. The open tin is not saved. Left out while she is switched off | Nothing yet: step 9 of [the cheap buyer](../../docs/proposals/cheap-buyer-and-offers.md#building-it-small-pull-requests-smallest-first) |
| Cash bricks | 35 | none | Which part of the jar's cash has a rubber band around it: each brick's cash and how neat it is. The cash itself is in Money, so both are written in one action. Left out with no bricks | The crafting component, demo version 3 |
| Heat | 40 (41 to 49 kept for heat) | the home's save id (`Home` in the demo) | The whole heat model: every mark with its event, heat and time, heat's random stream, the warnings already given, the highest level and the last hour's (by `DT_HeatLevels` row name), today's log, the case file, and when the announced inspection comes. A save from before it, or heat that is refused, gets `SaveSim::HeatWhenMissing` with the save's clock | The heat component, demo version 2 |
| Player | 50 | the player's save id (`Player1` in a solo run) | The player's skills (demo version 4): each skill by `DT_Skills` row name with its practice, the lessons taken and the last day it was practiced, and today's repeat counts by `DT_SkillXp` row name. May be left out while skills are switched off. From version 2 also the recipes they learned from the room and from people, by `DT_Recipes` and `DT_RecipeLearning` row name, with when; somebody who learned none adds nothing. And how rattled they are ([Nerve](README.md#how-nerve-works-in-short)): what lasts, the fresh jolt and its minute. A calm player adds nothing. From version 4 also their recipe notebook, by `DT_Recipes` row name: how often they made each recipe, their best and their usual; an empty one adds nothing | The skills code, demo version 4, and the crafting component, version 2 |
| Case file | 60 | the player's save id (`Deputy2C` and `Deputy1B` in the deputy test) | The whole case against one player: every piece of evidence with its links, how police got it and its chain of custody; the warrant, the last ruling and the rulings its searches were made on; what police know is theirs; and the case's random stream | The case code, stage 2 |
| Crew | 61 | none | Everyone on the crew by `DT_CrewHires` row name: shifts, wages, what they're owed, loyalty, what they know and who they've met, and each one's own random stream; and how many can work at each place unnoticed | The crew code, update 2 |
| Road | 62 | none | The cars and bikes by `DT_Vehicles` row name, with the distance each part will break at; who is waiting at their door; each player's run and traffic stop; and the road's random stream | The road code, stage 3 |
| Arrest | 63 | the player's save id | Where one player is after an arrest: the docket with its bail, answers, guess and work done, by the `Data/Custody` row names; the rules they live under and their strikes; the sentence and what is left of a fine; the record and the photo; and the random stream, so a reload can't re-roll a verdict or a deputy | The after-the-arrest code, stage 2 |
| Rivals | 64 | none | The first rival crew: 14 days of sales on each block by `DT_Blocks` row name, with who its customers buy from; what each named regular has seen of you lately and who left, by `DT_Customers` row name; your reliability, grudge and respect; the step they're on, the deal, the crew's cash; a move they've shown a sign for and when it lands; and two random streams, the crew's and yours | The rival code, stage 3 |
| Places | 65 | none | Every place rented or owned by `DT_Properties` row name: what is fitted in it, what is owed and since when, the date on a letter, and the loan; the ones that were lost and when they can be had again; where home is; and the clean pay a bank would look at | The property code, stage 3 |
| Fronts | 66 | the player's save id | Each front the player runs, beside its books in **Bank**: how well it's kept and how many people want to come, who is using a machine, what is broken, this week's page, the soap, the finds already seen and the ones in the player's pocket, what Lorna thinks of last week, what is waiting for the investigator and when he comes, the day the player is locked up until (`AwayUntilDay`, field 4), and two random streams, the world's and yours, so a reload never takes back a letter | The front code, stage 3 |
| Investigator | 67 | the player's save id | The financial investigator's file: the paper trail day by day, how far the money model's records have been read, where the inquiry stands, the letter that is out and what was done about it | The money case, stage 3 |
| Away | 68 | none | One crew's time away from an always-on server: how many are on, when the last one left and on which in-game day, when the server was last up, the hours of this absence already run and the part hours kept for the next, how long the regulars have gone unserved, a vacation and when the next can be declared, whether police have already raided the empty home, each warrant waiting for somebody (whose case file, what kind, when it was signed, and how long its target has been on since), and the report of what happened, until it's read | While you're away, Update 4. Written only where the away rules are on |
| Deputy's hour | 70 | none | The one-hour deputy test: the shift and what's left of it, what was done with each lead by `DT_DeputyLeads` row name, what 2C has noticed, where things are hidden by `DT_DeputyHides` row name, what a search has found so far, and the random stream, so a reload can't re-roll a search. Its two case files are sections 60 with the keys `Deputy2C` and `Deputy1B`, always written in the same action (`DeputyChanges`) | The deputy test, after stage 2 |
| Story | 80 | none | The scripted scenes: which have started, where each unfinished one is and whether it waits for an answer, the flags their lines have set, and which `Personal` lines of `DT_Barks` regulars have told you, and on what day the last one. All by row name | The story, when its component is built |

The code for each section is in `Source/FeloniousSim/Public/Saving/SaveSections.h`, except these, which have files of their own: the day (`DaySaveSections.h`), the phone (`PhoneSaveSections.h`), heat (`HeatSaveSections.h`), the product, supplies, bags and scale (`ProductSaveSections.h`), the gear and the stash (`GearSaveSections.h`), the pre-rolls (`PreRollSaveSections.h`), Val who buys the extra (`BulkBuyerSaveSections.h`), the money side (`EconomySaveSections.h`), the regulars (`RegularsSave.h`), the cross book (`CrossBookSave.h`), the grow room and what is wrong with a plant (`GrowRoomSaveSections.h`), the bank (`BankSaveSections.h`), the cash bricks (`BrickSaveSections.h`), the player's skills (`PlayerSaveSections.h`), the case file (`CaseSaveSections.h`), the crew (`CrewSaveSections.h`), what comes after an arrest (`CustodySaveSections.h`), the road (`RoadSaveSections.h`), places around town (`PropertySaveSections.h`), running a front (`FrontSaveSections.h`), the lamps (`LampSaveSections.h`), the financial investigator (`InvestigatorSaveSections.h`), a crew's time away (`AwaySaveSections.h`), the deputy's hour (`DeputySaveSections.h`) and the story (`StorySaveSections.h`). Reserved sections are kept untouched by this code until their own read and write code is added.

One section keeps real time. **Away** (68) counts real seconds on the server's own clock, never a player's, because its rules are about how long people are really gone. The time the server itself was down is taken out when it loads.

## Time in the save

Every system saves time the same way: **in-game minutes as a 64-bit whole number, where minute 0 is midnight at the start of day 1.** A new run starts at minute `WakeUpHour × 60` (420 today, 7 a.m.). So:

- day = 1 + minutes ÷ 1440
- hour of day = (minutes ÷ 60) mod 24
- minute of hour = minutes mod 60

Counting from midnight, not from the wake-up hour, keeps old saves correct if `WakeUpHour` is retuned. `FClockSave` in `SaveSections.h` does this arithmetic.

**The clock's promise to every system** (for whoever builds the clock in week 4): when time jumps, such as sleeping 8 hours, the clock runs every skipped in-game hour in order, and each system ticks once per hour. The plant already works this way (`AdvanceGameHours(8)` runs 8 separate hours), and heat expects it too.

**An hour is one save action.** The clock puts an `FSaveActionScope` around each hour it rings, its own section included. Then an hour is saved whole or not at all, and with 200 pots it is one write to the disk instead of 200, which would freeze the game for a moment every hour. A night's sleep is 8 actions, one per hour.

**On the hour, heat goes first.** Heat uses its own clock to decide whether a knock came at night, so that clock has to be in the same hour as the knock. For every full hour, a skipped one included, the clock goes in this order:

1. Selling, up to the last minute before the hour (9:59 p.m.).
2. Every system that ticks once per hour, heat among them (10 p.m.).
3. Selling, from the hour on.

So a knock at exactly 10 p.m. is a night visit and one at 9:59 isn't, whether the hours go by one minute at a time or eight at once. A test plays both ways (`Tests/HeatModelTests.cpp`), and `Tests/WholeGameTests.cpp` runs every system in this order.

## Rules for every section

1. Save state, never tuning numbers.
2. Refer to data table rows by name ("ShortNotice"), never by their position in the table.
3. Money is whole cents in a 64-bit integer. Time is in-game minutes as above.
4. A random stream's state is saved with its system, so loading can't re-roll an outcome.
5. Field numbers and section numbers are written into save files. Never change or reuse one. A field that is no longer needed keeps its number, marked as retired.
6. Raise a section's version only when the meaning of a field changes, and add a step to its read function that upgrades the older version.
7. When one action changes two sections, save them as one action (`FSaveStore::Apply` in plain C++, `FSaveActionScope` in Unreal). The same goes for many sections changing at once, such as every pot on the hour: one action is one write. A section written twice in an action is saved once, as it was last.

## Adding something to the save

Ask Claude, for example: *"save whether the pot has soil."* The steps it follows:

1. Pick the section number from the table above. A new section's number, and the number of a new value on something that is already saved, come from [the save plan](../../docs/proposals/save-plan.md#reserved-numbers), which keeps numbers for each feature so that two jobs can't take the same one. Add a new section to the table.
2. In `SaveSections.h` and `.cpp` (or files of its own for a big system, like `GearSaveSections.h`), add a struct for what is saved, a version constant, a write function and a read function, with one field number per value. New sections use `Private/Saving/FieldList.h`: one list of fields per struct, which both writes it and reads and checks it, so the two can't disagree. `BankSaveSections.cpp` is a good one to copy. Every number is checked to make sense (no "not a number" values, no positions outside an array, nothing so big that the next hour or sale overflows it), and a section without the values every save has is refused, so bytes that belong to something else never load as a fresh start.
3. Add the version to `CurrentVersionOf` so a newer save is refused.
4. Give a new system a file of its own in [`Tests/SaveSystems/`](Tests/SaveSystems/README.md): the lists of its structs, an example and a script. The tests find it, and from then on change every single value and check that it comes back. (Something added to a system that is already on the shared lists goes beside it, in `Tests/SaveCoverageLists.h` and `Tests/SaveSamples.h`.) Then run `SAVE_RANGES=add bash Tools/test-sim.sh` once, which works out the lowest and highest each new number may be and writes them to `Tests/Fixtures/SaveRanges/`, a file for each example. Read the new lines: is that really the most it can be?
5. Add a test that plays the system twice, once with the game closed and opened again all along, and checks that both end the same (`DiffersAfterReloads` in `Tests/SaveCoverage.h`; `Tests/CrewSaveTests.cpp` shows how). Then run the [save stress test](../../Tools/stress-saves/README.md), so damaged copies of it are tried too. It finds a system's own file by itself.
6. In the Unreal component, write the section whenever the state changes and read it in `BeginPlay`, like the pot does. **Write nothing before you've read:** things in a level start in no fixed order, so another one can call yours before its `BeginPlay` has run, and an early write would put an empty section over the saved one. The pot does this with `bSaveRead`. **Take the run's number before you read, and give it back when you write:** call **Get Run Number** at the top of the function that reads the save, keep it in the component, and pass it as the last argument of `WriteSection`. After **Delete Save** the number is one higher, so whatever was already playing is refused and what begins play afterwards is not. The three components keep it in `SaveRun`.

A new value in a section version one already writes is left out for as long as it is what a save without it reads as: a clean bag, a day nobody got sick. So an older save is read and written again byte for byte the same, and `Tests/SaveFixtureTests.cpp` checks that with a real version one week. A value play records from now on, such as what a harvest remembers, is written once there is something to say.

## Nothing may be missing from the save

Four checks make sure a new system can't be built and its saving forgotten:

- **`Tools/check-saves.py`** (part of `Tools/check-repo.sh`, so it runs on every push) reads the simulation's code and finds every group of values in it. Each has to be on one of two lists in `Tests/SaveCoverageLists.h` (or the system's own file in `Tests/SaveSystems/`): *saved*, with every value it holds, or *not saved*, with the reason that loses nothing (it comes from the tables, or it is worked out again, or it is handed over at once). A new one on neither list stops the check, and so does a new value in one that isn't saved, since that may be the first thing in it worth remembering. The message says what to do. What the Unreal components hold is listed there too, at the end: the values they put in the save, and the ones they can forget.
- **The save coverage test** (`Tests/SaveCoverageTests.cpp`) takes an example of everything on the saved list, changes one value at a time, saves, loads, and checks that the change is still there. A value the save forgets is named in the message.
- **The save ranges test** (`Tests/SaveRangesTests.cpp`) saves every number at the lowest and the highest it may be, from the lists in [`Tests/Fixtures/SaveRanges/`](Tests/Fixtures/SaveRanges/README.md), and checks that it comes back exactly. So a jar with more cash than a small number type can hold is found, and so is a load that refuses a loyal worker. A range on the list may grow and never shrink, because somebody's save may be at the end of it. The same test then renames everything in the save that has a name, one at a time, and checks that the rest still loads.
- **The whole-game test** (`Tests/WholeGameTests.cpp`) plays demo versions 2 to 5 with every system on, once in one go and once quitting and loading a whole save file along the way, and both have to end the same. So what one system hands to another is tried too, such as a bag that moves from the scale to the stash. A new system gets its section in that test's `Save()` and `Load()`.

What they can't see: a value kept in a Blueprint, and whether a component really calls the save when it changes. The tests in [Test it in the editor](#test-it-in-the-editor) are for those.

If something really shouldn't be saved, say why with `LEFT_OUT` in the lists. There is one today: a growing plant's strain numbers, which come from `DT_PlantStrains` when the game loads.

## Saves must never break

**The file layout keeps two promises,** so an older game can tell a save from a newer one apart from a damaged one: every file starts with the same 8 bytes (`FASV`, the format version, the kind of file), and every snapshot ends in a checksum (CRC-32) of everything before it. Whenever `FileFormatVersion` goes up, both stay. A save that says it is newer and has the right checksum is refused and left alone. With a wrong checksum it is damaged, and the backup is tried, unless the journal says it is newer too: then the backup is only what this game last saved before the newer one took over, and everything is left alone.

`FileFormatVersion` is 2 now. In layout 2 the journal starts with the mark of its own snapshot (a CRC-32 of what that snapshot holds) and a checksum of that mark. Layout 1 had neither. A save in layout 1 still loads, with every change in its journal, and is kept in layout 2 from that start on. A game from before layout 2 says the save is newer and leaves it alone. One exception, on two PCs with different versions of the game and a sync that stopped halfway: beside an old `Run.fasave`, it takes a new journal that arrived first for a damaged one and keeps a copy of it.

The folders in `Tests/Fixtures/` hold saves made by the first version of each part, written as text (hex), and tests load them on every push:

| Folder | What it holds |
| --- | --- |
| `SaveVersion1` | A pot and a tray, with a journal |
| `SaveVersion2` | The same pot and tray in the second file layout, whose journal starts with the mark of its snapshot |
| `HeatVersion1` | The heat section |
| `ProductVersion1` | The product, supplies, bags and scale |
| `PlayerVersion1` | A player's skills |
| `GrowRoomVersion1` | A sick plant in a dirty closet |
| `WeekVersion1` | A real save from the middle of a played week of version one, with every section version one wrote then |
| `PhoneVersion1` | The phone's texts, read and unread, and the orders they are about |
| `LaterVersion1` | Every system that came after: a plant with genes, a scale that drifted, learned recipes, gear, the stash, cash bricks, the bank, the case file, the crew and the road |
| `LaterSystemsVersion1` | Pre-rolls, what the regulars remember, an arrest, the rival crew, the places rented and owned, the shops behind the fronts, the investigator's file and the deputy's hour |
| `AwayVersion1` | A crew's time away from an always-on server: a vacation, part hours, two waiting warrants and an unread report |
| `CrossBookVersion1` | The cross book, a pot whose plant is a cross that pollen reached, and a tray of a cross |
| `BulkBuyerVersion1` | Val, who buys the extra bud, at the door |
| `LampsVersion1` | Two lamps at different heights, one of them off, and the two pots under them |

All but the played week are checked value by value. Every folder with a `Run.fasave.hex` is also found by itself, read and written again, and has to come out **byte for byte the same**: a later system may add a section, or a field that is left out while it holds nothing, but it can't change what an older save holds. So a new frozen save needs no line in that test. The one exception is six sections of `LaterVersion1`, which are written differently since it was made; `Tests/SaveFixtureTests.cpp` names them and says why.

**Never edit or regenerate these files.** When a section's version goes up, add a new fixture folder beside them, and keep every old one loading.

To freeze a new one, write a function that gives its sections from the real writers, in the system's own test file (not in a file other jobs also add to), call `MakeFrozenSave` (`Tests/SaveFixtureMaker.h`) from the test that loads it, and `MakeFrozenValues` with every value it loads with, as the test for `LaterSystemsVersion1` does, and run `SAVE_FIXTURE=add bash Tools/test-sim.sh` once. `Tools/check-saves.py` fails while a kind of section is in no frozen save. It writes only a file that isn't there yet, so it can never write over a frozen save.

## Heat in the save (demo version 2)

Heat is saved whole, so a reload gives back the same heat, the same list of what gave the player away, and the same patrols and knocks: heat's random stream is in the save, so quitting before a bad morning and loading again can't re-roll it.

What happens when the data tables change after a save was made:

- **A balance change to `DT_HeatEvents`** (more heat per sale, a slower fade) reaches old saves: the marks only remember how much heat they added and when, and fade by today's numbers.
- **New or reordered rows in `DT_HeatLevels`** keep old saves right, because the warnings already given, the highest level and the last hour's are saved by row name. A level row that is removed is forgotten: its once-only warning can come again, and the next hour's report goes by the heat there is.
- **An event the game no longer has** (an `EHeatEvent` taken out of the code) is left out when loading: its marks and its lines in the case file go, and everything else loads.

How the heat component will use it (written ahead for demo version 2; nothing calls it yet):

1. Load the heat tables with `BuildHeatData(..., &LevelNames)`, which also gives the level row names the save needs.
2. In `BeginPlay`, on the server only: `FindSection(SaveSim::Section::Heat, TEXT("Home"))`. If there is one, `SaveSim::ReadHeat` it; if not, or it is refused, start with `SaveSim::HeatWhenMissing` and the clock the save holds, never the two-argument `HeatSim::NewHeat`, which is heat on day 1 for a run that is just starting.
3. After every `AdvanceGameHour`, `Record...` and `Resolve...` call, `WriteSection` with `SaveSim::WriteHeat`.
4. A sale changes the cash jar and the heat at once: wrap the sale in one `FSaveActionScope` so they are saved as one action.

## Bags and the product in the save (features 9 and 10)

How the bagging code will use it (written ahead for build weeks 10 to 12; nothing calls it yet):

1. Every grab on the scale changes the pan and the scale's random stream: write the **Scale** section after each one. The buds on the pan still belong to their jar, so the jar's section doesn't change until the bag is sealed.
2. Sealing a bag changes three sections at once: the jar loses the grams, the pan empties, and the shelf gains a bag. Wrap the seal in one `FSaveActionScope`, so after a crash the buds are either still in the jar or in the bag, never lost and never in both. A test crashes the seal at every byte to check this.
3. Using a baggie lowers the count in **Supplies**; planting a seed does the same for seeds. Put each in the same save action as what used it. Write every strain on the list, also one with 0 seeds left: being on it is how `DaySim::TakeSecondPacket` knows that the second packet has come. Write **Supplies** as soon as that says true.
4. A sale hands a bag over and puts cash in the jar: the bag leaves the shelf's **Bags** section in the same save action as the economy's change.
5. When the player names the product (feature 10), write the **Product** section. Order texts read the name from there after a reload.
6. On load, read each bag's smell cut again from its packaging row in `DT_Equipment`, so a balance change to the packaging reaches bags already sealed.
7. From demo version 4 the first bag of a day wears the scale, and calibrating sets it right ([scales that drift](../../Data/README.md#scales-that-drift-demo-version-4)). Both change `FScaleSave::Gear`, so write the **Scale** section after each. Any other piece of gear can be saved the same way, with `WriteGear` and `ReadGear` inside its own section.

## Skills in the save (demo version 4)

Each player's skills are saved whole, under that player's save id, so a reload gives back the same levels and the same practice for the next chore. Today's repeat counts are in the save too: quitting and loading again can't make the fortieth watering of the day count like the first.

What happens when the data tables change after a save was made:

- **A balance change to `DT_SkillRules`** (a steeper curve, a higher self-taught cap) reaches old saves: the save holds practice, not levels, and levels come from today's curve.
- **New or reordered rows in `DT_SkillXp`** keep today's counts right, because each count is saved by its row name. A row that is removed loses only today's count: that chore counts from full again until the day ends.
- **A skill the game no longer has** is left out when loading, and everything else loads.

How the skills code will use it (written ahead for demo version 4; nothing calls it yet):

1. On the server only, when a player joins: `FindSection(SaveSim::Section::Player, <their save id>)`. In a solo run the id is `Player1`. If there is a section, `SaveSim::ReadPlayer` it with the skill tables; if not, or it is refused, start the player with untouched skills (`SkillSim::FSkills()`).
2. Practice comes from work that is saved anyway, so write the player's section with `SaveSim::WritePlayer` in the same `FSaveActionScope` as the work: a sale saves the cash, the bag and the Charm it gave as one action.
3. While skills are switched off (every demo version before 4) nothing changes them, so the section can be left out. A save that already holds one keeps it exactly as it is.
4. In co-op each player has their own section inside the host's run, keyed by their own save id. Skills never leave that run.

## The grow room in the save (demo version 4)

What is wrong with a plant is saved inside that plant's own section, and the closet has a section of its own. A plant with nothing to save there (every plant before version 4) is written byte for byte as before.

- **A balance change** to the three grow tables reaches old saves: only how bad things are is saved, never how fast mites breed or what a trap catches.
- **A problem the game no longer has** is left out when loading, and everything else loads.
- **The player isn't told twice.** Whether a problem has been seen is saved, so a reload doesn't send `Grow.Trouble.` again.

How the grow room will use it (written ahead; nothing calls it yet):

1. On the server only: `FindSection(SaveSim::Section::GrowRoom, TEXT("Closet"))`. If there is one, `SaveSim::ReadGrowRoom` it; if not, or it is refused, start with `PlantSim::NewGrowRoom`.
2. After every `AdvanceGrowRoom` and every remedy, write the room and its plants in one `FSaveActionScope`, so mites can't be on the plant and gone from the room after a crash.
3. A remedy that uses up an item changes **Supplies** too: put it in the same save action.

## Drying and jars in the save (the grower's cut)

How a harvest hangs and how its jar sweats are saved with its buds, as fields 32 to 38 of the batch in the **Batch** section. Each is written only while it differs from its plain value. So a save from before them loads as a batch hung on the line with a dry, closed jar, and version one's save stays the same to the byte.

| Field | What it holds | Plain value, left out |
| --- | --- | --- |
| 32 `OnRail` | It hangs on the rail by the lamp, not on the line | On the line |
| 33 `Touching` | The share of its branches that touch | 0 |
| 34 `Thickness` | How much longer its buds take to dry than a usual harvest's | 1 |
| 35 `Sweat` | The sweat on the surface of jarred buds | 0 |
| 36 `SweatInside` | The damp still to come out from inside | 0 |
| 37 `LidOff` | The jar's lid is off | Lid on |
| 38 `Aired` | The lid has been lifted since the jar was filled | Not yet |

- **One is worked out once and then kept.** `Thickness` comes from `UsualHarvestGrams` and `FatBudDrying` when the plant is cut. A change to those numbers reaches only what is cut after it. A branch on the rail dries at whatever `RailDryingSpeed` says now.
- **A number outside its sensible range is refused as damaged:** `Touching` 0 to 1, and `Thickness`, `Sweat` and `SweatInside` 0 to 1,000.
- **Nothing in Unreal hangs a branch or lifts a lid yet.** These are written ahead, like the rules.

## Later systems in the save

Written ahead, like the systems themselves; nothing in Unreal calls them yet. Each is saved whole, so closing the game never re-rolls a judge, a broken tail light or somebody's loyalty. Until its release, the game leaves a system's section out, and a missing section means nothing has happened there yet.

**When a system is built in Unreal,** write its section after every call that changes it, in the same `FSaveActionScope` as anything else that call changed. Some of them always change something else too:

- **"Bring it", arriving at their door and calling it off** (`RoadSales.h`) change **Orders**, **Regulars** and **Road** together. After loading, call `RoadSim::AfterLoading` once, when all of them are in.
- **Repairing or building gear** uses parts, so **Gear** is saved with **Supplies**.
- **Putting a bag in the stash or taking one out** moves it to or from the shelf, and cash to or from the jar: **Stash** with **Bags** or **Money**. A crash can then never leave a bag in both places.
- **Banding cash, opening bricks to pay, or moving a brick** changes which part of the jar is banded: **Cash bricks** with **Money**, and with **Stash** or **Supplies** (the rubber band). After loading, call `CashSim::OpenToPay` once with the jar's cash.
- **Rolling pre-rolls** uses up buds and papers: **Pre-rolls** with **Batch** and **Supplies**. **Selling some at the door** is **Pre-rolls** with **Money** and **Orders**, and **Regulars** too, since a moldy one can make somebody sick.
- **A deposit** takes cash out of the jar: **Bank** with **Money**. What the bank or a seller reports goes straight into the **Case file**, in the same action.
- **Paying the crew** is **Crew** with **Money** or **Bank**, and what they're seen doing goes into **Heat** and the **Case file**.
- **Anything in a front** changes **Fronts** and its books in **Bank**, so the two are always saved together. Writing the page takes cash out of the jar too (**Money**), and a visit's end goes into the **Case file**.
- **Handing over an order at a door** is **Road** with **Orders**, **Money** and **Bags**.
- **Anything after an arrest** is **Arrest** with the **Case file**, because the rulings change both, and with whatever it paid from or took from: **Money**, **Bags**, **Stash**, **Bank**, **Regulars**, **Bills** and **Crew**. A crash can then never take the bail and leave the player in the cell.
- **A sale, a visit or a morning beside a rival crew** changes **Rivals**, and a regular who leaves or comes back changes **Regulars** with it. A word with the landlord changes **Heat** too. After loading, call `RivalSim::MatchRegulars` once, with a new crew if the save has none, so nobody stays away for a crew that isn't there. Then call `RivalSim::AfterLoading`, so what the crew had planned doesn't land in the first ten minutes.

**When the data tables change after a save was made:**

- Prices, chances, laws and wear all come from today's tables, so a balance change reaches old saves. When a front's books close (`BooksDay`, `BooksHour`) is the one exception: a run keeps the day and hour it started with.
- **A strain's new numbers** reach every plant without genes of its own, and every new seed. A plant that is already growing from its own seed keeps its genes, as a real one would. After loading a pot, call `PlantSim::RestoreLine` with its strain, which puts back what isn't in its genes.
- **A row that is taken out of a table:** a crew member, a car, a block the rival crew sells on or an order from a customer is left out, and everyone else keeps their number. A front keeps its place in the list, closed for good, because the case file knows fronts by their place. After an arrest, a call, a way out or a sentence that is gone from its table is forgotten, but its days were saved with it and still run out, so nobody is left inside.

**In co-op,** the crew, the road, the rivals, the gear and the stash belong to the host's run, and everyone shares them. The bank, the case file and the arrest are one per player, by save id. The road and the crew know players by their place at the table (0 to 3), so give each player the same place back when the run loads.

**When files from two copies get mixed anyway** (a kept copy pasted over the folder instead of replacing it, one file copied alone, a sync program that moves one file at a time), the save that loads is a moment the run really had, and the Output Log says which newer changes were passed over:

- A good `Run.fasave` wins over a `Run.fasave.backup` that is newer than it. The game never leaves those two that way round, so the backup belongs to another copy. It is kept as `Run.fasave.other`. If that other copy was the one wanted after all: close the game, move every other file out of the folder, and rename `Run.fasave.other` to `Run.fasave`. It holds that copy as it was one tidy-up before its last.
- A journal that goes on from a later moment than `Run.fasave` isn't used, and a copy of it is kept as `Run.fajournal.damaged`.
- A journal from another copy of the run isn't used either, even when its change numbers happen to follow on from `Run.fasave`: the mark it starts with is another snapshot's. If it holds changes newer than `Run.fasave`, the log says so and a copy of it is kept the same way. If it is empty or older, nothing in the folder tells that anything is missing, so the log is silent: the same happens, with nothing lost, after a crash in the middle of a tidy-up. The mark is only at the start, so one thing is beyond it: a tool that rewrites a journal in place and stops partway leaves one file made of two copies. A journal from before there was a mark (file layout 1) is only used beside a snapshot from before it.
- When the mark itself is damaged, nobody can say whose journal it is. Its changes are used, because each has a checksum of its own and one bad byte shouldn't cost an evening, and the log says it couldn't be checked.
- A file that claims a change number above the highest the game may use was made by hand, and counts as damaged. One that stops exactly at the highest loads, and every change after it is refused out loud (`Save_Damaged`, and **Can Save** turns false), never lost in silence. The game itself never gets near: a change every second for a hundred billion years.

**Saved, but nothing shows it again yet** (found by reading the components and the build guides, for whoever builds weeks 14 to 22):

- **A customer at the door.** The order comes back as *at the door*, with the door answered or not, the offer and the counter-offer. The knock isn't sent again after loading, so the figure in the hallway follows the Economy component's **Get Visitors At Door**, as [build week 15](../../docs/guides/build-weeks/weeks-14-18.md#weeks-15-and-16-three-regulars-at-the-door) builds it.
- **The phone.** Its texts, read marks and endings are section 4. Save it in the same action as the change it came from: with **Money** and **Orders** for an order's event, and with **Day** when a thread is read. The Economy component keeps its save action open while it sends its events, so a phone that writes the section while handling one is saved with it. Keep the log in memory and write it whole: while a save action is open, `FindSection` still gives what was saved before it, so reading the section back for every event would lose the first of two. After loading, once Economy's **Get View** is **Ready**, call `PhoneSim::MatchOrders` once, so every open order can be answered and a customer who is gone from the tables takes theirs along. A save without the section gets `SaveSim::PhoneWhenMissing`: its open orders, and none of the older texts.

**Not in the save, because nothing holds it yet:** seeds from the player's own plants (the bag of seeds in **Supplies** counts shop seeds by row), trim and other waste left lying in the room (demo version 2: a craft says how much it left, by `DT_CraftItems` row, and nothing keeps it yet), and the dice of a police search of the stash, which belong to that visit. Whoever builds one of these gives it a place in the save in the same change, and `Tools/check-saves.py` stops them if they forget.

## Switch it on in Unreal (build week 20)

These steps are written ahead of time and haven't been tried in the editor yet. Claude will help with any build errors.

1. The plugin is already on from build week 1. Run `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh` (the new files need both), then open the editor with `bash Tools/open-editor.sh`.
2. Open `BP_Plant`, select the **Plant Growth** component, and in the Details panel under **Plant → Save** tick **Save And Load**. Leave **Save Id** empty for the one pot.
3. Open the tray Blueprint that holds the harvested buds, select its **Product Batch** component, tick **Save And Load**, and set **Rules Table** to `DT_PlantRules`.
4. Select the **Economy** component (on the game state, or on `BP_EconomyTest` until there is one) and under **Economy → Save** tick **Save And Load**. Money, orders and bills are always saved together, so the jar and the customers can't fall out of step.
5. On the mattress's sleep action, after the day summary, call **Save Now** (right-click in the Event Graph, search for *Save Now*; it is on the Save Game Subsystem).

## Test it in the editor

1. Press **Play**. Water the plant and let a few in-game hours pass. Raise the lamp a few notches. Note the plant's stage, how it looks, and the lamp's height in `fa.Look`.
2. Press **Stop**, then **Play** again. The plant should be exactly as you left it, not a new seed, and the lamp where you raised it to. The Output Log shows `Save: loaded ... changes from the journal.`
3. Harvest into the tray, stop, and play again. The pot should be empty and the tray should hold the same weight.
4. With the economy's test clock on (see [the plugin README](README.md)), play until after Lenny's first sale, note the day and the jar, then stop and play again. The day and the jar should carry on from where you stopped instead of starting again at day 1 with $60, and an order waiting on the phone should still be there.
5. **Crash test:** while playing, kill the editor the hard way from another terminal with `pkill -9 UnrealEditor`. Open it again and press Play: at most the last in-game hour is lost.
6. **Two players:** set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Only the server window writes the save. Stop, play again with two players, and both windows show the restored plant.
7. **A client can't touch the save:** in a widget shown in both windows, print **Can Save** and **Get Problem Row** on Begin Play. The server window prints true; the client window prints false. Both print None, because nothing is wrong. Water the plant a few times as the server, stop, and play again: every pour is still there, whichever window closed last.
8. **Two copies at once:** set **Net Mode** to **Play Standalone** with 2 players. Both windows are servers, so the one that opened the save last keeps it, and the first one shows *Another copy of the game opened this save* when it next tries to save.
9. **The automatic tests:** `bash Tools/test-unreal.sh FeloniousActivity.Save` saves and loads a pot and a tray the same way, in `Saved/SaveGames/FeloniousTests`. While Unreal runs tests, the save system never touches the folder of the run you're playing. In the editor, a level whose name starts with `L_Test_` has no save at all, however it's started. See [Tests inside Unreal](../../docs/guides/tests-in-unreal.md).
10. **A fresh run:** stop, delete `Saved/SaveGames/Felonious`, and play: the pot starts from a seed and the jar from $60.
11. **Quit at an awkward moment.** With the test clock on, stop and play again at each of these, and check that the day goes on as if you never stopped: a text you haven't answered (it is still on the phone), a customer at the door before you open it and after (the order is still open and can be sold to or sent away), a counter-offer you haven't answered (the same offer is still waiting), half way through weighing a bag, the evening before rent and the morning of rent day (rent is taken once, not twice and not never). The plain C++ tests have tried each of these, and this checks what the screen shows. The week test quits 9,311 times over 15 weeks and prints what was going on: 182 times somebody was at the door (44 of them with a counter-offer waiting), 152 times a text was unanswered, 69 times an order was taken and its bag not weighed yet, 2,266 times a sealed bag was waiting for its buyer, and 1,415 times it was rent day. A bag is saved in one piece when it is sealed, so the week test can't stop half way through one; the buds on the pan are the bagging test's, which saves and loads after every tap (`Tests/ProductSaveTests.cpp`).
12. **Delete Save doesn't come back.** Play past the first sale, press `~` and type `fa.DeleteSave`. Wait ten seconds before anything opens the level again: the clock runs on, and each `fa.Look` shows a higher count of saves that were refused. Then press **Stop** and **▶ Play**: day 1, $60 and a seed. Stop and play once more: still the new run, and it saves again. `FeloniousActivity.Save.A deleted save is not brought back by what plays on` checks the pot the same way inside one game: the old pot grows on after the delete and none of its saves land, while a pot that begins play afterwards saves the new run.
13. **A copy pasted over the folder.** Close the editor. Copy `Saved/SaveGames/Felonious` to the desktop, play on for a day and sleep, close the editor, then paste the copy's files over the folder's (not replacing the folder). Play: the run is the copied one, and the Output Log says a file *was passed over*. The [guide](../../docs/guides/backups-and-recovery.md#your-games-save) still tells players to replace the whole folder.

## What hasn't been tested in Unreal yet

Everything Unreal-specific: building the subsystem, the file access through Unreal's file system, the tick boxes on the three components, and loading in a two-player game. The save code underneath is fully tested, including a crash at every byte of a play session, damaged bytes anywhere in the journal, a plant saved and reloaded every 5 hours that grows bit for bit like one that never was, heat saved and reloaded every hour for 24 days that brings the very same patrols, knocks and inspections, bagging saved after every tap that makes the very same bags, and a hundred days of practice saved and reloaded every hour that grows every skill bit for bit like practice that never was. The money side has its own tests too (`Tests/EconomySaveTests.cpp`), including a week of selling saved and reloaded every 5 hours that plays exactly like one that never was. On top of those, the week playthrough (`Tests/WeekPlaythroughTests.cpp`) saves every section above as a player plays a whole week, reloads it each night and checks the week ends exactly the same, skills included when they are switched on. It also plays 15 weeks in which the game is quit with no tidy-up before every answer the player gives: with a text unanswered, with somebody at the door, with a counter-offer waiting, with an order taken and its bag still to weigh, with a sealed bag waiting for its buyer, and every ten minutes of rent day and the day before. Each of those weeks must be the very same as the one never saved. (A bag half weighed is the bagging test above: the week test saves a bag in one piece, when it is sealed.) And the money side of the week saved by version one (`Tests/Fixtures/WeekVersion1`) is loaded into demo versions 1 to 5 and played three weeks further, reloaded every hour.
