# Week 1: Install and explore

**By the end of this week** Unreal runs on your PC, you can fly around a level and place, move and light things without thinking about it, and the real project is saved on GitHub.

This week leans on [Project setup](../project-setup.md) for the install commands. The sessions say which of its steps to do when, and add what to try once things are running.

[← The first month](README.md) · [Week 2 →](week-2.md)

---

## Session 1: Install the tools

*Weeknight, about 2 hours*

**Goal:** everything except Unreal installed, the repository on your PC, and your first conversation with Claude.

1. **Start the big download first.** Sign in at [unrealengine.com/linux](https://www.unrealengine.com/en-US/linux) with your Epic account and download the **Unreal Engine 5.9** zip for Linux. It's tens of gigabytes, so let it run all session. (This is step 3.1 of Project setup; you'll unzip it next session.)
2. Do [Project setup step 1](../project-setup.md#1-install-the-system-packages): the system packages, then `vulkaninfo --summary` to check your Radeon shows up with `driverName = radv`.
3. Do [step 2](../project-setup.md#2-install-the-tools): Claude Code, VS Code and its two extensions.
4. Do [step 4](../project-setup.md#4-sign-in-to-github-and-clone-the-repository): sign in to GitHub, clone the repository to `~/Dev/FeloniousActivity`, and tell Git your name.
5. Meet Claude. In a terminal:

   ```fish
   cd ~/Dev/FeloniousActivity
   claude
   ```

   Claude Code asks you to sign in the first time, in your browser. Then try:

   > I'm brand new to game development. In plain words, what's in this repository, and what do the scripts in Tools/ do?

   Then:

   > Read CLAUDE.md and tell me the five rules you think will matter most while I'm learning.

**Linux note:** most tutorials start with the Epic Games Launcher. There isn't one on Linux; the zip you're downloading *is* the engine. Updates come the same way, as a new zip.

**Done when:**

- [ ] `vulkaninfo --summary` lists your card with the RADV driver
- [ ] `claude --version` and `code --version` both print a version
- [ ] `~/Dev/FeloniousActivity` exists and `git status` there says *nothing to commit*
- [ ] The Unreal zip has finished downloading, or is still going

---

## Session 2: Install Unreal and make a sandbox

*Weeknight, about 2 hours*

**Goal:** Unreal opens, and you run around a practice level you can't break.

1. Do [Project setup step 3](../project-setup.md#3-install-unreal-engine-59-for-linux), parts 2 and 3: unzip to `~/UnrealEngine/5.9` and run `SetupToolchain.sh`.
2. Start the editor in X11 mode (under pure Wayland the 5.9 editor doesn't register mouse clicks; see [Project setup](../project-setup.md#good-to-know-on-linux)):

   ```fish
   SDL_VIDEODRIVER=x11 ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor
   ```

   To save typing that every time, make a short `ue` command once:

   ```fish
   alias --save ue "SDL_VIDEODRIVER=x11 $HOME/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor"
   ```

   From then on, `ue` starts the editor. The real project has its own launcher, `bash Tools/open-editor.sh`, which does the same.

3. In the Project Browser, make your **Sandbox**, a practice project that never goes to GitHub:
   - Choose **Games → First Person**.
   - Set **Blueprint** (not C++), **Variant: None**, **Desktop**, **Maximum** quality, and turn **Starter Content on** (it gives you free props to practice with).
   - For the location, pick the `Dev` folder in your home folder (the folder icon opens a picker), and name the project `Sandbox`. Unreal makes the project in `~/Dev/Sandbox`. Click **Create**.
4. **Wait for shaders.** The first time a project opens, Unreal compiles thousands of *shaders* (small programs for the graphics card). A counter in the bottom right shows progress. On your 8-core CPU this can take a while; it's a one-time cost, and later opens are much faster. Good moment for a break.
5. Press **Play** (the green ▶ in the toolbar, or Alt+P). Walk with WASD, look with the mouse, jump with Space. Press **Esc** to stop.
6. Close Unreal. Next time, run `ue` and pick **Sandbox** under **Recent Projects**.

**Linux notes:**

- If the mouse gets stuck while playing, press **Shift+F1** to free it.
- The Sandbox sits outside the repository on purpose. Epic's template files are fine to practice with but don't belong in the game's public repository.

**Done when:**

- [ ] The Sandbox opens and you've played its level
- [ ] You know how to start and stop Play

---

## Session 3: Find your way around the editor

*Weeknight, about 2 hours*

**Goal:** move around and change a level without looking anything up.

Open the Sandbox. The editor has five parts you'll use constantly:

| Part | Where | What it's for |
| --- | --- | --- |
| **Viewport** | The big 3D view | Looking at and arranging the level |
| **Outliner** | Top right | A list of everything in the level |
| **Details** | Below the Outliner | Settings of whatever's selected |
| **Content Drawer** | Ctrl+Space, or the button bottom left | All the project's files (assets) |
| **Toolbar** | Top | Play, and the **Quick Add** button (cube with a +) for placing things |

**Moving the camera:**

| Do this | To |
| --- | --- |
| Hold right mouse + W A S D | Fly around (Q and E go down and up) |
| Scroll while holding right mouse | Fly faster or slower |
| Select something, press **F** | Jump the camera to it |
| Alt + left drag | Orbit around what you're looking at |

**Changing things:**

| Key | Does |
| --- | --- |
| **W / E / R** | Move / rotate / scale tool |
| Ctrl+D, or Alt + drag an arrow | Duplicate |
| **End** | Drop the selected thing onto the floor below it |
| **Delete** | Delete |
| **Ctrl+Z** | Undo (Ctrl+Y redo) |
| **G** | Hide the editor icons and see the level as a player would |
| **H** / Ctrl+H | Hide the selected thing / show everything again |

Snapping keeps things lined up. In the viewport's top toolbar, the grid icon and the number next to it (10 by default, in centimeters) control how far a drag moves.

**Exercise:**

1. Quick Add → **Shapes → Cube**. Make a staircase of four cubes, each 25 cm higher than the last. Play and climb it.
2. Make one cube 200 cm tall (scale Z to 2). Can you jump onto it? Now you know roughly how high the player jumps.
3. Open the Content Drawer, find a material in **StarterContent → Materials**, and drag it onto a cube.
4. In the Outliner, right-click your cubes → **Move To → Create New Folder**, name it `Practice`, and rename each cube with F2.

Unreal measures everything in centimeters: 1 unit = 1 cm. A basic cube is 100 × 100 × 100 cm, so a scale of 2.5 makes it 2.5 meters.

Epic's [viewport controls](https://dev.epicgames.com/documentation/en-us/unreal-engine/viewport-controls-in-unreal-engine) page has the full list if you want it.

**Done when:** without looking anything up, you can

- [ ] fly to any object and press F to focus on it
- [ ] move, rotate, scale and duplicate it, and undo a mistake
- [ ] start Play, walk around and stop

---

## Session 4: Light a dark room

*Weeknight, about 2 hours*

**Goal:** a closed room lit only by lights you placed. The studio is mostly a dark room with a few cheap lamps, so this is the lighting you'll actually use.

1. **Turn on Lumen first, because it means a restart.** Unreal's realistic lighting, Lumen, needs a setting on Linux that Windows doesn't. Open **Edit → Project Settings → Platforms → Linux**. Under **Targeted RHIs**, tick **Vulkan Desktop (SM6)** and untick the SM5 one. Restart the editor when it asks. It recompiles shaders, so take a break.
2. **File → New Level → Basic.** Save it (Ctrl+S) as `Lvl_DarkRoom`.
3. Build a closed box from cubes: a floor, four walls and a ceiling, about 4 × 4 meters inside and 2.6 meters tall. Make the walls **at least 20 cm thick**; Lumen lets light leak through thinner walls.
4. Fly inside. It should be nearly black, because the sun can't get in.
5. Quick Add → **Lights → Point Light**. Put it near the ceiling like a bare bulb. In Details try **Intensity**, **Attenuation Radius** (how far it reaches), and tick **Use Temperature**, then set a low **Temperature** like 2700 for a warm, cheap bulb.
6. Add a **Spot Light** pointing down at the floor, like a desk lamp. Try **Inner Cone Angle** and **Outer Cone Angle**.
7. Right-click inside the room → **Play From Here** and walk around in your lighting.

**If the room looks brighter or darker than it should:** Unreal adjusts brightness like your eyes do (*auto exposure*). To judge lights honestly, add a **Post Process Volume** (Quick Add → Visual Effects), tick **Infinite Extent (Unbound)**, and under **Exposure** set **Min EV100** and **Max EV100** to the same number, such as 1. A lower number makes the picture brighter.

**Exercise:** make it feel like 2 AM in a rented room with one weak lamp: warm, one main light, deep shadows in the corners.

**Stress test, if there's time left (or in your catch-up slot).** The Sandbox doubles as the week-one editor stress test from [Project setup](../project-setup.md#habits-that-keep-linux-stable). Turn on **Nanite** for a few meshes (open a mesh from the Content Drawer and tick **Enable Nanite Support** in its Details), place several copies, then play in the template's level and your dark room for ten minutes. If the viewport goes black, flickers or freezes, stop there and sort it out with Claude before week 3. It's far easier now than with a game in the project.

**Linux note:** without SM6, Lumen's bounced light doesn't work on Linux, and rooms look flat and dark no matter what you do ([Epic's Linux requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine)). Your RX 6700 XT supports it. You'll switch it on in the real project too.

**Done when:**

- [ ] SM6 is on in the Sandbox
- [ ] Your closed room is lit only by lights you placed, and light bounces softly off the walls
- [ ] The stress test ran for ten minutes without the viewport breaking (now or in your catch-up slot)
- [ ] You can say in one sentence what Lumen does

---

## Session 5: Make the real project

*Weekend, about 5 hours*

**Goal:** the real Unreal project created, committed and on GitHub, with Lumen on and Claude connected to the editor.

1. Do [Project setup step 5](../project-setup.md#5-create-the-unreal-project-inside-the-repository): create the **C++ Blank** project, move it into the repository, then generate project files, build and open it with the scripts. The first build and shader compile take a while. If you'd rather not type the commands, ask Claude:

   > Follow docs/guides/project-setup.md step 5 with me. Run the commands for me and tell me what each one does.

   If anything stops with an error, open [Your first build](../first-build.md) and find the step you're on.

2. Do [step 6](../project-setup.md#6-make-the-first-commit): the first commit, `tools: add Unreal project`.
3. Turn on SM6 in the real project, the same way as in session 4. Close the editor, then check what changed in VS Code's Source Control panel (a settings file under `Config/`). Commit it as `tools: turn on SM6 so Lumen works on Linux` and push.
4. Optional but handy: `bash Tools/install-desktop-launcher.sh` adds **Felonious Activity** to your app launcher.
5. Do [step 7](../project-setup.md#7-connect-claude-to-unreal): connect Claude to the editor. The step-by-step is in [Working with Claude](../working-with-claude.md#claude-inside-the-editor). Test it with the editor open:

   > List all the actors in the current level.

6. **Practice the save loop** from [Saving your work](../saving-your-work.md), twice, on purpose:
   - **A change you keep.** Open **Edit → Project Settings → Project → Description**, set **Project Displayed Title** to `Felonious Activity` and write a one-line **Description**. Save All, close the editor, run `bash Tools/check-repo.sh`, then commit `tools: set the project's title and description` and push.
   - **A change you throw away.** **File → New Level → Basic**, place a few cubes and save it as `L_Scratch`. Close the editor. The new level's files appear in Source Control. Right-click them → **Discard Changes** and confirm. Reopen the editor: `L_Scratch` is gone. That's your safety net. Always close the editor before discarding, so it isn't holding the files.
7. Open [the repository on GitHub](https://github.com/SubparSalad/FeloniousActivity) and find your commits under **Commits**.

**Done when:**

- [ ] GitHub shows `FeloniousActivity.uproject`, `Config/`, `Content/` and `Source/`
- [ ] `bash Tools/check-repo.sh` says *All clean*
- [ ] In Claude Code, `/mcp` lists `unreal-mcp` as connected while the editor is open
- [ ] You've undone a change on purpose and know you can do it again

**Commits:** `tools: add Unreal project`, `tools: turn on SM6 so Lumen works on Linux`, `tools: set the project's title and description`, plus whatever the Unreal MCP setup changed (Claude suggests a message for that one).

---

[← The first month](README.md) · [Week 2: Blueprints in the sandbox →](week-2.md)
