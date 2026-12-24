# Build weeks 30 to 33: the peephole, the window and the neighbors

**By the end of week 33** you can look through the peephole and see who's really there. The window shows a street with streetlights and a bus stop. Doreen in 4A has a day of her own that you can learn, and Mr. Pruitt comes for the rent himself. Everyone who stands at your door gives something away about what they've noticed.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 27 to 29](weeks-27-29.md) · [Build weeks](README.md) · [Weeks 34 to 38 →](weeks-34-38.md)

---

## Week 30: The peephole and the window

*Ideas #272 and #257.*

**Goal:** press E on the peephole and look out through a round, dark-edged view of the hallway. Stand at the window and see the street. Nothing happens out there yet. It's the place where things will happen.

**Before you start:** weeks 27 to 29 are merged. Branch `mcp/peephole-and-window`.

### Part 1: Finish the hallway

From inside, version one only ever showed a strip of the hallway. The peephole shows most of it.

1. Place every row marked **2** in the [studio layout's placement table](../../level/studio-layout.md#placement-table) that's in the hallway: `Door_4A`, `Casing_4A`, `Number_4A`, `Door_4D`, `Casing_4D`, `Number_4D` and the light `Hall_Tube_C`. Leave `Door_4C` out: nothing shows it yet.
2. Place the target points marked 2: `Spot_NeighborDoor`, `Spot_NoteDrop` and the three in **Studio/Spots** (`Spot_InsideDoor`, `Spot_InsideSink`, `Spot_InsideCloset`). Search `Target Point` in the **Place Actors** panel.
3. **The flicker.** Make `BP_HallTube` in `Environment/Hallway` (Actor), with two components. Their numbers are measured from the Blueprint's own middle:
   - `Fitting`, a **Static Mesh** with `SM_HallTube`: Location 0, 0, 0, Rotation Z 90.
   - `Tube`, a **Rect Light**: Location 0, 0, -5, Rotation Y -90, so it shines down. Copy its settings from [the hallway tubes](../../level/room-lighting.md#the-hallway-tubes-hall_tube_a-and-hall_tube_b), top to bottom.

   In `L_Studio`, delete `Hall_Tube_A` and `Hall_Tube_A_Case`. Drag in a `BP_HallTube` and type Location -200, -360, 260, with no rotation. The hallway should look as it did. Now make it dip:
   - Add a **Timeline** called `Dip`, 0.6 seconds long, with one float track: 1 at 0, 0.6 at 0.3, 1 at 0.6.
   - **Update** → **Set Intensity** on `Tube` with 400 × the track's value.
   - **Event BeginPlay** → a custom event `NextDip`: **Delay** with **Random Float in Range** 4 to 20 → play `Dip` from the start → `NextDip` again.
   - It never goes dark and never dips twice in a second. That's a rule, for people who can't take [flashing](../../demo/settings-and-accessibility.md#motion-and-flashing).

### Part 2: The peephole

One small Blueprint does it: an invisible box on the inside of the door that you can use, and a camera on the outside.

1. In `Environment/Studio`, make `BP_PeepSpot` (Actor), **Class Settings → Interfaces → Add → BPI_Usable**.
2. Components:
   - **Box Collision** named `Reach`, as the root (drag it onto **DefaultSceneRoot**). **Box Extent** 6, 3, 6. **Collision Presets: Custom**, everything on **Ignore** except **Visibility**, which is **Block**. You look at it; you never bump into it.
   - **Camera** named `Eye`. Location 0, -10, 0. Rotation Yaw (the third box) -90. **Field of View** 130.
3. Ask Claude:

   > Build week 30 of docs/guides/build-weeks. I need a Look Through node: called on the server from On Used, with the player and an actor that has a camera. On that player's own PC only, it blends the view to that camera in 0.15 seconds with Set View Target with Blend, stops walking and turning, and hides the dot, the prompt and whatever is in hand. E, Esc and right mouse step back, and so does anything that opens the front door. Stop Looking does the same from code. While a player looks, tell the server, so later weeks know somebody is at the peephole. Use whatever FAPlayerController already does for screens so Esc behaves the same. Tell me what's left for me.

4. Add a variable `Door`, type `BP_FrontDoor`, and tick **Instance Editable** (the eye next to its name). You'll pick the real door in the level in step 7. Then **Get Use Prompt:** **Verb** `Look through`, **Action** `Interact`, and **Can Use Now** is NOT `Door`'s **bOpen**.
5. **On Used** → **Switch on Name** on **Action** → `Interact` → **Look Through**, with **User** and **Self**.
6. If the peephole isn't owned, `Reach` must not be there: on BeginPlay and **On Gear Changed**, set its collision to **No Collision** unless **Is Gear Owned** `Peephole`, as in [week 28](weeks-27-29.md#part-3-put-the-things-in-the-room).
7. Place it in `L_Studio` at -200, -246, 160, with no rotation, and set `Door`.

**The round view.** This is a material that covers the whole picture, not a widget.

1. In `Environment/Studio`, right-click → **Material**, `M_Peephole`. Open it. With nothing selected, in **Details** set **Material Domain** to **Post Process**, and **Blendable Location** to **Scene Color After Tonemapping** (it may be shortened to *After Tonemapping*).
2. Right-click in the graph and add these five:

   | Node | Set |
   | --- | --- |
   | **SceneTexture** | **Scene Texture Id: PostProcessInput0**. It's the picture so far |
   | **ScreenPosition** | You use its **ViewportUV**: 0, 0 is the top left of the screen and 1, 1 the bottom right |
   | **Constant2Vector** | 1.78, 1: a wide screen is 1.78 times as wide as it's high |
   | **Constant2Vector** | 0.89, 0.5: the middle, after that stretch |
   | **SphereMask** | **Attenuation Radius** 0.46, **Hardness Percent** 85 |

3. Connect them: **ViewportUV** and the first constant into a **Multiply**, that into SphereMask's **A**, the second constant into **B**. SceneTexture's **Color** and the SphereMask into another **Multiply**, and that into **Emissive Color**. **Apply** and **Save**.
4. Open `BP_PeepSpot`, click `Eye`, and in **Details** find **Post Process → Rendering Features → Post Process Materials**. Click **+**, choose **Asset reference**, and pick `M_Peephole`.
5. **Optional, the bend.** A real door viewer bends the picture, and that's what brings 4D into view on the far right. It takes some math in the same material, so ask Claude:

   > In M_Peephole, bend the picture the way Tools/preview-hallway.py draws the peephole: straight lines curve near the edge and the middle looks closer. Keep the round mask, make it a circle on any screen shape by reading ViewSize, and keep the middle sharp enough to read a face. Compare it with docs/level/hallway-peephole.png.

### Part 3: The window

1. **The street, far below.** Place `Street_Ground` and `Building_Across` from the layout's **Street/Optional** table, if you haven't. If the level still has its own floor, delete it or move it down to Z -1010.
2. Import the version 2 models in `SourceArt/Environment/Street/` into `Content/FeloniousActivity/Environment/Street`, then place the street rows of the [version 2 props](../../level/later-props.md#version-2): four streetlights, the bus shelter and its sign, `Car_A`, `Car_B`, the bin and its lid. Leave the patrol car out: it's a sample, and week 36 drives a real one.
3. **Light the lamps.** Make `BP_Streetlight` (Actor) with `SM_Streetlight` and a **Spot Light** at the end of its arm, pointing straight down (Rotation Y -90). Location about 0, 150, 780: move it until it sits under the lamp head. **Use Temperature** on, 2700. **Intensity Units: Lumens** first, then **Intensity** 8000: change the units afterwards and Unreal changes your number. **Attenuation Radius** 1400, **Outer Cone Angle** 60, **Cast Shadows** off. Swap it in for the four.
   - They're lit from sunset to sunrise. Add a **Custom Event** `CheckSun`: the Game Clock's **Get Sun Progress** → **Set Visibility** on the light, on when the number is below 0, which means night.
   - **Event BeginPlay** → call `CheckSun` once, then **Set Timer by Event** with **Time** 1 and **Looping** ticked, its red pin to `CheckSun`. Your [wall clock](weeks-01-04.md#part-2-the-wall-clock) works the same way.
   - Don't use **On Hour Passed** here. Only the server hears it, so a second player's street would stay dark.
4. Give `Car_A` and `Car_B` two different colors in their `Graybox_Coat` slot, neither of them black and white. An ordinary parked car must never look like a police car.
5. **The curtains** are drawn when you get them. Opening them to look out is the point: from now on, looking costs you a little cover. At night with the lamp on and the closet open, somebody can look back.

### Part 4: Test it

1. `fa.GiveGear Peephole`. Look at the viewer on the door: the prompt says **Look through**. Press E.
2. You see a round picture of the hallway: the wall opposite, Doreen's door to one side. Compare it with [the drawing](../../level/studio-layout.md#sight-lines).
3. Accept an order and wait at the peephole. The regular walks in and stops right in front of you. Step back with E, and open the door.
4. Open the door while looking: the view goes back to you by itself.
5. **The window.** Stand [35 cm back, then a meter back](../../level/studio-layout.md#the-window-at-night). Close up you see the road. A step back, the bus stop. You should never see the pavement right below you, however you try.
6. Watch dusk from the window: the streetlights come on.
7. **Two players:** player 1 looks through the peephole. Player 2 sees them stand at the door, still. Player 2's view doesn't change. Both can look at once. After dark, both have streetlights.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| The whole room is round and dark, not only the peephole | The material is on the player's camera or a Post Process Volume. It belongs on `Eye` |
| You see the inside of the door | `Eye` is inside the wood. Move it to Y -12 |
| The view faces the wrong way | Its Yaw must be -90. If the hallway is behind you, try 90 and tell Claude |
| An oval, not a circle | Your screen isn't 16:9. The optional bend fixes it for every screen, or change the 1.78 to your screen's width ÷ height, and the 0.89 to half of that |
| No prompt on the viewer | `Reach` ignores **Visibility**, or the door's own box is in front of it. Move the actor to Y -244 |
| Both players' views change | Look Through is running on every PC. Tell Claude |
| The street is black at night | The lamps' lights are switched off, or too weak to reach: 10 m is far. Try 15000 lumens |
| Streetlights in the host's window only | `CheckSun` runs after a **Switch Has Authority**, or it's bound to **On Hour Passed**. It needs the timer, on every PC |

**Done when:**

- [ ] With the peephole bought, E shows who's at the door, round and dark at the edges
- [ ] Esc, E and an opening door all bring you back
- [ ] The window shows a lit street at night, and never your own front step
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `art: the hallway past the chain`, `feature: a peephole that shows who's knocking`, `feature: a street outside the window with lights at night`.

---

## Weeks 31 and 32: Doreen has a day

*Idea #165.*

**Goal:** Doreen comes out for her paper, goes on her walk, lets the cat out, and stands at her peephole all evening. Stand at yours for a day and you can say what she does. This is also where you learn **StateTree**, Unreal's way of drawing what a person does.

**Before you start:** week 30 is merged. Branch `mcp/doreen`.

### What a StateTree is

It's the chart from [People at the door](../../demo/people-at-the-door.md#doreen-4a), drawn in the editor. A person is in one box at a time. Something happens, and they go to another box. What they do in a box is a list of **tasks**.

| Piece | In plain words |
| --- | --- |
| **The Hallway component** (Claude builds it) | Knows the timetable. Every game minute it works out where everybody should be, from `DT_HallRoutines` and the run's seed, and tells a person's tree when that changes |
| **The StateTree** (you draw it) | Knows how to *be* there: open the door, walk out, stand, walk home |
| **The AI Controller** | The invisible driver of a character nobody plays. It exists **on the server only**, so the tree runs only there. Other PCs just see her walk |

Four rules that save hours, all found the hard way by other people:

1. **The StateTree component goes on the AI Controller,** not on the character. On our characters it looks right and never runs. Epic's tutorial does put it on the target itself, and there it works: that target has no AI Controller and uses the plain **StateTree** component. Ours is called **State Tree AI**. It belongs on a controller, and it has a schema of its own.
2. **The first task to finish ends the box.** So a task that only opens a door must *not* say it's finished, or she'd never walk through it. Only the walk finishes.
3. **A box that ends with no arrow out of it starts the whole tree again.** Every box where something finishes needs an arrow.
4. **A plain arrow only knocks at one door.** If the box it points to has an **Enter Condition** that says no, the arrow fails. It doesn't try the box below. An arrow to an outer box does try the boxes inside it, from the top, and so does the arrow called **Next Selectable State** with the boxes underneath.

### Part 1: An evening with Epic's tutorial

1. **Edit → Plugins**. Search `StateTree`. Tick **StateTree** and **GameplayStateTree**. Say yes to the restart, but start it again with `bash Tools/open-editor.sh`, not the restart button, so it comes back in X11 mode.
2. Do [Epic's StateTree quick start](https://dev.epicgames.com/documentation/en-us/unreal-engine/statetree-quick-start-guide) in a throwaway level, `L_Test_StateTree`. It's one evening. Don't commit that level.
3. Commit the plugin switch on its own: `tools: switch on StateTree`.

### Part 2: Ask Claude for the timetable

1. Paste:

   > Build weeks 31 and 32 of docs/guides/build-weeks, part 2. Follow "Version two: when it's worth learning StateTree" and "The planner" in docs/demo/people-at-the-door.md.
   >
   > A server-only Hallway component in the FeloniousSim plugin for BP_GameState, wrapping HallwaySim. Its Details: Game Rules, People, Routines, Visits, Reactions. It takes over the line at the door from BP_Visitor's own code of weeks 15 and 16, with exactly the same behavior, after a load too (whoever had knocked is already standing there and doesn't knock anew), and the same seed the economy and heat use (Run info). Each game minute it works out WhereIs for everybody who lives on the floor.
   >
   > A shared parent, BP_HallPerson in Content/FeloniousActivity/Heat: a Character with a Body and a Head static mesh, a Person row name from DT_HallPeople that sets its walk speed, a Go To variable (a Target Point), a replicated Gesture name, and a Home Door variable with a Get Home Door function. Its AI Controller class is BP_HallPersonAI and Auto Possess AI is Placed in World or Spawned. When a person's place changes, set Go To, then send their tree a StateTree event with one of these tags, which you declare: Hall.Place.Home, Hall.Place.Asleep, Hall.Place.Out, Hall.Place.Peephole, Hall.Place.Hallway, and Hall.Visit for later. For Doreen, Go To is Spot_NeighborHome for Home, Asleep and Peephole (I place that one in part 3), Spot_NeighborDoor for Hallway and Spot_VisitorArrive for Out. After a load, first put her where she should be, then send the current tag once when the tree starts, so she doesn't walk there again. Add a StateTree condition called Not There Yet: true while the person is more than a step from Go To.
   >
   > Then BP_HallDoor in Environment/Hallway, a child of BP_FrontDoor without its chain, its viewer, its deadbolt, its prompt or its use, whatever gear I own: Set Open for the server, a replicated Light Under Door and a replicated Eye Dark, each with an event for my looks. It opens into her flat, where she's standing, so from the moment it starts to open until it's shut again it ignores Pawn and pushes nobody. It doesn't shut while a player is in the doorway or behind it. Add fa.Hall, which prints where everyone is and their next three times, and fa.HallGo Doreen Hallway to send somebody somewhere now. Tests, one broken once. Leave the tree and every look to me, and tell me what's left.

2. **Import three tables** into `Content/FeloniousActivity/Data`, as in [week 27](weeks-27-29.md#part-2-your-parts): `Data/Hallway/DT_HallRoutines.csv` as **HallRoutineRow**, `DT_HallVisits.csv` as **HallVisitRow**, `DT_HallReactions.csv` as **HallReactionRow**. Reimport `DT_HallPeople`.
3. Open `BP_GameState`, add **Hallway**, and pick the tables. **Game Rules** row `VersionTwo`.
4. Play an evening the old way first. Lenny, Kai and Nadia must come, wait and leave exactly as before. If anything changed, fix that before going on.

### Part 3: A door that opens, and somewhere to be

Doreen needs a doorway. It's a hole in the hallway's far wall with a small dark box behind it.

1. Delete `Hall_Wall_South`, `Hall_Rail` and `Hall_Skirting`. Add these cubes in their place, in the same material as before:

   | Name | Location X, Y, Z | Scale |
   | --- | --- | --- |
   | `Hall_Wall_South_West` | -410, -460, 130 | 6.2, 0.2, 2.6 |
   | `Hall_Wall_South_East` | 270, -460, 130 | 5.4, 0.2, 2.6 |
   | `Hall_Wall_South_OverDoor` | -50, -460, 237.5 | 1, 0.2, 0.45 |
   | `Hall_Rail_West` | -400, -448.75, 100 | 6, 0.025, 0.09 |
   | `Hall_Rail_East` | 260, -448.75, 100 | 5.2, 0.025, 0.09 |
   | `Hall_Skirting_West` | -400, -449.25, 6 | 6, 0.015, 0.12 |
   | `Hall_Skirting_East` | 260, -449.25, 6 | 5.2, 0.015, 0.12 |

2. The dark box, with a plain black material on all five:

   | Name | Location X, Y, Z | Scale |
   | --- | --- | --- |
   | `Home4A_Floor` | -50, -520, -10 | 1.6, 1, 0.2 |
   | `Home4A_Back` | -50, -575, 110 | 1.6, 0.1, 2.2 |
   | `Home4A_Left` | -135, -520, 110 | 0.1, 1, 2.2 |
   | `Home4A_Right` | 35, -520, 110 | 0.1, 1, 2.2 |
   | `Home4A_Top` | -50, -520, 225 | 1.6, 1, 0.1 |

3. A **Target Point** at -50, -520, 0, Yaw 90, named `Spot_NeighborHome`. It's where she is when she's home.
4. Replace `Door_4A` with a `BP_HallDoor` at the same place and turn (0, -447.5, 0, Yaw 180). The front door opens into your room, so hers opens into hers.
5. **The light under her door.** In `BP_HallDoor`, add a **Cube** named `UnderLight`, scale 0.9, 0.02, 0.01, just above the floor on the hallway side, with a glowing warm material. Show it from Claude's **Light Under Door** event. Do the same for her peephole: the `Graybox_Emitter` slot of `SM_DoorNumber` glows, and goes black on **Eye Dark**. Put the number inside `BP_HallDoor` and delete `Number_4A`.

### Part 4: Where feet can go

Unreal walks people over a **nav mesh**: a map of the floor it works out by itself.

1. **Edit → Project Settings → Navigation Mesh**, section **Generation**. Set **Agent Radius** to 25. Open **Nav Mesh Resolution Params → Default** and set **Cell Size** to 10. Doorways are narrow, and with the usual numbers the map leaves a doorway out.
2. In the **Place Actors** panel, search `Nav Mesh Bounds Volume` and drag one in. Location -90, -160, 100. In **Brush Settings** set X 1300, Y 900, Z 300. It covers the hallway, her doorway and your room.
3. Click the viewport and press **P**. The floor turns green where people can walk.
4. The green stops at every shut door. A door is something people open, not a wall: open `BP_FrontDoor`, click `Door`, search `navigation` in **Details**, and untick **Can Ever Affect Navigation**. The same for `Chain`. Its children, the closet and Doreen's door, follow. Now the green runs through all three doorways.
5. Press **P** again to hide it.

### Part 5: Doreen herself

1. Right-click `BP_HallPerson` → **Create Child Blueprint Class**, `BP_Neighbor`. Set **Person** to `Doreen`. Set `Body` and `Head` to `SM_Visitor_Doreen` and `SM_Visitor_Doreen_Head`, the head at the place in [the people's table](../../../SourceArt/later-models.md#the-people-at-the-door), and the body turned to Yaw -90. The body's feet belong at the bottom of the capsule: Z -88.
2. Click **Character Movement** and tick **Orient Rotation to Movement**. In **Class Defaults**, untick **Use Controller Rotation Yaw**. She faces where she walks.
3. Place one `BP_Neighbor` at `Spot_NeighborHome`, a little above the floor.
4. Open `BP_HallPersonAI`. If Claude didn't add it already: **Add → State Tree AI**, and check **Start Logic Automatically** is ticked.

### Part 6: Draw the tree

1. In `Heat/`, right-click → **Artificial Intelligence → StateTree**. Pick the schema **StateTree AI Component**. Name it `ST_Neighbor`.
2. Open it. In its own details (the schema), set **AI Controller Class** to `BP_HallPersonAI` and **Context Actor Class** to `BP_HallPerson`. Now tasks can read her variables.
3. **Two small tasks of your own.** In `Heat/`, right-click → **Blueprint Class → All Classes**, search `StateTreeTaskBlueprintBase`:

   | Task | Variables | On **Enter State** |
   | --- | --- | --- |
   | `STT_HallDoor` | `Person` (BP_HallPerson, **Category** `Context`), `bOpen` (Boolean, Instance Editable) | Claude's **Get Home Door** on `Person` → **Set Open** with `bOpen` |
   | `STT_Look` | `Person` (Context), `bVisible` (Boolean), `bLightUnderDoor` (Boolean), all but the first Instance Editable | **Set Actor Hidden in Game** on `Person` with NOT `bVisible`; her door's **Light Under Door** with `bLightUnderDoor` |

   Neither one calls **Finish Task**. That's rule 2. **Compile** both.
4. **The boxes.** Click **Add State** until you have this. A box can hold smaller boxes: drag one onto another.

   | State | Its tasks | Its arrow |
   | --- | --- | --- |
   | `Home` → `Walk In` | `STT_HallDoor` (open), `STT_Look` (shown, light on), **Move To**, with **Target Actor** bound to the actor's **Go To** | **On State Completed → Next State** |
   | `Home` → `Inside` | `STT_HallDoor` (shut), `STT_Look` (hidden, light on) | none: it lasts until something happens |
   | `Peephole` → `Walk In`, `Inside` | the same two | the same |
   | `Asleep` → `Walk In`, `Inside` | the same, with the light **off** in `Inside` | the same |
   | `Hallway` → `Step Out` | `STT_HallDoor` (open), `STT_Look` (shown, light on), **Move To** Go To | **On State Completed → Next State** |
   | `Hallway` → `Stay` | `STT_HallDoor` (open), `STT_Look` (shown, light on) | none |
   | `Out` → `Leave` | `STT_HallDoor` (open), `STT_Look` (shown, light off), **Move To** Go To | **On State Completed → Next State** |
   | `Out` → `Gone` | `STT_HallDoor` (shut), `STT_Look` (hidden, light off) | none |

   To bind **Target Actor**: click the small arrow at the right end of its line, then **Actor → Go To**.

   **The five boxes that walk** (three `Walk In`, `Step Out` and `Leave`) each get an **Enter Condition**: Claude's **Not There Yet**. When she goes from her kitchen to her peephole she's inside already, so the tree skips `Walk In`, takes `Inside`, and her door stays shut.

   **Leave the outer boxes empty.** `Home`, `Peephole`, `Asleep`, `Hallway` and `Out` get no tasks of their own. A task there can send the tree back to the top, which is [a known bug](https://issues.unrealengine.com/issue/UE-384337) in Unreal 5.8 that isn't marked as fixed.
5. **The arrows that listen.** Click the box at the very top, **Root**. Under **Transitions**, press **+** five times. Each one: **Trigger: On Event**, the tag, and where to go:

   | Event tag | Go to |
   | --- | --- |
   | `Hall.Place.Home` | `Home` |
   | `Hall.Place.Asleep` | `Asleep` |
   | `Hall.Place.Out` | `Out` |
   | `Hall.Place.Peephole` | `Peephole` |
   | `Hall.Place.Hallway` | `Hallway` |

   Because they sit on **Root**, they work from every box. That's why there are only five.
6. **Compile** and **Save**. If there's a red mark, hover over it: usually a **Move To** without a target.
7. Open `BP_HallPersonAI`, click the State Tree component, and set **State Tree** to `ST_Neighbor`. If it isn't in the list, the tree has the wrong schema: make it again with the AI one.

### Part 7: Test it

Set `RealMinutesPerGameDay` to `12` in the `VersionTwo` row while you watch, check, and reimport. A day takes twelve minutes, and her trip for the paper takes about seven seconds. At `4` you'd miss it by blinking. **Set it back to `24` before you commit.**

1. Type `fa.Hall`. It prints where Doreen is and her next three times.
2. Stand at the peephole. `fa.HallGo Doreen Hallway`: her door opens, and she steps out and stands there. `fa.HallGo Doreen Home`: she walks back in, in plain sight, and it shuts behind her. Then `fa.HallGo Doreen Peephole`: the door doesn't move.
3. **A day at the peephole.** Start at 7 a.m. with no orders accepted. Write down what you see and when. Compare it with [her table](../../demo/people-at-the-door.md#doreen-4a). Do it a second day: the same order, a few minutes different.
4. **Nights:** at 11:15 p.m. the light under her door goes out.
5. **Save** while she's out on her walk, stop, **Continue**: she's still out, and she comes home at her time.
6. **See inside the tree.** Open `ST_Neighbor` while the game runs and choose the running one to debug: the active box is highlighted. For later, **Window → Debugger** in the tree's editor can record what happened and play it back.
7. **Two players:** both see her in the same place. Someone who joins while she stands in the hallway sees her standing there, not in her flat. Then with the **Bad** network profile: she may hurry a little, never jump.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| She never moves | Is the State Tree component on the **controller**? Is **Start Logic Automatically** ticked? If both are right, call **Start Logic** from the controller's **BeginPlay** |
| The door opens and she stays inside | A task called **Finish Task**, so the box ended before the walk. Rule 2 |
| She goes out and never comes home, and her door stays shut | `Walk In` needs all three tasks: the door, the look and the walk. With only the walk she's still hidden from `Gone`, and she's stuck outside |
| Her door opens for a second when nobody went through it | **Not There Yet** is missing on that `Walk In` |
| She's pushed about when her door opens | The door still blocks **Pawn** while it moves. Tell Claude |
| She walks in circles or restarts all the time | A box finished with no arrow. Rule 3 |
| She stops at the doorway | Press **P**. No green in the doorway: check **Can Ever Affect Navigation** on the door, the Cell Size, and that `Home4A_Floor` is level with the hallway floor |
| She's there in the host's window only | `BP_HallPerson` needs **Replicates** and **Replicate Movement**. Characters have both unless somebody switched them off |
| She floats or sinks | The body's Z should be minus the capsule's half height, 88 |
| Custom tasks can't find her | The variable's **Category** must be exactly `Context`, and the tree's **Context Actor Class** must be `BP_HallPerson` |

**Done when:**

- [ ] You can stand at the peephole for a day and say what Doreen does and roughly when
- [ ] The next day has the same order at slightly different times, and a reload doesn't change them
- [ ] The regulars still come, wait their turn and leave as they did before
- [ ] You can draw her tree on paper from memory
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `tools: switch on StateTree`, `art: Doreen's doorway`, `feature: the hallway keeps a timetable`, `feature: Doreen has a day you can learn from the peephole`.

---

## Week 33: Pruitt at the door, people who come in, and signs

*Ideas #271 and #165.*

**Goal:** Mr. Pruitt comes for the rent himself. The people who come in can come in. And everyone who stands in the hallway shows what they've noticed before they say it: a sniff, a glance past you, a dark peephole.

**Before you start:** weeks 31 and 32 are merged. Branch `mcp/visitors-and-signs`.

### Part 1: The visitor's tree

Everybody who knocks runs [the same chart](../../demo/people-at-the-door.md#the-visitors-state-chart). It replaces the enum from week 15.

1. Ask Claude first, because `BP_Visitor` changes its parent:

   > Build week 33 of docs/guides/build-weeks, part 1. Make BP_Visitor a child of BP_HallPerson, keeping its looks, and give it the same AI controller with a tree picked per class. Write the tasks its chart needs as Blueprint-friendly C++ tasks. Two of them finish, when the walk is over: Walk To Spot (to the door, or to the row's IfBusy place when somebody is there) and Walk Off, both with Allow Partial Path off. The other three never finish and only send the tree an event: Wait For Turn, Knock (steps up to the door if they aren't at it yet, then plays PlanKnocks' cues) and Play Scene Or Trade (sends Hall.Business.Done when the scene or the sale is over). The events, which you declare: Hall.Door.Free, Hall.Door.Opened, Hall.Door.GiveUp, Hall.Business.Done, Hall.Business.ComeIn. Doreen will use the same tree: for her, Walk To Spot first shows her and opens her door, and shuts it behind her, and Walk Off ends at Spot_NeighborDoor. While she's visiting, hold her Hall.Place events, and send her the newest one when the visit is over. Plan DT_HallVisits with PlanVisits for the causes that exist now, StoryDay and RentDue, checking the scene in Plays can still play before planning. Never count these visits for heat. Let me draw ST_Visitor myself, then remove the old enum once it matches. Add fa.Visit with a DT_HallVisits row.

2. Make `ST_Visitor` in `Economy/`, with the same schema and classes as Doreen's. Draw it:

   | State | Its task | Its arrows |
   | --- | --- | --- |
   | `Walking In` | Walk To Spot | **On State Completed** → **Next Selectable State** |
   | `Knocking` | Knock | **On Event** `Hall.Door.Opened` → `At The Door`. **On Event** `Hall.Door.GiveUp` → `Walking Off` |
   | `Waiting` | Wait For Turn | **On Event** `Hall.Door.Free` → `Knocking`. **On Event** `Hall.Door.GiveUp` → `Walking Off` |
   | `At The Door` | Play Scene Or Trade | **On Event** `Hall.Business.ComeIn` → `Inside`. **On Event** `Hall.Business.Done` → `Walking Off` |
   | `Inside` | Play Scene Or Trade, with **Inside** ticked | **On Event** `Hall.Business.Done` → `Walking Off` |
   | `Walking Off` | Walk Off | **On State Completed** → **Tree Succeeded** |

   Add an **Enter Condition** to `Knocking`: the door is free (Claude's condition). Then keep the boxes in this order. **Next Selectable State** tries the ones under `Walking In` from the top: `Knocking` if the door's free, and `Waiting` if it isn't. A plain arrow to `Knocking` would fail as soon as somebody's in front. That's rule 4.

   `Knocking`, `Waiting`, `At The Door` and `Inside` have no arrow for **On State Completed**, because their tasks never finish. If one ever does, the visitor starts again from the stairs: rule 3.
3. **Doreen visits with the same tree.** In `ST_Neighbor`, add a state `Visiting You`, set its **Type** to **Linked Asset** and **Linked Asset** to `ST_Visitor`. Add a sixth arrow on **Root**: `Hall.Visit` → `Visiting You`. Give the state an arrow of its own: **On State Completed** → `Home`.
4. Pick `ST_Visitor` for `BP_Visitor`'s tree, as Claude's notes say.

### Part 2: Dress the new people

Make a child of `BP_Visitor` for each one who isn't a customer, in `Characters/Visitors`: `BP_Visitor_Pruitt`, `BP_Visitor_Varga`, `BP_Visitor_Sal`, `BP_Visitor_Coombs`, and `BP_Visitor_Mitch`. The bodies, heads and what each one carries are in [the people's table](../../../SourceArt/later-models.md#the-people-at-the-door). Give each coat its own color. Lawsuit the dog is one static mesh at Mr. Pruitt's feet.

Only Mr. Pruitt is used this week. Dressing all five in one go takes an evening, and the next five weeks each need one of them.

### Part 3: Take the chain off

Nobody can come in while the chain is on, and until now it always was.

1. Open `BP_FrontDoor`. Click **bChained** and set **Replication** to **RepNotify**. In `OnRep_bChained`, hide `Chain` when it's off, and call the same function **OnRep_bOpen** calls, so an open door swings the rest of the way.
2. Make `BP_ChainSpot` in `Environment/Studio`, built like [the peephole's spot](#part-2-the-peephole): a **Box Collision** as the root, **Box Extent** 8, 4, 6, that blocks only **Visibility**, the interface **BPI_Usable**, and an **Instance Editable** variable `Door`.
3. **Get Use Prompt:** **Action** `Interact`, **Verb** `Take the chain off` when `Door`'s **bChained** is on, `Put the chain on` when it isn't. **Can Use Now** is off while the door is open with the chain off: shut it first.
4. **On Used** → **Switch on Name** → `Interact` → on `Door`, **Set w/ Notify bChained** to its opposite.
5. Place it in `L_Studio` at about -158, -245, 142, where the chain meets the frame, and set `Door`.
6. **Sales still happen through the gap.** Ask Claude to refuse a sale while the chain is off, with the reason `Chain on first`, unless you'd rather allow it. Kai's `Kai_WantsIn` scene is the one that asks to come in.

### Part 4: The rent, by hand

1. Ask Claude:

   > Part 4. In version two, rent day works as docs/demo/people-at-the-door.md says: Pruitt_Rent brings Mr. Pruitt between 4:15 and 4:35 p.m., and Visitor.Arrived.Pruitt plays Pruitt_FirstRent or Pruitt_FirstShort by Cash.Enough.Rent and Cash.Short.Rent, read once when he arrives. (Pay {Rent}) takes the rent from the jar then, as one save action, and midnight takes nothing more. Nobody opens: he leaves, and midnight takes it as before. The first time he comes with smell in the hallway, add LandlordSmellsGrow once for that visit, through Get Room Readings. Rent.Late with a short jar: version two's preset evicts at midnight as version one does (EvictionDaysLate is 0), so tell me if his line about the grace day would be a lie, and propose the smallest fix.

2. Read what Claude says about the last part carefully. His line promises a day of grace. The rule must match what he says. Either `EvictionDaysLate` in the `VersionTwo` row goes up, or that scene waits for a preset with a grace day. That's your choice as the director. The recommendation: let `VersionTwo` have the grace that `FullDemo` has, `3`.

### Part 5: Signs

1. **One task for all of them.** Ask Claude:

   > Part 5: signs, as docs/demo/people-at-the-door.md says. A StateTree task STT_ShowSign that asks React for the sign that applies now, with the scene from Get Room Readings, who else is waiting and whether a deputy is on the floor; sets the person's replicated Gesture to the reaction's Action; shows its Caption to players near the door or at the peephole; says its Says line when the door is open; and remembers it's done for this visit. Never finish the task. On BP_HallPerson give me an On Gesture event with the gesture's name, on every PC. Send DarkensPeephole to Doreen's door as Eye Dark, and OpensOnChain as Set Open to a crack.

2. In `ST_Visitor`, add `STT_ShowSign` to `Waiting`, `Knocking`, `At The Door` and `Inside`. In `ST_Neighbor`, add it to every state except `Asleep` and `Out`.
3. **Six gestures in gray box.** In `BP_HallPerson`, on **On Gesture**, a **Switch on Name**. Each one is a **Timeline** of about a second that turns or moves `Head` or `Body` and comes back:

   | Gesture | Do this |
   | --- | --- |
   | `ChecksWatch` | Turn the head down 25 degrees and left 20, hold half a second |
   | `SniffsAir` | Lift the head 8 degrees twice, quickly |
   | `LooksPastYou` | Turn the head 25 degrees to one side, hold a whole second, turn back slowly |
   | `CoversNose` | There are no hands yet: turn the head away 35 degrees and down 10, hold a second and a half |
   | `DarkensPeephole` | Nothing on the body: **Eye Dark** on her door |
   | `OpensOnChain` | Nothing on the body: her door opens a crack |

   Leave the other gestures out: the **Default** pin does nothing. There are 24 in all, and these six are the ones you'll see most. The [ready-made motions](../../animation/README.md) have more.
4. **Reaction signs reach a player who can't hear.** Every sign has either a look or a caption, and the ones that matter have both.

### Part 6: Test it

1. `fa.Visit Pruitt_Rent`. Two flat knocks. The peephole shows him, his book and the dog. Open: he asks for the rent. Pay. The jar drops now, and at midnight nothing more is taken.
2. Again, and don't open. He goes away. At midnight the rent is taken, as it always was.
3. Closet open and a flowering plant in it: the dog sniffs, he says his line about the smell, and the readout shows `LandlordSmellsGrow` once.
4. **Doreen's welcome.** Day 3 at about 5:20 p.m., or `fa.Visit Doreen_Welcome`. Her door opens, and she crosses the hallway with a plate and knocks three times. You get three things to say. Play the friendly one. `fa.StoryFlag` lists `Story.Doreen.Friendly`. In another run, say good night: `Story.Doreen.Cold`. In a third, keep her talking past a quarter to six, when she's due at her peephole: she finishes the visit first.
5. **Evening, at the peephole.** Kai knocks. The light in Doreen's peephole goes dark for as long as he stands there. She counts.
6. Two customers at once: her door opens a crack.
7. **Lenny on a smelly evening:** he sniffs, pleased. **Nadia:** turns her nose away, and says so when you open.
8. **The chain.** Take it off, open the door: it swings all the way. Shut it, put the chain on: it stops at the gap again.
9. **Two players:** one at the peephole, one at the door. Both see the same signs. A player who joins while somebody waits sees them where they really are.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Nobody knocks any more | `BP_Visitor` has no tree picked, or its controller isn't `BP_HallPersonAI`. Use `fa.Hall` to see who thinks they're on the way |
| Somebody knocks while another stands at the door | The enter condition on `Knocking` is missing |
| With the door busy, the second visitor starts again from the stairs | `Walking In` has a plain arrow to `Knocking`. It must be **Next Selectable State**, with `Waiting` below `Knocking` |
| A visitor walks in, talks, and appears at the stairs again | Play Scene Or Trade finished instead of sending `Hall.Business.Done`. Tell Claude |
| A visitor walks through the wall into your room | The spot's in the wrong place, or Walk To Spot settles for the nearest point it can reach. Ask Claude to check that **Allow Partial Path** is off in it |
| The same sniff again and again | The sign isn't remembered per visit. Tell Claude |
| Doreen knocks and then vanishes | `Visiting You` ended without its arrow to `Home` |
| Doreen knocks and nobody's there | She's still hidden from `Inside`. Walk To Spot has to show her first |
| She breaks off in the middle of a sentence and goes home | A `Hall.Place` event wasn't held back during the visit. Tell Claude |
| Rent is taken twice | Paying at the door and midnight both ran. Tell Claude: it's one bill, and it's paid once |
| Linked Asset doesn't list `ST_Visitor` | The two trees have different schemas or context classes. Both need `BP_HallPerson` and `BP_HallPersonAI` |

**Done when:**

- [ ] Mr. Pruitt collects the rent at the door, and not opening is never worse than before
- [ ] What he says about being late is what the rules do
- [ ] Doreen's first visit decides whether she's friendly or cold, and it's saved
- [ ] With the closet open and no filter, someone gives you a sign
- [ ] The old enum is gone, and the regulars still sell exactly as before: `bash Tools/replay-session.sh` agrees with a day you played
- [ ] It passes [every feature's network check](README.md#every-features-network-check)

**Commits:** `feature: everyone at the door runs one chart`, `feature: take the chain off`, `art: the landlord, the inspector, the plumber and the deputy in gray boxes`, `feature: the landlord comes for the rent`, `feature: visitors show what they've noticed`. Then tick **Weeks 30 to 33** on the [roadmap](../../roadmap.md).

---

[← Weeks 27 to 29](weeks-27-29.md) · [Build weeks](README.md) · [Weeks 34 to 38: close calls and the knock →](weeks-34-38.md)
