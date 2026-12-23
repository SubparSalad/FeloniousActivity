<div align="center">

# Felonious Activity

**Suspected of everything. Convicted of nothing.**

A crime empire sim where you grow it, sell it, wash the money and stay one step ahead of a case that builds against you.

![Engine](https://img.shields.io/badge/Unreal_Engine-5.9-0E1128?logo=unrealengine&logoColor=white)
![Target](https://img.shields.io/badge/target-PC_·_Steam-1b2838?logo=steam&logoColor=white)
![Dev](https://img.shields.io/badge/developed_on-CachyOS_(Linux)-08A07C?logo=linux&logoColor=white)
![Stage](https://img.shields.io/badge/stage-1_·_prototype-orange)
![Status](https://img.shields.io/badge/status-in_development-yellow)

**[Patch notes](docs/patch-notes/README.md)** · **[Bug hunt](docs/bug-hunt/README.md)** · [Roadmap](docs/roadmap.md) · [Project status](docs/status.md)

</div>

---

## About the game

Felonious Activity starts in one run-down studio apartment with one plant, a cheap lamp and weekly rent due. Grow it, weigh and bag it by hand, take orders by text, and sell at the door. Every sale makes money, and every sale leaves something behind: smell in the hallway, a nosy neighbor, a climbing power bill, a patrol car that slows down outside.

The game grows in updates from there: a neighborhood, cooked products with invented chemistry, front businesses and laundering, a prison game where an arrest becomes a new chapter, community servers, and eventually a player-run law side that is a full investigation game of its own.

It is built in Unreal Engine 5.9 by a solo developer working with Claude, natively on Linux (CachyOS).

## Where it stands

| Stage | What it is | Status |
| --- | --- | --- |
| **1. Prototype** | One room, one plant. Grow, bag, sell, see the day's result. Solo, or with friends in the browser game (being built). | 🔨 In progress |
| 2. Heat and AI cops | Smell and noise, witnesses, a patrolling cop, a warrant, a raid, arrest and bail. | Planned |
| 3. Playable slice | One neighborhood, living residents, the phone hub, a front business, a car, co-op for up to 4. | Planned |
| 4. Demo, then Early Access | Steam page, free demo, playtests, then launch with a public roadmap. | Planned |
| Updates 1 to 5 | Cooking, fronts and crews, prison and courts, community servers, player cops. | Planned |

The full order, and what "done" means for each stage, is in [the roadmap](docs/roadmap.md). What exists for each part of the game, what comes next and which choices are open is in [the project status](docs/status.md).

The Unreal build waits: [decided on 23 December 2026](docs/proposals/perfect-weed-simulator.md#where-the-game-stands-today), the browser game goes much further before the engine is touched.

## What's in this repository

```text
FeloniousActivity/
├── .github/          Issue forms, the pull request checklist and automatic repo checks
├── Config/           Unreal project settings                  ┐
├── Content/          Game assets (stored with Git LFS)        │ added when the Unreal
├── Source/           C++ game code                            │ project is created
├── FeloniousActivity.uproject                                 ┘
├── Plugins/          The simulations in C++ (plant, selling, heat, saves) and their tests
├── Data/             Game numbers as CSV files that Unreal imports as data tables
├── SourceArt/        Sounds and models to import into Content/, with the asset log
├── docs/             Roadmap, build guides, screen and level designs, content rules, patch notes
├── Tools/            Helper scripts: open the editor, build, tests, checks, generated pages
├── CHANGELOG.md      Every notable change, newest first
├── CONTRIBUTING.md   How a change gets into the project
├── CLAUDE.md         The rules every Claude Code session reads first
└── README.md         You are here
```

Big binary files (Unreal assets, textures, audio, 3D models) are stored with [Git LFS](https://git-lfs.com), so the repository stays fast to clone. Temporary Unreal folders such as `Saved/`, `Intermediate/` and `DerivedDataCache/` are never committed.

## Getting started

1. Set up CachyOS and get the project running: [Project setup](docs/guides/project-setup.md)
2. Learn the save-test-commit loop: [Saving your work](docs/guides/saving-your-work.md), and keep a copy elsewhere: [Backups and recovery](docs/guides/backups-and-recovery.md)
3. Keep files tidy as the game grows: [Naming and folders](docs/guides/naming-and-folders.md)

New to Unreal? [Your first month](docs/guides/first-month/README.md) takes you through all three, session by session, and ends with a gray-box studio you can walk around. After it, the [build weeks](docs/guides/build-weeks/README.md) hook up the one-room demo week by week, and then stage 2. Alongside both: [Working with Claude](docs/guides/working-with-claude.md), [Unreal on Linux](docs/guides/unreal-on-linux.md), [Testing your work](docs/guides/testing-your-work.md) and [Unreal words](docs/guides/unreal-words.md).

Day to day, from the repository folder:

| Command | What it does |
| --- | --- |
| `bash Tools/open-editor.sh` | Opens the project in the Unreal Editor |
| `bash Tools/build-editor.sh` | Compiles the C++ code (close the editor first) |
| `bash Tools/generate-project-files.sh` | Refreshes the VS Code project after adding C++ files |
| `bash Tools/test-sim.sh` | Runs the simulations' automatic tests, without Unreal |
| `bash Tools/sim-speed.sh` | Checks that no change made the simulations much slower at the size the game grows to ([how to read it](docs/guides/simulation-speed.md)) |
| `bash Tools/check-repo.sh` | Run before every push. Checks big files are in Git LFS and nothing generated is committed, then checks the data tables, the long climb's pacing and the docs |
| `python3 Tools/check-data.py` | Checks every cell of the data tables in `Data/` before you import them, and says what to put where one is wrong ([how to read it](docs/guides/changing-numbers.md)) |
| `python3 Tools/check-docs.py` | Checks the docs: every link and file name |
| `python3 Tools/status.py --check` | Says whether the list of parts still fits the repository after you add a page, a table or code. Without `--check` it brings [the project status](docs/status.md) up to date, which the weekly bug checks do on Tuesdays and pull requests don't. `--page` builds it as a page for a phone |
| `python3 Tools/story.py build` | Checks the dialogue tables and rebuilds the readable script after you edit a line |
| `python3 Tools/make-studio-plan.py` | Checks the studio's floor plan and redraws it after you move something |
| `python3 Tools/preview-hallway.py` | Draws what you see of the hallway through the door's chain gap and through the peephole |
| `python3 Tools/preview-lighting.py` | Works out how bright the studio gets at each hour, and checks the plant can still be read. Add `--pictures` to draw it |
| `python3 Tools/make-style-sheet.py` | Measures the game's colors, finds pages that use an old one, and redraws [the sheet](docs/visual-style.svg) after you change one |
| `python3 Tools/make-world-map.py` | Checks the town past the one-room demo and redraws its maps after you change a table |
| `bash Tools/balance-sweep.sh` | Plays the first week with each main number changed and reports what it does to rent and sales |
| `bash Tools/long-game.sh` | Plays eleven months as six kinds of player and reports where the whole economy breaks |
| `bash Tools/replay-session.sh` | Turns the logs of a playtest into a page of facts, beside the simulated players |
| `bash Tools/build-prototype.sh` | Builds version one as a page you can play in a phone browser, on the real simulation ([how](Tools/prototype/README.md)) |
| `bash Tools/test-prototype.sh` | Checks that page plays the same game in a browser as on a PC |
| `bash Tools/package-game.sh` | Packages a build you can play without the editor. Add `--shipping` for a build you give to somebody |
| `python3 Tools/measure-speed.py` | Plays a packaged build, records how fast it runs and says if that's fast enough |
| `python3 Tools/versions.py` | Says what the next build can be called, and checks that the version and the save format agree |
| `python3 Tools/test-tools.py` | Tests the scripts that package, time and version a build, the one that writes the project status, and the one that checks the colors, without Unreal |
| `python3 Tools/bugs.py` | Makes the [bug hunt page](docs/bug-hunt/README.md) from one small file for each bug ([how](docs/bug-hunt/how-to.md)). The weekly bug checks run it on Tuesdays |
| `python3 Tools/changes.py` | Shows the changes waiting for the changelog and the next patch notes. `--gather` puts them there ([how](docs/changes/README.md)) |

## Docs

| Doc | What it covers |
| --- | --- |
| [Design docs](docs/README.md) | The index of every doc: the full design doc, tech plan, screens, floor plan, story and research |
| [Project status](docs/status.md) | What exists for each part of the game, what's next, the choices still open and a reading order |
| [Roadmap](docs/roadmap.md) | Release order, stage by stage |
| [One-room demo plan](docs/one-room-demo.md) | What the first playable version holds, and the order it gets built in |
| [Game data](Data/README.md) | Every tunable number as a data table: what each file is, how to import it and how the numbers were chosen |
| [Simulation plugin](Plugins/FeloniousSim/README.md) | How the plant, selling, heat, saves and crafting work, how to test them and how to switch them on in Unreal |
| [Content rules](docs/content-rules.md) | The ten rules every feature, asset and line of dialogue must pass |
| [Patch notes](docs/patch-notes/README.md) | What's new, for players and anybody curious |
| [Bug hunt](docs/bug-hunt/README.md) | Every bug found and what was done about it, by date |
| [Changelog](CHANGELOG.md) | Every change, with the technical ones, newest first |
| [Contributing](CONTRIBUTING.md) | How a change gets into the project, from a branch to a merge |

## Commit messages

Every commit starts with its type, so the history can be read at a glance:

| Type | Use it for | Example |
| --- | --- | --- |
| `feature:` | Something new the player can do or see | `feature: plant grows through three stages` |
| `fix:` | Something broken that now works | `fix: watering can no longer floats after drop` |
| `balance:` | Numbers: prices, timings, growth rates | `balance: rent raised from 200 to 250` |
| `art:` | Models, materials, lighting, sound, animation | `art: replace gray-box lamp with final model` |
| `performance:` | Faster or lighter, nothing else changes | `performance: plant sim ticks hourly, not every frame` |
| `docs:` | Docs, guides and patch notes | `docs: add growing guide` |
| `tools:` | Repo setup, scripts and editor tools | `tools: track .wav files with Git LFS` |

## License

Copyright © 2026 SubparSalad. All rights reserved. The source is public to read, but it is not open source: no part of the game may be copied or reused without permission. See [LICENSE](LICENSE).
