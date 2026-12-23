# What the demo still lacks

Version one of the [one-room demo](one-room-demo.md), moment by moment: what is in the repository, what is missing, and what only you can do in the Unreal editor. Checked on 2026-12-23 against `main`. [Where everything stands](status.md) gives the same picture part by part for the whole game; this page is only version one, in the order things block a playable demo.

## The short answer

- **Nothing can be played in Unreal yet, because the Unreal project doesn't exist.** There is no `FeloniousActivity.uproject`, `Source/` or `Content/`. It arrives in [session 5 of the first month](guides/first-month/week-1.md#session-5-make-the-real-project), and that step is yours. Everything below waits on it. It isn't the next step yet: [decided on 23 December 2026](proposals/perfect-weed-simulator.md#where-the-game-stands-today), the browser game goes much further first.
- **The rules of the game are written and tested.** The plant, water, lamp, trimming, weighing, orders, haggling, cash, rent and saves are plain C++ in `Plugins/FeloniousSim`, and 1,109 of 1,109 tests passed on the day of this check. None of it has been compiled by the real engine yet.
- **No model, motion, sound or screen drawing is missing.** Every file a table or guide names exists with exactly that name.
- **Every moment has a guide step.** Whether the steps are right is being checked in "Check the demo's build week guides".
- **Five pieces are missing and can be made without you.** They are listed under [Missing pieces](#missing-pieces-in-the-order-they-block), each with the build week that first needs it.

## What blocks a playable demo, in order

| Order | What | Who | Blocks |
| --- | --- | --- | --- |
| 1 | The Unreal project: make it, switch the plugin on, import the tables, run the tests inside Unreal | You, [first month](guides/first-month/README.md) then [build week 1](guides/build-weeks/weeks-01-04.md) | Everything |
| 2 | First real compile of the plugin. It has only ever been compiled against stand-ins in `Tools/unreal-stubs`, so expect errors here; [first build](guides/first-build.md) lists the likely ones | You run it, Claude fixes | Everything |
| 3 | Done: sunrise and sunset hours are in `DT_GameRules` | Claude (job 2) | Week 4, time passes |
| 4 | Done: the watering can's pour speed and the lamp's chain heights are in `DT_Equipment` | Claude (job 2) | Weeks 8 and 9 |
| 5 | Done: the plugin hands out the stash jar's 8 grams (`DaySim::StartingJar`) | Claude (job 4) | Week 11, the first sale on day 1 |
| 6 | The list of refused product names doesn't exist, and nothing checks a name | Claude (job 1) | Week 13, feature 10 can't pass its test |
| 7 | No C++ row types for the line, screen text, equipment and crafting tables | Claude (job 5) | Weeks 10 to 14, importing those tables |
| 8 | Price step, phone re-buzz and name length are only in the prototype's numbers | Claude (job 2) | Weeks 13 to 17 |
| 9 | Done: sleep, passing out and choosing the summary's lines are in the plugin (`Day/DayModel.h`) | Claude (job 4) | Weeks 20 and 21 |
| 10 | The nudge table `DT_Onboarding` doesn't exist | Claude (job 3) | Week 22 |
| 11 | Player 2 has no body of their own. Decided: the plain Unreal body that comes with the engine, for the two-player tests only. Easy to change later, since nothing else depends on it | Nobody; pick the plain body when the guide asks | Nothing now |

## Moment by moment

"Ready here" means in the repository. "Only you" is the hands-on editor work the guides walk you through. Every moment also needs its Unreal-side code (actors, abilities, widgets), which Claude writes during that build week and is not counted as missing.

| # | Moment | Ready here | Missing | Only you, in Unreal |
| --- | --- | --- | --- | --- |
| G | Groundwork | Rules, tests, nine tables to import, three tests written for Unreal's test window | The project itself; the shared event list in Unreal | Make the project, switch on the plugin, import the tables, run the tests, two-player spawn check |
| 1 | The studio and its closet | Layout with every size, door and chain models, door motions and sounds, the welcome note | Nothing | Block out the room from the layout, import door and chain, walk it in two windows |
| 2 | Pick up and use | Watering can, the look-at prompts, screen drawings | Nothing here; the ability code is week 3 work | Import the can, set up the use key, lay out the prompt, carry test |
| 3 | Time passes | Day length, wake and night hours, clock model and hands, lighting plan | Sunrise and sunset hours in the table (job 2) | Place the clock, wire the window light, the 2-minute-day test |
| 4 | One plant that changes every day | Plant rules and the 100-day test, one strain, starter kit rows, four plant models, pot, soil, seed sounds and motions | Nothing | Import the models, build the plant Blueprint, watch it grow |
| 5 | Plant health you can see | Stress and health in the rules, droop and colour built into the models | Nothing | The leaf material and the test key |
| 6 | Watering by hand | Drain, wilt, overwatering and slow recovery, all tested; can, tap, stream and puddle; pour sounds | Pour speed in the table (job 2) | The pour, the darkening soil, the dry and soaked tests |
| 7 | The lamp and its height | Burn and stretch rules, tested; lamp, hanger, notch sounds and motions | Start height and chain travel in the table (job 2) | Build the lamp Blueprint, then **Checkpoint A** with a first-time player |
| 8 | Harvest and trim by hand | Harvest and trim rules, tested; tray, scissors, bud; snip sounds | Number of cuts is only in the prototype (job 2) | Import the props, the hold-and-click trim |
| 9 | The scale and the bags | Weighing rules, bag sizes, scale, bags, stash jar model, scale screen, 8 grams set in `DT_GameRules` | Nothing here: `DaySim::StartingJar` fills the jar when a run starts | Lay out the scale screen, make one exact, one light and one heavy bag |
| 10 | Name your product | Name screen, prompt and refusal lines, the name's place in the save | The refused-names table and the check (job 1); a length limit, now `ProductNameMaxLength` 24 in `DT_GameRules`, to be passed to the check | Lay out the name screen, try a refused name |
| 11 | The phone buzzes with orders | Order rules, tested; every order text for three regulars; phone model, buzz, screens | Re-buzz timing in the table (job 2); the row type for the lines table (job 5) | Lay out the phone, accept and decline |
| 12 | Three regulars at the door | Lenny, Kai and Nadia as rows with what they pay and how much a light bag bothers them; hello, thanks and grumble lines; three bodies, knocks, cash | Nothing | Dress the visitor, the knock and hand-over, player 2 watching |
| 13 | Your price and one line of haggling | Haggle rules and each regular's limits; every haggle line; price and door screens | Price step in the table (job 2) | Lay out the price page, try a fair, a high and a silly price |
| 14 | The cash jar | Cash lives in the rules; jar model and fill; counting sounds | Nothing here; the "refuse cash from the player's side" test is week 18 work | Place the jar, three sales, then **Checkpoint B** |
| 15 | Weekly rent | Rent of 160 every 7 days, reminder and rent-taken texts, eviction line and screen drawing | Nothing | Lay out the eviction screen, run to day 7 rich and poor |
| 16 | End the day: summary, sleep and save | Save system, heavily tested; all 18 summary lines; summary, title and settings drawings; yawns; the mattress's "is coming at" line (added with this page) | Nothing here: sleep, passing out and line choosing are in `Day/DayModel.h`, and the pass-out hour is in the table | Lay out the summary, then sleep, quit and restart |
| 17 | Satisfying sounds | All six, 49 placeholder files in all, captions for each | Nothing | Drag them in, make the 14 MetaSounds, wire them, the sound-off test |
| + | [Nudges for a player who stalls](first-ten-minutes.md#nudges-for-a-player-who-stalls) | Every sound and motion; timings in the prototype | The `DT_Onboarding` table (job 3) | Wire each nudge in week 22 |

## Missing pieces, in the order they block

Each is a job another thread can take. None needs the editor.

1. **Refused product names.** A new table of blocked names, its row type, a data check and a server-side check that ignores case and spaces. Needed by week 13.
2. **Numbers that live only in the prototype. Done:** they are in `DT_GameRules`, `DT_Equipment` and `DT_RecipeSteps`, and product names stay 24 characters. The job was: Sunrise, sunset and pass-out hours, pour speed, lamp start height and travel, trim cuts, price step, name length (settle 16 or 24), phone re-buzz and the bag-text delay move from `Tools/prototype/tuning.csv` into the data tables, with their row types and checks. First needed by week 4.
3. **The nudge table.** `DT_Onboarding` with the eight steps from the first ten minutes. Needed by week 22.
4. **Game glue in the plugin. Done:** the stash jar's starting product, naming on the first own bag, phone re-buzz, sleep and passing out, and choosing the summary's money and plant lines are in `Plugins/FeloniousSim` as `Day/DayModel.h`, with tests, and `Tools/prototype/core/Game.cpp` calls them, so the browser game and the Unreal demo run the same rules. The job was: move them out of the prototype, where they existed only. First needed by week 11.
5. **Row types.** C++ row types for the tables that have none: lines, characters, story scenes, screen text, captions, soundscape, settings, equipment and the crafting tables. First needed by week 10.

## Notes for the guides

Passed to the thread checking the build week guides, not fixed here.

- Six props have no import step that names them: `SM_StarterKitBox`, `SM_Tap`, `SM_LightSwitch`, `SM_Outlet`, `SM_LampPlug`, `SM_CeilingBulb`. The two scissor halves are named only in the animation page.
- Most motion curves are reached only through "do the rest the same way" in the [animation page](animation/README.md).
- The first ten minutes has the counting sound play when the customer pays; week 22 wires it to holding the use key on the jar.
- Week 18 asks for a "count the jar" line in the lines table, but its own step uses `Jar_Count`, which already exists.
- The lamp hum the first ten minutes relies on sits in an optional part of the audio page.

## What this check could not see

- Anything inside Unreal: whether the plugin compiles against the real engine, whether models face the right way, whether tables import.
- What is inside the model, sound and picture files. Their names and places were checked, not their contents.
- Whether the guide steps are correct.
