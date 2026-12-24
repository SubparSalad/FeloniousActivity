# Build weeks 1 to 4: groundwork, the studio, pick up and use, and time

**By the end of week 4** the simulation plugin is on, the version one data tables are in Unreal, the front door opens to its chain, you can use the watering can on things, and a wall clock ticks while the window turns from day to night. Nothing grows yet, but everything that will grow, sell and save has somewhere to plug in.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Build weeks](README.md) · [Weeks 5 to 9 →](weeks-05-09.md)

---

## Week 1: Groundwork

**Goal:** the game's rules run on the server even in solo, the shared event list exists, the data tables are wired in, and the editor's automation window runs its first tests. No feature for the player this week: this is the plumbing every later week uses.

**Before you start:** the [first month's checkpoint](README.md#before-week-1) passes, and everything is committed (Source Control is empty).

### Part 1: Switch the simulation plugin on

The game's simulations live in a plugin, `Plugins/FeloniousSim`, which has been switched off so it couldn't break the project before it was needed. Now it's needed: its row types read the data tables, and the clock in week 4 reads the day length from one of them.

1. Start Claude Code and paste:

   > Build week 1 of docs/guides/build-weeks, part 1. Switch on the FeloniousSim plugin: add it to the Plugins list in FeloniousActivity.uproject, regenerate project files and build the editor. The plugin's components use push-model replication, so also make sure DefaultEngine.ini switches it on (net.IsPushModelEnabled=1 under [SystemSettings]). Work on a branch called `mcp/groundwork`. Fix any build errors, and explain each one to me in a sentence.

2. Close the editor when Claude asks. It runs `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh`. The first build of the plugin may stop on errors that only a real Unreal build finds, because the plugin's Unreal code has only been checked without Unreal so far. That's expected; Claude reads the output and fixes them.
3. Open the editor with `bash Tools/open-editor.sh`.
4. **Edit → Plugins**, type `Felonious` in the search box. **Felonious Sim** should be listed with its box ticked.
5. While you're there, search `Gameplay Abilities` and check it's ticked too (the first month turned it on for picking up the can).

**What you should see:** the editor opens normally, and the Plugins window shows Felonious Sim enabled.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| *The following modules are missing or built with a different engine version* | Click **Yes** to rebuild. If that fails, close the editor and ask Claude to run `bash Tools/build-editor.sh` and read the errors |
| The build stops with red `error:` lines | Normal for a first build. Paste nothing: Claude reads the build output itself. If it's stuck after three tries, ask it to explain the error in plain words before trying again |
| Felonious Sim isn't in the Plugins list | The `.uproject` change didn't save, or the plugin folder isn't at `Plugins/FeloniousSim`. Ask Claude to check both |

[Your first build](../first-build.md#the-plugins-first-build) explains what these errors mean, and how to stop for the day without losing anything. More in [When it doesn't work](when-it-doesnt-work.md#the-build-and-the-plugin).

### Part 2: A game state, and the server in charge

The **game state** is an actor the server keeps that every player can see: the right home for things the whole game shares, like the clock and the cash. Your game mode decides which game state the game uses.

1. Ask Claude:

   > Part 2: do the groundwork week in docs/multiplayer.md. A C++ game mode and game state based on AGameMode and AGameState (not the Base pair), with Blueprint children in Content/FeloniousActivity/Core: BP_GameState, and our existing game mode Blueprint reparented if it needs to be. Move the ability system component to the player state with Mixed replication and a higher network update rate. Make the game mode pick a Player Start by its tag, Host for the first player and Guest for the second. Tell me in plain words what moved and why.

2. When Claude is done and you've reopened the editor, open `BP_GameMode` (your game mode Blueprint in `Core/`). Click **Class Defaults** in the toolbar and check **Game State Class** says `BP_GameState`. If it doesn't, pick it from the dropdown, **Compile** and **Save**.
3. Open `BP_GameState`. In the Event Graph, from **Event BeginPlay** drag a wire and add **Switch Has Authority**. From **Authority** add a **Print String** that says `Game state ready on the server`; from **Remote** another that says `Game state ready on a player's PC`. Compile and save.
4. Press Play. The top left should show `Game state ready on the server`. With one player the line has nothing in front of it. In the two-player test of step 6, Unreal puts `Server:` or `Client 1:` in front, so you can tell the windows apart.
5. **Two starts.** In `L_Studio`, select the **Player Start**, and in its Details set **Player Start Tag** to `Host`. Copy it (Ctrl+D), move the copy a metre or two away on the same floor, and set its tag to `Guest`. The [studio layout](../../level/studio-layout.md#placement-table)'s `Studio/Starts` table has a place and a facing for each.
6. Two players: next to Play, open **⋮**, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Press Play. You should see the server line, and `Client 1: Game state ready on a player's PC`, and each player standing on their own start.
7. **Push model.** In either window, open the console (the **`** key) and type `net.IsPushModelEnabled`. It should print 1. If it prints 0, the line in `DefaultEngine.ini` from part 1 is missing or in the wrong section.
8. **A note on every Blueprint.** From now on, each Blueprint that holds state says in its description whether it replicates: **Class Settings → Description**, such as *Replicates: the door's open state*. The next person (or you in a month) knows at a glance what the other window sees.

That one **Switch Has Authority** is the whole idea of "the server is in charge": the same Blueprint runs on every PC, and the Authority pin is the copy that decides. You'll use it every week. The whole plan for who holds what is in the [multiplayer plan](../../multiplayer.md), which every week here follows.

### Part 3: The shared event list

Systems talk through one list of game events, such as *a sale happened* or *it's morning*. Each system listens for the events it cares about. That keeps the plant from needing to know about the phone, and the phone from needing to know about the plant.

Events are named with **Gameplay Tags**, dotted names like `Time.Morning`. The story's tags are already in the repository as a table, `Data/Story/DT_StoryTags.csv`, made by `Tools/story.py`.

1. Ask Claude:

   > Part 3: build the shared event list from CLAUDE.md as a world subsystem in the FeloniousSim plugin, so the game and the plugin's components can both use it. Blueprints need a Post Game Event node (a Gameplay Tag, plus an optional customer or item name and an amount) that only works on the server, and an On Game Event dispatcher to listen. Log every event to the Output Log. Add a Debug.Hello tag for testing. Then tell me how to import DT_StoryTags as a Gameplay Tag table.

2. **Import the story tags.** In the Content Drawer open `FeloniousActivity/Data` (make the folder if it's missing: right-click → **New Folder**). Click **Import**, pick `Data/Story/DT_StoryTags.csv` from the repository, and in the options window set **Import As** to **DataTable** and the row type to **GameplayTagTableRow**. Click **Apply**.
3. Open **Edit → Project Settings → Project → GameplayTags**. Under **Gameplay Tag Table List**, click **+** and pick `DT_StoryTags`. Restart the editor if the tags don't show up in the next step.
4. **Try it.** In `BP_GameState`, after the Authority pin's Print String, add **Post Game Event** (right-click and search for it) with the tag `Debug.Hello`. Play. Open **Window → Output Log** (or the **Output Log** button at the bottom), and type `GameEvent` in its search box: you should see one line for `Debug.Hello`. With two players there's still only one line, from the server, because only the server posts events.

### Part 4: Wire in the data tables

Every tunable number lives in a CSV file in `Data/`. Unreal reads each one as a **data table**. A table needs a **row struct**: C++ that names each column. The plugin brings the row structs for every table version one imports: the plant, the game rules, the economy and the gear among them. [`Data/row-structs.md`](../../../Data/row-structs.md) says where each one lives.

1. Ask Claude:

   > Part 4: the plugin has the row structs (the gear's is Growing/EquipmentRow.h), so nothing needs pasting. Build, and tell me when to import the tables in the table in week 1 of the build-weeks guide.

2. **Import each table** in the list below, the same way as the story tags: Content Drawer → `FeloniousActivity/Data` → **Import** → pick the CSV → **Import As: DataTable** → pick the row type → **Apply**. Keep the names Unreal suggests (the CSV's name). The row type may show with spaces (**Plant Strain Row**) or without (`PlantStrainRow`); either is the same thing.

   | CSV in `Data/` | Row type |
   | --- | --- |
   | `Core/DT_GameRules.csv` | Game Rules Row |
   | `Growing/DT_PlantStrains.csv` | Plant Strain Row |
   | `Growing/DT_PlantRules.csv` | Plant Rules Row |
   | `Growing/DT_Equipment.csv` | Equipment Row |
   | `Economy/DT_Customers.csv` | Customer Row |
   | `Economy/DT_PackageSizes.csv` | Package Size Row |
   | `Economy/DT_GradePrices.csv` | Grade Price Row |
   | `Economy/DT_Bills.csv` | Bill Row |
   | `Economy/DT_Seeds.csv` | Seed Row |

   The rest come later, with the system that reads them: the crafting tables in week 10, the story's lines and characters in week 13, and heat in demo version 2.

3. **Check each one.** Double-click it. You should see one line per row of the CSV (for example `VersionOne` and `FullDemo` in `DT_GameRules`), and clicking a row shows its values below. No column should be blank or all zeros unless the CSV has it that way.
4. **Save All** (Ctrl+Shift+S). The new `.uasset` files appear in Source Control next to the CSVs they came from.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The row type isn't in the dropdown | The plugin isn't on or isn't built (part 1), or for Equipment Row, the struct isn't built yet. Close the editor and ask Claude to build |
| A list of problems after **Apply**, such as a column that isn't in the row type | Read it: a column the struct doesn't have yet is left out, and the rest of the table still imports. Tell Claude the column's name so the struct gets it. The test in part 5 stays red until it does. A *missing* column is a real problem: check you picked the right CSV |
| Numbers look wrong | Run `python3 Tools/check-data.py` in the repository. It explains every mistake in a CSV. Fix the CSV, then right-click the table → **Reimport** |

The full list is in [When it doesn't work](when-it-doesnt-work.md#data-tables).

### Part 5: The first automated test in the editor

The plant, selling and save code already has its own tests (`bash Tools/test-sim.sh`). This part switches on the first tests that need Unreal. They're already written: one checks that every table you just imported matches its CSV, two grow and harvest a plant through the real component, and two save it and load it back. [Tests inside Unreal](../tests-in-unreal.md) has every click.

1. Do its [Part 1](../tests-in-unreal.md#part-1-switch-the-tests-on): Claude switches the tests on and builds, then you turn on the plugin for the test window.
2. Do its [Part 2](../tests-in-unreal.md#part-2-run-them-with-clicks): run them in **Tools → Test Automation**. Green means passed.
3. Do its [Part 4](../tests-in-unreal.md#part-4-see-one-go-red): change one number on purpose and watch a test notice.
4. In a terminal, run `bash Tools/test-sim.sh` too. It should end with every test passed.

**Done when:**

- [ ] In the two-player test, both players spawn at their own start, and both windows print their game state line
- [ ] `net.IsPushModelEnabled` prints 1, and the Output Log has no *No owning connection* warnings (search for `owning`)
- [ ] The Output Log shows the `Debug.Hello` event once, from the server
- [ ] Every version one table is imported into `Content/FeloniousActivity/Data`, and each opens with its rows
- [ ] **Tools → Test Automation** shows the five **FeloniousActivity** tests passing

**Commits:** `tools: switch on the simulation plugin`, `tools: add the game state and the shared event list`, `tools: import the version one data tables`, `tools: switch on the tests inside Unreal`. Then ask Claude to open the pull request for `mcp/groundwork`, read it on GitHub, and merge it.

---

## Week 2: The studio and its closet

*Ideas #260 and #261.*

**Goal:** the gray-box studio from the first month gets a front door that opens, closes and takes a chain, and the closet gets a marked spot where the pot will stand. Both players can walk the whole room without falling through anything.

**Before you start:** week 1 is merged.

### Part 1: Bring in the door models

The gray-box models were made by `Tools/make-graybox-meshes.py` and live in `SourceArt/`, in folders that match `Content/FeloniousActivity/`. [SourceArt/README.md](../../../SourceArt/README.md) lists every model with its size and pivot.

1. In the Content Drawer, open (or make) `FeloniousActivity/Environment/Studio`.
2. From your file manager, drag `SourceArt/Environment/Studio/SM_FrontDoor.glb` and `SM_DoorChain.glb` into it. Keep the import window's defaults.
3. Double-click `SM_FrontDoor`. The **Approx Size** in the viewport's corner should read about 100 × 5 × 215. If it's 100 times off, tell Claude.
4. In the mesh editor, **Collision → Add Box Simplified Collision**, then **Save**. Do the same for the chain.

### Part 2: Things you can use

Until now, pressing E could only pick something up. A door isn't picked up; it's *used*. This part adds that, once, for every prop from here on. The [screen design](../../ui/README.md#1-the-rooms-hud) already decided the keys: **E** picks up, opens and puts down, **left mouse** uses what you're holding (from week 3), the **mouse wheel** adjusts (the lamp, week 9) and **holding E** sleeps or counts the cash.

1. Ask Claude:

   > Build week 2, part 2, on a branch called `mcp/front-door`. Add a Blueprint Interface BPI_Usable in Content/FeloniousActivity/Interaction, as docs/ui/README.md screen 1 describes it, with two functions. Get Use Prompt (User, Held Item) works on every PC and returns a Use Prompt struct: Verb (text), Action (the name the key would send), Can Use Now, and Reason (why not). On Used (User, Held Item, Action name, Seconds) only the server runs. Extend the Interact ability so that E on something with BPI_Usable makes the server call On Used with Action "Interact", after the six checks in docs/multiplayer.md (who, reach and line of sight, state, numbers, pace, first come first served). If Can Use Now is false, nothing happens. Until the HUD arrives in week 3, show the verb or the reason in the top left while looking at it. Keep picking up working as it does now.

2. When it builds, look in `Interaction/` for `BPI_Usable`. Open it to see its two functions. You won't change it; your props *implement* it.

**Why On Used only runs on the server:** your PC's E key only sends the request. The server checks you're close enough and not reaching through a wall, then runs **On Used** on its own copy of the door. So anything you put after **On Used** is already server-checked, and you never need a Switch Has Authority there.

**Why Get Use Prompt works everywhere:** it only answers a question ("what would E do here?"), so it changes nothing. Every PC can ask it to draw its own prompt. It must never set a variable.

### Part 3: Build the front door

This one is all yours, in Blueprints. A door is a Blueprint job in CLAUDE.md.

1. In `Environment/Studio`, right-click → **Blueprint Class → Actor**, named `BP_FrontDoor`. Open it.
2. **Class Defaults:** tick **Replicates**.
3. **Components:** with **DefaultSceneRoot** selected, click **Add** → **Static Mesh**, name it `Door`, and set its mesh to `SM_FrontDoor`. In its Details, set **Scale** to 1, 1, 0.99, which leaves a thin gap at the top. Its pivot is the bottom of the hinge edge, so the root sits at the hinge. Add another Static Mesh, `Chain`, with `SM_DoorChain`, attached to the root (not the door), and move it to where the chain plate sits on the frame, 160 cm up on the side away from the hinge: Location 108, 2.5, 158.5 and Rotation Z 180 relative to the root, which is the `DoorChain` row of the [studio layout](../../level/studio-layout.md#placement-table).
4. **Class Settings → Interfaces → Add → BPI_Usable.** Compile. `Get Use Prompt` and `On Used` now appear under **Interfaces** in the My Blueprint panel.
5. **Variables:**

   | Name | Type | Settings |
   | --- | --- | --- |
   | `bOpen` | Boolean | **Replication: RepNotify** |
   | `bChained` | Boolean | Default ticked, **Instance Editable** |
   | `OpenAngle` | Float | Default 95, **Instance Editable** |
   | `ChainAngle` | Float | Default 8.4, **Instance Editable** |

   Two angles typed into a door are fine: they're how the prop is drawn, not a tuning number for the game. 8.4 is where the 20 cm chain goes tight, which leaves a 9.6 cm gap; the [studio layout](../../level/studio-layout.md#sight-lines) works it out and shows what a visitor sees through it. In version one the front door's chain is always on: the whole game happens in the room, and customers deal through the gap. `bChained` is there so the closet door (part 4) can be the same Blueprint without a chain, and so a crewmate can come home through the front door in stage 3.

6. **On Used** (double-click it under Interfaces): add a **Switch on Name** on **Action**, with one pin, `Interact`. From it, **Set w/ Notify bOpen** to **NOT bOpen**.
7. **The swing.** Setting a RepNotify variable runs its **OnRep** function on every PC, the server included. In `OnRep_bOpen`, call a custom event, `UpdateSwing`. In `UpdateSwing`:
   - Work out the target angle: if **bOpen**, use **ChainAngle** when **bChained**, else **OpenAngle**; if not open, 0. A **Select Float** node does each choice. Store it in a float variable `TargetYaw`.
   - Store where the door is now: `Door` → **Get Relative Rotation** → **Break Rotator** → **Z (Yaw)**, into a float `StartYaw`.
   - Add a **Timeline** (right-click → **Add Timeline**), 0.4 seconds long, one float track going from 0 to 1. Play it **From Start**. On its **Update** pin, **Lerp** from `StartYaw` to `TargetYaw` with the track as **Alpha**, put the result into a **Make Rotator** as **Z (Yaw)**, and **Set Relative Rotation** on `Door`.
8. **Get Use Prompt:** **Make Use Prompt** with **Verb** `Open` or `Close` depending on **bOpen** (a **Select Text** node), **Action** `Interact` and **Can Use Now** ticked. Short verbs in a Blueprint are fine, like button labels; anything a character says comes from the story tables.
9. Compile, save.
10. **Place it.** In `L_Studio`, delete the plain door slab from [session 13](../first-month/week-3.md#session-13-door-window-closet-and-furniture), and `FrontDoor` and `DoorChain` too if you placed those two models by hand since. Then drag `BP_FrontDoor` in at the hinge side of the doorway. Turn it until it fills the opening when closed. The `FrontDoor` row of the [studio layout](../../level/studio-layout.md#placement-table) has the numbers: Location -250, -252.5, 1.5 and Rotation Z 0, with a positive yaw swinging it into the room.
11. **The small fixtures.** Six small models have no week of their own, so bring them in now. From your file manager, drag `SM_Tap.glb`, `SM_LightSwitch.glb`, `SM_Outlet.glb`, `SM_LampPlug.glb` and `SM_CeilingBulb.glb` from `SourceArt/Environment/Studio/` into `Content/FeloniousActivity/Environment/Studio`, and `SM_StarterKitBox.glb` from `SourceArt/Growing/` into `Content/FeloniousActivity/Growing`. Keep the import window's defaults. Drag each one into `L_Studio` and type the Location and Rotation of its row in the [studio layout](../../level/studio-layout.md#placement-table): `Tap`, `LightSwitch`, `Outlet`, `LampPlug`, `Bulb` and `StarterKit_Box`. If a gray box from session 13 already stands in one of those places, delete the gray box. None of them does anything yet: they're there so the room reads as a room, and the lamp has somewhere to be plugged in when it arrives in week 9.

**What you should see:** walk up, `Open` appears in the top left, and E swings the door open and closed. It stops at the chain, a gap too small to walk through.

### Part 4: The closet's pot spot

1. In `Growing/`, make `BP_PotSpot`: an Actor with an **Arrow** component pointing forward and a flat cylinder 28 cm across and 1 cm tall (the pot's footprint), with **Collision Presets: NoCollision** and **Hidden in Game** ticked. It marks where the pot goes; week 5 puts the pot on it.
2. Place it on the closet floor at the `Pot` row's place in the [studio layout](../../level/studio-layout.md#placement-table), 265, 175, 0: centered in the closet, under the lamp's hook.
3. **The closet door.** A child Blueprint reuses everything you built, which is why it's worth knowing:
   1. Right-click `BP_FrontDoor` → **Create Child Blueprint Class**, name it `BP_ClosetDoor`, and open it.
   2. Click `Chain` in the Components panel, untick **Visible** and set **Collision Presets** to **NoCollision**, so nobody bumps into a chain they can't see. Click `Door` and set its **Scale** to 0.9, 0.8, 0.91, which fits the closet's 90 cm opening.
   3. In **Class Defaults**, untick **bChained** and set **OpenAngle** to -90. The minus makes it swing out into the room. A plus would push it into the closet's shelf.
   4. In `L_Studio`, delete the closet door you placed by hand, if you did. Drag `BP_ClosetDoor` in, and type Location 218, 230, 2 and Rotation 0, 0, -90. It should fill the closet's opening. The [studio layout](../../level/studio-layout.md#placement-table) says -160 in its `Closet_Door` row, because it shows the door standing ajar. Type -90 here: the next step does the ajar part.
4. **Start it ajar,** so the lamp's light is the first thing the player sees ([the first frame](../../demo/first-ten-minutes.md#the-first-frame)). Open `BP_FrontDoor`, the parent. Add a variable `AjarAngle`, Float, default 0, **Instance Editable**. In the Event Graph, from **Event BeginPlay** add a **Branch** on **bOpen**. From **False**, **Set Relative Rotation** on `Door`, with **Make Rotator**'s **Z (Yaw)** from `AjarAngle`. Compile. Then open `BP_ClosetDoor` → **Class Defaults** and set **AjarAngle** to -70. Play: the closet starts part open and its prompt says `Open`. The first E swings it wide, the next one shuts it.

**Optional, for feel:** once both doors work, commit, then [put a motion on them](../../animation/README.md#put-a-motion-on-a-door-step-by-step). The front door bounces back off its chain, the chain turns with it, and the closet swings slower. The page has every click, and it's a good first lesson in curves.

### Part 5: Walk everything

1. Play, and walk into every wall, corner and piece of furniture. Jump onto the mattress and the table. Walk in and out of the closet.
2. Open the console (the **`** key) and type `show collision`. The green lines are what the game bumps into. Every wall, the floor, the door and the window's blocking volume should have them. Type it again to turn it off.
3. Close the door on yourself while standing in the doorway. Note what happens and tell Claude if it pushes you through a wall.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No prompt when you look at the door | The door needs collision that blocks the look trace: check `SM_FrontDoor` has box collision (part 1). Check BPI_Usable is under **Class Settings → Interfaces** |
| The door swings in the server window only | **Replicates** isn't ticked in Class Defaults, or `bOpen` isn't set to **RepNotify** |
| It works from the server window but not the client's | The client's E must go through the Interact ability, never a **Run on Server** event on the door itself: the client doesn't own the door, so the log says *No owning connection*. Tell Claude |
| It swings around its middle | The model's pivot should be at the hinge. Check `Door` sits at the root's 0, 0, 0 |
| It swings the wrong way | Use a negative **OpenAngle** |
| You fall through the floor | The floor cube's collision is off, or the Player Start is under it. Select the Player Start and press **End** |

**Done when:**

- [ ] In the two-player test, both players walk the whole room
- [ ] Each player opens and closes the door, and the other window sees it swing
- [ ] The door stops at the chain's gap in both windows, and nobody can walk through it
- [ ] Nobody falls through the floor or walks through a wall
- [ ] The door passes the [network check](README.md#every-features-network-check): from the client, the server and both at once, and once with the **Bad** network profile

**Commits:** `art: add the front door and chain models`, `feature: things you can use with E`, `feature: a front door that opens, closes and takes a chain`, `art: mark the pot's spot in the closet`.

---

## Week 3: Pick up and use

*The groundwork for #195.*

**Goal:** look at an object, press E to pick it up, carry it, put it down on something, or use it on something. The server approves every request. The test is the watering can: carry it from the table to the closet, and use it on a test block.

**Before you start:** week 2 is merged.

### Part 1: The real watering can

1. Drag `SourceArt/Growing/SM_WateringCan_4L.glb` into `Content/FeloniousActivity/Growing`. Check its size (22 × 14 × 18 body, 47 long with the spout) and add box collision, as in week 2.
2. Open your watering can Blueprint from the first month and swap its cylinder and spout for one Static Mesh with `SM_WateringCan_4L`. Its pivot is the center of the base, so it sits flat on the table: Location 88, 40, 75, the `WateringCan` row of the [studio layout](../../level/studio-layout.md#placement-table). If you placed that model in the room by hand as well, delete it.

### Part 2: Two new keys

The first month made `IA_Interact` on E. Using what you hold and adjusting get their own input actions, so "hold to pour" can never be mistaken for "put the can down".

1. In the folder where `IA_Interact` lives, right-click → **Input → Input Action**, named `IA_UseHeld`, **Value Type** **Digital (bool)**.
2. Another, `IA_Adjust`, with **Value Type** **Axis1D (float)**. The lamp uses it in week 9.
3. Open the mapping context that lists `IA_Interact` (the screen design calls it `IMC_Room`; keep your template's name if you like). Map `IA_UseHeld` to **Left Mouse Button** and `IA_Adjust` to **Mouse Wheel Axis**. Save.
4. **Let the arrow keys walk too.** In the same mapping context, under `IA_Move`, add four more keys with **+**: **Up**, **Down**, **Left** and **Right**. Give each the same **Modifiers** as the letter it copies (Up like W, Left like A, Down like S, Right like D). Left-handed testers and anyone with a French keyboard will thank you.
5. **Give each action a name a player could read,** so a later version can offer key changing without redoing this. Open `IA_Interact`, `IA_UseHeld` and `IA_Adjust` one at a time. Under **User Settings**, choose **Player Mappable Key Settings**, and fill in **Name** (`Interact`, `UseHeld`, `Adjust`; these never change) and **Display Name** (`Pick up, open, put down`; `Use what you hold`; `Adjust`). Nothing looks different yet. [Why](../../demo/settings-and-accessibility.md#changing-keys).

### Part 3: Ask Claude for using and putting down

1. Paste:

   > Build week 3, on a branch called `mcp/pick-up-and-use`. Extend the Interact ability, following docs/ui/README.md screen 1 and the request checks in docs/multiplayer.md. E with something in hand puts it down where I'm looking, on the table, shelf or floor, upright, never inside anything; E on a BPI_Usable target still sends "Interact", with the held item. IA_UseHeld (left mouse) while holding something and looking at a BPI_Usable target sends "UseHeld"; keeping it held sends "HoldUse" every quarter of a second with the seconds since the last call, timed by the server itself (never a number from my PC, and never more than a quarter of a second at a time), so pouring can use it in week 8. Holding E on a target whose prompt asks for a hold sends "HoldInteract" once the hold time is up, for the jar and the mattress later. IA_Adjust sends "AdjustUp" or "AdjustDown", never a number. Make the watering can a child of a holdable item base class in Interaction, so the seed packet, scissors and bags can reuse it. Reach, put-down distance and the hold time stay in data. Explain what my PC sends and what the server checks.

2. Read Claude's answer about what your PC sends. You should be able to say it back in one sentence, such as *"my PC says 'use what I'm holding on that pot'; the server checks I'm close and can see it, then does it"*. Notice that your PC never says *how long* you held the button, or how far to move something: the server times and steps it itself. If a player's PC could say "I poured for 1000 seconds", or send a broken number, one cheat could ruin a pot for good.

**Optional, for feel:** what you pick up can travel to your hand in a fifth of a second instead of jumping there, with [`Curve_Item_ToHand`](../../animation/README.md#the-other-motions).

### Part 4: The room's HUD

The game has almost no HUD: a dot to aim with, the look-at prompt, and captions. The [screen design](../../ui/README.md#1-the-rooms-hud) has a picture and the steps; this part follows them.

**Never used the widget editor?** Start with [the widget editor from zero](../demo-screens/widget-editor-basics.md) and [the shared pieces](../demo-screens/shared-pieces.md). Then [the room's HUD](../demo-screens/room-hud.md) spells out every piece and wire of this part. Where this part and those pages differ, follow the pages.

Steps 1 and 2 come first because every later screen builds on them. Changing them in week 20 would mean redoing a dozen screens.

1. **Font size.** **Edit → Project Settings → Engine → User Interface**, under **UMG Fonts**, set **Font Resolution** to **72**. Now size 24 in a widget is the same size as 24 in the design's pictures. At Unreal's old default of 96, everything comes out a third bigger.
2. **One text widget for the whole game.** Ask Claude to make the small enum `EFATextRole` (Small, Body, Caption, Title), then make `WBP_Text` in `UI/Common/`: one **Text** block, a variable `Role`, and in **Event Pre Construct** a **Switch** on `Role` that sets the size to 20, 24, 28 or 40. From here on, use `WBP_Text` wherever a player reads something, never a plain Text block. The **Text size** setting in week 23 then works on every screen at once. [Why](../../demo/settings-and-accessibility.md#week-3-before-the-first-widget).
3. In `Content/FeloniousActivity/UI/`, make the three widgets from the screen design's **Build it in UMG** steps 1 to 3: `WBP_HUD` with the dot, `WBP_InteractPrompt` with the key glyph, the verb and a hint line underneath, and `WBP_Captions` with its `ShowLine` event. Plain text for the key (`E`, `LMB`) is fine until glyph images exist, but the key comes from a variable, never typed into the widget.
4. In your player controller Blueprint, **Event BeginPlay** → **Is Local Controller** → **Branch** → **True** → **Create Widget** (`WBP_HUD`) → **Add to Viewport**. Store it in a variable `HUD`. Only the player's own PC makes widgets: the server never makes one for a client.
5. Feed the prompt from the look-at trace: a looping **Set Timer by Event** every 0.1 seconds that calls `FindThingInReach` (from the first month's week 2). That function lives in your character, not in the player controller, so reach it with **Get Controlled Pawn** → **Cast To BP_Player** first. If the hit actor **Does Implement Interface** `BPI_Usable`, call its **Get Use Prompt** with the player and the held item, and show it: the key (`LMB` when **Action** is `UseHeld` or `HoldUse`, `Wheel` when it's `Adjust`, otherwise `E`, with a ring that fills while the key is held for the two `Hold` actions), the **Verb**, and when **Can Use Now** is off, the **Reason** in grey (`#9299A6`; a darker grey is hard to read on the dark panel). Only set the widget's text when the thing looked at, or its answer, changed. Hide the prompt when nothing usable is in reach.
6. Ask Claude to remove the week 2 stand-in text in the top left, now that the HUD shows the prompt.

The first-use hint line and sound captions come later: [the hint](../../ui/screen-text.md) is counted in the settings save (weeks 20 and 21), and sound captions are a setting.

### Part 5: A test block to use things on

You'll want to test using things long before there's a plant. Build a throwaway target.

1. In `Interaction/`, make `BP_UseTest`: an Actor, **Replicates** ticked, with a cube (scale 0.3) and **BPI_Usable** added under **Class Settings → Interfaces**.
2. Add a variable `Color` (Linear Color, **RepNotify**). In `OnRep_Color`, create a **Dynamic Material Instance** on the cube (first time only; store it in a variable) and **Set Vector Parameter Value** `Color`. For that, the cube's material needs a vector parameter called `Color`: make `M_UseTest` (right-click → **Material**), add a **Vector Parameter** named `Color` into **Base Color**, and give the cube that material.
3. In **On Used**, a **Switch on Name** on **Action**: `Interact` sets `Color` to white, `UseHeld` to blue and `HoldUse` to green.
4. **Get Use Prompt:** if **Held Item** is valid, **Verb** `Try it` with **Action** `UseHeld`; if not, **Verb** `Poke` with **Action** `Interact`. Tick **Can Use Now**.
5. Place one on the table.

### Part 6: Try every case

1. Pick up the can (E), walk to the closet, look at the floor and press E: it should sit upright on the floor. Pick it up again, put it on the shelf.
2. Holding the can, look at the test block: the prompt says `LMB  Try it`. Click: it turns blue. Hold the button: green. Put the can down and press E on it empty-handed: `E  Poke`, and white.
3. **Try to break it:** grab the can from across the room (nothing happens); grab through the closet wall (nothing); put it down while facing a wall up close (it should land beside you, not in the wall); spam E and the mouse button.
4. Two players: do each of these from the client window and watch the server window, then the other way round, then both at once on the same can: the first one to ask gets it. Turn on **Network Emulation** with the **Bad** profile (in [Testing your work](../testing-your-work.md#testing-with-two-players)) and do it once more.

### Part 7: Esc, and a pause menu

The game uses Esc to back out of every screen and to pause. In the editor, Esc stops Play by default, so change that first.

1. **Edit → Editor Preferences → General → Keyboard Shortcuts.** Search `Stop`, find **Stop** under **Play World (PIE/SIE)**, and change it from **Escape** to **Shift+Escape**. From now on, Shift+Esc stops Play, and plain Esc reaches the game.
2. Make an input action `IA_Pause` (**Digital (bool)**) and map it to **Escape** in your mapping context.
3. Make `WBP_PauseMenu` in `UI/` from [screen 10](../../ui/README.md#10-pause): **Resume** and **Quit** for now, with keyboard focus on Resume when it opens. Settings and Quit to title join it with the screens they open. Piece by piece: [Pause](../demo-screens/pause.md), whose prompt also covers step 4.
4. In your player controller: on `IA_Pause`, if the local player has no other screen open, create `WBP_PauseMenu` (only after **Is Local Controller**), add it to the viewport, **Set Input Mode Game and UI** and show the cursor. Only in solo (the game state's **Player Array** has one entry) does it also **Set Game Paused**: with two players the world keeps running, as in any co-op game.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Esc still stops Play | The shortcut change is per editor, under **Play World (PIE/SIE)**. Check you changed **Stop** there, not another Stop |
| The block changes color only in one window | `Color` isn't **RepNotify**, or `BP_UseTest` doesn't have **Replicates** ticked |
| No prompt at all | The HUD is made only when **Is Local Controller** is true: check the Branch. Check the timer is **Looping**, and that the block has collision for the trace |
| The client sees the host's prompt, or two prompts | The widget is being made on the server for everyone. Make it only after **Is Local Controller** |
| The can lands inside the table | Tell Claude exactly where you stood and looked. Put-down placement is its code |
| Holding the mouse button doesn't turn it green | Check you're still looking at the block while holding. Tell Claude if it turns green only after letting go |

**Done when:**

- [ ] You carry the watering can from the table to the closet, and player 2 sees it move the whole way
- [ ] Grabbing something across the room, or through a wall, does nothing
- [ ] Looking at the block shows its prompt, looking away hides it, and each window shows its own player's prompt
- [ ] Using the can on the test block turns it blue in both windows, and holding the mouse button turns it green
- [ ] Putting it down never leaves it inside a wall, the table or the floor
- [ ] Picking up and using pass the [network check](README.md#every-features-network-check)
- [ ] Esc opens the pause menu, which pauses solo play but not a two-player game
- [ ] The arrow keys walk as W A S D do
- [ ] Every piece of text on screen is a `WBP_Text`: changing its Body size changes them all

**Commits:** `art: swap in the gray-box watering can`, `feature: put things down where you look, and use what you hold on things`, `feature: a dot and a prompt that say what E and the mouse will do`, `feature: a pause menu`, `tools: add a test block for trying use actions`.

---

## Week 4: Time passes

*Ideas #263 and #286.*

**Goal:** an in-game clock that runs on the server, a wall clock you can read, and daylight through the window that turns to night. The day's length comes from `DT_GameRules`, so you can speed it up for testing without touching code.

**Before you start:** week 3 is merged.

### How time works in this game

- The clock counts **in-game minutes**, starting at midnight on day 1. A new run wakes up at 7 a.m. on day 1, minute 420. The plant, selling, saving and heat code all count time this way.
- `RealMinutesPerGameDay` in the `VersionOne` row of `DT_GameRules` is 15: one in-game day is 15 real minutes, so an in-game hour is 37.5 seconds.
- The clock runs on the server. It doesn't send the time every second: every player's PC gets three numbers (the minute at a given moment, how fast time runs, and whether it's running) and works out the time from them, so the clock hands and the sun move smoothly for free.
- **The clock's promise:** when time jumps, such as sleeping for 8 hours, it still rings every skipped hour, in order. The plant and heat rely on this: a night's sleep is 8 separate hours of growth, not one big jump.

### Part 1: Ask Claude for the clock

1. Paste:

   > Build week 4, on a branch called `mcp/game-clock`. Build a Game Clock component in C++ for BP_GameState, following the time rules in Plugins/FeloniousSim/Saving.md: in-game minutes from midnight on day 1, starting at WakeUpHour, at RealMinutesPerGameDay from a Game Rules row handle. It runs on the server, and players get it as docs/multiplayer.md's clock section says: three replicated numbers (the in-game minute at a moment of server time, the rate, and whether time is running) that change only when time jumps or stops, from which each PC works out a smooth time itself. Blueprints need: Get Day, Get Hour Of Day (a smooth float on every PC), Get Minute, Get Sun Progress (0 at sunrise, 0.5 at noon, 1 at sunset, -1 at night), On Hour Passed (server only, once per in-game hour, in order, even when skipping, with each hour and the clock's own save inside one FSaveActionScope), and Skip Hours (server only). Read SunriseHour and SunsetHour from the preset's row of DT_GameRules (6 and 20 today, already in the table and its struct). Post Time.Morning on the event list at wake-up. For testing, fa.SkipHours already exists (docs/guides/debug-room.md): don't make a second one. Register the clock with FeloniousDebug::SetTimeSkipper (Public/Debug/DebugRoom.h) so it moves the clock. Add one new console command, fa.Time hours minutes, as a FeloniousDebug::FCommand. Add an automation test that Skip Hours 8 rings exactly 8 hours in order.

2. When it builds, reimport `DT_GameRules` (right-click → **Reimport**), so Unreal has the newest table. Open it and check `SunriseHour` says 6 and `SunsetHour` says 20.
3. Open `BP_GameState`, click **Add**, search `Game Clock`, and add it. In its Details, set **Game Rules** to `DT_GameRules` and the row to `VersionOne`. Compile and save.
4. Remove the `Debug.Hello` event from week 1 if you like; it has done its job.

### Part 2: The wall clock

1. Drag `SM_WallClock.glb`, `SM_WallClock_HourHand.glb` and `SM_WallClock_MinuteHand.glb` from `SourceArt/Environment/Studio/` into `Environment/Studio`.
2. Make `BP_WallClock` (Actor). Add three Static Mesh components: `Face` (`SM_WallClock`), and `HourHand` and `MinuteHand`, both attached to `Face` at 0, 0, 0. The hands' pivots are already at the clock's center.
3. **Work out which way the hands turn.** In the viewport, select `MinuteHand` and change its **Rotation**: try **Y (Pitch)** first. If the hand sweeps around the face, that's the axis. If it swings out of the face, put Pitch back to 0 and try **X (Roll)**. Note which one it is.
4. **Event Graph:** from **Event BeginPlay**, add **Set Timer by Event** with **Time** 0.25 and **Looping** ticked. Drag from its red **Event** pin and add a **Custom Event**, `UpdateHands`. In `UpdateHands`:
   - **Get Game State** → **Cast To BP_GameState** → get **Game Clock** → **Get Hour Of Day**. It's a number from 0 to 24, such as 13.5 for half past one.
   - Minute hand angle: **Fraction** of the hour × 360.
   - Hour hand angle: (hour **%** 12) × 30. (The `%` node is the remainder.)
   - **Set Relative Rotation** on each hand, putting the angle on the axis you found. If the hands run backwards, multiply by -1. On Pitch they should need it.
5. **Hang it on the wall.** It goes on the closet's front wall, facing the mattress. The numbers are the `WallClock` row of the [studio layout](../../level/studio-layout.md#placement-table).
   1. Click **Compile**, then **Save**, and go back to the `L_Studio` tab at the top.
   2. If you placed clock models by hand in [session 13](../first-month/week-3.md#session-13-door-window-closet-and-furniture), type `clock` in the **Outliner**'s search box, click each one it finds and press **Delete**. Then clear the search box.
   3. Press **Ctrl+Space** to open the Content Drawer, find `BP_WallClock`, and drag it into the room. Anywhere will do.
   4. It's still selected. In **Details**, under **Transform**, click in Location's first box and type `220`, press **Tab**, type `115`, press **Tab**, type `190`, press **Enter**.
   5. In Rotation's third box (Z), type `90` and press **Enter**. The first two stay 0.
   6. Click in the viewport and press **F** to fly to it. You should see the clock's face from inside the room.

   **Nobody has checked the 90 in Unreal yet.** It's worked out from how Unreal imports models. If the clock is buried in the wall, type `-90` in that third box instead and tell Claude, so the table can be fixed.

This runs on every PC, which is right: hands are only looks. The time itself comes from the server.

### Part 3: Day and night through the window

1. **Get the lights ready.** In `L_Studio`, select the **Directional Light** (the sun) and set **Mobility** to **Movable**. Select the **Sky Light**, set **Mobility** to **Movable** and tick **Real Time Capture**, so the sky's light changes as the sun moves. With the sun selected, check **Atmosphere Sun Light** is ticked, so the sky itself darkens at night. If you added `Window_Light` from [Lighting the studio](../../level/room-lighting.md#part-4-the-sun-and-the-window), check its **Intensity** is `0`, or the room never gets dark.
2. Make `BP_DayNight` in `Environment/Studio` (Actor). Add a variable `Sun`, type **Directional Light** (Object Reference), **Instance Editable**, and a float `SunYaw`.
3. **Event BeginPlay:** get `Sun`'s **Actor Rotation**, **Break Rotator**, and store its **Yaw** (Z) in `SunYaw`. You keep the direction you chose in [session 14](../first-month/week-3.md#session-14-light-the-studio), so the light still comes through your window.
4. Add a looping timer every 0.5 seconds, as with the wall clock, calling `UpdateSun`:
   - **Get Game State** → **Cast To BP_GameState** → get **Game Clock** → **Get Sun Progress**, the same three nodes the wall clock starts with.
   - If it's 0 or more (day): pitch = progress × -180. At sunrise the sun is level (0), at noon straight down (-90), at sunset level the other way (-180).
   - If it's below 0 (night): pitch = 30, pointing up from below the horizon.
   - **Set Actor Rotation** on `Sun` with **Make Rotator**: **Y (Pitch)** your pitch, **Z (Yaw)** `SunYaw`, **X (Roll)** 0.
5. Drag `BP_DayNight` into the level. In its Details, set **Sun** to the level's Directional Light with the dropdown or the eyedropper.

**Why no tuning numbers here:** sunrise and sunset come from `DT_GameRules` through the clock. The -180 and the 30 only describe how a sun moves across a sky, which never needs tuning.

**Next, once the window goes dark at 8 p.m.:** this simple sun goes straight over the roof, so it stops shining in soon after noon. For a beam on the mattress in the morning and an orange window in the evening, do [Part 5 of Lighting the studio](../../level/room-lighting.md#part-5-make-the-day-move).

### Part 4: Test it with a two-minute day

1. In the repository, open `Data/Core/DT_GameRules.csv` in VS Code. In the `VersionOne` row, change `RealMinutesPerGameDay` from `15` to `2`. Save, then run `python3 Tools/check-data.py`.
2. In Unreal, right-click `DT_GameRules` → **Reimport**.
3. Play. An in-game hour now takes 5 seconds. From 7 a.m., the window should go dark about 65 seconds in, as the wall clock passes 8 p.m.
4. Try the console: `fa.Time 19 50` jumps to ten to eight, and `fa.SkipHours 8` sleeps through the night. `fa.SkipHours` was there before this week; now it moves the clock too.
5. **Two players:** both windows' clocks should agree, and both go dark together.
6. Set `RealMinutesPerGameDay` back to `15`, check, reimport. Make sure the CSV is back to 15 before you commit.
7. **Tools → Test Automation**: run the clock's test from Claude.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The clock isn't on the wall, or only a flickering disk is | It's facing into the wall, so its face and hands are inside it. Change its Rotation Z from 90 to -90, or from -90 to 90 |
| The hands don't move | Check the Cast To BP_GameState succeeds: put a **Print String** on its **Cast Failed** pin. If it fails, the game mode isn't using `BP_GameState` (week 1, part 2) |
| The day is still 15 minutes long | The reimport didn't happen, or the CSV wasn't saved. Open `DT_GameRules` in Unreal and check the number. Is **Game Rules** on the clock set to `VersionOne`? |
| The window never goes dark | The sun's **Mobility** isn't Movable, or the Sky Light's **Real Time Capture** is off. Check `BP_DayNight`'s **Sun** is set. A wrong exposure can hide the change: click `Exposure` in the Outliner, type `exposure` in the **Details** search box, and check **Exposure Compensation** is 0 and **Min EV100** and **Max EV100** are both 3. A lower number makes the picture brighter, so night looks less dark. If you added `Window_Light`, set its **Intensity** to 0 until [Part 5](../../level/room-lighting.md#part-5-make-the-day-move) drives it |
| Light comes from the wrong side | Change the sun's yaw in the level, then play again: `BP_DayNight` keeps whatever yaw it starts with |
| The client's clock is a few seconds behind | Up to a second is normal. More than that, tell Claude, with Network Emulation off |

**Done when:**

- [ ] With the day length set to 2 minutes in `DT_GameRules`, the window goes dark as the wall clock passes 8 p.m.
- [ ] Both players' wall clocks agree, also with the **Bad** network profile on
- [ ] You set the day length back to 15 without touching code
- [ ] The clock's automation test passes: 8 skipped hours ring 8 times, in order

**Commits:** `feature: an in-game clock that runs on the server`, `feature: a wall clock you can read`, `feature: daylight through the window turns to night`, `balance: add sunrise and sunset hours to the game rules`. Then tick **Weeks 1 to 4** on the [roadmap](../../roadmap.md) and commit `docs: tick the first four build weeks on the roadmap`.

---

[← Build weeks](README.md) · [Weeks 5 to 9: the plant →](weeks-05-09.md)
