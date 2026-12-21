# Build weeks 10 to 13: harvest, the scale and the bags, and the name

**By the end of week 13** you cut the ripe plant, trim it over a tray, weigh buds onto the pocket scale a handful, a pinch and a crumb at a time, and seal bags that remember what they really weigh. The first time you bag a harvest you name it, and the name goes on every label.

This is where the game starts to be about your hands. The rules underneath are already written and tested in the plugin's crafting model (`Plugins/FeloniousSim/Source/FeloniousSim/Public/Crafting/CraftModel.h`): a trim scored from your clean cuts, grabs of the right size, a scale that rounds to its step, and a sealed bag that keeps its true weight. What doesn't exist yet is its Unreal side, which Claude builds in these weeks.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 5 to 9](weeks-05-09.md) · [Build weeks](README.md) · [Weeks 14 to 18 →](weeks-14-18.md)

---

## How harvest and bagging fit together

| Step | Who | What happens |
| --- | --- | --- |
| Cut and trim | You, at the plant and the tray | A short hold-and-click mini-game. The server scores the share of clean cuts as the trim quality, then calls the plant's **Harvest Into** with the tray |
| The tray | `BP_TrimTray` with the plugin's **Product Batch** component | Holds the buds as one batch, with a weight every player can see and a report card only the server knows |
| The scale | `BP_Scale` on the table | You add and take grabs. The server moves real grams between the tray and the pan, and every player sees the reading, rounded to 0.1 g |
| Sealing | `BP_Baggie` | Takes exactly what's on the pan out of the batch. The bag keeps its true weight and the batch's grade on the server, and shows what the scale read |

Version one leaves drying and curing out on purpose: the `VersionOne` row of `DT_PlantRules` has buds come off the plant already dry, so trimmed buds go straight to the scale. Drying comes back in version 4, and the tray's Product Batch component already knows how.

---

## Week 10: Harvest and trim by hand

*Idea #195.*

**Goal:** cut the ripe plant and trim the buds over a tray with a short hold-and-click action. The buds go into a container that knows its weight.

**Before you start:** weeks 5 to 9 are merged. Branch `mcp/harvest-and-trim`.

### Part 1: The crafting tables and the trim code

1. Ask Claude:

   > Build week 10 of docs/guides/build-weeks. Move the crafting row structs from Data/row-structs.md into the FeloniousSim plugin as the plugin README says, add the CraftRules column to the game rules row struct, and build the Unreal side of trimming: a Trim ability for a short hold-and-click mini-game where each cut is clean or not, judged on the server, scored with CraftModel's Trim_Hand recipe and its step from DT_RecipeSteps, ending in Harvest Into with the finish as the trim quality. The number of cuts goes in data. Add a debug readout on BP_Plant, editor builds only, of what a harvest right now would weigh on the scale. Tell me which tables to import and with which row types.

2. **Import the crafting tables** into `Content/FeloniousActivity/Data`, as in [week 1](weeks-01-04.md#part-4-wire-in-the-data-tables): `Data/Crafting/DT_Recipes.csv`, `DT_RecipeSteps.csv`, `DT_CraftItems.csv` and `DT_CraftRules.csv`, with the row types Claude names. Then **Reimport** `DT_GameRules`: the warning about `CraftRules` from week 1 should be gone.

### Part 2: The tray and the scissors

1. Drag `SM_TrimTray.glb`, `SM_TrimScissors.glb` and `SM_Bud.glb` from `SourceArt/Growing/` into `Growing/`. Add box collision to the tray and the scissors.
2. **The scissors** are a holdable item, like the can: right-click the holdable base class from week 3 → **Create Child Blueprint Class**, `BP_TrimScissors`, with `SM_TrimScissors` as its mesh.
3. **The tray:** make `BP_TrimTray` (Actor, **Replicates**). Components: `Tray` (Static Mesh, `SM_TrimTray`, as root), `Buds` (an **Instanced Static Mesh** with `SM_Bud`, attached to `Tray`), and **Product Batch** (click **Add**, search `Product Batch`).
4. **On the clock:** as with the plant in week 5, on BeginPlay → **Switch Has Authority → Authority** → bind the Game Clock's **On Hour Passed** to a custom event that calls Product Batch's **Advance Game Hours** `1`. Nothing changes in version one, where buds come off dry, but version 4's drying will work without touching this.
5. **Draw the buds** in a function `DrawBuds` with a **Product Batch View** input, called from **Event BeginPlay** with Product Batch's **Get View** and from Product Batch's **On View Changed** (every PC), for the same reason as the plant's `DrawPlant`. Inside: **Break Product Batch View** → **Weight Grams**. **Clear Instances** on `Buds`, then add one instance per 2 g, scattered on the tray: a **For Loop** from 1 to (Weight Grams ÷ 2, rounded), each **Add Instance** at a random spot within the tray (**Random Float in Range** for X between -15 and 15 and Y between -10 and 10, Z 2). The 2 g per bud is how it's drawn, nothing more.
6. Add a `DebugText` Text Render over the tray showing **Weight Grams**, like the plant's.
7. Put the tray and the scissors on the table in `L_Studio`.

### Part 3: Cut and trim

1. Follow Claude's notes to connect the Trim ability: usually, holding the scissors and using them on a ripe `BP_Plant` starts the mini-game, and the tray on the table is where the buds go. If Claude's plan put the tray in a variable on the plant, set it in the level.
2. **Play the plant to ready** with the 2-minute day, or with the plant's test clock.
3. Before cutting, read the plant's debug readout: it says what the harvest would weigh now. Write it down.
4. Cut and trim. Play the mini-game well. The pot empties, the tray fills, and the tray's readout should match what you wrote down, give or take a tenth of a gram.
5. **Cut early:** grow another plant and cut it a game day before ready. The readout and the tray both show less.
6. **Trim badly:** on a third plant, play the mini-game sloppily. The weight is the same, but the batch's report card has a worse Look. Ask Claude for a server-side print of **Get Quality Report** to see it, since players never see the report card directly.
7. **Two players:** trim from the client window. The server window sees the pot empty and the tray fill.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| *Harvest Into* does nothing | **Can Harvest** must be true (the plant is flowering or later with buds on it), and the tray must be empty. A tray that already holds buds refuses a second harvest |
| The tray's weight differs from the readout by more than a tenth | Tell Claude both numbers. The readout and the tray should use the same weight, water included |
| Buds show only in the server window | `BP_TrimTray` doesn't have **Replicates** ticked |
| The mini-game feels unfair | The number of cuts and the step's windows are in data: `DT_RecipeSteps` (`Trim_Hand_1`: perfect band 0.1, window 0.7). Change them in the CSV, check, reimport |

**Done when:**

- [ ] A harvested, trimmed plant fills the tray with the weight the readout said it grew
- [ ] A plant cut early gives less
- [ ] In the two-player test, both windows see the pot empty and the tray fill

**Commits:** `tools: move the crafting row structs into the simulation plugin`, `art: add the trim tray, scissors and bud models`, `feature: cut the ripe plant and trim it by hand over a tray`.

---

## Weeks 11 and 12: The scale and the bags

*Ideas #68 and #195.*

**Goal:** put buds on the scale, add or take a pinch to hit the weight, and seal the bag. A light or heavy bag is remembered. The server decides the weight, not the screen.

**Before you start:** week 10 is merged. Branch `mcp/scale-and-bags`.

### How weighing works

- Three grab sizes, from `DT_CraftRules`: a **handful** (about 1 g), a **pinch** (about 0.3 g) and a **crumb** (about 0.04 g), each a little different every time (`GrabVariation`).
- The scale shows the true weight rounded to its step, 0.1 g for the pocket scale (`ScaleStepGrams` in `DT_Equipment`).
- A bag is **exact** within 0.05 g of the target (the weigh step's perfect band in `DT_RecipeSteps`), otherwise **light** or **heavy**. The scale can say 3.5 while the bag holds 3.46: the customer finds out, not the scale.
- With the version one numbers, a careful player weighs an exact gram in about 9 taps, an eighth in about 11 and a quarter in about 15.

### Part 1: Ask Claude for the scale

1. Paste:

   > Build weeks 11 and 12 of docs/guides/build-weeks. Build the Unreal side of CraftModel's weighing for BP_Scale in Products: Add Grab and Take Grab (handful, pinch, crumb) moving grams between a tray's batch and the scale's pan on the server, the reading rounded to the scale's step and sent to every player, and Seal Bag, which spawns a BP_Baggie holding the true grams, the target, the verdict and the batch's report card on the server, and the shown grams for every player. Use the Bag_Zip recipe, and take one baggie from the starter pack (Baggies_100 in DT_Equipment) per bag. Until the phone exists, the target is a bag size from DT_PackageSizes that I pick on the scale. Add a weighing view with a widget, WBP_Scale, and keys for each grab. Add a server-only debug print of every bag's true weight. Explain what my PC sends for each tap.

2. Drag `SM_Scale_Pocket.glb`, `SM_Baggie_Empty.glb` and `SM_Baggie_Filled.glb` from `SourceArt/Products/` into `Content/FeloniousActivity/Products`. Add box collision to all three.

### Part 2: Your parts of the scale

Claude builds the logic; you dress it and lay it out.

1. **Dress `BP_Scale`.** Its mesh is `SM_Scale_Pocket`. The pan is **2.3 cm** up: put a `PanBuds` Instanced Static Mesh with `SM_Bud` there and fill it from the pan's reading, like the tray in week 10, but one bud per 0.5 g so small bags still show something.
2. **The screen.** The model has a `Graybox_Screen` slot. Add a **Text Render** just above it, facing up, showing the reading Claude sends, such as `3.5 g`. Make it big enough to read from standing height.
3. **WBP_Scale**, the weighing view's widget: open it and lay out the buttons and the readout so they're easy to hit. Show the target size (Gram, Eighth or Quarter), the reading, and the keys. You decide the layout; Claude made it work.
4. **`BP_Baggie`:** dress it with `SM_Baggie_Filled`. Its `Graybox_Label` slot is the label. Put a **Text Render** on the label showing the shown grams for now; next week adds the name.
5. Put the scale on the table next to the tray, and the starter pack of baggies beside it.

### Part 3: Make three bags

1. Harvest a plant into the tray (week 10).
2. Look at the scale and start weighing. Pick **Eighth** (3.5 g).
3. **An exact bag:** handfuls until about 3, pinches until 3.4, crumbs until the scale reads 3.5. Seal.
4. **A light bag:** stop at 3.3. Seal.
5. **A heavy bag:** go to 3.8. Seal.
6. Press the debug key for true weights, in the server window. You should see three lines, such as `exact 3.49 g`, `light 3.31 g`, `heavy 3.82 g`, and the labels should show what the scale read.
7. The tray's weight has gone down by exactly the three bags together.
8. **Try to break it:** take more off the pan than is on it; add a handful with the tray empty; seal an empty pan (nothing should happen); walk away mid-weighing.
9. **Two players:** weigh from the client window. The reading and the buds on the pan match in the server window. The client's window never knows the true weight: only the server's debug print does.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The reading jumps by a whole gram | The scale step came through wrong: check `Scale_Pocket`'s `ScaleStepGrams` is 0.1 in `DT_Equipment` |
| A bag the scale called 3.5 is called light | That can be right: 3.44 shows as 3.4, but 3.46 shows as 3.5 and is still 0.04 under. Only a bag more than 0.05 off is light or heavy. Check the debug print |
| The tray's weight doesn't add up | Tell Claude the numbers: grams must never appear or vanish between the tray, the pan and the bags. The plugin's week playthrough test checks this in plain C++ |
| The reading is different in the two windows | The reading must come from the server. Tell Claude which window is right |

**Done when:**

- [ ] You make one exact bag, one light and one heavy, and the debug readout shows each true weight
- [ ] Each label shows what the scale read, and the tray lost exactly what the bags hold
- [ ] The server decides every weight: the client window shows the same reading and never the true weight
- [ ] Each bag used one baggie from the starter pack

**Commits:** `art: add the pocket scale and baggie models`, `feature: weigh buds by hand on the scale`, `feature: seal bags that remember their true weight`.

---

## Week 13: Name your product

*Idea #229.*

**Goal:** the first time you bag a harvest, you type a name. It goes on every bag label and, from week 14, into order texts. A name on the block list, such as a real brand, is refused.

**Before you start:** weeks 11 and 12 are merged. Branch `mcp/product-name`.

### Part 1: The story tables arrive

The naming box uses the Narrator's lines, `NamePrompt` and `NameRefused`, from `Data/Story/DT_Barks.csv`. The [story README](../../../Data/Story/README.md#importing-into-unreal) says the story's row structs come with the phone and the door, but the name needs the lines a week earlier.

1. Ask Claude:

   > Build week 13 of docs/guides/build-weeks. Write the row structs for Data/Story's DT_Barks and DT_Characters as Data/Story/README.md describes, in the plugin so its components can read them, and a small Blueprint function library to pick a random line by Speaker, Situation and Channel, filling the {Tokens}. Then build product naming: the first seal of a harvest asks for a name in a widget WBP_NameProduct, using the NamePrompt line; the server checks it (length, plain characters, and a block list of real brand names kept in a data table in Data/) and refuses with the NameRefused line; the accepted name is kept on the server, sent to every player, and stamped on every BP_Baggie. Tell me what to import.

2. Import `DT_Barks` and `DT_Characters` from `Data/Story/`, and the block list table Claude made, with the row types Claude names.

### Part 2: Your parts

1. **Lay out `WBP_NameProduct`:** the prompt line at the top, a text box, an OK button, and room for the refusal line under the box. Keep it plain: a dark panel, big type.
2. **The label:** in `BP_Baggie`, change the label's Text Render to show the product name above the shown grams, such as `SHORT FUSE` over `3.5 g`. Make it legible on the bag from a step away.
3. **Fill the block list.** Open the block list CSV in `Data/` and add a few names you'd expect players to try, such as famous brands. Run `python3 Tools/check-data.py`, then **Reimport**. Every name on it must follow the [content rules](../../content-rules.md): the list exists so the game's world stays fictional.

### Part 3: Test it

1. Harvest and start weighing. On the first seal, the naming box appears with the Narrator's line.
2. Type a name from the block list: refused, with the `NameRefused` line, and the box stays open.
3. Type your own name for it: accepted. The bag's label shows it.
4. Seal two more bags: no box this time, and both labels show the name.
5. **Two players:** name it from the client window. Both windows' labels show it. Try a blocked name from the client: refused, because the server checks.
6. The order texts in week 14 will use the name through `{ProductName}`, and from week 21 the name survives a restart. Both are checked again then.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The box never appears | It should only appear when no name is set. If you named one earlier in the session, stop and play again |
| A blocked name goes through | Check spelling and case in the block list, and that the table was reimported. Ask Claude whether the check ignores case and spaces (it should) |
| The label shows the name in one window only | The name must come from the server. Tell Claude which window was missing it |
| `{ProductName}` shows in a line as it is | The line picker didn't fill the token; tell Claude which line |

**Done when:**

- [ ] The name shows on the label of every bag
- [ ] A name on the block list is refused with the Narrator's line
- [ ] Both players see the same name
- [ ] (Checked in week 14) The next order text uses the name. (Checked in week 21) It survives a restart

**Commits:** `tools: the story tables' row structs and a line picker`, `feature: name your product the first time you bag it`, `balance: names the game refuses`. Then tick **Weeks 10 to 13** on the [roadmap](../../roadmap.md).

---

[← Weeks 5 to 9](weeks-05-09.md) · [Build weeks](README.md) · [Weeks 14 to 18: the phone, the door and the jar →](weeks-14-18.md)
