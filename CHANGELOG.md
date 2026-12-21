# Changelog

Every notable change to Felonious Activity goes here, newest first. Player-facing patch notes for each build are written from this log and kept in [docs/patch-notes](docs/patch-notes/README.md).

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Version numbers work like this:

- **0.x.0**: a new playable build, such as 0.1.0 for the first one-room prototype.
- **0.x.y**: a fix build on top of it.
- **1.0.0**: Early Access launch.

Changes collect under **Unreleased** until a build is made. Then that heading becomes the build's version and date, and a fresh Unreleased section starts on top. `Tools/draft-changelog.sh` drafts the list from commit messages.

## [Unreleased]

### Added

- Crafting rules, not in the game yet: one recipe system for everything the player makes, starting with version one's hand trim and bagging. Weigh with handfuls, pinches and crumbs on a pocket scale that rounds to a tenth of a gram, and every sealed bag remembers its true weight, so a light bag is caught later. Recipes, steps and grab sizes live in data tables, with rows ready for a floorboard stash (version 2), smell-proof bags (version 4) and cooking on a hot plate (version 5). Automatic tests weigh hundreds of bags on every push.
- The one-room demo's story and dialogue: three regulars, the landlord, the neighbor, the contact's text-message tutorial, Mom's voicemails, and the moving-up, evicted and caught endings, as data tables in `Data/Story/` with a readable script and a checker (`Tools/story.py`).
- Repository set up: README, roadmap, content rules, setup and workflow guides, patch notes template and this changelog.
- Git LFS tracking for Unreal assets and source art, and an Unreal-ready `.gitignore`.
- `CLAUDE.md` with the game's rules, so every Claude Code session starts from the same decisions.
- Beginner guides: a first-month learning path in 20 sessions, from installing Unreal to a gray-box studio with a watering can you can pick up, plus guides for working with Claude, Unreal on Linux, testing in the editor and Unreal's terms in plain words.
- Native Linux setup for CachyOS: a setup guide for the Linux Unreal Editor, Vulkan and VS Code, and helper scripts to open the editor, build the C++ code, refresh project files and add an app launcher.
- Issue forms for bugs and ideas, a pull request checklist, and an automatic check that keeps large files in Git LFS and temporary Unreal folders out of the repository.
- Starting numbers for the one-room demo as data tables: three regulars with their habits and budgets, bag sizes and street prices, weekly rent, the starter kit and later gear, and heat, each tagged with the demo version that first uses it.
- A data check (`Tools/check-data.py`) that runs with the repo check, so a typo in a table is caught before Unreal imports it.
- Plant simulation, not in the game yet: growth stages, watering, lamp light and burn, plant food, stress and health, harvest timing, drying, curing and a quality grade from Shake to Exotic. Four strains and the rules for version one, the demo and the full game live in data tables, and automatic tests grow every strain for 100 in-game days on every push.
- Saving and loading, not in the game yet: the plant and the harvested buds are saved the moment they change, so a crash or power cut loses seconds, not a day. Damaged or half-written saves are repaired from what was safely written, a harvest is never saved half done, and saves from a newer version are left untouched. Automatic tests crash the save at every byte and check that the first save format still loads.
- Heat simulation for demo version 2, not in the game yet: smell, light, noise, visitors, sales and the power bill raise suspicion that fades over days, heat levels set off a neighbor's comment, an inspection notice, a patrol, a knock or the warning ending, warnings always come before the police, and a breakdown shows what gave the player away. Automatic tests play 14-day demo runs with real plants and customers on every push.
- Selling and money simulation, not in the game yet: regulars text orders and knock in the evening, pay, haggle once or walk depending on your price, grumble at a light bag, and run out of money before payday. Cash goes in the jar, rent comes out on day 7, and an empty jar on rent night ends the run. Automatic tests play 100 first weeks from seed to rent: a well-kept plant pays the first rent every time, a neglected one never does.
- New data columns for selling: the starting price per gram, when order texts and knocks come, how long a customer waits at the door, and how likely each regular walks if you hold your price at their limit.
- Regulars who remember, for demo version 3, not in the game yet: each regular keeps a short diary of what you did (light or generous bags, opening the door on time or leaving them knocking, slow or missing replies, price and quality against last time, credit given or refused), and their trust in you rises and falls with it. Trust changes how often they text, what they pay and how often they walk, whether they tip, ask to pay later or send a friend, and vivid memories change their next text and hello at the door, in their own voice. Versions 1 and 2 play exactly as before, and automatic tests prove it event for event.
- An automatic playthrough of version one's whole first week, not a feature yet: five kinds of simulated player grow, trim, bag, sell, pay rent, save and reload through every simulation at once, and the test prints when the first sale lands, how the rent goes and how much of each day has nothing to do.
