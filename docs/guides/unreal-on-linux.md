# Unreal on Linux

Almost every Unreal tutorial is recorded on Windows. Inside the editor, nearly everything is the same on Linux: the same panels, menus, shortcuts and Blueprints. What differs is around the edges: installing, compiling C++, a few settings and some store features. This page lists those differences for CachyOS, and what to do when the editor misbehaves.

Setting up from scratch is in [Project setup](project-setup.md). The rules Claude follows for your PC are in the **Development machine** section of [CLAUDE.md](../../CLAUDE.md).

## When a tutorial says…

| A tutorial says | On your PC |
| --- | --- |
| Open the **Epic Games Launcher** | There isn't one on Linux. Unreal is a zip from [unrealengine.com/linux](https://www.unrealengine.com/en-US/linux), unzipped at `~/UnrealEngine/5.9`. Open the game with `bash Tools/open-editor.sh` or the **Felonious Activity** app launcher entry, which start the editor [in X11 mode](#the-editor-runs-in-x11-mode) |
| Update the engine from the launcher | A new version is a new zip. Don't upgrade: the project stays on 5.9 until launch |
| Install **Visual Studio** | You have VS Code, and Claude does the building |
| Right-click the `.uproject` → **Generate Visual Studio project files** | `bash Tools/generate-project-files.sh` (Claude runs it after adding C++ files) |
| Click **Compile**, or press **Ctrl+Alt+F11** for Live Coding | Close the editor, run `bash Tools/build-editor.sh`, reopen. See [Compiling C++](#compiling-c) |
| Double-click the `.uproject` | `bash Tools/open-editor.sh` |
| `C:\Users\You\Documents\Unreal Projects\…` | `~/Dev/…`. Linux paths use forward slashes `/` |
| DirectX 12 | Vulkan. Turn on SM6 for Lumen: see [Lighting needs SM6](#lighting-needs-sm6) |
| The launcher's **Fab** tab, or Quixel Bridge | A Fab plugin made for Linux. See [Bought assets and Fab](#bought-assets-and-fab) |
| Turn on **DLSS** or **FSR** | DLSS is NVIDIA only, and AMD's FSR plugin for Unreal is Windows only. Unreal's own **TSR** does the same job on Linux and is already on ([why](../demo/settings-and-accessibility.md#fsr-doesnt-work-here-use-tsr)) |
| **Package for Windows** | Linux builds only, which also run on a Steam Deck. Linux builds are one command: [Making a build](making-a-build.md). [Windows builds](windows-builds.md) will come from a Windows 11 dual boot, planned before the first one goes to a friend |
| Move files in Windows Explorer | Move and rename assets only inside Unreal, never in Dolphin or a terminal, so references don't break |

## The editor runs in X11 mode

Under pure Wayland, the 5.9 editor doesn't receive mouse clicks. `Tools/open-editor.sh` and the app launcher entry start it with `SDL_VIDEODRIVER=x11`, so on KDE Plasma it runs through XWayland and works normally ([Project setup](project-setup.md#good-to-know-on-linux)). If you start `UnrealEditor` by hand, for the Sandbox for example, put `SDL_VIDEODRIVER=x11` in front of it, or use the `ue` command from [session 2](first-month/week-1.md#session-2-install-unreal-and-make-a-sandbox) of the first month.

## Compiling C++

Many tutorials change C++ with the editor open and recompile with **Live Coding** (Ctrl+Alt+F11). Live Coding has long been missing from the Linux editor ([forum thread](https://forums.unrealengine.com/t/on-linux-how-can-you-compile-c-code-without-closing-the-editor/749959)), and this project doesn't rely on it. The way that always works:

1. Close the editor, so it lets go of the game's code files.
2. `bash Tools/build-editor.sh`
3. Reopen with `bash Tools/open-editor.sh`.

If the build itself stops, see [Your first build](first-build.md#the-build-stops).

Claude runs the build and fixes compile errors itself. Your part is closing and reopening the editor when it asks. Blueprint changes never need any of this, only C++.

If the editor ever says modules are *missing or built with a different engine version* and offers to rebuild, click **Yes**. If that fails, close it, run `bash Tools/build-editor.sh`, and ask Claude to read the output.

## Lighting needs SM6

Lumen, Unreal's realistic bounced lighting, needs **Shader Model 6** turned on for Linux, and a graphics card from the Radeon RX 6000 series or newer. Your RX 6700 XT qualifies ([Epic's Linux requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine)). Without it, rooms look flat and dark however you light them.

**Edit → Project Settings → Platforms → Linux → Targeted RHIs:** tick **Vulkan Desktop (SM6)**, untick the SM5 option, and restart the editor. It recompiles shaders, which takes a while once. The real project has this on from [session 5](first-month/week-1.md#session-5-make-the-real-project) of the first month.

## Keyboard and mouse

- Shortcuts are the same as on Windows (Ctrl, not Cmd).
- Unreal uses **Alt + drag** a lot. KDE Plasma moves windows with **Meta** (the Windows key) + drag, so the two don't clash ([KDE](https://bugs.kde.org/show_bug.cgi?id=488833)). If you've switched KDE to Alt, switch it back in **System Settings → Window Management → Window Behavior → Window Actions**.
- **Shift+F1** frees the mouse while playing in the editor.

## File names

Linux file names are case-sensitive: `BP_Plant` and `Bp_plant` are two different files. Follow [Naming and folders](naming-and-folders.md) exactly and this never bites.

## Bought assets and Fab

Not needed yet: stage 1 is gray boxes. When it is:

- **First, switch the repository to private.** Bought assets can't go in a public repository. See [Project setup](project-setup.md#public-repository-and-bought-assets).
- Without the launcher, Fab is a separate plugin download on [Epic's Linux page](https://www.unrealengine.com/en-US/linux), next to the engine. When you need it, ask Claude to build and install it, as [Project setup](project-setup.md#habits-that-keep-linux-stable) says. Once it's in, a **Fab** button appears in the Content Drawer ([forum report for 5.8](https://forums.unrealengine.com/t/how-to-get-assets-from-fab-into-my-project-on-linux/2692390)). Earlier versions of the Linux plugin were unreliable, so expect some friction.

## Not on Linux, and not needed yet

- Packaging a Windows build. That needs the Windows 11 dual boot, planned for before the first Windows build goes to a friend.
- DLSS and other NVIDIA-only features.
- Some plugins ship without Linux files, even when they're listed as supported. For example, MetaHuman Animator's depth processing in 5.9 was [reported](https://forums.unrealengine.com/t/metahuman-animator-depth-processing-5-9-ships-no-linux-binaries-despite-listing-linux-as-supported/2855594) to have none. If a tutorial's plugin is missing or won't load, ask Claude to check whether it supports Linux before spending an evening on it.

## When things go wrong

| Problem | Try this |
| --- | --- |
| The editor won't start | Start it from a terminal with `bash Tools/open-editor.sh` and read the last lines. Check `vulkaninfo --summary` still lists your card with RADV. Then ask Claude: *"The editor won't start. Here's the terminal output."* |
| *Can't find Unreal Engine at…* | Unreal isn't at `~/UnrealEngine/5.9`. Move it there, or set `UE_ROOT` as in [Project setup step 3](project-setup.md#3-install-unreal-engine-59-for-linux) |
| Mouse clicks do nothing, menus open in the wrong place, or pop-ups vanish | Start the editor with `bash Tools/open-editor.sh` or the app launcher, which use X11 mode. If you started `UnrealEditor` by hand, put `SDL_VIDEODRIVER=x11` in front |
| The editor broke after a system update (black or flickering viewport, crashes on start) | Roll back to the snapshot you took before updating, as in [Project setup](project-setup.md#habits-that-keep-linux-stable), then ask Claude which package changed |
| The mouse is trapped while playing | **Shift+F1**. **Esc** stops playing (**Shift+Esc** once you've done [build week 3](build-weeks/weeks-01-04.md#part-7-esc-and-a-pause-menu)) |
| The first open takes ages | Shaders are compiling; there's a counter in the bottom right. Let it finish. It's much faster afterwards |
| The room is flat and dark, with no light bouncing | Turn on SM6 (above). Make walls at least 20 cm thick. Check exposure, as in [session 4](first-month/week-1.md#session-4-light-a-dark-room) |
| The editor crashed | Close the crash reporter. Then ask Claude: *"The editor crashed. Read the newest files in Saved/Logs and Saved/Crashes and tell me why."* Each start renames the previous log with `backup` and the date in its name, so the crash's log is still there after you reopen |
| The disk is filling up | With the editor closed, the project's `Intermediate/` folder can be deleted; Unreal rebuilds it (the next start is slower). Don't delete `Saved/`: [your game's save](backups-and-recovery.md#your-games-save) is in it. Keep plenty of free space on a fast SSD: the tech plan suggests 1 TB |
| Editor text is too small or too big | **Edit → Editor Preferences → General → Appearance**, and change the application scale |
| Something else | Copy the error text exactly and ask Claude. Exact words beat a description |
