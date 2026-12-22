# Builds and releases: working notes

*Checked on 21 and 22 December 2026. Most pages were read as stored copies, so look again before acting on a number that costs money or time.*

**Status: research done, plan not written yet.** These notes hold what was checked for the build and release plan, what turned up on the way, and the choices the plan will be built on. The plan itself, the step-by-step guides and the scripts come next. [What's left](#whats-left) has the list.

## Two things that need fixing

### Week 24 clears the wrong folder, unless the build is a Shipping build

[Week 24](../guides/build-weeks/weeks-23-26.md#week-24-the-fun-check) and the [playtest kit](../playtest/README.md#before-every-session-with-someone-else) say to delete `~/.config/Epic/FeloniousActivity/Saved/SaveGames/Felonious/` before each tester. Where a packaged game saves depends on the kind of build:

| Build | Saves, settings, logs and crashes go to |
| --- | --- |
| In the editor | `Saved/` in the repository |
| Packaged, **Development** (what **Package Project** makes unless you change it) | `Saved/` inside the build's own folder, such as `~/Dev/Builds/FunCheck/Linux/FeloniousActivity/Saved/` |
| Packaged, **Shipping** | `~/.config/Epic/FeloniousActivity/Saved/` |

So with the default Development build, that step deletes nothing and the second tester starts on the first tester's save. Sources: forum answers on [Linux saves](https://forums.unrealengine.com/t/where-are-the-saves-in-linux-packaged-builds/473170) and on [Development against Shipping](https://forums.unrealengine.com/t/is-it-different-setting-development-shipping/1925987). Epic's own pages don't say, so check it with the first packaged build: play a minute, then see which folder appeared.

Week 24 also expects the sim readout to be gone. That needs Shipping too, because it opens from the console and only Shipping [removes the console](https://dev.epicgames.com/documentation/unreal-engine/build-configurations-reference-for-unreal-engine).

**The plan's answer:** Development for your own test builds, and Shipping for any build somebody else plays, the fun check included. The pages to correct are week 24, the playtest kit's checklist, the session log's "in a packaged build" line and the plugin's `Saving.md`.

Shipping has costs to plan for: [no log by default](https://forums.unrealengine.com/t/enable-logging-in-shipping-build-using-installed-builds/1805603), and probably no on-screen message when a save fails, because `SaveGameSubsystem.cpp` shows it as a debug message (from memory: not checked).

### The save may record Unreal's version instead of the game's

`SaveGameSubsystem.cpp` stores `FApp::GetBuildVersion()` as the build that saved last. On an engine installed from Epic's zip that is probably Unreal's own version, the same for every build of the game (from memory: [Epic's page](https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/FApp/GetBuildVersion) only says it's a unique string for the build). The fix would be to read **Project Version** from the game's settings, as [this answer](https://forums.unrealengine.com/t/how-to-get-the-project-version-in-a-blueprint/461882) does.

## Linux builds

- **Epic's way:** **Platforms → Linux → Package Project**, or the same from a terminal ([Linux quickstart](https://dev.epicgames.com/documentation/unreal-engine/linux-development-quickstart-for-unreal-engine?lang=en-US)). The full command, from [Epic's container guide](https://dev.epicgames.com/documentation/unreal-engine/quick-start-guide-for-using-container-images-in-unreal-engine?lang=en-US), is `Engine/Build/BatchFiles/RunUAT.sh BuildCookRun` with `-platform=Linux -clientconfig=Shipping -project=… -noP4 -utf8output -cook -build -stage -prereqs -pak -archive -archivedirectory=…`. A script can wrap that and stamp the version.
- **Before the first one:** set the **Game Default Map**, or the packaged game is a black screen, and give the game its own quit button ([Epic](https://dev.epicgames.com/documentation/unreal-engine/packaging-your-project)).
- **Players need** kernel 4.18 and glibc 2.28 or newer, with RADV 24.2.8 or newer on AMD ([Epic](https://dev.epicgames.com/documentation/unreal-engine/linux-development-requirements-for-unreal-engine)).
- **If a packaged build crashes on start on an AMD card:** 5.8's did, on desktops and on the Deck, with `Unimplemented intrinsic instr: @store_deref` in the output. The workaround was `r.PSOPrecaching=0` under `[ConsoleVariables]` in the Linux engine settings file. A forum user reports Epic closed it as [fixed for 5.9](https://forums.unrealengine.com/t/ue-5-8-2-steam-deck-linux-vulkan-compute-pso-precaching-crashes-radv-aco-store-deref/2771073). Nothing in the part of 5.9's notes that could be read confirms it, and this PC's RX 6700 XT uses the same driver, so try this first.
- **Old files in a new build:** `-NoCleanStage` can ship stale content in 5.9 ([Unreal Cloud's upgrade notes](https://docs.unrealcloud.io/guides/upgrade-to-5-9)). Leave it out.

## Windows builds

The rule in CLAUDE.md stands: Windows builds come from the Windows drive.

- Epic supports building for Linux from Windows, [not the other way](https://dev.epicgames.com/documentation/unreal-engine/linux-development-requirements-for-unreal-engine).
- Epic also documents [Windows packaging on Linux through Wine](https://dev.epicgames.com/documentation/unreal-engine/wine-enabled-containers-quick-start-for-unreal-engine?lang=en-US), but it has no C++ compiler and only packages Blueprint-only projects. This game has C++.
- An unofficial kit, [ue-linux-win64](https://github.com/Ezyrath/ue-linux-win64), builds C++ games. It needs Unreal built from source with a patch, and the result still has to be tested on Windows.
- **What the Windows drive needs for 5.9** ([Epic](https://dev.epicgames.com/documentation/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine)): Visual Studio 2022 17.14 or 2026 18.0 and newer, with **Game development with C++**, **Desktop development with C++** and **.NET desktop development**; MSVC 14.50 (14.51 isn't supported); Windows SDK 10.0.26100.
- A Windows build can be tried on CachyOS through Proton, which is also how it would run on a Deck.

## Steam Deck, Steam Machine and Steam Frame

| | Deck | Machine | Frame, flat games |
| --- | --- | --- | --- |
| Speed | 30 fps at 1280 × 800 | 30 fps at 1920 × 1080 | 30 fps at 1280 × 720 |
| Text | 9 px at least, 12 better, at 1280 × 800 | not tested | readable on its screen |

All three also want a controller setup that reaches everything without changing a setting, matching button pictures, and no "unsupported device" warnings. Sources: [Deck and Machine](https://partner.steamgames.com/doc/steamhardware/compat?l=english), [Frame](https://partner.steamgames.com/doc/steamhardware/steamframe/compat?l=english).

- Valve tests the native Linux build first, falls back to the Windows build if the Linux one has serious problems, and keeps the better result. The game has to pass its build review first. The test takes about a week.
- **Putting a build on a Deck from this PC:** the free **SteamOS Devkit Client** on Steam runs on Linux. Turn on Developer Mode on the Deck, pair it, and upload the build's folder ([Valve](https://partner.steamgames.com/doc/steamhardware/loadgames)).

## Steam

| Step | What Valve asks |
| --- | --- |
| Joining | Two agreements to sign, bank and tax details (2 to 7 business days to verify), proof of identity, and $100 for each game, paid back after $1,000 of sales ([joining](https://partner.steamgames.com/doc/gettingstarted/onboarding), [fee](https://partner.steamgames.com/doc/gettingstarted/appfee)) |
| Before release | 30 days since the fee was paid, and two weeks of a public Coming Soon page |
| Reviews | The store page and the build are each reviewed. Send them at least 7 days ahead ([releasing](https://partner.steamgames.com/doc/store/releasing)) |

The signing and the paying are the developer's to do.

- **Depots:** one for Linux and one for Windows, because Unreal cooks different files for each. Uploads use the SDK's `builder_linux` tool with a small script for each build. `Preview "1"` checks one without uploading, and a script can't put a build on the public branch ([uploading](https://partner.steamgames.com/doc/sdk/uploading)).
- **The upload account:** a separate Steam account with only the rights to upload and publish. Its sign-in stays on the PC and never goes in this repository.
- **The Linux runtime has to be chosen by hand.** New native games should use Steam Linux Runtime 4.0, but the default is still the oldest one ([Valve](https://github.com/ValveSoftware/steam-runtime)). Set it under Installation → Linux Runtime, beside the Linux launch option.
- **A Linux version that won't start** is usually missing its launch option, its depot in the package, or the Linux box in the supported systems ([GamingOnLinux](https://www.gamingonlinux.com/2019/08/putting-a-linux-game-on-steam-missing-executable-a-common-pitfall-for-game-devs/)).
- **Testing with others before release:** [branches](https://partner.steamgames.com/doc/store/application/branches), with an optional password, for people who already own the game; [Release State Override keys](https://partner.steamgames.com/doc/features/keys) to let a few friends in; [Steam Playtest](https://partner.steamgames.com/doc/features/playtest) for a crowd. Playtest is free, has its own app ID, and leaves wishlists and reviews alone.
- **Cloud saves:** one root folder with an override for each system lets Linux and Windows share a save ([Valve](https://partner.steamgames.com/doc/features/cloud)). Leave out `Run.faowner`, `Run.fasave.next` and `GameUserSettings.ini`.

## Speed

**Who plays:** in November 2026 the most common cards on Steam were the RTX 5070, 3060 and 4060 ([cards](https://store.steampowered.com/hwsurvey/videocard/)). In October half of all players had a 1920 × 1080 screen, and 8 GB of video memory was the most common amount ([survey](https://store.steampowered.com/hwsurvey/Steam-Hardware-Software-Survey-Welcome-to-Steam?l=brazilian)).

**What Lumen costs:** Epic aims for 4 ms of a 60 fps frame and 8 ms of a 30 fps frame, on consoles at 1080p. High is the 60 fps console level, Medium aims at 60 fps on a mid-range PC, and Low turns Lumen off ([Epic, 5.9](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine?lang=en-US)).

**How to measure:**

- In the game: `stat unit`, then `stat gpu` if the graphics card is the slow part ([Epic](https://dev.epicgames.com/documentation/unreal-engine/stat-commands-in-unreal-engine?lang=en-US)). Not in Shipping builds.
- In any build, Shipping too: MangoHud, from `pacman`. **Left Shift+F2** starts and stops a log once `output_folder` is set ([README](https://github.com/flightlessmango/MangoHud)). The log is a CSV with one row per frame: two lines about the PC, a line of column names (`fps`, `frametime` in ms, loads, temperatures, `gpu_vram_used`, `ram_used`, `elapsed` in ns), then the rows. A small script can read it and say pass or fail.
- For the first launch, `-clearPSODriverCache` shows the hitches a new player gets ([Epic](https://dev.epicgames.com/documentation/unreal-engine/pso-precaching-for-unreal-engine?lang=en-US)).

## Crash reports

- Since 5.4 Epic doesn't receive reports from packaged games, so nothing is sent unless the game names its own server. Tick **Include Crash Reporter** under Packaging → Advanced ([Epic](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine)).
- [Sentry's plugin](https://github.com/getsentry/sentry-unreal) covers Linux and Windows. Its free plan has one user and 5,000 errors, kept for 30 days ([pricing](https://sentry.io/pricing.md)). Uploading the files that make 5.9 crashes readable was broken, and the fix wasn't in a release yet.
- Until strangers play, a crash folder sent by hand is enough. A service belongs with the first build that people play without you watching, and players should be asked first.

## What GitHub can do, and what needs this PC

| Job | Where | Why |
| --- | --- | --- |
| Simulation tests, data and docs checks, a check that versions and saves agree | GitHub, today | No Unreal needed |
| Compiling the Unreal project, packaging, measuring speed, uploading to Steam | This PC | GitHub's free machines have [14 GB of disk](https://docs.github.com/en/actions/reference/runners/github-hosted-runners), far less than Unreal needs |

- Connecting this PC to GitHub as a build machine is out while the repository is public: GitHub [recommends it only for private ones](https://docs.github.com/en/actions/how-tos/manage-runners/self-hosted-runners/add-runners), because a stranger's pull request could run code on it.
- A public repository's releases are public too. Don't attach a playtest build to one. Each file also has to be [under 2 GiB](https://docs.github.com/en/repositories/releasing-projects-on-github/about-releases).

## When Unreal has to be built from source

For community servers, in Update 4: [Epic says](https://dev.epicgames.com/documentation/unreal-engine/setting-up-dedicated-servers-in-unreal-engine?lang=en-US) a dedicated server needs a source build. Nothing before that does.

- **Cost:** Epic's page for 5.8 says at least 100 GB of disk and up to more than an hour. People who did it in 2026 [report](https://forums.unrealengine.com/t/required-disk-space-to-install-ue5-from-source/2742506) 160 GB before compiling and 400 GB after.
- **The catch:** players have been turned away as ["outdated"](https://forums.unrealengine.com/t/client-build-packaged-with-binary-editor-cannot-connect-to-dedicated-server/323087) when the server came from a source build and their game didn't. Plan to build both with the same engine from then on.

## Versions and saves

The rule the plan will propose: **only a new playable build (`0.x.0`) may raise a save version. A fix build (`0.x.y`) never does.** Then anyone can move between a build and its fixes, in either direction, without losing a run.

| Change to the save | Newer build, older save | Older build, newer save |
| --- | --- | --- |
| None | Works | Works |
| A new field, same version | Works | Works, but loses the new field when it saves |
| A version raised | Works, through its upgrade step | Refused, and the save is left alone |

A small list of which save versions each release had, checked on GitHub, would hold the rule in place. **Project Version** goes up for every build a friend gets, because Unreal compares it when they join ([multiplayer plan](../multiplayer.md)).

## What's left

- [ ] The plan, with what happens at which stage and a speed budget for the one-room demo
- [ ] Guides: a Linux build and handing it over, the Windows drive, measuring speed, Steam uploads and branches
- [ ] A packaging script that stamps the version, a reader for MangoHud's log, and the version and save check
- [ ] The two fixes at the top, a source build step on the roadmap before Update 4, and links from the guides that mention packaging
- [ ] Still to look up: how this PC's RX 6700 XT compares with the common cards and the Deck, Epic's licence duties at release, and which files make a Linux crash readable

Nothing here has been tried in Unreal.
