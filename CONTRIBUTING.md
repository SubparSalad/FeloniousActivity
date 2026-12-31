# Contributing

How to report a bug or share an idea, how to build and test the game, and how a change gets in.

[Home](README.md) · [Project status](docs/status.md) · [Roadmap](docs/roadmap.md) · [Patch notes](docs/patch-notes/README.md) · [Bug hunt](docs/bug-hunt/README.md) · [All docs](docs/README.md)

## Report a bug or share an idea

[Open an issue](https://github.com/SubparSalad/FeloniousActivity/issues/new/choose). There's a form for a bug and one for an idea.

There's no public build yet: what runs today is a private browser version. A mistake in a page, a script or the code is worth reporting too.

Yours may already be in the [bug hunt](docs/bug-hunt/README.md) or on the [roadmap](docs/roadmap.md). Anyone can read an issue, so leave out names, email addresses and folder paths.

> [!IMPORTANT]
> The code is public to read, but it isn't open source. No part of it may be copied, changed, shared or used without written permission. See the [license](LICENSE).
>
> Ideas and bug reports are welcome. If you send an idea, it may be used in the game without paying you, and you can still use your idea too. Code, art and sound from outside aren't taken into the game without a written agreement first, so please send those as an idea, not as a pull request.

## Build and test it

The rules of the game are plain C++ that runs without a game engine, so testing them takes only Git and a C++ compiler on a Linux PC:

```bash
# Test the simulation's rules
bash Tools/test-sim.sh

# Build the browser version
bash Tools/build-prototype.sh

# Check the repository
bash Tools/check-repo.sh
```

Building the browser version also needs Emscripten. [Tools](Tools/README.md) lists every command.

What's in each folder:

```text
FeloniousActivity/
├── Config/     Unreal settings
├── Content/    Unreal's levels and assets
├── Data/       Numbers, words
├── Plugins/    Simulation code
├── Source/     The game in Unreal
├── SourceArt/  Art and sound
├── Tools/      Game and scripts
├── docs/       Plans and guides
└── .github/    Checks and forms
```

Big files, such as models, sounds and pictures, are stored with [Git LFS](https://git-lfs.com).

## From an idea to `main`

These steps are for the developer and for every Claude session that works here.

1. **Is it for now?** The [roadmap](docs/roadmap.md) says which stage is being built. Something for a later stage goes on that list instead.
2. **Make a branch.** One feature or one fix at a time, small enough to test in a day or two. Work done through the Unreal MCP plugin (experimental) gets its own branch, such as `mcp/plant-stages`, and a review before it merges.
3. **Keep to the rules.** [CLAUDE.md](CLAUDE.md) has the decisions about engine, code and folders. Every feature, asset and line of text passes the [content rules](docs/content-rules.md). A new kind of binary file goes into `.gitattributes` in the same commit, so Git LFS stores it.
4. **Write down what changed,** in a new file in [docs/changes](docs/changes/README.md), in the same commit. It takes a minute, and the changelog and the patch notes are made from these files.
   - The file's name starts with `added-`, `changed-` or `fixed-`.
   - Its first paragraph is for the changelog.
   - For the public patch notes, add a line that starts with `Players:` (noticeable in what can be played today) or `Coming:` (still being built). No spoilers.
   - **Never add a line to `CHANGELOG.md` yourself.** That's where pull requests used to collide.
5. **Write down each bug** you find or fix, in a file of its own in `docs/bug-hunt/bugs/`, in the same pull request. It has a plain paragraph, then `Found:`, `Fixed:` and `Where:` lines. Leave `Fixed:` out while the bug is open ([how it works](docs/bug-hunt/how-to.md)).
6. **Tell the status page.** A new design page, data table, simulation code or test goes under a part in `Tools/status/systems.toml`. Then run `python3 Tools/status.py --check` and commit the list.
7. **Commit** with a message that starts with [its type](#commit-messages).
8. **Check it** before you push. This runs what GitHub would run for your branch, and says what's wrong.

   ```bash
   python3 Tools/check-all.py
   ```

9. **Open a pull request** once the work is finished, and fill in its checklist ([why once](docs/guides/github-checks.md#the-rules)). GitHub runs the same checks, and the change merges once they pass and any review it needs is done.

> [!WARNING]
> This repository is public. Never commit passwords, keys, payment details, packaged builds or the `Saved/`, `Intermediate/`, `DerivedDataCache/` and `Binaries/` folders. Licenses for bought assets need a private repository, so the developer switches it before the first one is committed.

New to Git, or stuck? [Saving your work](docs/guides/saving-your-work.md) has every click, and how to undo each kind of mistake. [Tools](Tools/README.md) lists every command.

## Commit messages

Every commit starts with its type, so the history can be read at a glance. Keep it to one line of plain words, about what changed for the player where you can.

| Type | Use it for |
| --- | --- |
| `feature:` | Something new the player can do or see |
| `fix:` | Something broken that now works |
| `balance:` | Numbers: prices, timings, growth rates |
| `art:` | Models, materials, lighting, sound, animation |
| `performance:` | Faster or lighter, nothing else changes |
| `docs:` | Docs, guides and patch notes |
| `tools:` | Repo setup, scripts and editor tools |

One example of each:

- `feature: plant grows through three stages`
- `fix: watering can no longer floats after drop`
- `balance: rent raised from 200 to 250`
- `art: replace gray-box lamp with final model`
- `performance: plant sim ticks hourly, not every frame`
- `docs: add growing guide`
- `tools: track .wav files with Git LFS`

A bad message, then a good one. The bad one has no type and talks about the code, not what the player sees:

```diff
- fixed the drag threshold
+ fix: a tapped lamp stays put
```

## Keep personal information out

This repository is public, and its history is public too: something removed later can still be read in an older commit. So before anything is pushed or typed into a pull request:

- **Say "the developer",** never a name, and "the developer's computer", never its name or a full path. Write `~/Dev/...` for a folder in a home folder.
- **No private links.** Name a private page by its title. No session or project links in commit messages or pull requests either.
- **No time zones.** Merge through the API with the header `Time-Zone: Etc/UTC`, and commit on your own computer with `env TZ=UTC git commit`.
- **Sensitive things** go in a folder on the developer's computer that isn't inside any copy of this repository.
- **After importing a file in Unreal,** run `python3 Tools/check-private.py --fix`. Unreal writes the file's full path, user name and all, into the asset. GitHub can't check assets (it doesn't download them), so this is the only place it gets caught.

`Tools/check-repo.sh` runs `Tools/check-private.py`, which fails on a home folder path, an email address or a private claude.ai link. It can't recognize a name or a place, so reading what you push still matters.

## How not to clash

Two pull requests that change the same line stop each other: the second can't merge until somebody brings `main` in and every check runs again. So a new thing gets a file of its own, and nobody edits a shared list for it:

| What's new | Where it goes |
| --- | --- |
| A change for the changelog | [A file in docs/changes](docs/changes/README.md), never a line in `CHANGELOG.md`. |
| A bug | [A file in docs/bug-hunt/bugs](docs/bug-hunt/how-to.md). Leave `docs/bug-hunt/README.md` alone: the weekly bug checks make it on Tuesdays. |
| Choices to review | A page in [docs/to-review](docs/to-review/). It needs no line in `docs/README.md`. |
| Notes for picking a job up again | A page in `docs/resume/`. It needs no line either. |
| A kind of save section | [A file in Tests/SaveSystems](Plugins/FeloniousSim/Tests/SaveSystems/README.md). |
| A saved number | Run `SAVE_RANGES=add bash Tools/test-sim.sh` once. It writes the line to the right file in [Fixtures/SaveRanges](Plugins/FeloniousSim/Tests/Fixtures/SaveRanges/README.md). |
| A simulation test | A `.cpp` file in `Plugins/FeloniousSim/Tests/`. The scripts find it. |
| A browser game test | A file named `<part>.test.mjs` in `Tools/prototype/build/`. `Tools/test-prototype.sh` finds it. |
| A browser game screen or feature | A file in [Tools/prototype/web/parts](Tools/prototype/web/parts/), with no line in `main.js`. [registry.js](Tools/prototype/web/registry.js) lists what it can hook into. Its looks go in a `.css` file of its own, which it adds itself, not at the end of `style.css`. **A new screen stays out of the start:** show it with `later()` from [later.js](Tools/prototype/web/later.js), which fetches it at the tap that opens it. A screen of the page's own uses `laterScreen()` there, which fetches at the first touch, and lists its files in [first-touch.mjs](Tools/prototype/build/first-touch.mjs). |
| A tool's test | A file named `test_<tool>.py` in `Tools/tests/`. |
| Something in the 3D room | Its row in [studio-layout.csv](docs/level/studio-layout.csv) and its name in one file of [Tools/studio](Tools/studio/), which says which level holds it. See below. |
| A line in a list or table | Its place by the alphabet or beside its relatives, not the end, where everybody else's goes. |

#### The 3D room's levels

Unreal keeps a level in one file that can't be merged: when two branches save the same level, one branch's work is thrown away. So the room is several levels, and a job saves only its own.

| Level | Its file | What's in it | The job that changes it, from the [build queue](docs/roadmap.md) |
| --- | --- | --- | --- |
| `L_Studio` | `Tools/build-studio-level.py` | Walls, floor, lights, kitchen, the player starts | Settings, sounds and other work on the room itself |
| `L_Studio_Grow` | [grow.py](Tools/studio/grow.py) | The closet door, pot, lamp, seeds and trim tray | Lamp height, feeding and other plant work |
| `L_Studio_Table` | [table.py](Tools/studio/table.py) | The table, scale, bags and cash | Scale and bags; later the price and cash jar |
| `L_Studio_Door` | [door.py](Tools/studio/door.py) | The front door, its chain and the hallway | Regulars at the door |
| `L_Studio_Bed` | [bed.py](Tools/studio/bed.py) | The mattress | Rent, sleep and continue |
| `L_Studio_Clock` | [clock.py](Tools/studio/clock.py) | The wall clock | Time passes |
| `L_Studio_Phone` | [phone.py](Tools/studio/phone.py) | The phone | The phone |
| `L_Studio_Carry` | [carry.py](Tools/studio/carry.py) | The watering can and soil bag | Pick up and carry |
| `L_TallowStreet` | `Tools/build-city-block.py` | The street and everything outside | Street and city work |

- **Build only your level:** `build-studio-level.py grow`, never `all` for one change. The script's top says the whole command. Check `git status`: only your level's `.umap` should have changed.
- **A data table it remade** shows in `git status` as a changed `Data/*.uasset`. If you didn't change its CSV, put it back with `git checkout -- Content/FeloniousActivity/Data`.
- **A thing that moves to another job** moves its name between the two files. Build both levels.
- **Things that point at each other** (the pot and its lamp) stay in one level: Unreal drops a link from one level to another.
- **A new level** is a new file in `Tools/studio` and a row here. Building it also saves `L_Studio`, where it's hung, so add new levels one branch at a time.

Some things look like shared lists and have to stay in one file, because the clash is real. Two branches that take the same save section or field number would break saves, so [the save plan](docs/proposals/save-plan.md#reserved-numbers) hands each feature its own numbers, and a feature that isn't in it takes the next free block there. The same goes for the size checks of saved structs: change the number to what the compiler says after merging.

Leave these alone, because scripts write them: `docs/status.md` and the numbers between the markers in `README.md`.

### When to bring `main` in

Only when GitHub says "This branch has conflicts". Main asks for nothing else, and every push starts [all the checks](docs/guides/github-checks.md) over. When the checks are green, merge right away: the longer a finished pull request waits, the more likely it clashes.

```bash
git fetch origin main
git merge origin/main
```

If `docs/status.md` conflicts anyway, or the check says it was changed, take main's copy:

```bash
git checkout origin/main \
  -- docs/status.md
```
