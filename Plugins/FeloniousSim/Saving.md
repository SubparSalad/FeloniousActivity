# Saving and loading

The save keeps a run going between play sessions: the plant, the harvested buds, the clock, the product's name, the sealed bags, the seeds and baggies left, the cash jar and the regulars, and the heat around the home. It is written for the end-of-day save in build week 20 (feature 16 of the [one-room demo plan](../../docs/one-room-demo.md)): *after a day, a sleep and a quit, a fresh start shows the plant, jar, product, name and day exactly as you left them.*

**Status:** the save code is written and tested without Unreal (`bash Tools/test-sim.sh`). The Unreal parts (the save subsystem and the save tick boxes on the pot, the tray and the economy) haven't been built in Unreal yet. They stay switched off until week 20.

## How a save works, in plain words

- **One section per thing.** The save is a set of sections: one for the clock, one per pot, one per tray of buds, one for the cash jar, one for heat and so on ([the full list](#what-is-saved)). Each part of the game writes its own section whenever it changes: the pot every in-game hour, the jar on every sale.
- **Changes are saved as they happen.** Each change is added to the end of a journal file straight away, so a crash or a power cut loses seconds, not a day. When the player sleeps, everything is tidied into one fresh snapshot file and the journal starts empty again.
- **Labelled values.** Inside a section, every value has a field number, like a labelled box. Adding a new value later never breaks an old save: old saves just don't have that box, and the value starts at its default.
- **Checksums.** Every change and every snapshot carries a checksum. If the power goes out halfway through writing, the half-written change is noticed and dropped, and everything before it is kept. If the journal is damaged further back, everything before the damage is kept, the log says how many changes were lost, and the damaged journal is copied to `Run.fajournal.damaged` for a bug report.
- **All or nothing.** When one action changes two things, such as a harvest (the pot empties, the tray fills) or a sale (cash in, bag out), both changes go into the journal as one. After a crash either both are in the save or neither is, so a crash can never duplicate buds or cash.
- **Never overwrite what can't be read.** A save made by a newer version of the game, or one that is damaged with no good backup, is refused and left exactly as it is, with a message on screen. The same goes for a save file that is there but can't be opened just now, because a virus scan or a cloud-sync program has it, or the disk gave an error: it is never taken for "no save yet". Close the game and start it again.
- **Only the server, and only one copy, writes.** On a client (a guest in co-op, or the second window of the editor's two-player test) the save is never opened: **Save Now**, **Delete Save** and the rest return false or nothing there. If two copies of the game that are both servers open the same save (two **Play Standalone** windows, say), the one that opened it last keeps saving and the other stops, with a message on screen, so neither can write over the other.
- **Save state, not numbers.** Growth rates, prices and heat amounts are never saved. They come from the data tables when the game loads, so a balance change reaches old saves too.

## The files

The save lives in `Saved/SaveGames/Felonious/` inside the project while playing in the editor (a build for players uses `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious/`, and a test build for yourself keeps it [inside its own folder](../../docs/builds-and-releases.md#two-kinds-of-build)). Version one has one save:

| File | What it holds |
| --- | --- |
| `Run.fasave` | The snapshot: every section at the last tidy-up |
| `Run.fajournal` | Every change since then, one after another |
| `Run.fasave.backup` | The snapshot before that, in case the newest is damaged |
| `Run.fasave.next` | Only while a new snapshot is being written |
| `Run.fajournal.damaged` | Only after a damaged journal was found: a copy of it, to send with a bug report. The game never reads it, and **Delete Save** deletes it |
| `Run.faowner` | A number that says which copy of the game opened the save last. Not part of the save itself: **Delete Save** leaves it, and the next save takes it over |

To keep a copy of a run, or go back to one, follow [Backups and recovery](../../docs/guides/backups-and-recovery.md#your-games-save): always the whole folder, with the game closed. To start a fresh run while testing, close the game and delete the `Felonious` folder. The game itself calls **Delete Save** (for example on the eviction screen). If another program has one of the files open, **Delete Save** returns false and stops there, so the old run still loads at the next start and can be deleted again.

## What is saved

| Section | Number | Key | What | Written by |
| --- | --- | --- | --- | --- |
| Run info | 1 | none | The `DT_GameRules` row the run plays by, and the build that last saved | Save subsystem |
| Clock | 2 | none | In-game minutes since the run began (see below) | The clock, build week 4 |
| Plant | 10 | the pot's Save Id | The whole plant model, its strain and rules rows, and the lamp it was last told about. From version 4 also what is wrong with it, by `DT_GrowProblems` row name, the soil's pH and the leaf spray still on it | `UPlantGrowthComponent` |
| Batch | 11 | the tray's Save Id | The harvested buds, drying or curing, and their rules row | `UProductBatchComponent` |
| Grow room | 12 | the room's save id (`Closet` in the demo) | The closet's air, how much of each pest and mold is around, and the traps and helpful bugs still at work, by `DT_GrowProblems` row name | The grow room, demo version 4 only: not written before it |
| Product | 20 | the product's save id (`Product1` in version one) | The product's name, empty until the player names it, and the strain it is made from | Feature 10 |
| Supplies | 21 | none | Seeds left by `DT_Seeds` row, and supplies left by `DT_Equipment` row, such as empty baggies | The starter kit, then feature 9 |
| Bags | 22 | the container's save id | Every sealed bag in it, in order: its product, its packaging row, its true weight, what the scale showed, the order it was made for, light, heavy or exact, and its report card | Feature 9 |
| Scale | 23 | the scale's save id | The buds on the pan and the scale's random stream, so a reload can't re-roll the next pinch. From demo version 4 also how far it has drifted, so a reload can't undo that; a scale that reads true adds nothing | Feature 9 |
| Money | 30 | none | The cash jar, your price per gram, and today's and yesterday's money for the summary (from version 3 with the day's tips, credit given and paid back, and customers who got sick) | `UEconomyComponent` |
| Orders | 31 | none | Each regular by name (how much they want to buy, budget left, visits), the open orders, and the economy's random stream. From version 3 each open order also saves whether it is on credit, when its customer knocked, how safe the bag handed over was, and whether the waiting text went and the door was answered | `UEconomyComponent` |
| Bills | 32 | none | Each bill by name (when it is next due, how late it is), and whether the run ended in eviction | `UEconomyComponent` |
| Regulars | 33 | none | What the regulars remember (version 3): each regular by `DT_Customers` row name, with their trust, their memories (by `DT_TrustEvents` row name, with when, how vivid and when last mentioned), what they last paid and got, what they owe, when a bad bag will make them sick and when they are well again, and whether a friend has sent them; and the regulars' own random stream. A memory the game no longer knows is dropped on load, not refused | `UEconomyComponent`, demo version 3 only: saved in the same action as 30 to 32, and not written before version 3 |
| Heat | 40 (41 to 49 kept for heat) | the home's save id (`Home` in the demo) | The whole heat model: every mark with its event, heat and time, heat's random stream, the warnings already given and the highest level (by `DT_HeatLevels` row name), today's log, the case file, and when the announced inspection comes | The heat component, demo version 2 |
| Player | 50 | the player's save id (`Player1` in a solo run) | The player's skills (demo version 4): each skill by `DT_Skills` row name with its practice, the lessons taken and the last day it was practiced, and today's repeat counts by `DT_SkillXp` row name. May be left out while skills are switched off | The skills code, demo version 4 |

The code for each section is in `Source/FeloniousSim/Public/Saving/SaveSections.h`, except heat (`HeatSaveSections.h`), the product, supplies, bags and scale (`ProductSaveSections.h`), the money side (`EconomySaveSections.h`), the regulars (`RegularsSave.h`), the grow room and what is wrong with a plant (`GrowRoomSaveSections.h`) and the player's skills (`PlayerSaveSections.h`), which have files of their own. Reserved sections are kept untouched by this code until their own read and write code is added.

## Time in the save

Every system saves time the same way: **in-game minutes as a 64-bit whole number, where minute 0 is midnight at the start of day 1.** A new run starts at minute `WakeUpHour × 60` (420 today, 7 a.m.). So:

- day = 1 + minutes ÷ 1440
- hour of day = (minutes ÷ 60) mod 24
- minute of hour = minutes mod 60

Counting from midnight, not from the wake-up hour, keeps old saves correct if `WakeUpHour` is retuned. `FClockSave` in `SaveSections.h` does this arithmetic.

**The clock's promise to every system** (for whoever builds the clock in week 4): when time jumps, such as sleeping 8 hours, the clock runs every skipped in-game hour in order, and each system ticks once per hour. The plant already works this way (`AdvanceGameHours(8)` runs 8 separate hours), and heat expects it too.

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
7. When one action changes two sections, save them as one action (`FSaveStore::Apply` in plain C++, `FSaveActionScope` in Unreal).

## Adding something to the save

Ask Claude, for example: *"save the phone's texts."* The steps it follows:

1. Pick the section number from the table above (or the next free one, and add it to the table).
2. In `SaveSections.h` and `.cpp` (or files of its own for a big system, like `HeatSaveSections.h`), add a struct for what is saved, a version constant, a write function and a read function, with one field number per value. The read function checks that every number makes sense (no "not a number" values, no positions outside an array) and refuses the section otherwise. It also uses the limits in `Private/Saving/SaveLimits.h`, so no time, amount or count is so big that the next hour or sale overflows it, and refuses a section without the values every save has, so bytes that belong to something else never load as a fresh start.
3. Add the version to `CurrentVersionOf` so a newer save is refused.
4. Add a test that saves every field with a different value and reads it back, in `Tests/SaveTests.cpp` or a test file of its own. `Tests/SaveTestStorage.h` has files in memory that can lose power mid-write, a bit-for-bit compare and the fixture reader. Then add the section to the [save stress test](../../Tools/stress-saves/README.md) and run it, so damaged copies of it are tried too.
5. In the Unreal component, write the section whenever the state changes and read it in `BeginPlay`, like the pot does. **Write nothing before you've read:** things in a level start in no fixed order, so another one can call yours before its `BeginPlay` has run, and an early write would put an empty section over the saved one. The pot does this with `bSaveRead`.

If a plant or batch field is added to the plant model, the build stops with a message that says exactly where to add it to the save. That keeps every field saved.

## Saves must never break

**The file layout keeps two promises,** so an older game can tell a save from a newer one apart from a damaged one: every file starts with the same 8 bytes (`FASV`, the format version, the kind of file), and every snapshot ends in a checksum (CRC-32) of everything before it. If `FileFormatVersion` ever goes up, both stay. A save that says it is newer and has the right checksum is refused and left alone; with a wrong checksum it is damaged, and the backup is tried.

`Tests/Fixtures/SaveVersion1/` holds a save made by the first version of this code, `Tests/Fixtures/HeatVersion1/` one made by the first version of the heat section, `Tests/Fixtures/ProductVersion1/` one with the product, supplies, bags and scale, `Tests/Fixtures/PlayerVersion1/` one with a player's skills, and `Tests/Fixtures/GrowRoomVersion1/` one with a sick plant in a dirty closet, written as text (hex). A test loads it on every push and checks its exact values. **Never edit or regenerate these files.** When a section's version goes up, add a new fixture folder beside them, and keep every old one loading.

## Heat in the save (demo version 2)

Heat is saved whole, so a reload gives back the same heat, the same list of what gave the player away, and the same patrols and knocks: heat's random stream is in the save, so quitting before a bad morning and loading again can't re-roll it.

What happens when the data tables change after a save was made:

- **A balance change to `DT_HeatEvents`** (more heat per sale, a slower fade) reaches old saves: the marks only remember how much heat they added and when, and fade by today's numbers.
- **New or reordered rows in `DT_HeatLevels`** keep old saves right, because the warnings already given and the highest level are saved by row name. A level row that is removed is forgotten: its once-only warning can come again.
- **An event the game no longer has** (an `EHeatEvent` taken out of the code) is left out when loading: its marks and its lines in the case file go, and everything else loads.

How the heat component will use it (written ahead for demo version 2; nothing calls it yet):

1. Load the heat tables with `BuildHeatData(..., &LevelNames)`, which also gives the level row names the save needs.
2. In `BeginPlay`, on the server only: `FindSection(SaveSim::Section::Heat, TEXT("Home"))`. If there is one, `SaveSim::ReadHeat` it; if not, or it is refused, start with `HeatSim::NewHeat`.
3. After every `AdvanceGameHour`, `Record...` and `Resolve...` call, `WriteSection` with `SaveSim::WriteHeat`.
4. A sale changes the cash jar and the heat at once: wrap the sale in one `FSaveActionScope` so they are saved as one action.

## Bags and the product in the save (features 9 and 10)

How the bagging code will use it (written ahead for build weeks 10 to 12; nothing calls it yet):

1. Every grab on the scale changes the pan and the scale's random stream: write the **Scale** section after each one. The buds on the pan still belong to their jar, so the jar's section doesn't change until the bag is sealed.
2. Sealing a bag changes three sections at once: the jar loses the grams, the pan empties, and the shelf gains a bag. Wrap the seal in one `FSaveActionScope`, so after a crash the buds are either still in the jar or in the bag, never lost and never in both. A test crashes the seal at every byte to check this.
3. Using a baggie lowers the count in **Supplies**; planting a seed does the same for seeds. Put each in the same save action as what used it.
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

## Switch it on in Unreal (build week 20)

These steps are written ahead of time and haven't been tried in the editor yet. Claude will help with any build errors.

1. The plugin is already on from build week 1. Run `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh` (the new files need both), then open the editor with `bash Tools/open-editor.sh`.
2. Open `BP_Plant`, select the **Plant Growth** component, and in the Details panel under **Plant → Save** tick **Save And Load**. Leave **Save Id** empty for the one pot.
3. Open the tray Blueprint that holds the harvested buds, select its **Product Batch** component, tick **Save And Load**, and set **Rules Table** to `DT_PlantRules`.
4. Select the **Economy** component (on the game state, or on `BP_EconomyTest` until there is one) and under **Economy → Save** tick **Save And Load**. Money, orders and bills are always saved together, so the jar and the customers can't fall out of step.
5. On the mattress's sleep action, after the day summary, call **Save Now** (right-click in the Event Graph, search for *Save Now*; it is on the Save Game Subsystem).

## Test it in the editor

1. Press **Play**. Water the plant and let a few in-game hours pass. Note the plant's stage and how it looks.
2. Press **Stop**, then **Play** again. The plant should be exactly as you left it, not a new seed. The Output Log shows `Save: loaded ... changes from the journal.`
3. Harvest into the tray, stop, and play again. The pot should be empty and the tray should hold the same weight.
4. With the economy's test clock on (see [the plugin README](README.md)), play until after Lenny's first sale, note the day and the jar, then stop and play again. The day and the jar should carry on from where you stopped instead of starting again at day 1 with $60, and an order waiting on the phone should still be there.
5. **Crash test:** while playing, kill the editor the hard way from another terminal with `pkill -9 UnrealEditor`. Open it again and press Play: at most the last in-game hour is lost.
6. **Two players:** set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Only the server window writes the save. Stop, play again with two players, and both windows show the restored plant.
7. **A client can't touch the save:** in a widget shown in both windows, print **Can Save** and **Get Problem** on Begin Play. The server window prints true; the client window prints false and an empty line. Water the plant a few times as the server, stop, and play again: every pour is still there, whichever window closed last.
8. **Two copies at once:** set **Net Mode** to **Play Standalone** with 2 players. Both windows are servers, so the one that opened the save last keeps it, and the first one shows *Another copy of the game opened this save* when it next tries to save.
9. **The automatic tests:** `bash Tools/test-unreal.sh FeloniousActivity.Save` saves and loads a pot and a tray the same way, in `Saved/SaveGames/FeloniousTests`. While Unreal runs tests, the save system never touches the folder of the run you're playing. In the editor, a level whose name starts with `L_Test_` has no save at all, however it's started. See [Tests inside Unreal](../../docs/guides/tests-in-unreal.md).
10. **A fresh run:** stop, delete `Saved/SaveGames/Felonious`, and play: the pot starts from a seed and the jar from $60.

## What hasn't been tested in Unreal yet

Everything Unreal-specific: building the subsystem, the file access through Unreal's file system, the tick boxes on the three components, and loading in a two-player game. The save code underneath is fully tested, including a crash at every byte of a play session, damaged bytes anywhere in the journal, a plant saved and reloaded every 5 hours that grows bit for bit like one that never was, heat saved and reloaded every hour for 24 days that brings the very same patrols, knocks and inspections, bagging saved after every tap that makes the very same bags, and a hundred days of practice saved and reloaded every hour that grows every skill bit for bit like practice that never was. The money side has its own tests too (`Tests/EconomySaveTests.cpp`), including a week of selling saved and reloaded every 5 hours that plays exactly like one that never was. On top of those, the week playthrough (`Tests/WeekPlaythroughTests.cpp`) saves every section above as a player plays a whole week, reloads it each night and checks the week ends exactly the same, skills included when they are switched on.
