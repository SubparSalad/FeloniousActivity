# GitHub's checks

GitHub checks every pull request before it merges, and main again after a merge. This page says which check looks at what, why one is sometimes missing, and how to use as little of GitHub as possible.

## The rules

1. **Check on your PC first:** `python3 Tools/check-all.py` runs what GitHub would run for your branch. `--all` runs everything.
2. **Open the pull request when the work is finished.** Pushing a branch that has no pull request starts nothing. If a pull request has to be open while you're still working, make it a draft: drafts aren't checked until they're marked ready.
3. **Push once.** Every push to an open pull request starts its checks again, so put all of a review's fixes in one push.
4. **One pull request for things that belong together.** A change's notes, bug files and follow-up fixes go in its own pull request, not in another one.
5. **Don't pull in main unless GitHub says the branch has conflicts.** Main doesn't ask for branches to be up to date, and every push starts the checks over.
6. **Re-run only what failed**, with "Re-run failed jobs", and only when the failure wasn't the change's fault.
7. **A new check, or a new file a check reads, goes on the check's list** (below). Every new workflow needs a list of files, drafts skipped and a concurrency group.

## What runs when

| Check | What it does | On a pull request and after a merge |
| --- | --- | --- |
| Repo check | Files, data tables, docs, and the tests of the scripts | Always |
| Simulation tests | Every simulation test with two compilers, once more under memory checks, and the speed count | When the simulation, the data tables, its scripts or the two documents its tests read change |
| Balance sweep | The week and the long game still play | When the simulation, the data tables or its scripts change |
| Unreal code check | The Unreal code compiles, and planted mistakes are caught | When the Unreal code, the plugins or its script change |
| Browser prototype | The browser and the PC play the same game | Only when the browser game's own files change, and only on a pull request |
| Nightly check of main | The simulation, balance, Unreal and browser checks, on everything | Once a day, when something was merged. Also by hand: Actions tab, "Run workflow" |

**A check that isn't there was skipped on purpose.** The browser game is closed, so a change to the simulation or the data tables no longer waits for its check: the nightly run does it. If that run goes red, fix it like any other red check. `python3 Tools/check-all.py --browser` finds it sooner.

After a merge, a check that has started is finished. Of those still waiting in line only the newest is kept, because it holds every merge before it. So during a busy hour some merges show "cancelled" on main.

## Why skipping is safe

Each check has a list of the files it needs, at the top of its file in `.github/workflows/`. A change that touches none of them skips it.

When the check does run on a pull request, it gets **only the files on its list**. So if a test starts to read a new file that isn't listed, it fails right there, in the pull request that added it. The fix is one line: add the file to all three copies of the list, under `paths:` twice and under `NEEDS:`. `Tools/tests/test_github_checks.py` makes sure the copies stay the same. The browser check is the exception: it takes the whole repository.

Two things a list can't catch, which the nightly run does:

- A test that takes whatever it finds in a folder would find less, instead of failing. List the whole folder for such a test.
- GitHub looks at the first 3,000 changed files only. In a bigger change it could miss one that matters.

Main has no required checks. If one of these is ever made required in GitHub's settings, a pull request that skips it would wait forever: GitHub keeps a skipped workflow at "pending". Repo check is the one that could be required, because it always runs.

## What counts against a limit

- **Machine time is free** for a public repository on GitHub's standard machines ([GitHub's billing page](https://docs.github.com/en/billing/concepts/product-billing/github-actions)). Saving it still matters: an account only gets so many machines at once, so every run that didn't need to happen makes the next one wait. If the repository is made private (for bought assets), the minutes start to count.
- **Large files (Git LFS)** have a monthly allowance for storage and downloads, also for public repositories ([LFS billing](https://docs.github.com/en/billing/concepts/product-billing/git-lfs)). No check downloads them: every checkout says `lfs: false`. Keep it that way.
- **Self-hosted runners** (GitHub running the checks on your own PC) aren't used. On a public repository a stranger's pull request could run its code on that PC.

## Why compiling is quick

Most of the simulation hasn't changed since the last merge. `ccache` keeps the files main compiled, and gives one back only when the file, every header in it, the flags and the compiler are the same, letter for letter. Only main fills the store, and its first run each day compiles everything from scratch. The tests themselves always run.

The Unreal check keeps the packages of its compiler the same way, because on a slow day they took four minutes to arrive.

A change to a header that every file reads, such as `PlantModel.h`, still compiles nearly everything, and takes as long as it used to.

**A pull request with conflicts isn't checked at all.** GitHub waits until they are fixed, and says nothing about it.
