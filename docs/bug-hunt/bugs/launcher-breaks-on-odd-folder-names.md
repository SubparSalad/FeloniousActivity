The desktop launcher script (`Tools/install-desktop-launcher.sh`) wrote the engine's and the repository's folders into the launcher exactly as they were, so a `%` in a folder name made a launcher that didn't start, and a `$` could too. A data folder setting that isn't a whole path also put the launcher where the desktop never looks. Now the folders are written the way the desktop standard asks, and such a setting is ignored.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: A percent sign in a folder name broke the app launcher
Page: checks-and-scripts

## What was broken

```diff
@@ install-desktop-launcher.sh @@
- apps_dir="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
  …
- Exec=env "UE_ROOT=$UE_ROOT" bash "$REPO_ROOT/Tools/open-editor.sh"
```

The script writes a small file that puts the project in the desktop's app menu, and its `Exec` line is the command a click runs. The desktop reads that line by rules of its own: a `%` there starts a code, so part of the folder's name went missing, and signs such as `$` can have a meaning too. `XDG_DATA_HOME` says where the file goes. It was used whenever it held anything, even a bare folder name like `share`, and the file then landed inside whatever folder the script was started from.

## What fixed it

```diff
@@ install-desktop-launcher.sh @@
+ data_home="${XDG_DATA_HOME:-}"
+ if [[ "$data_home" != /* ]]; then
  …
+   data_home="$HOME/.local/share"
+ fi
```

A whole path starts with `/`. `!= /*` asks whether the setting does not start with one, which is also true when it is empty, and then the usual folder in your home is used.

```diff
@@ install-desktop-launcher.sh @@
+ for_exec() {
+   local text="$1"
  …
+   text="${text//\$/\\\\\$}"
+   text="${text//%/%%}"
+   printf '"%s"' "$text"
+ }
  …
+ Exec=env $(for_exec "UE_ROOT=$UE_ROOT") bash $(for_exec "$REPO_ROOT/Tools/open-editor.sh")
```

Both folder names now pass through `for_exec`, a new function (a named set of steps). `${text//%/%%}` swaps every `%` for `%%`, which is how a launcher is told that an ordinary percent sign is meant. The other lines put backslashes in front of the other signs that have a special meaning.
