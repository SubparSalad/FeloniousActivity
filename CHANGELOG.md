# Changelog

Every notable change to Felonious Activity goes here, newest first. Player-facing patch notes for each build are written from this log and kept in [docs/patch-notes](docs/patch-notes/README.md).

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Version numbers work like this:

- **0.x.0**: a new playable build, such as 0.1.0 for the first one-room prototype.
- **0.x.y**: a fix build on top of it.
- **1.0.0**: Early Access launch.

Changes collect under **Unreleased** until a build is made. Then that heading becomes the build's version and date, and a fresh Unreleased section starts on top. `Tools/draft-changelog.sh` drafts the list from commit messages.

## [Unreleased]

### Added

- Character creation designed, not built yet: name, pronouns, six starting looks, skin tone, hair, voice, and later body and face sliders and mixed outfits, as data tables in `Data/Character/` that the data check now covers, including its adult-only rules.
- Ten game mechanics worked out in depth in `docs/mechanics/`, each with how it plays, its rules and numbers, the data it needs, its demo version and a test: exact bags from real buds, smell that moves between rooms, neighbors who remember, the search after a knock, vetting new buyers, making change, regulars who remember, hours in the day, nerve and cover stories. Design only, nothing built yet.
- The one-room demo's story and dialogue: three regulars, the landlord, the neighbor, the contact's text-message tutorial, Mom's voicemails, and the moving-up, evicted and caught endings, as data tables in `Data/Story/` with a readable script and a checker (`Tools/story.py`).
- Every line of dialogue fits a character the player makes: nobody gives Ash a gender or a look, and the name comes from `{PlayerName}`, ready for character creation in stage 3.
- Repository set up: README, roadmap, content rules, setup and workflow guides, patch notes template and this changelog.
- Git LFS tracking for Unreal assets and source art, and an Unreal-ready `.gitignore`.
- `CLAUDE.md` with the game's rules, so every Claude Code session starts from the same decisions.
- Beginner guides: a first-month learning path in 20 sessions, from installing Unreal to a gray-box studio with a watering can you can pick up, plus guides for working with Claude, Unreal on Linux, testing in the editor and Unreal's terms in plain words.
- Native Linux setup for CachyOS: a setup guide for the Linux Unreal Editor, Vulkan and VS Code, and helper scripts to open the editor, build the C++ code, refresh project files and add an app launcher.
- Issue forms for bugs and ideas, a pull request checklist, and an automatic check that keeps large files in Git LFS and temporary Unreal folders out of the repository.
- Starting numbers for the one-room demo as data tables: three regulars with their habits and budgets, bag sizes and street prices, weekly rent, the starter kit and later gear, and heat, each tagged with the demo version that first uses it.
- Demo version two's heat dialogue: the first sign of each leak, the neighbor's comments on whatever she noticed most, the inspector's visit, the first patrol, every knock after the first, the raid, and a caught ending that says what gave you away, one line per cause. The story check now fails if a cause of heat is missing its lines.
- A data check (`Tools/check-data.py`) that runs with the repo check, so a typo in a table is caught before Unreal imports it.
- Plant simulation, not in the game yet: growth stages, watering, lamp light and burn, plant food, stress and health, harvest timing, drying, curing and a quality grade from Shake to Exotic. Four strains and the rules for version one, the demo and the full game live in data tables, and automatic tests grow every strain for 100 in-game days on every push.
- Version one's placeholder sounds and gray-box models, made from code for free: the phone buzz, pouring water, snipping, the scale, sealing a bag, each regular's own knock and counting cash, plus the plant at four growth stages and the props you use (pot, lamp, watering can, tray, scissors, scale, bags, cash jar, phone, wall clock and front door). They're in `SourceArt/`, ready to import as each feature is built.
