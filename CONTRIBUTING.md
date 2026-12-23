# Contributing

How to report a bug or share an idea, how to build and test the game, and how a change gets in.

[Home](README.md) · [Project status](docs/status.md) · [Roadmap](docs/roadmap.md) · [Patch notes](docs/patch-notes/README.md) · [Bug hunt](docs/bug-hunt/README.md) · [All docs](docs/README.md)

## Report a bug or share an idea

[Open an issue](https://github.com/SubparSalad/FeloniousActivity/issues/new/choose). There's a form for a bug and one for an idea.

There's no public build yet: what runs today is a private browser version. A mistake in a page, a script or the code is worth reporting too.

Yours may already be in the [bug hunt](docs/bug-hunt/README.md) or on the [roadmap](docs/roadmap.md). Anyone can read an issue, so leave out names, email addresses and folder paths.

> [!IMPORTANT]
> The code is public to read, but it isn't open source. No part of it may be copied, changed, shared or used without written permission. See the [license](LICENSE).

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
├── Data/       Numbers, words
├── Plugins/    Simulation code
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
8. **Check it** before you push. `check-repo.sh` says what's wrong and what to do about it. Run `test-sim.sh` as well if you changed the simulation.

   ```bash
   bash Tools/check-repo.sh
   bash Tools/test-sim.sh
   ```

9. **Open a pull request** and fill in its checklist. GitHub runs the same checks, and the change merges once they pass and any review it needs is done.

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

## Files that everybody changes

Two pull requests that change the same line stop each other. A few files are touched by nearly all of them:

| File | What to do |
| --- | --- |
| `CHANGELOG.md` | Leave it alone and add [a file in docs/changes](docs/changes/README.md) instead. |
| `docs/status.md` | Leave it alone and don't commit it: the weekly bug checks update it on Tuesdays. |
| The numbers between the markers in `README.md` | `python3 Tools/status.py` writes them, so never edit them by hand. |
| `docs/bug-hunt/README.md` | Never edit it: the weekly bug checks make it from the bug files on Tuesdays. |
| The test count in the [simulation's README](Plugins/FeloniousSim/README.md) | It isn't written there any more, so don't add it back. |

`bash Tools/test-sim.sh` prints the test count.

Bring in `main` right before you merge:

```bash
git fetch origin main
git merge origin/main
```

If `docs/status.md` conflicts anyway, or the check says it was changed, take main's copy:

```bash
git checkout origin/main \
  -- docs/status.md
```
