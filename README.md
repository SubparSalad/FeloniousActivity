<div align="center">

# Felonious Activity

**Suspected of everything. Convicted of nothing.**

A crime empire sim where you grow it, sell it, wash the money and stay one step ahead of a case that builds against you.

![Engine](https://img.shields.io/badge/Unreal_Engine-5.9-0E1128?logo=unrealengine&logoColor=white)
![Target](https://img.shields.io/badge/target-PC_·_Steam-1b2838?logo=steam&logoColor=white)
![Dev](https://img.shields.io/badge/developed_on-CachyOS_(Linux)-08A07C?logo=linux&logoColor=white)
![Stage](https://img.shields.io/badge/stage-1_·_prototype-orange)
![Status](https://img.shields.io/badge/status-in_development-yellow)

</div>

---

## About the game

Felonious Activity starts in one run-down studio apartment with one plant, a cheap lamp and weekly rent due. Grow it, weigh and bag it by hand, take orders by text, and sell at the door. Every sale makes money, and every sale leaves something behind: smell in the hallway, a nosy neighbor, a climbing power bill, a patrol car that slows down outside.

The game grows in updates from there: a neighborhood, cooked products with invented chemistry, front businesses and laundering, a prison game where an arrest becomes a new chapter, community servers, and eventually a player-run law side that is a full investigation game of its own.

It is built in Unreal Engine 5.9 by a solo developer working with Claude, natively on Linux (CachyOS).

## Where it stands

| Stage | What it is | Status |
| --- | --- | --- |
| **1. Prototype** | One room, one plant. Grow, bag, sell, see the day's result. Played solo. | 🔨 In progress |
| 2. Heat and AI cops | Smell and noise, witnesses, a patrolling cop, a warrant, a raid, arrest and bail. | Planned |
| 3. Playable slice | One neighborhood, living residents, the phone hub, a front business, a car, co-op for up to 4. | Planned |
| 4. Demo, then Early Access | Steam page, free demo, playtests, then launch with a public roadmap. | Planned |
| Updates 1 to 5 | Cooking, fronts and crews, prison and courts, community servers, player cops. | Planned |

The full order, and what "done" means for each stage, is in [the roadmap](docs/roadmap.md).

## What's in this repository

```text
FeloniousActivity/
├── .github/          Issue forms, the pull request checklist and automatic repo checks
├── Config/           Unreal project settings                  ┐
├── Content/          Game assets (stored with Git LFS)        │ added when the Unreal
├── Source/           C++ game code                            │ project is created
├── FeloniousActivity.uproject                                 ┘
├── Data/             Game numbers as CSV files that Unreal imports as data tables
├── SourceArt/        Sounds and models to import into Content/, with the asset log
├── docs/             Roadmap, content rules, guides and patch notes
├── Tools/            Helper scripts: open the editor, build, repo checks, changelog drafts
├── CHANGELOG.md      Every notable change, newest first
├── CLAUDE.md         The rules every Claude Code session reads first
└── README.md         You are here
```

Big binary files (Unreal assets, textures, audio, 3D models) are stored with [Git LFS](https://git-lfs.com), so the repository stays fast to clone. Temporary Unreal folders such as `Saved/`, `Intermediate/` and `DerivedDataCache/` are never committed.

## Getting started

1. Set up CachyOS and get the project running: [Project setup](docs/guides/project-setup.md)
2. Learn the save-test-commit loop: [Saving your work](docs/guides/saving-your-work.md)
3. Keep files tidy as the game grows: [Naming and folders](docs/guides/naming-and-folders.md)

New to Unreal? [Your first month](docs/guides/first-month/README.md) takes you through all three, session by session, and ends with a gray-box studio you can walk around. Alongside it: [Working with Claude](docs/guides/working-with-claude.md), [Unreal on Linux](docs/guides/unreal-on-linux.md), [Testing your work](docs/guides/testing-your-work.md) and [Unreal words](docs/guides/unreal-words.md).

Day to day, from the repository folder:

| Command | What it does |
| --- | --- |
| `bash Tools/open-editor.sh` | Opens the project in the Unreal Editor |
| `bash Tools/build-editor.sh` | Compiles the C++ code (close the editor first) |
| `bash Tools/generate-project-files.sh` | Refreshes the VS Code project after adding C++ files |
| `bash Tools/check-repo.sh` | Checks big files are in Git LFS and nothing generated is committed, and checks the data tables |
| `python3 Tools/check-data.py` | Checks the data tables in `Data/` before you import them |
| `bash Tools/draft-changelog.sh` | Drafts changelog lines from commit messages |

## Docs

| Doc | What it covers |
| --- | --- |
| [Design docs](docs/README.md) | Links to the full design doc, tech plan and research |
| [Roadmap](docs/roadmap.md) | Release order, stage by stage |
| [Game data](Data/README.md) | Every tunable number as a data table: what each file is, how to import it and how the numbers were chosen |
| [Content rules](docs/content-rules.md) | The ten rules every feature, asset and line of dialogue must pass |
| [Changelog](CHANGELOG.md) | What changed in the project, newest first |
| [Patch notes](docs/patch-notes/README.md) | Player-facing notes for each build |

## Commit messages

Every commit starts with its type, so the changelog can be drafted from the history:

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
