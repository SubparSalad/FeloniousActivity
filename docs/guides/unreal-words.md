# Unreal words

Every term the guides use, in plain words, grouped by where you'll meet it. Examples come from this game where possible.

## The editor

| Word | Means |
| --- | --- |
| **Level** or **map** | One place in the game, saved as one file. `L_Studio` is the studio apartment |
| **Viewport** | The big 3D view where you look at and arrange the level |
| **Outliner** | The list of everything in the open level |
| **Details** | The settings of whatever is selected |
| **Content Drawer** / **Content Browser** | The project's files. The drawer pops up with Ctrl+Space; the browser is the same thing docked as a panel |
| **Asset** | Any file the game uses: a mesh, material, Blueprint, sound or level. Assets live in `Content/` |
| **Project Settings** | Settings saved with the game and committed, such as the default map |
| **Editor Preferences** | Your personal editor settings, never committed |
| **Play In Editor (PIE)** | Playing the game inside the editor with ▶ Play |
| **Milliseconds (ms)** | How long one frame takes to draw. 16.7 ms is 60 frames a second, 12.5 ms is 80. Lower is faster |
| **Unreal Insights** | A program that records everything the game did, frame by frame, to [find what's slow](when-the-game-is-slow.md#record-it-with-unreal-insights) |
| **Shader** | A small program that tells the graphics card how to draw something. Unreal compiles thousands of them the first time a project opens, which is why that's slow |
| **Redirector** | A pointer Unreal leaves behind when you move or rename an asset, so nothing breaks. Clean them up with **Fix Up Redirectors** |
| **Gray box** / **blockout** | A level built from plain shapes, to test size and feel before any art |
| **Sandbox** | Your practice project from the first month, outside the repository. The browser prototype's title screen has a **Sandbox** too: there it's the page where you set your own rent, prices and growth for a run |

## Things in a level

| Word | Means |
| --- | --- |
| **Actor** | Anything placed in a level: a wall, a lamp, the player, the watering can |
| **Component** | A part of an actor. A lamp might have a mesh component (to see it), a light component and a collision box |
| **Static Mesh** | A 3D shape that doesn't bend, like a cube, a table or the can. Names start with `SM_` |
| **Material** | What a surface looks like: color, shininess, roughness. Names start with `M_` or `MI_` |
| **Transform** | Where something is (**Location**), which way it faces (**Rotation**) and how big it is (**Scale**) |
| **Unit** | 1 Unreal unit = 1 centimeter |
| **Pivot** | The point an object moves and rotates around. A basic cube's pivot is its center |
| **Collision** | The invisible shape that stops things passing through each other |
| **Overlap** | When something enters a collision shape set to notice it without blocking it, like walking into a trigger box |
| **Physics** | Unreal moving something by gravity and bumps instead of by your code: a dropped can falling and rolling |
| **Player Start** | Where the player appears when the game starts |
| **Blocking Volume** | An invisible wall. Stops players, lets light through |
| **Post Process Volume** | A box that changes how the camera sees, including exposure (brightness) |
| **Directional Light** | The sun: light from one direction across the whole level |
| **Point / Spot / Rect Light** | A bare bulb / a cone like a desk lamp / a flat panel |
| **Lumen** | Unreal's realistic lighting, where light bounces off walls. On Linux it needs SM6 turned on |
| **Lumens, lux** | How much light a lamp gives off, as on a bulb's box / how much light lands on a surface |
| **EV100** | The number that sets exposure. One more makes the picture half as bright |
| **Emissive** | A material that gives off its own light, like a lit screen or a lamp's panel |
| **Bloom** | The soft haze around very bright things |
| **Niagara** | Unreal's tool for particles: dust, drips, steam, smoke. Names start with `NS_` |
| **Exposure** | How bright the camera makes the picture. *Auto exposure* adjusts it as you look around, like your eyes do |

## Blueprints

| Word | Means |
| --- | --- |
| **Blueprint** | Unreal's visual scripting: boxes joined by wires instead of typed code. In this game, Blueprints are for content and tuning; C++ is for the systems underneath ([which one when](blueprint-or-cpp.md)) |
| **Blueprint class** and **instance** | The class is the recipe (`BP_Lamp` in the Content Drawer). Each one placed in a level is an instance with its own values |
| **Event Graph** | The page in a Blueprint where its logic lives |
| **Node** | One box in a graph. It does one thing |
| **Pin** and **wire** | The dots on nodes and the lines between them. White wires set the order things happen in; colored wires carry values |
| **Event** | A node that starts things off, such as *BeginPlay* (the game started) or an overlap |
| **Variable** | A named value an actor remembers, such as `IsOn` or `HeldThing` |
| **Instance Editable** | A variable each placed copy can set differently in Details (the eye icon) |
| **Function** | A named, reusable piece of Blueprint, such as `FindThingInReach` |
| **Branch** | An if: one path when something is true, another when it's false |
| **Cast** | Asking "is this thing a particular kind of thing?", such as "is what I'm looking at a pickup?" |
| **Breakpoint** | A pause point. The game stops there while playing, so you can read values |
| **Blueprint Interface** | A list of things different Blueprints promise to answer, so one E key can work on a can, a door and a plant |
| **Parent class** | The class a Blueprint is a kind of, and gets its first abilities from. Our screens have a parent that Claude wrote in C++ |
| **Compile** | Turning your Blueprint (or C++) into something the game can run. Blueprints compile in a second with the **Compile** button |

## Players and input

| Word | Means |
| --- | --- |
| **Pawn** | Any actor a player or the AI can control |
| **Character** | A pawn that walks, with a capsule-shaped collision body. The player is one |
| **Character Movement Component** | Epic's proven walking, jumping and falling, with multiplayer built in. CLAUDE.md picks it for every character |
| **Player Controller** | The player's will: it takes input and tells the character what to do |
| **Game Mode** | The rules of a level: which character the player gets, where they start, and later, how a day ends |
| **Enhanced Input** | Unreal's input system |
| **Input Action** | What the player means: interact, move, jump. Names start with `IA_` |
| **Input Mapping Context** | Which keys or buttons trigger which actions. Names start with `IMC_` |
| **Line trace** | An invisible ray fired from the camera that reports the first thing it hits. It's how the game knows what you're looking at |
| **Reach** | How far the trace goes: how far away you can interact with something |
| **Attach** | Fixing one actor to another so it moves with it, like a can in your hand |

## Multiplayer

| Word | Means |
| --- | --- |
| **Server** | The copy of the game that's in charge. Its version of events is the truth |
| **Client** | Another player's copy. It shows the game and sends requests to the server |
| **Listen server** | A server that's also a player, such as the host in co-op. Solo play is a listen server with one player |
| **Dedicated server** | A server with no player, running on its own. For community servers, much later |
| **Replication** | The server sending changes out to clients, so everyone sees the same game |
| **Authority** | Being the one allowed to decide. In this game, the server has authority over money, product, evidence and actions |
| **RPC** | A message from one copy of the game to another, such as a client asking the server "pick up can 3" |
| **Prediction** | A client showing the result straight away, before the server answers, so it doesn't feel laggy. The server can still say no |
| **Net Mode** | In the ⋮ Play menu: how the editor runs multiplayer. You'll use **Play As Listen Server** |
| **Gameplay Ability System (GAS)** | Epic's system for player actions in multiplayer games. CLAUDE.md uses it for interact, harvest, package and sell |
| **Gameplay Ability** | One action, such as interacting. Names start with `GA_` |
| **Gameplay Effect** | A change an ability applies, such as stress on a plant. Names start with `GE_` |

## Code and building

| Word | Means |
| --- | --- |
| **C++** | The programming language for the game's systems. Claude writes it |
| **Build** / **compile** | Turning C++ into the program the editor runs. On your PC: close the editor and run `bash Tools/build-editor.sh` |
| **Live Coding** | Recompiling C++ with the editor open, which Windows tutorials use. Not how it's done here; see [Unreal on Linux](unreal-on-linux.md#compiling-c) |
| **Toolchain** | The compiler Unreal uses to build C++ on Linux. Installed once with `SetupToolchain.sh` |
| **Project files** | The files that let VS Code understand the C++ code. Refreshed with `bash Tools/generate-project-files.sh` |
| **Data asset** / **data table** | Files that hold numbers and lists, like a strain's growth speed or the price list, so they can be tuned without code. Names start with `DA_` and `DT_` |
| **Plugin** | An add-on for Unreal, switched on in **Edit → Plugins** |
| **Unreal MCP** | Epic's plugin that lets Claude Code work inside the open editor |
| **Vulkan** | The graphics system Unreal uses on Linux, in place of DirectX on Windows |
| **SM5 / SM6** | Shader Model 5 or 6: how modern the graphics features are. SM6 is needed for Lumen on Linux |
| **Packaging** | Making a build that runs without the editor |

## Build weeks

The words the [build weeks](build-weeks/README.md) add.

| Word | Means |
| --- | --- |
| **Game state** | An actor the server keeps that every player can see, for what the whole game shares: the clock, the cash, the phone's texts. `BP_GameState` |
| **Player state** | One actor per player that every player can see: their name and, in this game, their Gameplay Ability System component. It outlives the character |
| **Subsystem** | A helper Unreal makes for you, one per game or per level, that any Blueprint can reach. The shared event list is one |
| **Gameplay Tag** | A dotted name such as `Time.Morning` that names an event or a kind of thing, picked from a list instead of typed, so it can't be misspelled |
| **Switch Has Authority** | A Blueprint node with two exits: **Authority** runs on the server's copy, **Remote** on a player's. Anything that changes the game goes after Authority |
| **Is Local Controller** | True only on the PC of the player that controller belongs to. Widgets are made after it, so each player gets their own screens |
| **RepNotify** | A replicated variable that runs a function, `OnRep_…`, on every PC when it changes. The door's `bOpen` uses one to swing. Set in a Blueprint, that includes the server's own PC. Written in C++, the function runs on the other PCs only, so the code has to call it for the server itself |
| **Push model** | A faster way for the server to send changes: it sends a property only when the code marks it changed. Switched on with `net.IsPushModelEnabled=1` |
| **Owning connection** | The player a thing belongs to. A client can only send a Run on Server request through things it owns (its character, controller or player state), which is why requests go through abilities |
| **Network Emulation** | An editor setting that adds lag and lost packets to the two-player test. The **Bad** profile is the one each feature is tried with |
| **Row struct** | The C++ that names a data table's columns. A CSV can only be imported as a table whose row struct matches it |
| **Row handle** | A setting that points at one row of one data table, such as `VersionOne` in `DT_GameRules` |
| **Reimport** | Reading a changed CSV into its data table again: right-click the table → **Reimport** |
| **Timer** | A Blueprint node that calls an event after a time, once or on a loop. The build weeks use timers instead of Tick, so things update every quarter second, not every frame |
| **Timeline** | A small animation inside a Blueprint that runs a value from one number to another over time, such as a door swinging |
| **Curve** | A graph saved as its own asset: a time, and a number for that moment. A Timeline can play one instead of a line you draw yourself. The project's [motions](../animation/README.md) are curves |
| **Instanced Static Mesh** | One component that draws many copies of the same mesh cheaply, like the buds on the tray |
| **Text Render** | Text drawn in the world, not on the screen, like the scale's display |
| **Material instance** | A copy of a material with its own settings, made without code. Names start with `MI_` |
| **Dynamic material instance** | A material instance a Blueprint makes while playing, so it can change a setting, like the soil's wetness |
| **Widget Blueprint** | A screen or part of one, built in UMG. Names start with `WBP_` |
| **UMG** | Unreal's tool for building screens: the widget designer |
| **Anchor** | The spot on the screen a widget holds on to, such as the top right corner, so it stays put on a wider or narrower screen |
| **Canvas Panel** | The widget that lets you put others anywhere on the screen. Most full screens start with one |
| **Slot** | The settings that say where a widget sits in the box around it: its anchor, position and padding. At the top of Details |
| **Brush** | How a box is painted: its color, its corners and its outline |
| **Focus** | The one button the keyboard or gamepad would press now. Ours has an amber ring |
| **Widget Switcher** | A widget that shows one of its children at a time, like the phone's pages |
| **Input mode** | Whether keys and the mouse go to the game, the screen, or both. **Set Input Mode Game and UI** frees the mouse for the phone |
| **View target** | What the player's camera looks through. The scale station blends it to a camera above the table |
| **MetaSound** | Unreal's sound graph, used here to pick a random take each time so repeats don't grate. Names start with `MS_` |
| **Sound Attenuation** | How a sound gets quieter with distance, so a knock sounds like it's at the door |
| **Output Log** | The editor's message window (**Window → Output Log**). Search it for `GameEvent`, `Save:` or `owning` |
| **Automation test** | A test the editor runs from **Tools → Test Automation**, such as the clock ringing 8 skipped hours ([Tests inside Unreal](tests-in-unreal.md)) |
| **Functional test** | An automation test you build yourself in a level, with Blueprint nodes that check what happened |

## Build weeks 27 to 52

The words [stage 2's weeks](build-weeks/README.md#stage-2-heat-police-and-what-comes-after) add.

| Word | Means |
| --- | --- |
| **StateTree** | A drawing of what a character is doing now and what makes them do something else: *watching TV* until *a knock*, then *going to the door*. Names start with `ST_` |
| **State** | One box in a StateTree. A character is in one at a time (and in the boxes around it) |
| **Task** | What a state does while it's active, such as walking somewhere. Ours start with `STT_` |
| **Transition** | An arrow out of a state: when this happens, go there |
| **Enter condition** | A test at a state's door. If it's false, the tree doesn't go in |
| **Next Selectable State** | An arrow that tries the states underneath, from the top, and takes the first one whose enter condition says yes |
| **Schema** | What kind of thing a StateTree is for. Ours use the one for AI |
| **AI Controller** | What drives a character nobody's playing. It holds the StateTree. Only the server has it |
| **Nav mesh** | The green floor you see when you press **P**: everywhere characters know they can walk |
| **Nav Modifier Volume** | A box that changes the nav mesh inside it: *don't walk here*, or *only if you must* |
| **Target Point** | A marker with a name and nothing else, such as `Spot_Visitor`. People walk to them |
| **Line trace** | An invisible straight line that says what it hits first. It's how the officer finds out if he can see you |
| **Post process material** | A material laid over the whole picture, like the peephole's round edge |
| **Scene Capture** | A second camera whose picture goes into a texture instead of on the screen, like the booking photo |
| **Render target** | The texture that picture lands in |
| **Kit** | A few pieces that snap together on a grid to make many buildings |
| **Level Instance** | A small level placed inside another, like a stamp. Change it once and every copy changes |
| **Packed Level Actor** | A Level Instance melted into one cheap object, for plain models only |
| **Sublevel** | A second level that's open together with yours. The jail is one |
| **Max Draw Distance** | How far away a light or a model still gets drawn. Farther than that, it costs nothing |
| **Camera fade** | The picture going black and coming back, on one player's screen |
| **Preset** | One row in each rules table that go together, such as `VersionTwo`. A run keeps the preset it started with |

## Saving your work

| Word | Means |
| --- | --- |
| **Repository** | The project's folder and its whole history, on your PC and on GitHub |
| **Commit** | A saved snapshot of your changes, with a one-line message |
| **Push** / **pull** | Sending your commits to GitHub / getting the latest from GitHub |
| **Branch** | A separate line of work, so `main` stays safe while you try something |
| **Pull request** | Asking to merge a branch into `main`, with a page that shows every change |
| **Merge** | Bringing a branch's changes into `main` |
| **Conflict** | Two versions of the same file that Git can't join. You choose one |
| **Revert** | A new commit that cancels an older one |
| **Stash** | Putting uncommitted changes aside, to bring back later |
| **Clone** | A fresh copy of the repository from GitHub |
| **Issue** | A to-do or bug report on GitHub |
| **Git LFS** | How big files like Unreal assets are stored, so the repository stays fast |
| **`.gitignore`** | The list of files Git never saves, such as `Saved/` and `Intermediate/` |
| **Snapshot** | A copy of the *system* to go back to after a bad update (Snapper, Timeshift). Not a backup of your project |
