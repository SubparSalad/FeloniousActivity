# Windows builds

Unreal can't package this game for Windows on Linux ([why](../builds-and-releases.md#linux-and-windows)). So the Windows version is made on a second drive in your PC, with Windows 11 on it. CachyOS stays where it is, and stays the place where you make the game.

**When:** before the first Windows build goes to a friend, roughly months 3 to 9. Not for the fun check: testers can play on your PC or a Steam Deck.

**Written ahead.** Nobody has followed these steps on your PC. The Unreal and Microsoft parts come from their own pages; the advice on two drives comes from [CachyOS users](https://discuss.cachyos.org/t/dual-booting-cachyos-and-windows-on-2-seperate-ssd/34853) who did it. Read the whole page before you start.

**You need:** a second NVMe drive (1 TB is comfortable: Unreal, Visual Studio and the project take a few hundred GB), a USB stick of 16 GB or more that may be erased, a small screwdriver, and a free weekend. For activating Windows you need a licence, which costs money.

**Check first** that your motherboard has a second M.2 slot for the drive. Its manual says so, and whether using it switches off any other port.

## Part 1: Make the Windows stick

On CachyOS.

1. **Save your work.** Commit and sync everything in VS Code, and [make a backup](backups-and-recovery.md#the-weekly-backup) on another drive. Copy the builds you gave to people from `~/Dev/Builds` there too.
2. **Take a snapshot,** with Btrfs Assistant or Timeshift, as in [Project setup](project-setup.md#habits-that-keep-linux-stable).
3. **Download Windows.** In your browser, open [Microsoft's Windows 11 page](https://www.microsoft.com/software-download/windows11). Scroll to **Download Windows 11 Disk Image (ISO) for x64 devices**. Choose **Windows 11** in the list and click **Confirm**. Choose your language, click **Confirm**, and then **64-bit Download**. It's several gigabytes.
4. **Download Ventoy,** which makes a stick start from such a file. Open [its releases page](https://github.com/ventoy/Ventoy/releases), and under the newest one click the file that ends in `-linux.tar.gz`.
5. **Unpack it.** In Dolphin, open **Downloads**, right-click the Ventoy file, choose **Extract**, then **Extract archive here**.
6. **Unplug every other USB stick and USB disk,** so you can't pick the wrong one. Put in the stick to erase.
7. **Open the terminal in Ventoy's folder:** open the unpacked folder in Dolphin, right-click an empty spot, and choose **Open Terminal Here** (it may sit under **Actions**).
8. Type this and press Enter, then your password:

   ```fish
   sudo ./VentoyGUI.x86_64
   ```

9. In Ventoy's window, look at **Device**. It must show your stick, with the stick's size. **Everything on that device gets erased,** so stop if you're not sure.
10. Click **Install**, and confirm twice.
11. Pull the stick out and put it back. It shows in Dolphin as **Ventoy**. Copy the Windows file (it ends in `.iso`) onto it.
12. When it's done, right-click the stick in Dolphin's left column and choose **Safely Remove**. Wait for the message before you pull it out.

## Part 2: Install Windows on the second drive

**The one rule: the CachyOS drive isn't in the PC while Windows installs.** Windows' installer likes to put its starting files on another drive it finds. If yours isn't there, nothing can happen to it.

1. Shut the PC down. Switch off the power supply at the back and pull the plug.
2. Open the case. Touch bare metal on the case first, so you don't carry a static charge.
3. Unscrew the CachyOS drive, slide it out, and put it somewhere safe. If it's under a heat sink, the motherboard's manual shows how to take that off.
4. Put the new drive in the second slot and screw it down.
5. Plug the PC in, put the USB stick in, and switch it on. Press the key for the **boot menu** again and again right away. Which key it is stands on the first screen or in the manual: often **F8**, **F11** or **F12**.
6. Choose the stick. In Ventoy's menu, choose the Windows file, then **Boot in normal mode**.
7. Follow the installer: language, **Install Windows 11**, and your product key, or **I don't have a product key** to do that later. Choose the edition you have a licence for.
8. At **Where do you want to install**, there should be one drive, with unallocated space. That's the new one. Choose it and click **Next**.
9. When it restarts, take the stick out. Finish the questions about language, network and account.
10. **Let it update:** **Start → Settings → Windows Update → Check for updates**, until nothing is left. Restart when it asks.
11. **Install your graphics driver** from [AMD's page](https://www.amd.com/en/support/download/drivers.html): choose Radeon RX 6700 XT and Windows 11.
12. **Switch off Fast Startup,** which leaves drives half-closed: press the Windows key, type `control panel`, press Enter. Click **Hardware and Sound**, then **Power Options**, then **Choose what the power buttons do**. Click **Change settings that are currently unavailable**, untick **Turn on fast startup**, and click **Save changes**.
13. Shut down, pull the plug, and put the CachyOS drive back in its old slot.

**Choosing between them:** switch the PC on and press the boot menu key. CachyOS is on the old drive, **Windows Boot Manager** on the new one. If the PC starts Windows by itself and you want CachyOS, go into the BIOS (usually **Del** or **F2** at the start) and put the CachyOS drive first in the boot order.

**Never** let Windows "initialize" or "format" a drive it says it can't read. That's CachyOS.

**Done when:** both start, one after the other, from the boot menu.

## Part 3: Install the tools

In Windows, in this order.

**Visual Studio,** which compiles the game's C++:

1. Download the Community edition from [visualstudio.microsoft.com](https://visualstudio.microsoft.com/downloads/). Look at [Epic's page for 5.9](https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine) for which year's version to take.
2. Start the installer. On **Workloads**, tick **.NET desktop development**, **Desktop development with C++** and **Game development with C++**.
3. On the right, under **Game development with C++**, tick **C++ profiling tools**, **C++ AddressSanitizer** and **Unreal Engine installer**, and make sure a **Windows 11 SDK** is ticked.
4. Click **Install**. It's a long download.

**Unreal:**

1. Download the Epic Games Launcher from [unrealengine.com](https://www.unrealengine.com/download), install it, and sign in.
2. Click **Unreal Engine** on the left, then **Library** at the top, then the **+** beside **Engine Versions**.
3. Choose **5.9**, and check that the last number is the one you have on Linux. In the editor on CachyOS, **Help → About Unreal Editor** shows it. Two players can only join each other when both builds come from the same one.
4. Click **Install**.

**Git:**

1. Download [Git for Windows](https://git-scm.com/downloads/win) and install it. Leave every choice as it is. It brings Git LFS with it.
2. Press the Windows key, type `git bash`, press Enter. A terminal opens. Type these one at a time, with Enter after each:

   ```bash
   git config --global core.longpaths true
   git lfs install
   mkdir -p /c/Dev
   cd /c/Dev
   git clone https://github.com/SubparSalad/FeloniousActivity.git
   ```

   Once the repository is private, a window asks you to sign in to GitHub in the browser. Never type a password into the terminal.

## Part 4: Make the build

The Windows build is made from **exactly the same version** as the Linux one. Finish [Part 4 and Part 5 of Making a build](making-a-build.md#part-4-a-build-for-somebody-else) on CachyOS first, up to the tag on GitHub.

1. Start Windows. Open **Git Bash** and go to that version. With 0.1.0 as the example:

   ```bash
   cd /c/Dev/FeloniousActivity
   git fetch --tags
   git checkout v0.1.0
   git lfs pull
   ```

   Git says something about a *detached HEAD*. That's right: you're looking at a finished version, not working on one. **Don't change anything in the game on this drive.** Work happens on CachyOS.
2. In Explorer, open `C:\Dev\FeloniousActivity` and double-click `FeloniousActivity.uproject`. When it says modules are missing and asks to rebuild them, click **Yes**. That takes a while.
3. In the toolbar, click **Platforms → Windows**. Under **Binary Configuration**, click **Shipping**.
4. Click **Platforms → Windows → Package Project**. Make the folder `C:\Dev\Builds\0.1.0`, open it, and click **Select Folder**.
5. A box at the bottom right says when it's done. If it fails, click **Show Output Log** in it and copy the lines that say `Error` to Claude.
6. Open `C:\Dev\Builds\0.1.0\Windows` and double-click `FeloniousActivity.exe`. Play it from the start, as in the Linux guide. Its saves are in `%LOCALAPPDATA%\FeloniousActivity\Saved`: paste that into Explorer's address bar to go there.
7. Move any file ending in `.pdb` out of the `Windows` folder's subfolders into `C:\Dev\Builds\0.1.0\Symbols`. They're for reading crashes, like the `Symbols` folder on Linux.
8. Right-click the `Windows` folder and choose **Compress to… → ZIP File**. Name it `FeloniousActivity-0.1.0-windows.zip`.

The scripts in `Tools/` that make builds are for Linux. If you end up making Windows builds often, ask Claude for one that does steps 3 to 8.

**Give it away** the way you do the Linux one: a private link or a USB stick. Tell your friend:

> 1. Right-click the file and choose **Extract All…**, then **Extract**.
> 2. Open the new folder and double-click `FeloniousActivity.exe`.
> 3. Windows may say it protected your PC, because the game isn't signed or known. Click **More info**, then **Run anyway**. Only do that because the file came from me.

**Done when:**

- [ ] The Windows build starts, plays, quits and carries on from its save
- [ ] Its title screen shows the same number as the Linux one
- [ ] From stage 3: one PC on Linux and one on Windows can join each other

## Trying the Windows build on CachyOS

Good for a quick look, not instead of testing on Windows. Steam's Proton runs it:

1. Copy the zip to CachyOS and extract it.
2. In Steam, click **Games → Add a Non-Steam Game to My Library…**, then **Browse…**, choose `FeloniousActivity.exe`, and click **Add Selected Programs**.
3. Right-click it in your library, choose **Properties…**, then **Compatibility**. Tick **Force the use of a specific Steam Play compatibility tool** and choose the newest **Proton**.
4. Close the window and click **Play**.

## If it doesn't work

| You see | Try |
| --- | --- |
| The PC starts Windows every time | Put the CachyOS drive first in the BIOS boot order, as in Part 2 |
| CachyOS isn't in the boot menu at all | Shut down and check that the drive sits firmly. If it does, take the Windows drive out and start again: CachyOS should come up as before, because nothing on it was changed |
| The clock is wrong by some hours after switching | Linux and Windows read the PC's clock differently. In Windows: **Settings → Time & language → Date & time → Sync now**. CachyOS corrects itself when it's online |
| No drive to install to | The new drive isn't in properly, or the slot is shared with another port. Look in the BIOS whether it shows up |
| *Could not be compiled. Try rebuilding from source manually* | Right-click `FeloniousActivity.uproject`, choose **Show more options → Generate Visual Studio project files**, open the `.sln` file, and click **Build → Build Solution**. Copy the first red error to Claude |
| Textures or models are missing, or files are about 130 bytes | Git LFS didn't run. In Git Bash: `git lfs install`, then `git lfs pull` |
| A file isn't found that works on Linux | Two files whose names differ only in capital letters. Windows can't keep both. Tell Claude which |

---

[← Making a build](making-a-build.md) · [Builds and releases](../builds-and-releases.md) · [Steam builds →](steam-builds.md)
