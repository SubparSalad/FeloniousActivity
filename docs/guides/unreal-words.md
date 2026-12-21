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
| **Shader** | A small program that tells the graphics card how to draw something. Unreal compiles thousands of them the first time a project opens, which is why that's slow |
| **Redirector** | A pointer Unreal leaves behind when you move or rename an asset, so nothing breaks. Clean them up with **Fix Up Redirectors** |
| **Gray box** / **blockout** | A level built from plain shapes, to test size and feel before any art |
| **Sandbox** | Your practice project from the first month, outside the repository |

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
| **Exposure** | How bright the camera makes the picture. *Auto exposure* adjusts it as you look around, like your eyes do |

## Blueprints

| Word | Means |
| --- | --- |
| **Blueprint** | Unreal's visual scripting: boxes joined by wires instead of typed code. In this game, Blueprints are for content and tuning; C++ is for the systems underneath |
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

## Saving your work

| Word | Means |
| --- | --- |
| **Repository** | The project's folder and its whole history, on your PC and on GitHub |
| **Commit** | A saved snapshot of your changes, with a one-line message |
| **Push** / **pull** | Sending your commits to GitHub / getting the latest from GitHub |
| **Branch** | A separate line of work, so `main` stays safe while you try something |
| **Pull request** | Asking to merge a branch into `main`, with a page that shows every change |
| **Merge** | Bringing a branch's changes into `main` |
| **Issue** | A to-do or bug report on GitHub |
| **Git LFS** | How big files like Unreal assets are stored, so the repository stays fast |
| **`.gitignore`** | The list of files Git never saves, such as `Saved/` and `Intermediate/` |
