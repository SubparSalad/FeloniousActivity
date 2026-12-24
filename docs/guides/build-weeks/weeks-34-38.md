# Build weeks 34 to 38: close calls and the knock

**By the end of week 38** demo version 2 is done. The neighbors say what they've noticed, the landlord brings an inspector, patrol cars pass more often as things heat up, and one evening there are three hard knocks and thirty seconds to hide. If it goes wrong, the game tells you what gave you away.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 30 to 33](weeks-30-33.md) · [Build weeks](README.md) · [Weeks 39 to 43 →](weeks-39-43.md)

---

## Week 34: The neighbors talk

*Ideas #165, #156 and #302.*

**Goal:** when heat climbs a little, Doreen says why. If she likes you she knocks, and if she doesn't she writes. Too many visitors in a day gets a visit of its own. When people are talking, a notice and a police flyer come under the door.

**Before you start:** weeks 30 to 33 are merged. Branch `mcp/neighbors-talk`.

### How a warning reaches you

Heat never talks. It picks one response each morning, and a person brings it:

| Heat's response | Who comes | What you get |
| --- | --- | --- |
| **NeighborComment** (Noticed) | Doreen, about 2:30 to 3:30 p.m. | One line about the biggest thing a neighbor noticed: at the door if she's friendly, on a note if not |
| **InspectionNotice** (People are talking) | Mr. Pruitt before 8:30 a.m., then a flyer an hour or two later | The notice says which day. The flyer has a tip line on it |
| **PatrolSlowsDown** (Watched) | Nobody. A car, at about 4 p.m. | Week 36 |
| **PoliceKnock** (Police at the door) | Deputy Coombs, in the evening | Week 37 |
| **WarningEnding** (Raided) | More than one deputy | Week 38 |

So every warning says *what* was noticed, which is version two's whole test.

### Part 1: Ask Claude for the visits

1. Paste:

   > Build week 34 of docs/guides/build-weeks. In the Hallway component, plan visits for three more causes: NeighborComment and InspectionNotice from the Heat component's response events, and ExtraVisitor the first time Heat.Noticed.ExtraVisitor fires. Follow "How heat plays" in Data/Story/README.md. Doreen's Comment_ line is the one for TopCausesNoticedBy with the neighbor as witness; at the door when Story.Doreen.Friendly is set, as a note when it isn't. The first ExtraVisitor plays Doreen_VisitorsWarm or Doreen_Warning by the same flag, with {VisitorsToday} counted from the economy's knocks only.
   >
   > Notes from people use BP_Note at Spot_NoteDrop, and the person walks to the door, bends, and walks off: a Leave Note task for ST_Visitor, picked when the row's WaitMinutes is 0. If she's friendly but her scene can't play because nobody opened, she leaves the note version instead. InspectionNotice fires Building.Inspection.Announced and Heat.Tipline.Posted, and {InspectionDay} is Heat's InspectionDay. The summary gets its Summary_ line for the response. Then tell me what's left for me.

2. In `ST_Visitor`, add a state `Leaving A Note` with Claude's **Leave Note** task: **On State Completed** → `Walking Off`. Its **Enter Condition** is Claude's "this visit is a note". Drag it between `Walking In` and `Knocking`. The **Next Selectable State** arrow out of `Walking In` tries the boxes from the top, so a note is left before anybody thinks of knocking.

### Part 2: The papers

1. **Papers for `BP_Note`.** Import `SourceArt/Environment/Papers/` into `Content/FeloniousActivity/Environment/Papers`. In `BP_Note`, add a variable `Look` (Name, **Instance Editable**, **Expose on Spawn**), and in the **Construction Script** set the mesh from it: `Mgmt` and `Flyer` use `SM_Paper_Letter`, `Doreen` uses `SM_Paper_Note`, `Card` uses `SM_Paper_BusinessCard` and `Rival` uses `SM_Paper_Card`. The words show when you pick it up, so a plain tint for each is enough. Claude's task sets `Look` from who's leaving it.
2. **`WBP_NoteView` follows it.** Doreen's in Caveat Brush, the typed ones in JetBrains Mono, as [the style guide](../../look/visual-style.md#fonts) says.
3. **The circled line.** If Doreen is cold, someone has drawn a pen circle around FREQUENT SHORT VISITS on the flyer. Add an **Image** on top of the text, a hand-drawn ring, shown only when `Story.Doreen.Hostile` is set. Ask Claude to send that yes or no along with the note, because the story's flags live on the server. It's the smallest joke in the demo and the best one.
4. The dropped notes pile up. Look at a note and hold E to throw it in the can, as with the trim.

### Part 3: Test it

1. `fa.StoryFlag Story.Doreen.Friendly 1`, then `fa.HeatEvent SmellLeak 6` and `fa.HeatPlay NeighborComment`. At about 2:30 p.m. she knocks three times and says something about the smell.
2. Clear her flag, set `Story.Doreen.Cold`, and do it again: the same thing arrives as a note.
3. **A crowd.** Open the door to more customers in one day than `MaxVisitorsPerDay` in `DT_GameRules` allows. The first extra one brings Doreen, and she has counted right.
4. `fa.HeatPlay InspectionNotice`. Next morning: Mr. Pruitt's notice, and an hour or two later the flyer.
5. Don't open the door to friendly Doreen. She writes it down instead.
6. **Two players:** one picks up a note. The other sees it in their hand, and can read it after them.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| She talks about something you never did | The comment is reading the top cause of everyone, not the ones a neighbor notices |
| She comes every day | A response has a chance per day in `DT_HeatLevels`. `Noticed` is 0.5: about every other day while it lasts |
| A note about visitors with `{VisitorsToday}` showing | The token isn't filled. Tell Claude which one |
| The flyer comes before the notice | Both start from one response. The times are in `DT_HallVisits`: check you reimported it |

**Done when:**

- [ ] The same cause makes a friendly Doreen talk and a cold one write
- [ ] Too many visitors brings her once, with the right number
- [ ] The notice gives a date two days ahead, and the flyer follows it
- [ ] Doreen, Mr. Pruitt and the notes never count as visitors for heat: check in the readout
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: Doreen tells you what she's noticed`, `feature: an inspection notice and a sheriff's flyer under the door`.

---

## Week 35: The inspection, and a leak

*Ideas #300 and #299.*

**Goal:** two days after the notice, at ten sharp, Mr. Pruitt and Ms. Varga come in and look at the smoke alarm, the sink and the closet. You had two days to make the apartment boring. And when a pipe bursts, Sal comes, and he passes the closet too.

**Before you start:** week 34 is merged. Branch `mcp/inspection`.

### Part 1: Ask Claude for the walk

1. Paste:

   > Build week 35 of docs/guides/build-weeks, following "The inspection" in docs/demo/people-at-the-door.md. On InspectionDay, plan InspectionDay: it wakes anybody who's asleep, and they work down the hallway from about 9:40, one knock each at 4D and 4C, then your door at 10 exactly. Mr. Pruitt runs ST_Visitor; Ms. Varga is a follower who never knocks. If nobody opens in the visit's WaitMinutes, he uses his key and the door opens. Then Inside: Varga walks to Spot_InsideDoor, Spot_InsideSink and Spot_InsideCloset, stopping at each while Inspection_Clean or Inspection_Seen plays; the scene is chosen when they reach the closet, from one server function Grow In Sight that I'll need again for the knock: the closet door open with a plant or a lamp in it, or a lit lamp showing through a gap. At the end call ResolveInspection with that and the smell in the room from Get Room Readings, fire Building.Inspection.Passed, Failed or GrowSeen, and never add LandlordSmellsGrow yourself. If the players' own bodies or the furniture block a spot, she turns toward it from as near as she gets, and never gets stuck: after ten seconds she carries on.
   >
   > The leak: Room.Pipe.Burst once a run, on a day from a new column PipeBurstDay in DT_GameRules (0 is never), SinkPipe drips, the bucket fills on the server's clock and has to be emptied in the sink before it's full, and PlanVisits(PipeBurst) brings Sal the next day, or the day after until somebody opens. His scenes, his {Bribe} from the jar, and RepairmanSeesGrow once if you don't pay. fa.Visit Inspection_Visit and fa.Event Room.Pipe.Burst for testing. Then tell me what's left.

2. Type a day into `PipeBurstDay` in the `VersionTwo` row. `6` is a good first try: after the first harvest, before the first rent. Leave version one's row on `0`.

### Part 2: Your parts

1. **Two gestures**, in `BP_HallPerson`'s **On Gesture** switch, named as in `DT_HallReactions`: she breathes in slowly (the head lifts and holds), and she writes (the head goes down to the clipboard). Add `SM_Clipboard` and `SM_Flashlight` to `BP_Visitor_Varga` at the places in [the people's table](../../../SourceArt/later-models.md#the-people-at-the-door), and a small **Spot Light** at the front of the flashlight: **Intensity Units: Lumens** first, then **Intensity** 60, **Outer Cone Angle** 14, **Cast Shadows** off. Where it stops is the result.
2. **Lawsuit sits.** The dog walks in with Mr. Pruitt and stays on the floor by the door. In gray box, that's the static mesh turned to face the closet if there's any smell, and the room if there isn't.
3. **The pipe.** `SinkPipe` and `Bucket` are in the [placement table](../../level/later-props.md#version-2). Hide the bucket until the pipe bursts. `SM_Bucket_Water` goes in the same place, with **Scale Z** from 0 to 1 for how full it is. A drop is a tiny sphere that falls every second or so with the sound `SW_OverflowDrip`.
4. **`BP_Bucket`:** **BPI_Usable**, verb `Empty it`, action `HoldInteract`, only when it's more than a third full. Claude's code does the rest.
5. Both answers for Sal come from the story table. Nothing to wire: the story player shows them in `WBP_DoorChoices`.

### Part 3: Test it

1. **A pass.** Harvest, or shut the closet with the lamp off and the filter running. `fa.HeatPlay InspectionNotice`, then `fa.SkipHours` to the morning two days later. At 9:40 you hear knocks down the hallway, getting nearer. At ten, two flat knocks. Open the chain. She looks at the alarm, the sink, the closet: *Mm-hm.* The text says you're boring.
2. **A smell.** Closet shut, filter off, a flowering plant. She breathes in, writes, and the text says ODOR, underlined.
3. **A plant.** Leave the closet open. The flashlight stops. You can say it's a tomato.
4. **Don't open.** He uses his key.
5. **Sleep through it?** You can't: an inspection wakes you. [That's the recommendation](../../demo/people-at-the-door.md#choices-for-the-director), and it's yours to change.
6. **The leak.** `fa.Event Room.Pipe.Burst`. Water, a bucket, MGMT's text, and the next day a man who whistles on the stairs. With the closet shut he fixes it and goes. With it open, he names a price.
7. **Two players:** both can walk around while she inspects. Shutting the closet in front of her, while she's still at the sink, counts: that's allowed, and it's funny.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| They stop in the doorway | The green under **P** doesn't reach your room: the bounds volume is too small, or a door still affects navigation. See [week 31](weeks-30-33.md#part-4-where-feet-can-go) |
| Ms. Varga walks into the table | Click the table and check **Can Ever Affect Navigation** is on: furniture should cut a hole in the green. If it's on, press **P** and look for a gap under 60 cm |
| The result text says you failed but the scene said you passed | Smell and sight are two tests. A shut closet passes the eyes and can still fail the nose. That's right |
| They come again the next day | ResolveInspection wasn't called, so the inspection is still due |

**Done when:**

- [ ] An inspection you pass and one you fail look different before the text comes
- [ ] You hear it coming down the hallway, with time to shut a door
- [ ] Not opening doesn't avoid it
- [ ] Saving at 9:55 and loading gives the same inspection at ten
- [ ] The pipe leaks once a run, on its day, and Sal's price depends on what he saw
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: a building inspection with two days' notice`, `feature: a burst pipe and a plumber who sees things`.

---

## Week 36: Patrol cars, tense nights and the loose board

*Ideas #6, #217, #257 and #116.*

**Goal:** you can read how much trouble you're in by standing at the window and counting cars. When one slows down, everything goes quiet. And there's a board in the floor that comes up.

**Before you start:** week 35 is merged. Branch `mcp/patrols`, then `mcp/floorboard`.

### Part 1: The patrol car

1. Ask Claude:

   > Build week 36 of docs/guides/build-weeks, part 1. BP_PatrolCar in Environment/Street drives the far traffic lane past the window, as WhereIs says for the Deputy's Patrol_ rows, which depend on the heat level (FromHeat): passing cars take about eight seconds; Patrol_Parked parks where the sample PatrolCar stands, lights off, until its time is up. PatrolSlowsDown plans Patrol_Slows; when its minute comes, the car slows to a walk outside, fire Heat.Patrol.Slowed once, call PlanVisits(PatrolSlowed), and drive on. Give BP_PatrolCar an On Slowed Down event that runs on every PC, for my light. The server sends only "a car passes" with its kind and start time, so everyone sees the same car, and never the heat. Ordinary cars pass too: two or three an evening, more by day, in random colors, with their own chance numbers in a data table, so a car alone means nothing. Then the tension step from docs/audio/README.md: 0 to 3, only ever raised by a sign the players were shown, lowered in the morning, sent to every PC for the sound code, with fa.Tension and a step from 0 to 3 to set it by hand.

2. Make `BP_PatrolCar` (Actor) with `SM_PatrolCar`, and `BP_StreetCar` with `SM_Car`. Give both an event `Drive` with a start and an end point and a duration: a **Timeline**, or **Move Component To** on the mesh, does it. The lane is at Y 1020. Start at X -3000 and end at X 3000. A parked car is at Y 1595.
3. **Headlights:** two **Spot Lights** at the front. For every light this week, set **Intensity Units: Lumens** before you type the **Intensity**. Here that's 1500, with **Attenuation Radius** 1200 and **Cast Shadows** off. Cars after sunset have them on. The parked patrol car has everything off.
4. **The sweep on the ceiling.** Only when the car slows, and only once. A soft light, not a siren:
   - In `BP_PatrolCar`, one **Spot Light** `Sweep`, pointing up at the building (Rotation Y about 50), **Intensity** 40000 lumens, **Outer Cone Angle** 20, Cast Shadows **on** so the window's frame cuts it.
   - A **Timeline** of 3 seconds turns it across the front of the building from left to right. Its color goes from blue to red once, in the middle, slowly.
   - **Never blink it.** No strobe, no fast red. [It's a rule of the project](../../demo/settings-and-accessibility.md#motion-and-flashing): a flashing screen can hurt somebody.
   - Claude's **On Slowed Down** → play the Timeline. Don't start it from **On Game Event**: that list lives on the server, so a second player would see no light. The captions, the sound and Ash's thought come by themselves from their tables.
5. Delete the sample `PatrolCar` from the level.

### Part 2: Quiet nights

The sounds are made already, and `DT_Soundscape` says when each one plays.

1. If you built the soundscape's player in version one, reimport `DT_Soundscape`: the version 2 rows switch on by `DemoVersion`. If you skipped it, ask: *"Build the player for DT_Soundscape, following docs/audio/README.md, for versions 1 and 2."* It's about an evening's work with Claude, and it changes how the whole room feels.
2. Import the version 2 sounds the table names from `SourceArt/Audio/` into `Content/FeloniousActivity/Audio`.
3. Play a night at each tension step: `fa.Tension 0` to `3`. At 3 you should want to go to the window.

### Part 3: The hole in the floor

1. **Cut the floor.** Delete the cube `Floor` and add the four cubes from [the hole under the floorboard](../../level/later-props.md#the-hole-under-the-floorboard). Give them the old floor's material.
2. Delete the old `Floorboard`, and place `Floorboard` and `FloorHole` from the [version 2 table](../../level/later-props.md#version-2). Walk over it: nothing should catch your feet.
3. Ask Claude, on `mcp/floorboard`:

   > Part 3 of build week 36. Wire the stash from StashModel.h, as "How the stash works" in the plugin README says: a server-only component on BP_GameState, section 25 in the save, on for version two (its two Version cells). BP_Floorboard in Environment/Studio: with the pry bar in hand, hold E to do Build_FloorStash_1, then Build_FloorStash_2, with the shoebox as the input, using the same hands-on steps as trimming. Pressing too hard is LoudWork heat, once. After that E opens and shuts it. Open, put held bags in and take them out, and cash from the jar in steps of $100. Say what fits, from UsedLiters, on the prompt. Offer Age_FloorStash while FreshLook is above 0. Room.Floorboard.Opened the first time. Everything under a shut board is out of sight. Then tell me what's left.

4. **Yours: how the board moves.** In `BP_Floorboard`, a **Timeline** of 0.6 seconds turns the board around Y by 70 degrees on its long edge and slides it to one side. New wood shows: three little sawdust cubes and two bright screws beside it, their size scaled by Claude's **On Fresh Look** value, so they're gone when it looks old.
5. The rug from version 6 isn't here yet. Until then a careful player drops a newspaper on it. Leave that to them.

### Part 4: Test it

1. **Count cars.** `fa.HeatReset`, set `RealMinutesPerGameDay` to `12`, and stand at the window from 6 to 11 p.m., about two and a half minutes: one patrol car. Then `fa.HeatEvent UndercoverSale 2`, sleep, and count again: more. Compare with [the table](../../demo/people-at-the-door.md#deputy-coombs-and-the-patrol-cars). Put the `24` back afterwards.
2. `fa.HeatPlay PatrolSlowsDown`, wait for 4 p.m. The car slows. Light crosses the ceiling once. Ash thinks something. If Doreen's friendly, a note follows in an hour.
3. **With the sound off.** You should still know what happened: the light, and `[A car slows down outside]` if captions are on.
4. **The board.** Buy the pry bar, pull the shoebox from under the sink, and lift the board gently. Bad idea, says Ash. Put a bag in. Shut it.
5. Force it hard: a crack, and `LoudWork` in the readout.
6. **Two players:** both see the same car at the same time, the same hole, and the same bags in it. Both reach in at once: nobody gets the same bag twice.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No cars at all | `Street_Ground` hides them, or they drive below it. Fly down there with F8 while playing |
| The ceiling light comes through the wall | **Cast Shadows** is off on `Sweep` |
| Only the host sees the light cross the ceiling | It starts from an event that only the server hears. It must be Claude's **On Slowed Down** |
| The sweep is so bright the room turns white | Halve the lumens. If the picture dims a moment later, that's auto exposure reacting. [Room lighting](../../level/room-lighting.md) fixes it |
| You trip on the board | Its collision is taller than the floor. Set **Collision Presets** to **BlockAll** on the four floor cubes and give the shut board **NoCollision**, with an invisible box flush with the floor |
| The bag falls through the floor | Bags in the stash are stored, not dropped: the bag's actor is hidden and Claude's list holds it |

**Done when:**

- [ ] A player who counts cars for an evening can guess the heat level
- [ ] The slowing car can be missed by nobody, with sound or without
- [ ] Nothing on the screen ever flashes
- [ ] The stash holds what its size says, and survives a save
- [ ] A clean build looks new for three days, then doesn't
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: patrol cars pass more often when people talk`, `feature: a patrol car slows outside`, `feature: tense nights`, `feature: a hiding spot under the floorboard`.

---

## Week 37: Thirty seconds to hide

*Idea #273.*

**Goal:** three hard knocks. You have thirty seconds to make a room look like nobody grows anything in it. Then the door opens on the chain, and a tired man looks past you.

**Before you start:** week 36 is merged. Branch `mcp/the-knock`.

### How it works

- **The server counts the thirty seconds,** in real time, from `KnockHideSeconds` in `DT_HeatRules`. It starts on the first knock. Nothing on the screen counts by default. You hear it.
- **What counts is what can be seen from the door.** Not what your camera sees: what the server sees, looking in from where he stands. An open closet with a plant or a lit lamp in it. Bags, the scale, the trim tray, the jar with cash in it, left out on a table or the floor.
- **Shut, covered or in something is hidden.** That's the whole puzzle. It's a room you know, and now you have to see it the way somebody else would.
- **He's from the sheriff's office, and he's polite.** Everything he does is what you'd read in the local paper. Nothing here teaches anybody anything, by [the content rules](../../content-rules.md).

### Part 1: Ask Claude for the knock

1. Paste:

   > Build week 37 of docs/guides/build-weeks, following "The knock" in docs/demo/people-at-the-door.md, "Heat, the knock and the search" in docs/multiplayer.md and "The police knock" in docs/audio/README.md. PoliceKnock plans Deputy_Visit. If a customer is at the door he waits for the sale to end first. On his first knock fire Heat.Knock.Police and start a server timer of KnockHideSeconds; louder knocks halfway, pounding in the last ten seconds, each with its caption row (Knock_Police, Knock_PoliceLouder, Knock_PoliceLast) and an event Door Shakes with a strength 1 to 3 on every PC, for my door. No music in those seconds.
   >
   > Deputy_Knock plays with its two answers. "Just a second!" fires Heat.Knock.Answered and the timer runs on. When it ends the door opens on the chain by itself. "Stay quiet" ends in Heat.Knock.Ignored and his card, whether or not things are in sight. Anyone may also open the door early.
   >
   > When the door opens, work out What's In Sight on the server: trace from the visitor's eyes at Spot_Visitor through the gap to every thing tagged FA.Telling, plus Grow In Sight from week 35. A bag counts if it isn't in or under something. Give me the list, not only yes or no. Then the CallAbout_ line for the top cause, Deputy_Clean or Deputy_Caught, and ResolveKnock. Caught fires Demo.Ending.Caught. A clean one plans KnockPassed for Doreen. Later knocks use KnockAgain, IgnoredAgain and CleanAgain. Room.Grow.Hidden and Room.Grow.Visible come from this list.
   >
   > The setting HideCountdown shows a ring on the HUD. Never while it's off. fa.Knock starts one now, and fa.InSight prints the list. Tests: every kind of thing in and out of sight, the timer at the full thirty seconds even if someone answers at once, and a save made in the middle, broken once each. Tell me what's left for me.

2. **Leave this for later:** the deputy who asks to come in and walks round your spots in order is [thirty seconds and a search](../../mechanics/04-thirty-seconds-and-a-search.md) (M4). It's planned as two weeks of its own. This week he stays in the hallway, as the heat rules say. If the playtest in week 38 says the knock is the best part of the game, M4 is the first thing to add with a spare week.

### Part 2: The door shakes

1. Open `BP_FrontDoor`. Add an event for Claude's **Door Shakes**, with `Strength`.
2. A **Timeline** `Shake`, 0.35 seconds, one float track that goes 0, 1, -0.6, 0.3, 0. **Update** → **Set Relative Location** of `Door` to its place plus X = track × `Strength` × 0.4. It's a few millimeters. You feel it more than see it.
3. At strength 2, the `Chain` swings: turn it a few degrees. At 3, `Shake` loops until the door opens.
4. **Dust.** At strength 3, one small puff at the top of the frame, or nothing. Don't spend an evening on it.

### Part 3: Places to put things

1. **Tag what tells.** Open each of these Blueprints and add the **Tag** `FA.Telling` in **Class Defaults → Actor → Tags**: `BP_Baggie`, `BP_Scale`, `BP_TrimTray`, `BP_CashJar`, `BP_Plant`, `BP_GrowLamp`, and the spray and feed bottles if they show. The electric bill isn't telling. A pizza box isn't telling.
2. **Three places besides the closet and the board.** Make `BP_HideSpot` (Actor, **Replicates**, **BPI_Usable**) in `Environment/Studio`, with a **Box Collision** you look at, and an **Instance Editable** name `Spot`. With something in hand the verb is `Hide it here`; with empty hands and something inside, `Take it out`. Both are Claude's functions, with one row per spot in a new table:

   > Part 3: DT_HidingSpots in Data/Heat with the columns M4 lists, Mattress, ClosetShelf and CerealBox filled from its table, and Hide Here and Take Out on the server for BP_HideSpot: what fits by SizeLiters, one thing at a time, saved. Only SizeLiters is used this week; the rest is for M4.

3. Place three: under the mattress's edge (`Spot` = `Mattress`), on the closet's shelf (`ClosetShelf`), and in the cereal box (`CerealBox`).
4. **Practice.** Set `KnockHideSeconds` to 30 and play it ten times with `fa.Knock`. A small thing should take about two seconds to put away. If every try is easy, the room is too empty. If none is possible, look at what takes longest. Those are the two things to write down for the tuning in week 38.

### Part 4: Hands that shake, if you like

[Nerve](../../../Plugins/FeloniousSim/README.md#how-nerve-works-in-short) is written and switched off: after a close call, your hands are unsteady for an hour, and trimming goes a little worse. It's a day's work with Claude to switch on: *"Switch on the first slice of Nerve for version two, as the plugin README says, and tell me what to test."* With **Camera movement: Reduced**, nothing on the screen may shake. Leave it out if the week is full. Nothing later needs it.

### Part 5: Test it

1. `fa.Knock` with the closet shut and nothing out. Three hard knocks. Say `Just a second!`. Wait. The door opens on the chain, he looks at three things, finds nothing, and wishes you a good night. Heat drops by a quarter.
2. Again, with a bag on the table. `fa.InSight` in the server's console says which bag. *Step into the hallway for me, please.*
3. **A bag where he can't see it:** on the floor behind the open door. He misses it. The [sight lines](../../level/studio-layout.md#sight-lines) show that blind corner, and a player who finds it has earned it.
4. **Stay quiet.** A card comes under the door. Heat stays exactly the same, and he'll be back.
5. **During a sale.** Accept an order, open the door, and type `fa.Knock`. He waits on the stairs until the customer leaves. You still get the full thirty seconds.
6. **With the sound off:** the door jumps, shakes, and doesn't stop. Turn on **Countdown while hiding**: a ring.
7. **Save in the middle** and load: the knock starts over, with the full time. Nobody gets away by saving, and nobody loses by it.
8. **Two players:** two people hiding things at once is the best thirty seconds in the game. Either can answer, and the first answer stands. When the door opens, both see the same thing happen.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| He sees things through the closet door | The door has no collision on the **Visibility** channel. Same fix as the peephole's |
| A bag in your hand counts, or doesn't | It should count: you're standing in the doorway holding it. Tell Claude if it doesn't |
| The clock runs faster on a 2-minute day | It's counting game time. The thirty seconds are real seconds |
| The countdown shows without the setting | Read the setting on each PC, not on the server |
| He never comes | He needs heat at **Police at the door**, then about one evening in three. Use `fa.Knock` |

**Done when:**

- [ ] The first knock makes a tester swear, and thirty seconds feels short but possible
- [ ] What he sees agrees with standing where he stands and looking
- [ ] It works with the sound off and with no countdown
- [ ] A clean door cools things down, and staying quiet doesn't
- [ ] He arrives during a sale and waits
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: three hard knocks and thirty seconds to hide`, `feature: places to hide things in a hurry`.

---

## Week 38: Caught, Mitch, and is it version two?

*Ideas #34, #274 and #230.*

**Goal:** getting caught ends the run with a card that says why. A friendly man with a new jacket wants to buy a lot. And three people who've never seen version two play it.

**Before you start:** week 37 is merged. Branch `mcp/caught`.

### Part 1: The card and the last knock

1. Ask Claude:

   > Build week 38 of docs/guides/build-weeks, part 1. Demo.Ending.Caught shows WBP_EndCard on every PC from the End_Caught_Card rows, with one GaveAway_ line for each of TopCauses' first three and the share of heat it made, in words (most of it, about half, a little), never a number. Work it out on the server before the run ends, and send it once. Then New run. WarningEnding plans Deputy_Warrant: Heat.Raid.Started, Deputy_Raid, and the same card. No thirty seconds, no tactics, nothing shown past the door: lights in the hallway, voices, and black.
   >
   > The undercover buyer: the Undercover row of DT_Customers joins the regulars from its day in version two. He orders and pays as the row says. UndercoverSale once for each sale to him. His Probing line after a sale if the closet is open. His own signs from DT_HallReactions. The arrest after an undercover sale is stage 2's case file, not this: here it's heat only. fa.Caught ends a run now.

2. **Lay out the card.** `WBP_EndCard` from week 19 has a line, and buttons. Add a **Vertical Box** `Reasons` between them, one `WBP_Text` a line, biggest first. The [wireframe](../../ui/wireframes/v2-03-caught-card.svg) has the sizes. The first line appears, a second later the next one. Then the buttons.
3. **The black.** On the way to the card, fade the view out with **Start Camera Fade** on the player camera manager: 0 to 1 over 1.5 seconds, black, **Hold When Finished** ticked.
4. **Mitch.** He's dressed from week 33. Put his name nowhere but his texts. Don't give him a different color or a sound. What gives him away is what he does: he pays whatever you ask, he never looks in the bag, and he nods at policemen.

### Part 2: The card nobody brought

`fa.Visit Rival_Card`: on day 12 between four and five in the morning, a card slides under the door. If you're at the peephole you see an empty hallway. [Never make a body for it](../../demo/people-at-the-door.md#nobody-the-rivals-card). One soft step, and nothing.

### Part 3: Set the numbers

Play two whole weeks yourself, at the full demo's day length, and write down what happened on which day. Then change **one number at a time**:

| If | Change | In |
| --- | --- | --- |
| Nothing ever happens | Lower the `MinHeat` of Noticed and People are talking, a little | `DT_HeatLevels` |
| It all happens in the first week | Raise them, or make marks fade faster | `DT_HeatLevels`, `DT_HeatEvents` |
| You're caught for something you couldn't see coming | Not a number. A sign is missing. Go back to [how signs work](../../demo/people-at-the-door.md) | |
| Shutting the closet solves everything | Turn up what a shut door *doesn't* stop: the smell without a filter, the late knocks | `ClosetSpot` in `DT_Equipment` |
| The first rent is out of reach with the electric bill | The bill's unit price, or the grace days | `DT_Bills`, `DT_GameRules` |

Then `python3 Tools/check-data.py`, `bash Tools/test-sim.sh`, reimport, and play again. The tests play a hundred days in seconds, and they'll tell you if one change broke something far away.

### Part 4: Three people

Run it as you ran [the fun check](weeks-23-26.md#week-24-the-fun-check), with the same sheets and the same silence. Three adults, two of whom haven't played version one. An hour and a half each: long enough to be caught.

**The one question,** asked when the card has gone: *"What gave you away?"* Ask before they can read it back to you, or cover the reasons. If their answer is on the card, version two works.

The second question is for you: did anybody notice Mitch?

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The card says *What gave you away* and nothing under it | The breakdown was read after the run was cleared. It has to be worked out first |
| Mitch orders on day one | His `FirstDay` is in `DT_Customers`. Reimport it |
| Testers are never caught | That's allowed. But if nobody gets past Noticed in ninety minutes, the numbers are too low for a demo |
| Testers say "bad luck" | The worst answer there is. Look at what they *were* shown before it, and make that louder |

**Done when:**

- [ ] The card names the three biggest reasons, in order, in words
- [ ] The warrant ends the run without showing how anything is done
- [ ] Two players get the same card
- [ ] All three testers can say what gave them away
- [ ] The changelog has version 2 in it, and version 2 has its own tag and build, as in [weeks 25 and 26](weeks-23-26.md#weeks-25-and-26-spare-weeks)

**Not in version two after all:** the break-in (#154) isn't written, and Plumber's package (#301) needs Plumber, who arrives in version 3. Both are waiting in [the plan](../../demo/one-room-demo.md), and nothing here depends on them.

**Commits:** `feature: getting caught tells you what gave you away`, `feature: a buyer who asks too many questions`, `balance: ` plus whatever you changed. Then tick **Weeks 34 to 38** on the [roadmap](../../roadmap.md).

---

[← Weeks 30 to 33](weeks-30-33.md) · [Build weeks](README.md) · [Weeks 39 to 43: out of the front door →](weeks-39-43.md)
