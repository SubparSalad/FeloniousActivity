# Builds and releases

How the project becomes something people can run: which kind of build to make when, what it has to manage on modest PCs and a Steam Deck, and how it reaches players.

**Status:** a plan. The three scripts it uses are written and tested, but nothing here has been through Unreal yet, because the Unreal project doesn't exist yet. Facts were checked on 21 and 22 December 2026, mostly on stored copies of the pages, so look again before anything that costs money or can't be undone.

## The short version

1. **Linux first.** Your PC makes native Linux builds with one command, and they run on a Steam Deck too.
2. **Windows from the Windows drive.** Unreal can't package this game for Windows on Linux. The second drive with Windows 11 is needed before the first Windows build goes to a friend, not before.
3. **Two kinds of build.** *Development* for your own tests, *Shipping* for anybody else, the fun check included.
4. **Version numbers are a promise about saves.** A fix build never changes how the game saves, so nobody loses a run by updating or going back. A script holds you to it.
5. **Speed is checked every week** against one table, on a real recording.
6. **Steam waits for stage 4.** Until then builds go to people you know, privately.

The step-by-step guides:

| Guide | When you need it |
| --- | --- |
| [Making a build](guides/making-a-build.md) | From session 20 of the first month |
| [Measuring speed](guides/measuring-speed.md) | From build week 5, once there's a plant in the closet |
| [When the game is slow](guides/when-the-game-is-slow.md) | When a line in the speed check has a ✗ |
| [Windows builds](guides/windows-builds.md) | Before the first Windows build goes to a friend, months 3 to 9 |
| [Steam builds](guides/steam-builds.md) | Stage 4. The parts on a Steam Deck work earlier |

## What happens when

| When | What you make | Who plays it | What's new |
| --- | --- | --- | --- |
| Learning months, session 20 | A Development build | You | The first time the game runs without the editor |
| Build weeks 5 to 23 | A Development build every week or two | You | A speed check each time |
| Week 24, the fun check | **0.1.0**, Shipping | Three testers, on your PC or a Deck | The first version number |
| Weeks 25 and 26 | **0.1.1** if something needs fixing | New testers | The first build with a release on GitHub, notes only |
| Months 3 to 9, when a friend with Windows wants in | The same version, made on the Windows drive | Friends | Windows |
| Stage 3 | **0.x.0** for each playable step | Friends in co-op | Steam's test app, and everybody on the same build |
| Stage 4 | The demo and Early Access, **1.0.0** | Strangers | The Steam page, playtests, crash reports, Steam Deck review |
| Update 4 | A server program beside the game | Community servers | Unreal built from source |

## Two kinds of build

| | Development | Shipping |
| --- | --- | --- |
| For | You | Everybody else |
| Command | `bash Tools/package-game.sh` | `bash Tools/package-game.sh --shipping` |
| Console, `stat` commands, debug text | Yes | No |
| Log file | Yes | [Not by default](https://forums.unrealengine.com/t/enable-logging-in-shipping-build-using-installed-builds/1805603) |
| Saves, settings and logs go to | `Saved/` **inside the build's own folder** | `~/.config/Epic/FeloniousActivity/Saved/` |
| Two builds share a save | No | Yes |
| Needs a version number | No | Yes, a new one, with everything committed |

The difference in where it saves matters most. If a tester plays a Development build, clearing the folder in `~/.config` does nothing, and the next tester starts on the last one's run. Epic's own pages don't mention it; it comes from forum answers about [Linux saves](https://forums.unrealengine.com/t/where-are-the-saves-in-linux-packaged-builds/473170) and [Development against Shipping](https://forums.unrealengine.com/t/is-it-different-setting-development-shipping/1925987). So the guide has you [look for yourself](guides/making-a-build.md#part-3-see-where-it-saves) with the first build.

**One thing to build because of this:** the save code shows its warnings ("Another copy of the game opened this save") as debug text, which a Shipping build most likely doesn't draw (from memory, not checked). So the title screen and the pause menu need a line that shows the words for **Get Problem Row** from the save subsystem. It's now a step in [build week 20](guides/build-weeks/weeks-19-22.md#part-3-the-mattress-and-the-summary).

## Linux and Windows

**Linux** is packaged with Epic's own tool, through `Tools/package-game.sh`. Players need a system with kernel 4.18 and glibc 2.28 or newer, and on AMD the RADV driver 24.2.8 or newer ([Epic](https://dev.epicgames.com/documentation/unreal-engine/linux-development-requirements-for-unreal-engine)). Any gaming Linux from the last few years has that.

**Windows** can't be packaged from CachyOS for this game:

| Way | Why not |
| --- | --- |
| Unreal's cross-compiler | It goes from Windows to Linux, [not the other way](https://dev.epicgames.com/documentation/unreal-engine/linux-development-requirements-for-unreal-engine) |
| Epic's [Wine containers](https://dev.epicgames.com/documentation/unreal-engine/wine-enabled-containers-quick-start-for-unreal-engine?lang=en-US) | Only for projects without C++. This one has C++ |
| The unofficial [ue-linux-win64](https://github.com/Ezyrath/ue-linux-win64) | Needs Unreal built from source with a patch, and the result still has to be tested on Windows |
| A virtual machine | It can package, but with one graphics card it can't test what it made |

So the second NVMe drive with Windows 11 stays the plan. Until it's there, testers use your PC, a Linux PC or a Steam Deck.

## Steam Deck and Valve's other machines

Valve tests games and shows the result on the store page. What it asks for ([Deck and Machine](https://partner.steamgames.com/doc/steamhardware/compat?l=english), [Frame](https://partner.steamgames.com/doc/steamhardware/steamframe/compat?l=english)):

| | Steam Deck | Steam Machine | Steam Frame, flat games |
| --- | --- | --- | --- |
| Speed | 30 fps at 1280 × 800 | 30 fps at 1920 × 1080 | 30 fps at 1280 × 720 |
| Text | At least 9 pixels tall, 12 is better | Not tested | Readable on its screen |
| Controller | Everything reachable without changing a setting, with pictures of the right buttons | The same | The same |
| Warnings | No "unsupported device" message | The same | The same |

Where the game stands on each line is in [Settings and accessibility](settings-and-accessibility.md#steam-deck-when-the-demo-gets-there-stage-4). Valve tests the Linux build first, tries the Windows one if the Linux one has serious trouble, and keeps the better result. The review takes about a week, after the build itself has been approved.

## Speed

The [tech plan's](https://claude.ai/artifact/MSg7vmfadiGEK1gwuGu35n) target is 60 frames a second at 1920 × 1080 on a mid-range PC, checked every week. Your PC is faster than that, so a game that just reaches 60 here is too slow for most players.

**Who most players are.** In November 2026 the most common cards on Steam were the RTX 5070, 3060 and 4060 ([cards](https://store.steampowered.com/hwsurvey/videocard/)). In October half of all players had a 1920 × 1080 screen, and 8 GB of video memory was the most common amount ([survey](https://store.steampowered.com/hwsurvey/Steam-Hardware-Software-Survey-Welcome-to-Steam?l=brazilian)). Your RX 6700 XT is about a third faster than an RTX 3060 at that size ([comparison](https://technical.city/en/video/GeForce-RTX-3060-vs-Radeon-RX-6700-XT)).

**The budget for the one-room demo.** Milliseconds (ms) are how long one frame takes: 60 fps is 16.7 ms a frame, 80 fps is 12.5 ms.

| What | On your PC, 1920 × 1080, High | Why |
| --- | --- | --- |
| Average | 80 fps or more (12.5 ms) | About 60 on an RTX 3060 |
| Slowest 1 in 100 frames | 60 fps or more | About 45 on an RTX 3060, still smooth |
| Freezes | None over 100 ms in a minute | One is enough to notice |
| Lumen, the bounced light | 4 ms or less | What [Epic aims for](https://dev.epicgames.com/documentation/unreal-engine/lumen-performance-guide-for-unreal-engine?lang=en-US) at 60 fps on consoles |
| **Game** in `stat unit` | 5 ms or less | Room for a slower processor now, and residents in stage 3 |
| Video memory, whole PC | 6 GB or less | Leaves room on an 8 GB card |
| The game's own memory | 4 GB or less | A Deck shares 16 GB between everything |

On a Steam Deck, starting from the [settings doc's](settings-and-accessibility.md#steam-deck-when-the-demo-gets-there-stage-4) 1280 × 800, Medium and 67% render scale: 36 fps on average with no limit, and 30 for the slowest 1 in 100 frames. Then a 30 fps limit holds steady.

These numbers are mine, worked out from the sources above, not measured. The ones a recording can judge are in `Tools/speed/targets.csv`, and `python3 Tools/measure-speed.py` compares a real minute of play with them. Change them there if the first measurements say they're wrong.

**Without a Deck:** its graphics chip does about an eighth of your card's work ([Valve](https://www.steamdeck.com/en/tech/deck)). So the Deck's settings should run at 250 fps or more on your PC. That's a rough guide: the Deck's memory and processor are slower too.

**Smaller PCs.** A room that holds 30 fps on a Deck should run on older cards with the same settings. The minimum PC for the store page is decided in stage 4, by trying it, not now.

## Versions and saves

**The numbers** are the [changelog's](../CHANGELOG.md): `0.2.0` is a new playable build, `0.2.1` is a fix for it, `1.0.0` is Early Access. The game's own copy is **Project Version** in Project Settings, and the title screen shows it.

**The save has versions too:** one for the file, and one for each thing in it (the plant, the money, the heat), listed in the [saving page](../Plugins/FeloniousSim/Saving.md). They go up only when the meaning of something saved changes.

**The rule that joins them: only a new playable build may raise a save version. A fix build never does.** What that buys:

| What changed in the save | New build, old run | Old build, new run |
| --- | --- | --- |
| Nothing | Works | Works |
| Something new is saved, nothing old changed | Works | Works, and forgets the new part when it saves |
| A save version went up | Works, the run is upgraded | Refused, and the run is left as it was |

So a tester can go from 0.2.0 to 0.2.1 and back with the same run, always. `python3 Tools/versions.py` says what the next build can be called. `Tools/check-repo.sh` runs it on every push: raise a save version after 0.2.0 is out, and it says the next build has to be 0.3.0. It learns what was given out from the release tags on GitHub, so **every build somebody else gets has a tag**, such as `v0.2.0`. [Patch notes without a build](changes/README.md#when-the-notes-go-out) have a tag too, such as `notes-2026-12-22`, and the script passes over those.

Unreal also compares Project Version when players join each other, so two friends on different builds get a clear refusal instead of strange bugs ([multiplayer plan](multiplayer.md#stage-3-steam)).

## Getting builds to people

| Stage | How | Why |
| --- | --- | --- |
| 1 and 2 | The one file the script makes, over a USB stick or a private Google Drive or Dropbox link | Few people, all known to you |
| 3 | The same, or an early [Steam app](guides/steam-builds.md#part-1-join-steam) with keys for a few friends | Co-op through Steam works with Valve's shared test app until you have your own |
| 4 | Steam: branches, then Steam Playtest, then the demo | Updates by itself, and strangers can join |

**Never attach a build to a GitHub release.** This repository is public, so anyone could download it. The release holds the notes and the tag.

## Steam

All of this is stage 4 work. The clicks are in [Steam builds](guides/steam-builds.md), the page's text in the [store page draft](marketing/steam-store-page.md).

- **Joining** takes two agreements, bank and tax details, proof of who you are, and $100 for each game, which comes back after $1,000 of sales ([joining](https://partner.steamgames.com/doc/gettingstarted/onboarding), [fee](https://partner.steamgames.com/doc/gettingstarted/appfee)). Only you can do that part.
- **Plan backwards from the release:** the fee has to be paid at least 30 days before, the Coming Soon page has to be public for two weeks, and the store page and the build are each reviewed, so send them at least 7 days ahead ([releasing](https://partner.steamgames.com/doc/store/releasing)).
- **Depots** are the boxes of files Steam hands out. The game has two: Linux and Windows. Steam gives each player the right one.
- **Branches** are versions of the game side by side: `default` for everybody, and `playtest`, with a password, for people who own the game ([branches](https://partner.steamgames.com/doc/store/application/branches)).
- **Before release,** a few friends get in with [Release State Override keys](https://partner.steamgames.com/doc/features/keys), and a crowd with [Steam Playtest](https://partner.steamgames.com/doc/features/playtest), which is free and keeps wishlists and reviews apart.
- **Cloud saves** can carry a run between Linux and Windows ([Valve](https://partner.steamgames.com/doc/features/cloud)). Leave out `Run.faowner`, `Run.fasave.next`, `Run.fajournal.damaged`, `Run.fasave.other` and `GameUserSettings.ini`, which belong to one PC.

## Crash reports

| Stage | How you hear about a crash |
| --- | --- |
| 1 to 3 | The tester tells you and sends the crash folder. [What to ask them](guides/making-a-build.md#part-6-when-it-crashes-for-somebody-else) |
| 4, before strangers play | A service collects them, and the game asks each player first |

- Nothing is sent by itself today. Since 5.4 Epic doesn't receive reports from packaged games ([Epic](https://dev.epicgames.com/documentation/unreal-engine/crash-reporting-in-unreal-engine)).
- **Keep the `Symbols` folder of every build you give away.** It turns a crash into file names and line numbers. The script puts it beside the build, and never in the file you hand over. Which of its files a Linux crash needs isn't confirmed anywhere I could find, so it keeps them all.
- **For stage 4, [Sentry](https://github.com/getsentry/sentry-unreal)** covers Linux and Windows. Its free plan has one user and 5,000 errors, kept for 30 days ([pricing](https://sentry.io/pricing.md)). In December 2026 its readable Linux crashes were broken with 5.9, with a fix waiting for release. BugSplat is the one to compare it with.

## What GitHub does, and what needs your PC

| Job | Where |
| --- | --- |
| Simulation tests, data and docs checks, versions against saves, tests of the build scripts | GitHub, on every push |
| Compiling the game, packaging, measuring speed, uploading to Steam | Your PC |

GitHub's free machines have [14 GB of disk](https://docs.github.com/en/actions/reference/runners/github-hosted-runners), far less than Unreal needs. Joining your PC to GitHub as a build machine is out while the repository is public: GitHub [advises against it](https://docs.github.com/en/actions/how-tos/manage-runners/self-hosted-runners/add-runners), because a stranger's pull request could run code on your PC. Look again when bought assets make the repository private.

## When Unreal has to be built from source

**At Update 4, for community servers.** A server without a screen [can't be made](https://dev.epicgames.com/documentation/unreal-engine/setting-up-dedicated-servers-in-unreal-engine?lang=en-US) with the ready-made Unreal you download. Nothing before that needs it: in co-op, one player's game is the server.

- **It costs** at least 100 GB and up to a few hours. People who did it in 2026 [report](https://forums.unrealengine.com/t/required-disk-space-to-install-ue5-from-source/2742506) 160 GB before compiling and 400 GB after.
- **From then on, make the game and the server with the same Unreal.** Players have been refused as ["outdated"](https://forums.unrealengine.com/t/client-build-packaged-with-binary-editor-cannot-connect-to-dedicated-server/323087) when only the server came from a source build.

It's on the [roadmap](roadmap.md#after-launch) as the first step of Update 4.

## What Epic asks

Before the first build that earns money: send Epic's [release form](https://www.unrealengine.com/release), and put its notice in the credits ("Unreal® Engine, Copyright 1998 – (year), Epic Games, Inc. All rights reserved."). The notice is already in [the credits](legal/credits.md) that go into every build. Royalties are 5%, after the first $1,000,000 the game earns. That's a short reading of the [licence](https://www.unrealengine.com/eula/unrealengine), not legal advice. Both are yours to do.

## Known trouble in recent Unreal versions

| Trouble | What to do |
| --- | --- |
| Packaged 5.8 games crashed on start on AMD cards and the Deck, with `store_deref` in the output. Reported [fixed for 5.9](https://forums.unrealengine.com/t/ue-5-8-2-steam-deck-linux-vulkan-compute-pso-precaching-crashes-radv-aco-store-deref/2771073), not confirmed | In [Making a build](guides/making-a-build.md#if-it-doesnt-work) |
| Shipping builds came out as Development from 5.6's [new Project Launcher](https://forums.unrealengine.com/t/cant-package-project-in-shipping-configuration-in-ue5-6/2577252) | The script checks for it |
| Shipping builds that still [show debug text](https://forums.unrealengine.com/t/on-screen-messages-debug-tools-and-console-still-active-when-packaging-as-shipped/1256900) | Project Settings → Cooker, untick **Compile Blueprints in development mode**, package again |
| 5.7 Linux builds opened the Deck's keyboard at every start | In [the settings doc](settings-and-accessibility.md#steam-deck-when-the-demo-gets-there-stage-4) |

## What hasn't been tried

- `Tools/package-game.sh` has only run against a stand-in for Unreal that makes the same files. Its flags come from [Epic's own example](https://dev.epicgames.com/documentation/unreal-engine/quick-start-guide-for-using-container-images-in-unreal-engine?lang=en-US) and [Epic staff's advice](https://forums.unrealengine.com/t/packaging-a-project-from-the-command-line-causes-the-executable-to-crash/2522625) to stay close to what the editor passes. The first build in the guide compares the two.
- `Tools/measure-speed.py` has recorded and judged a real minute with MangoHud, of a spinning cube, not of the game.
- `Tools/versions.py` runs on the real save code. No build has been released yet, so its rule has only been tested on made-up ones.
- Every speed number above, until the first measurement.
