Closing the terminal while the balance sweep or the long game was playing could leave its build folder behind
in `/tmp`: the script removed the folder at once, while the part still playing was tidying up inside it. The
scripts now wait for that part to finish before removing the folder. It also made GitHub's repo check fail now
and then.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/258
Commit: b2d10453cda2
Title: Closing the terminal could leave a build folder behind
Page: balance-tools

## What was broken

```diff
@@ long-game.sh @@
  trap 'rm -rf "$BUILD_DIR"' EXIT
  …
! TMPDIR="$BUILD_DIR" python3 "$REPO_ROOT/Tools/long-game.py" --binary "$BUILD_DIR/long-game" "$@"
```

`trap … EXIT` means "run this when the script ends": here, delete the build folder. Closing a terminal sends
every program in it a signal called `HUP`. The script then ran that cleanup at once, while the Python
program on the last line was still copying files into the same folder. A folder can't be deleted while
something is adding to it, so it stayed behind. `balance-sweep.sh` did the same.

## What fixed it

```diff
@@ long-game.sh @@
+ trap ':' HUP
  TMPDIR="$BUILD_DIR" python3 "$REPO_ROOT/Tools/long-game.py" --binary "$BUILD_DIR/long-game" "$@"
```

`:` is a command that does nothing. Giving the script something to do on `HUP`, even nothing, makes it
wait for Python to finish before it goes on to the cleanup. Python still gets the signal and stops itself, so
nothing keeps playing. `balance-sweep.sh` has the same new line.
