Somebody following the build weeks would have met steps that clashed or were missing: the first test plant would have dried out before it ripened, planting skipped the soil, and a dead plant could not be cleared out of the pot. The weeks now give those steps where they are needed, and they also build the nudges for a player who gets stuck. None of it has been tried in Unreal yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/118
Commit: 2e1db7897ffc
Title: The build weeks skipped steps and disagreed with other pages
Page: guides-and-art

## What was broken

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

## What fixed it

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
