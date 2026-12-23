# Blocking out the studio, step by step

This is the hands-on companion to the [studio layout](studio-layout.md). It follows [week 3 of the first month](../guides/first-month/week-3.md) session by session, and says at each step which table of the layout to type in and how to check it. Do the sessions in order and commit at the end of each one, as week 3 says.

**What you'll have at the end:** `L_Studio` with the room, its closet, every version one prop, the lights, two tagged player starts, and the hallway outside the door, all at the measured positions.

**This is a proposal, not an order.** Week 3 makes the room's layout your design call. Sketch your own room first in session 11. If yours differs from this plan, keep yours where you like it better and ask Claude to update the table: the script then re-checks walkways, sight lines and the rest for your version.

## Before you start

**Typing numbers in quickly.** Select an actor, then in **Details → Transform** click into Location's X box, type the number and press **Tab**: the cursor moves to Y, then Z. Rotation and Scale work the same. Typing ignores grid snapping, so the numbers land exactly.

**Making many cubes.** Make one cube, name it, then **Ctrl+D** duplicates it in place. Rename the copy (**F2**) and type its numbers. That's quicker than going back to Quick Add each time.

**Rotation's three boxes** are X, Y and Z: roll, pitch and yaw. The tables write them in that order, so "0, 0, -90" means type -90 in the third box.

**If something's off,** don't nudge it by eye. Read the row again: most mistakes are a number typed into the wrong box, or a minus sign missing. If the table itself looks wrong, tell Claude which row.

## Session 11: Plan the room

1. Do the session as written: sketch your room with sizes.
2. Then open the [plan](studio-plan.svg) and compare. The room, door, window and closet sizes are week 3's, so the differences are where things sit.
3. Ask Claude about anything you'd change: *"In docs/level/studio-layout.csv, move the table 50 cm toward the window and run the plan script. Tell me what changes."*
4. Make `L_Studio` and set it as the default map, as the session says.

**Done when** you have your sketch and know where you differ from the plan.

## Session 12: Floor, walls and ceiling

The shell is exactly week 3's, so type the session's own tables. They're also the layout's **Studio/Shell** table, minus the `Window_Blocker`, which comes in session 13.

**Check:** fly through the door opening and the window opening. The door opening is 100 wide and 215 tall, and the window is 120 × 120 with its sill 90 cm off the floor. Line up a cube against each opening if you're not sure.

## Session 13: Door, window, closet and furniture

**1. The closet: try it yourself first.** Week 3 asks you to work out the closet's numbers yourself, and that's the best exercise of the week. Do it, then compare with the layout's **Studio/Closet** table. Here's how it's worked out, so you can check your reasoning, not just the answer:

- The inside is 70 deep (X 230 to 300) and 150 wide (Y 100 to 250), in the north-east corner, so it uses the room's east and north walls.
- The **side wall** closes the south end. 10 cm thick, centered on Y 95, running X 230 to 300: Location (265, 95, 130), Scale (0.7, 0.1, 2.6).
- The **front wall** runs along X 225 with a 90 cm opening from Y 140 to 230, so it's two pieces either side of the gap and a header above it, the same way you built the door wall in session 12. The opening is 200 tall, so the header fills 200 to 260.

If your numbers match the table, well done. If they don't, find the step where they part.

**2. The front door.** Week 3 has a plain slab here. If you've imported the gray-box models (step 6 below), use `SM_FrontDoor` from the **Studio/Props** table instead: its pivot is the hinge, so later the door can swing by turning it.

**3. The window.** The `Window_Blocker` row in **Studio/Shell**. For a Blocking Volume, type its size into **Brush Settings** (X 120, Y 20, Z 120) instead of scaling it.

**4. Furniture and markers.** The cube rows in **Studio/Props**: the mattress, table, counter, hot plate, sink, fridge, the shelf by the door, the three cord pieces and the floorboard marker. The welcome note, light switch, outlet, bulb and tap have models now: place them with step 6. Skip every row whose v is 2 or 5 (the cereal box and the radio), and leave the floorboard out too if you like: it's version 2.

**5. Outliner folders.** Put each actor in the folder its table names: `Studio/Shell`, `Studio/Closet`, `Studio/Props` and so on.

**6. The models.** Version one's models are in `SourceArt/`. There are 37 gray boxes. The plant, the trimmed bud, the grow lamp, the pocket scale and the zip bags are now [demo models](../../SourceArt/README.md#demo-models), with more detail. The ones that replaced a gray box keep its name and pivot, so they go in the same places. If you imported an old one already, right-click it in the Content Drawer and choose **Reimport**. The [SourceArt guide](../../SourceArt/README.md#importing-into-unreal) says to import each one with the feature that uses it, not all at once. For a first walk-through, import the door and the props you want to see; for the rest, a cube at the model's size is fine until its feature comes.

**Check the first model's orientation.** The table assumes how the models come in, and nobody has checked that in Unreal yet. So check it with these two before placing the rest:

1. Import and place `SM_FrontDoor`:
   - In Unreal, press **Ctrl+Space** to open the Content Drawer and open `FeloniousActivity/Environment/Studio`. If a folder is missing, right-click → **New Folder**.
   - Click **Import**. In the file window, go to the repository's `SourceArt/Environment/Studio` folder, click `SM_FrontDoor.glb` and click **Open**. Leave the import options as they are and click **Import**.
   - Drag the new `SM_FrontDoor` from the Content Drawer into the room.
   - In **Details → Transform**, type its row's numbers: Location `-250`, `-252.5`, `1.5` and Rotation `0`, `0`, `0`.
2. It should fill the doorway exactly, flush with the room side of the wall.
3. Type Yaw 30. The door's free edge should swing into the room. Then put Yaw back to 0.
4. If the door only fills the doorway at a different Yaw, such as 90, 180 or -90, every model came in turned by that much. Add that number to the Yaw of every model row as you place it, and tell Claude, so the table can be fixed for everyone.
5. Import `SM_WallClock` the same way as the door and drag it from the Content Drawer into the room.
6. In **Details → Transform**, type Location `220`, `115`, `190` and Rotation `0`, `0`, `90`, pressing **Tab** between boxes and **Enter** after the last. If step 4 gave you a number to add, add it to the 90.
7. Click in the viewport and press **F** to fly to it. Its face should look out from the closet's front wall, toward the mattress.
8. If the clock is buried in the wall instead, type `-90` in Rotation's third box. If that brings its face out, the models have come in mirrored. Stop and tell Claude before placing more.

**7. Walkways.** Fly through at standing height. The script already checked every walkway is at least 100 cm wide, so if somewhere feels tight, a row is probably typed wrong.

**Done when** everything in rows marked 1 is in the room, named and foldered, and you can't fly out of the window.

## Session 14: Light the studio

Type the **Studio/Lights** table, using the [lighting plan](studio-layout.md#lighting-plan) for what each setting is for. [Lighting the studio, hour by hour](room-lighting.md) does the same with every click spelled out, plus the paint colors the numbers were worked out for.

- **Sun:** the Basic level's own Directional Light. Only its rotation matters: (0, -35, -90) for day. Check that a patch of sunlight lands on the floor between the mattress and the table.
- **Bulb:** set **Intensity Units** to **Lumens** before typing 800.
- **Window light:** a soft Rect Light just inside the window, with its arrow pointing into the room. Set its Intensity to 0 when you've seen it work, and leave it there until [day and night](room-lighting.md#part-5-make-the-day-move) drives it.
- **Closet lamp:** 40 lumens is right, however small it looks. After typing its numbers, drag `Closet_GrowLight` onto `GrowLamp` in the Outliner. That attaches it, so it follows the lamp when you change the cord's length.
- **Night:** set the sun's Pitch to 10. The room should be dark but walkable, with the closet the brightest thing in it.
- **Exposure:** the Post Process Volume from session 4, with Exposure Compensation 0 and Min and Max EV100 both 3.

**Try the lamp heights.** Select `LampHanger` and change its Scale Z to the numbers in the [lamp table](studio-layout.md#the-lamps-height), then set `GrowLamp`'s Z to match (260 minus 100 × the Scale Z). Put it back to the starting height (Scale Z 1.61, Z 99) when you're done.

**Done when** day and night both look right and you've noted your `stat fps`, as in week 3.

## Session 15: Walk around your room

1. Use the **Studio/Starts** table for both player starts. Fill each one's **Player Start Tag** in Details: `Host` for P1 and `Guest` for P2. The [multiplayer plan](../multiplayer.md) picks each player's start by its tag.
2. When Claude has built the player, play. Player 1 should wake by the mattress looking at the closet, with the table and phone about a third of the way to the left, and the clock just left of straight ahead. The [spawn table](studio-layout.md#sight-lines) lists what should be in the first frame.
3. **Walk the day.** Follow the routes in the [paths picture](studio-paths.svg): mattress to closet, table, sink, back to the closet, table, window, door, jar, bed. Anywhere you catch on a corner, tell Claude where.
4. **Two players.** Set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Window 2 should start inside the front door looking up the room at player 1 and the lit closet.
5. **Walk speed.** Try the character's **Max Walk Speed** at 600 (the default) and at 350. The [decisions list](studio-layout.md#decisions-for-the-director) says why; keep what feels right and tell Claude, so it goes in a data table.

**Done when** you can walk every route without catching, both players start in the right places, and you've picked a walk speed.

## Bonus session: the hallway

*About an hour and a half, once the room is done. The regulars knock from here (feature 12).*

You build this once and then only ever look at it from inside. So it has the walls, two lights, and the few things that show through the front door's chain gap. Everything in it is a row in the [placement table](studio-layout.md#placement-table), under the headings that start with **Hallway**. **Build only the rows with a 1 in the v column.** The other doors, the third light and their trim come with the peephole, [in version 2](#version-2-what-the-peephole-adds).

`L_Studio` opens by itself when you start the editor. If another level is open, press **Ctrl+Space** for the Content Drawer, go to `FeloniousActivity/Maps` and double-click it.

**1. The walls, floor and ceiling.** Seven cubes, from the **Hallway/Shell** table.

1. In the toolbar at the top, click the **Quick Add** button (a cube with a green plus) → **Shapes** → **Cube**.
2. In **Details → Transform**, type the first row's Location and Scale, pressing **Tab** between boxes and **Enter** after the last.
3. Press **F2** and type its name, `Hall_Floor`.
4. Press **Ctrl+D** to copy it, then type the next row's numbers and name. Do that until all seven are in.
5. The two north walls carry on from your studio's south wall, so there's no wall to make where your door is.

**2. Bring in the three models.**

1. Press **Ctrl+Space** for the Content Drawer and open `FeloniousActivity/Environment`.
2. Right-click an empty spot → **New Folder**, and name it `Hallway`. Double-click it to go in.
3. Click **Import**. In the file window, go to the repository's `SourceArt/Environment/Hallway` folder.
4. Click `SM_HallTube.glb`, then hold **Ctrl** and click `SM_Doormat.glb` and `SM_DoorCasing.glb`. Click **Open**.
5. Leave the import options as they are and click **Import**. Leave `SM_DoorNumber.glb` for version 2.

**3. The trim.** These are the rows with a 1 in the **Hallway/Trim** table.

1. Drag `SM_HallTube` from the Content Drawer into the level. Type the `Hall_Tube_A_Case` row's Location and Rotation, then press **F2** and type its name.
2. Press **Ctrl+D**, and make the copy `Hall_Tube_B_Case` with its own row.
3. Drag in `SM_Doormat` and give it the `Hall_Mat` row.
4. Drag in `SM_DoorCasing` and give it the `Casing_Stairs` row.
5. `Hall_Rail` and `Hall_Skirting` are cubes: **Quick Add → Shapes → Cube**, then their rows. They are 2.5 and 1.5 cm thick, so type every number after the point.
6. If the front door needed a number added to its Yaw in [session 13](#session-13-door-window-closet-and-furniture), add the same number to the Yaw of each model here. The two cubes don't need it.

**4. The stair door.** Drag another `SM_FrontDoor` from `Environment/Studio` into the level and give it the `Door_Stairs` row. If you haven't imported the door, use a cube at Location `-697.5`, `-360`, `107.5` and Scale `0.05`, `1`, `2.15`. It never opens.

**5. The two lights.** From the **Hallway/Lights** table, only `Hall_Tube_A` and `Hall_Tube_B`.

1. **Quick Add → Lights → Rect Light**. Type the row's Location and Rotation, and name it.
2. Give it the settings in [the hallway tubes](room-lighting.md#the-hallway-tubes-hall_tube_a-and-hall_tube_b), in the order they're written.
3. Press **Ctrl+D**, and make the copy `Hall_Tube_B` with its own Location.

**6. Where visitors stand.** From the **Hallway/Spots** table, the four rows with a 1.

1. Click **Window → Place Actors**. In the panel's search box, type `target`.
2. Drag **Target Point** into the level, type the row's Location and Rotation, and name it exactly as the row does, so you and Claude mean the same spot later.
3. Do the same for the other three. You won't see them when you play. Skip all of **Studio/Spots** too; they're for version 2.

**7. Tidy up.** Put each actor in the Outliner folder its table names. If you've done [the paint](room-lighting.md#part-2-paint-the-gray-boxes), give the walls, floor and ceiling the same three colors as the room, the rail and the board `MI_Graybox_Furniture`, and the stair door `MI_Graybox_Pale` on its `Graybox_Paint` slot. The other models bring their own colors.

**8. Look out through the chain.** This is what the hallway is for, so check it from where a player stands. The picture below is at night, so make it night first.

1. Click `Sun` in the Outliner. Write down the number in Rotation's second box, its Pitch, then type `10` there. If `Window_Light` is on, write down its **Intensity** and set it to `0`.
2. Click `FrontDoor` in the Outliner and type `8.4` in Rotation's third box. That's as far as the chain lets it open. If you've done build week 2, the door is `BP_FrontDoor`: add 8.4 to its third box instead. Its chain turns with it here, which is fine for this check.
3. Put in a stand-in visitor: **Quick Add → Shapes → Cylinder**, Location `-205`, `-330`, `88`, Scale `0.44`, `0.44`, `1.76`.
4. In **Place Actors**, type `camera` and drag a **Camera Actor** into the level. Give it Location `-114`, `-188`, `165` and Rotation `0`, `-8`, `-123`.
5. Open the viewport toolbar's **Camera Options** menu (the camera picture above the 3D view) and, under **Movement**, choose **Pilot CameraActor**. Now you see what the camera sees. Don't fly around: that moves the camera too. If you nudge it, type its numbers again.
6. The shapes should look like this, with a plain cylinder in place of the visitor. The colors only match once you've done [the fixed exposure](room-lighting.md#part-1-fix-how-bright-the-camera-is) and the paint.

   ![The whole screen at the chain: the front door and the wall, a gap between them with a strip of a visitor in it](hallway-chain-gap.png)

7. Open the same menu and choose **Stop Piloting Actor**. Click the camera in the Outliner and press **Delete**, then do the same with the cylinder.

**9. Look in through the chain,** the way a visitor would. With the door still at `8.4`, fly out into the hallway and up close to the gap, at about 160 cm. You should see across to the table and the closet, and not the mattress or the jar on the shelf.

**10. Put it back.** Type the door's old number back in its Rotation (`0` for the plain `FrontDoor`). With the door shut and the sun still down, look at the floor inside the door: there's a thin pale line of light under it. Then give `Sun` its old Pitch, `-35` from session 14, and `Window_Light` its old Intensity.

**Done when** both views match, and you've seen the line of light under the door.

**Save, then commit.** Press **Ctrl+Shift+S** to save everything: the level and the three models you brought in. Git only sees what's saved. Then commit: `art: gray-box the hallway outside the studio`

### Version 2: what the peephole adds

*Not now. Do this when the peephole (#272) is being built.* It shows far more of the hallway than the chain gap does:

![The hallway through the peephole: a visitor on the doormat, another waiting to the left, and Doreen's door to the right](hallway-peephole.png)

1. Import `SM_DoorNumber.glb` from `SourceArt/Environment/Hallway`, as in step 2 above.
2. Place the rows with a 2 in **Hallway/Trim** and **Hallway/Doors**, except `Door_4C`: nothing in the room ever shows it. A door, its frame and its number are three different models that all take the same Location and Rotation.
3. Copy `Hall_Tube_B` to make `Hall_Tube_C`. It lights the far end of the hallway. It needs no fitting, because the peephole can't see that part of the ceiling.
4. Place the rows with a 2 in **Hallway/Spots** and **Studio/Spots**.
5. **Check it:** put a **Camera Actor** at Location `-200`, `-256`, `160` and Rotation `0`, `0`, `-90`, and pilot it as in step 8. You should see 4A's door at the right-hand edge. The peephole itself bends the picture to fit in much more.

## Optional: the street below

Only if the window looks too empty at dusk. Type the two rows in **Street/Optional**, then move the Basic level's own floor down to Z -1010 or delete it, so it doesn't sit where your street is. From the window you should see the street 10 m below and a lower building across the road, with sky above it. The [window section](studio-window-section.svg) shows what's in view from where you stand.

## Changing the room later

Change the room in the CSV first, not only in the editor, so the plan and the checks stay true:

1. Ask Claude: *"Move the fridge 20 cm toward the counter in docs/level/studio-layout.csv and run the plan script."* Or edit the CSV yourself in VS Code.
2. Run `python Tools/make-studio-plan.py`. Every check should show a tick. A cross says what broke, such as a walkway under 100 cm.
3. Type the changed numbers into the editor.
4. Commit the CSV, the pictures and the page together.
