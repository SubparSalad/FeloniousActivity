# The studio and the hallway: measured floor plan

This page is the level design for the one-room demo's first version: apartment 4B, a run-down studio on the fourth floor, and the hallway outside its door. It gives every gray box, model, light and player start the numbers you type into the editor, says why each thing sits where it does, and shows what can be seen from the door, the window and the spawn.

**Version:** one. The room has what feature 1 of the [one-room demo](../demo/one-room-demo.md) asks for, plus the hallway the regulars knock from (feature 12). Things for later versions are in the table with their version number, so the room is planned once, but you build only the rows marked **1**.

**To build it,** follow the [blockout guide](studio-blockout.md), which goes with week 3 of the [first month](../guides/first-month/week-3.md).

**One table, checked by a script.** Every position lives in [studio-layout.csv](studio-layout.csv). [`Tools/make-studio-plan.py`](../../Tools/make-studio-plan.py) reads it and checks that nothing overlaps, both doors swing clear, every walkway is at least 100 cm wide, the player starts are clear, the lamp fits, and the sight lines below still hold. Then it redraws the four pictures and refills the tables marked "made by the script" on this page. To move something, edit the CSV and run it from the repository root (it works in fish):

```
python Tools/make-studio-plan.py
```

GitHub runs it with `--check` on every pull request, so this page, the pictures and the CSV can't drift apart.

## Contents

- [How to read the numbers](#how-to-read-the-numbers)
- [The plan](#the-plan)
- [The hallway](#the-hallway)
- [Placement table](#placement-table)
- [The lamp's height](#the-lamps-height)
- [The window at night](#the-window-at-night)
- [Sight lines](#sight-lines)
- [Hiding spots for later versions](#hiding-spots-for-later-versions)
- [Lighting plan](#lighting-plan)
- [Walking paths for a typical day](#walking-paths-for-a-typical-day)
- [Decisions for the director](#decisions-for-the-director)
- [Where the numbers come from](#where-the-numbers-come-from)

## How to read the numbers

- **Centimeters,** as in Unreal. X and Y are across the floor and Z is up. The middle of the studio's floor is (0, 0, 0), and the floor's top is at Z 0, exactly as [session 12](../guides/first-month/week-3.md#session-12-floor-walls-and-ceiling) sets it up.
- **Location, Rotation and Scale** are the three rows of the **Transform** section in the Details panel. Rotation's three boxes are X, Y and Z: roll, pitch and yaw. Almost everything here only turns on Z (yaw). A positive yaw turns something from +X toward +Y.
- **Cubes** from Quick Add are 100 cm on each side with their pivot in the middle, so Scale 1.2 makes a side 120 cm. **Models** from `SourceArt/` are real size, so their Scale is 1 unless the table says otherwise. Their pivots are listed in [SourceArt/README.md](../../SourceArt/README.md#gray-box-models).
- **North, east, south and west** are only names, kept from week 3: `Wall_North` is the wall at +Y (the window wall) and `Wall_East` is at +X (the closet and kitchenette wall). They are not a real compass and don't match the editor's views.
- **The pictures are drawn the way Unreal 5.6 and later show the Top view:** +X points down the page and +Y points left. If your Top view is turned another way, turn the picture until its axis arrows match the ones in the viewport's corner.
- **The v column** is the version that needs the thing. Build the 1s now. A 2 or a 5 is a spot kept free for later; skip it for now.

## The plan

![Top-down plan of the studio and the hallway, with every gray box labeled](studio-plan.svg)

**The room** is 600 × 500 cm inside with a 260 cm ceiling and 20 cm walls, the sizes from [session 11](../guides/first-month/week-3.md#session-11-plan-the-room). The front door is near the south-west corner, the window is in the west half of the north wall, and the closet fills the north-east corner. Every walkway is at least 100 cm wide, measured by the script with a 50 cm radius around the walking line, and the player is 70 cm wide.

| Zone | Where | What's there, and why |
| --- | --- | --- |
| **The door corner** | South-west, X -250 to -150 on the south wall | The front door, hinged on its west side so it opens into the room toward the mattress. The chain is on the latch side. The light switch is beside the latch at 120 cm. On the wall just east of the door, the shelf with the cash jar: one step from the door, so money goes straight in after a sale, but out of a visitor's view (see [Sight lines](#sight-lines)). |
| **The bed corner** | North-west, X -300 to -160 | The mattress on the floor, beside the window. The loose floorboard (version 2) is just south of it, on the floor nobody walks on. |
| **The window** | North wall, X -160 to -40, 90 to 210 cm up | One window onto the street, four floors up. Daylight from here reaches the floor between the mattress and the table. The power outlet for the lamp is just east of it, at 30 cm. |
| **The table** | The middle of the room, 120 × 70, 75 tall | Where the work happens: the scale, the trim tray, the bags, the phone, and the watering can's home at the closet end. It sits where both the door and the closet are a few steps away. |
| **The closet** | North-east corner, 150 × 70 inside, opening 90 wide facing west | The grow spot: the pot under the lamp, with the starter kit's box on the floor and a shelf above it holding the soil bag and the seed packet. The door starts ajar (Yaw -160, about 70 degrees open), so the lamp's light spills out. The wall clock hangs on its front wall, facing the mattress. The lamp's cord runs from the outlet along the north wall and in under the closet door. |
| **The kitchenette** | East wall, south half | Counter with the hot plate and the sink. The sink is the tap for the watering can in version one, and its leaking pipe (#299) is a version 2 story beat. The fridge is at the counter's north end, with Pruitt's welcome note taped to it at 140 cm, in the first frame. |

The two **player starts** are tagged for the [multiplayer plan](../multiplayer.md): `PlayerStart_P1` (tag `Host`) beside the mattress, facing the closet, and `PlayerStart_P2` (tag `Guest`) just inside the front door, looking up the room at player 1 and the lit closet. Both come from the [first ten minutes](../demo/first-ten-minutes.md).

## The hallway

The fourth-floor hallway runs east and west outside the door: 180 cm wide and 12.2 m long inside (X -700 to 520, Y -450 to -270), with the same 260 cm ceiling. Its north wall is the studio's south wall, carried on past both ends.

**You never walk into it in version one,** so it has only what you can see from inside. In version one that's a strip of the far wall through the front door's chain gap. From version two the peephole shows much more, including Doreen's door. The [placement table](#placement-table) marks each piece with the version that first shows it, and the script checks that against the view through the gap.

| Lenny at the door | A step to the right, with nobody there |
| --- | --- |
| ![Through the chain gap, zoomed in: a strip of a gray visitor, with the chain across their chin and the plain wall behind](hallway-chain-gap-closer.png) | ![Through the chain gap, zoomed in: the far wall running toward the stairs, with its rail and the board along the floor](hallway-chain-gap-stairs.png) |

*Both are zoomed in; [the whole screen](#sight-lines) is further down. `Tools/preview-hallway.py` draws these from the real models, places and light settings, at 9 p.m. It isn't Unreal, so trust it for what's in view, not for the exact look.*

- **The stairs** are at the west end, behind `Door_Stairs`. Visitors appear and disappear beside it, at `Spot_VisitorArrive`. Neither the gap nor the peephole can see that corner, so the stair door never has to open; its sound does the work.
- **The far wall** has a wooden rail at 100 cm and a board along the floor. Behind a visitor's head it's plain on purpose, so their face stands out.
- **Your doormat** is where visitors stand. The top takes a picture, so it can have a word on it later.
- **4A, Doreen's door,** is across the hall and 2 m along, so her "very good peephole" ([demo story](../story/demo-story.md)) looks across at whoever stands at your door. It's version 2: nothing shows it before the peephole does. Its number plate is one model with her peephole, and the glass has its own material slot (`Graybox_Emitter`), so it can go dark when she's looking. When her door has to open, `Hall_Wall_South` needs an opening there, 100 × 215 cm like yours.
- **4C** is your neighbor on the same side, to the east, and **4D** is across from it. The peephole shows 4D. Nothing in the room ever shows 4C, so leave it out until you can walk the hallway, in stage 2. None of these doors open; they're the same door model as yours.
- **`Spot_Visitor`** is where a customer stands when they knock, 60 cm out from your door and facing it. **`Spot_Handover`** is the chain gap at hand height, where a bag goes out and cash comes in. **`Spot_VisitorWait`** is where a second visitor stands while someone else is at the door ([the people outside the door](../demo/people-at-the-door.md)). **`Spot_NoteDrop`** (version 2) is the floor just inside the door, where notes slid under it land.
- **Light** comes from flat tube lights on the ceiling, cooler than your own warm bulb, so the strip of light under your door looks like the hallway's. Version one needs two, outside your door and by the stairs. Those two have a fitting (`SM_HallTube`) just above them. The third lights the far end, which only the peephole shows, and its fitting is out of view even then.
- **Not built:** the stairwell, the building's outside, and any trim on your own side of the hallway. Nothing in version one shows them, and the [window](#the-window-at-night) needs only the sky.

## Placement table

Made by the script from [studio-layout.csv](studio-layout.csv). Every Outliner folder gets its own table, in the order you build them. "Make it with" says where each thing comes from; a model (`SM_…`) is dragged in from the Content Drawer once it's imported. Type each row's numbers into the Details panel and rename the actor (F2) to its name.

<!-- BEGIN GENERATED: placement -->
**Studio/Shell**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Floor` | Quick Add → Shapes → Cube | 0, 0, -10 | 0, 0, 0 | 6.4, 5.4, 0.2 | 1 | Week 3 session 12. Top at Z 0 |
| `Ceiling` | Quick Add → Shapes → Cube | 0, 0, 270 | 0, 0, 0 | 6.4, 5.4, 0.2 | 1 | Week 3 session 12. Hide it with H while you work |
| `Wall_East` | Quick Add → Shapes → Cube | 310, 0, 130 | 0, 0, 0 | 0.2, 5, 2.6 | 1 | Week 3 session 12 |
| `Wall_West` | Quick Add → Shapes → Cube | -310, 0, 130 | 0, 0, 0 | 0.2, 5, 2.6 | 1 | Week 3 session 12 |
| `Wall_South_Left` | Quick Add → Shapes → Cube | -285, -260, 130 | 0, 0, 0 | 0.7, 0.2, 2.6 | 1 | Week 3 session 12. Hinge side of the front door |
| `Wall_South_Right` | Quick Add → Shapes → Cube | 85, -260, 130 | 0, 0, 0 | 4.7, 0.2, 2.6 | 1 | Week 3 session 12. Latch side of the front door |
| `Wall_South_OverDoor` | Quick Add → Shapes → Cube | -200, -260, 237.5 | 0, 0, 0 | 1, 0.2, 0.45 | 1 | Week 3 session 12. Door opening 100 wide and 215 tall |
| `Wall_North_Left` | Quick Add → Shapes → Cube | -240, 260, 130 | 0, 0, 0 | 1.6, 0.2, 2.6 | 1 | Week 3 session 12 |
| `Wall_North_Right` | Quick Add → Shapes → Cube | 140, 260, 130 | 0, 0, 0 | 3.6, 0.2, 2.6 | 1 | Week 3 session 12 |
| `Wall_North_UnderWindow` | Quick Add → Shapes → Cube | -100, 260, 45 | 0, 0, 0 | 1.2, 0.2, 0.9 | 1 | Week 3 session 12. Window sill at 90 cm |
| `Wall_North_OverWindow` | Quick Add → Shapes → Cube | -100, 260, 235 | 0, 0, 0 | 1.2, 0.2, 0.5 | 1 | Week 3 session 12. Window head at 210 cm |
| `Window_Blocker` | Quick Add → Volumes → Blocking Volume | -100, 260, 150 | 0, 0, 0 | Brush 120, 20, 120 | 1 | Week 3 session 13. Set Brush Settings to these sizes instead of scaling. Blocks players and not light |

**Studio/Closet**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Closet_Wall_Side` | Quick Add → Shapes → Cube | 265, 95, 130 | 0, 0, 0 | 0.7, 0.1, 2.6 | 1 | The closet's side wall. Inside the closet is 70 deep and 150 wide |
| `Closet_Wall_Front_A` | Quick Add → Shapes → Cube | 225, 115, 130 | 0, 0, 0 | 0.1, 0.5, 2.6 | 1 | The clock hangs on this piece |
| `Closet_Wall_Front_B` | Quick Add → Shapes → Cube | 225, 240, 130 | 0, 0, 0 | 0.1, 0.2, 2.6 | 1 | The closet door's hinge side |
| `Closet_Header` | Quick Add → Shapes → Cube | 225, 185, 230 | 0, 0, 0 | 0.1, 0.9, 0.6 | 1 | Over the 90 cm opening. The opening is 200 tall |
| `Closet_Door` | `SM_FrontDoor` | 218, 230, 2 | 0, 0, -160 | 0.9, 0.8, 0.91 | 1 | The front door's model at closet size: the pivot is the hinge. Yaw -90 is shut and -180 is wide open. -160 is ajar for the first view. Leaves a 2 cm gap underneath for the lamp's glow |
| `StarterKit_Box` | `SM_StarterKitBox` | 265, 225, 0 | 0, 0, 90 | 1, 1, 1 | 1 | The box Plumber left. Under the closet shelf and in view from Player 1's start |
| `Closet_Shelf` | Quick Add → Shapes → Cube | 265, 225, 78.5 | 0, 0, 0 | 0.7, 0.5, 0.03 | 1 | Beside the pot. Holds the soil and the seeds |
| `SoilBag` | `SM_SoilBag_50L` | 265, 225, 80 | 0, 0, 90 | 1, 1, 1 | 1 | The 50 L bag of potting mix on the shelf |
| `SeedPacket` | `SM_SeedPacket` | 250, 218, 102 | 0, 0, 90 | 1, 1, 1 | 1 | On top of the soil bag |
| `StashJar` | `SM_StashJar` | 265, 225, 30 | 0, 0, 90 | 1, 1, 1 | 1 | The stash jar of Plumber's Choice, on top of StarterKit_Box |
| `StashJar_Fill` | `SM_StashJar_Fill` | 265, 225, 30 | 0, 0, 0 | 1, 1, 0.9 | 1 | The 8 g inside it. Same place as the jar. Scale Z 0 is empty and 1 is full |

**Studio/Props**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Mattress` | Quick Add → Shapes → Cube | -230, 150, 12.5 | 0, 0, 0 | 1.4, 2, 0.25 | 1 | On the floor. Sleep and save |
| `Table` | Quick Add → Shapes → Cube | 40, 40, 37.5 | 0, 0, 0 | 1.2, 0.7, 0.75 | 1 | Work from its window side and you face the front door |
| `Counter` | Quick Add → Shapes → Cube | 270, -160, 45 | 0, 0, 0 | 0.6, 1.8, 0.9 | 1 | Kitchenette. Top at 90 cm |
| `HotPlate` | Quick Add → Shapes → Cube | 270, -205, 94 | 0, 0, 0 | 0.3, 0.5, 0.08 | 1 | On the counter. THE HOT PLATE IS FINE |
| `Sink` | Quick Add → Shapes → Cube | 270, -110, 89 | 0, 0, 0 | 0.4, 0.45, 0.04 | 1 | Where the watering can is filled. The leaking pipe (#299) is under it in version 2 |
| `Tap` | `SM_Tap` | 294, -110, 90 | 0, 0, 90 | 1, 1, 1 | 1 | Behind the sink. The watering can fits under the spout |
| `WaterStream` | `SM_WaterStream` | 274, -110, 121 | 0, 0, 90 | 1, 1, 0.3 | 1 | A sample. The tap or the can shows it while water runs. Scale Z is its length in meters |
| `CerealBox` | Quick Add → Shapes → Cube | 282, -160, 105 | 0, 0, 0 | 0.07, 0.2, 0.3 | 2 | A hiding spot for small things in the thirty-second hide (mechanics page 4). Leave it out until version 2 |
| `Fridge` | Quick Add → Shapes → Cube | 267.5, -40, 85 | 0, 0, 0 | 0.65, 0.6, 1.7 | 1 | Gray box only. It opens in version 5 (#168) |
| `Note_Welcome` | `SM_Note_Welcome` | 235, -40, 140 | 0, 0, 90 | 1, 1, 1 | 1 | Pruitt's welcome note taped to the fridge, in Player 1's first view |
| `Shelf` | Quick Add → Shapes → Cube | -75, -237.5, 148.5 | 0, 0, 0 | 0.9, 0.25, 0.03 | 1 | The cash jar's shelf. Seen from the door by you and not by the visitor |
| `Radio` | Quick Add → Shapes → Cube | -42, -238, 157.5 | 0, 0, 0 | 0.22, 0.1, 0.15 | 5 | Marker only until #170 |
| `LightSwitch` | `SM_LightSwitch` | -137, -250, 120 | 0, 0, 0 | 1, 1, 1 | 1 | Works by hand in version 5 (#262) |
| `Outlet` | `SM_Outlet` | -20, 250, 30 | 0, 0, 180 | 1, 1, 1 | 1 | The lamp is plugged in here |
| `LampPlug` | `SM_LampPlug` | -20, 250, 30 | 0, 0, 180 | 1, 1, 1 | 1 | Same place as the outlet. Its cord drops to where Cord_Wall starts |
| `Cord_Wall` | Quick Add → Shapes → Cube | 95, 247, 0.5 | 0, 0, 0 | 2.3, 0.01, 0.01 | 1 | The lamp's cord along the window wall. Leads the eye to the closet |
| `Cord_Turn` | Quick Add → Shapes → Cube | 210, 222, 0.5 | 0, 0, 0 | 0.01, 0.5, 0.01 | 1 |  |
| `Cord_Closet` | Quick Add → Shapes → Cube | 240, 197, 0.5 | 0, 0, 0 | 0.6, 0.01, 0.01 | 1 | Runs under the closet door |
| `Floorboard` | Quick Add → Shapes → Cube | -230, 25, 1 | 0, 0, 0 | 0.6, 0.2, 0.02 | 2 | Marker. The loose floorboard (#116) |
| `Bulb` | `SM_CeilingBulb` | 0, 0, 260 | 0, 0, 0 | 1, 1, 1 | 1 | Hangs from the ceiling. Untick Cast Shadow in its Details |
| `FrontDoor` | `SM_FrontDoor` | -250, -252.5, 1.5 | 0, 0, 0 | 1, 1, 0.99 | 1 | Hinge on the west jamb. Yaw 0 is shut; positive Yaw swings it into the room. Lifted 1.5 cm for light and notes under the door |
| `DoorChain` | `SM_DoorChain` | -142, -250, 160 | 0, 0, 180 | 1, 1, 1 | 1 | The plate on the frame. Lies along the wall toward the door while the door is shut |
| `WallClock` | `SM_WallClock` | 220, 115, 190 | 0, 0, 90 | 1, 1, 1 | 1 | Faces the mattress. If it's buried in the wall use Yaw -90 for all three clock rows and tell Claude |
| `WallClock_HourHand` | `SM_WallClock_HourHand` | 220, 115, 190 | 0, 0, 90 | 1, 1, 1 | 1 | Same place and turn as the clock |
| `WallClock_MinuteHand` | `SM_WallClock_MinuteHand` | 220, 115, 190 | 0, 0, 90 | 1, 1, 1 | 1 | Same place and turn as the clock |
| `Pot` | `SM_Pot_Fabric11L` | 265, 175, 0 | 0, 0, 0 | 1, 1, 1 | 1 | The closet's one plant spot. It starts as SM_Pot_Fabric11L_Empty and swaps to this mesh when the soil goes in |
| `Puddle` | `SM_Puddle` | 265, 175, 0 | 0, 0, 0 | 1, 1, 1 | 1 | A sample. It shows when water drains out of the pot |
| `Plant` | `SM_Plant_Seedling` | 265, 175, 19 | 0, 0, 0 | 1, 1, 1 | 1 | On the soil. Swap in _Vegetative _Flowering and _Ripe at the same spot |
| `LampHanger` | `SM_LampHanger` | 265, 175, 260 | 0, 0, 0 | 1, 1, 1.61 | 1 | From the closet ceiling. Scale Z sets the lamp height: see the lamp table |
| `GrowLamp` | `SM_GrowLamp_GC75` | 265, 175, 99 | 0, 0, 0 | 1, 1, 1 | 1 | Hangs from the cord's end: Z = 260 - 100 x the cord's Scale Z |
| `WateringCan` | `SM_WateringCan_4L` | 88, 40, 75 | 0, 0, 0 | 1, 1, 1 | 1 | On the table's closet end with the spout toward the closet |
| `TrimTray` | `SM_TrimTray` | 10, 45, 75 | 0, 0, 0 | 1, 1, 1 | 1 |  |
| `TrimScissors` | `SM_TrimScissors` | 10, 68, 75 | 0, 0, 0 | 1, 1, 1 | 1 |  |
| `Bud` | `SM_Bud` | 5, 45, 75.4 | 0, 0, 0 | 1, 1, 1 | 1 | In the tray. A sample for checking size |
| `TrimPile` | `SM_TrimPile` | 19, 45, 75.4 | 0, 0, 0 | 1, 1, 1 | 1 | In the tray. A sample: it grows as you trim |
| `Scale` | `SM_Scale_Pocket` | 50, 55, 75 | 0, 0, 0 | 1, 1, 1 | 1 |  |
| `Baggie_Empty` | `SM_Baggie_Empty` | 70, 62, 75 | 0, 0, 0 | 1, 1, 1 | 1 |  |
| `Baggie_Filled` | `SM_Baggie_Filled` | 70, 47, 75 | 0, 0, 0 | 1, 1, 1 | 1 |  |
| `BaggieBox` | `SM_BaggieBox` | 88, 64, 75 | 0, 0, 0 | 1, 1, 1 | 1 | The starter pack of 100 baggies |
| `Phone` | `SM_Phone` | 45, 22, 75 | 0, 0, 0 | 1, 1, 1 | 1 | In view from Player 1's start |
| `Cash_Bill` | `SM_Cash_Bill` | -95, -238, 150 | 0, 0, 0 | 1, 1, 1 | 1 | A sample for checking size |
| `Cash_Fold` | `SM_Cash_Fold` | -80, -238, 150 | 0, 0, 0 | 1, 1, 1 | 1 | A sample. In play it comes through the chain gap |
| `CashJar` | `SM_CashJar` | -60, -238, 150 | 0, 0, 0 | 1, 1, 1 | 1 |  |
| `CashJar_Fill` | `SM_CashJar_Fill` | -60, -238, 150 | 0, 0, 0 | 1, 1, 0.5 | 1 | Scale Z 0 is empty and 1 is full. 0.5 to check it |

**Studio/Lights**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Sun` | The level's own Directional Light | 0, 0, 500 | 0, -35, -90 | — | 1 | The Basic level's own sun. Only its rotation matters. For night set Pitch (Y) to 10 |
| `Bulb_Light` | Quick Add → Lights → Point Light | 0, 0, 239 | 0, 0, 0 | — | 1 | Use Temperature 2700. Intensity Units Lumens and Intensity 800. Attenuation Radius 1000. Source Radius 3. In Unreal: PC Temperature 3200. PC Lumens 120 |
| `Window_Light` | Quick Add → Lights → Rect Light | -100, 246, 150 | 0, 0, -90 | Source 110 × 110 | 1 | The daylight the gray box is missing. Movable. Use Temperature 7390. Lumens 1460 at noon. Attenuation Radius 900. Barn Door Length 0. Day and night drive it. In Unreal the sky drives it (DT_DayLight) and it starts at night: PC Temperature 12000. PC Lumens 45 |
| `Closet_GrowLight` | Quick Add → Lights → Rect Light | 265, 175, 92 | 0, -90, 0 | Source 29 × 19 | 1 | Attach it to GrowLamp. Use Temperature 4500. Lumens 40. Attenuation Radius 400. Barn Door Angle 60 and Length 15. In Unreal: PC Temperature 3600. PC Lumens 75. PC Barn Door Angle 75 |
| `DoorGap_Light` | Quick Add → Lights → Rect Light | -205, -249, 1 | 0, -8, 90 | Source 88 × 1 | 1 | The hallway light under the door as one thin cold line. Temperature 10000. Lumens 2. Attenuation Radius 70. Barn Door Length 0 |
| `Exposure` | Quick Add → Visual Effects → Post Process Volume | 0, 0, 130 | 0, 0, 0 | — | 1 | Infinite Extent ticked. Min and Max EV100 both 3 |

**Studio/Starts**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `PlayerStart_P1` | Quick Add → Basic → Player Start | -120, 130, 100 | 0, 0, 5 | — | 1 | Player Start Tag: Host. Press End to drop it to the floor. Faces the closet |
| `PlayerStart_P2` | Quick Add → Basic → Player Start | -80, -150, 100 | 0, 0, 70 | — | 1 | Player Start Tag: Guest. Inside the front door; sees Player 1 and the closet |

**Hallway/Shell**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Hall_Floor` | Quick Add → Shapes → Cube | -90, -370, -10 | 0, 0, 0 | 12.6, 2, 0.2 | 1 | The hallway is 180 wide inside and 12.2 m long |
| `Hall_Ceiling` | Quick Add → Shapes → Cube | -90, -370, 270 | 0, 0, 0 | 12.6, 2, 0.2 | 1 |  |
| `Hall_Wall_North_West` | Quick Add → Shapes → Cube | -520, -260, 130 | 0, 0, 0 | 4, 0.2, 2.6 | 1 |  |
| `Hall_Wall_North_East` | Quick Add → Shapes → Cube | 430, -260, 130 | 0, 0, 0 | 2.2, 0.2, 2.6 | 1 |  |
| `Hall_Wall_South` | Quick Add → Shapes → Cube | -90, -460, 130 | 0, 0, 0 | 12.6, 0.2, 2.6 | 1 |  |
| `Hall_Wall_West` | Quick Add → Shapes → Cube | -710, -360, 130 | 0, 0, 0 | 0.2, 1.8, 2.6 | 1 | The stairs end |
| `Hall_Wall_East` | Quick Add → Shapes → Cube | 530, -360, 130 | 0, 0, 0 | 0.2, 1.8, 2.6 | 1 |  |

**Hallway/Trim**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Hall_Tube_A_Case` | `SM_HallTube` | -200, -360, 260 | 0, 0, 90 | 1, 1, 1 | 1 | The light fitting over Hall_Tube_A. Across the hallway on the ceiling |
| `Hall_Tube_B_Case` | `SM_HallTube` | -600, -360, 260 | 0, 0, 90 | 1, 1, 1 | 1 | The light fitting over Hall_Tube_B |
| `Hall_Mat` | `SM_Doormat` | -200, -300.5, 0 | 0, 0, 0 | 1, 1, 1 | 1 | Your doormat. Visitors stand on its edge |
| `Hall_Rail` | Quick Add → Shapes → Cube | -90, -448.75, 100 | 0, 0, 0 | 12.2, 0.025, 0.09 | 1 | A wooden rail along the far wall. It shows behind a visitor. Doors placed later cover it |
| `Hall_Skirting` | Quick Add → Shapes → Cube | -90, -449.25, 6 | 0, 0, 0 | 12.2, 0.015, 0.12 | 1 | The board along the bottom of the same wall. Doors placed later cover it |
| `Casing_Stairs` | `SM_DoorCasing` | -697.5, -410, 0 | 0, 0, 90 | 1, 1, 1 | 1 | The frame. Same place and turn as Door_Stairs |
| `Casing_4A` | `SM_DoorCasing` | 0, -447.5, 0 | 0, 0, 180 | 1, 1, 1 | 2 | The frame. Same place and turn as Door_4A |
| `Number_4A` | `SM_DoorNumber` | 0, -447.5, 0 | 0, 0, 180 | 1, 1, 1 | 2 | Her number and her peephole. Same place and turn as Door_4A |
| `Casing_4D` | `SM_DoorCasing` | 400, -447.5, 0 | 0, 0, 180 | 1, 1, 1 | 2 | Same place and turn as Door_4D |
| `Number_4D` | `SM_DoorNumber` | 400, -447.5, 0 | 0, 0, 180 | 1, 1, 1 | 2 | Same place and turn as Door_4D |

**Hallway/Doors**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Door_Stairs` | `SM_FrontDoor` | -697.5, -410, 0 | 0, 0, 90 | 1, 1, 1 | 1 | Visitors come and go beside it. Doesn't open. The chain gap shows its hinge half and the peephole only its edge |
| `Door_4A` | `SM_FrontDoor` | 0, -447.5, 0 | 0, 0, 180 | 1, 1, 1 | 2 | Doreen's door across the hall. Only the peephole shows it. Her peephole sees yours |
| `Door_4C` | `SM_FrontDoor` | 400, -272.5, 0 | 0, 0, 0 | 1, 1, 1 | 2 | On your own side of the hallway so nothing in the room ever shows it. Leave it out until you can walk out there in stage 2 |
| `Door_4D` | `SM_FrontDoor` | 400, -447.5, 0 | 0, 0, 180 | 1, 1, 1 | 2 | Only the peephole shows it |

**Hallway/Lights**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Hall_Tube_A` | Quick Add → Lights → Rect Light | -200, -360, 255 | 0, -90, 0 | Source 120 × 8 | 1 | Outside your door. Use Temperature 4100. Lumens 400. Attenuation Radius 600. Flickers from version 2 |
| `Hall_Tube_B` | Quick Add → Lights → Rect Light | -600, -360, 255 | 0, -90, 0 | Source 120 × 8 | 1 | By the stairs. Same settings |
| `Hall_Tube_C` | Quick Add → Lights → Rect Light | 350, -360, 255 | 0, -90, 0 | Source 120 × 8 | 2 | Far end. Same settings. Only the peephole shows its light |

**Hallway/Spots**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Spot_Visitor` | Place Actors panel, search Target Point | -205, -330, 0 | 0, 0, 90 | — | 1 | Where a visitor stands to knock and to trade through the chain |
| `Spot_VisitorArrive` | Place Actors panel, search Target Point | -650, -315, 0 | 0, 0, 0 | — | 1 | Visitors appear and disappear here at the stairs end. Neither the chain gap nor the peephole can see this corner |
| `Spot_Handover` | Place Actors panel, search Target Point | -152, -246, 110 | 0, 0, 0 | — | 1 | The chain gap at hand height: bag out and cash in |
| `Spot_VisitorWait` | Place Actors panel, search Target Point | -330, -400, 0 | 0, 0, 30 | — | 1 | Where a second visitor waits while someone else is at the door. A third stands 60 cm further back, toward the stairs |
| `Spot_NeighborDoor` | Place Actors panel, search Target Point | -50, -425, 0 | 0, 0, 90 | — | 2 | Doreen's doorway: she stands here with the cat, for the paper, and to walk over to your door |
| `Spot_NoteDrop` | Place Actors panel, search Target Point | -200, -235, 0 | 0, 0, 0 | — | 2 | Notes slid under the door land here |

**Studio/Spots**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Spot_InsideDoor` | Place Actors panel, search Target Point | -180, -190, 0 | 0, 0, 90 | — | 2 | Where someone you let in stops first: the inspector looks at the smoke alarm from here |
| `Spot_InsideSink` | Place Actors panel, search Target Point | 200, -110, 0 | 0, 0, 0 | — | 2 | Where the inspector and Sal check under the sink |
| `Spot_InsideCloset` | Place Actors panel, search Target Point | 170, 150, 0 | 0, 0, 0 | — | 2 | Where the inspector stands to look at the closet |

**Street/Optional**

| Name | Make it with | Location (X, Y, Z) | Rotation (X, Y, Z) | Scale (X, Y, Z) | v | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `Street_Ground` | Quick Add → Shapes → Cube | 0, 1145, -1010 | 0, 0, 0 | 60, 17.5, 0.2 | 1 | Optional in version one. The street 10 m below the window |
| `Building_Across` | Quick Add → Shapes → Cube | 0, 2770, -450 | 0, 0, 0 | 60, 15, 11 | 1 | Optional in version one. 11 m tall across the street, with its roof about level with your window sill |
<!-- END GENERATED: placement -->

## The lamp's height

The grow lamp hangs from the closet ceiling on `LampHanger`, a 100 cm cord model whose pivot is at its top. Scaling the cord on Z lowers the lamp: the lamp's Z is always 260 minus 100 × the cord's Scale Z. In the game the lamp chain does this (feature 7), with its heights in a data table; in the gray box you set it by hand to see each stage.

Heights are measured from the soil's top (Z 19) to the lamp's pivot, its top where it hangs, which is how [build week 9](../guides/build-weeks/weeks-05-09.md#week-9-the-lamp-and-its-height)'s `BP_GrowLamp` tells the plant model. The lamp's lit face is 6.5 cm below that.

The [first ten minutes](../demo/first-ten-minutes.md) start the lamp 80 cm above the soil, the height that grows the best harvest for a player who never touches it, and need the chain to travel at least 25 to 110 cm. The best height for each stage hangs the lamp `BestDistanceCm` (40 cm) above the plant's top, and it burns closer than `BurnDistanceCm` (25 cm), both from `DT_Equipment`. Made by the script:

<!-- BEGIN GENERATED: lamp -->
| Stage | Plant height | Plant top (Z) | `LampHanger` Scale Z | `GrowLamp` Z | Burns below Scale Z |
| --- | --- | --- | --- | --- | --- |
| Seedling | 7 | 26 | 1.94 | 66 | 2.09 and up |
| Vegetative | 33 | 52 | 1.68 | 92 | 1.83 and up |
| Flowering | 51 | 70 | 1.50 | 110 | 1.65 and up |
| Ripe | 60 | 79 | 1.41 | 119 | 1.56 and up |

- **Where it starts:** 80 cm above the soil, the height the first ten minutes asks for. The placement table hangs it there: `LampHanger` Scale Z **1.61** and `GrowLamp` Z **99**.
- **How far the chain travels:** 25 to 140 cm above the soil, build week 9's lowest and highest notch, which is Scale Z 2.16 (lowest) to 1.01 (highest). Both ends fit in the closet, and it covers the 25 to 110 cm the first ten minutes needs.
<!-- END GENERATED: lamp -->

## The window at night

![Side view from the window down to the street and across to the building opposite](studio-window-section.svg)

Apartment 4B's floor is 10 m above the street: three floors and a raised ground floor. Across the street, 17.5 m away, is a lower building, 11 m tall, whose roof is about level with your window sill, so above it is sky. Standing at the window, how much of the street you see depends on how close you stand. Made by the script, for a standing player's eye at 165 cm:

<!-- BEGIN GENERATED: window -->
| Standing | Looking down to | Nearest street you see | Car roofs from | Up to, on the building across |
| --- | --- | --- | --- | --- |
| 35 cm back | 54° down | near traffic lane, 8.0 m out | 6.9 m out | 39° up, 26 m above the street |
| 60 cm back | 43° down | far traffic lane, 11.6 m out | 10.0 m out | 29° up, 22 m above the street |
| 100 cm back | 32° down | far sidewalk and bus stop, 17.4 m out | 15.0 m out | 21° up, 19 m above the street |
<!-- END GENERATED: window -->

**You never see the near sidewalk or your own building's entrance,** however close you stand: the wall below the window hides them. That's deliberate. It's the demo script's rule, "window first, then peephole": the window shows what's on the street, such as a car parked across the road, but not who's at your building's door. For that you go to the peephole.

**What the window shows, by version:**

| Version | At night you see | Build |
| --- | --- | --- |
| **1** | Dark sky over a dark block. Feature 3 turns the window from day to night. | Nothing beyond the room: the Basic level's own sky and sun do it. If you want the street to have a shape at dusk, add the two optional cubes in `Street/Optional` (the street and the building across) and move the Basic level's own floor down to Z -1010 or delete it. |
| **2** | Streetlights, the far sidewalk with its bus stop (#217), and now and then a patrol car rolling past slowly or parked across the road (#257). From 35 cm back you see the traffic lanes; from a step back, the bus stop. | The street gets lamps and a car that drives a loop. |
| **5** | Rain on the glass and sirens in the distance (#264); the blinds (#263) let you look without being seen. | Weather and the blinds. |

## Sight lines

![What a visitor sees through the chain gap and through the open door, and what the peephole sees](studio-sightlines.svg)

The [mechanics page on the thirty-second hide](../mechanics/04-thirty-seconds-and-a-search.md) has a version 2 visit at the door count anything in the line of sight from the doorway. This section is the measurement that check should agree with. In the game the server works it out from the room itself, never from a player's camera, as the [multiplayer plan](../multiplayer.md) says.

<!-- BEGIN GENERATED: facts -->
- The chain stops the front door at **Yaw 8.4**, leaving a **9.6 cm** gap at the latch side.
- The visitor's view through that gap fans out across the room toward the closet; 1781 of the room's 3000 10 cm squares are visible at table height.
- With the door wide open, 2274 squares are visible. The rest is the blind pocket behind the open door, the strip along the door's own wall and the inside of a shut closet.
- The peephole sees 1261 of the hallway's 10 cm squares, including Doreen's door. Your door sits 14 cm deep in the wall, so the two far ends are cut off.
- At Pitch -35 the sun lands on the floor at X -160 to -40, Y -30 to 121, between the mattress and the table.
- The whole day's walking is 25.9 m: 4 s at Unreal's default walk speed (600 cm/s) and 7 s at 350 cm/s.
<!-- END GENERATED: facts -->

**What a visitor can see from the hallway,** in the two ways a door can be open. "Through the chain gap" is a visitor with their face at the gap. "Door wide open" is a visitor standing in the hallway just outside, not stepping in. "Partly" means some of the points checked on that thing are in view. Made by the script:

<!-- BEGIN GENERATED: sight -->
| What | Through the chain gap | Door wide open |
| --- | --- | --- |
| Inside the open closet: plant and lamp | partly (4 of 12 points) | partly (3 of 12 points) |
| Closet door and the floor in front of it (lamp glow) | partly (1 of 4 points) | partly (1 of 4 points) |
| Table top: buds, scale, bags | partly (10 of 12 points) | partly (10 of 12 points) |
| Cash jar on the shelf | no | no |
| Mattress | no | yes |
| Loose floorboard | no | yes |
| Counter and sink | partly (1 of 2 points) | no |
| Fridge | yes | yes |
| Window | no | yes |
<!-- END GENERATED: sight -->

What this means for play:

- **The table and the open closet are in the visitor's view through the chain.** Bags left on the table and a lit closet left open are what a visitor can see in version 2, which gives the thirty seconds before you open the door a job: clear the table, shut the closet. In version one nobody checks.
- **The cash jar, the mattress and the floorboard are out of view through the chain,** and the jar stays hidden even with the door wide open, because it's on the door's own wall. The player standing at the door sees the jar 1.3 m away, so the [first ten minutes](../demo/first-ten-minutes.md)' "jar next to the door" works for the player and never for the visitor.
- **The peephole** is at 160 cm in the middle of the door, for version 2. It sees the far wall from 4D to the stairs, with Doreen's door, so the player can see who's knocking and whether anyone is with them. Your door sits 14 cm deep in the wall, which hides both ends of the hallway.
- **The spawn view.** Player 1 wakes facing the closet. The things the first ten minutes need in the first frame, measured from the `Host` start (made by the script; "across" is left and right of the middle of the screen, and the default camera shows about 45 degrees each side and 29 up and down):

<!-- BEGIN GENERATED: spawn -->
| Thing | Across | Up or down | Distance |
| --- | --- | --- | --- |
| Closet: pot through the open door | +2° | -18° | 4.1 m |
| Closet: starter kit box | +9° | -19° | 4.2 m |
| Table | -34° | -26° | 2.0 m |
| Phone | -38° | -24° | 2.2 m |
| Wall clock | -8° | +4° | 3.4 m |
| Welcome note on the fridge | -31° | -4° | 3.9 m |
<!-- END GENERATED: spawn -->

Player 2's start, by the door, faces up the room: player 1 is in view, and so is the closet's lit doorway.

**What you can see of the hallway from inside.** "Through the chain gap" is a player standing anywhere in the room and looking out. "Partly" means some of it is always hidden, wherever they stand. Made by the script:

<!-- BEGIN GENERATED: hall -->
| What | Through the chain gap (version 1) | Through the peephole (version 2) |
| --- | --- | --- |
| A visitor at your door | yes | yes |
| Someone waiting their turn | yes | yes |
| Someone arriving at the stairs end | no | no |
| The light fitting outside your door | partly | yes |
| The light fitting by the stairs | partly | partly |
| Your doormat | yes | partly |
| The rail and the board on the far wall | partly | partly |
| Doreen's door, 4A | no | yes |
| 4D | no | yes |
| 4C | no | no |
| The stair door | partly | only an edge |
<!-- END GENERATED: hall -->

![The whole screen at the chain: the front door and the wall, a gap between them with a strip of a visitor in it](hallway-chain-gap.png)

*The whole screen with the door on its chain, at the usual 90 degree view. The gap is a thin strip of it, so a visitor is mostly their voice, and stepping left or right shows a different slice of them.*

| The peephole, version 2: nobody there | Lenny at the door, Kai waiting behind |
| --- | --- |
| ![The empty hallway, bent as a door viewer bends it, with 4A to the right](hallway-peephole-empty.png) | ![The same view with one visitor on the doormat and another farther back to the left](hallway-peephole.png) |

## Hiding spots for later versions

Version 2's thirty-second hide (#273) and the stage 2 search need places in the room to put things. They are planned here so nothing has to move later. Capacities and search order belong to the mechanics page and its `DT_HidingSpots` table, which the heat work owns; this table only says where each spot is and what can be seen from the door.

| Spot | Where (X, Y, Z) | Holds | Seen from the door? | Version |
| --- | --- | --- | --- | --- |
| Under the mattress | -230, 150, 0 | 10 L | Through the chain, no. With the door wide open the mattress is in view, but not what's under it | 2 |
| The closet shelf | 265, 225, 80 | 20 L | Only while the closet door is open | 2 |
| The cereal box on the counter | 282, -160, 90 | 1 L | The counter is partly in view through the chain; the box doesn't stand out | 2 |
| The loose floorboard (#116) | -230, 25, 0 | 4 L | No | 2 |
| The corner behind the open door | -300 to -250, -250 to -150 | Not a container | No: an open door hides it | 2 |

The mattress, the cereal box, the floorboard and everything else that arrives after version one have models and exact places in [Later props in the studio](later-props.md).

The closet itself is the one spot that can't be emptied in thirty seconds: the plant stays, and a shut closet only hides it from a look through the door, never from a search.

## Lighting plan

Session 14 of week 3 builds these. They are placeholders for the feel, not final lighting. [Lighting the studio, hour by hour](room-lighting.md) sets each one click by click, says what it should look like when it's right, and moves the sun through the day. The numbers were worked out by `Tools/preview-lighting.py`, not tried in Unreal.

| Light | What it is | Settings | When it's on |
| --- | --- | --- | --- |
| `Sun` | The Basic level's Directional Light | Rotation 0, -35, -90 by day: it comes in through the window and lands on the floor between the mattress and the table. For night, Rotation 0, 10, -90 points it up from below the horizon | Feature 3 moves it: up at 6 a.m. and down at 8 p.m., two hours that [build week 4](../guides/build-weeks/weeks-01-04.md) adds to the game rules. Night's rules, such as late visitors, start later, at 10 p.m. (`NightStartHour`) |
| `Bulb_Light` | A bare bulb in the middle of the ceiling | Point Light, Use Temperature on, Temperature 2700, Intensity 800 lumens, Attenuation Radius 1000, Source Radius 3 | Always, in version one. The switch by the door turns it off in version 5 |
| `Window_Light` | Soft daylight, for all the light that bounces in from the sky and street | Rect Light just inside the window, facing into the room, Source 110 × 110, Temperature 7390, 1460 lumens at noon, Attenuation Radius 900, Barn Door Length 0 | By day. It fades out by sunset, and [day and night](room-lighting.md#part-5-make-the-day-move) drives it |
| `Closet_GrowLight` | The starter lamp's panel | Rect Light pointing down, attached to `GrowLamp` so it moves with the chain. Source 29 × 19, Temperature 4500, 40 lumens ([why so few](room-lighting.md#the-closet-lamp-closet_growlight)), Attenuation Radius 400, Barn Door Angle 60, Barn Door Length 15 | Always: it's already on when the game starts, as the first ten minutes asks |
| `Hall_Tube_A`, `_B` (and `_C` from version 2) | Ceiling tubes in the hallway | Rect Lights pointing down, Source 120 × 8, Temperature 4100, 400 lumens, Attenuation Radius 600 | Always |
| `Exposure` | A Post Process Volume, Infinite Extent (Unbound) ticked | Fixed exposure, as in [session 4](../guides/first-month/week-1.md#session-4-light-a-dark-room): Exposure Compensation 0, Min EV100 and Max EV100 both 3 | Always |

**Light that leaks.** Three small gaps let light through on purpose. They're there for later versions, and if Lumen doesn't show them in the gray box, don't fix it now.

- The closet door is 2 cm short of the floor and the frame's top, so a shut closet still shows a thin line of grow-lamp light. That's the light leak the heat work cares about in version 2.
- The front door is 1.5 cm off the floor, so the hallway's cooler light shows under it at night, and in version 2 a visitor's shadow can cross it before the knock.
- The window has no glass or blinds, so day and night come straight in. The blinds come with version 5.

**Night check.** With the sun turned to night, the room should be dark but walkable, lit warm by the bulb and cool and bright from the closet. The lit closet should be the brightest thing in the player's first frame.

## Walking paths for a typical day

![The walking routes of a typical day and of the thirty-second hide](studio-paths.svg)

The script finds the shortest walk between the places a player uses, keeping 35 cm (the player's radius) from every wall and piece of furniture. A typical selling day in version one, made by the script:

<!-- BEGIN GENERATED: paths -->
| # | Leg | Walk | At 600 cm/s | At 350 cm/s |
| --- | --- | --- | --- | --- |
| 1 | Wake up and check the plant | 3.1 m | 0.5 s | 0.9 s |
| 2 | Fetch the watering can | 1.6 m | 0.3 s | 0.5 s |
| 3 | Fill it at the sink | 3.2 m | 0.5 s | 0.9 s |
| 4 | Water the plant | 3.0 m | 0.5 s | 0.8 s |
| 5 | Can back, read the order on the phone | 1.6 m | 0.3 s | 0.5 s |
| 6 | Cut the ripe plant | 1.6 m | 0.3 s | 0.5 s |
| 7 | Trim, weigh and bag it at the table | 1.6 m | 0.3 s | 0.5 s |
| 8 | A knock: look out of the window first | 1.7 m | 0.3 s | 0.5 s |
| 9 | Peephole, then sell through the chain | 4.1 m | 0.7 s | 1.2 s |
| 10 | Count the jar | 1.1 m | 0.2 s | 0.3 s |
| 11 | Sleep | 3.4 m | 0.6 s | 1.0 s |
| | **The whole day** | **25.9 m** | **4 s** | **7 s** |
<!-- END GENERATED: paths -->

**The thirty-second hide** (version 2): a knock, then from the door to the table for the bags, the floorboard, the closet to switch the lamp off and shut it, and back to the door. Made by the script:

<!-- BEGIN GENERATED: hide -->
| Leg | Walk | At 350 cm/s |
| --- | --- | --- |
| Grab the bags off the table | 4.2 m | 1.2 s |
| Into the floorboard | 3.1 m | 0.9 s |
| Lamp off, closet shut | 4.7 m | 1.3 s |
| Back to the door | 5.7 m | 1.6 s |
| **All four** | **17.7 m** | **5.1 s** |
<!-- END GENERATED: hide -->

At either speed the walking is a few seconds of the thirty. Picking things up and putting them away is where the time goes (2 to 3 seconds an item and 7 for the floorboard, on the mechanics page), which is what the hide is meant to be about.

## Decisions for the director

These are yours. The layout works either way; the script will tell you if a change breaks a check.

1. **Walking speed indoors.** Unreal's default walk speed (600 cm/s) crosses the whole room in a second, which feels like running in a room this size. 350 cm/s is a calm walk. Try both in session 15 (the character's **Max Walk Speed**) and keep what feels right. Either way the number goes in a data table, not the Blueprint.
2. **The chain's gap.** A 20 cm chain gives a 9.6 cm gap: a bag and a hand fit through, and a visitor sees a fan of the room toward the table and the closet. A shorter chain shows less of the room. Change `CHAIN_LENGTH` in the script if the chain model changes.
3. **Which side the front door hinges.** Hinged on the west, the gap opens toward the middle of the room and away from the cash jar. Hinged on the east, the gap's view would fan toward the bed corner instead, and the jar would be on the hinge side. Keep it west unless you want a different hide; the script can measure the other way if you want to compare.
4. **The street below in version one.** Two optional cubes give the window a street and a building across at dusk. Skip them if the sky alone is enough until version 2.

## Where the numbers come from

- The room's sizes and the shell's numbers: [week 3](../guides/first-month/week-3.md) of the first month, unchanged.
- The models' sizes and pivots: [`Tools/make-graybox-meshes.py`](../../Tools/make-graybox-meshes.py) and [SourceArt/README.md](../../SourceArt/README.md).
- The lamp's distances: `DT_Equipment`, row `Lamp_GC75`. The plant heights: the four stage models. The lamp's starting height and travel: [the first ten minutes](../demo/first-ten-minutes.md#measured-what-first-timer-habits-do-to-the-first-harvest), measured with the plant model.
- The player's size: the character from session 15 (35 cm radius, 176 cm tall, eyes at 165 cm), Unreal's Character Movement defaults (600 cm/s walk, 45 cm step) and its default 90 degree field of view.
- Day and night hours: `DT_GameRules`, row `VersionOne`.
- The story's places (4B, Doreen in 4A, the leak under the sink, notes under the door, window first then peephole): the [demo story](../story/demo-story.md) and [script](../story/demo-script.md).
- The hiding spots and the door check: the [thirty-second hide](../mechanics/04-thirty-seconds-and-a-search.md). Everything here stays at the level of a game's rules, as the [content rules](../content-rules.md) ask.
