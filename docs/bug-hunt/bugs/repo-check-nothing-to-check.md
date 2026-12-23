Started from a folder outside the repository, or in a copy without its `.git` folder, the repository check (`Tools/check-repo.sh`) said "No commits yet, nothing to check" and passed without checking anything. Now it checks the repository it sits in, whichever folder it's started from, and when Git can't read that repository it says nothing was checked and fails.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: The repository check passed without checking anything
Page: checks-and-scripts

## What was broken

```diff
@@ check-repo.sh @@
- cd "$(git rev-parse --show-toplevel)"

! if ! git rev-parse --verify --quiet HEAD >/dev/null; then
!   echo "No commits yet, nothing to check."
!   exit 0
  fi
```

The first line asks Git for the repository's main folder and goes there. Git looks from the folder you are standing in, not from where the script is. Started from somewhere else, Git had no answer, and the script stayed where it was and went on. The next lines ask for the newest commit. There was none to find there either, so the script took it for a brand new repository, said "nothing to check" and ended with `exit 0`, which is how a script says "all good".

## What fixed it

```diff
@@ check-repo.sh @@
+ if ! REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"; then
+   echo "Git can't read the repository this script is in (its message is above), so nothing was checked." >&2
+   exit 1
+ fi
+ cd "$REPO_ROOT"
```

`BASH_SOURCE` is the script's own place on the disk, so Git now looks from there, whichever folder you are in. If Git still can't read the repository, the script says nothing was checked and ends with `exit 1`, which means "failed". A check that didn't happen can't pass any more.
