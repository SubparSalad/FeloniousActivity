# Lighting the studio, hour by hour

This page lights the one-room demo's gray box: a warm bulb, a bright closet, cool tubes in the hallway, and a window that goes from morning to noon to an orange evening to dark. Every setting is a number you type, and each one says what it should look like when it's right.

**You need:** the room from [session 13](../guides/first-month/week-3.md#session-13-door-window-closet-and-furniture) and its lights from [session 14](../guides/first-month/week-3.md#session-14-light-the-studio). Part 5 also needs the clock from [build week 4](../guides/build-weeks/weeks-01-04.md#part-3-day-and-night-through-the-window). **Time:** about two hours for Parts 1 to 4, one more for Part 5.

**The PC game no longer needs this page to be lit.** Its room is built by script and its lights follow the sky ([DT_DayLight.csv](../../Data/World/DayLight/DT_DayLight.csv)), using the numbers marked "PC" in the [layout](studio-layout.csv). This page is still the plan for lighting a room by hand.

**Nobody has tried this in Unreal yet.** The brightness was worked out by a small program, `Tools/preview-lighting.py`, which follows light around the room from the real floor plan. [What hasn't been tested](#what-hasnt-been-tested) says what that leaves open. When Unreal and this page disagree, believe your eyes, and tell Claude.

The glow on the lamp, dust and water are on their own page: [Effects for the studio](room-effects.md).

- [What you're aiming for](#what-youre-aiming-for)
- [Part 1: Fix how bright the camera is](#part-1-fix-how-bright-the-camera-is)
- [Part 2: Paint the gray boxes](#part-2-paint-the-gray-boxes)
- [Part 3: The lamps](#part-3-the-lamps)
- [Part 4: The sun and the window](#part-4-the-sun-and-the-window)
- [Part 5: Make the day move](#part-5-make-the-day-move)
- [Part 6: Walk through a day](#part-6-walk-through-a-day)
- [The plant under the lamp](#the-plant-under-the-lamp)
- [When it looks wrong](#when-it-looks-wrong)
- [What it costs](#what-it-costs)
- [Try your own numbers](#try-your-own-numbers)
- [What hasn't been tested](#what-hasnt-been-tested)

## What you're aiming for

| 7 a.m., waking up | 1 p.m. |
| --- | --- |
| ![The room at 7 in the morning, seen from the bed: warm walls and a bright band low in the closet](room-lighting-morning.png) | ![The room at 1 in the afternoon: pale walls and an even light](room-lighting-midday.png) |
| **6:30 p.m.** | **9 p.m.** |
| ![The room at half past six: a yellow patch of sun on the floor beside the table](room-lighting-evening.png) | ![The room at 9 in the evening: dark orange walls and a white band low in the dark closet](room-lighting-night.png) |

The program drew these from where player 1 wakes up. **They aren't Unreal.** Everything is a plain box (the green one on the table is the watering can), nothing shines, and the speckles are the program's own. Use them to compare one hour with another, not as pictures to match.

Four things matter, in this order:

1. **The lit closet draws your eye when you wake up,** so a new player walks to the plant ([why](../demo/first-ten-minutes.md)).
2. **You can read the plant by its color.** Green is healthy, yellow and hanging is sick, brown curled tips are burnt.
3. **You can tell the time from the window** without looking at the clock.
4. **Night is dark, but you never bump into things.**

## Part 1: Fix how bright the camera is

Unreal's camera adjusts itself like your eyes do, so a lamp you make brighter can look the same a second later. Fix the camera first, or no other number on this page means anything.

1. Open your project with `bash Tools/open-editor.sh` and open `L_Studio`.
2. In the **Outliner** (the list at the top right), type `exposure` in the search box and click `Exposure`.
   - **It isn't there?** Click **Quick Add** (the cube with a plus, at the top left) → **Visual Effects** → **Post Process Volume**. Press **F2** and name it `Exposure`.
3. In **Details**, type `unbound` in the search box and tick **Infinite Extent (Unbound)**. Now it works everywhere, not only inside its box.
4. Clear the search box and type `exposure`. Each setting has a small tick box on its left. **A setting only works when that box is ticked.** Tick and set these:

   | Setting | Value | Why |
   | --- | --- | --- |
   | **Exposure Compensation** | `0` | It can start at another number, which would make everything on this page too bright or too dark |
   | **Min EV100** | `3` | EV100 is a photographer's scale for brightness. **One more makes the picture half as bright** |
   | **Max EV100** | `3` | The same as Min, so the camera stops adjusting |

5. **Make the editor use the same camera as the game.** Look for **Exposure → Game Settings** and tick it. Epic's pages for 5.9 disagree about where it is, so check both places at the top of the viewport: the view mode menu, which usually says **Lit**, and the **Camera Options** menu, with a camera on it. Don't skip this: without it, every light can look wrong in the editor. Can't find it in either? Judge brightness only while playing, and tell Claude.
6. Press **Ctrl+S**.

**When it's right:** fly from the closet to a dark corner and back. The picture doesn't brighten or darken by itself.

## Part 2: Paint the gray boxes

How bright a wall looks depends on its paint as much as on the lamp. These are still gray boxes, only in five plain colors, so the lights have something honest to land on.

### Make one material

1. Press **Ctrl+Space** to open the Content Drawer. Go to `FeloniousActivity/Environment/Studio`.
2. Right-click an empty spot → **Material**. Name it `M_Graybox` and double-click it.
3. In the graph, hold **V** and click an empty spot to the left. A **Vector Parameter** appears. Name it `Color`.
4. Drag from its top white pin to **Base Color** on the big node.
5. Hold **S** and click below it for a **Scalar Parameter**. Name it `Roughness`. In **Details**, set **Default Value** to `0.9`. Drag from its pin to **Roughness**.
6. Click **Apply**, then **Save**, and close the window.

### Make five colors from it

1. Right-click `M_Graybox` → **Create Material Instance**. Name it `MI_Graybox_Wall` and double-click it.
2. In **Details**, tick **Color** and click the color bar next to it.
3. In the color window, type the **R**, **G** and **B** numbers from the table. Use the R, G and B boxes, not the Hex box. Click **OK**, then **Save**.
4. Do the same for the other four.

| Name | R | G | B | What it looks like | Goes on |
| --- | --- | --- | --- | --- | --- |
| `MI_Graybox_Wall` | 0.50 | 0.46 | 0.40 | Old cream paint | Every wall, in the room, closet and hallway |
| `MI_Graybox_Ceiling` | 0.60 | 0.58 | 0.54 | Dull white | Ceilings |
| `MI_Graybox_Floor` | 0.22 | 0.15 | 0.10 | Worn brown boards | Floors |
| `MI_Graybox_Furniture` | 0.35 | 0.33 | 0.30 | Gray-brown | The table, counter and shelves, and the hallway's rail and skirting board |
| `MI_Graybox_Pale` | 0.60 | 0.59 | 0.55 | Off-white | The doors, fridge and mattress |

### Put them on

1. Type `wall_` in the Outliner's search box. Click the first wall, hold **Shift** and click the last, so all of them are selected. `Closet_Header`, the piece over the closet's opening, needs the same paint and has to be found by its own name.
2. In **Details**, find **Materials**. Drag `MI_Graybox_Wall` from the Content Drawer onto **Element 0**.
3. Do the same with `ceiling`, `floor` and the furniture. Clear the search box when you're done.

**When it's right:** the walls look like cream paint in need of a wash, the ceiling is slightly lighter, and the floor is clearly darker than both.

## Part 3: The lamps

For each light: click it in the Outliner, then type the numbers in **Details**. **Set Intensity Units before Intensity.** If you change the units afterwards, Unreal converts the number you typed.

If a light isn't in your level yet, its position is in the [placement table](studio-layout.md#placement-table).

### The bulb: `Bulb_Light`

| Setting | Value | What it does |
| --- | --- | --- |
| **Mobility** | Movable | Nothing about this room's light is baked in advance |
| **Intensity Units** | Lumens | The number on a real bulb's box |
| **Intensity** | `800` | An ordinary household bulb |
| **Use Temperature** | ticked | Color by warmth |
| **Temperature** | `2700` | Warm orange-white |
| **Attenuation Radius** | `1000` | How far the light reaches, in cm |
| **Source Radius** | `3` | The bulb's size, which softens its reflections |
| **Cast Shadows** | ticked | |

**When it's right:** the walls near the bulb are a warm orange, and the corners by the floor are dark brown but not black.

**Too orange for you?** That's taste, and yours decides. Try Temperature `3400` for a tamer yellow. Keep it well below the closet's 4500, because the closet stands out by being whiter as well as brighter.

### The closet lamp: `Closet_GrowLight`

| Setting | Value | What it does |
| --- | --- | --- |
| **Mobility** | Movable | It hangs on a chain you raise and lower |
| **Intensity Units** | Lumens | |
| **Intensity** | `40` | See below: this looks like a mistake and isn't |
| **Use Temperature** | ticked | |
| **Temperature** | `4500` | A plain white, clearly cooler than the bulb |
| **Attenuation Radius** | `400` | |
| **Source Width** | `29` | The lamp's lit panel |
| **Source Height** | `19` | |
| **Barn Door Angle** | `60` | Four flaps around the panel that trim light going nearly sideways, so the pool below has an edge |
| **Barn Door Length** | `15` | How far the flaps stick out |
| **Cast Shadows** | ticked | Leaf shadows on the soil |

**Why only 40 lumens?** This page's first version said 2500, close to a real lamp's. The light calculator put a number on it: about 1,500 lux on the soil, when the floor in the rest of the room gets about 20. A leaf under that is pure white, and a player can't read a white plant. Your eyes would adjust to it in a real closet, but this camera is fixed. At 40 the wall behind the pot is still the brightest wall in the room at night, and the leaves stay green.

**This only changes the picture.** How much light the plant grows on comes from `Lamp_GC75` in `DT_Equipment`, and no number here touches it.

**When it's right:** from the bed, the closet is a dark opening with a bright, whitish band low down, around the pot. Above the lamp the closet is darker than the room, because the lamp only shines down. A soft pool of light spills through the open door.

### The hallway tubes: `Hall_Tube_A` and `Hall_Tube_B`

Click the first, hold **Ctrl** and click the second, and type once for both. The third, `Hall_Tube_C`, comes with the peephole in version 2 and takes the same settings.

| Setting | Value |
| --- | --- |
| **Mobility** | Movable |
| **Intensity Units** | Lumens |
| **Intensity** | `400` |
| **Use Temperature** | ticked |
| **Temperature** | `4100` |
| **Attenuation Radius** | `600` |
| **Source Width** | `120` |
| **Source Height** | `8` |

The light comes from these two. Their fittings, `Hall_Tube_A_Case` and `Hall_Tube_B_Case`, are only models. [Room effects](room-effects.md#put-it-on) gives them a glowing material, so the tubes themselves look lit.

**When it's right:** the hallway looks a little colder and duller than your room. With the front door shut at night, there's a thin pale line under it.

## Part 4: The sun and the window

Two lights make the day. The **sun** draws the hard bright patch that moves across the room. The **window light** is new: a soft, flat light just inside the window that stands in for all the light bouncing in from the sky and street. Without it, the program found hardly any difference between noon and night away from the patch.

### The sun

1. In the Outliner, click the level's **Directional Light**. Press **F2** and rename it `Sun`.
2. Set these:

   | Setting | Value |
   | --- | --- |
   | **Mobility** | Movable |
   | **Intensity** | `400` (its unit is lux) |
   | **Use Temperature** | ticked |
   | **Temperature** | `6390` |
   | **Atmosphere Sun Light** | ticked |
   | **Rotation** | X `0`, Y `-58`, Z `-100` |

3. Click the **Sky Light**. Set **Mobility** to **Movable** and tick **Real Time Capture**, so the sky's own light follows the sun.

A real noon sun is around 100,000 lux. Next to a household bulb, on a camera that never adjusts, that would be a white screen, so this sun is a stage light.

### The window light

1. **Quick Add** → **Lights** → **Rect Light**. Press **F2** and name it `Window_Light`.
2. Drag it onto the `Studio/Lights` folder in the Outliner.
3. Set these:

   | Setting | Value |
   | --- | --- |
   | **Location** | X `-100`, Y `246`, Z `150` |
   | **Rotation** | X `0`, Y `0`, Z `-90` |
   | **Mobility** | Movable |
   | **Intensity Units** | Lumens |
   | **Intensity** | `1460` |
   | **Use Temperature** | ticked |
   | **Temperature** | `7390` |
   | **Attenuation Radius** | `900` |
   | **Source Width** | `110` |
   | **Source Height** | `110` |
   | **Barn Door Length** | `0` |
   | **Specular Scale** | `0`, so no square lamp shows up in shiny things |

4. Its arrow should point **into** the room, away from the window. If it points at the street, type `90` in Rotation's Z instead, and tell Claude.

**When it's right:** it's noon. The walls are pale rather than orange, a small patch of sun lies on the floor just inside the window, and the closet still looks inviting. The street outside is almost white, the way it is in a photo taken indoors.

### See each hour by hand

You can check the whole day now, before anything moves by itself. Type a row into `Sun` (pitch is Rotation's **Y**, yaw is its **Z**) and into `Window_Light`, and compare with [Part 6](#part-6-walk-through-a-day)'s table. The program made this table from the formula in Part 5:

<!-- BEGIN GENERATED: sun -->
| Time | Sun pitch | Sun yaw | Sun temperature | Window light, lumens | Window light, temperature |
| --- | --- | --- | --- | --- | --- |
| 7:00 a.m. | -13 | -150 | 3000 | 334 | 4000 |
| 9:00 a.m. | -37 | -130 | 4810 | 935 | 5810 |
| 12:00 p.m. | -58 | -100 | 6390 | 1462 | 7390 |
| 3:00 p.m. | -54 | -70 | 6050 | 1351 | 7050 |
| 6:00 p.m. | -26 | -40 | 3950 | 651 | 4950 |
| 7:00 p.m. | -13 | -30 | 3000 | 334 | 4000 |
| 7:45 p.m. | -3 | -22 | 2250 | 84 | 3250 |
| 9:00 p.m. | 30 | -90 | any | 0 | any |
<!-- END GENERATED: sun -->

### Finish with the window light off

1. Set `Window_Light`'s **Intensity** to `0`. Nothing turns it off at night until Part 5 does, and with it on, the room never gets dark.
2. Set `Sun`'s Rotation to X `0`, Y `-35`, Z `-90`. Week 4's sun and Part 5's both start from that `-90`.
3. Press **Ctrl+S**.

**Commit:** `art: light the studio for every hour of the day`

## Part 5: Make the day move

[Build week 4](../guides/build-weeks/weeks-01-04.md#part-3-day-and-night-through-the-window) makes `BP_DayNight`, which swings the sun straight over the roof. That gives you day and night, but this window faces one way: on that path the sun stops coming in soon after noon, and the evening never turns orange. This part gives the sun a lower, sideways path.

**Do week 4's Part 3 first,** and see the window go dark at 8 p.m. Then:

### Add the variables

1. Open `BP_DayNight`. Under **My Blueprint**, next to **Variables**, click **+** for each row. In **Details**, set its **Variable Type** and tick **Instance Editable**.
2. Click **Compile** first, then set each **Default Value**. The box only appears after compiling.

   | Name | Type | Default | Means |
   | --- | --- | --- | --- |
   | `WindowLight` | Rect Light → **Object Reference** | empty | Which light is the window |
   | `NoonHeight` | Float | `60` | How high the sun climbs, in degrees |
   | `Sweep` | Float | `70` | How far it swings to each side |
   | `LowTemperature` | Float | `2000` | The sun's color at sunrise and sunset |
   | `HighTemperature` | Float | `6500` | Its color at noon |
   | `WindowNoonLumens` | Float | `1500` | The window light at its strongest |
   | `Height` | Float | `0` | Worked out as it runs. Leave **Instance Editable** off for this one |

These are how the picture looks, not rules of the game, so they sit on the Blueprint and not in a data table. Sunrise and sunset still come from `DT_GameRules`.

### Change `UpdateSun`

Keep the start as it is: **Get Sun Progress**, then the **Branch** that asks whether it's 0 or more. Replace what comes after.

**The True side (day),** joined by the white wire in this order:

1. **Set Height** to **Sin (Degrees)** of (Sun Progress × `180`). It's 0 at sunrise, 1 at noon and 0 again at sunset. Take the node called *Sin (Degrees)*; plain *Sin (Radians)* gives nonsense here.
2. **Set Actor Rotation** on `Sun`, with **Make Rotator**:
   - **X (Roll):** `0`
   - **Y (Pitch):** `Height` × `NoonHeight` × `-1`
   - **Z (Yaw):** `SunYaw` − `Sweep` + (Sun Progress × `Sweep` × `2`)
3. Drag `Sun` in as a **Get**, drag from its pin, and search **Get Light Component**. From that, **Set Temperature**. Feed it a **Lerp** (the float one): **A** is `LowTemperature`, **B** is `HighTemperature`, **Alpha** is `Height`.
4. `WindowLight` → **Get Light Component** → **Set Intensity** to `Height` × `WindowNoonLumens`.
5. The same light component → **Set Temperature** to the Lerp's result + `1000`. Light from the sky is bluer than the sun.

**The False side (night):**

1. **Set Actor Rotation** on `Sun` with Pitch `30` and Yaw `SunYaw`, as week 4 had it.
2. `WindowLight` → **Get Light Component** → **Set Intensity** `0`.

### Set the light before the first frame

The timer first calls `UpdateSun` half a second after the game starts, so without this the sun visibly jumps.

1. In **Event BeginPlay**, go to the end of the white wire, after `SunYaw` is stored and the timer is set.
2. Right-click, type `UpdateSun`, add the call, and join it to the end.

### Point it at your lights

1. **Compile** and **Save**. Go back to `L_Studio`.
2. Click `Sun` and check its Rotation is X `0`, Y `-35`, Z `-90`. **The -90 matters:** the Blueprint reads this yaw when the game starts and swings the sun to each side of it. `Window_Light`'s Intensity stays `0` in the level; the Blueprint raises it while you play.
3. Click `BP_DayNight`. In **Details**, set **Sun** to `Sun` and **Window Light** to `Window_Light`.

**Commit:** `art: the sun crosses the window and the evening turns orange`

## Part 6: Walk through a day

1. Press **Play**. Press the key left of **1** (`` ` ``) to open the console.
2. Type each command from the table, press Enter, wait a second, and compare. Stand on the mattress side of the room and look at the closet, then turn to the window.

| Time | Type | The window | The room |
| --- | --- | --- | --- |
| 7 a.m., waking up | `fa.Time 7 0` | Low, warm light | Mostly the bulb's orange. The closet's white band stands out; only the tabletop under the bulb comes close |
| 9 a.m. | `fa.Time 9 0` | Bright | **A beam of sun lies on the mattress** and the foot of the wall behind it |
| Noon | `fa.Time 12 0` | White | The palest hour. Walls look cream, not orange. A small patch of sun just inside the window |
| 3 p.m. | `fa.Time 15 0` | White | As pale as noon, and the patch has moved toward the table |
| 6 p.m. | `fa.Time 18 0` | Yellow-orange | Warmer again. A long patch crosses the floor and the table, toward the kitchen |
| 7:45 p.m. | `fa.Time 19 45` | Deep orange | **A last orange patch on the closet's front wall, just under the clock.** Everything else dims |
| 9 p.m. | `fa.Time 21 0` | Dark | The bulb's orange, and one white band in the closet. Corners are dark, but you can see every wall |

3. **With two players:** set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Put both windows side by side at 7:45 p.m. The orange patch should be in the same place in both.

These are the numbers behind that table. Each is how bright a spot looks on the screen, from 0 (black) to 255 (white):

<!-- BEGIN GENERATED: room -->
| Time | Mattress | Middle of the floor | Darkest corner | Wall by the clock | West wall | Closet wall behind the pot | Closet wall above the lamp |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 7:00 a.m. | 202 | 106 | 52 | 163 | 164 | 198 | 61 |
| 9:00 a.m. | 251 | 126 | 65 | 192 | 202 | 200 | 82 |
| 12:00 p.m. | 231 | 139 | 74 | 204 | 213 | 201 | 92 |
| 3:00 p.m. | 230 | 136 | 71 | 202 | 211 | 201 | 90 |
| 6:00 p.m. | 210 | 116 | 58 | 181 | 187 | 198 | 70 |
| 7:00 p.m. | 188 | 105 | 52 | 161 | 165 | 197 | 55 |
| 7:45 p.m. | 146 | 95 | 45 | 227 | 137 | 196 | 47 |
| 9:00 p.m. | 123 | 86 | 41 | 135 | 127 | 196 | 37 |
<!-- END GENERATED: room -->

The wall behind the pot hardly changes all day, because the lamp never goes off. By day the rest of the room catches up with it. At night it stands alone. Above the lamp the closet stays dark at every hour, which makes the bright band stand out more.

## The plant under the lamp

Do this in [build week 7](../guides/build-weeks/weeks-05-09.md), when the leaves get their material. In `MI_PlantLeaf`, set **HealthyColor** to R `0.055`, G `0.15`, B `0.03`.

On its own that's a dark, dull green, and it'll look wrong in the color window. Under the lamp it's right: a brighter green is already washed out at the best lamp height. For the other two, start with **SickColor** `0.36`, `0.28`, `0.06` and **BurnColor** `0.05`, `0.025`, `0.01`. The sick yellow is much paler than the leaf on purpose: a darker one looks almost the same as healthy green to somebody who can't tell red from green ([the numbers](../look/visual-style.md#the-plant)).

![Five squares of the leaf's color, from dark green far from the lamp to nearly white close to it](room-lighting-leaf.svg)

<!-- BEGIN GENERATED: leaf -->
| Lamp to top of plant | What it is | Light, lux | Red, green, blue on screen |
| --- | --- | --- | --- |
| 73 cm | Where the lamp starts, over a seedling | 36 | 86, 123, 29 |
| 60 cm |  | 49 | 107, 149, 44 |
| 40 cm | The best distance | 106 | 169, 199, 95 |
| 25 cm | The closest that's safe | 253 | 216, 231, 167 |
| 18 cm | Too close: the leaves burn | 420 | 232, 242, 198 |
<!-- END GENERATED: leaf -->

The distance is measured the way the game does it, from the lamp's top, where it hangs. The lit panel is 7 cm closer.

So the light itself warns the player: pale means *any closer and it burns*, and nearly white means it's burning. When you build the hanging lamp in week 9, give its `Light` the numbers from [Part 3](#part-3-the-lamps).

**Check it in week 9:** lower the lamp one notch at a time. The leaf should go from deep green to yellow-green to pale to almost white, and only the last should look harsh.

## When it looks wrong

Change **one** number, look, then change the next.

| You see | Try |
| --- | --- |
| Everything is too dark or too bright, by the same amount | `Exposure`'s Min and Max EV100, always both the same. `2` is twice as bright as `3`, `4` is half |
| The picture still drifts brighter and darker | Min and Max aren't equal, their small tick boxes are off, or **Infinite Extent** isn't ticked |
| It looks right in the editor and different in Play | The viewport's own exposure is on. Tick **Exposure → Game Settings**, in the view mode menu (**Lit**) or the **Camera Options** menu |
| Rooms are flat, and shadows are pure black | Lumen isn't running. Check [SM6](../guides/unreal-on-linux.md#lighting-needs-sm6), and that quality is High: **Settings** (top right) → **Engine Scalability Settings** |
| The closet lamp is a white hole | Its units aren't Lumens, or the old 2500 is still there |
| The closet is darker than the room | The light points the wrong way. `Closet_GrowLight` needs Rotation Y `-90` |
| Walls look bright orange at noon | `Window_Light` is off or points outside. Its Rotation Z should be `-90` |
| The room is as bright at night as by day | `Window_Light` doesn't go to 0. Is it set on `BP_DayNight`? Is the False side of the Branch wired? |
| No patch of sun at any hour | Something blocks the window. A Blocking Volume shouldn't; a cube does. Check `Sun`'s yaw is `-90` before you press Play |
| The patch falls on the closet in the morning and the bed at night | The sun's path is mirrored. On `BP_DayNight`, set **Sweep** to `-70`, and tell Claude |
| The sun jumps instead of gliding | It moves every half second. Set the timer's **Time** to `0.1` and check the speed |
| Light leaks in along the edges of the room | A gap between two boxes, or a wall thinner than 10 cm. Lumen can't see thin walls |
| Speckles or slow, crawling blotches | Some is normal for a second after a big change. If it never settles, tell Claude which wall and hour |

## What it costs

The room has five lights and a sun that all cast shadows. That should be fine on your PC, but nobody has measured it. After Part 5, stand in the [three spots](../guides/measuring-speed.md#the-three-spots), type `stat gpu` in the console, and write down **Lumen** and **Shadow Depths**. The [targets](../guides/builds-and-releases.md#speed) give Lumen 4 milliseconds at High.

If it's over, do these in order and measure after each:

1. Untick **Cast Shadows** on `Hall_Tube_B`, and on `Hall_Tube_C` once it's there. You rarely see them.
2. Raise the sun timer's **Time** from 0.5 to `1`. Shadows are redrawn every time the sun moves.
3. Lower `Bulb_Light`'s **Attenuation Radius** from 1000 to `600`.

Still over, or not sure it's the lights? [When the game is slow](../guides/when-the-game-is-slow.md#step-3-switch-things-off-one-at-a-time) goes through everything in the room, the plant's shadow included.

**Leave these off.** MegaLights is marked experimental and needs hardware ray tracing. Volumetric Fog costs a lot for a room this small and disappears at Low and Medium quality; [dust](room-effects.md#dust-in-the-lamps-light) does its job for less.

**Low quality turns Lumen off,** so no light bounces and the corners go nearly black. Look once at Low: you should still be able to read the plant and find the door. Making Low look good is version 6's job.

## Try your own numbers

You can test a change without opening Unreal. The settings are in `docs/level/room-lighting.csv`.

1. Open that file in VS Code, change one number in the **Value** column, and save.
2. In the terminal (**Windows key**, type `konsole`, Enter):

   ```fish
   cd ~/Dev/FeloniousActivity
   python3 Tools/preview-lighting.py --pictures
   ```

3. Wait a minute or two. It checks that the plant stays readable, the closet stays brightest at night and the room stays walkable. Then it redraws the pictures and fills in this page's tables.
4. Like it? Type the same number into Unreal, and ask Claude to update the rest of this page and the [studio layout](studio-layout.md#lighting-plan). Don't like it? `git restore docs/level/room-lighting*` puts these files back as they were in your last commit.

## What hasn't been tested

- **Any of it in Unreal.** Button names come from Epic's pages, but menus move between versions.
- **The exact look.** The program copies Unreal's film curve and most of how it pales bright colors, but not its last nudges to blues and strong reds. It treats every surface as matt and every model as a box, and it guesses the sky. Trust it for which of two things is brighter, and by roughly how much.
- **The sky's own share.** Unreal's sky may put more or less light through the window than the guess. If noon is too bright or too dull, change `WindowNoonLumens` first.
- **Speed on the RX 6700 XT.** Epic's page on virtual shadow maps doesn't mention AMD cards on Linux at all.
- **Which way the sun sweeps.** It's worked out from the floor plan. The mirrored row in the table above is the fix if it's backwards.

## Where the facts come from

| Fact | Epic's page |
| --- | --- |
| Lumens, candela and lux; which light uses which | [Physical lighting units](https://dev.epicgames.com/documentation/unreal-engine/using-physical-lighting-units-in-unreal-engine) |
| Equal Min and Max EV100 turns auto exposure off; each step doubles or halves | [Auto exposure](https://dev.epicgames.com/documentation/en-us/unreal-engine/auto-exposure-in-unreal-engine) |
| Walls at least 10 cm thick | [Lumen technical details](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) |
| Low quality turns Lumen off | [Lumen performance guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-performance-guide-for-unreal-engine) |
| Real Time Capture needs a Movable or Stationary Sky Light | [Sky Lights](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-lights-in-unreal-engine) |
| Set Temperature works on a light component | [Set Temperature](https://dev.epicgames.com/documentation/unreal-engine/BlueprintAPI/Rendering/Components/Light/SetTemperature?lang=en-US) |
| A moving light redraws its shadows | [Virtual shadow maps](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine) |
| Volumetric Fog is off at Low and Medium | [Volumetric Fog](https://dev.epicgames.com/documentation/unreal-engine/volumetric-fog-in-unreal-engine?lang=en-US) |
| MegaLights needs hardware ray tracing | [MegaLights](https://dev.epicgames.com/documentation/unreal-engine/megalights-in-unreal-engine?lang=en-US) |
