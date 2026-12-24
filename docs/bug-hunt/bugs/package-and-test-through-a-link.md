Started through a link (a shortcut made with `ln -s`), `Tools/package-game.sh` and `Tools/test-unreal.sh` stopped at once with "unreal-env.sh: No such file or directory". Now both follow the link to their real folder, as the scripts that open and build the project do. Tried with stand-ins for Unreal.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/412
Commit: 5a718b3fdaaf
Title: The packaging and test scripts didn't start through a link
Page: checks-and-scripts

## What was broken

```diff
@@ package-game.sh @@
- source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"
```

`source` reads in a second file, `unreal-env.sh`, which works out where the project and Unreal are. `${BASH_SOURCE[0]}` is the path the script was started by, and `dirname` takes the folder part of it. Through a link that is the link's folder, where `unreal-env.sh` isn't.

## What fixed it

```diff
@@ package-game.sh @@
+ source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"
```

`realpath` follows a link to the real file before `dirname` takes its folder, so the settings are found next to the script. `test-unreal.sh` got the same line.
