Several scripts ended in a Python error, or in "unbound variable", where a plain sentence was needed: the balance sweep's `--try` with a word in place of a number, the status page, the versions check and the docs check in a copy Git can't read, the status page and the docs check when a page was saved as UTF-16, the Unreal and browser build scripts when no home folder is set, and the cast sheets build when the folder for its pages was missing. Now each says what is wrong and what to do about it, and the cast sheets build makes the folder.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: e85b74085169, d74f8472595d, cd1d3f5dccac
Title: Scripts ended in an error dump instead of saying what was wrong
Page: checks-and-scripts

## What was broken

```diff
@@ balance-sweep.py @@
-         setting[lever_id] = float(text)
```

The balance sweep plays the first week over and over to see what each number does, and `--try` tests a number you pick. `float` turns text such as `24` into a number. Given a word, it raises an error, and nothing here caught it, so the script ended in a Python error.

```diff
@@ unreal-env.sh @@
  set -euo pipefail
  …
! UE_ROOT="${UE_ROOT:-$HOME/UnrealEngine/5.9}"
```

The last line decides where Unreal is: `UE_ROOT` if you set it, otherwise a folder inside your home folder, `HOME`. The `u` in `set -euo pipefail` tells the script to stop at any name that has no value. With no `UE_ROOT` and no home folder set, all it said was "HOME: unbound variable".

```diff
@@ versions.py @@
-     tags = {parse(tag.removeprefix("v")): tag for tag in git("tag", "--list").split()}
```

This asks Git which builds have already been given out. A copy of the project downloaded as a zip has no Git history, so Git fails there, and that came out as a Python error too.

## What fixed it

```diff
@@ balance-sweep.py @@
+         try:
+             setting[lever_id] = float(text)
+         except ValueError:
+             setting[lever_id] = math.nan
+         if not math.isfinite(setting[lever_id]):
+             raise SweepError(f"--try {item}: '{text}' isn't a number. …")
```

`try` runs a line that might fail, and `except` says what to do if it does. A word becomes `nan`, short for "not a number". `isfinite` is only true for an ordinary number, so a word, `nan` and `inf` (infinity) all get the same plain sentence.

```diff
@@ unreal-env.sh @@
+ if [[ -z "${UE_ROOT:-}" && -z "${HOME:-}" ]]; then
+   echo "HOME isn't set, so Unreal's usual place (~/UnrealEngine/5.9) can't be worked out. …" >&2
+   exit 1
+ fi
```

`-z` asks whether something is empty. If both `UE_ROOT` and `HOME` are, the script now says which one to set, and stops.

```diff
@@ versions.py @@
+     try:
+         listed = git("tag", "--list")
+     except subprocess.CalledProcessError as trouble:    # …
+         sys.exit("The builds that were given out are marked in Git, and Git can't read this repository:\n"
```

The script now catches Git's failure, and `sys.exit` prints an explanation and ends it. The status page and the docs check got the same care, and they now name a page saved as UTF-16 (another way of storing text). The cast sheets build makes its missing folder itself.
