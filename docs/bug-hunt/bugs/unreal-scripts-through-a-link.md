Started through a link (a shortcut made with `ln -s`, for example in `~/bin`), the scripts that open, build and set up the Unreal project couldn't find their own settings, printed an error and carried on anyway. Now they follow the link to their real folder, and stop at once if the settings can't be read.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: Unreal scripts started through a link lost their settings
Page: checks-and-scripts

## What was broken

```diff
@@ open-editor.sh @@
- source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
```

`source` reads in a second file, `unreal-env.sh`, which works out where the project and Unreal are. `${BASH_SOURCE[0]}` is the path the script was started by, so through a link it looked for that file next to the link. It wasn't there, and nothing told the script to stop, so it carried on without those folders.

## What fixed it

```diff
@@ open-editor.sh @@
+ set -euo pipefail
+ source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"
```

`realpath` follows a link to the real file, so the settings are found next to it. `set -euo pipefail` makes the script stop at the first thing that goes wrong, and it now comes before the settings are read. The scripts that build, make the project files and add the desktop launcher got the same two lines.
