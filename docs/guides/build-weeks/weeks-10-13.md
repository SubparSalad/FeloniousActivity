# Build weeks 10 to 13: harvest, the scale and the bags, and the name

**By the end of week 13** you cut the ripe plant, trim it over a tray, weigh buds onto the pocket scale a handful, a pinch and a crumb at a time, and seal bags that remember what they really weigh. The first time you bag a harvest you name it, and the name goes on every label.

This is where the game starts to be about your hands. The rules underneath are already written and tested in the plugin's crafting model (`Plugins/FeloniousSim/Source/FeloniousSim/Public/Crafting/CraftModel.h`): a trim scored from your clean cuts, grabs of the right size, a scale that rounds to its step, and a sealed bag that keeps its true weight. What doesn't exist yet is its Unreal side, which Claude builds in these weeks.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 5 to 9](weeks-05-09.md) · [Build weeks](README.md) · [Weeks 14 to 18 →](weeks-14-18.md)

---

## How harvest and bagging fit together

| Step | Who | What happens |
| --- | --- | --- |
| Cut and trim | You, at the plant and the tray | A short hold-and-click mini-game that runs on your own PC, for feel. At the end it sends one number, the share of clean cuts; the server checks it and calls the plant's **Harvest Into** with the tray |
| The tray | `BP_TrimTray` with the plugin's **Product Batch** component | Holds the buds as one batch, with a weight every player can see and a report card only the server knows |
| The scale | `BP_Scale` on the table | You add and take grabs, one player at a time. The server moves real grams between the tray and the pan, and every player sees the reading, rounded to 0.1 g |
| Sealing | `BP_Baggie` | Takes exactly what's on the pan out of the batch. The bag keeps its true weight and the batch's grade on the server, and its label shows only the name and the size |

Version one leaves drying and curing out on purpose: the `VersionOne` row of `DT_PlantRules` has buds come off the plant already dry, so trimmed buds go straight to the scale. Drying comes back in version 4, and the tray's Product Batch component already knows how.

---

## Week 10: Harvest and trim by hand

*Idea #195.*

**Goal:** cut the ripe plant and trim the buds over a tray with a short hold-and-click action. The buds go into a container that knows its weight.

**Before you start:** weeks 5 to 9 are merged. Branch `mcp/harvest-and-trim`.

### Part 1: The crafting tables and the trim code

1. Ask Claude:

   > Build week 10 of docs/guides/build-weeks. The crafting row structs are already in the FeloniousSim plugin (Crafting/CraftingRows.h). Build the Unreal side of trimming as docs/multiplayer.md describes it: a short hold-and-click mini-game with the scissors (left mouse) that runs on my PC and sends only the share of clean cuts at the end, through a Trim ability. The server refuses a share outside 0 to 1 or a trim faster than a person could do it, scores it with CraftModel's Trim_Hand recipe and its step from DT_RecipeSteps, and calls Harvest Into with the result as the trim quality, as one save action. The number of cuts goes in data. Also start the sim readout from docs/ui/README.md, WBP_DebugSim, toggled by a console command and left out of shipped builds: for now the plant's look values, what a harvest right now would weigh, and the tray's weight. Tell me which tables to import and with which row types.

2. **Import the crafting tables** into `Content/FeloniousActivity/Data`, as in [week 1](weeks-01-04.md#part-4-wire-in-the-data-tables): `Data/Crafting/DT_Recipes.csv`, `DT_RecipeSteps.csv`, `DT_RecipeLearning.csv`, `DT_CraftItems.csv` and `DT_CraftRules.csv`, with the row types Claude names. The `CraftRules` column of `DT_GameRules` already points at the right row, `VersionOne`.

### Part 2: The tray and the scissors

1. Drag `SM_TrimTray.glb`, `SM_TrimScissors.glb`, `SM_Bud.glb` and `SM_TrimPile.glb` from `SourceArt/Growing/` into `Growing/`. Add box collision to the tray and the scissors. `SM_TrimPile` is the heap of cut leaves for the tray: scale it up as you trim.
2. **The scissors** are a holdable item, like the can: right-click the holdable base class from week 3 → **Create Child Blueprint Class**, `BP_TrimScissors`, with `SM_TrimScissors` as its mesh. To make them open and shut on every cut, use the two halves and `Curve_Scissors_Snip` instead ([how](../../animation/README.md#the-other-motions)).
3. **The tray:** make `BP_TrimTray` (Actor, **Replicates**). Components: `Tray` (Static Mesh, `SM_TrimTray`, as root), `Buds` (an **Instanced Static Mesh** with `SM_Bud`, attached to `Tray`), and **Product Batch** (click **Add**, search `Product Batch`).
4. **On the clock:** as with the plant in week 5, on BeginPlay → **Switch Has Authority → Authority** → bind the Game Clock's **On Hour Passed** to a custom event that calls Product Batch's **Advance Game Hours** `1`. Nothing changes in version one, where buds come off dry, but version 4's drying will work without touching this.
5. **Draw the buds** in a function `DrawBuds` with a **Product Batch View** input, called from **Event BeginPlay** with Product Batch's **Get View** and from Product Batch's **On View Changed** (every PC), for the same reason as the plant's `DrawPlant`. Inside: **Break Product Batch View** → **Weight Grams**. **Clear Instances** on `Buds`, then add one instance per 2 g, scattered on the tray: a **For Loop** from 1 to (Weight Grams ÷ 2, rounded), each **Add Instance** at a random spot within the tray. **Add Instance** wants a transform: drag from its **Instance Transform** pin, add **Make Transform**, and feed its **Location** from a **Make Vector** (**Random Float in Range** for X between -15 and 15 and Y between -10 and 10, Z 2). The 2 g per bud is how it's drawn, nothing more.
6. Add a `DebugText` Text Render over the tray showing **Weight Grams**, like the plant's.
7. Put the tray and the scissors on the table in `L_Studio`, with the numbers of the `TrimTray` and `TrimScissors` rows of the [studio layout](../../level/studio-layout.md#placement-table). Delete any you placed there by hand.

### Part 3: Cut and trim

1. Follow Claude's notes to connect the Trim ability: usually, holding the scissors and using them on a ripe `BP_Plant` starts the mini-game, and the tray on the table is where the buds go. If Claude's plan put the tray in a variable on the plant, set it in the level.
   - **What the prompt says.** In `BP_Plant`'s **Get Use Prompt**, add the scissors to [week 6's table](weeks-05-09.md#part-6-fill-the-pot-and-plant-the-seed). Holding them, **Verb** is `Harvest` when the plant is ripe and `Harvest (early)` while it's flowering, with **Action** `UseHeld`. Cutting early is allowed and gives less. With no buds yet, turn **Can Use Now** off with the **Reason** `Not ready to cut`; with nothing in the pot, `Nothing planted yet`. A ripe plant with no scissors in hand says `Harvest`, off, with `Needs the scissors`.
   - **When the cut would be refused.** Before you leave **Can Use Now** on, ask Plant Growth's **Can Harvest** and the tray's **Can Take Harvest**. If either says no while the plant has buds (**Bud Fill** in Plant Growth's **Get Look** is above 0), turn it off. The **Reason** is `The tray is still full` when the tray's **Has Product** says yes, and `Not being saved` when it doesn't: the pot or the tray has stopped saving, and a red message says why.
2. **Play the plant to ready** with the 2-minute day, or with the plant's test clock.
3. Before cutting, open the sim readout (the console command Claude gave you) in the server window: it says what the harvest would weigh now. Write it down. Once the readout works, you can hide the plant's `DebugText` from week 5 (untick **Visible**).
4. Cut and trim. Play the mini-game well. The pot empties, the tray fills, and the tray's weight should match what you wrote down, give or take a tenth of a gram.
5. **Cut early:** stop Play and press Play again first, so the tray is empty. A tray that still holds buds refuses a second harvest, and nothing empties it until the scale in week 11. Then grow another plant and cut it a game day before ready. The readout and the tray both show less.
6. **Trim badly:** stop and play again once more, and on a third plant, play the mini-game sloppily. The weight is the same, but the batch's report card has a worse Look. Ask Claude for a server-side print of **Get Quality Report** to see it, since players never see the report card directly.
7. **Two players:** trim from the client window. The server window sees the pot empty and the tray fill. Then do it with the **Bad** network profile: the mini-game should feel the same, because it runs on your PC and only the result travels.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| *Harvest Into* does nothing | The pot's **Can Harvest** must be true (the plant is flowering or later with buds on it), and so must the tray's **Can Take Harvest** (it's empty). Both are also false once the pot or the tray has stopped saving, and a red message says why |
| The tray's weight differs from the readout by more than a tenth | Tell Claude both numbers. The readout and the tray should use the same weight, water included |
| Buds show only in the server window | `BP_TrimTray` doesn't have **Replicates** ticked |
| The mini-game feels unfair | The number of cuts and the step's windows are in data: `DT_RecipeSteps` (`Trim_Hand_1`: perfect band 0.1, window 0.7). Change them in the CSV, check, reimport |

**Done when:**

- [ ] A harvested, trimmed plant fills the tray with the weight the sim readout said it grew
- [ ] A plant cut early gives less
- [ ] In the two-player test, both windows see the pot empty and the tray fill, and trimming passes the [network check](README.md#every-features-network-check)

**Commits:** `art: add the trim tray, scissors and bud models`, `feature: cut the ripe plant and trim it by hand over a tray`, `tools: a sim readout for testing`.

---

## Weeks 11 and 12: The scale and the bags

*Ideas #68 and #195.*

**Goal:** put buds on the scale, add or take a pinch to hit the weight, and seal the bag. A light or heavy bag is remembered. The server decides the weight, not the screen.

**Before you start:** week 10 is merged. Branch `mcp/scale-and-bags`.

### How weighing works

- Three grab sizes, from `DT_CraftRules`: a **handful** (about 1 g), a **pinch** (about 0.3 g) and a **crumb** (about 0.04 g), each a little different every time (`GrabVariation`).
- The scale shows the true weight rounded to its step, 0.1 g for the pocket scale. In `DT_Equipment`, the `Scale_Pocket` row's `Effect` is `ScaleStepGrams` and its `EffectAmount` is the step.
- A bag is **exact** within 0.05 g of the target (the weigh step's perfect band in `DT_RecipeSteps`), otherwise **light** or **heavy**. The scale can say 3.5 while the bag holds 3.46: the customer finds out, not the scale.
- With the version one numbers, a careful player weighs an exact gram in about 9 taps, an eighth in about 11 and a quarter in about 15.

### Part 1: Ask Claude for the scale

**First, the table of prompt words.** The scale has many ways to say *not now*, so do [part 1 of the small words](../../ui/screen-text.md#part-1-the-table-week-11) before this. It's half an hour.

1. Paste:

   > Build weeks 11 and 12 of docs/guides/build-weeks. Build the Unreal side of CraftModel's weighing for BP_Scale in Products: Add Grab and Take Grab (handful, pinch, crumb) moving grams between a tray's batch and the scale's pan on the server, the reading rounded to the scale's step and sent to every player, and Seal Bag, which spawns a BP_Baggie holding the true grams, the target, the verdict and the batch's report card on the server, and only its size for every player. Use the Bag_Zip recipe, and take one baggie from the starter pack (Baggies_100 in DT_Equipment) per bag. Until the phone exists, the target is a bag size from DT_PackageSizes that I pick on the scale. Follow docs/ui/README.md screen 4 for the station: E on the scale blends the camera to a close-up of the table and swaps IMC_Room for a new IMC_Station with its input actions (add with left mouse, take back with right mouse, grab size on the wheel, bag size on 1, 2 and 3, hold F to seal, Esc to step away), and an empty WBP_ScaleStation for me to lay out. The scale's prompt is Weigh and bag, switched off with the reason Nothing to weigh yet while there are no buds on the table, with Not being saved while the only buds are on a tray whose Can Take Product says no, and with In use while the other player has it. The scale belongs to one player until they seal or walk away. Bags are holdable items with a label, so I can carry one to the door later. Also make BP_StashJar in Products, a holdable jar labelled Plumber's Choice that starts a new run with FrontedProductGrams of ready buds from the VersionOne row of DT_GameRules, so I can carry it to the table and weigh from it before my first harvest. Fill it with DaySim::StartingJar from the plugin's Day/DayModel.h, which the browser prototype calls too. Follow docs/multiplayer.md's scale section, including a short flicker before the reading settles. Add every bag's true weight and verdict to the sim readout. Explain what my PC sends for each tap.

2. Drag `SM_Scale_Pocket.glb`, `SM_Baggie_Empty.glb`, `SM_Baggie_Filled.glb`, `SM_BaggieBox.glb`, `SM_StashJar.glb` and `SM_StashJar_Fill.glb` from `SourceArt/Products/` into `Content/FeloniousActivity/Products`. Add box collision to all of them except `SM_StashJar_Fill`, which sits inside the jar.

### Part 2: Your parts of the scale

Claude builds the logic; you dress it and lay it out.

1. **Dress `BP_Scale`.** Its mesh is `SM_Scale_Pocket`. The pan is **2.3 cm** up: put a `PanBuds` Instanced Static Mesh with `SM_Bud` there and fill it from the pan's reading, like the tray in week 10, but one bud per 0.5 g so small bags still show something.
2. **The screen.** The model has a `Graybox_Screen` slot. It should be lit: pale green with dark numbers, like a kitchen scale, so it reads at night. In the Content Drawer, right-click [`M_LampGlow`](../../level/room-effects.md#lamp-glow) → **Create Material Instance**, named `MI_ScaleScreen`, with **Color** R 0.56, G 1.0, B 0.51 and **Brightness** `4.6`, and put it on the slot. Add a **Text Render** just above it, facing up, showing the reading Claude sends, such as `3.5 g`, with **Text Render Color** `#1d2a1b`. Make it as tall as the screen allows. The reading lives on the scale in the world, not in a widget, so both players see the same number on the same scale.
3. **The camera.** Place a **Camera Actor** above the table looking down at the tray, the scale and the bags, and set it on `BP_Scale` the way Claude says.
4. **`WBP_ScaleStation`:** lay it out from the [screen design's picture](../../ui/README.md#4-the-scale-and-the-bags), piece by piece with [the scale's page](../demo-screens/scale.md) (read its part 1 before you paste the prompt above): a **Grab** panel (handful, pinch, crumb, with the chosen one marked), a **Making** panel (1 g, 3.5 g, 7 g), and a strip along the bottom with the keys. The scale's number stays off it. Body text 24 or bigger, so it reads on a Steam Deck.
5. **`BP_Baggie`:** dress it with `SM_Baggie_Filled`. Its `Graybox_Label` slot is the label. Put a **Text Render** on the label showing the bag size for now, in the words of `DT_PackageSizes`' **DisplayName**, such as `an eighth`; next week adds the name. Never the true weight, and never whether it's light: the customer finds that out at the door.
6. Put the scale on the table next to the tray, and the starter pack of baggies beside it, in place of any you put there by hand. The `Scale` and `BaggieBox` rows of the studio layout have the numbers. `SM_BaggieBox` is that pack. Put `BP_StashJar`, with `SM_StashJar` as its mesh and `SM_StashJar_Fill` for the buds inside, in the closet at the `StashJar` row of the [studio layout](../../level/studio-layout.md#placement-table).
7. Delete week 7's test keys **1**, **2** and **3** from `BP_Player`: the station uses those keys for bag sizes.
8. **Optional, for feel:** buds that [drop onto the pan](../../animation/README.md#the-lamp-trimming-and-weighing-weeks-9-to-12) with `Curve_Bud_Drop`, and a number that hunts before it settles with `Curve_Scale_Settle`. Only the number on the screen hunts. What the bag gets is the server's reading.

### Part 3: Make three bags

1. Before you harvest anything, look at the scale: `Weigh and bag` is grey, with `Nothing to weigh yet`. Carry the stash jar from the closet to the table, and it isn't grey any more. Then harvest a plant into the tray (week 10).
2. Press E on the scale: the camera moves to the table. Press **2** for an **Eighth** (3.5 g).
3. **An exact bag:** handfuls (left mouse) until about 3, roll the wheel to pinches until 3.4, then crumbs until the scale reads 3.5. Hold F to seal.
4. **A light bag:** stop at 3.3. Seal.
5. **A heavy bag:** go to 3.8. Seal. Press Esc to step away.
6. Open the sim readout in the server window. You should see three bags, such as `exact 3.49 g`, `light 3.31 g`, `heavy 3.82 g`. Nothing on any label gives away which is which.
7. The tray's weight has gone down by exactly the three bags together.
8. **Try to break it:** take more off the pan than is on it (right mouse); add a handful with the tray empty; seal an empty pan (nothing should happen); walk away mid-weighing.
9. **Two players:** weigh from the client window while player 2 stands by the table. The reading and the buds on the pan match in both windows, and player 2's E on the scale says it's busy. The client's window never knows the true weight: only the server's readout does. Try it once with the **Bad** network profile: the reading should flicker briefly and settle, like a real scale.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The reading jumps by a whole gram | The scale step came through wrong: open `DT_Equipment` and check the `Scale_Pocket` row: **Effect** should say `ScaleStepGrams` and **Effect Amount** `0.1` |
| A bag the scale called 3.5 is called light | That can be right: 3.44 shows as 3.4, but 3.46 shows as 3.5 and is still 0.04 under. Only a bag more than 0.05 off is light or heavy. Check the debug print |
| Nothing comes off a tray that still shows its grams | The tray has stopped saving (a red message says why). The scale should ask its **Can Take Product**, not **Has Product**, before offering to weigh from it, and say `Not being saved` |
| The tray's weight doesn't add up | Tell Claude the numbers: grams must never appear or vanish between the tray, the pan and the bags. The plugin's week playthrough test checks this in plain C++ |
| The reading is different in the two windows | The reading must come from the server. Tell Claude which window is right |
| You walk around while weighing | `IMC_Room` is still on. Entering the station must remove it and add `IMC_Station`; stepping away swaps them back |

**Done when:**

- [ ] You make one exact bag, one light and one heavy, and the sim readout shows each true weight
- [ ] The scale reads 3.5 for the exact one, no label gives away which bag is light, and the tray lost exactly what the bags hold
- [ ] The server decides every weight: the client window shows the same reading and never the true weight
- [ ] Each bag used one baggie from the starter pack
- [ ] Player 2 sees the scale's number change as player 1 adds buds, and weighing passes the [network check](README.md#every-features-network-check)

**Commits:** `art: add the pocket scale and baggie models`, `feature: weigh buds by hand on the scale`, `feature: seal bags that remember their true weight`.

---

## Week 13: Name your product

*Idea #229.*

> **Changed on 23 December 2026, your idea:** [you name a strain when you breed it yourself](../../to-review/open-choices.md#naming-your-product), not at the first harvest. So this week is smaller. Do part 1, and in part 2 only the label: a harvest's bag says **Northern Lights Auto**, the strain's own name, and a bag from the stash jar says Plumber's Choice. Skip the naming screen, the block list and test steps 1 to 5. They're for when breeding comes to the Unreal demo, and the rest of this page stays as it was for that day. Tell Claude "week 13 without the naming screen" and it knows what to build: `DaySim::NameOnBag` gives the right name for every bag.

**Goal:** the first time you bag a harvest, you type a name. It goes on every bag label and, from week 14, into order texts. A name on the block list, such as a real brand, is refused.

**Before you start:** weeks 11 and 12 are merged. Branch `mcp/product-name`.

### Part 1: The story tables arrive

The naming box uses the Narrator's lines, `NamePrompt` and `NameRefused`, from `Data/Story/DT_Barks.csv`. The simulation plugin brings the row types for the story tables ([the story README](../../../Data/Story/README.md#importing-into-unreal) lists them), and the name is the first thing that needs them. It also brings the check of a name and the list of names it refuses, `Data/Core/DT_RefusedNames.csv`: real brands, and the stash jar's own name. Capitals, accents, spaces, hyphens and apostrophes don't get a name past it.

1. Ask Claude:

   > Build week 13 of docs/guides/build-weeks. The plugin already has the row structs for Data/Story's DT_Barks and DT_Characters (Story/StoryRows.h). Write a small Blueprint function library to pick a random line by Speaker, Situation and Channel, filling the {Tokens}. Follow docs/translation/README.md: every line a player reads is FText, the row structs set their own translation keys from the table, row and column names when a CSV is imported, and the {Tokens} are filled with Format Text, never by replacing letters in a String, with the capital letter rule from that page and a test for it. Then build product naming as docs/ui/README.md screen 5 describes it: the first seal of my own harvest opens WBP_NameProduct, using the NamePrompt line, with no Cancel; bags from the stash jar never open it, because their name is always Plumber's Choice (DaySim::WaitsForName and NameOnBag in the plugin's Day/DayModel.h are that rule, and the browser prototype calls them too); the name is sent once and the server checks it (a length limit as a new DT_GameRules column, 24 to start, plain characters, and the block list in Data/Core/DT_RefusedNames.csv, all through CheckProductName in the plugin's Naming/NamingRows.h) and refuses with the NameRefused line; Suggest a name fills the box from a small table of invented words; the accepted name is kept on the game state, so every player gets it, and shows on the label of every BP_Baggie of that harvest. Make the widget's parts work and leave the layout to me. Tell me what to import.

2. Import `DT_Barks` (row type **Bark Row**) and `DT_Characters` (**Story Character Row**) from `Data/Story/`, and `DT_RefusedNames` (**Refused Name Row**) from `Data/Core/`.

### Part 2: Your parts

1. **Lay out `WBP_NameProduct`** from the [screen design's picture](../../ui/README.md#5-name-your-product), piece by piece with [its own page](../demo-screens/name-your-product.md) (read its part 1 before you paste the prompt above): the prompt line at the top, the name box (an **Editable Text Box** that takes keyboard focus when the screen opens), a label preview under it that follows your typing, **Suggest a name** (Tab) and **Done** (Enter), and room for the refusal line. Keep it plain: a dark panel, big type.
2. **The label:** in `BP_Baggie`, change the label's Text Render to show the product name above the size, such as `Short Fuse` over `an eighth`, the same words as the label preview. Make it as big as the label allows: it's read in the scale's close-up and in your hand, not from across the room. For the marker-pen look of the label preview, [give it the handwriting font](../../look/visual-style.md#fonts-on-things-in-the-room).
3. **Fill the block list.** Open the block list CSV in `Data/` and add a few names you'd expect players to try, such as famous brands. Run `python3 Tools/check-data.py`, then **Reimport**. Every name on it must follow the [content rules](../../content-rules.md): the list exists so the game's world stays fictional.

### Part 3: Test it

1. Seal a bag from the stash jar first. No box appears, and its label says Plumber's Choice. Then harvest a plant and seal a bag of that: the naming box appears with the Narrator's line.
2. Type a name from the block list: refused, with the `NameRefused` line, and the box stays open.
3. Press Tab a few times: Suggest a name fills the box with invented words. Then type your own name for it: accepted. The bag's label shows it.
4. Seal two more bags: no box this time, and both labels show the name.
5. **Two players:** name it from the client window. Both windows' labels show it. Try a blocked name from the client: refused, because the server checks.
6. The order texts in week 14 will use the name through `{ProductName}`, and from week 21 the name survives a restart. Both are checked again then.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The box never appears | It only appears for your own harvest, and only when no name is set. A bag from the stash jar never opens it. If you named one earlier in the session, stop and play again |
| A blocked name goes through | Check spelling and case in the block list, and that the table was reimported. Ask Claude whether the check ignores case and spaces (it should) |
| The label shows the name in one window only | The name must come from the server. Tell Claude which window was missing it |
| `{ProductName}` shows in a line as it is | The line picker didn't fill the token; tell Claude which line |
| A line starts with a small letter, such as "a quarter of the Kevin please" from Lenny | The [capital letter rule](../../translation/README.md#filling-in-the-words) is missing from the fill-in helper. Kai never uses capitals, so his lines should stay small |

**Done when:**

- [ ] The name shows on the label of every bag of your harvest, and bags from the stash jar say Plumber's Choice
- [ ] A name on the block list is refused with the Narrator's line
- [ ] Both players see the same name
- [ ] (Checked in week 14) The next order text uses the name. (Checked in week 21) It survives a restart

**Commits:** `tools: the story tables' row structs and a line picker`, `feature: name your product the first time you bag it`, `balance: names the game refuses`. Then tick **Weeks 10 to 13** on the [roadmap](../../roadmap.md).

---

[← Weeks 5 to 9](weeks-05-09.md) · [Build weeks](README.md) · [Weeks 14 to 18: the phone, the door and the jar →](weeks-14-18.md)
