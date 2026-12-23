The command that runs the tests inside Unreal could say all was well when it had tested an old build, or when a test never ran. And pressing **Play** by hand in a test level could write into your own saved run. Now the command stops if the code changed since the last build and checks that every test ran, and in the editor a level with `L_Test_` in its name never saves. All of this was caught before the new tests were merged.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/113
Commit: 106aefc36348
Title: Unreal tests could pass on old code or half a run
Page: checks-and-scripts

## What was broken

```diff
@@ test-unreal.sh @@
! # The last run's results go first, so an old pass can't be taken for a new one.
  RESULTS="$REPO_ROOT/Saved/TestResults"
```

This script runs the tests, and it was careful to clear away old results. It never asked whether the game had been built since the code last changed. Unreal tests whatever was built last, so a change that broke something could still pass.

```diff
@@ unreal-test-results.py @@
-     for test in sorted(tests, …):
  …
-         if state == "Success":
  …
-         if state == "Skipped":
-             skipped += 1
```

This script turns Unreal's results into a verdict. It only went through `tests`, Unreal's own list, so a test missing from it went unnoticed. A skipped test didn't count against the run, and a success was believed even if the test had logged an error.

```diff
@@ SaveGameSubsystem.cpp @@
- // Unreal sets this while it runs an automated test, a test level's Play included.
! const FString Name = GIsAutomationTesting ? TEXT("FeloniousTests") : TEXT("Felonious");
```

Tests get a save folder of their own, and this line picks it only while Unreal says it is testing. The note above it shows the wrong assumption. Pressing **Play** by hand in a test level doesn't count as testing, so it used your own save.

## What fixed it

```diff
@@ test-unreal.sh @@
+   changed="$(find "${code[@]}" -type f \( -name '*.cpp' … \
+     -not -path '*/Intermediate/*' -not -path '*/FeloniousSim/Tests/*' -newer "$BUILT" -print -quit)"
  …
+ if [[ ! -f "$BUILT" || -n "$changed" ]]; then
  …
+   echo "Close the editor and run this first: bash Tools/build-editor.sh" >&2
+   exit 1
```

The build script now leaves a file behind as a note of when it last built, and `$BUILT` is that file. `find` looks for a code file that is `-newer` than it, meaning changed since. If there is one, or the note is missing, the tests don't start and you're told to build.

```diff
@@ unreal-test-results.py @@
+         if state == "Success" and not errors:
  …
+     for name in sorted(written_tests(options.name)):
+         if not any(each == name or each.startswith(name + ".") for each in ran):
+             bad += 1
```

`written_tests` reads the C++ and lists the tests written there that you asked for, and each one has to show up in Unreal's results. A skipped test now counts as not passed, and so does a success with an error in it.

```diff
@@ SaveGameSubsystem.cpp @@
+ if (World->GetMapName().Contains(TEXT("L_Test_")))
+ {
+     return false;
+ }
```

In the editor, the game now looks at the level's name. `false` here means "this level has no save", so a test level never reads or writes one, however you start it.
