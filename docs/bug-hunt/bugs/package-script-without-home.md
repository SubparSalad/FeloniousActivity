`Tools/package-game.sh` ended in "HOME: unbound variable" where the home folder setting (HOME) wasn't set, unless BUILDS_DIR was set too, and didn't say which setting it needed. Now it stops before Unreal starts and says to set BUILDS_DIR, and with BUILDS_DIR set it packages. Tried with stand-ins for Unreal and the project.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/412
Commit: 5a718b3fdaaf
Title: Packaging without a home folder didn't say what to set
Page: checks-and-scripts

## What was broken

```diff
@@ package-game.sh @@
- BUILDS_DIR="$(realpath -m "${BUILDS_DIR:-$HOME/Dev/Builds}")"
```

`${BUILDS_DIR:-$HOME/Dev/Builds}` means "use BUILDS_DIR, and if it's empty, the Dev/Builds folder in your home folder". HOME is the setting that names your home folder. The script runs with `set -u`, which stops it when it reads a setting that doesn't exist, and the message only names that setting.

## What fixed it

```diff
@@ package-game.sh @@
+ if [[ -z "${BUILDS_DIR:-}" && -z "${HOME:-}" ]]; then
+   stop "HOME isn't set, so the usual place for builds (~/Dev/Builds) can't be worked out. Set BUILDS_DIR to the folder they go in."
+ fi
  BUILDS_DIR="$(realpath -m "${BUILDS_DIR:-$HOME/Dev/Builds}")"
```

`-z` asks "is this empty?", and `&&` means both have to be true. When there is neither a named builds folder nor a home folder to work one out from, `stop` prints what to set and ends the script.
