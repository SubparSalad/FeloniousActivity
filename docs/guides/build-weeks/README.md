# Build weeks: hooking the game up in Unreal

These walkthroughs pick up where [your first month](../first-month/README.md) ends, and say click by click how to turn the simulation code into a game you can play: switch the plugin on, import the data tables and gray-box models, put each system on an actor, and wire it up in Blueprints.

- **Weeks 1 to 26** are [version one of the one-room demo](../../demo/one-room-demo.md), from groundwork to the fun check. That's stage 1.
- **Weeks 27 to 52** are [stage 2](../../roadmap.md#stage-2-heat-and-ai-cops): somebody's watching, the street outside, the case police build, and what happens after an arrest. Start them only when the fun check has passed.

> **Written ahead, not yet tried in the editor.** Every step here was written without Unreal to test it in. The C++ code underneath (the plant, selling, saving, trimming and bagging, heat, the hallway, the case file and what follows an arrest, in `Plugins/FeloniousSim`) passes its automated tests, but none of it has been built in Unreal yet, and the Unreal-side pieces each week asks Claude for don't exist yet. Menu names were checked against Epic's documentation for Unreal 5.8 and 5.9 where it says ([sources](#sources)). Expect the odd button to sit somewhere slightly different, and expect Claude to fix first-build errors. When a step doesn't match what you see, tell Claude what you do see, and fix the guide in the same pull request, so the next reader gets it right.

## The weeks

### Stage 1: version one

| Weeks | Walkthrough | You end it with |
| --- | --- | --- |
| 1 to 4 | [Groundwork, the studio, pick up and use, time](weeks-01-04.md) | The plugin on and the tables imported, a front door with a chain, a can you can use on things, and a clock that turns day into night |
| 5 to 9 | [The plant, its health, water and the lamp](weeks-05-09.md) | A plant that grows through its stages, shows how it's doing, needs watering and burns under a low lamp. **Checkpoint A** |
| 10 to 13 | [Harvest, the scale and the bags, and the name](weeks-10-13.md) | Trimmed buds in a tray, bags weighed by hand on the scale, and your product's name on every label |
| 14 to 18 | [The phone, the door, your price and the jar](weeks-14-18.md) | Orders by text, regulars knocking, one round of haggling, and a cash jar that fills. **Checkpoint B** |
| 19 to 22 | [Rent, the end of the day, saving and sounds](weeks-19-22.md) | Weekly rent, a day summary, sleeping and a save that survives a restart, and a sound for every action |
| 23 to 26 | [Tuning, the fun check and spare weeks](weeks-23-26.md) | Numbers tuned by playing, three testers, and a decision on what comes next |

### Stage 2: heat, police and what comes after

| Weeks | Walkthrough | You end it with |
| --- | --- | --- |
| 27 to 29 | [Somebody notices](weeks-27-29.md) | A room that gives you away: smell, light, noise and a power bill, and a curtain, a fan and a carbon filter to do something about it |
| 30 to 33 | [The peephole, the window and the neighbors](weeks-30-33.md) | A neighbor with a day of her own that you can learn through the peephole, and people who knock for other reasons than buying |
| 34 to 38 | [Close calls and the knock](weeks-34-38.md) | A knock from the police, thirty seconds to hide things, a stash under the floor, and a card that says what gave you away. **Demo version 2** |
| 39 to 43 | [Out of the front door](weeks-39-43.md) | The way from your bed to the bus stop, on foot |
| 44 to 47 | [The case against you](weeks-44-47.md) | A detective with a file, a deputy on the street, a warrant, and a search at six in the morning |
| 48 to 52 | [After the arrest](weeks-48-52.md) | Your photo, one guess, the file, three ways out, a week to take the case apart, and court. **Stage 2 done** |
| 53 and later | [Spare weeks: the rest of the arrest](weeks-53-and-later.md) | Only if there's time: the phone call, the questions, the cell, a week with surprises, days in county |

When something goes wrong in any week, [When it doesn't work](when-it-doesnt-work.md) has the checks that fix most problems: the plugin and the build, data tables, two-player bugs, Blueprints, screens and keys, the clock, the save, and the editor on Linux.

## Before week 1

Version one's build weeks start when the first month's checkpoint passes ([session 20](../first-month/week-4.md#session-20-month-checkpoint)):

- [ ] `main` has the Unreal project, the gray-box studio `L_Studio`, the player and the watering can you can pick up, and it builds
- [ ] Two players can walk the studio as a listen server
- [ ] `bash Tools/check-repo.sh` says *All clean* and `bash Tools/test-sim.sh` passes every test

If the first month took longer, that's fine. These weeks wait for it.

## Before week 27

The fun check comes first. If selling the first harvest isn't fun yet, police don't fix it. The [checklist is at the top of week 27](weeks-27-29.md#before-week-27).

**The dates.** These weeks fold demo version 2 into stage 2, as the [demo plan](../../demo/one-room-demo.md#later-versions) recommends. Weeks 27 to 38 are demo version 2's 12 weeks. Weeks 39 to 52 are the 14 that are left until month 15. The street is about four and a half weeks in the [town's build plan](../../world/README.md) and the arrest is four in [its smallest version](../../design/after-the-arrest.md#10-what-to-build-and-when), so there's no slack in them. If you're a month late by week 43, look at [what stage 2 can leave out](#if-stage-2-runs-late).

### If stage 2 runs late

Cut from the top of this list, not from the arrest at the end of it. Without that, getting caught is only an end screen, and stage 2's test is about what comes after.

1. The roof, the far end of the brick row, and the passers-by (weeks 42 and 43)
2. Hands that shake, and the rival's card (weeks 37 and 38)
3. The officer on foot (week 45). The case works without him: patrol cars already see the window

## How each week works

Every week has the same parts:

1. **Goal**, and what must already work before you start.
2. **Ask Claude.** A message to paste into Claude Code. It names the branch, the pieces Claude builds and the names to use, so the rest of the week's steps match. Use plan mode (Shift+Tab) first, as in [Working with Claude](../working-with-claude.md#the-loop-with-claude), and approve the plan only when you could explain it back.
3. **Your steps in the editor.** Placing, importing, dressing gray boxes and wiring Blueprints. These are yours, the same as in the first month: the editor sticks by doing it.
4. **What you should see** when it works.
5. **If it doesn't work.** The usual causes, most likely first.
6. **Done when.** The test from the [demo plan](../../demo/one-room-demo.md), as a checklist, with the two-player test and the network check below wherever anything is networked.
7. **Commits**, in the project's format.

Two plans sit behind every week, and the weeks follow them: the [screen design](../../ui/README.md) for every widget, key and caption, and the [multiplayer plan](../../multiplayer.md) for what the server keeps and what each player gets. For the screens, [Demo screens](../demo-screens/README.md) lists every piece to place, with each click spelled out. When a week and those plans disagree, the plans win: tell Claude, and fix the week in the same pull request.

Two more pages add detail the weeks don't spell out in full. The [studio layout](../../level/studio-layout.md) has the measured place of every prop, and the [first ten minutes](../../demo/first-ten-minutes.md#what-this-adds-to-the-build-order) lists what each feature needs so a new player can teach themselves the game, such as the soil that goes in before the seed, the drip when the pot is full, and the knock that repeats. Read your feature's row there before you start its week.

**When a Blueprint takes the place of a model.** In the first month you placed plain models in the room by hand: the door, the pot, the lamp, the scale and so on. The build weeks replace them one by one with Blueprints that do something. Each time you put a Blueprint in the room, use the place in the studio layout, and delete the hand-placed model of the same thing. Two of one thing in the same spot flicker, and the leftover one does nothing when you press E.

## Every feature's network check

From the [multiplayer plan](../../multiplayer.md#every-features-network-check), on top of the two-player test in [Testing your work](../testing-your-work.md#testing-with-two-players). Do it for each feature before you tick **Done when**:

1. Do it as the **client**, then as the **server**, then **both at once**.
2. Do it with **Network Emulation** set to the **Bad** profile.
3. Stop and play again: the client sees the same as the server from the first moment, before anything changes.
4. Look in the Output Log for *No owning connection* and *Accessed None*. Neither should be there.

**From week 9, one more:** play a day with a [session log](../../playtest/session-log.md) and run `bash Tools/replay-session.sh` on it. *The same plant, bags and cash as in the game* means everything you wired up this week reaches the simulation the way it should. If it names a line instead, give that line to Claude.

From stage 3 there's a fifth: join late, leave in the middle of the action, and rejoin.

A week is about 20 hours, as in the demo plan: weekday evenings of about 2 hours and two longer weekend days. The parts of each week are in the order to do them, and each one ends with something you can try. Stop at **Done when**, and carry anything unfinished into the next sitting rather than starting the next feature.

## Start every sitting the same way

1. With Unreal closed: `cd ~/Dev/FeloniousActivity` and `git pull`
2. `claude`, then tell it where you are:

   > I'm on build week 8 of docs/guides/build-weeks. Read that week and coach me through it. I'll do the editor steps myself.

3. Open the editor with `bash Tools/open-editor.sh` (or the app launcher), not by starting `UnrealEditor` directly, so it runs in X11 mode.

## End every sitting the same way

1. **File → Save All** (Ctrl+Shift+S), then close the editor.
2. `bash Tools/check-repo.sh`
3. Commit what works on the week's branch and push, as in [Saving your work](../saving-your-work.md). When the week's **Done when** passes, ask Claude to open the pull request, read it on GitHub, and merge it.

## The rules every week follows

These come from [CLAUDE.md](../../../CLAUDE.md). Each week's steps already obey them, and they're worth knowing so you can spot a step that doesn't.

- **The server decides.** Money, product, the plant and the clock live on the server, even in solo. Your PC asks ("water this pot"); the server checks and does it. In Blueprints that means the work happens after a **Switch Has Authority** node's **Authority** pin, or in an event that only the server runs, like the `On Used` event from week 2.
- **Rules in C++, looks in Blueprints.** Claude builds what decides; you build what shows it. Not sure which something is? [Blueprint or C++?](../blueprint-or-cpp.md) has six questions that settle it.
- **Numbers live in data tables.** If you find yourself typing a tuning number into a Blueprint (a price, a pour speed, a sunset hour), stop and ask Claude where it belongs in `Data/`. The CSV files in `Data/` are the source: edit them there, run `python3 Tools/check-data.py`, then right-click the table in Unreal and **Reimport**.
- **Slow simulation.** The plant and the money move once per in-game hour or minute, never every frame. Only looks (a clock hand, the sun, a door swinging) move smoothly, and only on each player's own PC.
- **Gray boxes.** Placeholder models and sounds from `SourceArt/` until the fun check. Don't spend an evening on looks.
- **One feature at a time, committed before the next.** Each week has its own branch. If a week goes badly, `main` still works.
- **Content rules.** Plants behave like real plants, but nothing in the game, these guides or a commit message reads as real-world instructions. See [content rules](../../content-rules.md).

## Names used in every week

The weeks build on each other, so they use the same names throughout. Where the first month let Claude choose a name, the guide says so: use whatever name your project has.

| Thing | Name | Made in |
| --- | --- | --- |
| The level | `L_Studio` in `Maps/` | First month, session 11 |
| The player | The Blueprint in `Characters/Player/`, called `BP_Player` here | First month, session 15 |
| The game mode | The Blueprint in `Core/`, called `BP_GameMode` here | First month, session 15 |
| Picking things up | The Interact ability from the first month, called `GA_Interact` here | First month, sessions 17 to 19 |
| The keys | `IA_Interact` (E), `IA_UseHeld` (left mouse), `IA_Adjust` (mouse wheel) and `IA_Pause` (Esc) in the room's mapping context, which the screen design calls `IMC_Room` | First month, then week 3 |
| The game state | `BP_GameState` in `Core/`. It holds the clock and, from week 14, the economy | Week 1 |
| The shared event list | **Post Game Event** and **On Game Event**, on the game event subsystem | Week 1 |
| Things you can use | The Blueprint Interface `BPI_Usable` in `Interaction/`: **Get Use Prompt**, which every PC can ask, and **On Used**, which only the server runs. Its actions are `Interact`, `HoldInteract`, `UseHeld`, `HoldUse`, `AdjustUp` and `AdjustDown` | Weeks 2 and 3 |
| The player controller | `BP_PlayerController` in `Core/`: one player's keys, cursor and screens. Use your project's own name if it has one already | [Shared pieces](../demo-screens/shared-pieces.md#part-2-your-player-controller), week 3 |
| The HUD | `WBP_HUD`, with `WBP_InteractPrompt` and `WBP_Captions`, in `UI/` | Week 3 |
| The clock | The **Game Clock** component on `BP_GameState` | Week 4 |
| The pot and plant | `BP_Plant` in `Growing/`, with the plugin's **Plant Growth** component | Weeks 5 and 6 |
| The grow lamp | `BP_GrowLamp` in `Growing/` | Week 9 |
| The trim tray | `BP_TrimTray` in `Growing/`, with the plugin's **Product Batch** component | Week 10 |
| The scale and bags | `BP_Scale` and `BP_Baggie` in `Products/` | Weeks 11 and 12 |
| The sim readout | `WBP_DebugSim` in `UI/`, a test overlay with the numbers players never see | Week 10 |
| The phone | `BP_Phone` in `UI/`, which raises `WBP_Phone` on the holder's screen | Week 14 |
| The front door | `BP_FrontDoor` in `Environment/Studio/` | Week 2 |
| The customer at the door | `BP_Visitor` in `Economy/` | Weeks 15 and 16 |
| The cash jar | `BP_CashJar` in `Economy/` | Week 18 |
| The mattress | `BP_Mattress` in `Environment/Studio/` | Weeks 20 and 21 |
| The end of a run | `WBP_EndCard` in `UI/` | Week 19 |
| The day summary and title screen | `WBP_DaySummary` and `WBP_TitleMenu` in `UI/`, and the level `L_Title` | Weeks 20 and 21 |
| The preset for demo version 2 | The `VersionTwo` rows in the rules tables. Version one's row stays as it is | Week 27 |
| Heat | The **Heat** component on `BP_GameState`, and the folder `Heat/` for everything about police and neighbors | Week 27 |
| Things for the room | The **Room Gear** component, `WBP_PhoneGear` and `BP_OwnedGear` | Week 28 |
| Little scenes | The story player, which reads `DT_StoryScenes` | Week 29 |
| People in the hallway | The **Hallway** component, `BP_HallPerson` with its children, and their **StateTrees**, `ST_…` | Weeks 31 to 33 |
| Looking through things | `BP_PeepSpot`: the peephole and the window | Week 30 |
| Hiding places | `BP_HideSpot`, and `BP_Floorboard` for the stash | Weeks 36 and 37 |
| The building and the street | `L_Hallway`, `L_Stairs`, `L_Halcyon_Front` and the other pieces, laid into `L_Studio` | Weeks 39 to 43 |
| The case | The case component on `BP_GameState`, and the preset `StageTwo` | Week 44 |
| The deputy on foot | `BP_Officer` with `ST_Patrol`, in `Heat/` | Week 45 |
| The jail | `L_Jail`, a set with no outside | Week 48 |
| What comes after an arrest | The custody component on `BP_GameState` | Week 49 |

Every other screen has its name in the [screen design's list](../../ui/README.md#the-screens). The data tables all go in `Content/FeloniousActivity/Data/` and keep their CSV file's name, such as `DT_PlantRules`. Folders and prefixes follow [Naming and folders](../naming-and-folders.md).

## Where the plugin's own notes fit

The simulation plugin has its own setup notes, written by the same project: [Felonious Sim](../../../Plugins/FeloniousSim/README.md) (the plant and selling, with a stand-in test for each) and [Saving](../../../Plugins/FeloniousSim/Saving.md). These walkthroughs use those steps and carry them further, into the real props. Two things to know:

- **The plugin goes on in week 1, before the plant needs it in week 5.** The clock in week 4 reads the day length from `DT_GameRules`, whose row type lives in the plugin, and the shared event list needs a home that both the game and the plugin can reach. Groundwork week, with no feature due, is also the calmest time to meet the plugin's first build errors.
- **The stand-in test actors are optional.** The plugin's notes test each system on a throwaway actor with its own test clock. Each week here says when that quick test is worth doing first.

## New words

The terms these weeks add, such as **game state**, **Switch Has Authority**, **row handle**, **RepNotify** and **dynamic material instance**, are in [Unreal words](../unreal-words.md#build-weeks). Stage 2's, such as **StateTree**, **nav mesh** and **level instance**, have [a list of their own](../unreal-words.md#build-weeks-27-to-52).

## Sources

The Unreal details were checked against Epic's documentation and forums in December 2026:

- [Unreal Engine 5.9 release notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) and the [5.9 release announcement](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274): nothing in them changes the steps here.
- [Data-driven gameplay](https://dev.epicgames.com/documentation/en-us/unreal-engine/data-driven-gameplay-elements-in-unreal-engine): importing a CSV as a data table, the row type, **Ignore Extra Fields**, **Ignore Missing Fields** and **Reimport**.
- [Using Gameplay Abilities](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-gameplay-abilities-in-unreal-engine): Net Execution Policy (Local Predicted, Local Only, Server Initiated, Server Only), and that only the server can give abilities.
- [Running automation tests](https://dev.epicgames.com/documentation/en-us/unreal-engine/run-automation-tests-in-unreal-engine): **Tools → Test Automation**, the **Automation** tab and **Start Tests**.
- [Sky Lights](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-lights-in-unreal-engine): **Real Time Capture** for a sky that changes with a moving sun.
- [Changing the Esc shortcut in Play](https://forums.unrealengine.com/t/directions-on-how-to-change-esc-key-from-stopping-play-world-pie-sie-w-screenshots/149300), and a [2026 thread](https://forums.unrealengine.com/t/project-wide-override-of-the-pie-stop-shortcut-from-escape-to-shift-escape/2744952) showing Esc still stops Play by default: why week 3 moves it to Shift+Esc.
- [Live Coding on Linux](https://forums.unrealengine.com/t/on-linux-how-can-you-compile-c-code-without-closing-the-editor/749959): still close the editor, build and reopen.
- Linux and Wayland: reports for [5.7](https://forums.unrealengine.com/t/unreal-editor-5-7-ui-interaction-is-broken-on-linux-for-3-month-already/2652325) and [5.8](https://forums.unrealengine.com/t/ue-5-8-1-linux-wayland-slate-mouse-hit-testing-uses-desktop-global-coordinates-on-offset-monitor/2747109) of mouse problems under Wayland, which is why the editor runs in X11 mode.

For stage 2, weeks 27 to 52:

- StateTree: the [overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-state-tree-in-unreal-engine), the [quick start](https://dev.epicgames.com/documentation/en-us/unreal-engine/statetree-quick-start-guide), the [AI component and its schema](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/StateTreeAIComponentSchema), [Send State Tree Event](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Gameplay/StateTree/SendStateTreeEvent?lang=en-US) and the [debugger](https://dev.epicgames.com/documentation/unreal-engine/statetree-debugger-quick-start-guide).
- Walking: [basic navigation](https://dev.epicgames.com/documentation/en-us/unreal-engine/basic-navigation-in-unreal-engine), the [resolution settings](https://dev.epicgames.com/documentation/en-us/unreal-engine/navigation-mesh-resolutions-user-guide), [Nav Modifier Volumes](https://dev.epicgames.com/documentation/en-us/unreal-engine/overview-of-how-to-modify-the-navigation-mesh-in-unreal-engine), and a thread on [stairs](https://forums.unrealengine.com/t/navmesh-volume-not-filling-up-stairs/367470).
- Building the street: [Level Instances and Packed Level Actors](https://dev.epicgames.com/documentation/en-us/unreal-engine/level-instancing-in-unreal-engine), [snapping](https://dev.epicgames.com/documentation/en-us/unreal-engine/actor-snapping-in-unreal-engine), [the Levels window](https://dev.epicgames.com/documentation/en-us/unreal-engine/managing-multiple-levels-in-unreal-engine), and [Max Draw Distance](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/LightComponent) for lights.
- The peephole and the photo: [Set View Target with Blend](https://dev.epicgames.com/documentation/en-us/unreal-engine/BlueprintAPI/Game/Player/SetViewTargetwithBlend), [post process materials](https://dev.epicgames.com/documentation/unreal-engine/post-process-materials-in-unreal-engine), a [bug report](https://forums.unrealengine.com/t/the-viewport-has-severe-rendering-issues-when-constrain-aspect-ratio-is-applied-and-a-post-process-material-is-affecting-the-scene-set-to-after-tonemapping-in-its-blendable-location/460355) that is why the peephole's camera isn't constrained, and [Capture Scene](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Rendering/SceneCapture/CaptureScene?lang=en-US) for one picture at a time.
- Going black: [Start Camera Fade](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/CameraFades/StartCameraFade?lang=en-US).

**What nobody could check without the editor:** how the StateTree editor names each menu on your version, how well characters take the Halcyon's stairs, whether the peephole's round picture looks right at every window size, and how many lights and people your card can take. Each of those has a step that tests it early in its week.
