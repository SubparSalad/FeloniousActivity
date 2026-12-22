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

**Goal:** you start with the starter kit: a pot of soil, a cheap lamp and three seeds of Short Notice. A planted seed moves through seedling, growing, flowering and ready, on the game's clock, and looks different every in-game day.

**Before you start:** weeks 1 to 4 are merged: the plugin is on, `DT_PlantStrains`, `DT_PlantRules` and `DT_Equipment` are imported, and the Game Clock runs. Start a branch: ask Claude to create `mcp/plant` and switch to it.

### Part 1: Bring in the pot and the plant models

1. Into `Content/FeloniousActivity/Growing`, drag from `SourceArt/Growing/`: `SM_Pot_Fabric11L.glb` and the four plant models, `SM_Plant_Seedling`, `SM_Plant_Vegetative`, `SM_Plant_Flowering` and `SM_Plant_Ripe`.
2. For the plant models, if the import window shows **Vertex Color Import Option**, set it to **Replace**. The leaves' droop in week 7 is stored in the models' vertex colors, and the default can throw it away.
3. Check sizes: the pot is 28 wide and 22 tall, and the plants are 7, 33, 51 and 60 cm tall. Add **Box Simplified Collision** to the pot only. The plant needs no collision of its own yet.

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
   - **Start Planted:** ticked for now. Part 6 plants it from the seed packet instead.
4. Compile and save.

### Part 3: Draw the plant from its look

This runs on every PC, the server included, whenever the plant changes.

1. **One function draws the plant.** In **My Blueprint**, add a function `DrawPlant` with one input, `Look`, of type **Plant Look**. Steps 3 to 6 go inside it, after a **Break Plant Look** on the input.
2. **Call it twice:** from **Event BeginPlay**, call `DrawPlant` with Plant Growth's **Get Look**, before anything else. Then, in the Event Graph, select **Plant Growth** in the Components panel, scroll its Details to **Events**, click **+** next to **On Look Changed**, and call `DrawPlant` from it too. The second one keeps it up to date. The first one matters for a player who joins: **On Look Changed** only fires on their PC when the look *changes* from what it was, so an empty pot that never changes would never be drawn there.
3. **Has Plant false:** **Set Visibility** on `PlantMesh` to off, and stop.
4. **Pick the model:** add **Select** (right-click, search `Select`), and plug **Stage** into its index. It gets one pin per stage. Set: Seed → none, Seedling → `SM_Plant_Seedling`, Vegetative → `SM_Plant_Vegetative`, Flowering → `SM_Plant_Flowering`, Ripe and Overripe → `SM_Plant_Ripe`, Dead → `SM_Plant_Flowering`. **Set Static Mesh** on `PlantMesh` with the result, and **Set Visibility** on unless it's the Seed stage.
5. **Size it:** from the chosen mesh, **Get Bounds** gives a **Box Extent**. The mesh's height is its **Z** × 2. **Divide** **Height Cm** by that, and **Set Relative Scale 3D** on `PlantMesh` with the result on X, Y and Z. Reading the height from the mesh means no typed numbers, and the plant on screen is always as tall as the simulation says, so swapping to the next model never makes it jump.
6. **The readout:** **Set Text** on `DebugText` to the stage, the height and the water, joined with **Append**: `Stage`, `  `, **Height Cm** rounded, ` cm  water `, **Water Level**.
7. Compile and save.

### Part 4: Quick test with the plant's own clock

The plant can run its own clock for testing, before it's connected to the game's. This is the plugin's own test from [its README](../../../Plugins/FeloniousSim/README.md#switch-it-on-in-unreal-build-week-1).

1. Select **Plant Growth**, tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5`.
2. **Give it the lamp for now.** In the Event Graph, from **Event BeginPlay**, add **Switch Has Authority**. From **Authority**: **Get Data Table Row** with `DT_Equipment` and row `Lamp_GC75` → **Break Equipment Row** → **Make Grow Lamp Light** with its **Light Output**, **Best Distance Cm** and **Burn Distance Cm** → **Set Lamp** on Plant Growth, with **In Lamp Height Above Soil Cm** `90` and **In Lamp On** ticked. The 90 is a stand-in until the lamp's chain in week 9.
3. Drag `BP_Plant` onto the `BP_PotSpot` in the closet from week 2.
4. Play. The plant should sprout, grow and turn ripe in about 45 seconds, swapping models as it goes. At 90 cm the cheap lamp is weak, so it ends small.
5. Try `45` instead of 90 in Set Lamp: the leaves burn as the plant grows into the lamp. You won't see burn until week 7 draws it, but the plant ends smaller. Put it back to 90.

### Part 5: Run it on the game's clock

1. Untick **Run Own Clock**.
2. In the Event Graph, after **Switch Has Authority → Authority** on BeginPlay: **Get Game State** → **Cast To BP_GameState** → **Game Clock** → **Bind Event to On Hour Passed**. Drag from its red **Event** pin and choose **Add Custom Event**; name it `HourPassed`. From `HourPassed`, call **Advance Game Hours** on Plant Growth with **Hours** `1`.
3. **A watering stand-in until week 8.** The pot dries out in about a game day and a half, and the can isn't wired to the plant yet. In `BP_Player`, add a keyboard event for **5** (right-click, search `Keyboard 5`) → **Switch Has Authority** → **Authority** → **Get Actor Of Class** `BP_Plant` → **Add Water** with **Pot Share** `0.5`. Delete it in week 8.
4. Set the day to 2 minutes for testing, as in [week 4](weeks-01-04.md#part-4-test-it-with-a-two-minute-day): `RealMinutesPerGameDay` to `2` in the CSV, check, reimport.
5. Play. Press **5** about once a game day. With 5 seconds per game hour, Short Notice is ready on about game day 3.6, roughly seven minutes in. Watch the readout move through the stages.
6. **Skip a night:** `fa.SkipHours 8` in the console. The plant should jump 8 hours of growth at once, because the clock rings every skipped hour.

### Part 6: Plant it from the seed packet

The starter kit has seeds, as many as `StarterSeedCount` in `DT_GameRules` (3 in version one).

1. Ask Claude:

   > Build weeks 5 and 6, part 6. Make BP_SeedPacket in Growing, a holdable item like the watering can, whose seed count starts at StarterSeedCount from the VersionOne row of DT_GameRules and is sent to every player. Using it on BP_Plant when the pot is empty should plant a seed and take one from the packet, on the server. Its mesh is SM_SeedPacket from SourceArt/Growing. Then tell me what to change in BP_Plant.

2. In `BP_Plant`, untick **Start Planted**. Add **BPI_Usable** (Class Settings → Interfaces). In **On Used**: when **Action** is `UseHeld`, **Held Item** is a `BP_SeedPacket` (**Cast To BP_SeedPacket**) and Plant Growth's **Get Look → Has Plant** is false, ask the packet to use a seed and call **Plant Seed**. Claude's answer says which node takes the seed.
3. **Get Use Prompt:** holding the packet at an empty pot, **Verb** `Plant a seed`, **Action** `UseHeld`, **Can Use Now** ticked. Holding it at a pot that already has a plant, the same verb with **Can Use Now** off and **Reason** `Already planted`, so the press says why it does nothing. Otherwise, an empty verb.
4. Put the seed packet on the closet shelf, on top of the soil bag, where the [studio layout](../../level/studio-layout.md#placement-table) has it. Play: the pot starts empty, and planting starts the growth.

**Optional, for feel:** the soil bag tipping, the seed pressed in, the sprout cracking up, and the two nudges on the shelf are [ready-made motions](../../animation/README.md#picking-up-planting-and-watering-weeks-3-to-8).

### Part 7: The automated test, and two players

1. `bash Tools/test-sim.sh` grows every strain for 100 in-game days and more, in seconds. It should pass.
2. `bash Tools/test-unreal.sh` does the same for Short Notice, through the Plant Growth component inside Unreal, with the test you switched on in week 1.
3. Those two don't look at *your* Blueprint. Ask Claude for [the test that checks how your Blueprints are set up](../tests-in-unreal.md#the-test-that-checks-your-blueprints), then [build one yourself](../tests-in-unreal.md#part-5-build-one-yourself): it checks that the pot shows the right plant after a day.
4. **Two players:** both windows should show the same stage and size, and the readout should agree. Press **5** in the client window: nothing happens, because **Add Water** only works on the server. That's correct. Plant the seed from the client window: it works, because it goes through the server-checked use.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Red text: *pick a Strain row… and a Rules row…* | Plant Growth's Strain or Rules is empty, or points at the wrong table |
| Red text about a *data table column* | The CSV and the table differ. Run `python3 Tools/check-data.py`, fix, **Reimport** |
| Nothing ever appears in the pot | Is the light set (part 4, step 2)? Does **Has Plant** come through true? Put a **Print String** at the start of `DrawPlant` |
| The plant grows in the server window only | `BP_Plant` doesn't have **Replicates** ticked |
| It grows, but huge or tiny | Check the divide in part 3, step 5: Height Cm ÷ (Box Extent Z × 2) |
| It never grows on the game's clock | The **Bind Event** must be after the Authority pin, and the Cast must succeed. Put a Print String on `HourPassed` |
| It dies on day 2 | It ran dry: press **5** more often, or watch **water** on the readout |

**Done when:**

- [ ] `bash Tools/test-sim.sh` passes, and `bash Tools/test-unreal.sh` grows Short Notice for 100 in-game days inside Unreal
- [ ] Your own pot test is green, and goes red when you break it
- [ ] In game, a well-kept plant reaches ready, and every stage looks different
- [ ] Planted from the seed packet, which then has one seed fewer
- [ ] In the two-player test, both windows show the same plant at the same stage

**Commits:** `art: add the pot and the plant's gray-box stages`, `feature: a plant that grows through its stages on the game's clock`, `feature: plant a seed from the starter kit`. Set the day length back to 15 before committing the CSV.

---

## Week 7: Plant health you can see

*Idea #255.*

**Goal:** leaf color and droop show how the plant is doing. No meters. It comes before water and light so their effects show from day one. A test key sets the plant to healthy, tired and sick.

**Before you start:** weeks 5 and 6 are merged. Branch `mcp/plant-health`.

### Part 1: A leaf material that reads the plant

The plant models share one material slot for leaves, `Graybox_Leaf`. You'll make one material with knobs (parameters) that the plant turns.

1. In `Growing/`, right-click → **Material**, named `M_PlantLeaf`. Open it.
2. **Color.** Add two **Vector Parameters**, `HealthyColor` (a dark green: R 0.055, G 0.15, B 0.03, which looks [right under the lamp](../../level/room-lighting.md#the-plant-under-the-lamp)) and `SickColor` (a pale straw yellow: R 0.36, G 0.28, B 0.06), and a **Scalar Parameter** `Yellowing`. A **Lerp** from HealthyColor to SickColor with Yellowing as **Alpha**.
3. **Burnt tips.** The models store two things in their **Vertex Color**. The red (**R**) says where along its leaf a point is: 0 where the leaf starts, 1 at the tip. The alpha (**A**) says how much a point may sag, and small leaves get less of it. Burnt tips use the red. Add a **Vertex Color** node. Multiply its **R** by itself, so only the tips count. Call this **Tip**. Multiply Tip by a Scalar Parameter `TipBurn`, and use that as the Alpha of a second **Lerp**, from the first Lerp's result to a Vector Parameter `BurnColor` (dark brown: R 0.05, G 0.025, B 0.01). Plug it into **Base Color**.
4. **Droop.** This is the step from [SourceArt/README.md](../../../SourceArt/README.md#importing-into-unreal). Add Scalar Parameters `Droop`, `MaxDroopCm` (default 15) and `SickDroop` (default 0.7). The droop to show is the larger of **Droop** and **Yellowing × SickDroop**, so a sick plant sags even when its water is right: a **Max** node. Call its result **Sag**. Multiply Sag by `MaxDroopCm`, then by **A × A** from the Vertex Color, then by -1. Put that into the **B** (blue, Z) of an **Append Vector**, or a **Make Float 3** with 0 for X and Y, and plug it into **World Position Offset**.
5. **Curled tips.** Brown on green is hard to see for somebody who can't tell red from green, so burnt tips also bend up. Add a Scalar Parameter `MaxCurlCm` (default 4). Multiply **Tip** from step 3 by itself, then by the Vertex Color's **A** (so small leaves curl less), by `TipBurn`, and by `MaxCurlCm`. Last, multiply by a **One Minus** node fed with **Sag** from step 4: a hanging leaf doesn't curl up, so the two never cancel out. **Add** the result to step 4's number, just before it goes into the **B** of the Append Vector.
6. **Apply** and save. Right-click `M_PlantLeaf` → **Create Material Instance**, named `MI_PlantLeaf`. Its parameters can be tuned there without touching the material.
7. Open each of the four plant models and set their `Graybox_Leaf` slot to `MI_PlantLeaf`.
8. **See the burn.** Keep `SM_Plant_Ripe` open beside `MI_PlantLeaf`. In the instance, tick `TipBurn` and type `1`: the tips turn dark brown and bend up. Then tick `Yellowing` and type `0.8` as well: the leaves go pale and hang, and the tips stay dark. Look at `SM_Plant_Seedling` too: its leaves are so small that you see the color but hardly any bending. Untick both.

The three looks of a leaf (color, burn, droop) are visual choices, so they belong in the material instance. What sets them, the plant's health, comes from the simulation.

### Part 2: Turn the knobs from BP_Plant

1. In `BP_Plant`, add a variable `LeafMaterial`, type **Material Instance Dynamic**.
2. In `DrawPlant`, right after **Set Static Mesh**: **Create Dynamic Material Instance** on `PlantMesh` using **Material Slot Name** `Graybox_Leaf` (only if `LeafMaterial` isn't set yet; store it), then **Set Material by Name** on `PlantMesh` with slot `Graybox_Leaf` and `LeafMaterial`. Do this after every **Set Static Mesh**: swapping the model puts its own material back.
3. Then **Set Scalar Parameter Value** on `LeafMaterial` three times: `Yellowing`, `TipBurn` and `Droop`, from **Break Plant Look**.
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

The plant goes back to its real health within an in-game hour or so, because the simulation keeps running. To look longer, use the 15-minute day.

**In black and white:** press **Print Screen**, save the picture, and ask Claude for a gray copy of it.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The color changes but the leaves don't move, or the whole leaf turns brown when `TipBurn` is 1 | The models lost their vertex colors on import, or you imported them before 22 December 2026. Right-click each plant model → **Reimport** with **Vertex Color Import Option** set to **Replace** |
| The whole plant moves down, not the leaf tips | The Vertex Color **A** isn't in the multiply; check step 4 of part 1 |
| It goes back to green when the stage changes | **Set Material by Name** must come after every Set Static Mesh (part 2, step 2) |
| Keys do nothing | Press them in the **server** window. Click into the game window first so it has the keyboard |

**Done when:**

- [ ] Keys 1, 2 and 3 make the plant look healthy, tired and sick, and you can tell them apart from across the room
- [ ] In a black and white screenshot you can still tell healthy (1) from sick (3). Tired sits between them, so it's fine if that one is hard to tell without color
- [ ] Player 2 sees the same plant, the same color and the same droop

**Commits:** `art: a leaf material that shows the plant's health`, `feature: the plant's leaves show how it's doing`, `tools: test keys for the plant's health`.

---

## Week 8: Watering by hand

*Ideas #254 and #268.*

**Goal:** pick up the can, look at the pot and hold the left mouse button to pour. Too little and the plant droops; too much hurts it too. The soil darkens when it's wet, and extra water drains away.

**Before you start:** week 7 is merged. Branch `mcp/watering`.

### Part 1: Where the pour speed lives

How fast the can pours is a tuning number, so it lives in data.

1. Ask Claude:

   > Build week 8, part 1. Add the watering can's pour speed, as the share of a pot it pours per second, to the WateringCan row of DT_Equipment, using its Effect and EffectAmount columns if they fit, with check-data.py updated in the same commit. Start at a quarter of a pot per second. Then tell me how BP_Plant should read it.

2. **Reimport** `DT_Equipment` and check the row.

### Part 2: Pour

1. In `BP_Plant`'s **On Used**, add a case: when **Action** is `HoldUse` and **Held Item** is your watering can Blueprint (a **Cast To** on the can succeeds):
   - **Get Data Table Row** `DT_Equipment`, `WateringCan`, and read the pour speed the way Claude said.
   - Call Plant Growth's **Add Water** with **Pot Share** = pour speed × **Seconds**. **Seconds** is timed by the server and is at most a quarter of a second per call (week 3), so a pour can never be bigger than the player really held it.
2. **Get Use Prompt:** holding the can, **Verb** `Pour` and **Action** `HoldUse`. The HUD shows `LMB  Pour` with a ring that fills while you hold.
3. Delete the **5** test key from `BP_Player`.

**On Used** only runs on the server, so there's no Switch Has Authority here. The plant handles the rest: if the pot is full, the extra drains out and washes out a little of the soil's food.

**Optional, for looks:** drag `SM_WaterStream.glb` and `SM_Puddle.glb` from `SourceArt/Growing/` into `Growing/`. The stream is 100 cm long with its pivot at the top, so scaling it on Z makes it reach whatever it lands on. The puddle is for under the pot when the extra drains out. The can tips with [`Curve_WateringCan_Tilt`](../../animation/README.md#the-other-motions), forward to pour and in reverse to stop.

### Part 3: Soil that darkens

1. Make `M_Soil` in `Growing/`: Vector Parameters `DryColor` (pale brown: R 0.27, G 0.195, B 0.13) and `WetColor` (nearly black: R 0.035, G 0.02, B 0.012), which [stay apart under the lamp](../../visual-style.md#the-soil), a Scalar Parameter `Wetness`, a **Lerp** into **Base Color**. Lerp **Roughness** from 0.9 to 0.5 with the same Wetness, so wet soil shines a little. Make `MI_Soil` from it.
2. Open `SM_Pot_Fabric11L` and set its `Graybox_Soil` slot to `MI_Soil`.
3. In `BP_Plant`, on BeginPlay (every PC, before the Switch), **Create Dynamic Material Instance** on `Pot` for slot `Graybox_Soil`, and store it as `SoilMaterial`. Put this before the BeginPlay call to `DrawPlant`, so the material exists when the plant is first drawn. In `DrawPlant`, **Set Scalar Parameter Value** `Wetness` on `SoilMaterial` to **Water Level**. The pot never changes mesh, so this one needs no re-applying.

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
| The soil doesn't change | `MI_Soil` isn't on the pot's `Graybox_Soil` slot, or the parameter name differs. Names must match exactly, case included |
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

1. Ask Claude:

   > Build week 9, part 1. The grow lamp hangs on a chain with notches. Put the notch spacing and the number of notches in data, wherever fits best with DT_Equipment and check-data.py, so the lowest notch hangs the lamp about 25 cm above the soil and the highest about 140 cm. Add the notch it starts at too, the one nearest 80 cm above the soil, as docs/level/studio-layout.md hangs it. Tell me the row and column names.

2. Reimport whichever table changed.

### Part 2: Build BP_GrowLamp

1. Drag `SM_GrowLamp_GC75.glb` and `SM_LampHanger.glb` from `SourceArt/Growing/` into `Growing/`. The lamp's pivot is its top center, where it hangs. The hanger is 100 cm long with its pivot at the top, so scaling it on Z sets the chain's length.
2. Make `BP_GrowLamp` (Actor, **Replicates**). Components:
   - `Hook`: a **Scene** component as the root. This is the point on the closet ceiling the chain hangs from.
   - `Chain`: Static Mesh `SM_LampHanger`, attached to `Hook` at 0, 0, 0.
   - `Lamp`: Static Mesh `SM_GrowLamp_GC75`, attached to `Hook`.
   - `Light`: a **Rect Light** attached to `Lamp`, pointing straight down. Move your closet Rect Light's settings from [session 14](../first-month/week-3.md#session-14-light-the-studio) onto it, then delete the old one from the level. Its Intensity is 40 lumens ([why so few](../../level/room-lighting.md#the-closet-lamp-closet_growlight)).
3. **Variables:** `Notch` (Integer, **RepNotify**), and `Plant` (type `BP_Plant`, Object Reference, **Instance Editable**).
4. **OnRep_Notch** (every PC): read the notch spacing and count from the data table, work out the chain length so the lamp hangs at that notch, **Set Relative Scale 3D** on `Chain` with Z = length ÷ 100, and **Set Relative Location** on `Lamp` at Z = -length. Then, only on the server (**Switch Has Authority → Authority**), tell the plant:
   - Lamp height above soil = `Hook`'s **World Location Z** − the chain length you just worked out − (`Plant`'s **Actor Location Z** + 19). The 19 is the top of the soil in the pot model. Don't read it from `Lamp`: if you make the lamp glide to its notch later, it's still at the old height when this runs.
   - Light: **Get Data Table Row** `DT_Equipment`, `Lamp_GC75` → **Break Equipment Row** → **Make Grow Lamp Light**, as in week 5.
   - `Plant` → **Plant Growth** → **Set Lamp** with the light, the height and **Lamp On** ticked. Version one's lamp stays on day and night; a timer comes with version 4.
5. **Add BPI_Usable.** **On Used:** `AdjustUp` (the mouse wheel rolled forward, from week 3) raises one notch and `AdjustDown` lowers one, kept between 0 and the top notch with a **Clamp (Integer)**. The server steps it one notch per call, so a player's PC never says what height to use. **Get Use Prompt:** **Verb** `Raise or lower`, **Action** `Adjust`; at the top or bottom notch, add the reason (`As high as it goes`).
6. **Event BeginPlay → Switch Has Authority → Authority:** set **Notch** to the starting notch from the data, about 80 cm above the soil, so the plant gets a lamp height from the start. That height grows a plant you can sell even if nobody touches the lamp ([why](../../first-ten-minutes.md#measured-what-first-timer-habits-do-to-the-first-harvest)). Because setting a RepNotify variable in Blueprints runs its OnRep on the server too, the plant hears about it straight away.
7. **The lamp's glow:** give the lamp's `Graybox_Emitter` slot a glowing material, as in [Lamp glow](../../level/room-effects.md#lamp-glow).
8. In `BP_Plant`, delete the BeginPlay **Set Lamp** from week 5. The lamp tells the plant now.
9. **Place it:** drag `BP_GrowLamp` into the closet with `Hook` on the ceiling above the pot. In its Details, set **Plant** to the `BP_Plant` in the level.

**Optional, for feel:** let the lamp settle on its chain with [`Curve_Lamp_Notch`, and swing with `Curve_Lamp_Sway`](../../animation/README.md#the-lamp-trimming-and-weighing-weeks-9-to-12).

### Part 3: Too high, too low, just right

Use the 2-minute day.

1. **Too low:** once the plant is in its growing stage, lower the lamp to the bottom notch. Within an in-game day the top leaf tips go brown. Raise it a few notches: the burn stops spreading. It doesn't go away; burnt leaves stay burnt.
2. **Too high:** start a new plant with the lamp at the top notch and leave it. It grows slowly and ends tall and thin for its size. If it doesn't look stretched enough, scale `PlantMesh`'s X and Y down with **Legginess** in `BP_Plant` (for example, X and Y × (1 − 0.4 × Legginess)). That 0.4 is only how thin it's drawn, not a tuning number for the game.
3. **Just right:** keep the lamp about two notches above the top of the plant as it grows.
4. **Two players:** move the lamp from the client window. The server window sees it move, and the plant there reacts.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No prompt when looking at the lamp or chain | The look-at trace needs something to hit: add box collision to `SM_GrowLamp_GC75` and `SM_LampHanger`, as in week 2 |
| The lamp moves but the plant doesn't care | Is **Plant** set on the lamp in the level? Is Set Lamp after the Authority pin? Print the height you send: it should be between about 25 and 140 |
| No burn at the lowest notch | The height sent is too big: check the 19 cm, and that you took the new chain length off the hook's Z |
| The chain stretches the wrong way | The hanger's pivot is its top: check `Chain` sits at the hook, and that `Lamp` moves down (negative Z) |

### Part 4: The session log

Checkpoint A is the first time somebody new plays, so the game starts keeping notes for you: a plain text file of what happened and when, which `bash Tools/replay-session.sh` turns into a page of facts. [The session log](../../playtest/session-log.md#hook-it-up-in-week-9) has the message for Claude, how to start a log and how to read the report.

**You should see:** a new file in `Saved/Playtest/` while you play, and a report that says *the same plant as in the game*.

### Checkpoint A

Grow one plant to ready with good care, and let another die of neglect. Both should be obvious just by looking.

1. Keep the closet plant and look after it: water when the soil goes pale, keep the lamp a couple of notches above it.
2. For the neglected one, put a second `BP_Plant` on the floor by the mattress, outside the closet, with no lamp. Never water it. (Don't commit this second plant.)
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

**Commits:** `balance: the lamp chain's notches in data`, `feature: raise and lower the grow lamp on its chain`, `art: the grow lamp glows`, `tools: the game keeps a session log for playtests`. Then tick **Weeks 5 to 9** on the [roadmap](../../roadmap.md).

---

[← Weeks 1 to 4](weeks-01-04.md) · [Build weeks](README.md) · [Weeks 10 to 13: harvest, the scale and the name →](weeks-10-13.md)
