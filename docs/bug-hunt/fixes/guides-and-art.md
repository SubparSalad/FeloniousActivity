<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Guides, art and sound

Written guides with wrong instructions, and pictures and models that looked wrong.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**12 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A friend would not have seen the curtains open](#a-friend-would-not-have-seen-the-curtains-open)
- [A friend's end-of-day card would have shown the day before](#a-friends-end-of-day-card-would-have-shown-the-day-before)
- [A friend's lamp could have slid up as the game started](#a-friends-lamp-could-have-slid-up-as-the-game-started)
- [Doreen's podcast played while Doreen was out](#doreens-podcast-played-while-doreen-was-out)
- [The clock touched the closet door's frame](#the-clock-touched-the-closet-doors-frame)
- [The guide expected a new plant model to reset its own materials](#the-guide-expected-a-new-plant-model-to-reset-its-own-materials)
- [The guide's plant leaves would have vanished from one side](#the-guides-plant-leaves-would-have-vanished-from-one-side)
- [The list of data tables had fallen behind the tables](#the-list-of-data-tables-had-fallen-behind-the-tables)
- [Small leaves would have barely shown burnt tips](#small-leaves-would-have-barely-shown-burnt-tips)
- [The build weeks skipped steps and disagreed with other pages](#the-build-weeks-skipped-steps-and-disagreed-with-other-pages)
- [The motion guide's hand-over would have gone on forever](#the-motion-guides-hand-over-would-have-gone-on-forever)
- [The peephole and lock would not have swung with the door](#the-peephole-and-lock-would-not-have-swung-with-the-door)

## A friend would not have seen the curtains open

The guide asked for the curtains' open-or-drawn state to reach every player, but for nothing that redraws them there, so opening the curtains would have changed them in the host's window only. The guide now asks for both. Not tried in Unreal.

*Fixed 23 December 2026.* [Pull request 235](https://github.com/SubparSalad/FeloniousActivity/pull/235), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/73decbb9a059).

**What was broken**

```diff
@@ weeks-27-29.md @@
- 8. **Curtains are a choice, not a switch.** … Ask Claude for a replicated, saved `bDrawn` that starts drawn. When it's off, swap both meshes to `SM_Curtain_Open`.
```

This step makes curtains a player can draw or open. `bDrawn` is a yes or no note of whether they are drawn. **Replicated** means the host's computer sends that note on to every other player's computer. But a note arriving changes nothing you can see. The step asked for nothing that swaps the curtain models when the note arrives, so a friend would still have seen drawn curtains after somebody opened them.

**What fixed it**

```diff
@@ weeks-27-29.md @@
+ 8. **Curtains are a choice, not a switch.** … Ask Claude for a saved RepNotify `bDrawn` that starts drawn and that only the server changes. Its OnRep swaps both meshes on every PC, the host's too: `SM_Curtain_Open` when it's off. …
```

A **RepNotify** note comes with a function, a named set of steps, that runs on a computer when a new value reaches it. Here it is called **OnRep**. With the swap inside that function, every player's curtains change. The words "the host's too" matter: written in C++, the function does not run on the host's computer unless the code calls it there.

## A friend's end-of-day card would have shown the day before

The guide had the end-of-day card filled the moment the "day ended" message arrives. On a second player's PC that message comes before the day's numbers do, so their card would have shown the day before: nothing at all after day 1, then day 1's money after day 2. A stand-in for Unreal showed it on 7 nights of 7. The guide now fills the card when the numbers arrive, which is right for both players. Not tried in Unreal.

*Fixed 23 December 2026.* [Pull request 235](https://github.com/SubparSalad/FeloniousActivity/pull/235), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/73decbb9a059), [2](https://github.com/SubparSalad/FeloniousActivity/commit/78305a6fc4cc).

**What was broken**

```diff
@@ docs/ui/README.md @@
- **Build it in UMG:** … Fill it once, from the economy's **Day Ended** event, and never update it while it's up.
```

```diff
@@ weeks-19-22.md @@
- … and every player sees WBP_DaySummary, filled once from the Day Ended event, …
```

The first line is the design of the card shown when a day is over. The second is the request the build week hands to Claude. Both said to fill the card when **Day Ended** arrives, a one-off message that the day is over. The day's numbers travel separately, in a bundle called the view. The host's computer has the new view by then, but a second player's computer gets the message first. It would have filled the card from the old view and never updated it.

**What fixed it**

```diff
@@ docs/ui/README.md @@
+ **Build it in UMG:** … Fill it from the economy's **On View Changed**, the first time `LastDay`'s **Day** is a day this PC hasn't shown yet, not from the **Day Ended** event: …
```

```diff
@@ weeks-19-22.md @@
+ … filled once from the view's Last Day when that shows the day that just ended (not at the Day Ended event, which a guest's PC gets before that view), …
```

**On View Changed** runs each time a new view arrives. The card now waits for a view whose `LastDay`, its record of the finished day, is one this computer has not shown yet, so an older day's numbers can't slip in. The same rule works on the host's computer.

## A friend's lamp could have slid up as the game started

The guide's rule that stops the lamp gliding to its place when the game starts switched itself off too early on a second player's PC, so their lamp could slide up from its lowest notch in the first second. The guide now keeps the rule on for the first two seconds on every PC. Not tried in Unreal.

*Fixed 23 December 2026.* [Pull request 235](https://github.com/SubparSalad/FeloniousActivity/pull/235), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/73decbb9a059).

**What was broken**

```diff
@@ docs/animation/README.md @@
- … Add a Boolean `bPlaced`, off, not replicated. While it's off, set the chain and the lamp straight to their place, turn it on, and play nothing.
```

The lamp hangs at one of several heights, called notches, and glides when somebody moves it, but when the game starts it should be in its place already. `bPlaced` is a yes or no note for that: while it is off, the lamp jumps instead of gliding. This rule turned it on at the very first placing. The build steps have a second player's computer hang the lamp once by itself as the game starts, which can be before the host's notch has arrived, while the notch there is still 0, the lowest. The real notch would then arrive, with the note already on, so the lamp would glide up to it.

**What fixed it**

```diff
@@ docs/animation/README.md @@
+ … While it's off, set the chain and the lamp straight to their place and play nothing. Turn it on from **Event BeginPlay**, on every PC, after a **Delay** of 2 seconds, and not inside `OnRep_Notch`: …
```

`bPlaced` is now turned on by a wait, not by `OnRep_Notch`, the function that hangs the lamp at its notch. The wait starts at **Event BeginPlay**, which runs when the lamp starts up. A **Delay** of 2 seconds holds back what comes after it for that long, so the lamp jumps straight to any notch that arrives in the first two seconds.

## Doreen's podcast played while Doreen was out

Doreen's podcast was set to play behind her door from 9 a.m. to 9 p.m., including hours when her routine has her out of the building. Now it plays from 2:15 to 9 p.m., when she is home every day. The sound comes with a later version.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_Soundscape.csv @@
- DoreenPodcast,…Door_4A,9,21,…
```

The two numbers after the door are the hour the sound starts and the hour it stops. Her routine table,
`DT_HallRoutines`, has her walking her old mail route on weekdays and at her sister's on Sundays, and the
podcast was set to play through both.

**What fixed it**

```diff
@@ DT_Soundscape.csv @@
+ DoreenPodcast,…Door_4A,14.25,21,…
```

14.25 means a quarter past two, after both outings have ended. The sound has one start hour for every day, so it
now stays quiet on some mornings when she is home.

## The clock touched the closet door's frame

The wall clock by the closet no longer touches the door's frame. In the rendered closet it filled the strip of wall beside the door, and its rim and shadow lay on the frame. It is smaller now and hangs with a clear piece of wall between it and the frame.

*Fixed 23 December 2026.* [Pull request 313](https://github.com/SubparSalad/FeloniousActivity/pull/313), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/cf9a490274aa).

**What was broken**

```diff
@@ closet.py @@
-     spot = on_wall(46, 96)
-     rig.model("Environment/Studio/SM_WallClock.glb", (spot.x, 0, spot.z), {…}, scale=.98)
```

```diff
@@ closet.js @@
-       <g transform="translate(46 96)" data-part="clock"></g>
```

This is the script that builds the closet as a 3D model and renders the pictures the browser game shows. `on_wall(46, 96)` is a place on the wall: 46 units from the left edge of a phone's screen and 96 units down. `rig.model` hangs the clock's model there at 98% of its own size. At that size the clock is 75 units across, so it reached from 8 to 83, and the door's frame starts at 83. The two numbers came from the old flat drawing, where the door's frame was thinner and started at 88.

The second line is the game's side. The rendered clock has no hands, so the game draws them over the picture, and `translate(46 96)` puts them at the same place on the wall.

**What fixed it**

```diff
@@ closet.py @@
+ CLOCK = (40, 96, 0.72)       # where the wall clock hangs, in scene units, and its size beside the model's own (closet.js turns its hands there)
  …
+     spot = on_wall(*CLOCK[:2])
+     rig.model("Environment/Studio/SM_WallClock.glb", (spot.x, 0, spot.z), {…}, scale=.98 * CLOCK[2])
```

```diff
@@ closet.js @@
+ const CLOCK = [40, 96, 0.72];
  …
+       <g transform="translate(${CLOCK[0]} ${CLOCK[1]}) scale(${CLOCK[2]})" data-part="clock"></g>
```

The clock's place and size now have a name, `CLOCK`: 40 units from the left, 96 down, and 0.72 of the size it had. That makes it 54 units across, from 13 to 67, which leaves 16 units of wall before the frame. `CLOCK[:2]` is the first two of the three numbers and `CLOCK[2]` is the third (counting starts at 0).

The game has to know the same three numbers to draw the hands, and `closet.js` keeps them under the same name. `translate` moves the hands to the clock's place and `scale` shrinks them with it. A new test reads both files and fails when the numbers differ, so the hands can't end up turning beside the clock.

## The guide expected a new plant model to reset its own materials

Build week 7 said that swapping the plant's model puts its own materials back. It doesn't: the materials set on the old model stay, slot for slot, so the leaf material could land on the wrong part of the next model. The guide now clears them after every swap. Nobody has tried the new steps in the editor yet.

*Fixed 23 December 2026.* [Pull request 254](https://github.com/SubparSalad/FeloniousActivity/pull/254), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c75530d7dbac).

**What was broken**

```diff
@@ weeks-05-09.md @@
- 3. Both ways: **Set Material by Name** … because swapping the model puts its own material back.
```

The build weeks are click-by-click steps for making the game in Unreal. A material is what gives a surface its look, and a slot is one paintable part of a model, such as the leaves or the stem. This step assumed that a new model arrives with its own materials on. It doesn't. What you set on a slot stays on that slot number when the model changes, and on the next model that number can be a different part of the plant.

**What fixed it**

```diff
@@ weeks-05-09.md @@
+ 1. **Clear the old materials first.** …
+ … From **Loop Body**, add **Set Material** on `PlantMesh`. … leave **Material** empty.
+ 2. **Skip a dead plant.** …
+ 5. Both ways: **Set Material by Name** … because step 1 takes it off each time.
```

A new first step goes through every slot and empties it, so each model shows its own materials again. A **For Each Loop** does the same thing once for every item in a list. After that the leaf material is put on again, finding its slot by name. A dead plant has no leaf slot, so the second step leaves it out, which avoids red error messages.

## The guide's plant leaves would have vanished from one side

Build week 7 never said to tick Two Sided on the plant's leaf material. The leaves are flat sheets, so from one side they would have been gone. The step is in the guide now, with a check from above and from below.

*Fixed 23 December 2026.* [Pull request 254](https://github.com/SubparSalad/FeloniousActivity/pull/254), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c75530d7dbac).

**What was broken**

```diff
@@ weeks-05-09.md @@
! 1. In `Growing/`, right-click → **Material**, named `M_PlantLeaf`. Open it.
```

This step made the material, the look of the plant's leaves, and went straight on to their colors. Unreal draws only the front of a surface unless its material is marked **Two Sided**. A leaf here is one flat sheet with no back of its own, so anybody looking from the other side would have seen nothing there.

**What fixed it**

```diff
@@ weeks-05-09.md @@
+ 1. In `Growing/`, … Open it. Then make it two-sided:
+ - Find the **Material** section in Details and tick the box next to **Two Sided**. …
+ The leaves are flat sheets with no thickness. …
+ … drag to see the leaves from above and from below: they should be there both ways. …
```

The step now says where the tick box is and why it matters. A check a few steps later has you turn the model and look at the leaves from both sides, and the table of problems got a row for leaves that vanish.

## The list of data tables had fallen behind the tables

The list of data tables gave row counts that were a row or more behind for six tables, such as 3 soundscape rows for version six where there are 4. The numbers are right again. For tables that mark each row with a demo version, the docs check now compares the list's counts with the rows, so a count left behind makes the check fail.

*Fixed 23 December 2026.* [Pull request 228](https://github.com/SubparSalad/FeloniousActivity/pull/228), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/03a77dbe8ed0).

**What was broken**

```diff
@@ Data/README.md @@
- | [Audio/DT_Soundscape.csv](Audio/DT_Soundscape.csv) | … | 15 rows (optional, except the lamp hum) | 11 in v2, 14 in v5, 3 in v6 |
- | [Hallway/DT_HallVisits.csv](Hallway/DT_HallVisits.csv) | … | none | 17 in v2, 1 in v4 |
```

This page lists the data tables and says how many rows each has for version one and for the later versions. The numbers were typed in by hand. Adding a row to a table changed nothing on this page, and nothing compared the two, so the numbers for six tables fell behind. The second line had also left out version 5's rows altogether.

**What fixed it**

```diff
@@ Data/README.md @@
+ | [Audio/DT_Soundscape.csv](Audio/DT_Soundscape.csv) | … | 15 rows (optional, except the lamp hum) | 11 in v2, 14 in v5, 4 in v6 |
+ | [Hallway/DT_HallVisits.csv](Hallway/DT_HallVisits.csv) | … | none | 17 in v2, 2 in v4, 4 in v5 |
```

```diff
@@ check-docs.py @@
+ versions = Counter(row.get("Version") for row in csv.DictReader(file))
  …
+ if int(one.group(1)) != versions[version]:
+     problem(where, f'it says "{piece}", but {table} has {rows(versions[version])} with Version {version} now.')
```

The numbers are corrected, and the docs check, which GitHub runs on every pull request, now does the counting. Many tables have a `Version` column saying which version a row arrives in, and `Counter` tallies the rows for each. `!=` means "is not equal to": when the page's number and the count differ, `problem` writes it down and the check fails. A table without that column, such as `DT_CaseEvidence`, one of the six, is still not counted.

## Small leaves would have barely shown burnt tips

A plant burnt by its lamp would have shown brown tips on its big leaves and next to none on its small ones. Some small words on the screens, as the guides laid them out, also sat straight over the room, where a bright window could hide them. Now burnt tips show on every leaf, and those words sit on dark panels.

*Fixed 22 December 2026.* [Pull request 110](https://github.com/SubparSalad/FeloniousActivity/pull/110), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/481db63b5240).

**What was broken**

```diff
@@ make-graybox-meshes.py @@
  DROOP_LENGTH_CM = 20.0   # the droop weight reaches 1 this far along a leaf
! alpha.append(min(1.0, (start_distance + x) / DROOP_LENGTH_CM))
```

```diff
@@ weeks-05-09.md @@
- 3. **Burnt tips.** The models store, in their **Vertex Color**'s alpha (**A**), how far along a leaf each point is: 0 at the stem, 1 at the tip. …
```

A script builds the plant models and hides a number called alpha in each point of a leaf. It was made for drooping: the distance from the stem, divided by 20 cm (`min` stops it passing 1), so only long leaves came near 1 at the tip. The week 7 guide took it to mean how far along its own leaf a point is, and used it to color the burn. A seedling's leaf tips are less than 4 cm from the stem, so even there alpha stayed under 0.2, and the guide then multiplied that by itself, which made it smaller still.

```diff
@@ pause.md @@
- | 3 | Size Box | `Root` | `LeftWidth` | **Anchors** top left<br>**Position** X 160, Y 130<br>…
```

This row of the pause screen's guide put the left column of words and buttons straight over the room, which still shows through, only dimmed. Small gray words in front of the window would have been lost.

**What fixed it**

```diff
@@ make-graybox-meshes.py @@
+ along.append(s)
  …
+ if mat_name == "Graybox_Leaf":
+     color[:, 0] = part.along
```

```diff
@@ weeks-05-09.md @@
+ 3. **Burnt tips.** The models store two things in their **Vertex Color**. The red (**R**) says where along its leaf a point is: 0 where the leaf starts, 1 at the tip. …
```

`s` runs from 0 to 1 along each finger of a leaf, from where it starts to its tip, however long it is. `along` keeps it for every point, and the last line writes it into the first of each leaf point's four color numbers, which is red. The guide now colors the burn by the red number, and drooping keeps the alpha.

```diff
@@ pause.md @@
+ | 3 | Border | `Root` | `LeftCard` | … rounded box: color `#17191d`, corners 16, …
+ | 4 | Size Box | `LeftCard` | `LeftWidth` | tick **Width Override**, 480 |
```

The column, in `LeftWidth`, now goes inside `LeftCard`, a dark card. The title screen's version number got a panel too, and the color check learned to catch words with no panel, unlisted colors in more places and fonts without the right license.

## The build weeks skipped steps and disagreed with other pages

Somebody following the build weeks would have met steps that clashed or were missing: the first test plant would have dried out before it ripened, planting skipped the soil, and a dead plant could not be cleared out of the pot. The weeks now give those steps where they are needed, and they also build the nudges for a player who gets stuck. None of it has been tried in Unreal yet.

*Fixed 22 December 2026.* [Pull request 118](https://github.com/SubparSalad/FeloniousActivity/pull/118), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/2e1db7897ffc).

**What was broken**

```diff
@@ weeks-05-09.md @@
- 4. Play. The plant should sprout, grow and turn ripe in about 45 seconds, swapping models as it goes. …
- 3. **A watering stand-in until week 8.** The pot dries out in about a game day and a half, and the can isn't wired to the plant yet. …
```

The build weeks are click-by-click steps for making the game in Unreal. The first line, from weeks 5 and 6, promises a ripe plant. But the pot starts less than half wet, and the key that waters it only came one part later, in the second line. Anybody going in order would have watched the plant dry out and die.

```diff
@@ weeks-05-09.md @@
- ### Part 6: Plant it from the seed packet
  …
- 2. In `BP_Plant`, untick **Start Planted**. … and Plant Growth's **Get Look → Has Plant** is false, ask the packet to use a seed and call **Plant Seed**. …
```

This part did the planting, and it went from an empty pot straight to a seed, although the page about the first ten minutes has soil go in first. A seed was also refused while **Has Plant** was true, and a dead plant still counts as a plant. No step ever took one out, so one dead plant would have blocked the pot for good.

**What fixed it**

```diff
@@ weeks-05-09.md @@
+ 3. **Give yourself a watering key until week 8.** The pot starts less than half wet, and a plant nobody waters dries out and dies. …
+ 5. Press **Play** and click into the game window. Watch **water** on the readout: it starts at 0.4 and falls. Press **5** each time it drops under 0.2. …
```

The watering key is now set up before the first run. The run also says when to press it: each time the water on the readout drops under 0.2.

```diff
@@ weeks-05-09.md @@
+ The starter kit has a bag of potting mix and seeds, … The pot starts empty. Soil goes in first, then a seed.
  …
+ - `Interact`, and the look's **Stage** is **Dead**: call **Clear Pot**. The soil stays in, ready for the next seed. Without this, one dead plant would block the pot for good.
```

Weeks 5 and 6 now put soil in the pot before any seed. A dead plant can be cleared out, and the request to Claude in the same part asks for the **Clear Pot** code behind that, which refuses a living plant. The same change also told the reader to delete the models they had placed by hand, kept the naming box for the player's own harvest, counted all 49 sounds to import instead of 30, and gave the nudges their own part in week 22.

## The motion guide's hand-over would have gone on forever

Somebody who built the motions by following the guide would have seen the end of the hand-over repeat forever, a knock slam a door that was open on its chain, and the lamp drop from the ceiling when the game started. The guide now prevents all three. They were caught before anything was built from it.

*Fixed 22 December 2026.* [Pull request 109](https://github.com/SubparSalad/FeloniousActivity/pull/109), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6fc7817f59f1).

**What was broken**

```diff
@@ animation/README.md @@
- 3. On **Finished**, hide the cash and show an `SM_Baggie_Filled` in its place.…
- 4. **Delay** 0.2, then **Reverse**. When it's back, hide the hand.
```

These are steps from the guide for adding motions in the editor. A Timeline is Unreal's tool for playing a motion over time, and its **Finished** pin, a socket you plug the next steps into, fires when it reaches the end. It also fires when the motion gets back to the start after playing backwards. So once step 4 brought the hand home, step 3 ran again, and so on forever.

```diff
@@ animation/README.md @@
- …Set the door's **Z (Yaw)** to 0.8 × the value.…
```

The knock shakes the door by turning it a little. `Z (Yaw)` is how far round the door is turned, and the shake was counted from shut. A door resting open on its chain would have been snapped closed.

```diff
@@ animation/README.md @@
- …in `OnRep_Notch`, keep the old chain length, work out the new one, and call a custom event with the Timeline.…
```

`OnRep_Notch` runs when the lamp's height setting arrives from the server, and these steps made it glide every time. It also runs when the game starts, after a load and when a friend joins. There is no real old height then, so the lamp would have come down from the ceiling.

**What fixed it**

```diff
@@ animation/README.md @@
+ 3. Drag a wire from the Timeline's **Direction** pin and pick the **Switch** it offers.…
+ 4. **Forward** (the hand has arrived): hide the cash…Then **Delay** 0.2, then **Reverse**.
+ 5. **Backward** (the hand is home again): hide the hand and the bag, and nothing else.…
```

The **Direction** pin says which way the motion was going, and a **Switch** sends each answer down its own path. Arriving and getting home are now two different things, so the trip happens once.

```diff
@@ animation/README.md @@
+ …**Shake the door only when `bOpen` is false.**…When it's open, play the sound and leave the door alone.
```

`bOpen` is the door's own yes or no note of whether it is open. Only a shut door shakes now, while an open one only makes the sound.

```diff
@@ animation/README.md @@
+ …Add a Boolean `bPlaced`, off, not replicated. While it's off, set the chain and the lamp straight to their place, turn it on, and play nothing.
```

A Boolean is a yes or no note, and `bPlaced` starts at no. The first time, the lamp is put straight where it belongs, and only later changes glide. The same change also stopped an item you put down somewhere new from flying back to where you picked it up, and rewrote the steps for adding a motion to a Timeline.

## The peephole and lock would not have swung with the door

Somebody placing the props for later versions would have found the peephole and the lock staying behind as the front door opened, the patrol car parked where you could see it only from right up against the window, and steps with clicks left out. Those parts are now built into the door, props have better places, the steps are spelled out, and there is an ordinary car for the street.

*Fixed 22 December 2026.* [Pull request 160](https://github.com/SubparSalad/FeloniousActivity/pull/160), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/116b51619f05).

**What was broken**

```diff
@@ later-props.md @@
- | `DoorViewer` | `SM_DoorViewer` | -200, -250, 160 | 0 |  | Attach it to FrontDoor so it swings along |
- | `Deadbolt` | `SM_Deadbolt` | -156.5, -250, 125 | 0 |  | Attach it to FrontDoor |
```

These rows place the peephole and the lock, and say to attach them to the front door. The front door is a Blueprint, a thing built from pieces, and only its piece called `Door` swings. Attaching in the level joins a part to the Blueprint as a whole, at a point that stays still. The peephole and the lock would have hung in the doorway while the door swung away.

```diff
@@ later-props.csv @@
- 2,PatrolCar,SM_PatrolCar,100,985,-1000,90,1,1,1,,A sample. It drives past on the near lane or parks across the road
```

This file holds where each prop goes. The three numbers after the model's name are its spot in centimeters, and the middle one gets bigger the farther out past the window a thing stands. The street lies ten meters below your room, so at 985 the patrol car was still so near the wall that it showed only if you stood right up against the window.

**What fixed it**

```diff
@@ later-props.md @@
+ The peephole and the deadbolt have to swing with the front door, so they go inside its Blueprint, not in the level:
+ 2. Click **Add → Static Mesh**, name it `DoorViewer` and set its mesh to `SM_DoorViewer`. It should sit under `Door` in the list. …
```

The parts are now pieces of the door's Blueprint, placed under `Door`. A piece placed under another goes wherever that one goes, so they swing with it.

```diff
@@ later-props.csv @@
+ 2,PatrolCar,SM_PatrolCar,100,1595,-1000,-90,1,1,1,,"A sample, parked across the street where you can see it. Down by your own wall it is hidden under the window"
+ 2,Car_A,SM_Car,620,1595,-1000,-90,1,1,1,,"Ordinary parked cars, so a car on its own never means police. Give each its own color"
```

The patrol car moved across the street, where the window can see it, and ordinary cars joined it so that a parked car doesn't always mean police. The same change spelled out the clicks for importing and placing, and gave the sizes for the opening in the floor. It also moved the clip fan out of the soil bag, and the grow tent over so there is a full meter between it and the kitchen doors.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
