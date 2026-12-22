# Build weeks 39 to 43: out of the front door

**By the end of week 43** you can take the chain off, walk down four flights, cross the lobby and stand on Tallow Street at night, looking up at your own window. It's all gray boxes, and it's the first piece of Corvale.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 34 to 38](weeks-34-38.md) · [Build weeks](README.md) · [Weeks 44 to 47 →](weeks-44-47.md)

---

## Before week 39

- [ ] Version two is done: three testers could say what gave them away
- [ ] You've read [the town design's page on how it gets built](../../world/README.md#how-it-gets-built), and the [Halcyon](../../world/README.md#the-halcyon) above it. Half an hour
- [ ] You've looked at [the picture of the building](../../world/halcyon.svg) in your browser. Keep it open for five weeks

### What a kit is

A **kit** is a small set of pieces that snap together on a grid, like bricks. Build few pieces, use them everywhere. Every wall piece is 3 m wide, every floor is 3 m high, and every street is 17.5 m from wall to wall. Your studio is already two pieces wide, so it fits in without moving a wall.

A script makes the pieces and Claude writes the script. You place them. Unreal then has three ways to keep many pieces as one thing:

| Way | Use it for | Never put in it |
| --- | --- | --- |
| **Level Instance** | An inside you place more than once, like the hallway. It's a small level of its own. Change it once, and every copy changes | Doors, people, anything with rules |
| **Packed Level Actor** | A building's outside. Unreal melts all the walls into one cheap object | Anything but plain models. Lights and Blueprints are thrown away |
| **A plain actor in the level** | Doors, lights with a job, signs, people | |

**Why no doors in a Level Instance:** a door's state is sent from the server to every player, and things inside level instances don't always arrive. Keep everything with rules in `L_Studio` itself, on top of the copies.

### How long this should take

The town design plans 6 weeks for all of stage 2's town, and the jail set in [week 48](weeks-48-52.md) is one of them. These five are the rest. Nobody has built a block yet, so **write down the real time.** When a part is done, type its true weeks into the `ActualWeeks` column of [build-plan.csv](../../world/build-plan.csv) and run `python3 Tools/make-world-map.py`. Every later part of the town is resized by it.

**If it runs late, cut in this order:** the roof, then the far end of the brick row. Never the lobby or the front steps. [That's where you get caught.](../../world/README.md#what-each-stages-slice-costs)

---

## Week 39: The street kit

**Goal:** a real street under your window: road, curbs, sidewalks, lamps, a bus stop. You can fly down and stand on it.

**Before you start:** the list above. Branch `mcp/street-kit`.

### Part 1: Ask Claude for the pieces

1. Paste:

   > Build week 39 of docs/guides/build-weeks. Write a new script in Tools, make-town-kits.py, on Tools/meshkit.py, in the style of Tools/make-later-models.py, with its street kit: a 3 m long road section (two lanes and two parking strips), curb, sidewalk 3 m deep, a sidewalk corner, a crossing, a drain, a tree pit and a no-entry barrier for the end of the world, plus anything the 17.5 m section in docs/world/README.md needs. Pivots on the ground at the back left corner, so pieces snap on a 300 grid. Simple box collision. Reuse SM_Streetlight, SM_BusShelter, SM_BusStopSign, SM_Car and SM_BuildingBin; don't make them again. Files in SourceArt/Environment/Street, a row in the asset log for each.
   >
   > Then the placement: a new table halcyon-layout.csv in docs/level, and a page halcyon-layout.md made from it, in the shape of the studio's placement table, starting with one 3 m wide slice of Tallow Street at X 0. Work from Tools/make-world-map.py's numbers: the building's wall is at Y 270, the street is 100 cm below the ground floor, so Z -1000. Check no two pieces overlap. Show me a picture of it from above before I place anything.

2. Look at the picture. Is there a curb on both sides? Is the bus stop across the road from you? Then import: drag the new files from `SourceArt/Environment/Street` into `Content/FeloniousActivity/Environment/Street`, and leave the options as they are.

### Part 2: Set the grid

1. In the viewport's toolbar, click the small **grid icon** so it's lit. Click the number next to it and look for `300`.
2. It isn't there. Open **Edit → Editor Preferences**, search `Decimal Grid Sizes` (under **Viewports → Snap**), click **+**, and type `300`. If your list shows 1, 2, 4, 8 and so on, the power of two setting is on: either untick it, or add 300 to **Pow 2 Grid Sizes** instead.
3. Choose 300. Now dragging a piece moves it in steps of one piece.

### Part 3: One slice, then a street

1. Delete `Street_Ground`. The street is real now.
2. **Place one slice** from the table: sidewalk, curb, road, curb, sidewalk. Type the numbers, don't drag, and don't press **End**: a street piece belongs exactly at Z -1000.
3. **Make it one thing.** Select all five (Ctrl-click them in the Outliner). Right-click one → **Level → Create Packed Level Actor…** **Pivot Type: World Origin**. **OK**. Name it `L_Street_Slice` and save it in `Maps/Kits/`. Unreal also makes `BPP_Street_Slice`, and swaps your five pieces for it.
4. **Copy it along.** Click it, hold **Alt** and drag along X: a copy moves with you, one step at a time. Better: select it, **Ctrl+D**, and add 300 to X. Then select those two and double them. Then four. Five doublings is 32 slices, or 96 m. Tallow Street runs from X -5100 to 3000, which is 27: delete the extras.
5. **To change it later:** right-click a slice → **Level → Edit**. Change the piece, and click **Save** in the **Details** panel. Every slice changes.
6. **The crossing** is a slice of its own. Put it at X 300, in line with the bus stop.
7. **Street things** from version two are placed already. Now add lamps: a `BP_Streetlight` every 12 m on each side, the far side shifted by 6 m. Put cars in the parking strips, no two the same color next to each other.
8. **The ends.** At each end, a row of no-entry barriers and a **Blocking Volume** across the whole street, 400 high. East is where the viaduct will stand in stage 3. It's roadworks until then, which is also a joke about the county.

### Part 4: Test it

1. Press **Play**, then **F8** to leave your body, and fly down to the road.
2. Better: right-click the sidewalk in the viewport → **Play From Here**. You're standing on Tallow Street. Walk both ways. Nothing trips you, and the curb is a step, not a wall.
3. **Look up.** Your window is on the top floor, three floors above. At night with the lamp on and the curtains open, it glows. *Like a fish tank,* said Ash. Now you've seen it.
4. Back in the room: the window's view is the same as before, only better.
5. Press the console key and type `stat fps`. Write the number down. That's your street's starting point.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The pieces have thin gaps between them | The pivot isn't at the corner, or a piece was dragged without the grid. Type its Location |
| The packed slice has no collision | Open one of the pieces and check **Collision** shows a box. A packed actor keeps what its pieces have |
| Lamps disappeared when you packed | They weren't plain models. Undo, and pack only the five ground pieces |
| You fall through the street | Two things to check: collision on the piece, and that you didn't start inside it |
| Everything's flickering at the seams | Two pieces lie on top of each other. Select one, press Delete, and see if one is still there |

**Done when:**

- [ ] You can walk the street from end to end and can't leave it
- [ ] The view from 4B shows the same bus stop in the same place as before
- [ ] Changing one slice changes the street
- [ ] The real time is in `build-plan.csv`, next to `Street_Kit`

**Commits:** `tools: a script for the town's street and wall pieces`, `art: Tallow Street in gray boxes`.

---

## Weeks 40 and 41: The walls, the stairs and the lobby

**Goal:** you walk out of 4B, down the stairs past every landing, and across the lobby to the front door. The building is there, all four floors of it.

**Before you start:** week 39 is merged. Branch `mcp/halcyon`.

### Part 1: Ask Claude for the walk-up kit

1. Paste:

   > Build weeks 40 and 41 of docs/guides/build-weeks. Add the walk-up kit to make-town-kits.py, on the 3 m grid of docs/world/README.md: outside wall plain, with a window, with a door; a corner; a roof edge; the front steps, six of them for the 1 m; a stair flight that rises 150 with nine steps, a landing, a handrail; an inside wall with a doorway 100 wide and 215 high; a floor and ceiling piece; and a row of mailboxes. Outside walls have both sides, since you can look out through them. Files in a new folder, Building, in SourceArt/Environment.
   >
   > Then the Halcyon's rows in halcyon-layout.csv, from the rooms in draw_halcyon in Tools/make-world-map.py: the stairs from X -1020 to -720 and Y -990 to 270; the ground floor at Z -900 with the lobby under 4B and the front door at X 0, Y 270; the hallway's levels at Z 0, -300, -600 and -900. The fourth floor's hallway already exists from docs/level/studio-layout.md: use its real sizes, replace Hall_Wall_West with a wall that has a doorway to the stairs, and don't move anything the studio needs. Check overlaps, head room of 200 on every stair, and that a 34 cm wide, 176 cm high person can walk from Spot_Visitor to the front door. Draw me the plan and a slice before I place anything.

2. **Read the two drawings against [the design](../../world/halcyon.svg).** The front door is straight below your window. The stairs are on the west side, the left end as you come out of your door. This is the moment to say "the lobby should be bigger". After this week it's work.
3. Import the new files into `Content/FeloniousActivity/Environment/Building`.

### Part 2: One hallway, four times

1. In the Outliner, select the hallway's plain pieces: `Hall_Floor`, `Hall_Ceiling`, every `Hall_Wall_…`, the rails and skirtings, the casings, `Hall_Tube_B` and `_C` with their cases, and the three `Wall_South_…` pieces, which are your room's wall *and* the hallway's.
   **Leave out:** every door, the number plates, the mat, `BP_HallTube`, the target points, and Doreen's five dark walls.
2. Right-click one of them → **Level → Create Level Instance…** **Pivot Type: World Origin**. Name it `L_Hallway`, in `Maps/Kits/`. **OK**.
3. Play. Your floor must look exactly as it did. Doreen still walks. If something's gone, press **Ctrl+Z** and look at what you selected.
4. Select the `L_Hallway` instance, **Ctrl+D**, and set the copy's Location to 0, 0, **-300**. Again at **-600** and **-900**.
5. **Doors on the other floors.** Nobody opens them, so they're models, not Blueprints: `SM_FrontDoor` in each doorway of floors 2 and 3. Place one floor's four, select them, make them a Level Instance `L_HallDoors`, and copy that to the other floor. On the ground floor, `MGMT` is where 4A is, and the doorway below your own door stays open: it leads into the lobby.
6. **Take away what can't be seen.** Lights cost the most. Click each `Hall_Tube` inside `L_Hallway` (right-click → **Level → Edit** first), and in **Details** set **Max Draw Distance** to 1500 and **Max Distance Fade Range** to 300. Lights on other floors switch off by themselves.

### Part 3: The stairs

1. Place one floor's stairs from the table: flight, landing, flight, and the walls around them. Then select them, make a Level Instance `L_Stairs`, **World Origin** again, and copy it at -300 and -600.
2. **Walk it.** Right-click the top landing → **Play From Here**, and go all the way down and up again. Your character steps up 45 cm by itself, so 17 cm steps are easy.
3. Lights: one `SM_HallTube` with a **Rect Light** on each landing, with the hallway's settings and the same **Max Draw Distance**. One of them is out. Mr. Pruitt tries it every weekday at nine and writes something down.
4. A door between the stairs and each hallway would hide who's coming. Leave the doorway open for now. If sound carries too well, a door here is an easy change later.

### Part 4: The lobby and the front door

1. Place the lobby's pieces: floor, walls, ceiling, the mailboxes, a tube light. Behind it, the bins' room.
2. **The building's front door.** Right-click `BP_FrontDoor` → **Create Child Blueprint Class**, `BP_BuildingDoor` in `Environment/Building`. Do what you did for the closet door: untick **bChained**, then click the chain, the viewer and the three deadbolt pieces one by one, untick **Visible** and set **Collision Presets** to **NoCollision**. It's a pair of doors 2 m wide, so scale `Door` to match one half and put a second, shut half next to it as a plain model. Place it at the front wall.
3. **The steps** go outside, down to Z -1000.
4. **Signs.** Words on signs are typed in Unreal, never painted into a picture. Ask Claude:

   > A row struct for DT_Signs in the FeloniousSim plugin, and BP_Sign in Environment/Street: a plate, two Text Render components for the big line and the small one, and an Instance Editable row name. It fits the text to the plate and never shows a sign whose Version or Opens is later than this stage. Add BP_Mailbox for later; nothing in it yet.

   Then import `Data/World/DT_Signs.csv` and place `Halcyon_Name` over the front door, `Halcyon_Lobby` by the mailboxes and `Halcyon_Buzzer` outside. Put the sheriff's flyer on the wall, too.
5. **The bin is real now.** Move `BuildingBin` into the bins' room. Until now, holding E on your trash can sent the bag down by itself. Ask Claude: *"The bag from BP_TrashCan is now carried by hand to BuildingBin in the lobby, and GrowWasteInTrash is recorded when it goes in there. Anyone who meets me on the stairs can see I'm carrying a bag; that's a look, not heat."*

### Part 5: People come up the stairs now

`Spot_VisitorArrive` was a place where people appeared. Now they can walk the whole way.

1. Add target points `Spot_Street` (on the sidewalk by the front steps, Z -1000) and one on each landing: `Spot_Landing_3`, `_2`, `_1`.
2. Make the **Nav Mesh Bounds Volume** big enough for the building and the street: Location -900, 1000, -350, **Brush Settings** X 9500, Y 4500, Z 1600. Press **P**. There must be green on every stair.
3. **No green on the stairs?** Open **Edit → Project Settings → Navigation Mesh** and find **Generation**. Two numbers decide: **Agent Max Step Height**, which must be more than one step's 17 cm, and **Cell Height**, which must be a good deal less than it. Lower **Cell Height** to 5, wait for the green to be worked out again, and look. Go back to where it was if nothing changes, and tell Claude.
4. Ask Claude:

   > Visitors from the Stairs now start at Spot_Street and walk up. The planner's times don't change: they set off early enough to be at Spot_VisitorArrive on the same minute as before. If nobody is near enough to see them, don't walk them: put them on the landing below the nearest player. Same when they leave.

### Part 6: Test it

1. Take the chain off, open your door, turn left, and go down. Four floors, and every landing looks like the last one, with one dead light. Cross the lobby. Open the front door. Steps, street, night.
2. **Shut in or shut out?** Your own door is yours: it opens from the hallway too.
3. Go out while a customer is due. They come up the stairs past you, knock, wait, and text you that nobody was home. Meet Lenny on the stairs once. It's a good moment.
4. Stand on the third floor and listen: steps come up from below.
5. **Look back up from the street.** The building has walls on all sides you can see.
6. `stat fps` in the lobby, on the stairs and in the hallway. Write them next to the street's.
7. **Two players:** one goes down, one stays. The one upstairs sells to a customer. The one downstairs watches that customer come and go. Run it with the **Bad** profile too: nobody falls through a stair.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The fourth floor went dark or lost a wall | Something with rules was in the selection. Undo, and pack again without it |
| Changing `L_Hallway` changes only one floor | You're looking at a copy that was broken apart. Delete it and copy the instance again |
| Customers stand at the bottom of the stairs | No green on one flight. Press **P** and find where it stops |
| They walk through walls to the door | Walk To Spot settles for the nearest point it can reach (ask Claude to check **Allow Partial Path** is off), or they were put inside a wall. `fa.Hall` says where each one thinks it is |
| You hit your head on the stairs | 200 cm of head room is needed above every step. Tell Claude which flight |
| The frame rate halves in the hallway | Count the lights that are on: type `stat gpu`. Check the **Max Draw Distance** of the tubes, and that **Cast Shadows** is off on all but two |
| The street door has a deadbolt since you bought one | The three deadbolt pieces are still **Visible** in `BP_BuildingDoor` |
| The front door blows the second half open | Only one half is a Blueprint. The other is a model with no rules |

**Done when:**

- [ ] You can walk from your bed to the street and back without a loading screen, a gap or a trip
- [ ] Floors 2 to 4 are one hallway, and changing it changes all of them
- [ ] A customer walks up from the street and arrives at the same minute as before
- [ ] The lobby has mailboxes, a flyer and a sign from Mr. Pruitt
- [ ] It's still at least 60 frames per second on your PC, in every place you wrote down
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `art: the walls and stairs of the Halcyon`, `feature: walk down to the lobby and out of the front door`, `feature: customers come up the stairs`.

---

## Week 42: Both sides of Tallow Street

**Goal:** the two block faces you see from the window are buildings, with a grocery you can't go into yet and a bus stop Lenny waits at.

**Before you start:** the Halcyon is merged. Branch `mcp/tallow-street`.

### Part 1: Your side

The Halcyon is one of four walk-ups in a row, and all four are the same building. *The post is always wrong.*

1. Ask Claude for rows in `halcyon-layout.csv` for one whole front, the wall and the roof edge of `X -1020 to 960`, windows on every floor, and the same front again for the other three at the places in `buildings()` of `Tools/make-world-map.py`. Fronts only: no insides, no backs.
2. Place the first front's pieces. Your own window stays the real one: leave its wall piece out.
3. Select them all → **Level → Create Packed Level Actor…**, **World Origin**, `L_Halcyon_Front`. Copy it along the street for the other three.
4. **Lit windows.** Ask Claude: *"A material for window glass with a warm light behind it that's on or off per window from its place in the world, with fewer on after midnight. No timers, no lights."* Doreen's kitchen light is the exception: hers follows her.

### Part 2: The Brickyard's side

1. Delete `Building_Across`. The brick row is 11 m tall and 60 m long, from X -3000 to 3000, with its front at Y 2020.
2. Ask Claude for its rows, with the same kit: lower windows, a flat roof, half of it boarded up. Place it, pack it as `L_Brickyard_Front`.
3. **Sunup Grocery** is at about X 2800. A door that doesn't open, a lit window and the signs `Brick_Grocery`, `Brick_Change` and `Brick_GroceryAds`. If you try the door: closed until stage 3, in words that suit a shop. *"We're restocking. We're always restocking."* Any better line goes in the story table.
4. **The other signs** on this side: `Brick_Works` in old paint, `Brick_BusStop` on the pole, `Brick_Bench` on the bench, `Brick_Boards` on the boarded-up house.
5. **What you see from the bus stop.** Stand at the shelter at night and look up at 4B with the lamp on and the closet open. The town guide says you can see straight up into it. If you can't, raise the lamp's reach in the room, not the street.

### Part 3: Lenny waits for the nine

Ask Claude:

> Lenny stands at the bus stop for part of the day, from a new DT_HallRoutines row with Place BusStop, and says one of three lines if you walk up to him, from the barks table. He never talks business in the street. On a day he has ordered he crosses the road and comes up. No bus comes: they run from Update 1.

### Part 4: Test it

1. The window at night: a street with people's windows lit, a grocery's light, a man at a bus stop.
2. The view at noon: does anything look like it's made of cardboard? It's all gray. That's fine. But if a building has no top from up here, it needs its roof.
3. `stat fps` at the window, and at both ends of the street looking down its whole length. That second one is the hardest view of the stage.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Below 60 frames per second looking down the street | `stat unit` says who's slow: **Draw** is too many separate things (pack more), **GPU** is too much light (fewer shadows). Ask Claude with both numbers |
| Windows all switch at once | The material isn't using each window's place in the world. Tell Claude |
| The front next door cuts into your room | Its pivot isn't World Origin. Type its Location |

**Done when:**

- [ ] The window's view is a place, and you can go and stand in it
- [ ] Every sign on both sides comes from `DT_Signs`
- [ ] 60 frames per second in the worst view

**Commits:** `art: Tallow Street has two sides`, `feature: Lenny waits for a bus that doesn't come`.

---

## Week 43: The walk out of the front door

**Goal:** a street at night that works: people can walk it, a patrol has a route, and the light and the dark are somewhere on purpose. Weeks 44 to 47 put a deputy on it.

**Before you start:** week 42 is merged. Branch `mcp/street-paths`.

### Part 1: Where feet can go

1. Press **P** on the street. Green on both sidewalks, the road, the steps and the lobby floor.
2. **People should use sidewalks.** Place a **Nav Modifier Volume** over the two driving lanes. In **Details**, set its **Area Class** to `NavArea_Obstacle`. It's still walkable, but it costs more, so people cross only when they have to. Leave the crossing out of it.
3. Check furniture: the shelter, the bins and the parked cars should cut holes in the green.

### Part 2: The patrol's route

1. Place eight **Target Points** in a loop: `Patrol_01` at the west end of your side, along the sidewalk, past the front steps, over the crossing, past the bus stop, along the brick row and back. Turn each one the way somebody would look there.
2. One of them, `Patrol_03`, is right at the front steps, looking at the door. Another, `Patrol_06`, is at the bus stop, looking up.
3. Ask Claude:

   > BP_PatrolRoute in Environment/Street holds an ordered list of target points and how long to stand at each. Add fa.WalkRoute to walk a gray-box test person along it, so I can see it before the officer exists. Nothing about looking or noticing yet: that's week 45.

4. Place a `BP_PatrolRoute` and pick the eight points in order.

### Part 3: Light and dark

You'll be followed here one day. Where it's bright, you're seen. Where it's dark, you aren't. So decide it now, on purpose:

1. Play at midnight and walk the route yourself. Under each lamp, a pool of light about 8 m across, and darkness between.
2. **Three dark places:** between two lamps by the parked cars, the far end of the brick row, and the doorway of the boarded-up house. Take a lamp away or move it until they're really dark. **One bright one:** the front steps. There's a lamp right over them.
3. **It must still be playable.** Dark means you see shapes, not nothing. Check it with **Brightness** at its lowest setting and at its highest.
4. **Shadows:** **Cast Shadows** on for the lamps by the front steps and the bus stop only. The rest off. Type `stat gpu` and look at the shadow line before and after.
5. Write the three dark places on the plan in `halcyon-layout.md`. Claude needs them in week 45.

### Part 4: Two people who have nothing to do with you

A street with one patrol and you on it is a stage. Ask Claude:

> Two or three passers-by an evening, from a new small table DT_StreetPeople: when, from which end to which end, and what they carry. Adults only, all shapes. They use BP_HallPerson and the nav mesh, step around each other, never stop, never look at my door and never count for anything. Fewer after ten, none after one.

Their bodies are the regulars' models in other coats, until there are more.

### Part 5: Test it

1. `fa.WalkRoute`. Follow the test person round from ten steps behind. They never step into the road except at the crossing, and never walk into a car.
2. Walk from your bed to the bus stop, and count. By the plan it's about 75 m, so 20 to 25 seconds. If it feels long, it's long: say so now, before the street is full.
3. Ten minutes at the window with the lamp off. Do you know which people matter? You shouldn't. Yet.
4. **Two players:** both see the same passers-by in the same places. Run it with the **Bad** profile: people glide a little, and never teleport.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Everybody walks in the road | The modifier volume is missing or its area class is the default one |
| The walker stops at the steps | No green on six steps. See [the stairs](#part-5-people-come-up-the-stairs-now) |
| People bump and stick | Ask Claude for **Avoidance** on Character Movement, for passers-by only |
| The street's too dark on a Steam Deck screen | It's darker than your monitor. Lift the darkest places until shapes show on a phone screen, too |

**Done when:**

- [ ] The test walker does the whole route ten times without help
- [ ] Three dark places and one bright one are on the plan
- [ ] You'd believe somebody lives on this street
- [ ] 60 frames per second at midnight with everybody out
- [ ] The five parts' real weeks are in `build-plan.csv`, and the map script has run
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: people walk Tallow Street at night`, `art: light and dark on Tallow Street`, `docs: how long the first street really took`. Then tick **Weeks 39 to 43** on the [roadmap](../../roadmap.md).

---

[← Weeks 34 to 38](weeks-34-38.md) · [Build weeks](README.md) · [Weeks 44 to 47: the case against you →](weeks-44-47.md)
