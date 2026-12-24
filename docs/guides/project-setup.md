# Project setup on CachyOS

This gets the game running natively on CachyOS (Arch-based Linux): the Linux Unreal Editor, Vulkan on your AMD card, and Git with Git LFS. Do it once. It takes an evening, most of it waiting for downloads.

> **Shortcut:** once Claude Code is installed (step 2), open a terminal in the repository folder, run `claude`, and say *"Follow docs/guides/project-setup.md and set up the Unreal project with me."* It can run every command below for you.

Commands go in a terminal (Konsole on KDE). CachyOS uses the **fish** shell by default; every command here works in fish.

## 1. Install the system packages

```fish
sudo pacman -S --needed git git-lfs github-cli vulkan-radeon vulkan-tools
git lfs install
```

Check that Vulkan sees your Radeon RX 6700 XT through the RADV driver:

```fish
vulkaninfo --summary
```

The output should list your card with `driverName = radv`. Epic asks for RADV 24.2.8 or newer and recommends 25 or newer ([Epic's Linux quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-quickstart-for-unreal-engine)); CachyOS ships newer than that.

## 2. Install the tools

| Tool | What it's for | How |
| --- | --- | --- |
| **Claude Code** | Writes, builds and fixes the code with you | `curl -fsSL https://claude.ai/install.sh \| bash`, then open a new terminal and run `claude --version` ([install docs](https://code.claude.com/docs/en/setup)) |
| **Visual Studio Code** | Code editor, and buttons for saving your work to GitHub | In **Shelly** (the CachyOS software app), search *Visual Studio Code* and install **visual-studio-code-bin** from the AUR. Or: `shelly aur install visual-studio-code-bin` |
| VS Code extensions | C++ and C# support that Unreal's project files expect | In VS Code, install **C/C++ Extension Pack** and **C#** (both by Microsoft) |

Use `visual-studio-code-bin` rather than the `code` package from the main repositories: Microsoft's C/C++ extension only works in Microsoft's own build.

## 3. Install Unreal Engine 5.9 for Linux

The Epic Games Launcher doesn't run on Linux. Epic publishes the Linux editor as a download instead.

1. Sign in at [unrealengine.com/linux](https://www.unrealengine.com/en-US/linux) with your Epic account and download the **Unreal Engine 5.9** zip for Linux. It's large; give it time. Before you start, run `df -h ~` in a terminal and read the **Avail** column: the download and the unzipped Unreal together need about 110 GB. (For 5.8.3 the zip was about 37 GB and the unzipped Unreal about 72 GB; nobody has measured 5.9 yet.) You can delete the zip once Unreal has opened.
2. Unzip it to `~/UnrealEngine/5.9`, so that this file exists: `~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor`.
3. Set up Unreal's C++ compiler (once):

   ```fish
   bash ~/UnrealEngine/5.9/Engine/Build/BatchFiles/Linux/SetupToolchain.sh
   ```

   If it says *No such file or directory*, that's probably fine: the ready-made zip may bring the compiler with it. [How to check](first-build.md#setuptoolchainsh-isnt-there).

If you put Unreal somewhere else, tell the repository's scripts where it is (fish):

```fish
set -Ux UE_ROOT /path/to/UnrealEngine/5.9
```

## 4. Sign in to GitHub and clone the repository

```fish
gh auth login          # choose GitHub.com, HTTPS, and "Login with a web browser"
gh auth setup-git      # lets git and VS Code push with that login
mkdir -p ~/Dev
gh repo clone SubparSalad/FeloniousActivity ~/Dev/FeloniousActivity
cd ~/Dev/FeloniousActivity
```

Tell Git who you are, using the private `noreply` address from [github.com/settings/emails](https://github.com/settings/emails) so your real email stays out of the public history:

```fish
git config --global user.name "SubparSalad"
git config --global user.email "YOUR-ID+SubparSalad@users.noreply.github.com"
```

Two more settings save you trouble later ([what they do](saving-your-work.md#set-up-once)):

```fish
git config --global pull.rebase false
git config --global core.editor "code --wait"
```

Keep the project on your local SSD, not in a synced or network folder, and keep the path free of spaces.

## 5. Create the Unreal project inside the repository

Unreal creates a new project in a new folder, so make it in a temporary place and move it in.

1. Start the editor in X11 mode (see [Good to know](#good-to-know-on-linux)): `SDL_VIDEODRIVER=x11 ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor`
2. In the Project Browser choose **Games → Blank**. Set **C++** (not Blueprint), **Desktop**, **Maximum** quality, and turn **Starter Content off**.
3. Name it `FeloniousActivity`, set the location to the `Dev/Temp` folder in your home folder (type the full path that `echo ~/Dev/Temp` prints in a terminal), click **Create**, wait for it to open, then close Unreal.
4. Move the project into the repository:

   ```fish
   mv ~/Dev/Temp/FeloniousActivity/FeloniousActivity.uproject ~/Dev/Temp/FeloniousActivity/{Config,Content,Source} ~/Dev/FeloniousActivity/
   ls ~/Dev/FeloniousActivity
   ```

   The list should show `FeloniousActivity.uproject`, `Config` and `Source`. If `mv` says it can't find `Content`, that's fine: a Blank project can have none yet. Only when the list is right, remove the temporary folder. This deletes for good:

   ```fish
   rm -r ~/Dev/Temp
   ```

5. From the repository folder, make the VS Code project files, build, and open the editor:

   ```fish
   cd ~/Dev/FeloniousActivity
   bash Tools/generate-project-files.sh
   bash Tools/build-editor.sh
   bash Tools/open-editor.sh
   ```

   **If a step stops with an error,** that's common the first time. [Your first build](first-build.md) goes through each step and what to do.

6. Optional: add **Felonious Activity** to your app launcher, so you can open the project with a click:

   ```fish
   bash Tools/install-desktop-launcher.sh
   ```

Folders like `Binaries`, `Intermediate`, `Saved` and `DerivedDataCache` are never saved to GitHub. Unreal makes them again by itself, with one exception: once the game can save, `Saved` holds [your game's save](backups-and-recovery.md#your-games-save), so don't delete that one.

## 6. Make the first commit

1. Open the project in VS Code: `code ~/Dev/FeloniousActivity/FeloniousActivity.code-workspace`
2. Open **Source Control** (the branch icon on the left, or Ctrl+Shift+G). The list should show `FeloniousActivity.uproject` and files under `Config/`, `Content/` and `Source/`, and nothing under `Saved/`, `Intermediate/` or `Binaries/`. If those appear, stop and ask Claude to check `.gitignore`.
3. In the message box, type `tools: add Unreal project`, click **Commit** (choose **Yes** if it asks to stage all changes), then click **Sync Changes**.

The project is now saved on GitHub. From here on, follow [Saving your work](saving-your-work.md), and once a week [make a backup](backups-and-recovery.md#the-weekly-backup).

## 7. Connect Claude to Unreal

Turn on Epic's **Unreal MCP** plugin so Claude Code can work inside the editor ([Epic's guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor)). The step-by-step for this project is in [Working with Claude](working-with-claude.md#claude-inside-the-editor). It's experimental, so work done through it goes on its own branch first; see [Saving your work](saving-your-work.md#trying-something-risky).

Leave Unreal's own **Revision Control** setting off. VS Code and Claude Code do the saving.

## Good to know on Linux

- **The editor runs in X11 mode.** `Tools/open-editor.sh` and the app launcher start it with `SDL_VIDEODRIVER=x11`, because under pure Wayland the editor doesn't receive mouse clicks ([Epic's SDL3 notes](https://dev.epicgames.com/documentation/unreal-engine/updating-unreal-engine-on-linux-to-sdl3)). On a Wayland desktop it runs through XWayland, which works normally. If you start `UnrealEditor` by hand, put `SDL_VIDEODRIVER=x11` in front of it.
- **Building for players.** `bash Tools/package-game.sh` makes a native Linux build, which also runs on Steam Deck ([Making a build](making-a-build.md)). Unreal can't package the Windows version from Linux. The plan is a second NVMe drive with Windows 11 (dual boot), set up before the first Windows build goes to a friend, roughly months 3 to 9 ([Windows builds](windows-builds.md)). A virtual machine can package a build, but with one graphics card it can't properly test it.
- **File names are case-sensitive.** `BP_Plant` and `bp_plant` are different files on Linux. The [naming rules](naming-and-folders.md) keep this from biting.
- **NVIDIA-only features** such as DLSS don't apply to your Radeon. On Linux, Unreal's own upscaler (TSR) does that job and is already on; AMD's FSR plugin only runs on Windows ([why](../demo/settings-and-accessibility.md#fsr-doesnt-work-here-use-tsr)).

## Habits that keep Linux stable

- **Snapshot before every system update.** A Mesa, kernel or driver update can break the editor's viewport on AMD cards. With a snapshot you roll back in minutes. It covers the system, not your project ([backups](backups-and-recovery.md) do that). On btrfs, use Snapper (Btrfs Assistant gives it buttons); on other file systems, use Timeshift. Update the system on a day off, not the evening before a build is due.
- **Week one: stress-test the editor.** Before building the game, create a throwaway project from the **Third Person** template (Lumen is on by default), turn on Nanite for a few meshes, and play for ten minutes. If the viewport goes black, flickers or freezes, sort that out first.
- **The Fab plugin is a separate download.** Epic's [Linux page](https://www.unrealengine.com/en-US/linux) offers it next to the engine, uncompiled. It's only needed once you start using Fab assets; ask Claude to build and install it then.

## Public repository and bought assets

This repository is public, so anyone can read the code and docs. That's fine for everything made for the game. **Bought assets are different:** Fab's license lets you share purchased assets with collaborators through a *private* repository, but not publish them for anyone to download ([Fab license summary](https://www.fab.com/cla)).

**Before committing the first bought asset, switch the repository to private:** on GitHub, open **Settings → General → Danger Zone → Change visibility → Make private**. Once a bought asset has been committed, don't make it public again: Git's history keeps every version of every file, deleted ones included, so the asset would go public with it. To show the code later, start a second repository without the history.

## Storage on GitHub

Unreal assets, textures, audio and models are stored with Git LFS. A free GitHub account includes **10 GiB of LFS storage and 10 GiB of downloads a month**. That's plenty for the one-room prototype. Bought asset packs are what fill it, since a single pack can be several gigabytes.

[Big files and GitHub's free space](saving-your-work.md#big-files-and-githubs-free-space) says how much is used, when it runs out, how to look, and how to make sure it never costs money.
