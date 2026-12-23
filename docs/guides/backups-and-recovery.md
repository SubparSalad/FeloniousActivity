# Backups and recovery

How to keep copies of the project and of your game's save, and how to get everything back when a drive dies, a folder disappears or a run is ruined. The daily habit of committing and syncing is in [Saving your work](saving-your-work.md). This page is for everything GitHub doesn't cover.

> **What has been tried.** On 22 December 2026 every command here was run in fish on a practice copy with stand-in files, recoveries included. Copying and putting back a save was tried with the game's real save code, outside Unreal. Not tried: anything inside Unreal, the clicks in Dolphin on Plasma, a real external drive, creating a repository on GitHub, and Claude's part in rescuing work from a damaged folder. If you see something different, tell Claude and fix this page together.

**Something is wrong right now?** Go to [When something goes wrong](#when-something-goes-wrong). Don't delete anything first.

## Three copies

| Copy | How | How often | What it survives |
| --- | --- | --- | --- |
| Your PC | You work on it | Always | Nothing. It's the one that breaks |
| GitHub | **Commit** and **Sync Changes** | Every session | A dead drive, a lost PC, most mistakes |
| One file on another drive | [The weekly backup](#the-weekly-backup) | Once a week | Losing your GitHub account, and everything GitHub doesn't have |

**What GitHub doesn't have:**

| What | Where it is |
| --- | --- |
| Your game's save | In the project's `Saved` folder, which Git leaves out on purpose |
| Work you haven't committed and synced | Only on your PC |
| Notes and logs from playtests | `~/Dev/Playtests`. They're about real people, so they stay off GitHub |
| Screenshots of the game as it grows, and your marketing notes | `~/Dev/Marketing`. [Pictures pile up fast](../marketing/screenshots.md#taking-a-picture-click-by-click), and the gray ones can't be taken again |
| Builds you gave to people, and their `Symbols` | `~/Dev/Builds` |

**A system snapshot isn't one of the copies.** On CachyOS, Snapper is set up to save [only the system, not your home folder](https://wiki.cachyos.org/configuration/btrfs_snapshots/), and the project is in your home folder. The snapshot is also on the same drive, so it dies with it. Snapshots are for undoing a bad system update, and rolling one back leaves your project as it is.

## Get ready once

**You need** an external drive or a USB stick with some free space. Today a backup takes well under 1 GB. It grows with the project. If you don't have one, you don't have to buy anything: make the `Felonious-backups` folder in your home folder instead, follow the same steps there, and upload the finished file to your own Google Drive or Dropbox, not shared with anyone. In step 5 of the backup, leave out the word `Playtests`: those are notes about real people, and they don't belong on somebody else's servers.

1. Plug the drive in. Open **Dolphin**: press the **Meta** key (the Windows key), type `Dolphin`, press **Enter**.
2. Click the drive in the list on the left.
3. Right-click an empty spot, choose **Create New → Folder…**, type `Felonious-backups`, and press **Enter**. That's your backup folder.
4. Open the terminal: press **Meta**, type `Konsole`, press **Enter**. Paste this with **Ctrl+Shift+V** and press **Enter**:

   ```fish
   mkdir -p ~/Dev/Saves ~/Dev/Playtests ~/Dev/Marketing/pictures
   ```

   It makes three folders in `Dev`, if they aren't there yet: one for copies of your game's save, one for playtests, and one for screenshots and marketing notes.
5. **Save your GitHub recovery codes.** If you lose your phone and don't have these, you may never get back into your account. On GitHub, click your picture at the top right → **Settings** → **Password and authentication** → next to **Recovery codes**, click **View**, then **Print** or **Download** ([GitHub's page](https://docs.github.com/en/authentication/securing-your-account-with-two-factor-authentication-2fa/configuring-two-factor-authentication-recovery-methods)). They work like passwords: keep them on paper or in a password manager, never in the project. If the page doesn't show them, two-factor sign-in isn't on yet. Turn it on there first.

## The weekly backup

About ten minutes, mostly waiting. Pick a fixed day, such as Sunday evening.

1. **Commit and sync** what works, as in [the daily loop](saving-your-work.md#save).
2. **Close Unreal, the game and VS Code,** so no file changes halfway.
3. **Get every old version of the big files.** Your PC only downloads the newest ones by itself. In the terminal:

   ```fish
   cd ~/Dev/FeloniousActivity
   git lfs fetch --all
   ```

   It only downloads what's missing, so it's usually quick. Without this step, the backup may not have everything it takes to rebuild the project and its history on GitHub.
4. **Go to the backup folder.** Plug the drive in, open `Felonious-backups` in Dolphin, and press **F4**. A terminal opens at the bottom of the window, already in that folder.
5. **Make the backup.** Paste this into that terminal:

   ```fish
   tar --zstd -cf felonious-(date +%F).tar.zst -C ~/Dev --exclude={Intermediate,DerivedDataCache,Binaries,Saved/Cooked,Saved/StagedBuilds} FeloniousActivity Saves Playtests Marketing
   ```

   It prints nothing and can take a few minutes. It packs the project with its whole history, your saves, your playtests and your screenshots into one file with today's date, such as `felonious-2027-03-14.tar.zst`. What it leaves out are folders Unreal makes again by itself.
6. **Check it.** A backup you haven't checked is a guess. This compares every file in it with the ones on your PC:

   ```fish
   tar -df felonious-(date +%F).tar.zst -C ~/Dev && echo "Good backup"
   ```

   | It says | Do |
   | --- | --- |
   | *Good backup* | You're done |
   | *Mod time differs* or *Size differs*, with a file's name | Something changed that file meanwhile. Close everything and do steps 5 and 6 again |
   | *Unexpected EOF*, *Read error* or *No space left* | The file is incomplete, usually because the drive is full. Delete it, make room, and do step 5 again |
   | *File too large* while making it | The drive uses an old format that stops at 4 GB a file. Ask Claude how to change that. It means erasing the drive |

7. **Take the drive out safely.** In that terminal type `exit` and press **Enter**, then click **Home** on the left, so nothing is using the drive any more. Right-click the drive on the left, choose **Safely Remove**, and wait until it says you can. Then unplug it and keep it somewhere else than in the PC. A drive that's always plugged in breaks along with everything else.

**Which to keep:** the newest four, plus one from each month. Delete the rest in Dolphin when space runs low.

**After every build you give to somebody,** copy its whole folder, such as `Dev/Builds/0.1.0`, onto the drive too. You only need to do it once per build. Without its `Symbols` folder, [a crash in that build can't be read](../builds-and-releases.md#crash-reports).

## Your game's save

Your run (the plant, the money, the customers) is in a folder called `Felonious`. Saving gets switched on in [build week 20](build-weeks/weeks-19-22.md), so before that there's nothing to copy. There can be three different runs on your PC:

| You play | The save is in |
| --- | --- |
| In the editor, with **Play** | `~/Dev/FeloniousActivity/Saved/SaveGames/Felonious` |
| A test build | Inside the build: `~/Dev/Builds/test-…/Linux/FeloniousActivity/Saved/SaveGames/Felonious`. Delete the build and the run goes with it |
| A build for somebody else | `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious`. Press **Ctrl+H** in Dolphin to see `.config` |

The last two come from other people's reports, so [see where it saves](making-a-build.md#part-3-see-where-it-saves) with your first build.

The weekly backup includes the first one. For the other two, copy them as below, with the folder from this table in place of the first one in the command.

**The game already protects itself** from crashes and power cuts: it writes every change as it happens and keeps a spare ([how it works](../../Plugins/FeloniousSim/Saving.md)). A copy is for what it can't undo: a run you ruined, a test that needs the same starting point every time, or a deleted folder.

### Copy it

Do this before a test you might want to repeat, before [looking at an old version](saving-your-work.md#look-at-an-old-version), and before a build that changes how the game saves.

1. Stop playing. In the editor, press **Stop**. In a build, quit the game.
2. In the terminal:

   ```fish
   cp -r ~/Dev/FeloniousActivity/Saved/SaveGames/Felonious ~/Dev/Saves/Felonious-(date +%F-%H%M)
   ```

   It prints nothing. In `Dev/Saves` there's now a folder such as `Felonious-2027-03-14-2130`.
3. In Dolphin, press **F2** on that folder and add a few words that say what it is, such as `Felonious-2027-03-14-2130 day 12 before rent`.

**Always copy the whole folder, never one file out of it.** The files belong together: `Run.fasave` is the run as it was when you last slept or started the game, and `Run.fajournal` is everything since. In the test, a copy without the journal lost everything since then. From a mix of two copies the game loads a moment of one of them, often an older one, and leaves the rest out.

### Put it back

1. **Stop playing and close Unreal.** If the game is running, it stops saving as soon as you put the old files back.
2. In Dolphin, open `Dev/FeloniousActivity/Saved/SaveGames`. In a fresh copy of the project these folders don't exist yet: make them with a right-click and **Create New → Folder…**, and skip step 3.
3. Click `Felonious`, press **F2**, and rename it to `Felonious-old`. Don't delete it until you've seen the other one work.
4. Open `Dev/Saves` in a second window (**Ctrl+N**), click the copy you want, press **Ctrl+C**, go back to the first window and press **Ctrl+V**.
5. Press **F2** and rename it to exactly `Felonious`, with a capital F and nothing after it.
6. Open it. `Run.fasave` should be directly inside. If there's another folder instead, you're one level too deep, and the game would start a new run.
7. Play. When it's the right run, delete `Felonious-old`.

### When the game says something about the save

| It says | It means | Do |
| --- | --- | --- |
| *The save files are damaged and no good copy was found* | The save and its spare are both broken. Nothing was overwritten | [Put a copy back](#put-it-back) |
| *… was saved by a newer version of the game* | You're running an older game than the one that saved. The run is fine and was left alone | Go back to the newer version, or put back a copy from before |
| *Another copy of the game opened this save* | Two games are open | Keep playing in the newer one, close the other |
| *The game couldn't write its save* | Usually a full disk | Make room, then play on. The next change saves everything |
| *The game can't write to its save folder*, and *progress won't be saved* | Nothing you do from here on is kept | **Stop playing.** Look at the disk first: `df -h ~` shows how much is free under **Avail**. If there's room, give the message to Claude. Then start the game again |

## When something goes wrong

| What happened | Go to |
| --- | --- |
| A change broke the game | [Undoing mistakes](saving-your-work.md#undoing-mistakes) |
| The project folder is gone | [The project folder is gone](#the-project-folder-is-gone) |
| Git says *object file … is empty* or *bad object HEAD* | [Git's records are damaged](#gits-records-are-damaged) |
| The drive died, or you have a new PC | [A new PC or a new drive](#a-new-pc-or-a-new-drive) |
| The repository on GitHub is gone, or you can't get into your account | [GitHub is gone](#github-is-gone) |
| Unreal broke after a system update | Roll back to [the snapshot from before](project-setup.md#habits-that-keep-linux-stable). Your project isn't touched |

### The project folder is gone

1. In Dolphin, click **Trash** on the left. If `FeloniousActivity` is there, right-click it and choose to restore it. Done.
2. If not, get it from GitHub. In the terminal:

   ```fish
   gh repo clone SubparSalad/FeloniousActivity ~/Dev/FeloniousActivity
   cd ~/Dev/FeloniousActivity
   bash Tools/generate-project-files.sh
   bash Tools/build-editor.sh
   ```

3. That's everything you ever synced. For your save, and for work you hadn't synced, go on with [Open a backup](#open-a-backup).

### Open a backup

This unpacks a backup *beside* your project, so nothing gets overwritten.

1. Plug the drive in, open `Felonious-backups` in Dolphin, and press **F4**.
2. Look at the names, choose the newest, and use its date here:

   ```fish
   mkdir ~/Dev/Old-2027-03-14 && tar -xf felonious-2027-03-14.tar.zst -C ~/Dev/Old-2027-03-14
   ```

   If it says *File exists*, you've opened this one before. Delete that `Old-…` folder in Dolphin first, so old and new files don't mix.

3. In Dolphin, `Dev/Old-2027-03-14` now holds `FeloniousActivity`, `Saves`, `Playtests` and `Marketing` as they were that day.
4. **Your save:** in there, open `FeloniousActivity/Saved/SaveGames`, copy the `Felonious` folder, and [put it back](#put-it-back).
5. **Work you hadn't synced:** ask Claude:

   > ~/Dev/Old-2027-03-14/FeloniousActivity is a backup of this project. Compare it with ~/Dev/FeloniousActivity and list anything in the backup that isn't on GitHub: changed files, commits, branches and stashes. Copy nothing until I've seen the list.

6. When you have everything, delete the `Old-…` folder.

### Git's records are damaged

A power cut can leave Git's own files half-written. Your levels and code are usually fine. You get a fresh copy of the project and bring your unsynced work over.

1. Close Unreal, VS Code and Claude Code.
2. Put the damaged folder aside and get a fresh one:

   ```fish
   mv ~/Dev/FeloniousActivity ~/Dev/FeloniousActivity-broken
   gh repo clone SubparSalad/FeloniousActivity ~/Dev/FeloniousActivity
   ```

3. **Let Claude look for what only the damaged folder has.** Commits you hadn't synced, a branch you hadn't published and stashes aren't on GitHub, and copying files doesn't bring them along. In the terminal, `cd ~/Dev/FeloniousActivity` and `claude`, then paste:

   > ~/Dev/FeloniousActivity-broken is my old project folder. A power cut damaged its Git records. ~/Dev/FeloniousActivity is a fresh copy from GitHub. Don't change anything in the broken folder. Tell me which branch it was on, and which commits, branches, stashes and changed files in it aren't on GitHub. Rescue what you can into the fresh copy, on the same branch, and don't commit until I've seen the list.

4. **Your save:** in Dolphin, open `Dev/FeloniousActivity-broken/Saved/SaveGames`, copy the `Felonious` folder, and [put it back](#put-it-back) in the fresh project.
5. Build, open Unreal, and check everything you worked on lately. Keep `FeloniousActivity-broken` until your next two weekly backups are made, then delete it.

### A new PC or a new drive

1. Install CachyOS, then do [steps 1 to 4 of Project setup](project-setup.md#1-install-the-system-packages): the packages, the tools, Unreal, and signing in to GitHub. Step 4 brings the project back. Skip step 5, because the Unreal project already exists.
2. Build and open it:

   ```fish
   cd ~/Dev/FeloniousActivity
   bash Tools/generate-project-files.sh
   bash Tools/build-editor.sh
   bash Tools/open-editor.sh
   ```

   The first start is slow, because Unreal prepares everything again.
3. For your save, playtests and unsynced work: [Open a backup](#open-a-backup). Copy `Saves`, `Playtests` and `Marketing` from the unpacked folder into `Dev`.

### GitHub is gone

**You can't sign in:** use one of your recovery codes on the page that asks for the code from your phone.

**You deleted the repository by accident:** GitHub keeps it for 90 days. Click your picture → **Settings** → **Repositories** → **Deleted repositories** → **Restore** ([GitHub's page](https://docs.github.com/en/repositories/creating-and-managing-repositories/restoring-a-deleted-repository)). It can take an hour to appear there.

**It's really gone:** your PC, or the project inside a backup, has the whole history. It goes into a new, empty repository. That's free, but do it with Claude:

> The GitHub repository is gone for good. Follow "GitHub is gone" in docs/guides/backups-and-recovery.md with me: make a new private repository, then push everything from this folder to it.

These are the steps Claude follows, with your GitHub name for `NAME`:

```fish
cd ~/Dev/FeloniousActivity
gh repo create FeloniousActivity --private
git remote set-url origin https://github.com/NAME/FeloniousActivity.git
git lfs push --all origin
git push --all origin
git push --tags origin
```

If `git lfs push` says files are *missing*, this folder doesn't have every old version. Use the project from your newest backup instead. Issues and the talk on pull requests were only on GitHub, and don't come back.

## Practice it once

A recovery you've done before is dull. One you haven't is frightening. On a quiet evening, before you need it:

- [ ] Make a weekly backup and see *Good backup*.
- [ ] [Open it](#open-a-backup), and look inside `FeloniousActivity`. Your folders are there.
- [ ] Get a second copy from GitHub: `gh repo clone SubparSalad/FeloniousActivity ~/Dev/Practice`. In Dolphin, open `Practice/SourceArt/Growing` and play one of the sounds. If it plays, the big files came along.
- [ ] Delete `Dev/Practice` and the `Old-…` folder.
- [ ] From week 20: copy your save, play a day, put the copy back, and check that you're back at the earlier day.

## Your calendar

| When | What |
| --- | --- |
| Every session | Pull at the start, commit and sync at the end |
| Every week | [The weekly backup](#the-weekly-backup) |
| Every month | [Look at GitHub's free space](saving-your-work.md#big-files-and-githubs-free-space), and delete old backups |
| Before a system update | [Take a snapshot](project-setup.md#habits-that-keep-linux-stable) |
| Before a risky test or an old version | [Copy your save](#copy-it) |
| After giving somebody a build | Copy its folder to the drive |

---

[← Saving your work](saving-your-work.md) · [Making a build](making-a-build.md) · [How the save works](../../Plugins/FeloniousSim/Saving.md)
