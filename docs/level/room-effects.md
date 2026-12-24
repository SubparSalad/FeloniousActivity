# Effects for the studio

Small things that move or glow: the lamp's lit panel, dust in its light, water running out of the pot. This page lists every effect the one-room demo needs, says which version it belongs to, and gives build steps for version one's.

**You need:** [Lighting the studio, hour by hour](room-lighting.md), Parts 1 to 3. Its fixed camera decides how bright a glow has to be. **Time:** 20 minutes for the glow, about an hour for the dust, an evening for the water.

**Nobody has tried these in Unreal yet.** The steps come from Epic's pages, linked at the end. The numbers are starting points: change one, look, change the next.

## The list

| Effect | Version | Build it | Why it's there |
| --- | --- | --- | --- |
| [Lamp glow](#lamp-glow) | **1** | Build week 9, with the hanging lamp | The lamp looks switched on, not like a gray slab with light under it |
| [Dust in the lamp's light](#dust-in-the-lamps-light) | **1** | Any time after the glow | The closet feels warm and still, and the light looks like it fills space |
| [Water: stream, drip and puddle](#water-stream-drip-and-puddle) | **1** | After build week 8 | The drip and puddle say *stop pouring*. This is the only one that carries news, so do it if you do nothing else |
| [Hallway tube flicker](#version-2-the-hallway) | 2 | Not yet | Somebody else's cheap building |
| [Shadow under the door](#version-2-the-hallway) | 2 | Not yet | Someone is there before the knock |
| [Steam](#version-5-kitchen-and-weather) | 5 | Not yet | The hot plate is on (#168) |
| [Smoke](#version-5-kitchen-and-weather) | 5 | Not yet | Dinner is burning (#168) |
| [Rain on the window](#version-5-kitchen-and-weather) | 5 | Not yet | The street outside has weather (#264) |

**The rules for all of them:**

- **Looks happen on each player's own PC.** The server says *the pot drained*; each PC draws its own drops. No particle ever crosses the network.
- **News never comes from an effect alone.** The drip has a sound and leaves a puddle. Steam and smoke will have sounds too.
- **Nothing flashes more than three times a second,** and nothing strobes ([why](../demo/settings-and-accessibility.md)).
- **Small and few.** See-through things drawn over each other are the most expensive thing in a small room. One big puff of smoke close to your face costs more than a hundred specks of dust.

## Lamp glow

A surface can give off light itself. Unreal calls that **emissive**. With the camera fixed at EV100 3, a brightness of about 8 looks like bright paint, so a lamp needs more than that.

### Make the material

1. **Ctrl+Space** → `FeloniousActivity/Growing`. Right-click → **Material**, named `M_LampGlow`. Double-click it. (No `Growing` folder yet? Right-click in `FeloniousActivity` → **New Folder**.)
2. Click an empty spot in the graph. In **Details**, set **Shading Model** to **Unlit**. It's a light, so other lights don't matter to it.
3. Hold **V** and click: a **Vector Parameter**. Name it `Color`.
4. Hold **S** and click: a **Scalar Parameter**. Name it `Brightness`, with **Default Value** `20`.
5. Hold **M** and click: a **Multiply**. Wire `Color` into **A**, `Brightness` into **B**, and the result into **Emissive Color**.
6. **Apply**, **Save**.
7. Right-click `M_LampGlow` → **Create Material Instance**, three times:

   | Name | Color R, G, B | Brightness | Goes on |
   | --- | --- | --- | --- |
   | `MI_LampGlow` | 1.0, 0.85, 0.68 | `20` | The grow lamp's panel |
   | `MI_BulbGlow` | 1.0, 0.62, 0.28 | `60` | The bare bulb |
   | `MI_TubeGlow` | 1.0, 0.82, 0.63 | `40` | The hallway's tubes |

   In each, tick the setting's box before you change it.

### Put it on

1. All three models should be in your project by week 9. If one is missing, drag its `.glb` in from the repository: `SM_GrowLamp_GC75` from `SourceArt/Growing/`, `SM_CeilingBulb` from `SourceArt/Environment/Studio/`, `SM_HallTube` from `SourceArt/Environment/Hallway/`.
2. Double-click `SM_GrowLamp_GC75` in the Content Drawer. In **Details** → **Material Slots**, set `Graybox_Emitter` to `MI_LampGlow`. Save.
3. Do the same for `SM_CeilingBulb`, with `MI_BulbGlow`. Then click `Bulb` in the Outliner and untick **Cast Shadow**, or it'll put a shadow on the ceiling: the light hangs just below it.
4. Do the same for `SM_HallTube`, with `MI_TubeGlow`. Its shadow can stay on: the light hangs below it and shines down.
5. Leave **Emissive Light Source** unticked on all of them. The Rect Light does the lighting; this material is only there to look lit.
6. **Check it stays that way.** Lumen, Unreal's bounced light, can pick up a small glowing thing while it's on the screen and lose it when it isn't. Look at the panel, then look away until it's just off the screen. The closet's wall shouldn't change. If it does, lower **Brightness** to `12`.

### A little haze around it

Unreal blurs very bright things outward. It's called **bloom**, and it's on already.

1. Click `Exposure` in the Outliner. In **Details**, search `bloom`.
2. Tick **Intensity** and set `0.4`.

**When it's right:** crouch and look up at the lamp. The panel is nearly plain white with a soft haze about a hand wide. The leaves under it are still green.

| You see | Try |
| --- | --- |
| The panel is gray or cream | **Brightness** is too low, or the slot still has the old material |
| The whole closet is foggy | Bloom **Intensity** down to `0.2` |
| The closet got brighter, or changes as you look around | **Emissive Light Source** is ticked, or **Brightness** is above 20 |

**Commit:** `art: the grow lamp and bulb look lit`

## Dust in the lamp's light

About sixty tiny specks drifting under the lamp. You should notice them when you stand still, and forget them when you move.

Particles in Unreal are made with **Niagara**. A Niagara *system* is the thing you place in the level. Inside it, an *emitter* makes the specks, and a list of *modules* says how they behave.

### The speck's material

1. In `FeloniousActivity/Growing`, right-click → **Material**, named `M_DustSpeck`. Open it.
2. In **Details**, set **Blend Mode** to **Translucent** and **Shading Model** to **Unlit**.
3. Right-click in the graph, type `particle color`, and add **Particle Color**. Its color comes from Niagara.
4. Right-click, type `radialgradient`, and add **RadialGradientExponential**. It's a soft round dot.
5. Wire Particle Color's **RGB** into **Emissive Color**.
6. Hold **M** and click. Wire Particle Color's **A** and the gradient into it, and the result into **Opacity**.
7. **Apply**, **Save**.

### The system

1. In `Growing/`, right-click → **FX** → **Niagara System**.
2. Choose **New system from selected emitter(s)** → **Next**. Click **Hanging Particulates**, click the **+**, then **Finish**. If your window shows a list of templates instead, find Hanging Particulates in it and click **Create**.
3. Name it `NS_LampDust` and double-click it. The orange box in the middle is the emitter. Click each module named below, and type its numbers on the right.

   | Module | Setting | Value | Means |
   | --- | --- | --- | --- |
   | **Spawn Rate** | Spawn Rate | `8` | New specks per second |
   | **Initialize Particle** | Lifetime Mode | Random, `6` to `10` | Seconds each one lives. 8 a second for about 8 seconds is about 64 at once |
   | | Color | R `6`, G `5.4`, B `4.5`, A `0.25` | Just under white on this camera, and mostly see-through |
   | | Sprite Size Mode | Random Uniform, `0.2` to `0.5` | Size in cm |
   | **Shape Location** | Shape Primitive | Box | Where they appear |
   | | Box Size | X `60`, Y `80`, Z `60` | The space under the lamp |
   | **Curl Noise Force** | Noise Strength | `3` | How much they wander |
   | **Drag** | Drag | `1` | Stops them speeding up |
   | **Scale Color** | Scale Alpha | A curve: 0, up to 1, back to 0 | They fade in and out instead of popping |

   **A module isn't there?** Click the **+** beside **Particle Spawn** (for Shape Location) or **Particle Update** (for the last three), and type its name. A force you add this way, such as Drag or Curl Noise Force, may show an *unmet dependencies* error, because it landed below **Solve Forces and Velocity**. Click **Fix Issue** and it moves to the right place.
   **There's one that isn't in the table,** such as Gravity Force? Untick it.
4. Click **Sprite Renderer** and set **Material** to `M_DustSpeck`.
5. Click the emitter's **Properties**. Set **Sim Target** to **CPUSim**, which is plenty for sixty specks. Set **Calculate Bounds Mode** to **Fixed**, with **Min** `-60, -60, -60` and **Max** `60, 60, 60`.
6. **Compile**, **Save**.

### Hang it in the closet

1. Drag `NS_LampDust` from the Content Drawer into the closet. Set Location X `265`, Y `175`, Z `62`. That's halfway between the soil and the lamp.
2. In week 9, when `BP_GrowLamp` exists, delete this one. Open `BP_GrowLamp`, click **Add** → **Niagara Particle System**, attach it to `Lamp`, set its asset to `NS_LampDust` and its Location Z to `-37`. Now it follows the lamp up and down.

**When it's right:** from the bed, you can't tell it's there. In the closet doorway, a few specks drift slowly through the light, each fading in and out. None fall like snow.

| You see | Try |
| --- | --- |
| No specks | Set the size to `2` to `3` for a moment to see where they are. Then check the material, and that alpha isn't 0 |
| Snow | A Gravity Force is still ticked |
| A swarm of flies | **Noise Strength** down to `1` |
| Hard white dots | Alpha down to `0.15` |
| They flicker or leave trails | Specks smaller than a pixel confuse TSR, the upscaler. Raise the smallest size to `0.35` |
| They vanish at some angles | The fixed bounds are too small |
| They vanish everywhere, after changing settings in `Exposure` | Somebody reported this in 5.9 with ray traced translucency on. Leave that off |

**Want it in the window's sunbeam too?** These specks glow by themselves, so this one has to hide at night.

1. Drag in a second `NS_LampDust` at X `-100`, Y `160`, Z `110`. Name it `Window_Dust`.
2. In `BP_DayNight`, add a variable `WindowDust`: type **Niagara Actor → Object Reference**, **Instance Editable** ticked.
3. In `UpdateSun`, at the end of the True side, add **Set Actor Hidden In Game** on `WindowDust` with **New Hidden** unticked. At the end of the False side, add another with it ticked.
4. **Compile**, **Save**. In the level, click `BP_DayNight` and set **Window Dust** to `Window_Dust`.

**Commit:** `art: dust drifts under the grow lamp`

## Water: stream, drip and puddle

In the [first ten minutes](../demo/first-ten-minutes.md), nobody tells the player when to stop pouring. The pot does: it drips and leaves a puddle. The simulation already lets extra water drain. This makes it visible.

### The water's material

1. In `Growing/`, make a **Material** named `M_Water`. Set **Blend Mode** to **Translucent**, and **Lighting Mode** (search for it in Details) to **Surface ForwardShading**, so it catches the lamp.
2. Hold **V** and click: **Vector Parameter** `Color`, R `0.30`, G `0.36`, B `0.36`, into **Base Color**.
3. Hold **1** and click, twice, for two plain numbers: `0.08` into **Roughness**, `0.45` into **Opacity**.
4. **Apply**, **Save**.

**When it's right:** on a cube, it looks like dirty glass with a bright spot where the lamp reflects.

### Hand the rest to Claude

Pouring runs on the server, so the looks need two small messages to every PC. Paste this:

> Add water looks to week 8, on a branch called `mcp/water-looks`. BP_Plant tells every player's PC two things: whether somebody is pouring into it right now, and each time a pour ran past full and drained. The server decides both. If the watering can already has a bPouring flag from docs/animation/README.md, use that one and don't add a second; otherwise use RepNotify or a multicast, whichever docs/multiplayer.md prefers. Each PC then draws its own looks. While pouring: a stream from the can's spout down to the soil, using SM_WaterStream from SourceArt/Growing, scaled on Z to the distance. When it drains: a Niagara burst called NS_PotDrip at the pot's base, 6 drops over 3 seconds, slowing, with SW_OverflowDrip; and SM_Puddle under the pot, which spreads from nothing to 40 cm across over 4 seconds, then shrinks away over two in-game hours. Pouring again while it's there keeps it at full size. Everything uses M_Water. A player who joins late sees the puddle but not old drips. Then tell me what to check.

**When it's right:**

1. Pour into dry soil. The stream runs from the spout to the soil, and stops the moment you let go. No drip.
2. Keep pouring. As the pot fills, drops fall from its base, you hear them, and the puddle spreads.
3. Use `fa.SkipHours 2`. The puddle is gone.
4. **Two players:** pour in window 1. Window 2 sees the stream, the drip and the puddle.

| You see | Try |
| --- | --- |
| The puddle flickers against the floor | It's at the same height as the floor. Raise it by `0.2` cm |
| The puddle is a black disc | **Lighting Mode** isn't Surface ForwardShading |
| The stream goes past the pot | It should stop at the soil, 19 cm up. Tell Claude |

**Commit:** `art: water runs, drips and puddles when the pot is full`

## Later versions: written down, not built

Ideas for later versions wait until version one is playable. These notes are here so nobody has to think them through twice.

### Version 2: the hallway

- **Tube flicker.** `Hall_Tube_A` dips to about 60% and back over half a second or longer, at uneven gaps of 4 to 20 seconds. Never fully off, never twice in a second. A **Timeline** drives the light's Intensity and the tube's glow together. It uses one light that's already there, so it costs almost nothing.
- **Shadow under the door.** No effect to build. The hallway light already leaks under the door, so a visitor standing at `Spot_Visitor` should darken it. If it's too faint to notice, put a dark soft-edged plane on the floor that fades in with them.

### Version 5: kitchen and weather

- **Steam** (#168), from a pot on the hot plate.
  - Niagara, Simple Sprite Burst turned into a steady stream: spawn 6 a second, each lives 2 seconds, rises 30 cm a second, and grows from 5 to 20 cm.
  - White at 10% opacity, fading out. That's about 12 on screen. Keep it under 20.
  - Right when it's a wisp you see against the dark wall and lose against the window.
- **Smoke** (#168), when dinner burns, just before the smoke alarm.
  - The steam's settings, gray, at 25% opacity, living 4 seconds and spreading out under the ceiling.
  - It comes with the alarm's sound and a caption, so it's never the only warning. It thins out over 20 seconds after the plate goes off.
  - Epic's [smoke tutorial](https://dev.epicgames.com/documentation/unreal-engine/how-to-create-a-smoke-effect-using-sprite-particles-in-niagara-for-unreal-engine) is a good first one to follow.
- **Rain on the window** (#264). Three layers, cheapest first; stop when it looks like rain.
  1. Drops running down the glass: a moving texture in the glass's material, no particles. The window has no glass yet, so that comes first.
  2. Streaks outside: Niagara in a flat box just past the window, 60 a second, falling 700 cm a second, long thin sprites. Never inside the room.
  3. A gray sky: the sun's and window light's intensity at 40%.
  - All three fade in over 15 seconds, the same as the [rain sound](../audio/README.md#weather-version-5-264).
  - Lightning is one soft rise and fall of the window light, half a second long, with the thunder 2 to 4 seconds later. One per storm minute at most, and a setting turns it off.

## What it costs

Glow is nearly free. Dust is sixty tiny dots, which a PC like yours shouldn't notice. The puddle and stream are two small see-through shapes. To check, stand in the closet doorway, type `stat gpu`, and read **Translucency** with the dust there and again after deleting it (Ctrl+Z brings it back). If the difference is more than 0.3 milliseconds, halve the **Spawn Rate**. If `stat gpu` shows only zeros, there's [another way to measure it](../guides/when-the-game-is-slow.md#step-3-switch-things-off-one-at-a-time).

## What hasn't been tested

- **Every number for size, speed and see-through** is a judgment, not a measurement.
- **The template's exact modules.** The Hanging Particulates steps come from Epic's Fortnite editor pages, which share Niagara with Unreal but may start from different values.
- **Tiny specks under TSR.** They might shimmer. The table under Dust has the fix to try.
- **Bloom at `0.4`,** which depends on how your monitor shows white.

## Where the steps come from

| Topic | Epic's page |
| --- | --- |
| Making a system, and dust settings | [Dust tutorial](https://dev.epicgames.com/documentation/fortnite/dust-tutorial-1-create-a-dust-particle-material-and-niagara-system-in-unreal-editor-for-fortnite) |
| Emitters and modules, step by step | [Sparks tutorial](https://dev.epicgames.com/documentation/unreal-engine/how-to-create-a-sparks-effect-in-niagara-for-unreal-engine) |
| Where particles appear | [Particle Spawn modules](https://dev.epicgames.com/documentation/en-us/unreal-engine/particle-spawn-group-reference-for-niagara-effects-in-unreal-engine) |
| Emissive surfaces and Lumen | [Lumen technical details](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-technical-details-in-unreal-engine) |
