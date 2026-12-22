# Week 3: Gray-box the studio

**By the end of this week** the real project has `L_Studio`: the run-down studio apartment from the design doc, built to scale out of plain gray boxes and lit. On Saturday, Claude builds the player and you walk around your own room for the first time.

A **gray box** (or *blockout*) is a level built from simple shapes, to test size, layout and feel before any art. CLAUDE.md's scope guard keeps it that way until the fun check: don't spend time on looks yet.

This week is in the **real project**. Commit at the end of every session.

[← Week 2](week-2.md) · [The first month](README.md) · [Week 4 →](week-4.md)

**A measured plan of this room** is in [the studio layout](../../level/studio-layout.md): every gray box with the numbers to type, the lights, the player starts and the hallway outside the door, checked by a script. The [blockout guide](../../level/studio-blockout.md) follows these sessions step by step. Sketch your own room first: the layout is your design call, and the plan is there to compare with.

---

## Session 11: Plan the room

*Weeknight, about 2 hours*

**Goal:** a sketch of the studio with real sizes, and an empty `L_Studio` level that opens by default.

### What the room has to hold

From the one-room demo ideas you kept in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y) (numbers in brackets):

- A **front door** with a peephole and a chain lock, where customers knock (#272, #256)
- One **window** onto the street, with blinds, where day and night show (#262, #263, #264)
- The **closet** you'll turn into your first grow space (#261)
- A **mattress** on the floor, to sleep and save (#265)
- A **kitchenette**: counter, fridge and hot plate (#168)
- A **table** where the scale and bags will go (#68, #195)
- A **radio** (#170), a **light switch** by the door (#262) and a **loose floorboard** (#116)

### Starting sizes

Unreal measures in centimeters. These are starting points; change anything once you've walked around in it.

| Thing | Size in cm | Why |
| --- | --- | --- |
| Room, inside | 600 × 500 | About 30 m², a small studio |
| Ceiling height | 260 | A low, cheap apartment |
| Walls | 20 thick | Thinner walls let Lumen's light leak through |
| Front door opening | 100 wide × 215 tall | Wider than a real door: in first person, rooms and doorways feel tighter than in life |
| Closet, inside | 150 wide × 70 deep, 90 cm opening | Room for a pot, a lamp and a fan later |
| Window | 120 × 120, bottom edge 90 off the floor | |
| Mattress | 140 × 200 × 25 | On the floor, because it's run-down |
| Counter | 180 × 60, 90 tall | |
| Fridge | 60 × 65 × 170 | |
| Table | 120 × 70, 75 tall | |
| Walkways | at least 100 wide | The player is about 70 wide and 176 tall |

If the room feels cramped once you're walking around, make the room bigger rather than the furniture smaller. Games usually build interiors a little larger than real life.

### Do it

1. Sketch the room from above on paper, with the sizes. Graph paper at one square = 50 cm makes it quick. Put the door, window and closet where they make sense to you: this is your design call.
2. Photograph the sketch, send it to your PC, and ask Claude:

   > Here's my studio sketch: ~/Pictures/studio-sketch.jpg. Check the sizes against a 176 cm player and tell me what will feel cramped or too empty. Don't change anything yet.

3. Open the real project (`bash Tools/open-editor.sh`, or the app launcher).
4. In the Content Drawer, make the folders `FeloniousActivity/Maps` (right-click → **New Folder**). Folder names are in [Naming and folders](../naming-and-folders.md).
5. **File → New Level → Basic.** Save it as `L_Studio` in `FeloniousActivity/Maps`. Keep its sun and sky: they'll shine through your window.
6. **Edit → Project Settings → Maps & Modes:** set both **Editor Startup Map** and **Game Default Map** to `L_Studio`.
7. Close the editor and commit.

**Done when:**

- [ ] You have a sketch with sizes, and Claude's notes on it
- [ ] The editor opens straight into `L_Studio`

**Commit:** `art: add the studio level and open it by default`

---

## Session 12: Floor, walls and ceiling

*Weeknight, about 2 hours*

**Goal:** a closed room with a door opening and a window opening.

Build from **Quick Add → Shapes → Cube**. A cube is 100 cm on each side and its center is its pivot, so you set its size with **Scale** and its place with **Location**, both in Details. Typing the numbers is quicker and more exact than dragging. These numbers put the middle of the room at the origin, with the floor's top at height 0. If your sketch differs, adjust them, or ask Claude to work out yours.

**The shell:**

| Name | Location (X, Y, Z) | Scale (X, Y, Z) |
| --- | --- | --- |
| `Floor` | 0, 0, -10 | 6.4, 5.4, 0.2 |
| `Ceiling` | 0, 0, 270 | 6.4, 5.4, 0.2 |
| `Wall_East` | 310, 0, 130 | 0.2, 5.0, 2.6 |
| `Wall_West` | -310, 0, 130 | 0.2, 5.0, 2.6 |

**The south wall, with the front door** (100 wide, 215 tall, near the west corner). A wall with a hole is three boxes: one each side of the gap and one above it.

| Name | Location | Scale |
| --- | --- | --- |
| `Wall_South_Left` | -285, -260, 130 | 0.7, 0.2, 2.6 |
| `Wall_South_Right` | 85, -260, 130 | 4.7, 0.2, 2.6 |
| `Wall_South_OverDoor` | -200, -260, 237.5 | 1.0, 0.2, 0.45 |

**The north wall, with the window** (120 × 120, 90 cm off the floor). Four boxes: either side, below and above.

| Name | Location | Scale |
| --- | --- | --- |
| `Wall_North_Left` | -240, 260, 130 | 1.6, 0.2, 2.6 |
| `Wall_North_Right` | 140, 260, 130 | 3.6, 0.2, 2.6 |
| `Wall_North_UnderWindow` | -100, 260, 45 | 1.2, 0.2, 0.9 |
| `Wall_North_OverWindow` | -100, 260, 235 | 1.2, 0.2, 0.5 |

Then:

1. Rename each cube as you go (F2) and put them all in an Outliner folder `Studio/Shell` (select → right-click → **Move To → Create New Folder**).
2. Select the ceiling and press **H** to hide it while you work. Ctrl+H shows everything again.
3. Make sure there's a **Player Start** inside the room. If the Outliner has none, add one: Quick Add → **Basic → Player Start**. Press **End** to drop it to the floor.
4. Play. Until session 15 you'll fly a simple camera rather than walk, but it still bumps into walls. Fly through the door and around the room.
5. Delete the Basic level's own large floor if it gets in the way (it's the floor outside; yours is inside).

**Done when:**

- [ ] The room is closed except for the door and window openings
- [ ] Every piece has a name and sits in `Studio/Shell`

**Commit:** `art: gray-box the studio's walls, floor and ceiling`

---

## Session 13: Door, window, closet and furniture

*Weeknight, about 2 hours*

**Goal:** everything from your sketch is in the room as a gray box.

1. **The closet.** Wall off a 150 × 70 cm space in a corner with 10 cm thick walls and a 90 cm opening, the same way you made the door. Work out the numbers yourself this time. If you get stuck, ask Claude: *"Give me the location and scale for each piece of the closet wall. The closet is in the north-east corner, 150 wide and 70 deep inside."* Once you've tried, compare with the layout's `Studio/Closet` table; the [blockout guide](../../level/studio-blockout.md#session-13-door-window-closet-and-furniture) shows how its numbers are worked out.
2. **The front door.** A slab 100 × 5 × 215 cm standing in the doorway. It doesn't open yet; that's a later feature.
3. **The window.** Leave the opening empty so daylight comes in. To stop the player climbing out, add an invisible wall: Quick Add → **Volumes → Blocking Volume**, sized to fill the opening. It blocks players but not light.
4. **Furniture.** Cubes and cylinders at the sizes from session 11: mattress, counter, fridge, a small box on the counter for the hot plate, the table, a small box for the radio.
5. **Markers** for things that come later: a small box on the wall by the door at 120 cm for the light switch, and a thin 60 × 20 × 2 cm box on the floor for the loose floorboard.
6. Put everything in `Studio/Props`, named after what it is (`Mattress`, `Fridge`, `Table`).
7. Fly through at standing height and check the walkways are at least 100 cm wide.

**Done when:**

- [ ] Every item on your sketch has a gray box in the right place
- [ ] You can't fly out of the window

**Commit:** `art: gray-box the studio's door, window, closet and furniture`

---

## Session 14: Light the studio

*Weeknight, about 2 hours*

**Goal:** daylight through the window by day, and only your own cheap lamps by night.

SM6 is already on in this project from session 5, so Lumen works.

The steps below are the short version. [Lighting the studio, hour by hour](../../level/room-lighting.md) spells out every click and number: do its Parts 1 to 4 for this session, then come back for steps 6 and 7. Its later parts wait for later weeks.

1. **Daylight.** Select the level's **Directional Light** (the sun) and rotate it (E) until light falls through the window onto the floor.
2. **A bare ceiling bulb.** A Point Light near the ceiling in the middle of the room. Tick **Use Temperature** and set about 2700 for a warm, cheap bulb.
3. **The closet lamp.** A **Rect Light** (a flat panel light) at the top of the closet, pointing down, slightly cooler in color. It's a stand-in for the starter kit's cheap lamp (#267). In **Details**, set **Intensity Units** to **Lumens** first, then **Intensity** to `50`. That's far less than a real grow lamp, so the plant keeps its color ([why](../../level/room-lighting.md#the-closet-lamp-closet_growlight)).
4. **Night.** Rotate the sun so it points up from below the horizon. Now only your lamps light the room. Adjust them until the room is dark but you can still find your way around.
5. If brightness keeps drifting as you look around, set a fixed exposure: click `Exposure` in the Outliner, type `exposure` in the **Details** search box, tick the small box beside **Exposure Compensation**, **Min EV100** and **Max EV100**, and type `0`, `3` and `3`. No `Exposure` in the list? [Part 1](../../level/room-lighting.md#part-1-fix-how-bright-the-camera-is) adds it.
6. **Measure the speed.** Play, press the **`** key (left of 1) to open the console, type `stat fps` and press Enter. Note the number. A gray-box room should run very fast; this is your baseline for later. See [Testing your work](../testing-your-work.md#handy-console-commands) for more commands.
7. Put the lights in an Outliner folder `Studio/Lights`.

**Done when:**

- [ ] By day the window lights the room; by night only your lamps do
- [ ] You've written down your `stat fps` number

**Commit:** `art: first lighting pass for the studio`

---

## Session 15: Walk around your room

*Weekend, about 5 hours*

**Goal:** press Play and walk around the studio on foot. With two players, each sees the other walking.

This is your first full feature with Claude, through the loop in [Saving your work](../saving-your-work.md) and [Working with Claude](../working-with-claude.md).

1. Make sure everything from this week is committed and pushed. Source Control should be empty.
2. Start Claude Code in the repository and ask:

   > Session 15 of the first-month guide. Build the player for the studio: a first-person character that walks with WASD, looks with the mouse and jumps with Space, spawning in L_Studio. Follow CLAUDE.md: Character Movement Component, a C++ class with a Blueprint child in Characters/Player, input assets in Core/Input, and a game mode in Core set as the project default. Work on a branch called mcp/player. Explain each piece in plain words before you build it, and tell me when to close and reopen the editor.

3. Let Claude work. Expect it to:
   - write C++ and ask you to **close the editor**, then build with `Tools/build-editor.sh` and fix its own compile errors. (On Linux, the editor can't recompile C++ while it's open the way Windows tutorials show; see [Unreal on Linux](../unreal-on-linux.md#compiling-c).)
   - make the input assets (`IA_Move`, `IA_Look`, `IA_Jump` and a mapping context) inside the editor through Unreal MCP, or walk you through making them as you did in session 8.
4. **Test on foot.** Walk into every corner. Go through the door, into the closet, round the table. Jump under the ceiling. Look for anywhere you get stuck or that feels too tight or too wide.
5. **Fix the room.** Now that you're walking, adjust sizes in `L_Studio`. This is exactly what gray boxes are for.
6. **Two players.** Add a second **Player Start** a little apart from the first, or use the two starts from the layout's `Studio/Starts` table, tagged `Host` and `Guest`. Next to Play, open the **⋮** menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**, and press Play. Two windows open. Walk in one and watch the other. Movement is shared between players without extra work, because the Character Movement Component handles it: your first multiplayer feature.
7. Ask Claude to commit, push and open a pull request. On GitHub, read the changes, then click **Merge pull request** ([Trying something risky](../saving-your-work.md#trying-something-risky) has the steps). Back on your PC, switch to `main` and pull.

**Done when:**

- [ ] Play puts you on foot inside `L_Studio`, and walking, looking and jumping all work
- [ ] With two players, each window shows the other player moving
- [ ] The pull request is merged into `main`

**Commits:** Claude's, on `mcp/player`, plus yours for any room changes, such as `art: widen the studio doorway after the first walk-through`.

---

[← Week 2](week-2.md) · [The first month](README.md) · [Week 4: Pick it up, the real way →](week-4.md)
