# Build weeks 5 to 9: the plant, its health, water and the lamp

**By the end of week 9** a seed from the starter kit grows in the closet through seedling, growing, flowering and ready, on the game's clock. You can see how it's doing from its leaves, you water it by hand, and the lamp on its chain burns it if you hang it too low. Then **Checkpoint A**: one plant grown well, one left to die, and anyone can tell which is which.

The plant itself is already written and tested: the plugin's **Plant Growth** component runs the plant model on the server and sends every player a small summary of how it looks. These weeks put that component in a pot, draw what it sends, and connect the clock, the can and the lamp to it.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 1 to 4](weeks-01-04.md) · [Build weeks](README.md) · [Weeks 10 to 13 →](weeks-10-13.md)

---

## How the plant talks to the game

Read this once; every week here uses it.

| Direction | What | Where it runs |
| --- | --- | --- |
| The game tells the plant | **Advance Game Hours** (the clock), **Add Water** (the can), **Set Lamp** (the lamp), **Plant Seed** (the seed packet), **Harvest Into** (week 10) | Server only. On a player's PC these nodes do nothing, on purpose |
| The plant tells the game | **On Look Changed**, with a **Plant Look**: Has Plant, Stage, Size, Height Cm, Bud Fill, Droop, Yellowing, Tip Burn, Legginess, Water Level, and the trichome shares | Every PC. Draw the plant from it |
| The plant tells the server | **On Stage Changed**, **On Plant Died**, **On Plant Thirsty**, **On Smell** | Server only. For the event list, the phone and heat later |

Everything in **Plant Look** is 0 to 1 except **Height Cm** and **Stage**. The plant's real numbers (its water to the drop, its health, its stress) stay on the server, where nobody's PC can change them.

When the plant can't start, it says why in red at the top left of the screen and in the Output Log under `LogFeloniousSim`, such as *pick a Strain row from DT_PlantStrains and a Rules row from DT_PlantRules in the Details panel*.

---

## Weeks 5 and 6: One plant that changes every day

*Ideas #2 (kept simple), #253 and #267.*

**Goal:** you start with the starter kit: a pot of soil, a cheap lamp and three seeds of Northern Lights Auto. A planted seed moves through seedling, growing, flowering and ready, on the game's clock, and looks different every in-game day.

**Before you start:** weeks 1 to 4 are merged: the plugin is on, `DT_PlantStrains`, `DT_PlantRules` and `DT_Equipment` are imported, and the Game Clock runs. Start a branch: ask Claude to create `mcp/plant` and switch to it.

### Part 1: Bring in the pot and the plant models

1. Into `Content/FeloniousActivity/Growing`, drag from `SourceArt/Growing/`: `SM_Pot_Fabric11L.glb` and six plant models: `SM_Plant_Seedling`, `SM_Plant_Vegetative`, `SM_Plant_Flowering`, `SM_Plant_Ripe`, `SM_Plant_Overripe` and `SM_Plant_Dead`. Leave the other plant files where they are.
2. For the plant models, if the import window shows **Vertex Color Import Option**, set it to **Replace**. The leaves' droop in week 7 is stored in the models' vertex colors, and the default can throw it away.
3. Check sizes: the pot is 28 wide and 22 tall, and the plants are 7, 33, 51 and 60 cm tall. `SM_Plant_Overripe` is 60 too, and `SM_Plant_Dead` is about 39. Add **Box Simplified Collision** to the pot only. The plant needs no collision of its own yet.

### Part 2: Build BP_Plant

1. In `Growing/`, **Blueprint Class → Actor**, named `BP_Plant`. In **Class Defaults**, tick **Replicates**.
2. **Components:**
   - `Pot`: Static Mesh, `SM_Pot_Fabric11L`, as the root (drag it onto **DefaultSceneRoot** to replace it).
   - `PlantMesh`: Static Mesh, attached to `Pot`, at location 0, 0, **19**. That's the top of the soil, from [SourceArt/README.md](../../../SourceArt/README.md). Leave its mesh empty.
   - `DebugText`: **Text Render**, attached to `Pot`, at 0, 0, 90, size 6. It's a test readout, hidden later.
   - **Plant Growth**: click **Add**, search `Plant Growth`.
3. **Select Plant Growth.** In Details:
   - **Strain:** Data Table `DT_PlantStrains`, Row Name `ShortNotice`.
   - **Rules:** Data Table `DT_PlantRules`, Row Name `VersionOne`. It's the same row named in `DT_GameRules`'s `PlantRules` column.
   - **Start Planted:** ticked for now. In part 6 you fill the pot and plant the seed yourself.
4. Compile and save.

### Part 3: Draw the plant from its look

This runs on every PC, the server included, whenever the plant changes.

1. **One function draws the plant.** In **My Blueprint**, add a function `DrawPlant` with one input, `Look`, of type **Plant Look**. Steps 3 to 7 go inside it, after a **Break Plant Look** on the input.
2. **Call it twice:** from **Event BeginPlay**, call `DrawPlant` with Plant Growth's **Get Look**, before anything else. Then, in the Event Graph, select **Plant Growth** in the Components panel, scroll its Details to **Events**, click **+** next to **On Look Changed**, and call `DrawPlant` from it too. The second one keeps it up to date. The first one matters for a player who joins: **On Look Changed** only fires on their PC when the look *changes* from what it was, so an empty pot that never changes would never be drawn there.
3. **Has Plant false:** **Set Visibility** on `PlantMesh` to off, and stop.
4. **Pick the model:** add **Select** (right-click, search `Select`), and plug **Stage** into its index. It gets one pin per stage. Set: Seed → none, Seedling → `SM_Plant_Seedling`, Vegetative → `SM_Plant_Vegetative`, Flowering → `SM_Plant_Flowering`, Ripe → `SM_Plant_Ripe`, Overripe → `SM_Plant_Overripe`, Dead → `SM_Plant_Dead`. **Set Static Mesh** on `PlantMesh` with the result.
5. **A seed has nothing to show yet.** Drag from **Stage** again and add **Not Equal (Enum)**, with its other side set to **Seed**. After Set Static Mesh, add **Set Visibility** on `PlantMesh` and plug the answer into **New Visibility**. After that, a **Branch** with the same answer in **Condition**.
6. **Size it,** from the Branch's **True** pin only. A seed has no model to measure, and measuring nothing writes red errors in the log (*Accessed None* and *Divide by zero*) until it sprouts.
   - **Pick what to measure.** A dead plant has slumped on purpose, and measuring it would stretch it back up. So add a second **Select**. Drag from **Stage**, add **Equal (Enum)**, set its other side to **Dead**, and plug its answer into the new Select's **Index**. Plug the first Select's **Return Value** into **False**. Set **True** to `SM_Plant_Flowering`.
   - **Measure it.** Drag from the second Select's **Return Value** and add **Get Bounds**. Right-click the blue **Return Value** of Get Bounds and choose **Split Struct Pin** to see the **Box Extent** inside. The mesh's height is its **Z** × 2.
   - **Scale it.** **Divide** **Height Cm** by that height, and **Set Relative Scale 3D** on `PlantMesh` with the result on X, Y and Z.

   Reading the height from the mesh means no typed numbers. A living plant on screen is always as tall as the simulation says, so swapping to the next model never makes it jump.
7. **The readout,** for a seed too: connect both the end of step 6 and the Branch's **False** pin to it. A white arrow going in can take more than one wire. **Set Text** on `DebugText` to the stage, the height and the water, joined with **Append**: `Stage`, `  `, **Height Cm** rounded, ` cm  water `, **Water Level**.
8. Compile and save.

### Part 4: Quick test with the plant's own clock

The plant can run its own clock for testing, before it's connected to the game's. This is the plugin's own test from [its README](../../../Plugins/FeloniousSim/README.md#switch-it-on-in-unreal-build-week-1).

1. Select **Plant Growth**, tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5`.
2. **Give it the lamp for now.** In the Event Graph, from **Event BeginPlay**, add **Switch Has Authority**. From **Authority**: **Get Data Table Row** with `DT_Equipment` and row `Lamp_GC75` → **Break Equipment Row** → **Make Grow Lamp Light** with its **Light Output**, **Best Distance Cm** and **Burn Distance Cm** → **Set Lamp** on Plant Growth, with **In Lamp Height Above Soil Cm** `90` and **In Lamp On** ticked. The 90 is a stand-in until the lamp's chain in week 9.
3. **Give yourself a watering key until week 8.** The pot starts less than half wet, and a plant nobody waters dries out and dies. In `BP_Player`, add a keyboard event for **5** (right-click, search `Keyboard 5`) → **Switch Has Authority** → **Authority** → **Get Actor Of Class** `BP_Plant` → its **Plant Growth** → **Add Water** with **Pot Share** `0.5`. Compile. You delete it in week 8.
4. Drag `BP_Plant` into the closet and type Location 265, 175, 0, which is where `BP_PotSpot` from week 2 stands. If you placed a pot or a plant model there by hand, delete them.
5. Press **Play** and click into the game window. Watch **water** on the readout: it starts at 0.4 and falls. Press **5** each time it drops under 0.2. That's twice, about 12 and 33 seconds in. The plant should sprout, grow and turn ripe in about 45 seconds, swapping models as it goes. At 90 cm the cheap lamp is far away, so the plant ends tall and thin, about 70 cm, with small buds.
6. Play again and never press 5. The plant stays about 10 cm tall, and dies after about 35 seconds.
7. Try `45` instead of 90 in Set Lamp, and water as in step 5. The plant grows into the lamp, burns, and dies about 40 seconds in, before it's ready. You won't see the burn until week 7 draws it, but the readout goes to `Dead`. Put it back to 90.

### Part 5: Run it on the game's clock

1. Untick **Run Own Clock**.
2. In the Event Graph, after **Switch Has Authority → Authority** on BeginPlay: **Get Game State** → **Cast To BP_GameState** → **Game Clock** → **Bind Event to On Hour Passed**. Drag from its red **Event** pin and choose **Add Custom Event**; name it `HourPassed`. From `HourPassed`, call **Advance Game Hours** on Plant Growth with **Hours** `1`.
3. Set the day to 2 minutes for testing, as in [week 4](weeks-01-04.md#part-4-test-it-with-a-two-minute-day): `RealMinutesPerGameDay` to `2` in the CSV, check, reimport.
4. Play. Press **5** each time **water** drops under 0.2, as in part 4. This time that's about two minutes in, and again three and a half minutes later. With 5 seconds per game hour, Northern Lights Auto is ready on the evening of day 4, a little over seven minutes in. Watch the readout move through the stages.
5. **Skip a night:** `fa.SkipHours 8` in the console. The plant should jump 8 hours of growth at once, because the clock rings every skipped hour.

### Part 6: Fill the pot and plant the seed

The starter kit has a bag of potting mix and seeds, as many as `StarterSeedCount` in `DT_GameRules` (3 in version one). The pot starts empty. Soil goes in first, then a seed.

1. Drag `SM_Pot_Fabric11L_Empty.glb`, `SM_SoilBag_50L.glb` and `SM_SeedPacket.glb` from `SourceArt/Growing/` into `Growing/`. Add **Box Simplified Collision** to all three.
2. Ask Claude:

   > Build weeks 5 and 6, part 6. Make two holdable items in Growing, children of the same base class as the watering can. BP_SoilBag has the mesh SM_SoilBag_50L and never runs out in version one. BP_SeedPacket has the mesh SM_SeedPacket. Its seed count starts at StarterSeedCount from the VersionOne row of DT_GameRules and is sent to every player, and it has a server-only node that takes one seed and says whether there was one. The packet starts out lying on the soil bag, so when somebody picks up an item, anything holdable that was resting on it should drop straight down onto what's underneath, here the shelf. Also give the plugin's Plant Growth component a server-only Clear Pot node that takes a dead plant out and refuses a living one, with a test. Then tell me what to change in BP_Plant.

3. **The pot remembers its soil.** In `BP_Plant`, add a variable `bHasSoil`, Boolean, **RepNotify**. In `OnRep_bHasSoil`, call `DrawPlant` with Plant Growth's **Get Look**. Then, on **Event BeginPlay** after the **Authority** pin: if **Get Look → Has Plant** is true, **Set w/ Notify bHasSoil** to true. A pot that starts with a plant in it, such as one with **Start Planted** ticked, has soil too.
4. **Draw the right pot.** At the very start of `DrawPlant`, before anything about the plant: **bHasSoil** → a **Select** with `SM_Pot_Fabric11L` for true and `SM_Pot_Fabric11L_Empty` for false → **Set Static Mesh** on `Pot`.
5. **What it does when used.** Select Plant Growth and untick **Start Planted**. Add **BPI_Usable** (Class Settings → Interfaces). In **On Used**, add a **Switch on Name** on **Action**:
   - `UseHeld`, and **Held Item** is the soil (**Cast To BP_SoilBag**), and there's no soil yet: **Set w/ Notify bHasSoil** to true.
   - `UseHeld`, and **Held Item** is the seeds (**Cast To BP_SeedPacket**), and there's soil, and **Get Look → Has Plant** is false: ask the packet for a seed. If there was one, call **Plant Seed**.
   - `Interact`, and the look's **Stage** is **Dead**: call **Clear Pot**. The soil stays in, ready for the next seed. Without this, one dead plant would block the pot for good.
6. **What it says.** In **Get Use Prompt**, the first line of this table that fits:

   | At the pot | Verb | Action | Can Use Now, or the Reason why not |
   | --- | --- | --- | --- |
   | A dead plant | `Clear it out` | `Interact` | Yes |
   | You hold the soil | `Fill pot` | `UseHeld` | `The pot is full already` when it has soil |
   | You hold the seeds | `Plant a seed` | `UseHeld` | `Needs soil first`, `Already planted` or `No seeds left` |
   | Anything else | Empty | | |

7. **Place them.** Drag `BP_SoilBag` and `BP_SeedPacket` into the closet, with the numbers of the `SoilBag` and `SeedPacket` rows of the [studio layout](../../level/studio-layout.md#placement-table): the bag on the shelf at 265, 225, 80, the packet on top of it at 250, 218, 102, both with Rotation Z 90. If you placed those two models by hand, delete them.
8. **Try it.** Play: the pot is empty. Take the seeds to it first: `Needs soil first`, and the click does nothing. Look at the shelf and press **E** to put them down on the bag. (Looking at the pot, **E** doesn't put anything down: there it means *use the pot*.) Pick up the soil: the seeds drop onto the shelf. Click on the pot, and it's full of soil. Put the bag down on the floor, take the seeds and plant one: it starts to grow.

**Optional, for feel:** the soil bag tipping, the seed pressed in, the sprout cracking up, and the two nudges on the shelf are [ready-made motions](../../animation/README.md#picking-up-planting-and-watering-weeks-3-to-8).

### Part 7: The automated test, and two players

1. `bash Tools/test-sim.sh` grows every strain for 100 in-game days and more, in seconds. It should pass.
2. `bash Tools/test-unreal.sh` does the same for Northern Lights Auto, through the Plant Growth component inside Unreal, with the test you switched on in week 1.
3. Those two don't look at *your* Blueprint. Ask Claude for [the test that checks how your Blueprints are set up](../tests-in-unreal.md#the-test-that-checks-your-blueprints), then [build one yourself](../tests-in-unreal.md#part-5-build-one-yourself): it checks that the pot shows the right plant after a day.
4. **Two players:** both windows should show the same stage and size, and the readout should agree. Press **5** in the client window: nothing happens, because **Add Water** only works on the server. That's correct. Plant the seed from the client window: it works, because it goes through the server-checked use.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Red text: *pick a Strain row… and a Rules row…* | Plant Growth's Strain or Rules is empty, or points at the wrong table |
| Red text about a *data table column* | The CSV and the table differ. Run `python3 Tools/check-data.py`, fix, **Reimport** |
| Nothing ever appears in the pot | Is the light set (part 4, step 2)? Does **Has Plant** come through true? Put a **Print String** at the start of `DrawPlant` |
| The plant grows in the server window only | `BP_Plant` doesn't have **Replicates** ticked |
| It grows, but huge or tiny | Check the divide in part 3, step 6: Height Cm ÷ (Box Extent Z × 2) |
| It never grows on the game's clock | The **Bind Event** must be after the Authority pin, and the Cast must succeed. Put a Print String on `HourPassed` |
| It dies on the morning of day 4 on the game's clock, or after half a minute on its own, and it's still small | It ran dry. Press **5** each time **water** on the readout drops under 0.2 |

**Done when:**

- [ ] `bash Tools/test-sim.sh` passes, and `bash Tools/test-unreal.sh` grows Northern Lights Auto for 100 in-game days inside Unreal
- [ ] Your own pot test is green, and goes red when you break it
- [ ] In game, a well-kept plant reaches ready, and every stage looks different
- [ ] The pot starts empty, refuses a seed until the soil is in, and the packet has one seed fewer after planting
- [ ] A dead plant can be cleared out, and a new seed goes in the same soil
- [ ] In the two-player test, both windows show the same plant at the same stage

**Commits:** `art: add the pot and the plant models`, `feature: a plant that grows through its stages on the game's clock`, `feature: fill the pot and plant a seed from the starter kit`. Set the day length back to 15 before committing the CSV.

---

## Week 7: Plant health you can see

*Idea #255.*

**Goal:** leaf color and droop show how the plant is doing. No meters. It comes before water and light so their effects show from day one. A test key sets the plant to healthy, tired and sick.

**Before you start:** weeks 5 and 6 are merged. Branch `mcp/plant-health`.

### Part 1: A leaf material that reads the plant

`SM_Plant_Seedling`, `_Vegetative`, `_Flowering`, `_Ripe` and `_Overripe` have a material slot for their green leaves, `Graybox_Leaf`. You'll make one material with knobs (parameters) that the plant turns. `SM_Plant_Dead` has no such slot. Its brown leaves are built in, so the knobs leave it alone.

1. In `Growing/`, right-click → **Material**, named `M_PlantLeaf`. Open it. Then make it two-sided:
   - Click an empty spot in the graph, away from any node. The **Details** panel now shows the material's own settings.
   - Find the **Material** section in Details and tick the box next to **Two Sided**. If you can't spot it, type `two sided` in the search box at the top of Details.

   The leaves are flat sheets with no thickness. Without this tick, you see each leaf from one side only, and from the other side it's gone. The old gray-box plants' leaves are the same, so they need it too.
2. **Color.** Add two **Vector Parameters**, `HealthyColor` (a dark green: R 0.055, G 0.15, B 0.03, which looks [right under the lamp](../../level/room-lighting.md#the-plant-under-the-lamp)) and `SickColor` (a pale straw yellow: R 0.36, G 0.28, B 0.06), and a **Scalar Parameter** `Yellowing`. A **Lerp** from HealthyColor to SickColor with Yellowing as **Alpha**.
3. **Burnt tips.** The models store two things in their **Vertex Color**. The red (**R**) says where along its leaf a point is: 0 where the leaf starts, 1 at the tip. The alpha (**A**) says how much a point may sag, and small leaves get less of it. Burnt tips use the red. Add a **Vertex Color** node. Multiply its **R** by itself, so only the tips count. Call this **Tip**. Multiply Tip by a Scalar Parameter `TipBurn`, and use that as the Alpha of a second **Lerp**, from the first Lerp's result to a Vector Parameter `BurnColor` (dark brown: R 0.05, G 0.025, B 0.01). Plug it into **Base Color**.
4. **Droop.** This is the step from [SourceArt/README.md](../../../SourceArt/README.md#importing-into-unreal). Add Scalar Parameters `Droop`, `MaxDroopCm` (default 15) and `SickDroop` (default 0.7). The droop to show is the larger of **Droop** and **Yellowing × SickDroop**, so a sick plant sags even when its water is right: a **Max** node. Call its result **Sag**. Multiply Sag by `MaxDroopCm`, then by **A × A** from the Vertex Color, then by -1. Put that into the **B** (blue, Z) of an **Append Vector**, or a **Make Float 3** with 0 for X and Y, and plug it into **World Position Offset**.
5. **Curled tips.** Brown on green is hard to see for somebody who can't tell red from green, so burnt tips also bend up. Add a Scalar Parameter `MaxCurlCm` (default 4). Multiply **Tip** from step 3 by itself, then by the Vertex Color's **A** (so small leaves curl less), by `TipBurn`, and by `MaxCurlCm`. Last, multiply by a **One Minus** node fed with **Sag** from step 4: a hanging leaf doesn't curl up, so the two never cancel out. **Add** the result to step 4's number, just before it goes into the **B** of the Append Vector.
6. **Apply** and save. Right-click `M_PlantLeaf` → **Create Material Instance**, named `MI_PlantLeaf`. Its parameters can be tuned there without touching the material.
7. Put the new material on five models: `SM_Plant_Seedling`, `_Vegetative`, `_Flowering`, `_Ripe` and `_Overripe`. For each one, double-click it in the Content Drawer. In **Details**, under **Material Slots**, find the slot named `Graybox_Leaf`. Click its material box, pick `MI_PlantLeaf`, and click **Save**. Leave `SM_Plant_Dead` as it is.
8. **See the burn.** Keep `SM_Plant_Ripe` open beside `MI_PlantLeaf`. In the instance, tick `TipBurn` and type `1`: the tips turn dark brown and bend up. Then tick `Yellowing` and type `0.8` as well: the leaves go pale and hang, and the tips stay dark. In the Ripe model's view, hold the left mouse button and drag to see the leaves from above and from below: they should be there both ways. Look at `SM_Plant_Seedling` too: its leaves are so small that you see the color but hardly any bending. Untick both.

The three looks of a leaf (color, burn, droop) are visual choices, so they belong in the material instance. What sets them, the plant's health, comes from the simulation.

**The knobs are for the healthy files, not the look files.** `SourceArt/Growing/` also has `_Thirsty`, `_Hungry` and `_Burnt` plant files. Their look is built in, partly in material slots the knobs don't reach. These steps don't use them. Use both on one plant and the effect doubles, and burnt tips are left floating apart from their leaves.

### Part 2: Turn the knobs from BP_Plant

1. In `BP_Plant`, add a variable `LeafMaterial`, type **Material Instance Dynamic**.
2. In `DrawPlant`, find the **Branch** from [weeks 5 and 6](#part-3-draw-the-plant-from-its-look) that asks if it's past the Seed stage. Right after its **True** pin, before the sizing, give the leaves that material:
   1. **Clear the old materials first.** A new model keeps the materials you set on the old one, slot for slot, so the leaf material can land on the wrong part. Drag `PlantMesh` in and add **Get Materials**. Drag from its **Return Value** and add **For Each Loop**. Wire the Branch's **True** pin into the loop. From **Loop Body**, add **Set Material** on `PlantMesh`. Plug **Array Index** into **Element Index** and leave **Material** empty.
   2. **Skip a dead plant.** From the loop's **Completed** pin, add a **Branch**. For its **Condition**, drag from **Stage**, add **Not Equal (Enum)** and set the other side to **Dead**. The next three steps go from **True**. Connect **False** straight to **Set Relative Scale 3D**, the sizing. `SM_Plant_Dead` has no `Graybox_Leaf` slot. Without this, somebody who joins late, or loads a save, while the plant is dead gets red *Accessed None* errors.
   3. Drag `PlantMesh` in → **Get Material Index**, with **Material Slot Name** `Graybox_Leaf`. It answers with the slot's number. Every other plant model here has that slot, and a seed, which has no model, never gets here.
   4. A **Branch**: is `LeafMaterial` already set (**Is Valid**)? If it isn't, **Create Dynamic Material Instance** on `PlantMesh`, with that number in **Element Index**, and store the answer in `LeafMaterial`. Don't leave **Element Index** at 0: that's the stem, which has none of your knobs, and nothing would ever change.
   5. Both ways: **Set Material by Name** on `PlantMesh`, with slot `Graybox_Leaf` and `LeafMaterial`. This has to run after every **Set Static Mesh**, because step 1 takes it off each time.
3. After that, **Set Scalar Parameter Value** on `LeafMaterial` three times: `Yellowing`, `TipBurn` and `Droop`, from **Break Plant Look**. Then connect the last one to the sizing, so it still runs.
4. Compile and save.

### Part 3: Test keys for healthy, tired and sick

**Debug Set Stress And Health** sets the plant's stress and health directly. Health decides yellowing (a plant at 0.6 health is 0.4 yellow).

1. In `BP_Player`, add keyboard events **1**, **2** and **3**, each → **Switch Has Authority** → **Authority** → **Get Actor Of Class** `BP_Plant` → its **Plant Growth** → **Debug Set Stress And Health**:

   | Key | Stress | Health | Should look |
   | --- | --- | --- | --- |
   | 1 | 0 | 1 | Healthy: green and perky |
   | 2 | 0.4 | 0.6 | Tired: paler, a little sag |
   | 3 | 0.9 | 0.2 | Sick: pale yellow and hanging |

2. Play, wait for the vegetative stage (or set the plant's test clock running), and press 1, 2 and 3 in the server window.
3. **Check a dead plant.** Stop watering the growing plant. Press `~` in the server window, type `fa.SkipHours 168` and press Enter. A week without water kills it. It should slump and turn brown.

The plant goes back to its real health within an in-game hour or so, because the simulation keeps running. To look longer, use the 15-minute day.

**In black and white:** press **Print Screen**, save the picture, and ask Claude for a gray copy of it.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The color changes but the leaves don't move, or the whole leaf turns brown when `TipBurn` is 1 | The models lost their vertex colors on import, or you imported them before 22 December 2026. Right-click each plant model → **Reimport** with **Vertex Color Import Option** set to **Replace** |
| The whole plant moves down, not the leaf tips | The Vertex Color **A** isn't in the multiply; check step 4 of part 1 |
| Nothing changes color and there's no red text | **Element Index** on **Create Dynamic Material Instance** isn't wired to **Get Material Index** (part 2, step 2), so you're coloring the stem |
| It goes back to green when the stage changes | **Set Material by Name** must run every time, after the loop, not only the first time (part 2, step 2) |
| A dead plant's leaves aren't brown, or an overripe plant's yellow leaves turn green | An old material stayed on a slot. The loop that clears them must run after every **Set Static Mesh** (part 2, step 2) |
| Red *Accessed None* errors about `LeafMaterial` with a dead plant | The **Dead** check is missing (part 2, step 2) |
| Leaves are missing, or vanish when you look from one side | **Two Sided** isn't ticked on `M_PlantLeaf` (part 1, step 1) |
| Keys do nothing | Press them in the **server** window. Click into the game window first so it has the keyboard |

**Done when:**

- [ ] Keys 1, 2 and 3 make the plant look healthy, tired and sick, and you can tell them apart from across the room
- [ ] In a black and white screenshot you can still tell healthy (1) from sick (3). Tired sits between them, so it's fine if that one is hard to tell without color
- [ ] Player 2 sees the same plant, the same color and the same droop
- [ ] A dead plant is slumped and brown, not green

**Commits:** `art: a leaf material that shows the plant's health`, `feature: the plant's leaves show how it's doing`, `tools: test keys for the plant's health`.

---

## Week 8: Watering by hand

*Ideas #254 and #268.*

**Goal:** pick up the can, look at the pot and hold the left mouse button to pour. Too little and the plant droops; too much hurts it too. The soil darkens when it's wet, and extra water drains away.

**Before you start:** week 7 is merged. Branch `mcp/watering`.

### Part 1: Where the pour speed lives

How fast the can pours is a tuning number, so it lives in data.

1. It's already there. The `WateringCan` row of `DT_Equipment` has a column `PourPotSharePerSecond`: the share of one pot the can pours each second you hold it. It starts at 0.25, a quarter of a pot per second.
2. **Reimport** `DT_Equipment`, open it, click the `WateringCan` row and check **Pour Pot Share Per Second** says 0.25.

### Part 2: Pour

1. In `BP_Plant`'s **On Used**, add a case: when **Action** is `HoldUse` and **Held Item** is your watering can Blueprint (a **Cast To** on the can succeeds):
   - **Get Data Table Row** `DT_Equipment`, `WateringCan`, and read **Pour Pot Share Per Second** from **Break Equipment Row**. That's the pour speed.
   - Call Plant Growth's **Add Water** with **Pot Share** = pour speed × **Seconds**. **Seconds** is timed by the server and is at most a quarter of a second per call (week 3), so a pour can never be bigger than the player really held it.
2. **Get Use Prompt:** holding the can, **Verb** `Pour` and **Action** `HoldUse`. The HUD shows `LMB  Pour` with a ring that fills while you hold. With nothing planted, turn **Can Use Now** off, with **Reason** `Needs soil first` when there's no soil and `Nothing planted yet` when there is.
3. Delete the **5** test key from `BP_Player`.

**The can never runs dry** in this version. The sink on the counter is where you'll fill it if that changes, and the words for it are already written.

**On Used** only runs on the server, so there's no Switch Has Authority here. The plant handles the rest: if the pot is full, the extra drains out and washes out a little of the soil's food.

**Optional, for looks:** drag `SM_WaterStream.glb` and `SM_Puddle.glb` from `SourceArt/Growing/` into `Growing/`. The stream is 100 cm long with its pivot at the top, so scaling it on Z makes it reach whatever it lands on. The puddle is for under the pot when the extra drains out. The can tips with [`Curve_WateringCan_Tilt`](../../animation/README.md#the-other-motions), forward to pour and in reverse to stop.

### Part 3: Soil that darkens

1. Make `M_Soil` in `Growing/`: Vector Parameters `DryColor` (pale brown: R 0.27, G 0.195, B 0.13) and `WetColor` (nearly black: R 0.035, G 0.02, B 0.012), which [stay apart under the lamp](../../look/visual-style.md#the-soil), a Scalar Parameter `Wetness`, a **Lerp** into **Base Color**. Lerp **Roughness** from 0.9 to 0.5 with the same Wetness, so wet soil shines a little. Make `MI_Soil` from it.
2. Open `SM_Pot_Fabric11L` and set its `Graybox_Soil` slot to `MI_Soil`.
3. In `BP_Plant`'s `DrawPlant`, right after the **Set Static Mesh** on `Pot` from weeks 5 and 6, do what week 7 did for the leaves. Do it from the **True** pin of a **Branch** on **bHasSoil**, because the empty pot has no soil to color. Connect both the last step below and the **False** pin to what came next before, so the plant is still drawn:
   1. On `Pot`, **Get Material Index** with **Material Slot Name** `Graybox_Soil`.
   2. If the variable `SoilMaterial` (**Material Instance Dynamic**) isn't set yet: **Create Dynamic Material Instance** on `Pot` with that number in **Element Index**, and store the answer there. At 0 it would copy the pot's fabric, and the soil would never darken.
   3. **Set Material by Name** on `Pot`, with slot `Graybox_Soil` and `SoilMaterial`.
   4. **Set Scalar Parameter Value** `Wetness` on `SoilMaterial`. With a plant, it's the look's **Water Level**. With soil and no plant, that number is 0, so use **Start Water** from the `VersionOne` row of `DT_PlantRules` instead (**Get Data Table Row**). Otherwise fresh soil is bone dry and darkens by itself when you plant the seed.

### Part 4: Test the three ways

Use the 2-minute day for this, as in week 4.

1. **Normal:** water once when the readout's water is low. The soil darkens; the leaves lift over the next hour.
2. **Too dry:** don't water for two in-game days. The soil turns pale, and the leaves droop.
3. **Too wet:** pour again and again before the soil dries, so it stays soaked for most of a game day. The leaves droop within a game day, even though the soil is dark. Stop watering: the plant recovers slowly, over a day or two.
4. **Two players:** pour from the client window. The server window's soil darkens too.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Holding the mouse button does nothing on the pot | Are you holding the can? Does the Cast To your can's Blueprint succeed? A Print String on **On Used** shows whether the server got the request, and with which Action |
| It fills instantly | The pour speed came through as a whole pot. Check the row in `DT_Equipment` and how it's read |
| The soil doesn't change | `MI_Soil` isn't on the pot's `Graybox_Soil` slot, **Element Index** isn't wired to **Get Material Index**, or the parameter name differs. Names must match exactly, case included |
| Overwatering never droops it | Water more often: the roots "remember" about the last day of wetness (`SoggyAverageGameHours` in `DT_PlantRules`). It takes most of a day soaked |

**Done when:**

- [ ] Watering darkens the soil, and extra water drains out (the readout's water never goes above full)
- [ ] Two dry in-game days make the leaves droop
- [ ] Keeping it soaked for most of a day makes the leaves droop within a game day, and after you stop, the plant recovers slowly
- [ ] Player 2 sees the soil darken and the leaves droop

**Commits:** `balance: the watering can's pour speed in the gear table`, `feature: hold to pour water on the plant`, `art: soil that darkens when it's wet`.

---

## Week 9: The lamp and its height

*Idea #269.*

**Goal:** the cheap grow lamp hangs on a chain in the closet. Raise it or lower it a notch at a time. Too high and the plant stretches and grows slowly; too low and the top leaves burn. Then Checkpoint A.

**Before you start:** week 8 is merged. Branch `mcp/grow-lamp`.

### How far is the lamp from the plant?

The plant model needs one number from the lamp: **the height from the soil to the lamp**. It works out the distance to the top of the plant itself. The starter lamp's row in `DT_Equipment` (`Lamp_GC75`) says it gives about a third of full light at its best distance, 40 cm from the top of the plant, and burns closer than 25 cm. A well-kept plant needs the lamp raised as it grows.

### Part 1: The lamp's chain in data

1. It's already there. The `Lamp_GC75` row of `DT_Equipment` has four columns for the chain, all in centimeters above the soil: `HangMinCm` (25, the lowest notch), `HangMaxCm` (140, the highest), `HangStepCm` (5, one notch) and `HangStartCm` (80, where it hangs on day 1, as the [studio layout](../../level/studio-layout.md) hangs it). That makes notch 0 the lowest and notch 23 the highest, and the lamp starts on notch 11.
2. **Reimport** `DT_Equipment`, open it, click the `Lamp_GC75` row and check those four numbers.

### Part 2: Build BP_GrowLamp

1. Drag `SM_GrowLamp_GC75.glb` and `SM_LampHanger.glb` from `SourceArt/Growing/` into `Growing/`. The lamp's pivot is its top center, where it hangs. The hanger is 100 cm long with its pivot at the top, so scaling it on Z sets the chain's length.
2. Make `BP_GrowLamp` (Actor, **Replicates**). Components:
   - `Hook`: a **Scene** component as the root. This is the point on the closet ceiling the chain hangs from.
   - `Chain`: Static Mesh `SM_LampHanger`, attached to `Hook` at 0, 0, 0.
   - `Lamp`: Static Mesh `SM_GrowLamp_GC75`, attached to `Hook`.
   - `Light`: a **Rect Light** attached to `Lamp`, pointing straight down. Move your closet Rect Light's settings from [session 14](../first-month/week-3.md#session-14-light-the-studio) onto it, then delete the old one from the level. Its Intensity is 40 lumens ([why so few](../../level/room-lighting.md#the-closet-lamp-closet_growlight)).
3. **Variables:** `Notch` (Integer, **RepNotify**), and `Plant` (type `BP_Plant`, Object Reference, **Instance Editable**).
4. **OnRep_Notch: hang the lamp, and tell the plant.** Unreal made this function when you set `Notch` to RepNotify. It runs on every PC whenever the notch changes. Double-click it under **My Blueprint → Functions**:
   1. Drag from the white arrow of the first node, type `Get Data Table Row` and press Enter. Set **Data Table** to `DT_Equipment` and **Row Name** to `Lamp_GC75`. Drag from its **Out Row** pin, type `Break Equipment Row` and press Enter. That node has the chain's numbers and the light's.
   2. **How high the lamp hangs above the soil: Hang Min Cm + Notch × Hang Step Cm.** Drag `Notch` in from **My Blueprint** and choose **Get Notch**. Drag from its pin, type `*` and choose **Multiply**, and drag **Hang Step Cm** onto the other pin. Drag from the result, type `+` and choose **Add**, and drag **Hang Min Cm** onto the other pin. Right-click the result pin, choose **Promote to Local Variable**, and name it `HeightCm`. Drag from the **Row Found** arrow to this new **Set** node.
   3. **How long the chain is: the hook's height − the pot's height − 19 − HeightCm.** The 19 is the top of the soil in the pot model. The hook's height is `Hook` → **Get World Location**, and the pot's is `Plant` → **Get Actor Location**: right-click the yellow pin of each, choose **Split Struct Pin**, and use the **Z**. Take them off one another with **Subtract** nodes (type `-`), promote the result to a local variable named `ChainCm`, and connect its **Set** node after the first. At notch 11 it's 260 − 0 − 19 − 80 = 161.
   4. Drag `Chain` in, choose **Get Chain**, drag from its pin and add **Set Relative Scale 3D**. Split its yellow pin: X 1, Y 1, and Z is `ChainCm` ÷ 100. Drag `Lamp` in the same way and add **Set Relative Location**: X 0, Y 0, and Z is `ChainCm` × -1.
   5. Only the server tells the plant. Drag from the last white arrow and add **Switch Has Authority**. Drag `Plant` in, choose **Get Plant**, drag from its pin and type `Get Plant Growth`, then drag from that pin and add **Set Lamp**. Connect the **Authority** arrow to it.
   6. On Set Lamp, **In Lamp** comes from **Make Grow Lamp Light**, filled from the Break Equipment Row node as in week 5. **In Lamp Height Above Soil Cm** is `HeightCm`. Tick **In Lamp On**: version one's lamp stays on day and night, and a timer comes with version 4.

   Send `HeightCm` itself, never a height measured off the lamp or the chain. The save keeps this number, and the lamp finds its notch from it the next time you play, so a height that's a few centimeters off would move the lamp again at every load.
5. **Add BPI_Usable.** **On Used:** `AdjustUp` (the mouse wheel rolled forward, from week 3) raises one notch and `AdjustDown` lowers one, kept between 0 and the top notch, which is (Hang Max Cm − Hang Min Cm) ÷ Hang Step Cm, with a **Clamp (Integer)**. The server steps it one notch per call, so a player's PC never says what height to use. **Get Use Prompt:** **Verb** `Raise or lower`, **Action** `Adjust`; at the top or bottom notch, add the reason (`As high as it goes`).
6. **Hang the lamp where it was left.** When the game starts, the lamp asks the pot which notch to start on. In a new run the pot says the starting notch: notch 11, 80 cm above the soil. That height grows a plant you can sell even if nobody touches the lamp ([why](../../demo/first-ten-minutes.md#measured-what-first-timer-habits-do-to-the-first-harvest)). Once the game saves (week 20), the pot says the notch you left the lamp on. The question is a node Claude has written, **Get Lamp Start Notch**. In `BP_GrowLamp`, open the **Event Graph** tab:
   1. Drag from the white arrow of **Event BeginPlay** onto empty space, type `Switch Has Authority` and press Enter. (If the graph has no Event BeginPlay, right-click empty space and type `BeginPlay`.)
   2. Drag from the **Authority** arrow, type `Get Data Table Row` and press Enter. On the new node, set **Data Table** to `DT_Equipment` and **Row Name** to `Lamp_GC75`.
   3. In **My Blueprint** on the left, drag `Plant` into the graph and choose **Get Plant**. Drag from its blue pin, type `Get Plant Growth` and press Enter. Drag from that node's blue pin, type `Get Lamp Start Notch` and press Enter.
   4. Drag from **Out Row** on the Get Data Table Row node to **Lamp Row** on the Get Lamp Start Notch node.
   5. Drag `Notch` in from **My Blueprint** and choose **Set Notch**. Drag from the **Row Found** arrow of Get Data Table Row to the white arrow on the left of Set Notch, and from **Return Value** of Get Lamp Start Notch to the **Notch** pin.
   6. Drag from the **Remote** arrow of Switch Has Authority, type `OnRep_Notch` and press Enter. On a joining player's PC it only runs by itself when the notch isn't 0, so without this a lamp at its lowest notch would hang at the wrong height there.
   7. Click **Compile**, then **Save**.

   That's all the lamp does on BeginPlay. Setting a RepNotify variable in Blueprints runs its OnRep on the server too, so the plant hears the height straight away. Don't type a notch in here or add a **Set Lamp** of your own: the plant believes the last thing its lamp says, so a fixed height here would drop a raised lamp onto the plant at every load.
7. **The lamp's glow:** give the lamp's `Graybox_Emitter` slot a glowing material, as in [Lamp glow](../../level/room-effects.md#lamp-glow).
8. In `BP_Plant`, delete the BeginPlay **Set Lamp** from week 5. The lamp tells the plant now.
9. **Place it:** drag `BP_GrowLamp` into the closet and type Location 265, 175, 260, the `LampHanger` row of the [studio layout](../../level/studio-layout.md#placement-table). That puts `Hook` on the ceiling above the pot. If you placed `GrowLamp` and `LampHanger` by hand, delete both. In the new lamp's Details, set **Plant** to the `BP_Plant` in the level.

**Optional, for feel:** let the lamp settle on its chain with [`Curve_Lamp_Notch`, and swing with `Curve_Lamp_Sway`](../../animation/README.md#the-lamp-trimming-and-weighing-weeks-9-to-12).

### Part 3: Too high, too low, just right

Use the 2-minute day.

Press **Play**. The lamp should hang 80 cm above the soil. To see what the plant was told, press `~` in the server window, type `fa.Look`, press Enter and look for the line that starts with `Lamp over BP_Plant`. Then:

1. **Too low:** once the plant is in its growing stage, lower the lamp to the bottom notch. Within an in-game day the top leaf tips go brown. Raise it a few notches: the burn stops spreading. It doesn't go away; burnt leaves stay burnt.
2. **Too high:** start a new plant with the lamp at the top notch and leave it. It grows slowly and ends tall and thin for its size. If it doesn't look stretched enough, scale `PlantMesh`'s X and Y down with **Legginess** in `BP_Plant` (for example, X and Y × (1 − 0.4 × Legginess)). That 0.4 is only how thin it's drawn, not a tuning number for the game.
3. **Just right:** keep the lamp about 40 cm above the top of the plant as it grows. That's roughly the height of two pots. The readout says how tall the plant is.
4. **Two players:** move the lamp from the client window. The server window sees it move, and the plant there reacts.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No prompt when looking at the lamp or chain | The look-at trace needs something to hit: add box collision to `SM_GrowLamp_GC75` and `SM_LampHanger`, as in week 2 |
| The lamp moves but the plant doesn't care | Is **Plant** set on the lamp in the level? Is Set Lamp after the Authority pin? Press `~` and type `fa.Look` in the server window: the height should change with every notch, from 25 to 140 |
| No burn at the lowest notch | `fa.Look` should say 25 cm there. If it says more, **Set Lamp** isn't getting `HeightCm` (Part 2, step 4) |
| `fa.Look` says 80 cm but the lamp hangs higher or lower than that | The chain's length is off: check the 19 and the order of the subtractions (Part 2, step 4). The plant goes by the number, not by the picture |
| The chain stretches the wrong way | The hanger's pivot is its top: check `Chain` sits at the hook, and that `Lamp` moves down (negative Z) |
| The lamp hangs at its lowest notch as soon as you press Play | It couldn't ask the pot. Click the lamp in the level and check that **Plant** is set in Details, and that **Out Row** goes to **Lamp Row** (Part 2, step 6) |

### Part 4: The session log

Checkpoint A is the first time somebody new plays, so the game starts keeping notes for you: a plain text file of what happened and when, which `bash Tools/replay-session.sh` turns into a page of facts. [The session log](../../playtest/session-log.md#hook-it-up-in-week-9) has the message for Claude, how to start a log and how to read the report.

**You should see:** a new file in `Saved/Playtest/` while you play, and a report that says *the same plant as in the game*.

### Checkpoint A

Grow one plant to ready with good care, and let another die of neglect. Both should be obvious just by looking.

1. Keep the closet plant and look after it: water when the soil goes pale, and keep the lamp about 40 cm above it.
2. For the neglected one, copy both the plant and its lamp out of the closet, onto the free floor beside the foot of the mattress:
   1. In `L_Studio`, click the closet's `BP_Plant`, hold **Ctrl** and click `BP_GrowLamp`. Press **Ctrl+D**: both are copied. Click the new plant on its own and type Location -230, 0, 0. Click the new lamp on its own and type -230, 0, 260. The lamp hangs as high as before, and both are clear of the mattress, the door and the place where you wake up.
   2. Click the new plant, then its **Plant Growth** component in Details. Tick **Start Planted**, since nobody plants this one. The tick is only for this copy.
   3. Click the new lamp. In Details, check that **Plant** names the new plant, and pick it if it doesn't. Otherwise this lamp lights the closet's plant.
   4. Never water it, and don't touch its lamp. It comes up, stays small, droops, turns yellow and dies after about six minutes of the 2-minute day.

   Delete both copies when you're done, before you commit.
3. Run the game with the 2-minute day until the closet plant is ready, about seven minutes.
4. Ask someone else to look at both without telling them which is which: *"Which of these is doing well?"*
5. If they can't tell at a glance, the plant's looks need more contrast: change the colors and the `MaxDroopCm` in `MI_PlantLeaf` until they can. That's tuning in the material instance, not code.
6. Then the first-timer: 15 minutes with one person who hasn't seen the game. [Checkpoint A in the playtest kit](../../playtest/README.md#checkpoint-a-week-9) says what to look for and when to worry, and the [session script](../../playtest/running-a-session.md) has the words.

**Done when:**

- [ ] The lamp at its lowest notch shows burn within an in-game day, and raising it stops the burn spreading
- [ ] The lamp moves the same in both windows, and the plant reacts in both
- [ ] A log of your own day replays as *the same plant as in the game*
- [ ] **Checkpoint A:** one plant grown to ready with good care and one dead of neglect, and someone else can tell which is which by looking
- [ ] One first-timer has played for 15 minutes while you watched, and you've written down where they stalled

**Commits:** `feature: raise and lower the grow lamp on its chain`, `art: the grow lamp glows`, `tools: the game keeps a session log for playtests`. Then tick **Weeks 5 to 9** on the [roadmap](../../roadmap.md).

---

[← Weeks 1 to 4](weeks-01-04.md) · [Build weeks](README.md) · [Weeks 10 to 13: harvest, the scale and the name →](weeks-10-13.md)
