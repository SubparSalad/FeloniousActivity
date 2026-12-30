# Tools

Every command for building, testing, checking and drawing the game, grouped by what you want to do.

[Home](../README.md) · [Project status](../docs/status.md) · [Roadmap](../docs/roadmap.md) · [Patch notes](../docs/patch-notes/README.md) · [Bug hunt](../docs/bug-hunt/README.md) · [All docs](../docs/README.md)

## Start with these

```bash
# build the browser version
bash Tools/build-prototype.sh
# test the simulation
bash Tools/test-sim.sh
# check the data tables
python3 Tools/check-data.py
# run before every push
bash Tools/check-repo.sh
```

Run them from the project's folder. Most scripts need only Python 3. Some need more, such as a C++ compiler, Chromium or [Emscripten](prototype/build/emsdk-env.sh), and the comment at the top of each says so.

## Play and build the browser version

This is what can be played today. The developer tests it in a private copy, and there is no public link.

| Command | What it does |
| --- | --- |
| `bash Tools/build-prototype.sh` | Builds the browser version as a web page you can play ([how it works](prototype/README.md)). |
| `bash Tools/test-prototype.sh` | Checks that the browser build plays the same game as a build for a PC. |
| `bash Tools/package-web.sh` | Makes the folder for a website of the game's own. [Nothing goes online by itself](prototype/README.md#putting-it-on-a-website). |
| `bash Tools/replay-session.sh F1.log` | Turns a [session log](../docs/playtest/session-log.md) into a page of facts, or with `--walk` a step-through page. |

To play a build on this PC, serve it, then open `http://localhost:8000`:

```bash
python3 -m http.server 8000 \
  -d Saved/Prototype/web
```

## Check your work

| Command | What it does |
| --- | --- |
| `bash Tools/check-repo.sh` | Checks files, data tables, dialogue, docs and design rules before a push, as GitHub does. |
| `bash Tools/test-sim.sh` | Builds and runs the simulation's tests against the real data tables, without Unreal. |
| `python3 Tools/check-all.py` | Runs the checks GitHub would run for your branch (`--all` for every one), so you push once. |
| `python3 Tools/test-tools.py` | Runs the tests for these scripts, several at once. |
| `python3 Tools/check-loaders.py` | Loads every data table with the game's own loaders and says what they refuse. |
| `python3 Tools/check-data.py` | Checks every cell of the data tables and says what to fix ([how to read it](../docs/guides/changing-numbers.md)). |
| `python3 Tools/check-docs.py` | Checks that the docs' links, file names and headings still match the repository. |
| `python3 Tools/check-text.py` | Checks that player text can be [translated](../docs/translation/README.md) later, and `--count` also counts its words. |
| `python3 Tools/check-structs.py` | Checks that the data tables fit the C++ code Unreal will read them with. |
| `python3 Tools/check-saves.py` | Checks that nothing the simulation remembers is missing from the save. |
| `python3 Tools/check-unreal.py` | Checks the C++ written for Unreal without needing Unreal, using [stand-in headers](unreal-stubs/README.md). |
| `bash Tools/sim-speed.sh` | Checks that no change made the simulation much slower ([how to read it](../docs/guides/simulation-speed.md)). |
| `bash Tools/stress-saves/run.sh damage` | Damages saves on purpose to find what breaks, after a change to the [save code](stress-saves/README.md). |

## Balance, numbers and playtests

Several of these play systems that are written and tested, then switched off until their turn.

| Command | What it does |
| --- | --- |
| `bash Tools/balance-sweep.sh` | Plays the first week with each main number changed and reports [what it does](../docs/balance/week-one.md). |
| `bash Tools/cut-sweep.sh` | Plays two weeks of the grower's cut and reports [its two price targets](../docs/balance/grower-cut.md). |
| `bash Tools/long-game.sh` | Plays eleven months as six kinds of player and reports [where the economy breaks](../docs/balance/long-game.md). |
| `python3 Tools/pacing.py` | Works out how many real hours the [climb from a broke start](../docs/design/progression.md) takes. |
| `python3 Tools/caught.py` | Works out what happens [after an arrest](../docs/design/after-the-arrest.md), to check that getting caught stays fair. |
| `python3 Tools/turf.py` | Plays twelve weeks beside each [rival crew](../docs/design/rivals.md) and shows what each answer costs. |
| `python3 Tools/products.py` | Shows what each [invented product](../docs/design/products.md) is good and bad for, from its numbers. |
| `python3 Tools/fronts.py` | Plays twelve weeks of owning [the laundromat](../docs/design/fronts.md) and shows what each way of running it earns. |

## Words, story and cast

| Command | What it does |
| --- | --- |
| `python3 Tools/story.py build` | Checks the dialogue tables and rebuilds the readable scripts after you edit a line. |
| `python3 Tools/story.py check` | Checks the dialogue only, and fails if a readable script is out of date. |
| `python3 Tools/phone.py` | Shows what the [phone](../docs/story/phone.md) would say on each day of the demo. |
| `python3 Tools/radio.py` | Prints a [radio](../docs/audio/radio.md) news bulletin, as both stations would read it. |
| `python3 Tools/cast_sheets.py build` | Rebuilds the cast's [character sheets](../SourceArt/prompts/characters.md) and lineup from two tables. |
| `python3 Tools/cast_sheets.py check` | Checks that every character sheet fits the story, the models and the style guide. |
| `python3 Tools/fontkit.py` | Rewrites the list of letters the fonts can draw, after a font changes. |

## Docs, status and plans

| Command | What it does |
| --- | --- |
| `python3 Tools/status.py --check` | Says whether the list of parts still fits after you add a page, table or code. |
| `python3 Tools/status.py` | Updates [project status](../docs/status.md) and the front page's numbers, which the weekly bug checks do. |
| `python3 Tools/status.py --page` | Builds the status as a page for a phone. |
| `python3 Tools/pr-times.py` | Says how long pull requests of the last 8 hours took, from first commit and from opening to merge. Needs `gh`. |
| `python3 Tools/roadmap-order.py` | Adds up the roadmap's build weeks, as they are now and [as proposed](../docs/proposals/roadmap-order.md). |

## Pictures, maps and previews

| Command | What it does |
| --- | --- |
| `blender --background --python Tools/draw-banner.py` | Builds, lights and photographs the front page's banner, in a few minutes. Add `-- --quick` for a rough look. |
| `python3 Tools/make-favicon.py` | Draws [the website's tab icon](../docs/marketing/logo-and-capsules.md#the-websites-tab-icon). `--set` makes every file the website needs. |
| `python3 Tools/make-github-pictures.py --share` | Makes the link preview picture, which you upload in the repository's settings on GitHub. |
| `python3 Tools/make-store-art.py` | Draws [the blinds logo](../docs/marketing/logo-and-capsules.md) and its Steam store pictures, and the three ideas not picked. `--png` adds PNG copies. |
| `python3 Tools/make-storyboard.py` | Checks the [trailer's](../docs/marketing/trailer.md) shot list and draws it as a storyboard. |
| `python3 Tools/make-studio-plan.py` | Checks the studio's [floor plan](../docs/level/studio-layout.md) and redraws it after you move something. |
| `python3 Tools/make-world-map.py` | Checks [the town](../docs/world/README.md) past the one-room demo and redraws its maps. |
| `python3 Tools/make-style-sheet.py` | Checks the game's colors and redraws [the color sheet](../docs/look/visual-style.svg) after you change one. |
| `python3 Tools/make-ui-wireframes.py` | Redraws the gray-box pictures of every [screen](../docs/ui/README.md). |
| `python3 Tools/make-icons.py` | Draws [version one's icons](../docs/ui/icons.md) from code, and `--check` only checks them. |
| `python3 Tools/draw-screens.py` | Draws the demo's screens from [the build guides](../docs/guides/demo-screens/README.md) and finds words that don't fit. |
| `python3 Tools/preview-lighting.py` | Works out how bright [the studio](../docs/level/room-lighting.md) gets each hour, and `--pictures` draws it. |
| `python3 Tools/preview-hallway.py` | Draws what you see of the hallway through the door's chain gap and peephole. |

## Sounds, models and motions

| Command | What it does |
| --- | --- |
| `python3 Tools/make-placeholder-sounds.py` | Makes version one's placeholder sounds from code. |
| `python3 Tools/make-later-sounds.py` | Makes the placeholder sounds for demo versions two to five. |
| `python3 Tools/make-ambience.py` | Makes the studio's [background sound](../docs/audio/README.md), such as rain and the building. |
| `python3 Tools/make-music.py` | Makes the demo's music, from the neighbor's song to the score. |
| `python3 Tools/preview-soundscape.py` | Writes a day of background sound to one WAV file you can listen to. |
| `python3 Tools/make-graybox-meshes.py` | Makes version one's [gray-box models](../SourceArt/README.md), the simple shapes used before real art. |
| `python3 Tools/make-later-models.py` | Makes the gray-box props for demo versions two to five. |
| `python3 Tools/make-visitor-models.py` | Makes gray-box bodies for everybody who comes to the door, and the cat and dog. |
| `python3 Tools/make-demo-plant.py` | Makes the demo's plant: every stage, its "something is wrong" looks and one bud (`budkit.py` draws the buds). |
| `python3 Tools/make-leaf-textures.py` | Draws the veins on the plant's leaves. |
| `Tools/build-plant-look.py` (runs inside Unreal; the command is at its top) | Makes the plant's leaf and bud materials and puts them on the plant models. |
| `python3 Tools/make-demo-gear.py` | Makes the better lamp, pocket scale and zip bags that replace their gray boxes. |
| `python3 Tools/make-street-kit.py` | Makes the first street's gray boxes, layout table and pictures (with `streetkit.py` and the `street_*.py` files). |
| `python3 Tools/later-props.py` | Lists the later versions' props and where the fixed ones go in the studio. |
| `python3 Tools/make-motions.py` | Makes [version one's motions](../docs/animation/README.md), such as the swinging door and buzzing phone. |

`python3 Tools/prototype/listen/make-sounds.py` makes every sound in the browser version, from the recordings in `SourceArt/Audio/Recorded/` and our own. `node Tools/prototype/build/sound-check.mjs` plays the built game for a minute and says how loud it is, whether anything distorts, and whether it fades when you leave.

## Bug hunt and changelog

| Command | What it does |
| --- | --- |
| `python3 Tools/bugs.py` | Makes the [bug hunt page](../docs/bug-hunt/README.md) from one file per bug ([how](../docs/bug-hunt/how-to.md)); the weekly bug checks run it. |
| `python3 Tools/bugs.py --check` | Only checks that every bug file can be read. |
| `python3 Tools/changes.py` | Shows the changes waiting for the changelog and the next patch notes ([how](../docs/changes/README.md)). |
| `python3 Tools/changes.py --gather "Short name"` | Moves the waiting changes into the changelog and a draft of the patch notes. |

## For the Unreal build, when its turn comes

> [!NOTE]
> There is no Unreal project file yet, so the editor, build, test and packaging scripts stop with a message until there is.

| Command | What it does |
| --- | --- |
| `bash Tools/open-editor.sh` | Opens the project in the Unreal Editor, in [the mode Linux needs](../docs/guides/unreal-on-linux.md#the-editor-runs-in-x11-mode). |
| `bash Tools/build-editor.sh` | Compiles the game's C++ for the editor, so close the editor first. |
| `bash Tools/generate-project-files.sh` | Refreshes the VS Code project after C++ files are added or removed. |
| `bash Tools/install-desktop-launcher.sh` | Adds the project to your desktop's app launcher. |
| `bash Tools/test-unreal.sh` | Runs the [tests inside Unreal](../docs/guides/tests-in-unreal.md) and says which failed and why. |
| `bash Tools/package-game.sh` | Packages a build that [runs without the editor](../docs/guides/making-a-build.md), with `--shipping` to give away. |
| `python3 Tools/measure-speed.py ~/Dev/Builds/0.1.0` | Plays that build, records how fast it runs and [judges it](../docs/guides/measuring-speed.md). |
| `python3 Tools/versions.py` | Says what the next [build](../docs/guides/builds-and-releases.md) can be called, and checks version and save format agree. |
| `python3 Tools/stretch-text.py Game.po` | Fills Unreal's translation file with stretched text, to [find what would break](../docs/translation/README.md). |

<details>
<summary><b>Helpers that the scripts above use</b></summary>

- `assetlog.py`, `meshkit.py` and `soundkit.py`: shared code for the model and sound makers.
- `tablekit.py`: reads the planning tables in `docs/` for the scripts that draw from them.
- `sidebyside.py`: plays many games at once for the balance sweep and the long game.
- `balance-sweep.py`, `long-game.py` and `sim-speed.py`: the Python half of the `.sh` scripts with those names.
- `caught_story.py`, `rival_story.py` and `crew_story.py`: the story rules that `story.py` runs.
- `draw-screens.js`, `fronts.cpp` and `preview-lighting.cpp`: the parts of those scripts not written in Python.
- `unreal-env.sh` and `unreal-test-results.py`: shared setup and result reading for the Unreal scripts.
- `sim-files.sh`: finds the simulation's files for other scripts, and prints them when you run it.
- The folders inside `Tools/` hold the code, tables and tests these scripts use.

</details>

A new script gets its row on this page, in the group for what somebody wants to do with it.
