# Changelog

Every notable change to Felonious Activity goes here, newest first. Player-facing patch notes for each build are written from this log and kept in [docs/patch-notes](docs/patch-notes/README.md).

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Version numbers work like this:

- **0.x.0**: a new playable build, such as 0.1.0 for the first one-room prototype.
- **0.x.y**: a fix build on top of it.
- **1.0.0**: Early Access launch.

Changes collect under **Unreleased** until a build is made. Then that heading becomes the build's version and date, and a fresh Unreleased section starts on top. `Tools/draft-changelog.sh` drafts the list from commit messages.

## [Unreleased]

### Added

- Repository set up: README, roadmap, content rules, setup and workflow guides, patch notes template and this changelog.
- Git LFS tracking for Unreal assets and source art, and an Unreal-ready `.gitignore`.
- `CLAUDE.md` with the game's rules, so every Claude Code session starts from the same decisions.
- Native Linux setup for CachyOS: a setup guide for the Linux Unreal Editor, Vulkan and VS Code, and helper scripts to open the editor, build the C++ code, refresh project files and add an app launcher.
- Issue forms for bugs and ideas, a pull request checklist, and an automatic check that keeps large files in Git LFS and temporary Unreal folders out of the repository.
- Plant simulation, not in the game yet: growth stages, watering, lamp light and burn, plant food, stress and health, harvest timing, drying, curing and a quality grade from Shake to Exotic. Four strains and the rules for version one, the demo and the full game live in data tables, and automatic tests grow every strain for 100 in-game days on every push.
- Starting numbers for the one-room demo as data tables: three regulars with their habits and budgets, bag sizes and street prices, weekly rent, the starter kit and later gear, and heat, each tagged with the demo version that first uses it.
- A data check (`Tools/check-data.py`) that runs with the repo check, so a typo in a table is caught before Unreal imports it.
- Heat simulation for demo version 2, not in the game yet: smell, light, noise, visitors, sales and the power bill raise suspicion that fades over days, heat levels set off a neighbor's comment, an inspection notice, a patrol, a knock or the warning ending, warnings always come before the police, and a breakdown shows what gave the player away. Automatic tests play 14-day demo runs with real plants and customers on every push.
