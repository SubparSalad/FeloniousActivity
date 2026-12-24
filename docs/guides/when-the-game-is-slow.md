# When the game is slow

[Measuring speed](measuring-speed.md) tells you *that* the game is slow. This page finds *what* is slow, in the one-room demo, and what to do about it. Start here when a line there has a ✗, or when the room feels sticky.

You don't need to understand graphics for this. The method is always the same: switch one thing off, see if the number moves, switch it back on.

**You need:** a test build ([Making a build, Part 2](making-a-build.md#part-2-a-test-build-for-yourself)). A build for somebody else has no console, so it can't be used here. **Time:** half an hour to find the slow thing.

> **Written ahead, not yet tried in Unreal.** The commands and names come from Epic's pages, most of them for 5.9. [What's confirmed and what isn't](#whats-confirmed-and-what-isnt) says which. If you see something different, tell Claude what you see and fix this page together.

| What you see | Go to |
| --- | --- |
| It's slow and I don't know why | [Step 1](#step-1-rule-out-the-false-alarms), then the steps in order |
| I know it's the graphics card | [Step 3](#step-3-switch-things-off-one-at-a-time) |
| I know it's the processor (**Game**) | [Blueprints and the simulation](#blueprints-and-the-simulation) |
| It's fast, but it jerks or freezes now and then | [Jerks and freezes](#jerks-and-freezes) |
| It got slow when I opened the phone or another screen | [The screens](#the-screens) |
| I tried everything here | [Record it with Unreal Insights](#record-it-with-unreal-insights) |

**The one rule:** count in milliseconds (ms), not frames per second. A thing that takes 2 ms always takes 2 ms, but it looks like 40 fps when the game is fast and 5 fps when it's slow. You have 12.5 ms for a whole frame ([the targets](builds-and-releases.md#speed)).

## Step 1: Rule out the false alarms

Five things that look like a slow game and aren't.

1. **Close the editor and the browser.** Both use the graphics card.
2. **Start the test build.** In the terminal (**Windows key**, type `konsole`, press **Enter**), with your own folder's name:

   ```fish
   ~/Dev/Builds/test-2027-03-14-1530/Linux/FeloniousActivity.sh
   ```

3. **Open the console:** press the key left of **1** (`` ` ``). Type each of these and press **Enter** after it. You'll have to open the console again for each one:

   | Type | What it does |
   | --- | --- |
   | `r.SetRes 1920x1080f` | The size every target is for |
   | `scalability 2` | High quality |
   | `r.ScreenPercentage 100` | Draws every pixel. `scalability 2` probably lowers this to 87 by itself, so always type it **after** that one |
   | `r.VSync 0` | Stops the game waiting for your screen |
   | `t.MaxFPS 0` | No speed limit |
   | `stat unit` | Shows the numbers, at the top right |

4. **Exactly 60, or exactly your screen's number?** That's a limit, not slowness. Type `r.VSync 0` and `t.MaxFPS 0` again.
5. **Slow only in the first minutes of a new build?** Unreal is still preparing shaders. Walk around for two minutes, then look again.

**Slow only in the editor?** Then there may be nothing to fix. The editor draws itself as well as the game. Only a build counts.

**The console is safe to play with.** Quit the build and start it again, and what you typed is forgotten. At most the window keeps its size. So you can't break anything here.

## Step 2: Which of the three is slow?

Stand in the slowest of [the three spots](measuring-speed.md#the-three-spots). Don't move the mouse. Wait ten seconds, then read `stat unit`:

| The number closest to **Frame** | Means | Go to |
| --- | --- | --- |
| **GPU** | The graphics card can't keep up | [Step 3](#step-3-switch-things-off-one-at-a-time) |
| **Game** | The game's own logic is slow. Over 5 ms is too much for one room | [Blueprints and the simulation](#blueprints-and-the-simulation) |
| **Draw** | Working out what to draw | See below |

**Draw and GPU are nearly the same?** Believe **GPU**. Unreal can count the time Draw spends waiting for the graphics card as Draw's own ([a bug Epic has noted](https://forums.unrealengine.com/t/enabling-stats-causes-wait-for-gpu-to-be-counted-as-renderthread-time/2671875)).

**Draw really is the biggest by far?** That means too many separate things to draw, and this room has too few for that. Tell Claude the four numbers.

**Not sure it's the graphics card?** Type `r.ScreenPercentage 50`. The picture gets softer, with a quarter of the pixels. If **Frame** drops a lot, it's the graphics card. If it hardly moves, it's **Game** or **Draw**. Put it back with `r.ScreenPercentage 100`.

## Step 3: Switch things off, one at a time

This is the heart of the page. It works even if Unreal's own lists don't.

1. Stand in the slow spot. For the sun, it has to be day: type `fa.Time 12 0`.
2. Write down **GPU** from `stat unit`. Say it's 15.0.
3. Type the first command in the table. Wait five seconds, because the light needs a moment to settle. Write down **GPU** again. Say it's 10.5.
4. The difference, 4.5 ms, is about what that thing costs.
5. Type the same command with `2` at the end instead of `0`. That means *back to normal*. Check that **GPU** returns to the first number.
6. Do the next row.

| Type | What goes away in this room | Costs a lot? Go to |
| --- | --- | --- |
| `ShowFlag.LumenGlobalIllumination 0` | Light bouncing off walls. Corners go dark | [Bounced light](#bounced-light) |
| `ShowFlag.LumenReflections 0` | Reflections in shiny things | [Bounced light](#bounced-light) |
| `ShowFlag.DynamicShadows 0` | Every shadow | [Shadows](#shadows-the-lamps-the-sun-and-the-plant) |
| `ShowFlag.DirectionalLights 0` | The sun and its shadow | [Shadows](#shadows-the-lamps-the-sun-and-the-plant) |
| `ShowFlag.PointLights 0` | The bulb and its shadow | [Shadows](#shadows-the-lamps-the-sun-and-the-plant) |
| `ShowFlag.RectLights 0` | The closet lamp, the window light and the hallway tubes, all at once | [Shadows](#shadows-the-lamps-the-sun-and-the-plant) |
| `ShowFlag.Translucency 0` | Everything see-through: dust, water, the puddle, bags and jars | [Dust and water](#dust-and-water) |
| `ShowFlag.Bloom 0` | The haze around the lamp | Turn its **Intensity** down in `Exposure`, but it's rarely this |

**How to read your list:**

- **Start with the biggest number.** Leave everything under 0.5 ms alone, however easy it looks. That's our own rule of thumb, not Epic's.
- **The numbers don't add up to the total.** Bounced light also gets cheaper with fewer lamps, so some of it is counted twice.
- **Nothing stands out?** Then it's the number of pixels. Go to [Resolution and TSR](#resolution-and-tsr).

### Ask Unreal for its own list

`stat gpu` shows the same thing from Unreal's side: a list of jobs with their times. Type it in the console, read it, and type it again to turn it off.

Since 5.6 there are two lists, **Graphics** and **Compute**. They run at the same time, so don't add them together. The rows that matter here, though the exact names may differ a little:

| Row | Is |
| --- | --- |
| **Lumen Scene Lighting**, **Lumen Screen Probe Gather**, **Lumen Reflections** | [Bounced light](#bounced-light). Together 4 ms or less |
| **Shadow Depths** | [Shadows](#shadows-the-lamps-the-sun-and-the-plant) being redrawn |
| **Translucency** | [Dust and water](#dust-and-water) |
| **TSR** or **Temporal Super Resolution** | [The upscaler](#resolution-and-tsr) |

**All zeros, or an empty list?** Don't lose an evening on it. People on Linux reported zeros from Unreal's other list, `ProfileGPU`, up to 5.5, while `stat gpu` worked on one Radeon card. Epic rebuilt both in 5.6, and nobody has confirmed 5.9 on Linux. The switching-off table above only needs `stat unit`.

**Want more detail?** Type `ProfileGPU` once. No window opens: it writes a long table into the log. Quit the game and ask Claude, with your own folder's name:

> I typed ProfileGPU in my test build. Read ~/Dev/Builds/test-2027-03-14-1530/Linux/FeloniousActivity/Saved/Logs/FeloniousActivity.log, find the GPU table, and tell me the three things that cost the most in plain words. If the times are all zero, say so.

## Fix it: one thing at a time

For every fix: change **one** thing, save, make a new test build, stand in the same spot, and read the same number. Keep it only if the number moved **and** the room still looks right. If not, undo it.

A quick try in the editor's **Play** tells you whether a fix helps at all. The build tells you how much.

### Shadows: the lamps, the sun and the plant

Unreal stores each lamp's shadows and only redraws the parts where something moved. So a still room is cheap, and three things in this room can spoil that.

**The lamps.** Five lights cast shadows, besides the sun. Which ones to turn off first is in [Lighting the studio](../level/room-lighting.md#what-it-costs): start with the hallway tubes. Never turn off the closet lamp's: the leaf shadows on the soil are part of the picture.

**The sun.** Whenever a light turns, all its stored shadows are thrown away. `BP_DayNight` turns the sun twice a second.

1. Type `stat unitgraph`. A moving graph appears.
2. Type `fa.Time 12 0` and watch for ten seconds. Then type `fa.Time 22 0`, when the sun stands still, and watch again.
3. **A spike twice a second at noon that's gone at night?** It's the sun. Close the game and open the editor:
   1. Press **Ctrl+Space**, go to `FeloniousActivity/Environment/Studio` and double-click `BP_DayNight`.
   2. In the **Event Graph**, find **Set Timer by Event**. Change **Time** from `0.5` to `1`.
   3. Click **Compile**, then **Save**.
4. Look at the patch of sun on the floor while you play. If it now jumps, go back to `0.5`.

**The plant.** The leaves droop by a trick called *World Position Offset*: the graphics card moves them, not the game. Epic says anything that uses it gets its shadow redrawn **every frame**, even when it's standing still. One plant is small, so measure before you change anything:

1. In a test build with a big plant, stand in the closet doorway and write down **Shadow Depths** from `stat gpu`, and **GPU** from `stat unit`.
2. Open the editor. **Ctrl+Space** → `FeloniousActivity/Growing` → double-click `BP_Plant`.
3. In the **Components** list on the left, click `PlantMesh`.
4. In **Details** on the right, type `invalidation` in the search box. **Shadow Cache Invalidation Behavior** appears. Change it from **Auto** to **Rigid**.
5. **Compile**, **Save**, make a new test build and measure again.
6. **Then check the shadow.** Let the plant dry out until it hangs. With Rigid, the shadow is redrawn when the plant grows, but it can be late when the leaves only droop. If you notice it, put **Auto** back.
7. **No difference?** Put **Auto** back too. Since 5.7 Unreal treats the sun's shadows differently, and some people saw no change from this setting.

**The plant's shape isn't the problem.** The ripe plant has 5,312 triangles, and all 46 gray-box models together have about 21,000. Your card draws millions. Don't make the leaves simpler to save time.

**Still slow?** Ask Claude about switching on **Nanite** for the models. Epic recommends it with these shadows, even for simple shapes. The plant needs care, because its leaves move.

### Bounced light

This is Lumen, and it's probably the most expensive thing in the room. That's fine up to 4 ms.

1. **Check the quality.** The target is for High, which is `scalability 2`. Epic quality (`3`) is made for 30 fps and costs about twice as much.
2. **Try the cheaper way of following light.** Your card can trace light with special hardware, which looks better and costs more. In the console, type `r.Lumen.HardwareRayTracing 0`, wait ten seconds, and read **GPU**. Type `r.Lumen.HardwareRayTracing 1` and read it again.
   - **Same number both times?** You already use the cheap way. Skip to 3.
   - **`0` is faster, and the room looks the same?** Make it permanent. In the editor: **Edit → Project Settings…**, on the left under **Engine** click **Rendering**, type `hardware ray` in the search box, and untick **Use Hardware Ray Tracing when available**. Restart the editor. Then walk through [the whole day](../level/room-lighting.md#part-6-walk-through-a-day) once and look for light leaking in at the corners.
3. **Keep things dull.** Unreal follows extra rays for every surface with a **Roughness** under 0.4. The walls are at 0.9, so they're free of that. The water is at 0.08 and small, which is fine. If **Lumen Reflections** is high, look for something big and shiny you added lately.

**Don't fix this by turning Lumen off.** The player reads the plant by its light ([why](../demo/settings-and-accessibility.md#quality-presets-version-6)). Cheaper light for slower PCs is version 6's job.

### Dust and water

See-through things are drawn on top of each other, and each layer costs again. Sixty specks of dust are nothing. One big puff in front of your nose is a lot.

1. **Is it the dust?** In the editor, open `BP_GrowLamp`, click the dust in **Components**, and in **Details** untick **Visible**. Make a test build and compare. Tick it again afterwards.
2. **It is?** Open `NS_LampDust`, click **Spawn Rate** and halve it: `4` instead of `8`. More in [Effects for the studio](../level/room-effects.md#what-it-costs).
3. **It isn't?** Look at how much of the screen the see-through things fill. The puddle and the jars are small unless your face is in them. Measure standing up, not lying in the puddle.
4. **To see it in color:** in the editor's viewport, click the button that says **Lit** and choose **Optimization Viewmodes → Shader Complexity** (or press **Alt+8**). Green is cheap, red is expensive, white is worst. A small white spot is fine. **Alt+4** goes back.

### The screens

A still screen should cost almost nothing.

1. Stand still with nothing open. Write down **Game** and **Frame** from `stat unit`.
2. Open the phone and read them again. Do the same for the scale, the price and the day's summary.
3. **Did one jump by more than 1 ms?** The usual reason is a **binding**: a text that asks *what should I say?* again every frame. To find it, in the editor:
   1. **Ctrl+Space** → `FeloniousActivity/UI`, and double-click that screen, such as `WBP_Phone`.
   2. In the **Hierarchy** on the left, click each text, bar and picture in turn.
   3. In **Details**, look at the small dropdown beside its value. If it says **Bind**, it's fine. If it shows a function's name, that's one.
   4. Click the dropdown and choose **Remove Binding**.
   5. Tell Claude: *"I removed the binding on `Words` in WBP_PhoneBubble. Set it from an event when the text changes instead."*
4. **No bindings?** Click **Graph** at the top right and look for **Event Tick** with something wired to it. That runs every frame too. Hand it to Claude the same way.

**The look-at prompt** runs ten times a second and only touches the screen when something changed ([steps 10 and 11](demo-screens/room-hud.md#part-4-put-it-on-the-screen)). If you skipped those two steps, do them now.

### Blueprints and the simulation

The simulation is almost certainly innocent. Without Unreal, on a cloud machine, a *thousand* plants took under 0.2 ms for an in-game hour, and three hundred customers 0.26 ms for a whole day. You have one plant and three customers. What gets slow is the wiring around it.

This is everything that should be running by itself:

| What | How often | Where |
| --- | --- | --- |
| The look-at prompt | 10 times a second | `BP_PlayerController` |
| The wall clock's hands | 4 times a second | `BP_WallClock` |
| The sun and the window | 2 times a second | `BP_DayNight` |
| Orders and customers | Once a second | `BP_GameState` |
| The plant | Once an in-game hour, which is 37.5 seconds | `BP_Plant` |

**Anything that runs every frame is a suspect,** and [our Blueprints shouldn't do it](blueprint-or-cpp.md#the-rules-our-blueprints-follow). Find them:

1. In the editor, click **Tools** at the top, then **Find in Blueprints**.
2. Type `Event Tick` and press **Enter**.
3. Double-click each result. **A gray, see-through Event Tick with nothing wired to it costs nothing.** Unreal puts one in every new Blueprint. A solid one with a wire coming out is what you're looking for.
4. Ask Claude:

   > BP_FrontDoor does something on Event Tick. Tell me what, and move it to a timer or to an event that fires when it's needed. CLAUDE.md says things update every 1 to 10 seconds, never every frame.

**Nothing on Event Tick?** Type `stat game` in the test build for a list of what the game's logic spends its time on, then `dumpticks`, which writes everything that runs every frame into the log. Quit, and ask Claude to read the log.

**Is it the simulation's own sums?** `bash Tools/sim-speed.sh --time` shows how many milliseconds each part takes with 600 customers and 200 plants, without Unreal ([how to read it](simulation-speed.md#how-long-is-that-really)). If those are small, it's a Blueprint.

**Slow only with two players?** Try it with two real builds before you worry. In the editor, one PC is playing both.

### Resolution and TSR

If nothing stood out in step 3, it's simply a lot of pixels. The game can draw fewer and let **TSR**, Unreal's own upscaler, fill in the rest. It's already on. Don't look for FSR or DLSS: [neither works here](../demo/settings-and-accessibility.md#fsr-doesnt-work-here-use-tsr).

1. Type `r.ScreenPercentage 75`. Read **GPU** and look at the leaves and the dust.
2. Go down to `67` if you need to. **Never under `50`:** Epic says that's only for screens bigger than 4K.

**This isn't a fix on your PC.** Your card is faster than most players'. If the room only reaches 80 fps at 67, a player with an older card has nowhere left to go, so find the slow thing first. Players get this as **Render scale** in the game's Settings, from build week 23.

TSR has a cost of its own, about 0.8 ms in one of Epic's examples. That's normal.

## Jerks and freezes

The average is fine, but something sticks. **When** it happens is the clue. Type `stat unitgraph` and play until you can say which row it is:

| It happens | It's probably | Do this |
| --- | --- | --- |
| The first time you see something, never again | Shaders being prepared | [See below](#the-first-time-only) |
| Twice a second, by day | The sun moving | [The sun](#shadows-the-lamps-the-sun-and-the-plant) |
| About every 37 seconds | The in-game hour: the plant, orders and everything else that rings on the hour | Type `fa.SkipHours 1` a few times. If each one jerks, tell Claude: *"The hour makes the game stick. Find out what runs on On Hour Passed and which part is slow."* |
| When you sell, water, bag or sleep | Saving, or a sound or model loading at that moment | Tell Claude which one, and [record it](#record-it-with-unreal-insights) |
| When a screen opens | The screen being built from nothing | Tell Claude which screen. It can be made once and hidden |
| At no moment you can name | Something outside the game | Close everything, restart the PC, try again. Then [record it](#record-it-with-unreal-insights) |

### The first time only

Your PC remembers shaders it has made, so you'll stop seeing this long before a tester does. To feel a first start again, tell the graphics driver to forget, with your own folder's name:

```fish
cd ~/Dev/FeloniousActivity
MESA_SHADER_CACHE_DISABLE=true python3 Tools/measure-speed.py ~/Dev/Builds/test-2027-03-14-1530
```

It only counts for this one start and deletes nothing. It's a little harsher than a real first start. Record the first minute, from waking up to opening the closet. **A freeze over 100 ms?** Note what you were looking at, and tell Claude: *"The first time I see the water it freezes for 180 ms with an empty shader cache. Can we load it before the player can move?"*

## Record it with Unreal Insights

Insights is a separate program that comes with Unreal. It writes down everything the game did, frame by frame. Use it when the steps above didn't find it, above all for freezes.

### Make the recording

1. Start the test build and go to the slow spot, or get ready to do the slow thing.
2. Open the console, type `Trace.File` and press **Enter**. Nothing visible happens.
3. Do the slow thing. Half a minute is plenty. Long recordings get huge.
4. Open the console, type `Trace.Stop`, press **Enter**, and quit.
5. In **Dolphin**, go to **Home**, `Dev`, `Builds`, your `test-…` folder, `Linux`, `FeloniousActivity`, `Saved`, `Profiling`. There's a file ending in `.utrace`.

**No such folder?** Look at the end of the game's log, or ask Claude: *"Trace.File in my test build made no .utrace file where I expected. Read the log and find it."*

### Let Claude read it

The quickest way. In Claude Code on your PC, with your own folder's name:

> The game froze when I sold a bag. The recording is the newest .utrace file under ~/Dev/Builds/test-2027-03-14-1530/Linux/FeloniousActivity/Saved/Profiling. Use UnrealInsights in ~/UnrealEngine/5.9/Engine/Binaries/Linux with -OpenTraceFile, -NoUI, -AutoQuit and -ExecOnAnalysisCompleteCmd to export the timer statistics to a file, and tell me in plain words what took the longest. If the export makes no file, say so and I'll open it by hand.

### Or look yourself

1. In the terminal:

   ```fish
   SDL_VIDEODRIVER=x11 ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealInsights
   ```

   The first part is for the same reason as in the editor: [mouse clicks](unreal-on-linux.md#the-editor-runs-in-x11-mode).
2. Click the small arrow beside **Open Trace**, then **Open File**, and choose your `.utrace` file. A second window opens.
3. **Along the top is one bar for each frame.** The taller the bar, the slower the frame. Click the tallest.
4. **In the middle is what happened,** as rows of colored blocks. Turn the mouse wheel to zoom in on that moment. Longer blocks took longer. Blocks underneath are parts of the one above.
5. **Drag across the timeline** above the blocks, from the start of the slow moment to its end.
6. **On the side is a tab called Timers.** It now lists only that moment. Right-click the header of the **Incl** column and choose **Sort Descending**. The first names are the big jobs, which always look guilty. Go down until you see a name you know: a Blueprint of yours, `Slate` (screens), `Niagara` (dust), `Lumen` or `Shadow`.
7. Press **Print Screen** and give Claude the picture.

**"No such file or directory"?** Your copy of Unreal came without Insights. In the editor, try **Tools → Unreal Insights → Run Unreal Insights**, which tries to make it first. If that does nothing, ask Claude to build it.

## Write it down

A fix nobody can check gets undone by accident. For each one, note the spot and both numbers, and put them in the commit:

```text
performance: closet spot from 14.1 to 11.8 ms, hallway tube B no longer casts shadows
```

If you didn't fix it, open an issue on GitHub with the spot, the numbers from step 3 and what you tried.

## If it doesn't work

| You see | Try |
| --- | --- |
| The console doesn't open | It's a Shipping build, or the game hasn't been clicked yet. Click in it, then press the key left of **1** |
| *Command not recognized* | Check the spelling. Still? Tell Claude the command: names change between versions |
| Something stays switched off | Type the same command with `2`. Or quit and start again |
| **GPU** shows 0 in `stat unit` | Judge by **Frame** instead. It works the same way, as long as nothing limits the speed |
| The numbers jump around | Stand still and wait ten seconds. Read the middle of the range, three times |
| A fix helped in the editor but not in the build | Believe the build |
| It got slower after a system update | Your graphics driver changed. Epic asks for RADV 24.2.8 or newer and recommends 25. Type `vulkaninfo --summary` and look for **driverInfo**. [Rolling back](project-setup.md#habits-that-keep-linux-stable) is the quick test |

**Done when:**

- [ ] You can say in one sentence what costs the most in your slowest spot, with its milliseconds
- [ ] The spot has a new recording from [Measuring speed](measuring-speed.md#a-real-measurement), and every line has a ✓, or there's an issue for it
- [ ] The commit has the number before and after

## What's confirmed and what isn't

Checked on 22 December 2026, mostly on stored copies of the pages. Epic hardly writes about profiling on Linux at all, so the last group matters.

**On an Epic page for 5.9:**

| Fact | Page |
| --- | --- |
| `stat unit`, `stat unitgraph`, `stat gpu`, `stat game`, `dumpticks` | [Stat commands](https://dev.epicgames.com/documentation/unreal-engine/stat-commands-in-unreal-engine?lang=en-US) |
| Lumen's three parts, 4 ms at High and 8 at Epic, tracing without the hardware is fastest, extra rays under 0.4 roughness | [Lumen performance guide](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine?lang=en-US) |
| A light that turns, and anything with World Position Offset, has its shadows redrawn. Nanite is recommended even for simple shapes. `stat gpu` can be unreliable | [Virtual shadow maps](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine) |
| What Rigid does | [Shadow Cache Invalidation Behavior](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/EShadowCacheInvalidationBehavior) |
| TSR runs on Linux with Vulkan, and 50% is the floor | [Temporal Super Resolution](https://dev.epicgames.com/documentation/unreal-engine/temporal-super-resolution-in-unreal-engine) |
| Screens should change on events, not bindings or Tick | [UMG best practices](https://dev.epicgames.com/documentation/unreal-engine/umg-best-practices-in-unreal-engine) |
| `Trace.File`, `Trace.Stop`, and the `Saved/Profiling` folder | [Insights reference](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-insights-reference-in-unreal-engine-5) |
| Opening a recording, the Timers list, and exporting without a window | [Session browser](https://dev.epicgames.com/documentation/unreal-engine/unreal-insights-session-browser-for-unreal-engine), [Timers](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-the-timers-and-counters-tabs-in-unreal-insights-for-unreal-engine) |
| Something new on the screen can cause a hitch of 100 ms or more | [Shader compilation](https://dev.epicgames.com/documentation/unreal-engine/avoiding-runtime-shader-compilation-in-unreal-engine?lang=en-US) |
| The RADV driver versions | [Linux requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine) |

**Only on older pages, or from other people:**

| Fact | Where from |
| --- | --- |
| Switching things off with `ShowFlag.` | Epic's page for [4.27](https://docs.unrealengine.com/4.27/TestingAndOptimization/PerformanceAndProfiling/Overview). The names are on a [5.8 page](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Engine/FEngineShowFlags?lang=en-US), except Translucency, which is in [5.9's menu](https://dev.epicgames.com/documentation/unreal-engine/viewport-show-flags-in-unreal-engine?lang=en-US). That `2` means normal is from a [list of UE5 commands](https://ue5consolecommands.com/command/showflag-selection/) |
| Quality levels also change the resolution, 87% at High | [Forum, 2025](https://forums.unrealengine.com/t/screen-percentage-settings-are-still-impossible-to-understand/2245536) |
| `ProfileGPU` only writes to the log since 5.6, and `stat gpu` has two lists | [Tom Looman](https://tomlooman.com/unreal-engine-5-6-performance-highlights/), [kta552](https://zenn.dev/kta552/articles/ue-profile-2-0-how-to-use?locale=en) |
| Zeros from `ProfileGPU` on Linux in 5.4 and 5.5, with `stat gpu` working on an RX 7800 XT | Forum: [one](https://forums.unrealengine.com/t/bug-profilegpu-not-working-on-linux/2433679), [two](https://forums.unrealengine.com/t/gpu-profiler-doesnt-show-anything/2037268) |
| The sun's shadows work differently since 5.7 | [Epic's answer on the forum](https://forums.unrealengine.com/t/constant-invalidation-of-vsm-dynamic-shadows-in-5-7-0/2686534) |
| `MESA_SHADER_CACHE_DISABLE` | [Mesa's own list](https://docs.mesa3d.org/envvars) |
| Alt+8 and Alt+4 | Epic's page for [5.8](https://dev.epicgames.com/documentation/unreal-engine/viewport-modes-in-unreal-engine?lang=en-US) |

**Not confirmed anywhere:**

- **That `stat gpu` and `ProfileGPU` show real times on Linux in 5.9.** Step 3 is built so you don't need them.
- **That Epic's Linux download includes Unreal Insights,** or that it runs well on KDE. Epic's page only shows how to build it on Linux.
- **`r.Lumen.HardwareRayTracing`, `r.VSync` and `t.MaxFPS`** are from memory. Epic's list of commands was cut off before them.
- **Find in Blueprints, Remove Binding and the gray Event Tick** are from memory.
- **The plant's shadow.** That its leaves use World Position Offset comes from our own [build week 7](build-weeks/weeks-05-09.md#part-1-a-leaf-material-that-reads-the-plant). What it costs, and whether Rigid helps, nobody has measured.
- **Every guess about what's probably slow.** The room doesn't exist in Unreal yet. When you've measured it, tell Claude the numbers and they'll replace the guesses.

---

[← Measuring speed](measuring-speed.md) · [Lighting the studio](../level/room-lighting.md#what-it-costs) · [Making a build](making-a-build.md)
