# Build weeks 27 to 29: somebody notices

**By the end of week 29** the game keeps a list of everything somebody could have noticed about you, and the end of each day says in words how things look. You can order a fan, a filter and curtains, and each one does something. Smell reaches the hallway, light reaches the street, fans hum at night, and Ash notices each of them once, out loud. The electric bill climbs with the lamp.

This is where [stage 2](../../roadmap.md) starts. Its first 12 weeks are demo version 2, *Someone is watching*, and its test is one sentence: **a player who gets caught can say what gave them away.** Keep it in mind for every week here.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 23 to 26](weeks-23-26.md) · [Build weeks](README.md) · [Weeks 30 to 33 →](weeks-30-33.md)

---

## Before week 27

- [ ] The [fun check](weeks-23-26.md#week-24-the-fun-check) passed, and the roadmap says version 2 is next. If you chose a different order there, do that first: these weeks wait
- [ ] Weeks 1 to 26 are merged, `main` builds, and `bash Tools/check-repo.sh` says *All clean*
- [ ] Version one has its tag on GitHub, so you can always go back to the build your testers liked
- [ ] You've read [People at the door](../../demo/people-at-the-door.md) and [What version two needs](../../story/demo-story.md#what-version-two-needs) once. About half an hour. They're the story of the next 12 weeks

**Your version one save won't carry on.** A run keeps the rules it started with, and version two starts with new ones. Press **New run** once at the start of week 27. Your tagged build keeps its own save.

---

## Week 27: The list of what people noticed

*Ideas #6 and #230.*

**Goal:** the game keeps a list of everything somebody noticed, and every entry fades. It's called heat. You never see the number. The end-of-day summary says in words how things look and what happened today.

**Before you start:** the list above. Branch `mcp/heat`.

### How heat works

The sums are written and tested already ([how heat works](../../../Plugins/FeloniousSim/README.md#how-heat-works-in-short)). What's missing is the piece that connects them to your room.

| Piece | What it does | Where it runs |
| --- | --- | --- |
| **A mark** | One thing somebody noticed: what it was, how much it added, when. It fades over the days in `DT_HeatEvents` | Server only |
| **Heat** | All the marks left, added up | Server only. No player's PC is ever sent it |
| **A level** | Calm, Noticed, People are talking, Watched, Police at the door, Raided. Each row of `DT_HeatLevels` says where it starts | Players get its name in the day summary, nowhere else |
| **A response** | Every morning the level may set off one thing that day: a comment, a notice, a car, a knock | The server picks it. Weeks 34 to 38 make each one happen |

So nothing you build this week shows on the screen while you play. You'll test it with the sim readout and the summary.

### Part 1: Ask Claude for the heat component

1. Paste:

   > Build week 27 of docs/guides/build-weeks, part 1. Follow "Heat in Unreal" in Plugins/FeloniousSim/README.md and docs/multiplayer.md's version 2 heat part.
   >
   > First, the rules row. Add a VersionTwo row to Data/Core/DT_GameRules.csv: a copy of VersionOne with DemoVersion 2, RealMinutesPerGameDay 24 and DoorWaitMinutes 60, the same two numbers as FullDemo, because the police knock in DT_HallVisits is timed for that day length. Add the matching row to Data/Character/DT_CreatorRules.csv. Leave VersionOne alone, and make Tools/check-data.py hold VersionTwo to the same "None" columns as the other two demo rows.
   >
   > Then a server-only Heat component in the FeloniousSim plugin for BP_GameState, with these in its Details: Game Rules, Heat Events, Heat Levels, Heat Rules, and Save And Load (section 40, with BuildHeatData as HeatSaveSections.h asks). It ticks HeatSim once for every in-game hour the clock passes, including each hour skipped by sleeping, in order. A save with no heat yet, or with heat that can't be read, starts it with SaveSim::HeatWhenMissing and the save's clock minute (Saving.md, "Heat in the save"), never the two-argument HeatSim::NewHeat, which is day 1. It hears VisitorArrived and SaleCompleted from the Economy and records them, new faces and visits after ten included. Give it a Record Heat Event node (a DT_HeatEvents row and how many times), a Set Conditions node that week 29 fills, and an event for each day's response. Send Heat.Noticed plus the row name on the shared event list the first time each cause adds anything. Turn on only what DemoVersion 2 allows.
   >
   > No client ever gets heat, a mark or the level's number. The Day Ended data gets the level's DisplayName, whether it rose or fell since yesterday, today's heat events as row names with their hour, and today's close calls. Take the day's heat from the log HeatSim's hour report hands over when midnight passes (bDayEnded and Yesterday), which holds the hours slept that morning too, not from the log of the day in progress. HeatSim hands it over once and doesn't keep it, so save it with the rest of the finished day's card, or closing the game after midnight loses its heat lines. It travels the way the card's other numbers do (docs/ui/README.md screen 8), so a guest's card never shows the day before.
   >
   > For testing, add console commands that work only on the server and not in a shipping build: fa.HeatEvent with a row name and a count, fa.HeatPlay with a response name such as NeighborComment, and fa.HeatReset, which clears heat at the run's current time. Make each one a FeloniousDebug::FCommand (Public/Debug/DebugRoom.h) in the heat system's own debug file. Show heat, the level and the top five causes in WBP_DebugSim, in the server's window only. Add a test under FeloniousActivity, break the feature once to show me the test fails, and put it back. Tell me what's left for me.

2. Read the plan. Ask: *"What does a client's PC know about heat after this?"* The answer should be: nothing until the day ends, and then only words.

### Part 2: Your parts

1. **Import three tables** into `Content/FeloniousActivity/Data`, as in [week 1](weeks-01-04.md#part-4-wire-in-the-data-tables): **Import** → pick the CSV → **Import As: DataTable** → the row type.

   | CSV | Row type |
   | --- | --- |
   | `Data/Heat/DT_HeatEvents.csv` | **HeatEventRow** |
   | `Data/Heat/DT_HeatLevels.csv` | **HeatLevelRow** |
   | `Data/Heat/DT_HeatRules.csv` | **HeatRulesRow** |

2. **Reimport `DT_GameRules`** (right-click → **Reimport**). Open it: there's a `VersionTwo` row with **Demo Version** 2.
3. **Put the component on.** Open `BP_GameState`, click **Add**, search `Heat`, and add it. In its Details:
   - **Game Rules:** `DT_GameRules`, row `VersionTwo`
   - **Heat Events**, **Heat Levels**: the two tables
   - **Heat Rules:** `DT_HeatRules`, row `Demo`
   - Tick **Save And Load**
4. **Switch the game to version two.** Still in `BP_GameState`: click **Game Clock** and set the **Game Rules** row to `VersionTwo`. Click **Economy** and do the same. Set Economy's **Seed** to `1` again while you build. **Compile** and **Save**.
5. Press **Play**, open the pause menu, quit to the title and press **New run**.

A day is now 24 real minutes at normal speed. For testing, set `RealMinutesPerGameDay` in the `VersionTwo` row to `2`, check, reimport, as you did with version one. Put it back to `24` before you commit.

### Part 3: The summary says how things look

1. Open `WBP_DaySummary`. You're adding the parts in [the picture for version 2](../../ui/README.md#version-2-someone-is-watching) (the second one, *End of the day with heat*).
2. Drag a **Vertical Box** from the **Palette** onto the box in the **Hierarchy** that holds the two number cards, so it lands below them. Name it `HeatBox`.
3. Into `HeatBox`, drag three `WBP_Text`: name them `HeatLevel`, `HeatChange` and `HeatNothing`. Tick **Is Variable** for each. Then drag in a **Vertical Box** named `HeatEvents`, and another named `CloseCalls`, and tick **Is Variable** on both.
4. Tell Claude the names, and ask:

   > In WBP_DaySummary, fill my new pieces from the Day Ended data, once, when it opens. HeatLevel is the level's DisplayName. HeatChange is the narrator's Summary_HeatRose or Summary_HeatFell line, hidden when the level didn't change. HeatEvents gets one WBP_Text per heat event of the day, its DisplayName and its hour, biggest first, at most five. CloseCalls gets the Summary_ line of each close call, in its own box, hidden when there are none. HeatNothing shows a row of DT_ScreenText when nobody noticed anything today. Never a number.

5. If `HeatNothing`'s row doesn't exist yet, Claude adds it to `Data/UI/DT_ScreenText.csv`. Reimport `DT_ScreenText`.

### Part 4: Test it

1. Play with the 2-minute day. Open the sim readout in the server window. Heat is 0 and the level is Calm.
2. Sell Lenny his bag. The readout shows two marks: `SaleAtDoor`, and `NewFaceAtDoor` because it's his first visit.
3. Sleep. The summary says **Calm**, and lists both in words, such as *A sale at your door, 6 PM*. There's no number anywhere.
4. **Make it worse on purpose.** Press the console key (the one above Tab), type `fa.HeatEvent UndercoverSale 1`, and press Enter. Heat jumps to about 28 in the readout and the level says *Noticed*. Sleep: the summary says it rose.
5. **Watch it fade.** `fa.SkipHours 48`. The sale's own mark has shrunk. The undercover one barely moved: it takes 30 days.
6. **A long sleep counts every hour.** `fa.SkipHours 8` in one go and eight single hours should leave the readout on the same number. That's what your test checks too.
7. **Save it.** Stop, Play, **Continue**: the same marks, the same level.
8. **Two players:** the client's window has no heat in its readout. Both see the same summary. Then type `fa.HeatEvent UndercoverSale 1` in the **client's** window: nothing happens.
9. `fa.HeatReset` puts it back to 0.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Heat stays at 0 whatever you do | Is the **Game Rules** row on the Heat component `VersionTwo`? On `VersionOne` it's switched off on purpose |
| The days are still 15 minutes long | The Game Clock has its own **Game Rules** row. Change it there too |
| Red text about a table at the top left | One of the three tables isn't picked in the Heat component's Details |
| Heat goes up for each sale but never for new faces | You carried on an old run where Lenny isn't new. Press **New run** |
| The two ways of skipping 8 hours differ | The component is jumping instead of walking through each hour. Tell Claude both numbers |
| The summary is empty where heat should be | The names in Part 3 must match exactly, and **Is Variable** must be ticked on each |

**Done when:**

- [ ] A sale adds marks in the server's readout, and they fade over the days
- [ ] The summary says the level, whether it rose or fell, and what happened, in words only
- [ ] The client's window never shows heat, and the client can't add any
- [ ] Heat survives Stop and Play
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: the building starts to notice what you do`, `feature: the day summary says how things look`, `tools: console commands for testing heat`.

---

## Week 28: A fan, a filter, curtains and a lock

*Ideas #14 and #231.*

**Goal:** you can buy six things for the room, and they arrive the next morning. A clip fan and a filter kit for the closet, curtains for the window, a deadbolt and a peephole for the door, and a pry bar for later. Each one shows up in its place.

**Before you start:** week 27 is merged. Branch `mcp/room-gear`.

> **A gap in the design, filled in simply.** The things and their prices are in `DT_Equipment` for version 2, but the delivery driver who brings them (#294) and the shop that sells them only arrive in version 4. Until then this week uses a stand-in: a page on the phone, and a box just inside your door the next morning. Nobody knocks and nobody sees you. When Emmett arrives in version 4, he takes over the box and the page stays.

### Part 1: Ask Claude for the shop page

1. Paste:

   > Build week 28 of docs/guides/build-weeks, part 1: a stand-in for buying gear until version 4's delivery driver. On the server, a Room Gear component on BP_GameState holds what we own. Request Order Gear, a server-checked node, takes a DT_Equipment row: it must be sold Online, at or below DemoVersion, AvailableFromDay reached, not owned already and affordable. It takes PriceUSD out of the jar as one save action, so the day summary counts it as money out, and marks it as arriving at 7 the next morning. Then BP_GearBox appears at Spot_NoteDrop. Opening it (hold E) makes everything in it owned. Save what's owned and what's on its way in a new section with its version, tests and fixture folder.
   >
   > Every PC gets the list of owned rows and an On Gear Changed event, so my Blueprints can show or hide a thing. Give me an Is Gear Owned node that works on every PC. Add a page to WBP_Phone called WBP_PhoneGear: a button for it on the home page, and one WBP_PhoneGearRow per thing with its name, price and one line from DT_Equipment's Notes rewritten for players as rows of DT_ScreenText. The button is grey with a reason when it can't be bought. Leave the layout to me.
   >
   > Turn gear into numbers for the rest of the week: a function on the server that lists every running machine's NoiseDb and PowerWatts, and every owned thing's SmellReductionPercent, from DT_Equipment. No tuning number in a Blueprint. For testing, add one console command, fa.GiveGear with a DT_Equipment row, as a FeloniousDebug::FCommand (Public/Debug/DebugRoom.h) in its own file. fa.Cash already exists and sets the jar, so don't make another. Add a test, break it once, put it back. Tell me what's left for me.

2. When it builds, reimport `DT_ScreenText`.

### Part 2: The phone page

1. Open `WBP_PhoneGear`. It has the same shape as the messages page, so copy what works: open `WBP_PhoneThread`, select its **Scroll Box**, press **Ctrl+C**, go back and press **Ctrl+V** onto your page's top box. Rename it `GearList` and tick **Is Variable**.
2. Open `WBP_PhoneGearRow`. Lay it out as one row: a `WBP_Text` named `GearName` with **Size: Fill**, a `WBP_Text` named `GearPrice` with the big role, and a `WBP_Button` named `Buy`. Under the row, a `WBP_Text` named `GearLine` with **Wrap** on.
3. Open `WBP_PhoneHome` and drag in one more button, `GearApp`, with the label `Things for the room`. Ask Claude to connect it if it isn't already.
4. Play, pick up the phone, open the page. All six are there. With $60 in the jar, the filter kit is grey and says why.

### Part 3: Put the things in the room

The models are ready, and [Later props in the studio](../../level/later-props.md) has every place, measured. Do its [How to use it](../../level/later-props.md#how-to-use-it) steps 1 to 4 for these rows of its [version 2 table](../../level/later-props.md#version-2):

| What you own | Actors |
| --- | --- |
| `Fan_Clip` | `ClipFan`, `ClipFan_Blades` |
| `Exhaust_FilterKit` | `CarbonFilter`, `ExhaustFan`, `Duct`, `DuctGrille` |
| `Curtains_Blackout` | `CurtainRod`, `Curtain_East`, `Curtain_West` |
| always | `Window_Frame`, `Window_Sash`, `SmokeAlarm`, `TrashCan` |

The door's parts (peephole and deadbolt) go inside `BP_FrontDoor` instead: do [The door's parts](../../level/later-props.md#the-doors-parts), all six steps.

Then make them come and go with what you own:

1. **One Blueprint for a thing you own.** In `Environment/Studio`, right-click → **Blueprint Class → Actor**, name it `BP_OwnedGear`. Give it a **Static Mesh** component `Mesh`, and two variables, both **Instance Editable** (the eye): `GearRow` (Name) and `Mesh Asset` (Static Mesh, Object Reference).
2. In its **Construction Script**: **Set Static Mesh** on `Mesh` with `Mesh Asset`, so you see it in the editor.
3. Add a function `ShowIfOwned`: **Is Gear Owned** with `GearRow` → **Set Hidden in Game** on `Mesh` with the opposite (a **NOT Boolean** between), and **Set Collision Enabled**: **Query and Physics** when owned, **No Collision** when not (a **Select** node).
4. **Event BeginPlay:** call `ShowIfOwned`. Then get the game state's **Room Gear**, drag off it, **Bind Event to On Gear Changed**, and call `ShowIfOwned` from that event too. No Switch Has Authority: this is only a look, and every PC does it for itself.
5. **Swap them in.** For each actor in the table's first three rows: note its Location, Yaw and Scale, delete it, drag in a `BP_OwnedGear`, type the same numbers, and set `GearRow` and `Mesh Asset`. Rename it to the name in the table.
6. **The door's parts** do the same inside `BP_FrontDoor`: a function `ShowDoorGear` that hides `DoorViewer` unless `Peephole` is owned, and the three deadbolt pieces unless `Lock_Deadbolt` is.
7. **Spin the blades.** Open `BP_OwnedGear`, add a **Rotating Movement** component, and set its **Rotation Rate** to 0, 0, 0. For the one placed as `ClipFan_Blades`, select it in the level, click the component in **Details**, and type `720` in the second box (**Y**, the thin way through the blades). If it tumbles end over end, try the first box. A shake of the whole fan is worth adding too: a deaf player can only see that it's running.
8. **Curtains are a choice, not a switch.** Give the curtains a **BPI_Usable** of their own: make a child of `BP_OwnedGear`, `BP_Curtains`, with **Get Use Prompt** verb `Draw` or `Open`, action `Interact`. Ask Claude for a saved RepNotify `bDrawn` that starts drawn and that only the server changes. Its OnRep swaps both meshes on every PC, the host's too: `SM_Curtain_Open` when it's off. A plain replicated variable would open the curtains in the host's window only.
9. **The deadbolt** starts locked and stays locked in version two: turn `Deadbolt_Turn` 90 around Y and slide `DeadboltBolt` 2.5 along X, as the table says. Locking and unlocking by hand waits until something comes through the door (#154, not written yet).

### Part 4: Test it

1. Give yourself the money: `fa.Cash 300` puts exactly $300 in the jar.
2. Order the clip fan and the curtains. The jar drops by both prices. Nothing arrives today.
3. Sleep. In the morning a box is by the door. Hold E: the fan is on the shelf, blades turning, and the curtains hang at the window.
4. Order something twice: the button is grey and says you own it.
5. Stop, Play, **Continue**: everything is still there. Order something, Stop *before* the morning, Continue, sleep: it still arrives.
6. **Two players:** the client orders, the host opens the box. Both see the thing appear at the same moment. Order the same thing from both windows at once: you pay once.
7. Look at your day summary: what you spent is in **Money out**.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| A prop shows for the host only | `ShowIfOwned` isn't bound on BeginPlay in every window, or a Switch Has Authority crept in |
| Two fans in the same place | The plain model from step 1 of the props page is still there. Delete it |
| You bump into curtains you don't own | Collision is still on while hidden. That's the **Select** in step 3 |
| The box is stuck in the door | `Spot_NoteDrop` is a place for notes, and the box may be bigger. Move the box's mesh up and in a little inside its Blueprint, not the spot |
| The door's new parts don't swing | They aren't children of `Door`. Drag them onto it in the Components panel |

**Done when:**

- [ ] Six things can be ordered, paid from the jar, and arrive the next morning, once each
- [ ] Each shows in its place, in every window, and after a reload
- [ ] Two players ordering the same thing at once pay for one
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `art: the version 2 props are in the room`, `feature: order a fan, a filter, curtains, a lock and a peephole`, `feature: what you own shows up in the room and is saved`.

---

## Week 29: Smell, light, noise and the electric bill

*Ideas #231, #14, #234 and #287.*

**Goal:** the closet leaks. Smell gets into the hallway unless something stops it, a lit closet shows from the street at night, machines hum through the wall after ten, and the power bill follows the lamp. The first time each happens, Ash says so. From now on, leaving the closet open costs you something.

**Before you start:** week 28 is merged. Branch `mcp/leaks`.

### How the leaks work

Every in-game hour the server works out three numbers for the room and hands them to heat:

| Leak | Starts as | Cut by | Counts |
| --- | --- | --- | --- |
| **Smell in the hallway** | The plant's own smell, 0 to 10, from **Plant Growth**'s **On Smell** | A shut closet door (a little), then the filter kit (a lot), each by its `SmellReductionPercent` | Every hour |
| **Light from the street** | A lamp that's on, and a closet that can be seen from the window | Drawn curtains | At night only |
| **Noise** | Every running machine, added up the way sound really adds up | Nothing yet | At night, above `NightNoiseLimitDb` in `DT_GameRules` |

One clip fan at night is fine. A clip fan and the exhaust fan together are 36 dB, which is still under the limit of 40. It's there for later, when there are more.

### Part 1: Ask Claude for the leaks and the bill

1. Paste:

   > Build week 29 of docs/guides/build-weeks, part 1. Each in-game hour, on the server, fill the Heat component's Set Conditions from the real room: the smell of every BP_Plant through SmellReachingHallway, with the shut closet door (ClosetSpot's SmellReductionPercent in DT_Equipment) and the filter kit if it's owned; LightLeak from the lamp, whether the closet door is open and whether the curtains are drawn; and CombinedNoiseDb of the running gear. Make one server function, Get Room Readings, that returns smell in the room, smell in the hallway, the light leak and the noise, because the inspection, the knock and the signs in later weeks all need the same answer. Show the readings in WBP_DebugSim, in the server's window.
   >
   > Then the electricity bill: DT_Bills' Electricity row is priced by the unit, and EconomyDataRows.cpp refuses that until it's written. Add the meter (kWh from every running machine's PowerWatts for the hours it ran, on top of UnitsPerDay for normal living), the weekly bill paid from the jar like rent, RecordPowerBill, and Power.Bill.High with the values the Pruitt_PowerBill scene's {PowerIncrease} and {PowerCharge} tokens need. Save the meter. Update the simulated week in the tests so the balance numbers include it, and show me what it does to the first rent.
   >
   > Then a server-side story player for DT_StoryScenes, following "How scenes play" in Data/Story/README.md: StartsOn, Day, OnlyIf read before any scene plays, Next, choices, events, once per run, saved. It sends each line to the widget its Channel names in docs/ui/README.md: Thought as italics through WBP_Captions, Text into the phone log, Note as a BP_Note at Spot_NoteDrop, Door as a caption. Door and Text choices reuse WBP_DoorChoices and the phone's thread. The first answer from any player stands. Only scenes at or below DemoVersion play. Move the welcome note onto it. Add the console commands fa.Scene and fa.StoryFlag. Tests for all three, each broken once. Tell me what's left for me.

   That's three jobs in one message. If Claude's plan looks too big for one sitting, say: *"Do the leaks first, stop, and let me test."* Then the bill, then the story player.

2. Reimport the tables Claude changed.

### Part 2: Your parts

1. **Rows for later scenes.** Import nothing new: `DT_StoryScenes` is in from [week 18](weeks-14-18.md#part-2-count-it-and-read-the-welcome-note). Right-click it → **Reimport**, so version 2's scenes are in it.
2. **The caption for a thought.** Open `WBP_Captions`. Thoughts are Ash's own words, in italics, with no name in front. If Claude's code sets the text's **Role** or **Font** for `Thought`, check it looks different from a door line on the screen. If your font has no italic, use the muted color instead, and tell Claude.
3. **The closet door has a job now.** Nothing to wire: `BP_ClosetDoor`'s `bOpen` is what Claude reads. But stand in the middle of the room at night with the closet open and the lamp on. The lamp's color should be on every wall. If it isn't, turn up the lamp's **Attenuation Radius** in `BP_GrowLamp` to about 600, so the player can *see* why the street can.
4. **The trash can takes plant waste.** `TrashCan` is in the room from week 28. Make it a Blueprint, `BP_TrashCan`, with **BPI_Usable**: verb `Throw away`, action `UseHeld`, only while you hold the trim or an empty soil bag. Ask Claude:

   > BP_TrashCan in Environment/Studio: Throw away puts held trim or an empty soil bag in the can on the server. Holding E on the full can takes the bag down to the building's bin, off screen, with a caption that asks nothing. If the bag has trim or soil in it, record GrowWasteInTrash once, through CraftTrail's PutInBin and ApplyHeat so it's never counted twice. Left in the room, trim adds nothing. Make trimming leave one trim item worth throwing away. Save it.

### Part 3: Test it

Use the 2-minute day and the server's readout. `fa.GiveGear` with a row name, such as `fa.GiveGear Exhaust_FilterKit`, saves you a night's wait for a box.

1. **Smell.** With a flowering plant and the closet **open**, the hallway number climbs. Shut the door: it drops a little, because the door is thin. Order the filter kit: now it drops to about a fifth.
2. **The first sign.** The first hour the smell gets out, Ash says: *The whole apartment smells like the closet now. The hallway probably does too.* It never plays again in this run.
3. **Light.** At night, lamp on, closet open, curtains open: `LightLeakHour` marks appear each hour, and once, the thought about the fish tank. Draw the curtains: the marks stop.
4. **Noise.** Two fans stay under the limit, so lower the limit to test it: set `NightNoiseLimitDb` in the `VersionTwo` row to `30`, check, reimport, and play a night with both fans running. The thought about the fan plays once. Put it back to `40`.
5. **The bill.** Play to the end of day 7. Rent and electricity both come out of the jar, and the summary lists both. Normal living alone costs about $13 a week. If the lamp has been on all week, MGMT texts you in capitals about a tanning salon, and gives you two answers. Pick one: his reply follows, and a charge is added.
6. **The trash.** Trim a plant, throw the trim in the can, take the bag down. In a moment MGMT texts the whole building about plant clippings.
7. **Shut everything and wait.** Filter on, closet shut, curtains drawn: over a few days the readout falls back to Calm by itself. That's the player's answer to everything in version two.
8. **Two players:** a thought shows in both windows. A text's two answers show for whoever holds the phone, and the first answer stands. Stop and play again: nothing plays a second time.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The hallway smell is always 0 | Is the plant flowering? Seedlings barely smell. Check **On Smell** fires: print it once |
| Shutting the closet changes nothing | The closet is a child of the front door. Claude may be reading `BP_FrontDoor` by class and finding the wrong one |
| A thought plays every hour | The story player isn't saving that the scene has played, or a scene is started by name instead of by its event |
| Two thoughts on top of each other | They should queue. Tell Claude: captions wait their turn, five seconds each |
| Red text about bills by the unit | The bill's code isn't in this build yet. That's Part 1's second half |
| The first rent became impossible | Good, you found it now. It's a number: the lamp's hours or `DT_Bills`. Do a `balance:` commit as in [week 23](weeks-23-26.md#the-knobs) |

**Done when:**

- [ ] Smell, light and noise each add heat, and a shut door, a filter and curtains each stop their own
- [ ] The first time each happens, Ash says one line, once per run
- [ ] The electric bill comes out weekly, is on the summary, and MGMT texts you when it's high
- [ ] Grow waste in the building's bin gets a text to everyone
- [ ] An empty, shut, dark room cools down to Calm on its own
- [ ] It passes [every feature's network check](README.md#every-features-network-check), and `bash Tools/replay-session.sh` still agrees with a day you played

**Commits:** `feature: smell, light and fan noise leave the apartment`, `feature: an electric bill that follows the lamp`, `feature: story scenes start from what happens`, `feature: plant waste in the bin gets noticed`. Then tick **Weeks 27 to 29** on the [roadmap](../../roadmap.md).

---

[← Weeks 23 to 26](weeks-23-26.md) · [Build weeks](README.md) · [Weeks 30 to 33: the peephole, the window and the neighbors →](weeks-30-33.md)
