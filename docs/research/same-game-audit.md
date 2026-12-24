# Does every player's game match? An audit

Friends are going to share a run by [all playing the same list of lines](../multiplayer.md#friends-in-the-demo-the-browser-game): the host's game plays a line, and every friend's game plays the same line. That only works if the same lines give exactly the same game in every browser, on a phone and a PC, on Linux and Windows. This page says where that holds, where it doesn't, and what to change, worst first.

Read and tested on 23 and 24 December 2026, on `main` at commit `ac731644`. Nothing in the game was changed. The work of friends step 3 was not merged yet, so it was not read: the gaps below are what its list has to get right.

**Since then, friends step 3 has been built.** In a friends game the gaps of risks 1, 2, 3, 5, 6 and 7 are closed: every line given to the rules is in the list, crews are said again after a new run, a friend who joins plays the whole list, and a window with another version of the game is turned away. [`samegame.test.mjs`](../../Tools/prototype/build/samegame.test.mjs) now checks those. Risk 4 (a page started from a save differs) is not met, because nobody starts from a save. Risks 8 to 10 (Windows and Unreal) are unchanged. The text below is as it was read before step 3.

## The short answer

- **Between browsers the rules are a closed box.** The same game file and the same lines give the same game, byte for byte: in WebAssembly and in the plain JavaScript build for old phones, whatever the device's clock, language or random numbers. The rules ask the browser for none of them. No arithmetic risk was found here.
- **What breaks "same list, same game" today is not arithmetic. It is lines that change a game without being in the list.** Seven such gaps, all in the page and the room's code, all certain, all shown by a test. Risks 1 to 6 below.
- **A download for Windows and the Unreal build carry three real number risks** that the browser game doesn't have: Unreal's fast float mode on Windows, the maths library, and numbers that don't fit when cut to whole ones. Risks 8 to 10.

## How it was tested

A robot crew of three played whole weeks: the robot of the weekly test, with its lines sent under changing seats and two more players getting in its way. That gives lists of 4,000 to 13,500 lines with hundreds of refused lines in them. Each list was then played again under another condition. Two games count as the same when **every answer** matched and the save, the hidden numbers, the whole view, the session log and the sticker book match at the end.

| The same list, played again… | Result |
| --- | --- |
| on a page just opened, twice | Same |
| in WebAssembly and in the plain JavaScript build | Same |
| on a page that played other runs before, alone and with friends | Same, once the crew is in |
| with `view`, `save`, `book`, `log`, `state`, `truth` and `rules` asked in between | Same: asking changes nothing |
| on a device with another clock, other random numbers and another language | Same, and the rules never asked for any of them |
| by six programs built for this PC: g++ and clang, from no tidying up to the most (`-O0` to `-O3`), with unset values filled with a pattern, with newer processor instructions allowed | Same |
| on this PC with its maths library told not to use the newer instructions | Same |
| under a memory checker (valgrind), one week of 13,500 lines | No read of an unset value |
| with a stop at any impossible number (not-a-number, division by zero, a number too big for its box), and with the compiler's own number checks | Never stopped, no report |
| by a PC program allowed to join "multiply, then add", or built with fast maths | **Different** in every week (risk 8) |

The first five rows and the gaps are a test that runs with every pull request: [`samegame.test.mjs`](../../Tools/prototype/build/samegame.test.mjs), three weeks, 27,301 lines. The rows about PC programs were one-off runs on four weeks (32,076 lines); their scripts are in the project's files under `same-game-audit/`.

## The risks, worst first

### 1. A refused line still changes the game

When a player's line comes in, the rules first note that this player is not idle, end their pour (which waters the plant) and free the lamp, the scale or the door. Only then is the line itself checked (`Tools/prototype/core/Game.cpp:378-398`). So a line answered with `ok: false` can have changed the game, although [the interface page](../../Tools/prototype/interface.md) says "then nothing changed". The host's page lists only accepted lines today (the old `host.js`, lines 99-107 and 156).

- **How sure:** certain, and shown. Without its 390 refused lines, a crew week ends with another save, plant, view and log.
- **What goes wrong:** first who counts as idle differs, then when the night starts, then everything.
- **Fix, one small step:** the list holds every line that was given to the rules, refused or not. In `host.js`, publish `[said]` whatever the answer. Correct the sentence in `interface.md`.

### 2. The page adds lines of its own, and numbers that are in no line

`Tools/prototype/core/core.js` sends lines that never pass the page's `send`: `sandbox` after a run starts with changed numbers (`:328`), `book new` or `book` with **this device's own sticker book** after every new or loaded run (`:248`, `:330`), and `tables` after writing the Sandbox's numbers into the rules' own files (`:199-200`).

- **How sure:** certain, and shown. With another book the same week ends with another save and view. With the Sandbox's sliders moved, the same lines end in another game altogether.
- **Fix, two small steps:** (a) `core.js` gets one place that every changing line passes, which the host lists; a friend's page sends none of these itself. (b) Until the lobby exists, a crew run isn't started while the Sandbox's numbers are on (`web/friends/start.js`). The choice of whose sticker book counts in a crew run is in [the to-review note](../to-review/same-game-audit.md).

### 3. Who is in the room after `new` depends on what the page played before

`new` and `resume` keep the room's players (`Game.cpp:484-486`, `GameSave.cpp:712-714`). But when the run changes pace, the core makes a brand-new game with an empty room (`Tools/prototype/core/Main.cpp:68-76`). A page just opened plays by the PC's rules, and the browser game starts its runs with `phone`. So after `join 2` and `new 5 P1 phone`, a page just opened has player 1 alone, and a page that played at the phone's pace before has players 1 and 2.

- **How sure:** certain, and shown, both halves.
- **Fix, one small step:** the list says its joins again right after every `new` and every `resume` line. Joining somebody who is already in changes nothing. No change to the rules is needed.

### 4. A page that starts from a save is not the page that kept playing

A save was made for coming back later. It leaves out the part of a game minute that has passed, the sitting's clock, what is held, an open pour or trim and the timers behind the teaching nudges, and bags are numbered again from 1 (`GameSave.cpp:479-484`). A loaded run also starts the regulars' random numbers from 0 (`GameSave.cpp:560`), which changes nothing while trust is off.

- **How sure:** certain, and shown: loaded a quarter into a week, it ends as another game. The friends job measured the same (65 of 150).
- **The safe way, shown to work:** when everybody, the host too, plays the same `resume <save>` line and then the joins, a page that has only just opened matches a page that has been playing all along, on every answer for the rest of the week (6 of 6 points in three weeks, one at the phone's pace). It drops an open pour, trim or hold for everybody alike, so it belongs at a calm moment. That is a way for a late joiner or a reloaded page to catch up without the list from the first line.

### 5. Lines each page sends by itself

These go out without a press, by each device's own clock: `tick` ten times a second (`Tools/prototype/web/main.js:638`), `look` after a second at the plant (`:645`), `back` after a real day away (`:412`), `wake` when the page is shown again after a long time (`:672`), `read` while the phone is drawn (`web/phone.js:221`), `tray` and `size` when the scale opens (`web/station.js:159-162`), and `pour end` when a screen opens or the page is hidden.

- **How sure:** certain that they are sent, from reading. Not tried in a browser with two players.
- **Fix:** a friend's page never gives a line to its own copy of the rules. Its `send` goes to the host and the line is played when it comes back in the list; its `tick` does nothing. Only the host's page makes `tick`, `back` and the automatic `wake`. One friend's automatic `wake` would otherwise start the day for everybody.

### 6. Nothing checks that two players have the same build

The rules call themselves `prototype` in every version (`Tools/prototype/core/Game.h:38`), and the room compares nothing on joining. A friend whose browser still holds last week's page has other tables inside and drifts without a word.

- **How sure:** certain that nothing checks. Likely to bite after each publish.
- **Fix, two small steps:** today, the room compares a checksum of each page's `rules` answer on joining and sends a mismatch back with "reload the page". Then `Tools/build-prototype.sh` writes a checksum of the tables and the C++ into the page, and `rules` carries it instead of the fixed word.

### 7. Ticks have to stay as the host made them

The session log stamps what happened with the real time of the tick it happened in, so the same week with every tick cut in two ends with another log. Customers' urge to buy is also added up tick by tick as a long decimal (`Plugins/FeloniousSim/Source/FeloniousSim/Private/Economy/EconomyModel.cpp:390`), so its last digit depends on the cut. In the test the game itself stayed the same; the log did not.

- **How sure:** certain for the log, shown.
- **Fix:** nothing to build. The list keeps every `tick` with its number, never joined or re-cut. To make a list shorter, use the safe way of risk 4.

### 8. Unreal on Windows uses a fast float mode

Every script here compiles with `-ffp-contract=off`, which forbids joining "multiply, then add" into one step. `Plugins/FeloniousSim/Source/FeloniousSim/FeloniousSim.Build.cs` sets no float mode. An [Unreal support answer](https://forums.unrealengine.com/t/debug-game-development/2668723) says Development builds with Microsoft's compiler use `/fp:fast`, and that `FPSemantics = FPSemanticsMode.Precise;` exists from 5.4 (in one module it also needs `PrivatePCHHeaderFile`). [Another thread](https://forums.unrealengine.com/t/sse-intrinsic-may-mulfunction-using-clang-19-with-ffast-math-or-recommendation-to-add-fno-finite-math-only/2568978) says the clang builds, which Linux uses, are precise by default.

- **How sure:** likely. Not checked in the engine's own code or on Windows. A stand-in was tried here. The PC program with the joining allowed ended all four weeks with other saved numbers. Built with fast maths, it also answered differently during play in two weeks of four.
- **Who it touches:** not co-op in Unreal, where the server decides everything. It touches a save moved between a Windows and a Linux PC, a replayed bug report, and any PC download that plays along with browsers.
- **Fix, before the first Windows build:** add the `FPSemantics` line to `FeloniousSim.Build.cs`, compile, and compare one robot week from Unreal with the browser's.

### 9. The maths library gives another last digit

The models call a maths library in 17 places (`exp`, `exp2`, `pow`, `log`…). 2.2 million calls with the kind of numbers the game uses, 200,000 of each kind:

| Call | This PC's library, newer instructions on or off | This PC's library and the browser's | WebAssembly and plain JavaScript |
| --- | --- | --- | --- |
| The short kinds the demo uses (`exp2`, `exp`, `pow` on 4-byte numbers) | 0 differ | 0 differ | 0 differ |
| `pow`, `exp` on 8-byte numbers | 145 and 153 differ (0.07%) | the same 145 and 153 | 0 differ |
| `log`, `log2` on 8-byte numbers | 28 and 17 differ | the same 28 and 17 | 0 differ |
| `log10` on 8-byte numbers | 0 differ | 3,358 differ (1.7%) | 0 differ |

- **For the browser game:** no risk. Every browser runs the same library, compiled into the game file. The one place the browser demo reaches today, as far as reading shows (curing, `Growing/PlantModel.cpp:1154`), is a short kind. Paths here are under `Plugins/FeloniousSim/Source/FeloniousSim/Private/`.
- **For PC programs:** two Linux PCs, one with a processor from before about 2013, can differ in the 8-byte calls. Those are in later-stage models: a car part's breaking distance kept as an 8-byte number (`Road/RoadModel.cpp:116`), loan payments (`Property/PropertyModel.cpp:84`), a shop's customers (`Fronts/FrontModel.cpp:45`), loudness (`Heat/HeatModel.cpp:644-647`, which only tests call today). Windows has another library again, which could not be measured here.
- **How sure:** measured for Linux and the browser. Likely for Windows, not measured.
- **Fix, before a PC download plays with browsers:** one small header of the game's own `exp2`, `exp`, `pow` and `log`, written in plain arithmetic, used at all 17 places. Then one more check on GitHub that builds the PC program on Windows and compares its answers. Until then, keep new results as 4-byte numbers.

### 10. A number that doesn't fit is cut differently in every build

Cutting a decimal to a whole number when it doesn't fit, or isn't a number at all, gives three answers:

| The number | PC program | WebAssembly | Plain JavaScript |
| --- | --- | --- | --- |
| 3,000,000,000 | -2,147,483,648 | 2,147,483,647 | -1,294,967,296 |
| not a number | -2,147,483,648 | 0 | 0 |
| endless | -2,147,483,648 | 2,147,483,647 | 0 |

This is the one way found for a friend on the JavaScript build to differ from a friend on WebAssembly.

- **How sure:** possible, low. It never happened in four crew weeks with a stop set on it, and lines with nonsense numbers are refused. One place has no upper limit: seeds from a harvest (`Growing/StrainGenetics.cpp:536`), reachable only from a damaged save.
- **Fix:** cap that value before it is cut. Check that the "Simulation under memory checks" job on GitHub stops at such a cut and at a division by zero.

### 11. Small things, and things to watch

- **Three random draws in one sum** (`Growing/StrainGenetics.cpp:68`). The compiler may pick their order. Harmless today, because the first two add up exactly either way. If anybody edits it: name the three draws first.
- **Try-outs that aren't in the game yet.** `web/hands/flowers.js` lays the plant out with the device's own random numbers, so two players would see different plants, and `web/jars.js` sends one line for every bud that lands in a page-side physics loop. Both need a second look when they go in.
- **Not drift, but wrong with friends:** the cuts of a half-finished trim are kept on the device (`web/trim.js:151`). If somebody else harvests and replants meanwhile, the next trim on that device may start with the old plant's cuts. Read from the code, not tried.

## Checked and clean

- No clock, no date and no device random number anywhere in the models. Every random number comes from a seeded stream written out in the code (SplitMix64), one per model, kept in the save.
- No container whose order can differ between builds. Text is ordered by its bytes, never by a language's rules. Nothing in the rules uses the device's language.
- The game file takes 13 things from the browser: files, memory, the environment and how to stop. It calls none of them while it plays. The plain JavaScript build uses only whole-number and rounding helpers of the browser, which are exact.
- `view`, `save`, `book` (alone or `of`), `log`, `state`, `truth` and `rules` change nothing: any device may ask at any time.
- A player's numbers (how long a pour, where the lamp is, the price, a trim's score) are worked out on the sender's device and are final inside the line, so the sender's frame rate and screen change nothing for the others. A phone's pace is in the `new` line.
- Saves are written value by value in a fixed byte order, and a loaded save matches on every device that loads it.

## Not checked

A real phone, Safari and Firefox (everything ran in Node 22, the engine of Chrome). A processor of a phone, natively. Windows. The Unreal build. The unmerged work of friends step 3.

## Run it again

- `bash Tools/build-prototype.sh` and then `node Tools/prototype/build/samegame.test.mjs Saved/Prototype/web` (25 seconds). It is also part of `bash Tools/test-prototype.sh` and of the "Browser and PC agree" check. It fails when something that must hold doesn't. Each gap above is shown as `open` and fails nothing; one that has closed says so.
- [`crew-robot.mjs`](../../Tools/prototype/build/crew-robot.mjs) makes the crew's lists, for any other test that needs three players.
