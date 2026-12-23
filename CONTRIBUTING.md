# Contributing

How a change gets into Felonious Activity. It's for the developer and for every Claude session that works here.

**Found a bug, or have an idea?** [Open an issue](https://github.com/SubparSalad/FeloniousActivity/issues/new/choose). There's a form for each. The code is public to read but not open source, so see the [license](LICENSE) before you copy any of it.

## From an idea to `main`

1. **Is it for now?** The [roadmap](docs/roadmap.md) says which stage is being built. Something for a later stage goes on that list instead.
2. **Make a branch.** One feature or one fix at a time, small enough to test in a day or two.
3. **Keep to the rules.** [CLAUDE.md](CLAUDE.md) has the decisions about engine, code and folders. Every feature, asset and line of text passes the [content rules](docs/content-rules.md).
4. **Write down what changed,** in a new file in [docs/changes](docs/changes/README.md). It takes a minute, and it's what the changelog and the patch notes are made from. **Never add a line to `CHANGELOG.md` yourself.** That's where pull requests used to collide.
5. **Commit** with a message that starts with [its type](README.md#commit-messages), such as `fix: tapping the lamp no longer drops it`.
6. **Check it:** `bash Tools/check-repo.sh`. It says what's wrong and what to do about it. If you changed the simulation, run `bash Tools/test-sim.sh` too.
7. **Open a pull request** and fill in its checklist. GitHub runs the same checks, and the change merges once they pass and any review it needs is done.

New to Git, or stuck? [Saving your work](docs/guides/saving-your-work.md) has every click, and how to undo each kind of mistake.

## Files that everybody changes

Two pull requests that change the same line stop each other. A few files are touched by nearly all of them:

| File | What to do |
| --- | --- |
| `CHANGELOG.md` | Leave it alone. Add [a file in docs/changes](docs/changes/README.md) |
| `docs/status.md` | Leave it alone. Pull requests don't commit it: the daily checks bring it up to date. If it conflicts anyway, take main's copy: `git checkout origin/main -- docs/status.md` |
| The test count in the [simulation's README](Plugins/FeloniousSim/README.md) | It isn't written there any more, so don't add it back. `bash Tools/test-sim.sh` prints it |

Bring in `main` right before you merge: `git fetch origin main`, then `git merge origin/main`.
