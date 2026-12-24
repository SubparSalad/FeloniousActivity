# One plan for saves that survive new features

**Status: design version 1, 23 December 2026. Nothing here is built, and this page changes no code.** It is the one place that says how a feature adds to the save, which numbers it may take and in which order the save changes merge. Everything I chose without asking is in [the review list](../to-review/save-plan.md).

- **Why now:** breeding, haggling, the cheap buyer, offering less, lamps and pots, friends, seed packets, vehicle rules and offline rules each add to the save. Left alone, each would invent its own change on the files that clash most. Two already did: the old branches for vehicle rules and offline rules took order field 20 and section 67, and `main` has since given both to something else.
- **How it was checked:** by reading the code and the designs at `main` commit `d1681027`, and by decoding the header of every old save kept in the repository. A second reader then tried to prove each claim wrong against the code, and a third checked the corrections. What both found is in. No build or test was run for it.
- **Assumptions** are marked *assumption*, and collected [at the end](#assumptions).

## In short

1. **The promise.** Every save ever made opens in every later game, and plays on as it would have until the player uses the new thing. An older game never half-opens a newer save.
2. **The rule is "add, never change".** A new system gets a section of its own. A new value on an old thing gets a new number and is left out of the file while it is at its default. A missing section or value always means "not used yet". [The seven parts](#the-one-rule).
3. **Numbers are handed out here, not by "next free".** Each feature has [its own section numbers and one block of value numbers](#reserved-numbers) that is the same wherever it adds a value, in the PC game and the browser game alike. Two jobs can no longer take the same number.
4. **Two small groundwork steps come first,** one for each build. Today the browser game throws away every section it doesn't read, eight kinds of section have no old save to test against, and nothing stops one number being used twice. [The order](#the-order-the-save-changes-merge-in).
5. **The open bug needs one thing the save doesn't have:** a save file that says which save it follows. The rule above doesn't close it. [One step of this plan does](#the-open-bug-another-copys-half-finished-file), with the only change to the file layout on this page.

## What the player gets

A run is weeks of evenings. The player's fear is small and exact: *the game updated and my room is gone*, or *it opened, and something is quietly different*. So the promise has four parts, and every rule and test below serves one of them.

| | The promise | What proves it |
| --- | --- | --- |
| 1 | **Every save opens in every later game.** | Real saves from earlier games are kept in the repository for ever, and every later game has to open them. |
| 2 | **It plays on as before** until the player uses the new thing. | A value that is missing reads as the game from before the feature. The same old save, played on, gives the same days. |
| 3 | **An older game never half-opens a newer save.** It opens all of it, or it carries what it doesn't know along untouched, or it leaves the save alone and says "made by a newer version". | One test with a section no game knows, and one with a section an older game must not open. |
| 4 | **One save, solo or with friends.** A friends' run is an ordinary save with one more section, so nothing is ever converted. | A solo save is copied into a friends' run and opens. A friends' run handed to a solo game is left alone. |

**Not promised here:** a run carried from the PC game into the browser game and back. The format is the same, but today the browser game refuses a PC save outright, because it has no extras section. The first groundwork step makes the browser game carry the sections it doesn't read. It would still build the sections it does read again from what it holds, and leave out what it has no use for (finding 7 below). Making that whole is a job for when such a move is wanted.

## How a save works today

### One format in both builds

The browser game compiles the plugin's own saving code (`Tools/prototype/core/GameSave.cpp` includes `Saving/SaveStore.h` and the section files), so the two write the same thing. This is what makes one rule for both possible.

- **A save is a list of sections.** Each has a kind (a number), a key (a name, such as `Pot1`), a version and its bytes. The file starts with `FASV`, a layout version and a count, and ends with a checksum. The layout is described at the top of `Private/Saving/SaveStore.cpp`.
- **A section is a list of numbered values.** Each value has a number, a type and a size, so a reader can step over one it doesn't know (`Private/Saving/SaveFields.cpp`). A value can be an object with numbered values of its own, such as one order in the list of orders.
- **Three kinds of version exist.** The file's layout is 2 (`FileFormatVersion`). Every section kind has a version, and all 31 are 1 today. The browser game's own section, the extras, is written as 2 for a run on the newer presets and still as 1 for a version-one run (and since 24 December as 3 once the second seed packet is taken in, and 4 while the lamp is on a timer or the plant has seeded itself). There is no version for a single value.
- **31 section kinds are in use** (`Public/Saving/SaveSections.h`): 1 to 4, 10 to 12, 20 to 26, 30 to 35, 40, 50, 60 to 67 and 70. The browser game adds two of its own, 60000 (extras) and 60001 (the sticker book).

### What differs

| | The PC game (the plugin) | The browser game |
| --- | --- | --- |
| Where | Files in a save folder: `Run.fasave`, a list of later changes (`Run.fajournal`), a backup, and for a moment `Run.fasave.next` | One line of text in the browser's own storage, key `felonious-prototype.save` |
| How often | Every action adds a record to the list of changes. A whole new file is written on load, on sleep and when the list gets long | The whole save, at most once a second, and when the page is hidden |
| A backup | Yes, the file from one tidy-up earlier | No |
| Writes | 31 kinds, each by its own part of the game | Eleven of them (1, 2, 10, 11, 20 to 23, 30 to 32), plus its own two. Not the day (3), the phone (4) or the regulars (33): it keeps that kind of state in its extras |
| A friends' run | Not built (stage 3) | The host's game saves as usual under names that start with `crew/`. A guest keeps nothing |

### What a game does with a save it didn't write

Both builds decide in the same function, `CheckVersions` in `Private/Saving/SaveSections.cpp`: the PC game calls it from `SaveGameSubsystem.cpp`, the browser game from `GameSave.cpp`.

| The save holds | The PC game | The browser game |
| --- | --- | --- |
| A section kind it doesn't know | **Kept** and written back unchanged (tested with kind 777 in `Tests/SaveTests.cpp`). Since 24 December a kind from 1000 to 1999 is refused instead | Opens, then **thrown away** at the next save. Since Web1 (24 December) it is kept and written back too, and a kind from 1000 to 1999 is refused |
| A value number it doesn't know | Stepped over, then lost when that section is next written | The same |
| No section for something | That part starts fresh. Money, orders and bills must all be there or all be missing | The pot, supplies, bags, scale, product and extras must be there, or the save is refused |
| No value for a number | The default stays | The same |
| A value outside what the game allows | That section is called damaged. Its part of the game stops saving and leaves the save alone | The save is refused as damaged |
| A higher version on a section it knows, or a higher file layout | The save is refused as "made by a newer version" and not touched | The same |
| A rules row it doesn't know (`GrowersCut`, `Phone`) | Doesn't apply | Refused as newer |

### Where saves can still break

These are what the plan has to fix or work around. Each was read in the code named.

1. **The browser game throws away what it doesn't read.** `FGame::Sections()` builds the whole save again from the run it holds, so a section it never read is gone after the first second of play. Promise 3 fails there today. *Closed by Web1 on 24 December: the page keeps what `Load` didn't ask for and `SaveText()` gives it back.*
2. **A new value in an old section is invisible to an older game,** which then writes the section back without it. Nothing is refused and nothing is said. The extras' version was raised from 1 to 2 for exactly this reason: an older page would have ignored the new rules.
3. **No section's version has ever been raised,** so the step that upgrades an older section in its read function has never been written or tested.
4. **Eight section kinds have no old save in the repository:** pre-rolls (26), regulars (33), arrest (63), rivals (64), places (65), fronts (66), the investigator (67) and the deputy (70) (counted from the headers of the nine saves in `Tests/Fixtures`). And nothing fails when a change comes without one: it's a written rule only.
5. **The browser game's four old saves are all version-one runs** in file layout 1. None is of the grower's cut or the phone preset, which is what a new run plays, and none is in layout 2.
6. **Numbers go to whoever comes first.** That is how section 67 and order field 20 were each taken twice. Two branches that both add "the next" order state would also both take number 5. I found no check for one value number used twice in the same object.
7. **The browser game leaves out what it has no use for,** also in sections it writes. It writes and reads one row of the seed count, the starter's (`Supplies.Seeds[W.StrainRow]`), so a second kind of seed is lost at the next save. The same goes for the run's seed in the run info, every supply but baggies, and the plant's genes and troubles (read in `Sections()` and `Load` of `GameSave.cpp`).
8. **A save is made for coming back later, not for carrying on mid-moment.** Of 150 saves taken in the middle of play, 65 came back equal ([the friends' plan](../multiplayer.md#when-the-host-drops) measured it): the summary screen, an open naming box, the part of a minute, three timers and the bags' numbers are lost.
9. **A friends' run can be pasted into a solo game today.** The host's window still has `exportSave` and `importSave`, and the text is the same. [The plan says nothing flows back](../multiplayer.md#the-run-and-its-copies) (not tested, read in `web/friends/host.js`).

Three notes in the code are out of date or will be, and are for whoever is next in those files: the comment in `GameSave.cpp` that says the extras' version stays 1; the one beside 60000 in the same file that says the game's own kinds stay in the hundreds, once this page's kinds from 1000 exist; and the one at `ListField::Slot` in `FieldList.h` that says a list's own values stay below 100, once the blocks below exist.

## The one rule

**Add, never change.** It has seven parts, and they are the same in the plugin and the browser game.

1. **Take numbers only from [your block](#reserved-numbers).** A number that has ever been on `main` is never changed, moved or used again, also after its value is retired.
2. **A new system gets a section of its own,** in files of its own in `Saving/`, with [a file in Tests/SaveSystems](../../Plugins/FeloniousSim/Tests/SaveSystems/README.md) and a ranges file. The section is left out of the save until there is something in it.
3. **A new value on an old thing gets a new number and stays out of the file while it is at its default.** So an old save is read and written back byte for byte. The bag's score on an order (field 20) was added this way.
4. **Missing always means "not used yet".** The default is what the game did before the feature: no offer waiting, an empty cross book, one pot in the middle. A random stream that is new starts from the save's own number, so opening the same save twice gives the same game. It is never rolled fresh.
5. **Nothing new is required of an old save.** A new value in a section that already exists is never read with `Must`, and a new section is never added to the ones a save is refused without. Either would refuse every save from before it. (Inside a new section a `Must` is fine, and the test that an empty section is refused asks for one: an old save simply has no such section.)
6. **What an older game must not open goes in a "must know" section.** If dropping or ignoring the data would leave the save wrong, and not only one moment poorer, it goes in a section whose kind is from 1000 to 1999: the feature's own kind plus 1000, or from 1900 for one only the browser page needs. A game that meets such a kind and doesn't know it refuses the save, untouched, with the "newer version" message. Every other kind is carried along.
7. **Prove it with a real old save.** Every save change freezes one save from just before it, and [adds the tests below](#tests-every-save-change-adds).

**No feature on this page raises a version.** A section's version is raised only when the meaning of bytes already in saves has to change, which parts 1 to 4 make unnecessary. If it ever is, the section's read function upgrades the older version in the same pull request, with an old save to test it. *One exception, 24 December 2026:* the browser game's extras are version 3 in a run that has taken the second packet in, and version 4 while the lamp is on a timer or the plant has seeded itself. An older page would play its plant as the starter's and save that, and a "must know" kind can't say so before Web3 teaches the page to read its own. Every other run keeps its version. *A second, the same day:* the sticker book is version 2 once a name in it has parents (a bred cross), because an older page would write the book back without them. Every other book stays version 1. The file layout changes once, [for the open bug](#the-open-bug-another-copys-half-finished-file).

### A feature's values on somebody else's thing travel as one object

Haggling puts eight values on an order, and offering less puts two more. If each becomes a line in the order's struct, its write and its read, the two jobs collide on every one of those lines.

So a feature's values on a thing it doesn't own go into **one small struct of its own**, such as `FOrderHaggle`, saved as **one object under the first number of the feature's block**. Inside it the feature numbers its values from 1 and owns every line. The object is left out while everything in it is at its default, which is part 3 again. The rest of the block is for a value that really has to sit on the thing itself.

The thing still changes in four places: one member, one line each in its write and read, one name on its line in `Tests/SaveCoverageLists.h`, and the number in its size check (`sizeof(FOrder)`). That is four lines in place of forty, and still a real clash between two features on the same thing. So changes to one thing merge one after another, as [the order](#the-order-the-save-changes-merge-in) has them.

### What looks like adding and isn't

- **A new state in a list saved by number** is a new number, and two branches would both take the next one. It is [reserved here](#states-in-lists-saved-by-number). Better: save a new list by name, as the phone's endings are.
- **A wider range.** A range may grow and never shrink. Haggling lets a customer's `Urge` go down to -1. An older game calls such a save damaged and leaves it alone, which is safe, with the wrong words.
- **A renamed row in a data table.** Saves hold rows by name. A row whose name is gone drops out of the save's lists quietly. A name that is in saves stays, and what the player reads is changed in the row instead.
- **A new key for an old kind,** such as `Pot2`. The PC game keeps it. Before Web1 the browser game threw away every key it didn't read (finding 1). Since Web1 it keeps them too.
- **Two sections changed by one action** are saved as one action (rule 7 in [the save guide](../../Plugins/FeloniousSim/Saving.md#rules-for-every-section)), or a crash between them leaves a cross in the book and its seeds nowhere.

## Reserved numbers

A job already running when this page merges (the police job and the queue behind it) finishes the old way, with the next free number. After that, every new number comes from these tables. **A block is taken whether or not the feature is ever built:** an unused number costs nothing, and a number used twice costs somebody's run.

### Section kinds

| Kind | For | Taken by |
| --- | --- | --- |
| 5 | The last tenant's line in a run | [Mechanic 12](../mechanics/12-the-last-tenant-was-you.md) |
| 13, 14 | The cross book (13, built), and one spare | [Your own cross](your-own-cross.md), step R5 |
| 15, 16 | The lamps: each one's place, height and switch, and the hours of each space. One spare | Lamps and pots, step 5 |
| 27, 28 | The shop: open orders and parcels on the way. One spare | Lamps and pots, step 9, and the catalog of [slice B2](../browser/mobile-game.md#the-slices) |
| 36, 37 | Val, the cheap buyer, and one spare | [The cheap buyer](cheap-buyer-and-offers.md), step 4a |
| 68, 69 | What happened while you were away, and one spare | Offline rules. Its branch took 67, which is the investigator now |
| 71 to 79 | Kept for the police and deputy side, as 41 to 49 are for heat (*assumption*) | |
| 80, 81 | The story: the scenes played and where each is, and what regulars have told you (80, built). One spare | The story's scene player |
| 82 to 99 | The pool for a system that isn't on this page | See [the pool](#a-feature-that-isnt-here) |
| 200 to 203, 250, 777 | Never. The tests use them as kinds no game knows | |
| 1000 to 1899 | "Must know": a feature's own kind plus 1000 | Part 6 of the rule |
| 1900 | The crew run: its name, its members' keys and how far its messages go. "Must know", so no game opens a friends' run as a solo one | Friends, step 3 |
| 1901 to 1999 | The pool for "must know" sections only the browser page needs | |
| 60002 | The whole moment: what a save loses today when play carries straight on | Friends, step 3 |
| 60003 to 60009 | Spare for friends | |
| 60010 to 60099 | The pool for sections only the browser page needs | |

Owned gear needs no new kind (*assumption*): the plugin already saves each piece of gear (24) and what is owned and how much is left of it (21). The browser game doesn't write 24 yet. More pots are more keys of the kind that is there (10).

### Value numbers

One block per feature, **the same block in every object the feature adds a value to**, in the plugin's sections and in the browser game's extras. A number costs two bytes whatever its size, so nothing is saved by packing them close.

| Block | Feature |
| --- | --- |
| 1 to 99 | The object's own values, as today. Closed for new features once this page merges |
| 100 | Taken: a list's place in a fixed row (`ListField::Slot`) |
| 150 to 199 | A bug fix that needs one saved value: the next free number in that object |
| 200 to 219 | Haggling at the door ([mechanic 16](../mechanics/16-the-price-at-the-door.md), step 5) |
| 220 to 239 | Offering less (cheap buyer, step 1a) |
| 240 to 259 | Val (step 4a), for anything outside her own section |
| 260 to 279 | Lamps and pots, and the bigger bags regulars order once there is more to sell |
| 280 to 299 | The shop and parcels |
| 300 to 319 | Breeding: the cross a plant belongs to (300, built), and the product a tray holds (300, built). How many loose seeds were planted is in the cross book |
| 320 to 339 | Seed packets |
| 340 to 359 | Friends and the whole moment, such as a bag's own number |
| 360 to 379 | The rest of [the grower's cut](perfect-weed-simulator.md): hanging, jars, ripeness, feeding |
| 380 to 399 | Vehicle rules. Its branch took order field 20, which is the bag's score now |
| 400 to 419 | Offline rules, for anything outside its own section |
| 420 to 439 | The last tenant |
| 440 to 459 | The regulars' diary ([mechanic 7](../mechanics/07-regulars-keep-a-diary.md)) |
| 500 to 519 | Never. The tests use 500 as a number no game knows |
| 520 and up | [The pool](#a-feature-that-isnt-here), in blocks of 20 |

In a section a feature owns, it numbers from 1 as it likes.

### States in lists saved by number

| List | Today | Reserved |
| --- | --- | --- |
| An order's state (`EOrderStatus`) | 0 to 4, `Haggling` last | 5: haggling's text push that waits for an answer. 6: offering less, waiting for their answer |

Whichever of the two merges second leaves the other's number empty until it arrives. The phone's endings are saved by name, so a new ending needs no number.

### The two old branches

| Branch | It took | On `main` that is | It takes instead |
| --- | --- | --- | --- |
| Vehicle rules (`otargv`) | Order field 20, "bring it" | The bag's score | One object at 380 on the order. Its traveler field 10 and stop field 11 are still free, and move to 380 on those too, so the branch follows one rule |
| Offline rules (`hmzuf0`) | Section 67, away | The investigator | Section 68 |

Neither branch reached a player, so nothing has to be converted (*assumption*: no save from either branch is kept anywhere).

**Taken the old way on 24 December,** by jobs that were already running when this page merged: order field 21 ("bring it", the vehicle rules, in place of the object at 380), fields 10 and 11 in the road section (the same job), and field 9 in the heat section (the level the heat was last at). They are below 100, where a system's own values live, so no block here is touched. Block 380 stays with the vehicle rules for whatever they add next.

### A feature that isn't here

It takes the next free block of 20 from 520, and for a system of its own the next two kinds from 80, by adding its row to these tables in its first pull request. Rows stay in number order. If two pull requests add the same row, git stops the second, which is the clash working as it should: it takes the next. The slices of the phone game's plan that keep something new (B1, B3, B4, B8 to B12) do this when their short specs are written.

## The order the save changes merge in

Two sets of files can each take one job at a time: **the plugin's section files** (`SaveSections.h` and `.cpp`, `EconomySaveSections.cpp`, `Tests/SaveCoverageLists.h`) and **the browser game's** (`core/GameSave.cpp`, `core/Game.h`). A third set, **the store's files** (`SaveStore.cpp`, `Tests/SaveTests.cpp`, `Tests/SaveFixtureTests.cpp`), is only for PC1 and PC2: once PC1 is in, a feature's old save needs no line there. A step on one never waits for a step on the other unless the table says so. The steps are named **PC** and **Web** here, so they aren't taken for the phone game's slices B1 to B12.

**First, what is already on its way:** the pull request that gives each example its own ranges file (332), then the police job and the queue behind it. After 332, a saved number's range goes into `Tests/Fixtures/SaveRanges/<example>.txt` by `SAVE_RANGES=add`, and nobody adds a line to `SaveRanges.txt`.

| Step | What | On | Waits for |
| --- | --- | --- | --- |
| **PC1** | **Groundwork for the PC game:** the "must know" check, the checks on numbers, and an old save for the eight kinds that have none. [In full below](#the-two-groundwork-steps-in-full) | Plugin. The check reaches the browser game through the shared code | The queue |
| **Web1** | **Groundwork for the browser game:** it carries what it doesn't read, and old saves of today's page are frozen. [In full below](#the-two-groundwork-steps-in-full) | Browser | Nothing |
| **PC2** | **A save names the save it follows.** File layout 3, which closes [the open bug](#the-open-bug-another-copys-half-finished-file). It keeps to the store's files, which no feature step touches once PC1 is in, so it can run beside PC3 to PC6 | Both: the browser game's saves become layout 3 by the same code | PC1, and Web1 for the browser save in layout 2 |
| **Web2** | **Every kind of seed is saved,** not only the starter's. No new number. *Built (24 December 2026):* the plant, a tray and a bag of the second strain are saved under its row too | Browser | Web1 |
| **PC3** | **Haggling,** step 5 of mechanic 16: one object at 200 on the order and one on the customer, order state 5 | Plugin, and the browser game's saves change with it | PC1, and that mechanic's steps 1 and 3 |
| **PC4** | **Offering less,** step 1a: one object at 220 on the order, order state 6, the offers' random stream at 220 in the orders section. *Done in the plugin on 24 December* | Plugin, and the browser game's saves | PC3 |
| **PC5** | **Val,** step 4a: kind 36. *Done in the plugin on 24 December, ahead of PC4: her section shares nothing with the orders* | Plugin, and the browser game reads it | PC4, whose save tests it reuses |
| **PC6** | **Regulars order bigger bags,** lamps step 3: one object at 260 on each regular, with the size they're on and their fair bags in a row. *Done in the plugin on 24 December* | Plugin, and the browser game's saves | PC5 |
| **Web3** | **The whole moment,** friends step 3: kinds 60002 and 1900, a bag's own number at 340. The measurement of 150 saves becomes a test that stays on. **It also has to teach the check which "must know" kinds the page reads:** `CheckVersions` only knows the plugin's kinds, and the page runs it before it reads anything, so as it stands the page would refuse its own 1900. Adding 1900 to the plugin's list would make the PC game open a friends' run, so the page passes its own short list instead | Browser | Web1, and PC1 for the check that refuses 1900 |
| **Web4** | **A list of pots with one in it,** lamps step 4: the browser game plays the pots in its list and carries any other pot in a save untouched. *Done* | Browser | Web3 |
| **PC7** | **Three pots, the lamps and owned gear,** lamps step 5: kind 15 | Both | Web4, PC6 |
| **PC8** | **The cross book,** breeding step R5: kind 13, and at 300 the plant's cross and the tray's product. *Done on 24 December, before PC2 to PC7: it shares nothing with them but the lists.* Step R2 merges before the page first saves genes | Plugin | PC7 |
| **Web5** | **Breeding on the page.** Of its steps, P1, P4 and P5 change `GameSave.cpp`. They keep the waits of [the design's own table](your-own-cross.md#the-page-half-toolsprototype): P1 for R2, P4 for R1, R5 and P3, and all of them for slices 6 and 7 of the grower's cut | Browser | Web2. PC8 for P4 |
| **PC9** | **The shop,** lamps step 9: kind 27 | Both | PC7 |
| In between | **The grower's cut's own slices** (the line, the jars, the loupe, feeding, the timer, broken nights, the run's end). Each page half adds to the save, from block 360. Each takes its turn on the browser game's files in [the cut's own order](perfect-weed-simulator.md#built-and-played-in-the-browser-first), and one that is already running finishes the old way | Browser, some with a plugin half | Web1 |
| Later | Vehicle rules and offline rules, when their branches are picked up again, with the numbers above | Plugin | Their stage |

Why this order:

- **The groundwork is first** because every later step leans on it: without Web1 the browser game throws away what PC5, PC7 and PC8 add for the PC game, and without the frozen saves there is nothing from "before" to test a step against. Both are small.
- **The four changes to orders and regulars are in a row** (PC3 to PC6), because they share the same files even with one object each. Haggling goes first: its design is the furthest along, and offering less [meets it at the door](cheap-buyer-and-offers.md#where-this-meets-haggling-at-the-door).
- **The whole moment comes before the pots and the cross book** on the page, so each of those keeps the measurement at 150 of 150 as it goes, instead of one job at the end finding everything they left out. [The other way round](../to-review/save-plan.md) is on the review list.
- **Pots before breeding,** because the lamps' plan makes every command say which pot it means, and a male seeds the plants in his own closet.

**When a step changes a section both builds write** (PC3 to PC8), its pull request also adds a browser save from before the change. That is one new file, and it clashes with nothing.

### The two groundwork steps, in full

**PC1, in the plugin:**

- `CheckVersions` refuses a save with a kind from 1000 to 1999 that the game doesn't know. One test beside the one for kind 777. *All of this list was done on 24 December, in two pull requests.*
- `Tools/check-saves.py` fails on a value number used twice in one object, on a kind that isn't in this page's tables, and on a kind with no old save. When this page was written it read only `namespace Section`, so it had to learn the browser game's own kinds too. *As built:* it reads the table under [Section kinds](#section-kinds) on this page, so a feature that isn't here adds its row there first. A number used twice is found among the names in one block of value numbers and among the writes of one function; it can't see a repeat across two functions.
- One old save is frozen for the eight kinds that have none. *As built:* `Tests/Fixtures/LaterSystemsVersion1`, and `MakeFrozenSave` in `Tests/SaveFixtureMaker.h` freezes the next one (`SAVE_FIXTURE=add`, and never over a file that is there), and `MakeFrozenValues` writes every value it loads with beside it.
- The write-back test in `Tests/SaveFixtureTests.cpp` names its folders and the kinds it knows by hand. It finds every folder in `Tests/Fixtures` by itself, so a new old save needs no line in a shared file.
- The save stress tool invents value numbers up to 35 (`Tools/stress-saves/common.h`). It learns the blocks, so a damaged value at 200 is tried too.
- `fa.Look` says how many sections were carried along unknown, and their kinds.
- The numbers of these tables go into `SaveSections.h` as comments.

**Web1, in the browser game** (*done on 24 December*)**:**

- Every save writes back each section and key that `Load` didn't ask for, unchanged. `Load` counts what it asks for, the run keeps the rest (`FRun::Carried`), and `SaveText()` puts it beside the page's own sections. Where both have a section, the page's own wins: it is the one that was played.
- **They stay out of the session log and the state the page shows.** `Sections()` is still only the page's own, and it is what the log and the state are made from, so `BelongsInLog` needed no list of kinds: nothing carried can reach it.
- Old saves of today's page are frozen: one grower's cut run and one phone run, in layout 2, each with somebody haggling at the door.
- A test (`Tools/prototype/build/carried.test.mjs`) puts the PC game's sections for the day, the phone and the regulars into a browser save, with a pot and a tray the page doesn't have and a kind no game knows, plays two days and gets them back byte for byte from every save, in both engines.
- **The page carries a lot, not anything.** More than 256 KB of sections it doesn't read, and the save is refused whole as "made by a newer version": kept, a pasted save stuffed with megabytes would fill the device, and the run would stop being saved. A run of today's is about 8 KB (*assumption*: no feature needs more than 256 KB that an older page must carry).
- `core.saveSections()` is **put off** until a step that has `core.js` to itself. Until then `node Tools/prototype/build/save-sections.mjs <file>` lists what a save holds.

## Tests every save change adds

| | The test | PC game | Browser game |
| --- | --- | --- | --- |
| 1 | **Old saves open and are written back unchanged,** with no old save edited | The write-back test in `Tests/SaveFixtureTests.cpp` | The scenario *A game saved by an earlier page goes on in this one*, as it is |
| 2 | **One save from just before the change is frozen** | A folder in `Tests/Fixtures`, if no save there holds that section with something in it. Until PC1, also its lines in the write-back test | A file in `build/old-saves`, made with the page from before the change, and its row in the README there |
| 3 | **Not used yet:** that old save, played on, gives the same days as the game before the change | The fixture's recorded values, or the whole-game run | The robot's weeks, which the check *Browser and PC agree* compares |
| 4 | **In use:** save and load in the middle of the feature, all along, and both ways end the same | `DiffersAfterReloads`, in the system's own save test | A file of its own, `build/<part>.test.mjs`: saved halfway, same future |
| 5 | **Every value is on a list:** saved, or named as not saved, with its range | `Tests/SaveSystems/<Name>.h` for a new section, or the line beside its relatives. `SAVE_RANGES=add` once | The same lists, for a section both builds write |
| 6 | **Missing and damaged:** the save without the section opens at the start state, and damaged copies are refused cleanly | The system's save test and the [save stress test](../../Tools/stress-saves/README.md) | In the same file as test 4 |
| 7 | **The moment** (from Web3 on): the 150 saves taken mid-play still come back equal with the feature in play | Doesn't apply | The measurement's own test |
| 8 | **Size:** how much a full section adds to the save | In the pull request's words | The same. The page's own size check runs as always |

And for each feature, what only it can get wrong:

| Feature | Its own tests |
| --- | --- |
| Haggling | An order saved while its text push waits comes back waiting. An `Urge` of -1 is in range. An old order without dice never pushes, and a yes without a price is still fixed at the knock |
| Offering less | An offer that waits for an answer survives a load. The offers' stream gives the same next roll after a load. An old save has no offer waiting |
| Val | A save without her section has her due on the next Saturday. A visit day that has already passed brings her once, at the next one |
| Bigger bags | A regular from an old save is on the size they always ordered, with no fair bags counted |
| Seed packets | Two kinds of seed both survive a browser save. Today the second doesn't |
| Lamps and pots | An old save opens with one pot in the middle and one GC-75 above it, and 100 robot runs give the same money as before. Pots 2 to 7 survive a browser save. A save from step 9 opens at step 11 |
| Breeding | A save without the book opens with an empty one. A name typed in an old run stays with Northern Lights Auto. A half-grown plant finishes at the same weight. A book saved and loaded at any hour gives the same next ten plants. A cross and its seeds are saved as one action. Three full envelopes add about 10.5 KB, at 3.5 KB each |
| Friends | 150 of 150 saves come back equal at once and after 200 more lines. A solo game says a friends' run is one and leaves it alone, and so does a page from before step 3. A run copied in gets a name of its own |
| Vehicle rules, offline rules | A save from `main` without them opens. Nothing reads order field 20 or section 67 as theirs |

## A save between a solo game and a friends' game

**Today,** in the browser game: the host's game holds the run and saves it as usual, under storage names that start with `crew/`. A guest keeps nothing. No host change is built. Steps 1 and 2 of [the friends' plan](../multiplayer.md#friends-in-the-demo-the-browser-game) are built, and the rest of this section is for its step 3.

**The rule: a friends' run is an ordinary save with one more section.** That is all that tells them apart, so everything above holds for both.

- **Solo to friends is a copy.** *Play with friends* copies the solo save, and the copy gets the crew section (1900) with a run name of its own, its members' keys and message number 0. The solo run isn't touched, and from then on they are two runs. This is [the plan's own rule](../multiplayer.md#the-run-and-its-copies).
- **Friends to solo doesn't happen.** Nothing earned with friends flows back, by the same rule. What enforces it is the crew section: a solo game handed a save that has one says it is a friends' run and leaves it alone. The kind is a "must know" one, so the PC game and a page from before step 3 refuse such a save too, and don't open it as somebody's solo run. That closes finding 9 without taking `exportSave` away from the host, who still needs it to move a run by hand.
- **Every player's device keeps the run** as the plan says: the newest save and the messages since. That is the same shape as the PC game's save file and its list of later changes, and it wants the same thing [the open bug](#the-open-bug-another-copys-half-finished-file) does, a copy that says what it follows. The plan already gives each message a fingerprint of everything before it. The crew section carries the run's name and how far it has got, so two copies can be compared without playing either.
- **A host change needs the whole moment** in the save: the summary screen, an open naming box or trim, the part of a game minute, the timers behind the buzz, the knock and the nudges, a pour cut off halfway, each bag's own number, and who sits where and holds what. They go in section 60002, and a bag's number on the bag at 340. A solo save gains them too, which is what makes test 7 possible. A game that doesn't know 60002 carries it along and opens as saves do today, a moment poorer.
- **Every game in a room runs the same build** (the plan keeps a different build outside), so a room never has to read a newer save. A device that kept a crew run and updates later opens it as any old save, by promise 1.

**In the PC game** friends are stage 3, and [guests keep no copy](../multiplayer.md#saves-belong-to-a-crew). What belongs to one player is already saved under that player's own key (skills 50, the case 60, arrest 63, bank 34, fronts 66, the investigator 67), so a save with one player and a save with four are the same save (*assumption*, to check when stage 3 is designed). Nothing on this page has to change for it.

## The open bug: another copy's half-finished file

[The bug](../bug-hunt/bugs/other-copys-next-file-wins.md): if another copy's `Run.fasave.next` lands in the save folder, the game takes it for its own newest save.

**Why it happens.** On load the store tries three files and takes the one with the highest count of saved actions (`FSaveStore::Load` in `Private/Saving/SaveStore.cpp`). The backup got a rule in pull request 289: it is never newer than a good main file, so a newer one is another copy's and is passed over. `.next` can't have that rule, because a real one *is* newer.

**Why "ignore it beside a good save" is the wrong fix.** A real `.next` can be the only place the newest play is. When the swap can't be made, because another program holds the main file, the game keeps saving into `.next` and remembers that (`bNextIsNewest`). Those changes are in no list of changes either: an action that triggers a whole new file gets no record. A program that syncs the folder is exactly what holds files, so ignoring `.next` would lose real play in the very setup the bug is about.

**What it needs.** The file doesn't say which save it follows, and no rule can work that out from three counts. File layout 3 adds that:

- **Two new values in a save file.** *Follows* is the mark of the main file it was written to replace. *After* is where that file's list of changes stood: a fingerprint mixed from the checksums of the records the game had written, in order. Every record already has its checksum, so this costs nothing per action.
- **On load,** a `.next` whose *follows* isn't the main file's mark is another copy's. It is passed over, kept under a name of its own and named in the log, as the backup is. If *follows* fits, the game compares *after* with its own list of changes, and passes the file over when the list is whole and doesn't fit. That second look catches a copy that was made right after a tidy-up and played on somewhere else.
- **A layout 2 save** has neither value. It loads by today's rule and is written again in layout 3, as layout 1 was. A game from before refuses a layout 3 save as newer and leaves it alone.

**What the job has to get right.** The two later readings of the code found each of these:

- **The mark of a save must not count the new values.** The same moment has the same mark in every layout today, and `Tests/SaveFaultTests.cpp` checks it.
- **The list of changes can belong to an older main file.** A swap that was owed is made first, and the list is only started again at the end. So count its records only when its mark is the main file's, and work out *follows* after that first swap.
- **A record can reach the disk whole and still be reported as failed,** when the write works and the flush doesn't. So *after* fits with or without the list's last whole record.
- **When the list is missing, its start can't be read, or it is damaged further back, nothing can be said from it.** Then today's rule stays, so the change never loses a `.next` that loads today. The game can leave a list missing by itself: deleting a save removes the list first.
- **With no good main file there is nothing to follow:** today's rule.
- **A `.next` without the values beside a layout 3 main file is another copy's,** since a game that old refuses the main file.
- **The passed-over file needs a name of its own.** `Run.fasave.other` is the passed-over backup's, and one would replace the other.
- **It changes the browser game's saves too,** which the same code writes: from this step on they are layout 3, and a page from before refuses them as newer. One browser save in layout 2 is frozen first (Web1 does it). `Tests/SaveFixtureTests.cpp` compares bytes only while the layout is 2 and needs a layout 3 save, and `Tests/SaveTests.cpp` builds a `.next` by hand.

**Its tests:** the bug's own case; a real `.next` beside a main file that was held; a `.next` beside no main file; each of the cases above; and a layout 2 save.

**Does this plan close it?** The rule and the numbers don't: the bug is in how the store chooses between files, and no feature's data touches that. Step PC2 closes it, but for one corner: because *after* fits with or without the last record, another copy's `.next` that follows the very same main file can still win over a list of exactly one record. That can cost one action, where today it costs everything since the other copy's moment. Until PC2 merges the bug stays open as written, and nothing else here makes it more or less likely. The bug itself can't happen in the browser game, which has one text and no `.next`.

## When something goes wrong, and how to look

| What happened | What the player sees | What is on disk afterwards |
| --- | --- | --- |
| The save is from a newer game, or holds a "must know" section this game doesn't have | "This save was made by a newer version of the game" | Unchanged |
| The save holds other sections this game doesn't know | Nothing. It plays | They are written back as they came |
| A feature's section is missing | The feature is at its start | Written once the feature is used |
| The save file is damaged | The PC game loads the backup, and only the log says so. With no good copy at all it refuses the save with a message. The browser game refuses the save: it has no backup | In the PC game a fresh save replaces the damaged file once the backup has loaded. A refused save is left as it is |
| A section holds a value the game doesn't allow | In the PC game that part stops saving and says so. The browser game refuses the save | That section is unchanged. The backup isn't tried for this |
| A friends' run is opened solo | "This is a run you play with friends" (words for the friends' job) | Unchanged |

**In the debug room:** `fa.Look` already says whether the game is saving. PC1 adds how many sections were carried along unknown, and their kinds. In the browser game `core.exportSave()` gives the save as text, and `node Tools/prototype/build/save-sections.mjs <file>` lists each section's kind, key, version and size. `core.saveSections()`, which would also say whether this page reads a section or carries it, is put off until a step that has `core.js` to itself.

## Assumptions

- No build from before PC1 and Web1 reaches anybody but the developer, so it doesn't matter that such a build can't refuse a "must know" section.
- No save from the vehicle rules or offline rules branches is kept anywhere.
- 71 to 79 suit the police side. The police job that is running may know better, and its numbers win.
- Owned gear fits the kinds that are there (21 and 24). The lamps' job decides.
- What belongs to one player in the PC game stays under that player's key when stage 3 is designed.
- Val's "a day that has already passed" test and the size of three envelopes are mine, worked out from the designs' own words and not from a run.

## Links

- [The save guide](../../Plugins/FeloniousSim/Saving.md): the table of sections, the rules for every section and the steps for adding to the save. Its step 1 and [How not to clash](../../CONTRIBUTING.md#how-not-to-clash) now send a new number here.
- [The friends' plan](../multiplayer.md), and [the five save bugs fixed today](../resume/open-save-bugs.md).
- The designs that add to the save: [your own cross](your-own-cross.md), [the price at the door](../mechanics/16-the-price-at-the-door.md), [the cheap buyer and offering less](cheap-buyer-and-offers.md), and [lamps and pots](lamps-and-gear.md).
