# Your first build: when it stops, and what to do

A **build** turns C++ code into something Unreal can run. This page is for the two times you do it first:

1. **The new project**, in [week 1, session 5](first-month/week-1.md#session-5-make-the-real-project) of the first month.
2. **The simulation plugin**, in [build week 1](build-weeks/weeks-01-04.md#part-1-switch-the-simulation-plugin-on), about a month later.

It ends when the project opens in the editor. After that, use [Unreal on Linux](unreal-on-linux.md#when-things-go-wrong) and [When it doesn't work](build-weeks/when-it-doesnt-work.md).

> **Written ahead, not yet tried in Unreal.** Nobody has built this project yet. The commands were tried in fish with a stand-in for Unreal, and the problems come from Epic's pages and from people who hit them, mostly on 5.8 ([sources](#where-this-comes-from)). If you see something different, tell Claude what you see and fix this page together.
>
> Two things to know. Unreal 5.9 came out on 10 December 2026, so almost nobody has written about it on Linux yet. And Epic tests Unreal on Ubuntu and Rocky Linux, not on CachyOS: it usually works, but a problem here can be one Epic's pages don't mention.

**A first build that stops is normal.** It can't hurt your PC or anything already saved on GitHub.

## Find your problem

| Where you are | Go to |
| --- | --- |
| I haven't started, or I want to check my setup | [Before you build](#before-you-build) |
| Unreal's **Create** button gives an error | [The New Project window fails](#the-new-project-window-fails) |
| I'm moving the project into the repository | [Moving the project](#moving-the-project) |
| `generate-project-files.sh` or `build-editor.sh` stops | [The build stops](#the-build-stops) |
| The build worked, but the project won't open | [The editor won't open the project](#the-editor-wont-open-the-project) |
| I'm switching on the plugin | [The plugin's first build](#the-plugins-first-build) |

## Using the terminal

- **Open it:** press the **Meta** key (the Windows key), type `Konsole`, press **Enter**.
- **Paste a command:** copy it here, click in the terminal, press **Ctrl+Shift+V**, then **Enter**. Plain Ctrl+V doesn't work there.
- **Copy text out of it:** drag over the text with the left mouse button, then press **Ctrl+Shift+C**.
- **Know when it's finished:** the line with your name and a blinking cursor comes back.
- **Stop a command:** press **Ctrl+C**.

Never put `sudo` in front of a build, a script from `Tools/`, or Unreal. `sudo` runs things as the system's owner, and the files it makes are then locked to you. The few commands here that need it already have it. When it asks for your password, nothing shows as you type. That's normal.

## Before you build

Five checks, about two minutes. None of them changes anything. Paste them one at a time.

1. **Is Unreal where the scripts look?**

   ```fish
   ls -l ~/UnrealEngine/5.9/Engine/Binaries/Linux/UnrealEditor
   ```

   Good: one line that starts with `-rwx` and has your user name in it. Anything else: see [Unreal isn't found](#unreal-isnt-found-or-permission-denied).

2. **Is the graphics driver there?**

   ```fish
   vulkaninfo --summary
   ```

   Good: your Radeon is listed with `driverName = radv`. On the next line, `driverInfo` shows `Mesa` and a number. Epic asks for 24.2.8 at least and recommends 25.0.0 or newer. CachyOS is normally well past that.

   If it says *command not found* or *Unknown command*, the tools from [Project setup step 1](project-setup.md#1-install-the-system-packages) aren't there yet: run `sudo pacman -S --needed vulkan-radeon vulkan-tools` and try again. If the number is too low, take a [snapshot](project-setup.md#habits-that-keep-linux-stable) first, then update the system.

3. **Is there room on the disk?**

   ```fish
   df -h ~
   ```

   Read the **Avail** column. Under about 50 GB, make room first: Unreal's caches grow quickly. (50 is our own round number: Epic gives none for Linux.)

   The quickest room to win back is the Unreal zip in Downloads, once check 1 is good. For 5.8.3 the zip was about 37 GB and the unzipped Unreal about 72 GB; nobody has measured 5.9 yet. Don't delete the zip before Unreal has opened once, in case you need to [unzip it again](#unzip-it-again).

4. **Is Unreal closed?**

   ```fish
   pgrep -af Linux/UnrealEditor
   ```

   Good: it prints nothing. If it prints a line, go to the Unreal window, save with **File → Save All**, and close it with **File → Exit**.

5. **Is your work saved?** In VS Code, press **Ctrl+Shift+G**. If files are listed, commit them first, as in [Saving your work](saving-your-work.md#the-daily-loop).

## Building, and reading what it says

Close Unreal, then paste these two lines:

```fish
cd ~/Dev/FeloniousActivity
bash Tools/build-editor.sh 2>&1 | tee ~/build-log.txt
```

The part after the `|` also saves everything it prints in `build-log.txt` in your home folder, so nothing is lost when it scrolls away. Each build replaces that file.

**While it runs:** lines scroll past, many with two numbers such as `[12/87]`, which is how many steps are done. It can sit on one line for minutes. Leave it alone.

**How long:** not timed yet. The new, empty project should take a few minutes, because Unreal itself comes ready built and only your small part is compiled. The plugin's first build has more to compile. The fans will get loud. If no new line has come for half an hour, press **Ctrl+C** and [hand it to Claude](#building-and-reading-what-it-says).

**When it stops,** look for the line that starts with `Result:`. It's near the bottom.

| The line says | It means |
| --- | --- |
| `Result: Succeeded` | It worked. Open the project with `bash Tools/open-editor.sh` |
| `Result: Failed` and a reason in brackets | It stopped. The reason in brackets is vague, so look for the first error, below |
| No `Result:` line | It stopped before building anything. Read the last few lines |

**Find the first error.** One mistake often causes fifty errors, and only the first one matters:

```fish
grep -n -i -m 5 "error:" ~/build-log.txt
```

This shows the first five. If it prints nothing, look at the end instead: `tail -n 30 ~/build-log.txt`. Lines with `warning:` don't stop a build, unless they also say `error`. Unreal turns many warnings into errors.

**Then hand it to Claude.** You don't have to understand the error. In a terminal:

```fish
cd ~/Dev/FeloniousActivity
claude
```

When Claude is ready, paste:

> My first build stopped. The whole output is in ~/build-log.txt. Read docs/guides/first-build.md, find the first real error, tell me in plain words what it means, then fix it and build again. If it's a problem with my setup and not the code, tell me exactly what to type.

## Unreal isn't found, or "Permission denied"

| You see | Why | Do this |
| --- | --- | --- |
| *Can't find Unreal Engine at…* or *No such file or directory* | Unreal was unzipped one folder too deep, or somewhere else | [Find it and move it](#find-it-and-move-it) |
| The same message, but the file is there and its line starts with `-rw-` | The unzip lost the mark that says "this is a program" | [Unzip it again](#unzip-it-again) |
| *Permission denied* on `Build.sh` | The same | [Unzip it again](#unzip-it-again) |
| *Operation not permitted*, *Access to the path … is denied*, or `root` in the line from check 1 | Unreal was unzipped or run with `sudo`, so the files aren't yours | [Take the folder back](#take-the-folder-back) |

### Find it and move it

```fish
find ~ -maxdepth 8 -name UnrealEditor -path '*Binaries/Linux*'
```

It prints where Unreal is, such as `/home/you/Downloads/Linux_Unreal_Engine_5.9.0/Engine/Binaries/Linux/UnrealEditor`. If it prints nothing, unzip the download first.

Now open **Dolphin**, the file manager: press **Meta**, type `Dolphin`, press **Enter**.

**If the path has another folder between `5.9` and `Engine`,** Unreal is one folder too deep:

1. Click **Home** on the left, then double-click `UnrealEngine`, `5.9`, and the folder inside it, until you see a folder called `Engine`.
2. Press **Ctrl+A** to select everything there, then **Ctrl+X** to cut it.
3. Go back up to `5.9` with **Alt+Up** and press **Ctrl+V** to paste. `Engine` should now sit directly inside `5.9`.

**If the path has `UnrealEngine/5.9/Engine` in it,** Unreal is in the right place, so nothing needs moving. Run `echo $UE_ROOT`. If that prints a folder, the scripts are looking there instead: run `set -e UE_ROOT`, open a new terminal and try again.

**If it's anywhere else,** such as Downloads:

1. Go to the folder that has `Engine` directly inside it, then up one with **Alt+Up**. In the example that folder is `Linux_Unreal_Engine_5.9.0`.
2. Click it once, press **F2**, type `5.9` and press **Enter**.
3. Press **Ctrl+X** to cut it.
4. Click **Home** on the left and double-click `UnrealEngine`. If there's no such folder, right-click an empty spot, choose **Create New → Folder…**, type `UnrealEngine`, press **Enter**, and double-click it.
5. Press **Ctrl+V** to paste.

Then do [check 1](#before-you-build) again.

### Unzip it again

Some unzip tools drop the "this is a program" mark. The plain `unzip` command keeps it.

1. Install it: `sudo pacman -S --needed unzip`
2. Check the room on the disk with `df -h ~`. Unzipping needs about 75 GB in the **Avail** column (5.8.3 was 72 GB; 5.9 isn't measured).
3. In **Dolphin**, go to `UnrealEngine` in your home folder and click the `5.9` folder once. If the disk had less than about 150 GB available, press **Shift+Delete** and confirm: that deletes the broken copy for good and frees its space now. With more room than that, plain **Delete** moves it to the trash, which still takes up its space until you empty it.
4. Type `unzip`, then a space, but don't press Enter yet. Drag the Unreal zip from Dolphin onto the terminal. If a small menu appears, choose the one that pastes the location. Then type ` -d ~/UnrealEngine/5.9` (with a space in front) and press **Enter**. The whole line looks like this:

   ```fish
   unzip ~/Downloads/Linux_Unreal_Engine_5.9.0.zip -d ~/UnrealEngine/5.9
   ```

   Your zip's name can differ a little; dragging it in gets it right. Thousands of file names scroll past. It isn't timed yet: expect ten minutes or more, and wait for the line with your name to come back.

5. Do [check 1](#before-you-build) again. If it can't find the file, Unreal is one folder too deep: [find it and move it](#find-it-and-move-it). When the check is good and you used the trash, empty it to get the space back: right-click **Trash** on the left in Dolphin and choose **Empty Trash**.

### Take the folder back

This makes the Unreal folder yours again, and changes nothing else:

```fish
sudo chown -R $USER: ~/UnrealEngine
```

Some posts online say `chmod -R 777` instead. Don't: that lets every program on the PC change Unreal.

### `SetupToolchain.sh` isn't there

*No such file or directory* for `SetupToolchain.sh` is fine. That script downloads Unreal's own C++ compiler. People have reported since 5.1 that the ready-made Linux zip doesn't have the script, and that it brings the compiler with it. Epic's quickstart page still tells you to run it, and still names an older compiler; that part of the page is out of date. Check that your zip brought the compiler:

```fish
ls ~/UnrealEngine/5.9/Engine/Extras/ThirdPartyNotUE/SDKs/HostLinux/Linux_x64
```

Good: it lists a folder with `clang` in its name. For 5.9 that should be `v26_clang-20.1.8-rockylinux8`: Epic lists that compiler for 5.9, and the 5.8.3 zip had it in this folder. Not yet looked at in a 5.9 zip. If it's missing, stop and give Claude the exact message. Don't install `clang` from the CachyOS software app to fix it: Unreal needs its own.

## The New Project window fails

This is [Project setup step 5](project-setup.md#5-create-the-unreal-project-inside-the-repository), where you pick **Games → Blank** and, under **Project Defaults** on the right, **C++**. (Names from Epic's pages; not yet compared with the 5.9 window.)

**If the location shows an error in red,** Unreal may not understand the `~`. Type the full path instead. This prints it for you:

```fish
echo ~/Dev/Temp
```

**If you get *An error occurred while trying to generate project files*,** or it says the project couldn't be compiled, your project's settings are fine. The build behind the button failed. Look at the text in the error window:

- *Access … denied* or *Operation not permitted*: [take the folder back](#take-the-folder-back), then try **Create** again.
- *ICU package*: see [The build stops](#the-build-stops).
- `Uba`, `BUFFEROVERFLOW` or `CHAINED-SIGNAL`: [turn off the build accelerator](#turn-off-the-build-accelerator) for good, then try **Create** again.

Before you try again, close Unreal and delete the half-made project. In **Dolphin**, go to `Dev` in your home folder, click `Temp` once, and press **Delete**.

**If it still fails, go around it.** A Blueprint project needs no building, and Claude can add the C++ part afterwards. You end up with the same project.

1. Start Unreal and make the project again exactly as in Project setup, but under **Project Defaults** choose **Blueprint** instead of **C++**. Keep the name `FeloniousActivity`.
2. When it has opened, close it with **File → Exit**.
3. Move it in. There's no `Source` folder this time:

   ```fish
   mv ~/Dev/Temp/FeloniousActivity/FeloniousActivity.uproject ~/Dev/Temp/FeloniousActivity/{Config,Content} ~/Dev/FeloniousActivity/
   ```

4. Start Claude in the repository, as in [Building](#building-and-reading-what-it-says), and paste:

   > Unreal's New Project window couldn't make a C++ project, so I made a Blank Blueprint project called FeloniousActivity and moved it into this repository. Turn it into a C++ project for Unreal 5.9: add Source/ with the two Target.cs files and a FeloniousActivity module, and list the module in FeloniousActivity.uproject. Then run generate-project-files.sh and build-editor.sh until it says Result: Succeeded.

## Moving the project

This is part 4 of Project setup step 5: the `mv` command, then `rm`.

**Look before you run the `rm` command.** `rm` deletes for good, without the trash. First check that everything arrived:

```fish
ls ~/Dev/FeloniousActivity
```

You should see `FeloniousActivity.uproject`, `Config` and `Source` among the other folders. Only then remove `Temp`.

| You see | Do this |
| --- | --- |
| *cannot stat '…/Content': No such file or directory* | Nothing's wrong. A Blank project can have no content yet. Everything else was moved, and Unreal makes the folder when you save your first asset |
| *cannot stat* for the `.uproject` file | The project has another name or place. Run `ls ~/Dev/Temp` to see what's there. If the name is spelled differently, make the project again with exactly `FeloniousActivity`: renaming a C++ project by hand is fiddly |
| *cannot overwrite '…/Config': Directory not empty* | You moved it once already. If this is your second try at making the project, ask Claude: *"I have a half-moved Unreal project in ~/Dev/Temp and in this repository. Compare them and tell me which to keep before you delete anything"* |
| *No .uproject in … yet* from a script | The project isn't in the repository yet. Do the `mv` step |
| *More than one .uproject in …* | Two projects ended up there. Ask Claude which one to delete |

## The build stops

Look for your error's words in this table. If they aren't here, [hand it to Claude](#building-and-reading-what-it-says).

| You see | Why | Do this |
| --- | --- | --- |
| Words with `Uba` in them, `BUFFEROVERFLOW`, or `CHAINED-SIGNAL 11` | Unreal's **build accelerator**, which runs many compile steps at once, crashed. Your code is fine. It's been reported on Linux with 5.8, up to November 2026 | Run the same build again: one person says it usually works. If not, [turn the accelerator off](#turn-off-the-build-accelerator) |
| *Couldn't find a valid ICU package* | A language library that the build tool needs is missing | `sudo pacman -S --needed icu`, then build again. If it's still there, put `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1` and a space in front of the build command. Epic suggested that one for Unreal 5.0, and says 5.1 fixed it |
| *Platform Linux is not a valid platform to build* | Unreal can't find its own compiler | [Check for the compiler](#setuptoolchainsh-isnt-there) |
| *Operation not permitted*, *Access to the path … is denied* | Files that aren't yours | [Take the folder back](#take-the-folder-back) |
| *No space left on device* | The disk is full | Empty the trash and delete the Unreal zip from Downloads, then build again |
| It hangs at the start and prints nothing | Another build is still running, and this one waits its turn | Check for another terminal, or an Unreal window that's building. Let it finish or close it |
| *Killed*, or the whole PC crawls | Memory ran out. Unlikely with your 64 GB | Close the browser and other big programs, then build again |
| `fatal error:` and *file not found* | A file name in the code doesn't match, often only in upper and lower case | Claude fixes it |
| *undefined symbol* | The code compiled, but one piece is missing when they're joined together | Claude fixes it |
| *Couldn't find target rules file*, or a target that can't be found | The `Source` folder is missing or has another name | Run `ls Source` in the repository. You should see `FeloniousActivity` and two files ending in `.Target.cs`. If not, go back to [Moving the project](#moving-the-project) |
| *Targets with a unique build environment cannot be built with an installed engine* | A setting in a `.Target.cs` file needs a version of Unreal built from source | Tell Claude to take that setting out. You don't need another Unreal |

### Turn off the build accelerator

Builds are slower without it, and nothing else changes.

**Try it once:**

```fish
cd ~/Dev/FeloniousActivity
bash Tools/build-editor.sh -NoUBA 2>&1 | tee ~/build-log.txt
```

**If that helps, turn it off for good.** This also covers the builds that Unreal starts itself, such as the New Project window.

1. Make the settings folder and open a new file in VS Code:

   ```fish
   mkdir -p ~/.config/"Unreal Engine"/UnrealBuildTool
   code ~/.config/"Unreal Engine"/UnrealBuildTool/BuildConfiguration.xml
   ```

2. If the file already has text in it, stop and ask Claude to add the two settings. If it's empty, paste this into it with **Ctrl+V**:

   ```xml
   <?xml version="1.0" encoding="utf-8" ?>
   <Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
       <BuildConfiguration>
           <bAllowUBAExecutor>false</bAllowUBAExecutor>
           <bAllowUBALocalExecutor>false</bAllowUBALocalExecutor>
       </BuildConfiguration>
   </Configuration>
   ```

3. Press **Ctrl+S** to save, and close the tab.
4. Build again the normal way.

To turn it back on, delete that file. If a build says something is wrong with `BuildConfiguration.xml`, delete the file and paste again: a missing bracket is enough to break it.

### Start the build from clean

When the same error stays after it should be fixed, throw away the half-made build files. Unreal makes them again, and the next build takes as long as the first. Close Unreal, then:

```fish
cd ~/Dev/FeloniousActivity
rm -rf Binaries Intermediate Plugins/FeloniousSim/{Binaries,Intermediate}
bash Tools/generate-project-files.sh
bash Tools/build-editor.sh 2>&1 | tee ~/build-log.txt
```

Copy the `rm` line exactly. Those four folders hold only generated files. `Source`, `Content` and `Config` hold your work and are never on that list.

## The editor won't open the project

**"Unable to use cache graph 'Installed' because it has no writable nodes available"** with a VPN on (seen 26 December 2026 with NordVPN): the VPN switches IPv6 off, and Unreal only looks for its cache server (Zen) at an IPv6 address. Keep the cache in an ordinary folder instead: put this in `~/.config/Epic/Unreal Engine/Engine/Config/UserEngine.ini` (make the file if it's missing). It applies to your PC only, and Unreal warns that this kind of cache will go away in a later version.

```ini
[DerivedDataCacheStores]
LocalFiles=(Type=FileSystem, Path="%ENGINEVERSIONAGNOSTICUSERDIR%DerivedDataCache")

[DerivedDataCacheGraphs]
Installed=(ProjectPak, InstalledProjectPak, EnginePak=InstalledEnginePak, EnterprisePak, LocalFiles)
```

Start it so the output is saved:

```fish
cd ~/Dev/FeloniousActivity
bash Tools/open-editor.sh 2>&1 | tee ~/editor-log.txt
```

**The first start is slow.** Unreal compiles thousands of shaders. If CachyOS says the program isn't responding, choose to wait.

| You see | Do this |
| --- | --- |
| *The following modules are missing or built with a different engine version* | Click **Yes**. If that fails, close Unreal and [build with the script](#building-and-reading-what-it-says). If the script says `Result: Succeeded` and the message still comes, two Unreals may be mixed up: run `echo $UE_ROOT`. It should print nothing, or the folder you really use. Then [start from clean](#start-the-build-from-clean) |
| *Could not be compiled. Try rebuilding from source manually* | The same: [build with the script](#building-and-reading-what-it-says), which shows the real error |
| It says the project was made with a different version, and offers to convert it | Choose **Cancel**. The project is for 5.9, so another Unreal is opening it. Start it with `bash Tools/open-editor.sh` |
| Mouse clicks do nothing | It isn't in X11 mode. Start it with `bash Tools/open-editor.sh`, not by double-clicking |
| It closes, the view stays black, or the log says `VK_ERROR_DEVICE_LOST` | The graphics driver lost contact. People with Radeon cards, one from your card's family, hit this on 5.8.0, and it was reported fixed in 5.8.1. Try once without ray tracing: `bash Tools/open-editor.sh -NoRaytracing`. If that opens, tell Claude, so the setting can go in the project. Untried on 5.9. If it started after a system update, roll back to your [snapshot](project-setup.md#habits-that-keep-linux-stable) |
| The editor stays open, but the big view in the middle is black, or it freezes a short while after the view appears | Reported on 5.8 with Radeon cards, one of them an RX 6700, close to yours. No fix was posted. One person saw a change with older-style graphics: try `bash Tools/open-editor.sh -sm5`. Untried here. Whether it helps or not, save the output and tell Claude |
| *Unable to use default cache graph* | Unreal can't write its cache. Check the disk isn't full (`df -h ~`) and that the files are yours ([take the folder back](#take-the-folder-back)). If both are fine, try `bash Tools/open-editor.sh -NoZen -ddc=InstalledNoZenLocalFallback`, which worked for one person on 5.5. Untried on 5.9, and we couldn't find `-NoZen` on any of Epic's pages. If it changes nothing, tell Claude |
| It crashes as the first window appears, with `libcrypto` in the log | One person on Debian with 5.8 traced this to a smart card program called OpenSC. Run `pacman -Q opensc`. If it says the package wasn't found, that isn't it. If it's there, ask Claude before removing anything |

If none of these fit, start Claude in the repository and paste:

> The build succeeded but the editor won't open the project. The output is in ~/editor-log.txt, and there may be more in Saved/Logs and Saved/Crashes. Read docs/guides/first-build.md, find out why, and tell me exactly what to do.

**It worked when** the editor opens with an empty level and `FeloniousActivity` in the title. Close it, then go back to [Project setup step 6](project-setup.md#6-make-the-first-commit) and commit. From then on, there's always a working version to go back to.

## The plugin's first build

In [build week 1](build-weeks/weeks-01-04.md#part-1-switch-the-simulation-plugin-on), Claude switches on **Felonious Sim**, the plugin with the plant, selling and saving code. Expect this build to stop a few times.

**Why:** the simulation inside passes its own tests, but the part that talks to Unreal has never met the real Unreal. These can only be found out by building:

- Whether Unreal's **header tool** accepts our files. It reads the code before the compiler does and has its own rules.
- Whether all the pieces join up at the end (**linking**).
- Whether the data tables import through Unreal's window.
- Whether two players see the same thing.
- Whether the save files land on the disk as they should.
- Whether a few calls we couldn't find on Epic's pages are spelled right. Most are in the code that sends changes to other players.

A script already looks for the common mistakes on every change, without Unreal, so many errors should be gone before you start. What it can't see is [listed here](../../Tools/unreal-stubs/README.md#what-it-cant-see). Claude can run it with `python3 Tools/check-unreal.py`.

**Before you start:**

1. In VS Code, press **Ctrl+Shift+G** and check that no files are listed. If some are, commit them.
2. Look at the bottom left of VS Code. It shows the branch name. Once Claude has started, it should say `mcp/groundwork`, not `main`. Then `main` stays as it was, whatever happens.

**While Claude works:** it builds, reads the first error, fixes it and builds again. Your part is to keep Unreal closed and to ask what each fix was.

| What the error says | In plain words |
| --- | --- |
| *Unrecognized type … type must be a UCLASS, USTRUCT or UENUM* | The header tool met a type it doesn't know: a missing `#include`, or a spelling mistake |
| *#include found after .generated.h file* | Two lines are in the wrong order. The `.generated.h` one goes last |
| *… shares engine name …* | One of our types has the same name as one of Unreal's. Ours gets renamed |
| *undefined symbol* | Something is used that no listed module provides, often a missing line in `FeloniousSim.Build.cs` |

**If it's still failing after three fixes,** stop and paste:

> Stop fixing for a moment. List every build error you've met so far, what you changed for each, and what's left. Is it one cause or several? Check the names against Epic's 5.9 documentation and the list in Tools/unreal-stubs/README.md before the next try.

**If you've had enough for today,** nothing is lost. Paste:

> Commit what we have on this branch as work in progress, push the branch, and switch me back to main. Then build main, so the project opens like it did yesterday.

**It worked when** **Edit → Plugins** lists **Felonious Sim** with its box ticked. Carry on with build week 1.

## Where this comes from

Checked in December 2026. Reports from other people are marked with their version, because few were about 5.9 yet.

- Epic: [Linux quickstart](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-quickstart-for-unreal-engine), [Linux requirements](https://dev.epicgames.com/documentation/en-us/unreal-engine/linux-development-requirements-for-unreal-engine) (the compiler for 5.9, the drivers and the Linux versions Epic tests on) and [build settings](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-configuration-for-unreal-engine) (where `BuildConfiguration.xml` goes on Linux).
- Unreal 5.9's release: [Epic's forum, 10 December 2026](https://forums.unrealengine.com/t/unreal-engine-5-9-released/2880274). No Linux reports about 5.9 were found yet.
- The zip's size, what's inside it and the compiler's folder on 5.8.3: [one person's write-up on Arch Linux](https://yoimiyalove.top/posts/Linux/ue.html).
- `SetupToolchain.sh` missing from the zip: [forum, 5.1 and later](https://forums.unrealengine.com/t/linux-download-is-missing-script-setuptoolchain-sh-as-mentioned-in-documentation-for-compiler-toolset/754733). Not checked for 5.9. The compiler's folder is from [an older thread](https://forums.unrealengine.com/t/error-plataform-linux-is-not-valid-platform-to-build/471670).
- The accelerator crashing: [a new C++ project on 5.8.4](https://forums.unrealengine.com/t/why-can-i-create-unreal-projects-in-blueprint-but-not-c/2847897), where a Blueprint project worked, and [a build on 5.8](https://forums.unrealengine.com/t/compiler-crashes-on-linux-when-trying-to-compile-lyragame/2837349). Neither thread has a confirmed fix. Turning it off comes from the first thread and the [community wiki](https://unrealcommunity.wiki/linux-quickstart-faqs-8f7980), which had a similar problem. Epic's build settings page lists both settings in the file. `-NoUBA` isn't on Epic's pages; it was [seen working on 5.8](https://github.com/Nunley-Media-Group/nmg-game-dev/issues/202), on a Mac.
- Locked files: [a new project on Linux Mint](https://forums.unrealengine.com/t/problems-with-making-a-project-in-linux/2662802), and [an earlier one](https://forums.unrealengine.com/t/error-ue5-for-linux-trying-to-create-my-first-project/679914).
- The ICU message, answered by Epic: [forum, 5.0](https://forums.unrealengine.com/t/pre-compiled-linux-unreal-engine-installation/609358).
- *Unique build environment*: [forum](https://forums.unrealengine.com/t/unable-to-create-cpp-project-in-linux/1203078).
- Modules that stay *missing* after a good build: [forum, 5.3](https://community.gamedev.tv/t/missing-obstacleassault-modules-error-on-linux/242338). Its cause was never found.
- `VK_ERROR_DEVICE_LOST` on Radeon cards: [forum, 5.8](https://forums.unrealengine.com/t/ue-5-8-vulkan-on-linux-triggers-vk-error-device-lost-gpuvm-read-fault-on-amd-rx-9070-xt-with-radv/2730749).
- A black view and freezes on Radeon cards: [RX 6700, 5.8.2](https://forums.unrealengine.com/t/title-ue-5-8-2-linux-amd-radv-rdna2-lit-viewport-shader-editor-and-animation-editor-render-black-correlating-with-amdgpu-mode1-resets/2762967) and [freezes traced to the driver, 5.7 and 5.8](https://forums.unrealengine.com/t/vulkan-rhi-submits-batches-that-wait-on-binary-semaphores-before-the-corresponding-signal-operations-are-submitted-violates-vuid-vkqueuesubmit-pwaitsemaphores-03238-deadlocks-on-mesa-radv-linux/2734738).
- The cache message: [forum, 5.5](https://forums.unrealengine.com/t/derived-cache-data-hell-in-5-5-1-ubuntu-22/2227347). The OpenSC crash: [forum, 5.8](https://forums.unrealengine.com/t/unreal-engine-5-8-linux-crash-report-cef-nss-pkcs-11-segfault/2732164).
- The New Project window's names: Epic's [new project page](https://dev.epicgames.com/documentation/en-us/unreal-engine/creating-a-new-project-in-unreal-engine). X11 mode: Epic's [SDL3 notes](https://dev.epicgames.com/documentation/unreal-engine/updating-unreal-engine-on-linux-to-sdl3).
- `Result:` lines and step counts such as `[1/23]` match real 5.8 build output in the accelerator threads above. The unzip advice, the times and the entries with no link here are general knowledge of Unreal and Linux, not checked against a page.
