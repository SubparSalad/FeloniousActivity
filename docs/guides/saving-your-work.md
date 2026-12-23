# Saving your work

Every working version of the game goes to GitHub, so a mistake costs you minutes, not weeks. This page is the daily habit, how to undo things, and what to do when Git stops with a message. You can also ask Claude Code to do any step: *"commit this as a feature and push it."*

Copies outside GitHub, and copies of your game's save, are in [Backups and recovery](backups-and-recovery.md).

> **What has been tried.** On 22 December 2026 the Git commands and the VS Code buttons here were tried on a practice copy with stand-in files (Git 2.43, Git LFS 3.8, VS Code 1.151, fish). Nothing that Unreal does has been tried, and the steps on github.com come from GitHub's own help pages. If you see something different, tell Claude and fix this page together.

## Find what you need

| You want to | Go to |
| --- | --- |
| Set Git up, once | [Set up once](#set-up-once) |
| Save today's work | [The daily loop](#the-daily-loop) |
| Take something back | [Undoing mistakes](#undoing-mistakes) |
| Understand a message from Git | [When Git stops](#when-git-stops) |
| Try something you might throw away | [Trying something risky](#trying-something-risky) |
| Know when GitHub's free space runs out | [Big files and GitHub's free space](#big-files-and-githubs-free-space) |

## Saved, committed, pushed

Three different things, and only the last one survives a dead drive.

| | How | Where it is then |
| --- | --- | --- |
| **Saved** | **Ctrl+Shift+S** in Unreal | In a file on your PC. The version before it is gone |
| **Committed** | **Commit** in VS Code | In Git's history on your PC. You can always come back to it |
| **Pushed** | **Sync Changes** in VS Code | On GitHub as well |

**One rule keeps Unreal and Git out of each other's way: close Unreal before Git changes your files.** That means before you pull, sync, discard, undo, revert or switch branches. (**Sync Changes** pulls before it pushes.) Committing is fine with Unreal open, as long as everything in it is saved.

**When Unreal asks to save as it closes,** the answer depends on why you're closing it:

- **To pull or sync:** save, then look at the list in VS Code again. If a file has come back, commit it too.
- **To undo something:** choose **Don't Save**. Saving would write the mistake back.

## Set up once

1. Press the **Meta** key (the Windows key), type `Konsole`, press **Enter**. A terminal opens.
2. Copy these three lines, click in the terminal, press **Ctrl+Shift+V**, then **Enter**:

   ```fish
   git lfs install
   git config --global pull.rebase false
   git config --global core.editor "code --wait"
   ```

The first prints *Git LFS initialized*. The other two print nothing, which means they worked. What they do:

- **Line 1** makes Git store Unreal's big files the right way.
- **Line 2** matters because Claude also adds work to GitHub. When both you and GitHub have something new, Git joins the two. Without this line, **Sync Changes** stops with a box that only says *Git: From https://github.com/…*, which explains nothing.
- **Line 3** is for when Git wants you to confirm a message. It opens in VS Code as a tab called `MERGE_MSG`. Close the tab with **Ctrl+W** and Git carries on. Without this line, it opens in a terminal program that's hard to get out of.

The first time you sync, VS Code asks whether to *periodically run "git fetch"*. Click **Yes**. It then shows you when there's something new on GitHub.

## The daily loop

### Start

1. **Close Unreal** if it's open.
2. In VS Code, press **Ctrl+Shift+G**. The **Source Control** panel opens on the left.
3. **Look at the list under Changes.** It should be empty. If it isn't, that's work from last time: commit it (below) or [discard it](#you-havent-committed-it).
4. **Pull.** Move the mouse over the line that says **Changes** at the top of the panel, click the **⋯** at its right end, then **Pull**. Do this every time, even with one PC: Claude may have merged something since yesterday.
5. **Build and open.** In the terminal:

   ```fish
   cd ~/Dev/FeloniousActivity
   bash Tools/build-editor.sh
   bash Tools/open-editor.sh
   ```

   The build is needed when the pull brought new code. When it didn't, it should be done quickly.

### Work

1. **Pick one small feature** from the [roadmap](../roadmap.md), such as "a plant that grows in three stages". Describe it to Claude in plain words: what the player does and what should happen.
2. **Test it.** Press **Play** in Unreal. When it involves anything networked, also test with two players: next to Play, open the **⋮** menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**.

### Save

1. **Save in Unreal.** **File → Save All** (**Ctrl+Shift+S**).
2. **Read the list.** In VS Code, press **Ctrl+Shift+G**. Every changed file is there, with a letter:

   | Letter | Means |
   | --- | --- |
   | **M** | You changed this file |
   | **U** | A new file Git hasn't seen before |
   | **D** | You deleted this file |

   It should only show files you expect. Nothing under `Saved/`, `Intermediate/` or `Binaries/` should ever appear. Clicking an Unreal file says it's *binary or uses an unsupported text encoding*. That's normal: only Unreal can show what's in it.
3. **Write what you did.** Click the box that says **Message** and type one line that starts with its type:

   | Type | Use it for |
   | --- | --- |
   | `feature:` | Something new the player can do or see |
   | `fix:` | Something broken that now works |
   | `balance:` | Numbers: prices, timings, growth rates |
   | `art:` | Models, materials, lighting, sound, animation |
   | `performance:` | Faster or lighter, nothing else changes |
   | `docs:` | Docs, guides and patch notes |
   | `tools:` | Repo setup, scripts and editor tools |

   Example: `feature: plant grows through three stages`
4. **Commit.** Click **Commit**. The first time, a box says there are *no staged changes*. Click **Always**, and it won't ask again.
5. **Check.** In the terminal, `bash Tools/check-repo.sh`. It should end with *All clean*. If it shows a line with ✗, give that line to Claude before you go on.
6. **Push.** Close Unreal, click **Sync Changes**, then **OK**. When the button says **Commit** again, your work is on GitHub.

If the change is something a player would notice, write it down before you commit: in VS Code's file list, right-click the folder `docs/changes`, choose **New File…**, type a name such as `added-watering-can.md` and press **Enter**. Then type one or two sentences and press **Ctrl+S**. [Writing down a change](../changes/README.md) has an example. Or ask Claude to do it.

The same in a terminal, if you prefer. First look at what changed:

```fish
cd ~/Dev/FeloniousActivity
git status
```

If the list is what you expect, close Unreal and commit, with your own message between the quotes:

```fish
git add -A && git commit -m "feature: plant grows through three stages"
```

Then this. The `&&` between the parts means *only go on if that worked*, so nothing is pushed when the check finds a problem:

```fish
bash Tools/check-repo.sh && git pull && git push
```

If a list fills the terminal and a `:` sits at the bottom, press **q** to leave it.

### Habits that keep you out of trouble

- **One feature per commit.** Small commits are easy to undo. A week of work in one commit isn't.
- **Commit before every big change.** If the next step goes wrong, you can go straight back.
- **Push at the end of every session**, even when the work is half done.
- **Don't change the same level or Blueprint in two places at once,** such as on two branches. Git can't join two versions of an Unreal file. You'd have to [keep one and lose the other](#two-versions-of-the-same-unreal-file).
- **Never commit passwords, keys or payment details.** The repository ignores common key files such as `.env`, and GitHub blocks pushes that contain known secret formats, but check anyway.

## Undoing mistakes

**Close Unreal first, and choose Don't Save if it asks.** It holds files in memory, and its next save would put the mistake back. Then find your case:

| What happened | Go to |
| --- | --- |
| You changed, deleted or broke something today | [You haven't committed it](#you-havent-committed-it) |
| You clicked **Commit** too early, or the message has a typo | [You committed it, but haven't synced](#you-committed-it-but-havent-synced) |
| A commit on GitHub broke something | [It's already on GitHub](#its-already-on-github) |
| One level or Blueprint was better last week | [Bring back one old file](#bring-back-one-old-file) |
| You deleted a file and committed that | [Bring back a deleted file](#bring-back-a-deleted-file) |
| You want to see the whole game as it was | [Look at an old version](#look-at-an-old-version) |
| You threw away something you needed | [You discarded too much](#you-discarded-too-much) |
| You committed a password or a key | Change that password first, wherever it's used. Once it's been on GitHub, taking it out again isn't enough. Then ask Claude to remove it |
| Anything else, such as a deleted branch | Stop, change nothing, and ask Claude. Git keeps committed work for weeks even when it looks gone |

Undoing changes the project, not your run in the game. The save isn't in Git, so [it stays as it was](backups-and-recovery.md#your-games-save).

### You haven't committed it

1. In VS Code, press **Ctrl+Shift+G**.
2. Right-click the file and choose **Discard Changes**.
3. Read the box:
   - **Discard File** puts back the last committed version. What you changed since then is gone for good.
   - **Move to Trash** appears for a new file (**U**). You can still get it back from the trash.
4. Open Unreal and check.

To throw away everything at once: the **⋯** beside **Changes**, then **Changes → Discard All Changes**. Read that box twice.

**Not sure yet?** Put the changes aside: the **⋯** beside **Changes**, then **Stash → Stash (Include Untracked)**, and press **Enter**. The project is back at your last commit. To get the changes back: **⋯ → Stash → Pop Latest Stash**. Don't leave work in there for days, because it's easy to forget.

### You committed it, but haven't synced

The **Sync Changes** button is still there, with an arrow up and a number.

- **Take the commit back:** the **⋯** beside **Changes**, then **Commit → Undo Last Commit**. Nothing is lost. The files are back in the list, ready to commit again or discard.
- **Only the message is wrong:** do the same, fix the message in the box, and click **Commit** again.

### It's already on GitHub

You add a new commit that cancels the bad one. History stays whole, so this is always safe.

**If it came in as a pull request:** open [the pull requests on GitHub](https://github.com/SubparSalad/FeloniousActivity/pulls?q=is%3Apr+is%3Amerged), click the one that broke things, scroll to the bottom, click **Revert**, then **Create pull request** and **Merge pull request** ([GitHub's steps](https://docs.github.com/en/pull-requests/how-tos/merge-and-close-pull-requests/reverting-a-pull-request)). Then pull.

**If it's a commit of your own:**

1. In VS Code, press **Ctrl+Shift+G**. The history is under **Graph**, at the bottom.
2. Right-click the bad commit and choose **Copy Commit Hash**. That's the commit's long name. Pick the commit that made the change, not one called *Merge…*: Git refuses to revert those this way.
3. In the terminal, type this with your commit's name in place of `384787a` (**Ctrl+Shift+V** pastes it):

   ```fish
   cd ~/Dev/FeloniousActivity
   git revert --no-edit 384787a
   ```

4. Build and test. Then close Unreal and click **Sync Changes**.

If it says **CONFLICT**, a later commit changed the same file. Type `git revert --abort`, which puts everything back, and use [Bring back one old file](#bring-back-one-old-file) for the file you care about, or ask Claude.

### Bring back one old file

1. In VS Code, press **Ctrl+Shift+G**. If the file is in the list, commit it first. The old version is about to replace it, and Git won't ask.
2. Press **Ctrl+Shift+E**, find the file, right-click it and choose **Copy Relative Path**.
3. In the terminal, list the commits that changed it, newest first. Type the first part and paste the path after it:

   ```fish
   cd ~/Dev/FeloniousActivity
   git log --oneline -- Content/FeloniousActivity/Maps/L_Studio.umap
   ```

4. Each line starts with a short name such as `384787a`. Take the last one from when it was good, and use it here:

   ```fish
   git restore --source=384787a -- Content/FeloniousActivity/Maps/L_Studio.umap
   ```

5. Open Unreal and look. Unreal files point at each other, so an old one can miss something you've renamed since.
6. If it's right, commit it. If not, close Unreal, right-click the file in **Source Control** and choose **Discard Changes**. You're back at your last commit.

### Bring back a deleted file

1. List every file that was ever deleted, newest first, each under the commit that deleted it:

   ```fish
   cd ~/Dev/FeloniousActivity
   git log --oneline --diff-filter=D --name-only
   ```

2. Find your file. Take the short name of the commit above it and the file's path, and put them here. The `~1` matters: it means *the commit just before that one*, when the file still existed.

   ```fish
   git restore --source=384787a~1 -- Content/FeloniousActivity/Maps/L_Studio.umap
   ```

3. Open Unreal, check the file, and commit it.

### Look at an old version

1. Commit everything, so the list in **Source Control** is empty.
2. [Copy your save](backups-and-recovery.md#copy-it). Pressing **Play** in an older version writes to your save straight away, and can drop the parts it doesn't know.
3. Copy the commit's name from the **Graph** as above, and type:

   ```fish
   git switch --detach 384787a
   bash Tools/build-editor.sh
   bash Tools/open-editor.sh
   ```

4. Look around, but don't save or commit anything here.
5. Close Unreal, choose **Don't Save** if it asks, and go back:

   ```fish
   git switch main
   bash Tools/build-editor.sh
   ```

6. If you pressed **Play** in the old version, [put your copy of the save back](backups-and-recovery.md#put-it-back) before you play again.

### You discarded too much

| What it was | Where to look |
| --- | --- |
| A new file you moved to the trash | **Dolphin** (the file manager) → **Trash** on the left → right-click the file and choose to restore it |
| An older version of a file that's still there | [Bring back one old file](#bring-back-one-old-file) |
| A file you deleted, and then committed that | [Bring back a deleted file](#bring-back-a-deleted-file) |
| Something you saved in Unreal but never committed | Unreal's own copies, below. They may be a little older |

**Unreal's own copies.** The editor keeps automatic copies in the project's `Saved/Autosaves` and `Saved/Backup` folders. After a crash it offers to restore them when it starts, in a window called **Restore Packages**. To use one by hand, ask Claude:

> I lost changes to L_Studio that I never committed. Unreal is closed. Look in Saved/Autosaves and Saved/Backup for the newest copy, tell me its date, and put it back only after I say yes. Don't delete anything.

(From people on Epic's forum: [the folders](https://forums.unrealengine.com/t/how-can-i-recover-previous-saves/278281), [putting one back](https://forums.unrealengine.com/t/how-do-i-restore-from-an-auto-save/292188). Not tried here.)

### Never do these

- **Force push,** or `git push --force`. It can wipe history on GitHub. If anything suggests it, stop and ask Claude.
- **`git clean` with an `x`,** such as `git clean -fdx`. Websites suggest it to "clean" a project. It deletes everything Git ignores, and that includes your game's save.
- **Delete the project's `Saved` folder** because a video says so. [Your game's save is in it](backups-and-recovery.md#your-games-save). `Intermediate` is the safe one to delete.

## When Git stops

Nothing here loses work. Read the message, find its words, and do that one thing.

| You see | It means | Do this |
| --- | --- | --- |
| A box that only says *Git: From https://github.com/…*, or *Need to specify how to reconcile divergent branches* | Line 2 of [Set up once](#set-up-once) is missing | Do the setup, then **Sync Changes** again |
| *rejected … (fetch first)* | GitHub has something you don't | Close Unreal, pull, then push |
| *There are merge conflicts*, or **CONFLICT** | The same file changed in two places | For a `.umap` or `.uasset`: [Two versions of the same Unreal file](#two-versions-of-the-same-unreal-file). For anything else, such as a page or a `.csv`: type `git merge --abort`, then ask Claude to pull and join the two. Choosing one side there would drop the other's lines |
| *Your local changes … would be overwritten* | You have uncommitted work in a file Git wants to change | Commit it, then try again. Don't stash it for this: a conflict is harder to solve that way |
| *Unable to create … index.lock: File exists* | Another Git is still busy, or one crashed | Wait a minute and try again. If it stays, close VS Code and Claude Code, then delete the file it names: `rm ~/Dev/FeloniousActivity/.git/index.lock` |
| Unreal can't open many files, and they're all about 130 bytes | The big files weren't downloaded, only their labels | `git lfs install`, then `git lfs pull` |
| A push is refused because a file is over 100 MB | Its type isn't stored as a big file yet | Undo nothing yourself. Give Claude the message: the file may sit a few commits back, and it has to come out of each one |
| A push is refused with a message about LFS and a budget or quota | GitHub's free space is full | [Big files and GitHub's free space](#big-files-and-githubs-free-space). Your commits are safe on your PC |
| *object file … is empty* or *bad object HEAD*, often after a power cut | Git's own records are damaged | [Git's records are damaged](backups-and-recovery.md#gits-records-are-damaged) |
| Anything else | | Copy the exact words to Claude |

### Two versions of the same Unreal file

Git joins two versions of a text file line by line. It can't do that with a level or a Blueprint, so you choose one.

**Until you've chosen, the file on your disk is broken:** Git has put a few lines of text where your level was. Your version isn't lost, but don't open Unreal, and don't commit.

**Not sure? Go back to before the pull:**

```fish
cd ~/Dev/FeloniousActivity
git merge --abort
```

Everything is as you left it. If it says *There is no merge to abort*, see [after a stash](#if-it-happened-after-pop-latest-stash) instead. Now you can ask Claude, or open your version in Unreal and write down what you changed.

**Ready to choose?** Pull again so the conflict is back. In VS Code the file is under **Merge Changes**: right-click it and choose **Reveal in Explorer View**, then right-click it there and choose **Copy Relative Path**. Then type *one* of these, with your file's path.

To keep the version from your PC:

```fish
git checkout --ours -- Content/FeloniousActivity/Maps/L_Studio.umap
```

Or to take the one from GitHub:

```fish
git checkout --theirs -- Content/FeloniousActivity/Maps/L_Studio.umap
```

Then finish:

```fish
git add Content/FeloniousActivity/Maps/L_Studio.umap
git commit --no-edit
```

Open Unreal and check the file. Then close it and click **Sync Changes**. The version you didn't choose is still in the history, so you can [bring it back](#bring-back-one-old-file) or copy its changes over by hand.

**Don't use VS Code's *Accept All Current* and *Accept All Incoming* for Unreal files.** They're made for text. In the test they left the broken file on the disk.

#### If it happened after Pop Latest Stash

Then don't use the steps above. `--ours` and `--theirs` mean the opposite there, and there's no merge to abort. Your stashed work is safe: Git keeps the stash when it can't join it. Close Unreal, and ask Claude:

> Pop Latest Stash gave a conflict in an Unreal file. The stash is still there. Tell me which version is mine and which is from GitHub, with their dates and sizes, and put back the one I choose. Don't drop the stash until I've checked it in Unreal.

## Trying something risky

Work done through the Unreal MCP plugin, or any experiment you might throw away, goes on its own branch.

1. Close Unreal. Click the branch name (`main`) at the bottom left of VS Code, then **Create new branch…** in the list that opens. Type a name for the work, such as `mcp/plant-stages` or `try/new-lighting`, and press **Enter**.
2. Work and commit as usual, then click **Publish Branch**. `main` stays untouched.
3. When it works, open the repository on GitHub, click **Compare & pull request**, then **Create pull request**. Read what changed, wait until the checks at the bottom of the page have a green tick, and click **Merge pull request**. The pull request checklist reminds you what to check.
4. Go back to `main`: close Unreal, and make sure the list in **Source Control** is empty. Click the branch name at the bottom left, choose `main`, and pull.

If it didn't work out, commit what's there on the branch anyway, then do step 4. Uncommitted changes come along to `main` when you switch, and that's what the branch was meant to prevent. Nothing is lost on `main`, and the branch stays there in case you want it later.

## Big files and GitHub's free space

Unreal files, textures, sounds and models are too big for plain Git, so they go through **Git LFS** (Large File Storage). It's automatic: `.gitattributes` lists the file types. You notice it in one place, GitHub's limits.

**What's free** (checked 22 December 2026, [GitHub's billing page](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)):

| | Free | This project today |
| --- | --- | --- |
| Storage | 10 GiB | About 0.16 GiB, counted from the project's history |
| Downloads | 10 GiB a month | Every fresh copy of the project uses about 0.16 GiB |
| One file | [2 GB at most](https://docs.github.com/en/repositories/working-with-files/managing-large-files/about-git-large-file-storage) | The biggest is 10 MB |

**Every version counts, whole.** Change one lamp in a 20 MB level and commit it, and GitHub stores another 20 MB. Deleting the file later [doesn't give the space back](https://docs.github.com/en/repositories/working-with-files/managing-large-files/removing-files-from-git-large-file-storage). So the number only goes up.

**When it runs out:**

| If each week adds | The free space lasts |
| --- | --- |
| 25 MB | More than 7 years |
| 100 MB | Almost 2 years |
| 400 MB | About 6 months |
| 1.6 GB | 6 weeks |
| Bought packs of 3 GB each | Three packs |

The gray-box prototype should stay near the top of that table. That's a guess, because no Unreal files are in the project yet. It gets tight when real art starts, or on the day you commit bought packs.

**Look once a month.** In the terminal:

```fish
du -sh ~/Dev/FeloniousActivity/.git/lfs
```

That's every big file your PC has a copy of, which is close to what GitHub counts. The exact number is on GitHub: your picture at the top right → **Settings** → **Billing and licensing**. At **5G**, stop and talk to Claude about what comes next.

**What happens when it's full.** With no payment method on your account, GitHub doesn't charge you. It refuses new big files, and a fresh copy of the project gets only labels instead of the files. When the month's *downloads* are used up, big files stop working until the 1st of the next month. What's on your PC keeps working either way.

**Make sure it can never cost money.** If you ever add a card to GitHub, open [your billing settings](https://github.com/settings/billing), click **Budgets and alerts**, and check that Git LFS has a budget of **$0** with **Stop usage when budget limit is reached** ticked ([GitHub's steps](https://docs.github.com/en/billing/how-tos/set-up-budgets)). Without a budget, GitHub bills everything past the free part.

**Making it last:**

- Commit a level when something works, not after every small move.
- Keep bought packs out of Git for as long as you can. Fab lets you download them again, and they [can't be in a public repository anyway](project-setup.md#public-repository-and-bought-assets).
- Keep packaged games out. They go in `~/Dev/Builds`.
- While the repository is public, anybody who downloads it with its big files uses up *your* monthly downloads. Making it private ends that.

**When it does fill up,** there are three ways on, and the choice is yours: pay GitHub ([$0.07 a month for each extra GiB](https://github.com/pricing/calculator?feature=lfs) when last seen), start a fresh repository without the old history after a [full backup](backups-and-recovery.md#the-weekly-backup), or move `Content/` to Perforce, which the tech plan recommends for large art. Ask Claude to lay them out before you import big packs, not after.

## Making a build

A build is the game as a folder of its own, for people without Unreal. [Making a build](making-a-build.md) goes through it click by click: the version number, the [changelog](../../CHANGELOG.md) and the [patch notes](../patch-notes/README.md) (one command [gathers both](../changes/README.md#when-the-notes-go-out)), the build, and the tag on GitHub.

Two things to know before then:

- **Builds stay out of the repository** and off GitHub's releases, which anyone can open. They go in `~/Dev/Builds`.
- **Every build somebody else gets has its own version number and tag,** such as `v0.1.0`. That's how the checks know which saves are out there.

---

[Backups and recovery →](backups-and-recovery.md) · [Working with Claude](working-with-claude.md) · [Unreal words](unreal-words.md#saving-your-work)
