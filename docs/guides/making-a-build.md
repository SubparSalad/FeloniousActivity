# Making a build

A *build* is the game as a folder of its own, which runs without Unreal. This guide makes one, checks it, and gives it to somebody. The why behind it is in [Builds and releases](../builds-and-releases.md).

**Before you start:** the project opens in the editor, and pressing **Play** works. If the project doesn't compile yet, start with [Your first build](first-build.md).

**Written ahead.** Nobody has followed these steps on a real project yet. When something looks different, tell Claude what you see, and the guide gets fixed.

**Time:** Parts 1 to 3 take an evening the first time, mostly waiting. After that a test build is one command.

## Part 1: Settings you set once

**Open the terminal in the project's folder.** You'll do this in every part.

1. Press the **Windows key** (KDE calls it Meta). The app launcher opens.
2. Type `konsole` and press **Enter**. A black window opens: the terminal.
3. Click in it, type this, and press **Enter**:

   ```fish
   cd ~/Dev/FeloniousActivity
   ```

   Nothing visible happens except that the line now ends in the folder's name. That's right.
4. To paste a command into the terminal, use **Ctrl+Shift+V**. Ctrl+V alone doesn't work there.

**Open the editor.** Type this and press Enter, then wait until the editor is up:

```fish
bash Tools/open-editor.sh
```

**Say which room the game starts in.** Without this, a finished build is a black screen.

1. In the editor, click **Edit** in the menu at the very top, then **Project Settings…**. A new window opens.
2. In the list on its left, under **Project**, click **Maps & Modes**.
3. If **Default Maps** is folded, click the small arrow beside it.
4. Click the box next to **Game Default Map**, type `L_Studio`, and click it in the list. From build week 20 on, choose `L_Title` instead.

**Say which rooms go into the build.**

1. In the same list on the left, under **Project**, click **Packaging**.
2. Click in the search box at the top of the window and type `list of maps`.
3. Next to **List of maps to include in a packaged build**, click the **+**. A new empty row appears.
4. Click the **…** at the end of the row, find `L_Studio`, click it, and click **Open**.
5. From week 20 on, click **+** again and add `L_Title` the same way.
6. Close the Project Settings window. It saves by itself.

**Save to GitHub.**

1. In the editor, press **Ctrl+Shift+S** to save everything.
2. In VS Code, press **Ctrl+Shift+G** to open **Source Control**. You should see files under `Config/`, and nothing else you don't recognize.
3. In the message box, type `tools: choose the maps that go into a build`, click **Commit**, and then **Sync Changes**.

## Part 2: A test build for yourself

1. In the editor, press **Ctrl+Shift+S**. Whatever isn't saved won't be in the build. Then close the editor.
2. In the terminal, type this and press Enter:

   ```fish
   bash Tools/package-game.sh
   ```

3. Wait. A lot of text goes by. The first time can take an hour or more, because Unreal prepares every material for the finished game. Later builds are much quicker. You can use the PC meanwhile.
4. It ends like this, with your own date:

   ```text
   Done in 48 minutes: /home/you/Dev/Builds/test-2027-03-14-1530
     Play it:      /home/you/Dev/Builds/test-2027-03-14-1530/Linux/FeloniousActivity.sh
     It saves in:  /home/you/Dev/Builds/test-2027-03-14-1530/Linux/FeloniousActivity/Saved/
   ```

5. **Play it.** With the mouse, select the whole line after **Play it:**, press **Ctrl+Shift+C** to copy it, **Ctrl+Shift+V** to paste it, and press Enter. The game opens in its own window.
6. Walk around. Pick something up. Try whatever you built last.
7. **Quit it.** Press the key left of **1** (`` ` ``). A line opens at the bottom of the game: the console. Type `quit` and press Enter.

**The first time only,** check the script against the editor. Unreal's own button and the script should ask for the same thing, and nobody has been able to compare them yet:

1. Open the editor again. In the toolbar, click **Platforms**, move to **Linux**, and click **Package Project**.
2. A window asks for a folder. Go to your home folder, then `Dev`, then `Builds`. Click **New Folder**, name it `editor-test`, open it, and click **Select Folder**.
3. When a small box at the bottom right says it's done, click **Window** at the top, then **Output Log**.
4. Ask Claude:

   > I packaged once with the editor's button and once with Tools/package-game.sh. Read the newest log in Saved/Logs, find the line with BuildCookRun, and compare its flags with the script's. Fix the script if the editor passes something it should.

5. Close the editor. In Dolphin (the file manager), go to `Dev/Builds` and delete `editor-test`.

## Part 3: See where it saves

A test build and a build for somebody else save in different places. This is worth seeing once, because a tester who starts on your save has a ruined session.

1. Play the test build for a minute and quit.
2. Open **Dolphin**: press the Windows key, type `dolphin`, press Enter.
3. Click **Home** on the left, then open `Dev`, `Builds`, your `test-…` folder, `Linux`, `FeloniousActivity`.
4. There should be a `Saved` folder now. Inside are `Logs`, `Config` and, once saving is switched on in build week 20, `SaveGames`.
5. Now press **Ctrl+H**. Hidden folders appear, the ones whose names start with a dot. Go to **Home**, `.config`, `Epic`. If there's a `FeloniousActivity` folder there with today's date, tell Claude: then the table in [Builds and releases](../builds-and-releases.md#two-kinds-of-build) is wrong and has to be fixed before the fun check.
6. Press **Ctrl+H** again to hide them.

Delete old `test-…` folders in `Dev/Builds` whenever you like: each is a few gigabytes. Their saves go with them.

## Part 4: A build for somebody else

This one has a version number, no console, and saves in the home folder. Do it for the fun check, and for every build that leaves your PC.

**Check the work first.** In the terminal:

```fish
bash Tools/test-sim.sh && bash Tools/check-repo.sh
```

It should end with *All clean*. If not, give Claude the lines with a ✗.

**Choose the number.** Type `python3 Tools/versions.py` and press Enter. It says what the next build can be called. The very first is **0.1.0**.

**Put the number in the game.**

1. Open the editor: `bash Tools/open-editor.sh`
2. Click **Edit → Project Settings…**.
3. On the left, under **Project**, click **Description**.
4. Click in the box next to **Project Version**, delete what's there, type the number, such as `0.1.0`, and press Enter.
5. Close the window, press **Ctrl+Shift+S**, and close the editor.

**Write down what changed.** Ask Claude:

> The next build is 0.1.0. Gather the changes for it as docs/changes/README.md says, and write its patch notes for somebody who has never heard of the project.

Claude runs one command that moves every change into the changelog and drafts the notes, then rewrites the draft, which is the file `0.1.0.md` in `docs/patch-notes`. Read it. They're your words to players, so change anything that doesn't sound like you.

**Save it to GitHub.** In VS Code: **Ctrl+Shift+G**, type `docs: release 0.1.0` as the message, click **Commit**, then **Sync Changes**. The script refuses to go on until this is done, so that every build can be made again.

**Make it.** In the terminal:

```fish
bash Tools/package-game.sh --shipping
```

It takes about as long as a first test build. The new folder is `Dev/Builds/0.1.0`:

| In it | What it's for |
| --- | --- |
| `Linux` | The game. This is what you play and test |
| `FeloniousActivity-0.1.0-linux.tar.gz` | The same game in one file. **Give people this one** |
| `Symbols` | Makes a crash readable. Keep it, and never give it away |
| `package.log` | What Unreal said while making it |

**Play it as if you were them.**

1. In Dolphin press **Ctrl+H**, then go to **Home**, `.config`, `Epic`, `FeloniousActivity`, `Saved`. If `SaveGames` is there, delete it: that's your own last run, and a new player doesn't have one.
2. Go to `Dev/Builds/0.1.0/Linux`. Right-click `FeloniousActivity.sh` and choose **Run in Konsole**.
3. Play from the very start until you've done everything once. There's no console now, so **Quit** in the menu has to work.
4. Look at the title screen. It should say 0.1.0.

**Done when:**

- [ ] The build starts, plays, quits and carries on from its save
- [ ] The title screen shows the right number (from build week 20)
- [ ] The key left of 1 does nothing

## Part 5: Give it to somebody

**On your own PC,** nothing more to do. Before each tester, delete the `SaveGames` folder as above. Everything about running the session is in the [playtest kit](../playtest/README.md).

**On their Linux PC or Steam Deck:**

1. Copy the `.tar.gz` file to a USB stick, or upload it to your Google Drive or Dropbox and share it with that person only. Don't put it on GitHub: this repository is public.
2. Send them this:

   > 1. On a Steam Deck, first hold the power button and choose **Switch to Desktop**.
   > 2. Copy the file to your **Downloads** folder.
   > 3. Right-click it and choose **Extract**, then **Extract archive here**.
   > 4. Open the new folder. Right-click `FeloniousActivity.sh`, choose **Properties**, then **Permissions**, make sure **Is executable** (or **Allow executing file as program**) is ticked, and click **OK**.
   > 5. Double-click `FeloniousActivity.sh`. If it asks, choose **Execute**.
   > 6. If anything goes wrong, tell me what you were doing, and send me the file `build-info.txt` from that folder.

3. In the same message, paste the [terms for a test build](../legal/player-license.md#for-a-test-build). Epic's license asks for them, even when the build is free. Add the [tester notice](../legal/privacy-notice.md#part-1-for-testers) if they haven't had it.

**On a Deck's own screen and buttons:** before the controller works in demo version 6 the Deck needs a mouse and keyboard. To start the game from the normal Deck screen: in Desktop Mode, open **Steam**, click **Games → Add a Non-Steam Game to My Library…**, click **Browse…**, choose `FeloniousActivity.sh`, and click **Add Selected Programs**.

**On Windows:** that needs [a Windows build](windows-builds.md).

### Mark it on GitHub

The tag is how the version check knows this build is out. Until you do this, you can still change 0.1.0 and make it again: delete its folder in `Dev/Builds` first.

1. Open `build-info.txt` in the build's `Linux` folder and find the line that starts with **Commit**. Keep it on screen.
2. In your browser, open [the repository's releases](https://github.com/SubparSalad/FeloniousActivity/releases) and click **Draft a new release**.
3. Click **Choose a tag**, type `v0.1.0`, and click **Create new tag: v0.1.0 on publish**.
4. Click **Target**, then the **Recent Commits** tab, and pick the commit whose letters match the first seven in `build-info.txt`. If you've changed nothing since, `main` is the same thing.
5. In **Release title**, type `0.1.0` and the build's short name.
6. Paste the patch notes into the big box, from the file `0.1.0.md` in `docs/patch-notes`. Leave out its first line, the title.
7. Attach nothing. Tick **Set as a pre-release**.
8. Click **Publish release**.
9. In the terminal: `git pull --tags`, then `python3 Tools/versions.py`. It should say the last build given out was 0.1.0.

## Part 6: When it crashes for somebody else

Ask them for four things:

1. What they were doing, and whether it happens again.
2. `build-info.txt`, from the folder with the game. It says exactly which build it is.
3. The `Saved` folder: in the file manager press **Ctrl+H**, go to **Home**, `.config`, `Epic`, `FeloniousActivity`, right-click `Saved`, and choose **Compress**. It holds their save, their settings, and any crash files.
4. The last lines in the terminal, if they can start it from one.

**Tell them when you ask:** these files can hold their computer's name and the name they log in with, and Claude will read them. Delete the files once the crash is fixed, or three months later at most.

Put what they send in `~/Dev/Playtests/`, never in the repository, and ask Claude:

> A tester's game crashed. Their files are in ~/Dev/Playtests/crash-0.1.0, and the build's symbols are in ~/Dev/Builds/0.1.0/Symbols. Work out what happened and file it as an issue without anything personal in it.

**Try this once on purpose,** so you know it works before it matters: play a *test* build, open the console with the key left of 1, type `debug crash`, and press Enter. The game closes. Then look for a `Crashes` folder inside the build's `Saved` folder. If there isn't one, tell Claude.

## If it doesn't work

| You see | Try |
| --- | --- |
| *Can't find Unreal Engine at…* | Unreal isn't at `~/UnrealEngine/5.9`. See [Unreal on Linux](unreal-on-linux.md#when-things-go-wrong) |
| *These changes aren't committed yet* | Commit and sync them in VS Code, then run the command again |
| *0.1.0 was already given out* | Raise **Project Version** as in Part 4. The message says to what |
| *…is already there* | You made this version before. If nobody else has it, delete that folder in `Dev/Builds` |
| *Unreal couldn't package the game* | The last line says where the log is, and what to paste to Claude |
| A black screen, but it doesn't crash | **Game Default Map** isn't set. Part 1 |
| Something is missing that's there in the editor | Nothing in the maps points at it, so Unreal left it out. Ask Claude to add its folder to **Additional Asset Directories to Cook** in Project Settings → Packaging |
| It closes at once | Start it from a terminal and read the last lines. With `store_deref` in them, it's the [AMD trouble from 5.8](../builds-and-releases.md#known-trouble-in-recent-unreal-versions): ask Claude to put `r.PSOPrecaching=0` under `[ConsoleVariables]` in the project's Linux engine settings, and package again |
| Double-clicking the `.sh` opens a text editor | Right-click it and choose **Run in Konsole** |
| Red debug text in a Shipping build | Project Settings → **Cooker**, untick **Compile Blueprints in development mode**, and package again |

---

[Builds and releases](../builds-and-releases.md) · [Measuring speed →](measuring-speed.md)
