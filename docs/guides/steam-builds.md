# Steam builds

How the game gets onto Steam, how testers get in, and how to try it on a Steam Deck.

**When:** stage 4. One part is worth doing earlier: once you have a Deck to test on, [Part 6](#part-6-try-it-on-a-steam-deck) works from the first build and needs no Steam account for the game.

**Written ahead,** from Valve's own pages as they were in December 2026. Valve moves buttons around, so the names may differ. Its page wins.

**Yours to do, never Claude's:** signing agreements, paying, bank and tax details, and typing passwords. Claude can explain each question before you answer.

## Part 1: Join Steam

Start **at least two months** before you want anything public. The checks and waiting times add up ([joining](https://partner.steamgames.com/doc/gettingstarted/onboarding)).

1. Switch on **Steam Guard** for your Steam account, with the Steam app on your phone. In the app: the shield at the bottom, then follow the steps.
2. Open [partner.steamgames.com](https://partner.steamgames.com/steamdirect) and sign in with that account.
3. Go through the steps: your legal name and address, the agreements, the fee of $100 for one game, your bank account, and the tax questions. The names on the bank account, the tax form and the agreement have to match.
4. Wait for the check, usually 2 to 7 working days. Valve may ask for proof of who you are.
5. When you're in, you get an **App ID**, the game's number on Steam. Write it down. It isn't secret.

From paying the fee, it takes at least 30 days before the game can be released.

What goes on the page, and what to say about drugs and AI, is ready in the [store page draft](../marketing/steam-store-page.md) and the [checklist for each release](../research/age-ratings-and-stores.md#checklist-for-each-release).

## Part 2: Tell Steam what the game is made of

In Steamworks, in the browser. Everything here is under your game's page → **Edit Steamworks Settings**.

1. **Two depots.** Open **SteamPipe → Depots**. A depot is a box of files. One is there already, with the App ID plus 1 as its number. Name it `Linux` and set its operating system to **Linux + SteamOS**. Click **Add New Depot**, name it `Windows`, and set **Windows**.
2. **Both depots in the packages.** On the game's main page, open the package that developers get and check that both depots are listed. If they aren't, add them. A depot that's in no package reaches nobody.
3. **How it starts.** Open **Installation → General Installation**. Under launch options, add two:

   | | Linux | Windows |
   | --- | --- | --- |
   | Executable | `FeloniousActivity.sh` | `FeloniousActivity.exe` |
   | Operating system | Linux + SteamOS | Windows |

4. **What Linux it runs in.** Under **Installation → Linux Runtime**, choose **Steam Linux Runtime 4.0**.
5. **Say that both work:** on the store page's basic information, tick Windows and Linux under the supported systems.
6. **Cloud saves.** Open **Cloud**. Ask Claude to go through this page with you, with the [plan's list](../builds-and-releases.md#steam) of what to leave out.
7. **Publish.** Open the **Publish** tab, click **Prepare for Publishing**, then **Publish to Steam**, and type what it asks. This makes the settings live. It doesn't release the game.

## Part 3: Set up the upload

Once, on CachyOS.

1. **A second Steam account for uploading,** so a mistake with it can't touch your money. Make a new Steam account with another email address. In Steamworks, open **Users & Permissions → Manage Users**, add it, and give it only **Edit App Metadata** and **Publish App Changes To Steam** for this game.
2. **The tools.** In Steamworks, open [the SDK download page](https://partner.steamgames.com/downloads/list) and download the newest one. In Dolphin, extract it into `~/Dev/Steam`, so there's a folder `~/Dev/Steam/sdk`. **Never put it in the repository,** which is public: Valve's tools aren't yours to share.
3. **The upload list.** Open VS Code, click **File → New Text File**, paste this, and replace the numbers: `1000` with your App ID, `1001` with the Linux depot, `1002` with the Windows depot.

   ```text
   "AppBuild"
   {
       "AppID" "1000"
       "Desc" "0.2.0"
       "ContentRoot" "../Builds/0.2.0/"
       "BuildOutput" "output/"
       "Preview" "1"
       "Depots"
       {
           "1001"
           {
               "FileMapping"
               {
                   "LocalPath" "Linux/*"
                   "DepotPath" "."
                   "Recursive" "1"
               }
               "FileExclusion" "*steam_appid.txt"
           }
       }
   }
   ```

   Click **File → Save As…**, go to `Dev`, then `Steam`, and name it `felonious.vdf`.
4. Ask Claude:

   > Look at ~/Dev/Steam/felonious.vdf and at Valve's uploading page. Check every line against it, and that ContentRoot and BuildOutput lead to ~/Dev/Builds and ~/Dev/Steam/output. Don't put a password in any file.

## Part 4: Upload a build

1. Make the build with [Making a build, Part 4](making-a-build.md#part-4-a-build-for-somebody-else).
2. Open `~/Dev/Steam/felonious.vdf` in VS Code. Put the version in both places. Leave `"Preview" "1"`: that's a rehearsal, which uploads nothing. Save.
3. In the terminal, with your upload account's name in place of `ACCOUNT`:

   ```fish
   cd ~/Dev/Steam/sdk/tools/ContentBuilder/builder_linux
   bash steamcmd.sh +login ACCOUNT +run_app_build ~/Dev/Steam/felonious.vdf +quit
   ```

   It asks for the password, and the first time for a code from Steam Guard. Type them there. **Never put the password in the command or a file.**
4. It should end by saying the build was successful, and `~/Dev/Steam/output` has a list of the files. Look through it: there must be no `Symbols` folder, nothing ending in `.debug` or `.sym`, no `Saved` folder and no `steam_appid.txt`.
5. Change `"Preview" "1"` to `"Preview" "0"`, save, and run the same command again. Now it uploads.
6. In Steamworks, open **SteamPipe → Builds**. Your build is at the top, with its number. On the right, choose a branch in **Set build live on branch…**, such as `playtest`, click **Preview Change**, then **Set Build Live Now**.

**The Windows build:** copy the `Windows` folder from the Windows drive to `~/Dev/Builds/0.2.0/Windows` with a USB stick, and ask Claude to add its depot to the list. Upload both at once, so nobody gets half of a version.

**To go back to an older build,** set it live on the branch again. That's safe for saves as long as it's a [fix build of the same version](../builds-and-releases.md#versions-and-saves).

## Part 5: Let testers in

**Make the branch.** In Steamworks, **SteamPipe → Builds → Create new app branch**. Call it `playtest`, no spaces, and give it a password. With a password nobody even sees that it's there.

| Who | How |
| --- | --- |
| A few friends, before release | Request **Release State Override** keys under **Request Steam Product Keys**, and send each friend one. They click **Games → Activate a Product on Steam…** in Steam and type it in. Valve looks at every request. Never sell them |
| Many strangers | **Steam Playtest**, a free second app that Steamworks makes for you. People ask for access on the store page, and you let in as many as you like. It keeps reviews and wishlists apart from the game |
| People who own the game, later | The `playtest` branch: right-click the game → **Properties… → Game Versions & Betas**, type the password, and choose it |

Everybody who plays together needs the same build.

Before each one of these, go through the [checklist for each release](../research/age-ratings-and-stores.md#checklist-for-each-release).

## Part 6: Try it on a Steam Deck

This puts a build on the Deck like a real Steam game, without uploading anything. It needs the Deck and your PC on the same home network.

1. **On the PC,** open Steam and install Valve's **SteamOS Devkit Client**: type `steam steam://install/943760` in the terminal and press Enter, then follow Steam.
2. **On the Deck,** press the **STEAM** button → **Settings → System**, and switch on **Developer Mode**. Then **Settings → Developer**, scroll down, and choose **Pair new host**.
3. **On the PC,** start the Devkit Client. Your Deck shows in its list. Click **Register**. If it doesn't show, use **Add by IP**, with the number from the Deck's **Settings → Internet** → your network.
4. Confirm on the Deck.
5. On the PC, open the **Title Upload** tab and fill in:

   | Field | What to type |
   | --- | --- |
   | Name | `Felonious` |
   | Local Folder | the build's `Linux` folder, such as `/home/you/Dev/Builds/0.1.0/Linux` |
   | Start Command | `./FeloniousActivity.sh` |
   | Steam Play | Off. It's only for Windows builds |

6. Click **Upload**. On the Deck, the game is in the library as **Devkit Game: Felonious**.

Then check: [the speed](measuring-speed.md#on-a-steam-deck), the text at arm's length, and every screen with the Deck's own buttons (from demo version 6). The [list Valve checks](../settings-and-accessibility.md#steam-deck-when-the-demo-gets-there-stage-4) says what counts.

## If it doesn't work

| You see | Try |
| --- | --- |
| *Login Failure* | The account name or the Steam Guard code. Wait a few minutes after several tries: Steam locks you out for a while |
| *Failed to commit build* or missing rights | The upload account needs both rights from Part 3 |
| The build is there, but Steam says there's nothing to download | The depot is in no package. Part 2, step 2 |
| Steam says the executable is missing | The name in the launch options isn't exactly the file's name, capitals included |
| It starts from the folder but not from Steam | Check the Linux Runtime in Part 2, step 4. Then ask Claude to read Steam's log for the game |
| It won't let you set a build live on `default` | Do that in the browser. The upload command can't, on purpose |

**Sources:** Valve on [uploading](https://partner.steamgames.com/doc/sdk/uploading), [branches](https://partner.steamgames.com/doc/store/application/branches), [keys](https://partner.steamgames.com/doc/features/keys), [Playtest](https://partner.steamgames.com/doc/features/playtest), [cloud saves](https://partner.steamgames.com/doc/features/cloud) and [releasing](https://partner.steamgames.com/doc/store/releasing). Read in December 2026.

---

[← Windows builds](windows-builds.md) · [Builds and releases](../builds-and-releases.md)
