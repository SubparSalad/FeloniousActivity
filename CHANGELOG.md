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
- A balance sweep for the tuning week (`bash Tools/balance-sweep.sh`): it changes one of version one's main numbers at a time, and every pair of them, on scratch copies of the tables (starting cash, rent, prices, how often regulars order, when they start texting, plant yield, grow speed and day length), plays 100 first weeks per kind of player for each, and writes a readable report (`docs/balance/week-one.md`) and an interactive page that works on a phone. `--try` tests any mix of numbers without touching a table.
- Designs for every screen of the one-room demo's version one, with a HUD kept almost empty: the phone, the scale and bags, naming your product, the door, the day's summary, the menus and the eviction screen, plus sketches for versions 2 and 3. Gray-box wireframes are drawn by `Tools/make-ui-wireframes.py` (`docs/ui/`).
- Ten game mechanics worked out in depth in `docs/mechanics/`, each with how it plays, its rules and numbers, the data it needs, its demo version and a test: exact bags from real buds, smell that moves between rooms, neighbors who remember, the search after a knock, vetting new buyers, making change, regulars who remember, hours in the day, nerve and cover stories. Design only, nothing built yet.
- Crafting rules, not in the game yet: one recipe system for everything the player makes, starting with version one's hand trim and bagging. Weigh with handfuls, pinches and crumbs on a pocket scale that rounds to a tenth of a gram, and every sealed bag remembers its true weight, so a light bag is caught later. Recipes, steps and grab sizes live in data tables, with rows ready for a floorboard stash (version 2), smell-proof bags (version 4) and cooking on a hot plate (version 5). Automatic tests weigh hundreds of bags on every push.
- The one-room demo's story and dialogue: three regulars, the landlord, the neighbor, the contact's text-message tutorial, Mom's voicemails, and the moving-up, evicted and caught endings, as data tables in `Data/Story/` with a readable script and a checker (`Tools/story.py`).
- Every line of dialogue fits a character the player makes: nobody gives Ash a gender or a look, and the name comes from `{PlayerName}`, ready for character creation in stage 3.
- How version one teaches itself, in `docs/first-ten-minutes.md`: what you see when the game starts, the first ten minutes beat by beat, how the closet, pot, watering can, lamp, phone, scale, door and jar are introduced without tutorial pop-ups, what happens to a player who ignores everything, and how a second player is brought in. Design only, nothing built yet. New lines for it: the day summary now has a plant line (thirsty, drowning, burned, stretching, ready, nothing planted) and a line for passing out on the floor, and each regular texts when nobody answered the door.
- Repository set up: README, roadmap, content rules, setup and workflow guides, patch notes template and this changelog.
- Git LFS tracking for Unreal assets and source art, and an Unreal-ready `.gitignore`.
- `CLAUDE.md` with the game's rules, so every Claude Code session starts from the same decisions.
- Beginner guides: a first-month learning path in 20 sessions, from installing Unreal to a gray-box studio with a watering can you can pick up, plus guides for working with Claude, Unreal on Linux, testing in the editor and Unreal's terms in plain words.
- Native Linux setup for CachyOS: a setup guide for the Linux Unreal Editor, Vulkan and VS Code, and helper scripts to open the editor, build the C++ code, refresh project files and add an app launcher.
- A multiplayer plan in `docs/multiplayer.md`: which state lives on the server, how each simulation reaches the players, joining through the front door, what happens when a player or the host leaves, saves that belong to the host's crew, hosting on Linux and Steam, and the beginner replication mistakes to avoid. Plan only; version one keeps to the two-player test in the editor.
- Issue forms for bugs and ideas, a pull request checklist, and an automatic check that keeps large files in Git LFS and temporary Unreal folders out of the repository.
- Starting numbers for the one-room demo as data tables: three regulars with their habits and budgets, bag sizes and street prices, weekly rent, the starter kit and later gear, and heat, each tagged with the demo version that first uses it.
- Demo version two's heat dialogue: the first sign of each leak, the neighbor's comments on whatever she noticed most, the inspector's visit, the first patrol, every knock after the first, the raid, and a caught ending that says what gave you away, one line per cause. The story check now fails if a cause of heat is missing its lines.
- A data check (`Tools/check-data.py`) that runs with the repo check, so a typo in a table is caught before Unreal imports it.
- Plant simulation, not in the game yet: growth stages, watering, lamp light and burn, plant food, stress and health, harvest timing, drying, curing and a quality grade from Shake to Exotic. Four strains and the rules for version one, the demo and the full game live in data tables, and automatic tests grow every strain for 100 in-game days on every push.
- Version one's placeholder sounds and gray-box models, made from code for free: the phone buzz, pouring water, snipping, the scale, sealing a bag, each regular's own knock and counting cash, plus the plant at four growth stages and the props you use (pot, lamp, watering can, tray, scissors, scale, bags, cash jar, phone, wall clock and front door). They're in `SourceArt/`, ready to import as each feature is built.
- Saving and loading, not in the game yet: the plant and the harvested buds are saved the moment they change, so a crash or power cut loses seconds, not a day. Damaged or half-written saves are repaired from what was safely written, a harvest is never saved half done, and saves from a newer version are left untouched. Automatic tests crash the save at every byte and check that the first save format still loads.
- The save keeps the heat around the home too, ready for demo version 2: every mark and what caused it, the warnings already given, the announced inspection and the dice for patrols and knocks, so quitting and reloading can't re-roll a knock or wipe the case against you. A balance change to how fast heat fades still reaches old saves.
- Heat simulation for demo version 2, not in the game yet: smell, light, noise, visitors, sales and the power bill raise suspicion that fades over days, heat levels set off a neighbor's comment, an inspection notice, a patrol, a knock or the warning ending, warnings always come before the police, and a breakdown shows what gave the player away. Automatic tests play 14-day demo runs with real plants and customers on every push.
- Selling and money simulation, not in the game yet: regulars text orders and knock in the evening, pay, haggle once or walk depending on your price, grumble at a light bag, and run out of money before payday. Cash goes in the jar, rent comes out on day 7, and an empty jar on rent night ends the run. Automatic tests play 100 first weeks from seed to rent: a well-kept plant pays the first rent every time, a neglected one never does.
- The cash jar, the regulars, open orders and rent are saved as they change, so a run carries on after quitting, and each sale is saved in one step, so a crash can't keep the cash without the sale (not in the game yet).
- New data columns for selling: the starting price per gram, when order texts and knocks come, how long a customer waits at the door, and how likely each regular walks if you hold your price at their limit.
- An automatic playthrough of version one's whole first week, not a feature yet: five kinds of simulated player grow, trim, bag, sell, pay rent, save and reload through every simulation at once, and the test prints when the first sale lands, how the rent goes and how much of each day has nothing to do.
- How the inspection and a police knock end, for demo version 2: the inspector comes two days after the notice and passes the room, fails it for odor or finds the grow; after a knock and thirty seconds to hide, staying quiet leaves a card, a clean door lowers heat and anything in sight ends the run. The numbers are in a new table, `Data/Heat/DT_HeatRules.csv`.

### Changed

- Version one's regulars wait at the door for 2 in-game hours (75 real seconds) instead of 1 before giving up, so a first-timer busy at the scale can still get to the door.
