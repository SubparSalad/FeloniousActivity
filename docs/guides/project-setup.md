# Project setup

This gets the game's repository onto your PC and the Unreal project into it. Do it once. It takes an evening, most of it waiting for downloads.

> **Shortcut:** once Claude Code is installed on your PC (step 1), you can open it in the repository folder and say *"Follow docs/guides/project-setup.md and set up the Unreal project with me."* It will walk through the rest and do the file moves for you.

## 1. Install the tools

| Tool | What it's for | Where |
| --- | --- | --- |
| Epic Games Launcher, then **Unreal Engine 5.9** | The engine | [unrealengine.com](https://www.unrealengine.com/download) |
| **Visual Studio** with the *Game development with C++* workload | Builds the game's C++ code | [visualstudio.microsoft.com](https://visualstudio.microsoft.com/) (install the version Epic lists for 5.9) |
| **GitHub Desktop** | Saves your work to GitHub with buttons instead of commands | [desktop.github.com](https://desktop.github.com/) |
| **Git for Windows** | Lets Claude Code save work too; includes Git LFS for big files | [git-scm.com](https://git-scm.com/download/win) |
| **Claude Code** | Writes and builds the code with you | [claude.com/claude-code](https://claude.com/claude-code) |

Sign in to GitHub Desktop with the GitHub account that owns this repository.

## 2. Clone the repository

1. In GitHub Desktop, choose **File → Clone repository**, pick **FeloniousActivity**, and set the local path to a short folder such as `C:\Dev\FeloniousActivity`.
   - Keep the path short. Unreal hits Windows path-length limits in deep folders.
   - Don't put it in OneDrive, Dropbox or another synced folder. Syncing fights with Unreal and Git.
2. If GitHub Desktop asks to initialize **Git LFS**, say yes.

## 3. Create the Unreal project inside it

Unreal creates a new project in a new folder, so make it in a temporary place and move it in.

1. Open Unreal Engine 5.9. In the Project Browser choose **Games → Blank**.
2. Set **C++** (not Blueprint), **Desktop**, **Maximum** quality, and turn **Starter Content off**.
3. Name it `FeloniousActivity` and set the location to a temporary folder, such as `C:\Dev\Temp`. Click **Create**, wait for it to open, then close Unreal.
4. From `C:\Dev\Temp\FeloniousActivity`, move these into `C:\Dev\FeloniousActivity` (the repository):
   - `FeloniousActivity.uproject`
   - `Config`
   - `Content`
   - `Source`
5. Delete `C:\Dev\Temp`. Folders like `Binaries`, `Intermediate`, `Saved` and `DerivedDataCache` are rebuilt automatically and are never saved to GitHub.
6. Double-click `C:\Dev\FeloniousActivity\FeloniousActivity.uproject`. If it asks to rebuild modules, click **Yes**.

## 4. Make the first commit

1. Open GitHub Desktop. The **Changes** list should show `FeloniousActivity.uproject` and files under `Config/`, `Content/` and `Source/`, and nothing under `Saved/`, `Intermediate/` or `Binaries/`. If those appear, stop and ask Claude to check `.gitignore`.
2. In **Summary**, type `tools: add Unreal project`.
3. Click **Commit to main**, then **Push origin**.

The project is now saved on GitHub. From here on, follow [Saving your work](saving-your-work.md).

## 5. Connect Claude to Unreal

Turn on Epic's **Unreal MCP** plugin so Claude Code can work inside the editor ([Epic's guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-mcp-in-unreal-editor)). It's experimental, so work done through it goes on its own branch first; see [Saving your work](saving-your-work.md#trying-something-risky).

Leave Unreal's own **Revision Control** setting off for now. GitHub Desktop does the saving.

## Public repository and bought assets

This repository is public, so anyone can read the code and docs. That's fine for everything made for the game. **Bought assets are different:** Fab's license lets you share purchased assets with collaborators through a *private* repository, but not publish them for anyone to download ([Fab license summary](https://www.fab.com/cla)).

**Before committing the first bought asset, switch the repository to private:** on GitHub, open **Settings → General → Danger Zone → Change visibility → Make private**. You can make it public again later, after the bought assets are out of it or the game's code is all you want to show.

## Storage on GitHub

Unreal assets, textures, audio and models are stored with Git LFS. A free GitHub account includes **10 GiB of LFS storage and 10 GiB of downloads a month** ([GitHub's billing docs](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)). That's plenty for the one-room prototype. Bought asset packs are what fill it, since a single pack can be several gigabytes.

- Check usage at **github.com → Settings → Billing and licensing**.
- While the repository is public, anyone who clones it with its LFS files uses up your monthly download allowance too.
- With no payment method on file, GitHub blocks new LFS uploads once the storage is full. Nothing is lost, but you can't push new assets until there's room.
- When bought assets start to add up, the options are paying GitHub for more LFS storage, or moving `Content/` to Perforce, which the tech plan recommends for large art. Decide that before importing big packs, not after.
