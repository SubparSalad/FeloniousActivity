# GitHub's checks

Every pull request is checked by GitHub before it merges, and main is checked again after every merge. This page says which check looks at what, why one is sometimes missing from a pull request, and how to keep them quick.

## What runs when

| Check | What it does | On a pull request |
| --- | --- | --- |
| Repo check | Files, data tables, docs, and the tests of the scripts | Always |
| Simulation tests | Every simulation test with two compilers, once more under memory checks, and the speed count | When the simulation, the data tables, its scripts or the two documents its tests read change |
| Balance sweep | The week and the long game still play | When the simulation, the data tables or its scripts change |
| Unreal code check | The Unreal code compiles, and planted mistakes are caught | When the Unreal code, the plugins or its scripts change |
| Browser prototype | The browser and the PC play the same game | When the browser game, the simulation or the data tables change |

**A check that isn't there was skipped on purpose.** None of the pull request's files can change its answer. On main they all run, whatever changed.

## Why skipping is safe

Each check has a list of the files it needs, at the top of its file in `.github/workflows/`. A pull request that changes none of them skips it.

When the check does run on a pull request, it gets **only the files on its list**. So if a test starts to read a new file that isn't listed, it fails right there, in the pull request that added it. The fix is one line: add the file to both copies of the list, under `paths:` and under `NEEDS:`. `Tools/tests/test_github_checks.py` makes sure the two copies stay the same.

Two things it can't catch, which main does after the merge:

- A test that takes whatever it finds in a folder would find less, instead of failing. List the whole folder for such a test.
- GitHub looks at the first 3,000 changed files only. In a bigger pull request it could miss one that matters.

Main has no required checks. If one of these is ever made required in GitHub's settings, a pull request that skips it would wait forever: GitHub keeps a skipped workflow at "pending". Repo check is the one that could be required, because it always runs.

## Why compiling is quick

Most of the simulation hasn't changed since the last merge. `ccache` keeps the files main compiled, and gives one back only when the file, every header in it, the flags and the compiler are the same, letter for letter. Only main fills the store, and its first run each day compiles everything from scratch. The tests themselves always run.

The Unreal check keeps the packages of its compiler the same way, because on a slow day they took four minutes to arrive.

A change to a header that every file reads, such as `PlantModel.h`, still compiles nearly everything, and takes as long as it used to.

## Getting a pull request merged sooner

- **Don't pull in main unless GitHub says the branch has conflicts.** Main doesn't ask for branches to be up to date, and every push starts the checks over.
- **Push once, when it's ready.** A new push stops the checks that were running and starts them again.
- **A pull request with conflicts isn't checked at all.** GitHub waits until they are fixed, and says nothing about it.
