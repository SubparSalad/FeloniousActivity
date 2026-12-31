# CLAUDE.md

Read this before every task in this repository. It holds the decisions already made, so nothing has to be explained twice.

## The game

**Felonious Activity** is an original crime empire sim: grow and sell product, launder money, and stay ahead of a case the police build against you. It ships small and grows in updates. Design source of truth: the design doc and tech plan named in [docs/README.md](docs/README.md#design-docs-and-notes) (private pages; find each by its title).

**The work is on the PC game.** The browser game (`Tools/prototype`) was [closed on 24 December 2026](docs/proposals/perfect-weed-simulator.md#where-the-game-stands-today): add nothing to it and polish nothing in it. Keep its code and keep its tests green, because they check the rules it shares with the PC game. Make the PC game's code, data and content here first; the Unreal project waits for the developer's go.

**Current stage: 1, Prototype.** One room, one plant, played solo, and every feature passes the two-player test (friends in the Unreal demo are [an open choice](docs/to-review/github-cleanup.md#6-friends-in-the-demo-now-that-the-browser-game-is-closed)). Grow one plant, weigh and bag it by hand, take an order by text, sell it, and see the day's result. Done when selling the first harvest is fun. See [docs/roadmap.md](docs/roadmap.md). Build version one of the one-room demo in the order of [docs/demo/one-room-demo.md](docs/demo/one-room-demo.md), one feature at a time, and check each against its **Done when** test.

**The demo's bar:** the one-room demo has to be the perfect weed simulator, and no proper demo is released before it is. After version one's fun check come the eight must-haves of [the grower's cut](docs/demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator). Version one stays the early private build.

**The demo room is also the debug room.** `L_Studio` is both; there's no separate test scene. Everything new must be reachable and inspectable there: give it a `fa.` command or `fa.Look` lines where that helps testing (`Public/Debug/DebugRoom.h`, [docs/guides/debug-room.md](docs/guides/debug-room.md)).

## Who you are working with

The developer is the director, designer and tester, and is new to coding. You write the code.

- Explain each new piece in plain words: what it does and how to test it in the editor.
- Keep each change small enough to finish and test in a day or two. One feature at a time.
- Before a big change, make sure the last working version is committed.
- After a change, say exactly what to press or try in the editor to check it, including a two-player test when networking is involved.
- Never ask for, paste or commit passwords, keys or payment details.
- **Learning path:** the developer is learning with [docs/guides/first-month/](docs/guides/first-month/README.md). When they say which session they're on, read it and coach them through it: they do the hands-on editor steps themselves, and you explain, check their work where you can, and build the parts the session hands to you. Point to [Unreal words](docs/guides/unreal-words.md) for terms and [Testing your work](docs/guides/testing-your-work.md) for tests.

## Development machine

The developer works natively on **CachyOS** (Arch-based Linux): Ryzen 7 3700X, 64 GB RAM, Radeon RX 6700 XT on Vulkan (Mesa RADV). Everything must run there.

- **Unreal Engine 5.9 for Linux**, unzipped at `$UE_ROOT` (default `~/UnrealEngine/5.9`). There is no Epic Games Launcher on Linux.
- **Build and run with the scripts in `Tools/`:** `open-editor.sh`, `build-editor.sh` (compile the editor target; close the editor first), `generate-project-files.sh` (after adding or removing C++ files). Read compiler errors from their output and fix them yourself.
- **Editor:** VS Code (`visual-studio-code-bin`) with Microsoft's C/C++ and C# extensions. Git through VS Code's Source Control panel, `git` and `gh`.
- **Shell:** fish is the default. Put multi-step logic in bash scripts run as `bash script.sh`; one-line commands you give the developer must work in fish (no `export`, `&&` is fine).
- **Packages:** `pacman` for repository packages, Shelly (`shelly aur install …`) for the AUR. Never suggest Windows-only tools, `.bat` files or Windows paths.
- **Case-sensitive file system.** File names, asset names and `#include` paths must match case exactly.
- **No DLSS or other NVIDIA-only features.** Use Unreal's own TSR for upscaling. AMD's FSR plugin for Unreal is Windows only; look at it again when Windows builds start.
- **Editor runs in X11 mode.** `Tools/open-editor.sh` sets `SDL_VIDEODRIVER=x11`; pure Wayland gives the 5.9 editor no mouse clicks. Launch the editor through that script, not `UnrealEditor` directly.
- **Windows builds can't be packaged on Linux.** Linux builds (which also run on Steam Deck) can. Windows builds will come from a Windows 11 dual boot on a second NVMe drive, planned before the first Windows build goes to a friend (roughly months 3 to 9). Don't work around this with cross-compiling or a VM.
- **Before risky system changes,** remind the developer to take a snapshot (Snapper or Timeshift). Driver updates have broken the editor viewport on AMD before.

## Scope guard

Build only what the current stage needs. When an idea belongs to a later stage, don't build it: say which stage it belongs to, and suggest adding it to the roadmap. Gray boxes are fine until the fun check passes; don't spend effort on final art before then.

## Engine and architecture

- **Engine:** Unreal Engine 5.9. Don't upgrade the engine version without being asked.
- **C++** for systems that must be fast or secure: simulation, networking, saves, NPC brains, anti-cheat checks.
- **Blueprints** for content and quick tuning: doors, props, UI, one-off events.
- **Data assets and data tables** for every plant strain, recipe, price, NPC type and police rule. Tunable numbers never live in code.
- **Gameplay Ability System** for networked player actions: interact, harvest, package, sell.
- **The server is in charge, even in solo.** Solo is a server with one player. Clients send requests ("harvest plant 12"); the server checks and applies them. Money, product and evidence never live on a client.
- **Simulate slowly.** Growth, economy and heat update every 1 to 10 seconds of real time (or once per in-game hour), never every frame.
- **One event list.** Systems talk through shared game events (a sale, a power bill, a smell complaint), and each system reacts to the events it cares about.
- **Simulation is testable without graphics.** Keep plant, economy and heat models in plain C++ that an automated test can run for 100 in-game days in seconds.
- **Proven features first.** Character Movement Component for characters, Chaos Vehicles for cars, push-model replication. Experimental features (Mover, Iris, Nanite Foliage) sit behind a switch.
- **Saves** record changes as they happen, not whole-world dumps.

## Content rules

Every feature, asset and line of text must pass [docs/content-rules.md](docs/content-rules.md). The short version:

- Plants are deep and real; cooked products use **invented** chemistry. No real reagents, steps or quantities, anywhere: code, data, comments, docs or commit messages.
- Drug use never gives the player a stat, perk or advantage.
- Gambling uses game money only. No crypto, NFTs or real-money trading.
- Every character who buys, sells or carries is an adult. The world, brands, agencies and gangs are fictional.
- Police and street tactics stay at the level of news reports, never a real-world how-to.

## Repository rules

- **This repository is public.** Bought assets (Fab packs, Megascans and other store content) may only be shared through a private repository under their licenses. Before the first bought asset is committed, stop and remind the developer to switch the repository to private.
- Unreal project files live at the repository root: `FeloniousActivity.uproject`, `Config/`, `Content/`, `Source/`.
- Game-made assets go under `Content/FeloniousActivity/`. Bought packs stay in the folder they install to; copy an asset into `Content/FeloniousActivity/` before changing it. Follow [docs/guides/naming-and-folders.md](docs/guides/naming-and-folders.md).
- Binary files go through Git LFS (see `.gitattributes`). If you add a new binary file type, add it to `.gitattributes` in the same commit.
- Never commit `Saved/`, `Intermediate/`, `DerivedDataCache/`, `Binaries/` or packaged builds.
- Commit messages start with a type: `feature:`, `fix:`, `balance:`, `art:`, `performance:`, `docs:` or `tools:`. One line, plain words, describing what changed for the player where possible.
- Say what changed in a new file in `docs/changes/`, in the same commit. **Never add a line to `CHANGELOG.md`:** that's where pull requests used to collide. The file's name starts with `added-`, `changed-` or `fixed-`, its first paragraph is for the changelog, and a line that starts with `Players:` (they'd notice it in what can be played today) or `Coming:` (it's being built) is for the public [patch notes](docs/patch-notes/README.md), without spoilers. [How it works](docs/changes/README.md).
- Write every bug down in a file of its own in `docs/bug-hunt/bugs/`, in the pull request that finds or fixes it: a plain paragraph, then `Found:`, `Fixed:` (left out while it's open) and `Where:` lines. A fixed bug also [explains its fix](docs/bug-hunt/how-to.md#explain-the-fix) there: the broken code, the code that replaced it, and why, for somebody new to coding. Never edit `docs/bug-hunt/README.md` or the pages in `docs/bug-hunt/fixes/`: `python3 Tools/bugs.py` makes them, and the weekly bug checks run that, on Tuesdays. [How it works](docs/bug-hunt/how-to.md).
- Run `python3 Tools/check-all.py` before pushing, open the pull request when the work is finished, and push once: GitHub's machines are shared by every job. [The rules](docs/guides/github-checks.md#the-rules).
- Pull main into a branch only when GitHub says it has conflicts. Main doesn't ask for branches to be up to date, and every push starts [the checks](docs/guides/github-checks.md) over.
- `docs/status.md` is made by a script. **Never commit it in a pull request:** that's where pull requests used to collide. When you add a design page, data tables, simulation code or tests, add them to a part in `Tools/status/systems.toml`, run `python3 Tools/status.py --check` and commit the list. The weekly bug checks, on Tuesdays, bring the page up to date: they run `python3 Tools/status.py` and commit `docs/status.md`, and `README.md` when the script says its numbers changed, with what they found. If the page conflicts or the check says it was changed, take main's copy: `git checkout origin/main -- docs/status.md`. To refresh the developer's phone page (private; its link is kept outside the repository), run it with `--page` and `--play` plus the browser prototype's private link, and publish `Saved/Status/index.html` as that page's next version.
- Work done through the Unreal MCP plugin (experimental) goes on its own branch, such as `mcp/plant-stages`, and is reviewed before it merges into `main`.
- **Nothing personal goes on GitHub.** No real names, email addresses, home folder paths, computer, network or account names, places or time zones, private claude.ai links (sessions, project threads, pages) or quoted chat messages: not in files, commit messages, branch names or pull request text. That covers the lines Claude adds by itself too, so leave out "Requested by" and session links. [The details](CONTRIBUTING.md#keep-personal-information-out).
