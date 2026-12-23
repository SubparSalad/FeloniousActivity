<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Checks and scripts

The scripts that test, check and package the project.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**21 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A build for others could come from code that was never pushed](#a-build-for-others-could-come-from-code-that-was-never-pushed)
- [A patch note line with no empty line above it went missing](#a-patch-note-line-with-no-empty-line-above-it-went-missing)
- [A percent sign in a folder name broke the app launcher](#a-percent-sign-in-a-folder-name-broke-the-app-launcher)
- [A skipped tool test was counted as passed](#a-skipped-tool-test-was-counted-as-passed)
- [A spreadsheet cut cells in two and the check blamed a comma](#a-spreadsheet-cut-cells-in-two-and-the-check-blamed-a-comma)
- [Gathering a release could empty or double the changelog](#gathering-a-release-could-empty-or-double-the-changelog)
- [Killing the tool tests left their helper programs running](#killing-the-tool-tests-left-their-helper-programs-running)
- [One stray comma could cut the list of made art short](#one-stray-comma-could-cut-the-list-of-made-art-short)
- [Scripts ended in an error dump instead of saying what was wrong](#scripts-ended-in-an-error-dump-instead-of-saying-what-was-wrong)
- [Swapped plant stages or grades would have passed every check](#swapped-plant-stages-or-grades-would-have-passed-every-check)
- [The changelog check vouched for what it never compared](#the-changelog-check-vouched-for-what-it-never-compared)
- [The repository check passed without checking anything](#the-repository-check-passed-without-checking-anything)
- [The save tests in the editor never read the journal](#the-save-tests-in-the-editor-never-read-the-journal)
- [Unreal scripts started through a link lost their settings](#unreal-scripts-started-through-a-link-lost-their-settings)
- [A mistyped option was read as letters to look up](#a-mistyped-option-was-read-as-letters-to-look-up)
- [Advice about a made-up plant problem passed the dialogue check](#advice-about-a-made-up-plant-problem-passed-the-dialogue-check)
- [The after-arrest tests would not build with Clang](#the-after-arrest-tests-would-not-build-with-clang)
- [The data check passed tables the game would refuse](#the-data-check-passed-tables-the-game-would-refuse)
- [The repository check let secrets and binary files slip through](#the-repository-check-let-secrets-and-binary-files-slip-through)
- [The story check would have rejected two finished letters](#the-story-check-would-have-rejected-two-finished-letters)
- [Unreal tests could pass on old code or half a run](#unreal-tests-could-pass-on-old-code-or-half-a-run)

## A build for others could come from code that was never pushed

A shipping build could be packaged from a commit that was never pushed to GitHub, so nobody else could get the code the build was made from. Now `Tools/package-game.sh --shipping` stops and says to push first. Test builds can still be made from a commit that isn't pushed.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ package-game.sh @@
  python3 "$REPO_ROOT/Tools/versions.py" --release || exit 1
! if [[ -n "$CHANGES" ]]; then
    stop "These changes aren't committed yet. Commit and push them first, then package again:"$'\n'"$CHANGES"
  fi
  NAME="$VERSION"
```

A shipping build is one you hand to somebody else, so this part makes sure the code is safely saved first. `CHANGES` lists what isn't committed yet, and `-n` means "isn't empty". The message says to commit and push, but only the commit was checked. A commit that had never left your PC went straight through.

**What fixed it**

```diff
@@ package-game.sh @@
+ if [[ -n "$(git -C "$REPO_ROOT" rev-list -1 HEAD --not --remotes)" ]]; then
+   stop "The last commit isn't on GitHub yet. Push it first (in VS Code: Sync Changes), then package again."
+ fi
```

This asks Git whether GitHub has the commit you're on (`HEAD`), going by what Git remembers from the last push or pull. If it doesn't, `stop` shows the message and ends the script before anything is built.

## A patch note line with no empty line above it went missing

A change note whose `Players:` or `Coming:` line had no empty line above it passed the check, and the line then never reached the patch notes, or came out glued to the line above it. One note on main had this: its line about texts that aren't in the game yet would have gone out among the things players can see today. Now the check names the file and says the line needs an empty line above it.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ changes.py @@
- paragraphs = [" ".join(part.split()) for part in re.split(r"\n\s*\n", text.strip())]
  self.entry, rest = paragraphs[0], paragraphs[1:]
```

A change note is a short text file: what changed, then an empty line, then a line for the patch notes. `re.split` cuts the file apart at empty lines, and `" ".join(part.split())` runs each piece together into one long line. With no empty line there is no cut, so the `Players:` line became the end of the paragraph above it. The script only looks for that word at the start of a piece. So a `Coming:` line right under a `Players:` line was read as part of that line.

**What fixed it**

```diff
@@ changes.py @@
+ GLUED = re.compile(r"\s*(Players|Coming):")
  …
+ parts = re.split(r"\n\s*\n", text.strip())
+ for part in parts:
+     for line in part.splitlines()[1:]:
+         glued = GLUED.match(line)
+         if glued:
+             self.problems.append(f"the line that starts with {glued[1]}: needs an empty line above it. …
```

Now the check also looks inside each piece. `part.splitlines()[1:]` is every line of the piece except its first. If one of those begins with `Players:` or `Coming:`, there is text right above it, and the check adds that to its list of problems.

## A percent sign in a folder name broke the app launcher

The desktop launcher script (`Tools/install-desktop-launcher.sh`) wrote the engine's and the repository's folders into the launcher exactly as they were, so a `%` in a folder name made a launcher that didn't start, and a `$` could too. A data folder setting that isn't a whole path also put the launcher where the desktop never looks. Now the folders are written the way the desktop standard asks, and such a setting is ignored.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ install-desktop-launcher.sh @@
- apps_dir="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
  …
- Exec=env "UE_ROOT=$UE_ROOT" bash "$REPO_ROOT/Tools/open-editor.sh"
```

The script writes a small file that puts the project in the desktop's app menu, and its `Exec` line is the command a click runs. The desktop reads that line by rules of its own: a `%` there starts a code, so part of the folder's name went missing, and signs such as `$` can have a meaning too. `XDG_DATA_HOME` says where the file goes. It was used whenever it held anything, even a bare folder name like `share`, and the file then landed inside whatever folder the script was started from.

**What fixed it**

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

## A skipped tool test was counted as passed

A tool test that was skipped was counted as passed. The font test is skipped when the font files haven't been downloaded, which is how GitHub runs the tool tests, so it could never fail there. Now, when nothing fails, the summary says how many tests were skipped, names each one with its reason, and says they checked nothing.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ test-tools.py @@
-     return result.testsRun, wrong
  …
!     print(f"  ✓ All {ran} tests of the scripts in Tools passed in {seconds} seconds.")
```

`test-tools.py` runs the tests of the project's scripts and adds up the results. A test can skip itself, for example when a file it needs isn't there, and `testsRun` still counts it. The script never asked which tests had skipped, so they all ended up under "All passed".

**What fixed it**

```diff
@@ test-tools.py @@
+     return result.testsRun, wrong, [f"{case.id()}: {reason}" for case, reason in result.skipped]
  …
+     if skipped:
+         passed = ran - len(skipped)
  …
+         for skip in skipped:
+             print(f"      - {skip}")
```

Each test now also hands back what it skipped, with the reason. If anything was skipped and nothing failed, the summary counts it apart from the passes, says it checked nothing, and lists each one.

## A spreadsheet cut cells in two and the check blamed a comma

A table opened in LibreOffice Calc with **Semicolon** ticked came back with cells cut in two at their semicolons, and the data check said to delete a comma in the first line, which fixes nothing. Nine tables could be hit. Now the check says a spreadsheet cut the cells, names the first row it happened in and says how to bring the table back, and the guide on changing numbers spells out the clicks for opening and saving a table.

*Fixed 23 December 2026.* [Pull request 228](https://github.com/SubparSalad/FeloniousActivity/pull/228), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/61ad02c9a3b0).

**What was broken**

```diff
@@ check-data.py @@
  for index, cell in enumerate(rest):
      …
!     elif not cell.text.strip():
!         wrong(cell, "there is a comma too many between the column names. Delete the comma in front of this.")
```

This part of the data check reads a table's first line, the column names. When a spreadsheet cuts a cell in two, that row gets longer, and the file is saved with empty names on the end of the first line to match. The check saw an empty name and blamed a comma. Following that advice still left the cell in two pieces.

```diff
@@ changing-numbers.md @@
- - **VS Code is the safest place to edit.** … If you use one, pick **Keep Current Format** when it asks, …
```

The guide said what to pick when saving. It said nothing about the window that comes up when the file is opened, which is where the cells get cut.

**What fixed it**

```diff
@@ check-data.py @@
+ named = max((index + 1 for index, cell in enumerate(header) if cell.text.strip()), default=0)
+ if named == len(header) or any(len(line.cells) != len(header) for line in lines):
+     return []
+ return [line.cells[0].text for line in lines if any(cell.text.strip() for cell in line.cells[named:])]
```

The check now looks for what a spreadsheet leaves behind, and `named` is where the last real column name is. If the first line ends in empty names, every line is the same length and some rows have text under those empty names, it hands back the names of those rows. The message then says what happened, and the advice about a comma is left out.

```diff
@@ changing-numbers.md @@
+ 2. … Under **Separator Options**, leave **Detected (,)** picked. … tick **Comma** and untick **Tab** and **Semicolon**. …
```

The guide now goes through the opening window step by step, including what to tick in an older LibreOffice.

## Gathering a release could empty or double the changelog

Gathering the change notes for a release (`Tools/changes.py --gather`) wrote its three pages one after the other. Stopped halfway, it left the changelog with a version the patch notes didn't have, a second run wrote that version into the changelog twice, and a version name with a letter that can't be saved emptied the changelog. Now it builds all three pages before it writes any, each page replaces the old one in one step, and it refuses a version the changelog already has or a name that would break the list of patch notes.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ changes.py @@
  def write(name, text):
-     (ROOT / name).write_text(text, encoding="utf-8")
  …
- write(CHANGELOG, text[:place] + changelog_section(title, changes) + text[place:])
- write(notes, draft_notes(f"Felonious Activity {build}: {name}" …
  …
- write(INDEX, TABLE_TOP.sub(lambda top: top[0] + row, read(INDEX), count=1))
```

Gathering turns the small notes about each change into three pages: the changelog, a page of patch notes and the list of those pages. The old code wrote them one at a time, the changelog first, so a stop in between left some pages new and some old. Nothing asked whether the changelog already had that version, so a second run added it again. `write_text` empties a file before it writes into it, so a name that could not be saved left the changelog blank.

**What fixed it**

```diff
@@ changes.py @@
+ if f"\n## {title}\n" in text:
+     raise SystemExit(f"  ✗ {CHANGELOG} already has \"## {title}\", …
  …
+ pages = {notes: draft_notes(f"Felonious Activity {build}: {name}" …
+          INDEX: TABLE_TOP.sub(…
+          CHANGELOG: text[:place] + changelog_section(title, changes) + text[place:]}
+ for written in pages.values():
+     written.encode("utf-8")
+ for path, written in pages.items():
+     write(path, written)
```

`raise SystemExit` stops the script with a message, here for a version the changelog already has. All three pages are now put together before the first one is written. `encode` turns text into the form a file holds, so a letter that can't be saved stops the run while nothing has changed. The patch notes go first, so after a stop the next run finds them and refuses.

```diff
@@ changes.py @@
+ beside = path.with_name(f".{path.name}.writing~")
+ try:
+     beside.write_text(text, encoding="utf-8")
+     os.replace(beside, path)
```

`write` now fills a second file beside the page and only then moves it into place with `os.replace`, so no page is left half written. A short name with `|` or square brackets in it is also turned down, because it would break the table of patch notes.

## Killing the tool tests left their helper programs running

Killing the script that runs the tool tests (`python3 Tools/test-tools.py`) left the helper programs it had started running in the background, holding memory. Now each helper stops by itself a moment after the script is gone.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b1f5280c5c92).

**What was broken**

```diff
@@ test-tools.py @@
! def get_ready():
      global mine
      mine = every_test()
  …
!     with concurrent.futures.ProcessPoolExecutor(os.cpu_count(), initializer=get_ready) as pool:
```

To finish sooner, the script starts several helper programs and hands the tests out to them. `get_ready` is what each helper does first. Nothing told a helper what to do if the script that started it was killed, so it went on waiting for work that would never come.

**What fixed it**

```diff
@@ test-tools.py @@
+ def stop_with_the_runner():
  …
+     multiprocessing.parent_process().join()
+     os._exit(1)
  …
+     threading.Thread(target=stop_with_the_runner, daemon=True).start()
```

Each helper now keeps a second line of work going, a thread. `parent_process()` is the script that asked for the helper, and `join` waits until it has ended. Then `os._exit` ends the helper on the spot. The first try ended a helper if its parent, the program that created it, was not the script. Since Python 3.14 another program creates the helpers for the script, so each one quit at once and the test run failed.

## One stray comma could cut the list of made art short

One broken line in the list of made art (`SourceArt/asset-log.csv`), such as a note with a comma and no quotes round it, made the icon script crash and cut the list short, and made the motion, gray box and sound scripts quietly drop the end of that note. Stopping any of them while it wrote could also leave the list empty or cut short. Now each script reads the whole list before it makes anything, names a broken line and writes nothing, and swaps in the new list in one step.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ make-icons.py @@
- with LOG.open("w", newline="", encoding="utf-8") as f:
-     writer = csv.DictWriter(f, fieldnames=LOG_FIELDS, lineterminator="\n")
-     writer.writeheader()
-     writer.writerows(sorted(existing + rows, key=lambda r: r["File"]))
```

The list is a CSV file: one row per line, with commas between the cells. `open` with `"w"` means "open for writing", and it empties the file at that very moment, before any row is written back. A comma typed into a note with no quotes round it makes one cell too many, and `writerows` stopped with an error when it reached that row. Only the rows written before it were left.

```diff
@@ soundkit.py @@
- for row in merged:
-     writer.writerow({k: row.get(k, "") for k in LOG_FIELDS})
```

The sound script copied each row back one named column at a time. The words after a stray comma belonged to no column, so they were dropped without a word. The motion and gray box scripts did the same.

**What fixed it**

```diff
@@ assetlog.py @@
+ if len(cells) != len(FIELDS):
+     hint = "A comma inside a cell needs double quotes round the whole cell. " …
+     sys.exit(f"  ✗ {name}:{reader.line_num}  this row has {len(cells)} cells, …
+              "Nothing was written.")
```

All these scripts now read the list through one new file, `assetlog.py`. `len` counts things and `!=` means "is not the same as". For a row with too many or too few cells, `sys.exit` now stops the script with a message that gives the line's number.

```diff
@@ assetlog.py @@
+ beside = log.with_name(f".{log.name}.writing~")
+ try:
+     beside.write_text(text, encoding="utf-8", newline="")
+     os.replace(beside, log)
```

The new list is first written to a second file next to the old one. `os.replace` then moves it into place in one step, so a script stopped at any moment leaves either the old list or the new one.

```diff
@@ make-icons.py @@
+ others = [row for row in assetlog.read_rows() if …     # stops here if the log can't be read
```

Each script also reads the list before it makes any art, so a bad row stops it with nothing half done. Here `others` holds the rows that aren't this script's own, ready to go into the new list.

## Scripts ended in an error dump instead of saying what was wrong

Several scripts ended in a Python error, or in "unbound variable", where a plain sentence was needed: the balance sweep's `--try` with a word in place of a number, the status page, the versions check and the docs check in a copy Git can't read, the status page and the docs check when a page was saved as UTF-16, the Unreal and browser build scripts when no home folder is set, and the cast sheets build when the folder for its pages was missing. Now each says what is wrong and what to do about it, and the cast sheets build makes the folder.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), every line of the change in 3 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/e85b74085169), [2](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d), [3](https://github.com/SubparSalad/FeloniousActivity/commit/cd1d3f5dccac).

**What was broken**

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

**What fixed it**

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

## Swapped plant stages or grades would have passed every check

Some plant stages and harvest grades could be swapped in the code and still pass every check, though a seedling would then have been shown as a grown plant, or a harvest given the wrong grade. Every stage and grade is now compared with the growing model's own list, so a swap stops the build.

*Fixed 23 December 2026.* [Pull request 230](https://github.com/SubparSalad/FeloniousActivity/pull/230), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/baae4f4c167a).

**What was broken**

```diff
@@ PlantDataRows.cpp @@
  static_assert(static_cast<uint8>(EPlantStage::Seed) == …);
! static_assert(static_cast<uint8>(EPlantStage::Flowering) == …);
! static_assert(static_cast<uint8>(EPlantStage::Dead) == …);
  static_assert(static_cast<uint8>(EProductGrade::Shake) == …);
! static_assert(static_cast<uint8>(EProductGrade::Exotic) == …);
```

Unreal has its own list of plant stages and harvest grades, and the growing model has another. The game copies a stage or a grade across as its number in the list, so both lists must be in the same order. `static_assert` is a check made while the program is being built. Only three of the seven stages and two of the five grades had one. Each orange line had checks missing right above it.

**What fixed it**

```diff
@@ PlantDataRows.cpp @@
+ static_assert(static_cast<uint8>(EPlantStage::Seedling) == …);
+ static_assert(static_cast<uint8>(EPlantStage::Vegetative) == …);
  …
+ static_assert(static_cast<uint8>(EPlantStage::Ripe) == …);
+ static_assert(static_cast<uint8>(EPlantStage::Overripe) == …);
+ static_assert(static_cast<uint8>(EProductGrade::Mids) == …);
+ static_assert(static_cast<uint8>(EProductGrade::Good) == …);
+ static_assert(static_cast<uint8>(EProductGrade::Loud) == …);
```

Now every stage and grade has its own line, which says its number is the same in both lists. `static_cast<uint8>` is what turns a name from a list into that number. If somebody swaps two, the program won't build, and the error names the two lists that have to match.

## The changelog check vouched for what it never compared

In a copy of the repository that can't see GitHub's `main`, the changes check couldn't tell whether a line had been typed into `CHANGELOG.md` by hand, yet it passed and said that nothing had been added. Now it says that this part wasn't checked, and why.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ changes.py @@
  before = on_main()
  if before is not None:
      problems += written_by_hand(before, text)
  …
  if options.check:
!     print(f"  ✓ … and nothing was added to {CHANGELOG} by hand.")
```

Nobody should type new lines into the changelog, so the check compares it with the copy on `main`. `on_main` looks that copy up. When Git can't, `on_main` hands back `None`, which means "no answer". The `if` then skipped the comparison, but the last line was printed either way, and it claimed something nobody had looked at.

**What fixed it**

```diff
@@ changes.py @@
+ compared = before is not None
+ if compared:
+     problems += written_by_hand(before, text)
  …
+ if compared:
+     print(f"  ✓ … and nothing was added to {CHANGELOG} by hand.")
+ else:
+     print(f"  ✓ … This copy couldn't compare {CHANGELOG} with origin/main …
+           "… so whether a line was added to it by hand was not checked.")
```

`compared` keeps a note of whether the comparison could happen, `True` or `False`. The old message is now only printed when it did. `else` covers the other case: the check still passes, but says plainly that this part was not looked at.

## The repository check passed without checking anything

Started from a folder outside any repository, or in a copy without its `.git` folder, the repository check (`Tools/check-repo.sh`) said "No commits yet, nothing to check" and passed without checking anything. That happened with version 5.2 or older of bash, the program that runs the script. Now it checks the repository it sits in, whichever folder it's started from, and when Git can't read that repository it says nothing was checked and fails.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ check-repo.sh @@
- cd "$(git rev-parse --show-toplevel)"

! if ! git rev-parse --verify --quiet HEAD >/dev/null; then
!   echo "No commits yet, nothing to check."
!   exit 0
  fi
```

The first line asks Git for the repository's main folder and `cd` goes there, but Git looks from the folder you are standing in, not from where the script is. In a folder outside any repository, Git had no answer, and `cd` was handed an empty name. Bash 5.2 and older let that pass without moving, so the script went on (bash 5.3 stops here with an error). The next lines ask for the newest commit, and there was none to find there either. So the script took it for a brand new repository, said "nothing to check" and ended with `exit 0`, which is how a script says "all good".

**What fixed it**

```diff
@@ check-repo.sh @@
+ if ! REPO_ROOT="$(git -C "$(dirname "${BASH_SOURCE[0]}")" rev-parse --show-toplevel)"; then
+   echo "Git can't read the repository this script is in (its message is above), so nothing was checked." >&2
+   exit 1
+ fi
+ cd "$REPO_ROOT"
```

`BASH_SOURCE` is the script's own place on the disk, so Git now looks from there, whichever folder you are in. If Git still can't read the repository, the script says nothing was checked and ends with `exit 1`, which means "failed".

## The save tests in the editor never read the journal

The save tests that run in the editor never read the journal, the file that holds what changed since the last tidy-up: they still passed when it was never written. A new test reads a save back from the journal alone, as after a crash.

*Fixed 23 December 2026.* [Pull request 230](https://github.com/SubparSalad/FeloniousActivity/pull/230), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/baae4f4c167a).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
  void USaveGameSubsystem::Deinitialize()
  {
      …
      if (Store && Store->CanWrite())
      {
!         Store->Compact();
      }
```

`Deinitialize` runs when the game closes, and `Compact` is the tidy-up: it writes the whole save into the main file and empties the journal. That is right for the game. The trouble was in the tests, which always closed their pretend game properly before opening the next one. Every save they read back had been freshly tidied, so they never needed the journal.

**What fixed it**

```diff
@@ SaveHardCasesTest.cpp @@
+ SimTests::FRoom Crashed;
  …
+ SimTests::FRoom::LookAfter(*Crashed.Pot, 50);
+ const FPlantLook Left = Crashed.Pot->GetLook();
  …
+ SimTests::FRoom NextLaunch;
  …
+ TestTrue(TEXT("The plant comes back from the journal alone"), SamePlant(NextLaunch.Pot->GetLook(), Left));
```

A `FRoom` is the tests' little pretend game, with a pot and a tray in it. The new test looks after the plant in `Crashed` for 50 in-game hours and notes how it looks. Then it leaves that room open and opens `NextLaunch` on the same save, the way a game starts after a crash or a power cut. The plant can only come back from the journal.

## Unreal scripts started through a link lost their settings

Started through a link (a shortcut made with `ln -s`, for example in `~/bin`), the scripts that open, build and set up the Unreal project couldn't find their own settings, printed an error and carried on anyway. Now they follow the link to their real folder, and stop at once if the settings can't be read.

*Fixed 23 December 2026.* [Pull request 244](https://github.com/SubparSalad/FeloniousActivity/pull/244), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d74f8472595d).

**What was broken**

```diff
@@ open-editor.sh @@
- source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"

  export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-x11}"
```

`source` reads in a second file, `unreal-env.sh`, which works out where the project and Unreal are. `${BASH_SOURCE[0]}` is the path the script was started by, so through a link it looked for that file next to the link. It wasn't there, and nothing told the script to stop, so it carried on without those folders.

**What fixed it**

```diff
@@ open-editor.sh @@
+ set -euo pipefail
+ source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"
```

`realpath` follows a link to the real file, so the settings are found next to it. `set -euo pipefail` makes the script stop at the first thing that goes wrong, and it now comes before the settings are read. The scripts that build, make the project files and add the desktop launcher got the same two lines.

## A mistyped option was read as letters to look up

The font list script took a mistyped option, such as `--chek`, for letters to look up, and answered that every font has them all. In a copy without its list of letters, it stopped with a Python error instead. Now it turns down an option it doesn't know and shows how to use it.

*Fixed 22 December 2026.* [Pull request 172](https://github.com/SubparSalad/FeloniousActivity/pull/172), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7719df3b0317).

**What was broken**

```diff
@@ fontkit.py @@
- if len(sys.argv) > 1:
      for name, letters in load()[0].items():
-         missing = "".join(dict.fromkeys(letter for letter in "".join(sys.argv[1:]) …
```

Typed with some letters after its name, the script says which of them each font can't draw. `sys.argv` is the list of what was typed, and `len(sys.argv) > 1` asks whether anything follows the script's name. Whatever did counted as letters, so `--chek` was looked up as two dashes, a c, an h, an e and a k. The fonts have all of those. `load()` reads the list of letters, so where that list was missing, Python stopped there with an error.

**What fixed it**

```diff
@@ fontkit.py @@
+ parser = argparse.ArgumentParser(description="Know which letters the game's fonts can draw.")
+ parser.add_argument("letters", nargs="*", help="say which of these letters …
+ options = parser.parse_args()
+ if options.letters:
```

`argparse` is Python's own reader for what was typed. It is told that the script takes letters, any number of them (`nargs="*"`). A word that starts with two dashes now counts as an option instead. The only one this script knows is `--help`, so for any other it stops and says what it didn't understand.

## Advice about a made-up plant problem passed the dialogue check

A line of dialogue about a plant problem that doesn't exist never plays, and the dialogue check should catch it. It only did when the line was the player's first thought on seeing the problem, so advice or a day's summary about a made-up problem passed. Now it holds those lines against the table of plant problems too.

*Fixed 22 December 2026.* [Pull request 130](https://github.com/SubparSalad/FeloniousActivity/pull/130), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7d396f5943c6).

**What was broken**

```diff
@@ story.py @@
- prefix = "Trouble_"
  …
- if in_table:
-     for row in barks:
-         if row["Situation"].startswith(prefix) and … not in tables[GROW_PROBLEMS].rows:
              problem(row["_where"], f"{row['Situation']} names no row of DT_GrowProblems, so it never plays")
```

Each line of dialogue says which situation it is for, such as `Advice_BudRot`, which is advice about bud rot. This part looked for lines about problems that aren't in the table, but `startswith` only picked out names that begin with `Trouble_`. Advice begins with `Advice_` and a day's summary with `Summary_Trouble_`, so nobody asked about either, and a line about a made-up problem slipped through.

**What fixed it**

```diff
@@ story.py @@
+ problems = tables[GROW_PROBLEMS].rows
  …
  for row in barks:
+     for speaker, start, channel, _ in PROBLEM_LINES:
          if start == "Journal_":
              continue  # the grow journal has pages about other things too
+         if … row["Situation"].startswith(start) and … not in problems:
              problem(row["_where"], f"{row['Situation']} names no row of DT_GrowProblems, so it never plays")
```

Now the check looks for all three kinds of problem line: first thought, advice and summary. The list `PROBLEM_LINES` says how each kind begins, so `startswith(start)` now tries `Advice_` and `Summary_Trouble_` as well as `Trouble_`. `not in problems` asks whether the rest of the name, such as `BudRot`, is missing from the table. The journal is skipped, because it has pages about other things too. The table also joined the list of tables whose mistakes this check reports.

## The after-arrest tests would not build with Clang

With Clang, one of the two compilers GitHub uses to turn the code into a program, the rules test script stopped before it ran a single test. A counter in the after-arrest tests was added to and never read, and Clang refused that. Now the counter is gone and the tests build with both.

*Fixed 22 December 2026.* [Pull request 170](https://github.com/SubparSalad/FeloniousActivity/pull/170), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/37676c32be27).

**What was broken**

```diff
@@ CustodyModelTests.cpp @@
  int Convictions = 0;
- int Strikes = 0;
  FMinute Last = 0;
  for (const FEvent& Event : Run.Events)
  {
  …
-   Strikes += Event.Type == EEventType::Strike ? 1 : 0;
  }
```

This test plays 5,000 random players through being arrested and checks that each one comes out the other end properly. `int Strikes = 0;` starts a counter, a whole number, and `+=` adds to it. Nothing ever looked at the total. The tests are built with `-Werror`, which turns every warning into a failure, and Clang warns about a counter that is never read. GCC, the other compiler, let it through.

**What fixed it**

```diff
@@ CustodyModelTests.cpp @@
  int Convictions = 0;
  FMinute Last = 0;
  for (const FEvent& Event : Run.Events)
```

Both counter lines are gone. The test checks exactly what it checked before, and now both compilers can build it.

## The data check passed tables the game would refuse

The data check, which looks through the game's tables for mistakes, passed about 20 kinds of them, such as an emptied table, a missing rules row or an invisible letter in a name. It even passed with the whole `Data` folder gone. Now it catches them and says what to put right.

*Fixed 22 December 2026.* [Pull request 155](https://github.com/SubparSalad/FeloniousActivity/pull/155), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b419e1122de9).

**What was broken**

```diff
@@ check-data.py @@
  if not DATA.is_dir():
-     print("No Data/ folder, nothing to check.")
-     return 0
```

A script ends by handing back a number. 0 means "all good" and anything else means "something is wrong". With the whole `Data` folder gone, the check said there was nothing to check and handed back 0, the number for "all good".

```diff
@@ check-data.py @@
- NUMBER = re.compile(r"^-?\d+(\.\d+)?$")
- WHOLE = re.compile(r"^-?\d+$")
```

These are patterns that say what a number looks like. `\d` stands for "a digit", and Python counts the digits of other alphabets too. The game only reads 0 to 9, so a number made of other digits passed the check and could not be read by the game.

```diff
@@ check-data.py @@
      table.rows[name] = dict(zip(header, (cell.text for cell in line.cells)))
      table.places[name] = {**dict(zip(header, line.cells)), "": start}
! return table
```

This is the end of the code that reads one table, row by row. A table with its column names and no rows gave it nothing to do, and the empty table was handed back as if all was fine.

**What fixed it**

```diff
@@ check-data.py @@
  if not DATA.is_dir():
+     print(f"  ✗ The Data folder is missing, with every table in it. {BRING_BACK}")
+     return 1
```

A missing folder is now a failure, because `return 1` means "something is wrong".

```diff
@@ check-data.py @@
+ NUMBER = re.compile(r"^-?\d+(\.\d+)?$", re.ASCII)     # Unreal reads 0 to 9 …
+ WHOLE = re.compile(r"^-?\d+$", re.ASCII)
```

`re.ASCII` narrows `\d` down to the plain 0 to 9.

```diff
@@ check-data.py @@
+ if not lines[1:]:
+     table.unread = True     # everything that points at it would seem wrong too
+     wrong(top, f"has its column names and no rows, so the game would find nothing in it. …
```

`lines[1:]` is every line after the first, which holds the column names. With none left, the check now says so. The same change adds checks for missing rows that the game looks up by name, for invisible or garbled letters, and for numbers that don't agree with each other, such as a crew that could end up more than 100 percent careful.

## The repository check let secrets and binary files slip through

The repository check, run before pushing to this public repository, let through small pictures and other non-text files of a type Git LFS wasn't told about, password and key files whose names it didn't know, and a secret file that a later commit had removed but a push would still send. Now it reports all three.

*Fixed 22 December 2026.* [Pull request 150](https://github.com/SubparSalad/FeloniousActivity/pull/150), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/84524255159b).

**What was broken**

```diff
@@ check-repo.sh @@
! elif [[ … "$size" -gt "$max_bytes" ]]; then
  …
- if [[ "$base" == ".env" || "$base" == .env.* || "$base" == *.pem || "$base" == *.key ]]; then
  …
! done < <(git ls-tree -r -z -l HEAD)
```

Files that aren't text belong in Git LFS, a store beside the history, but only types listed in `.gitattributes` go there. A file of a new type that was under 10 MB raised no question at all. The test for secrets knew four kinds of name. And the last line shows that only the newest commit (`HEAD`) was looked at, so a key removed in a later commit was not seen, although a push sends the older commit too.

**What fixed it**

```diff
@@ check-repo.sh @@
+ while IFS=$'\t' read -r -d '' added _removed path; do
+   if [[ "$added" == "-" ]]; then
+     binary["$path"]=1
+   fi
+ done < <(git diff-tree -r -z --numstat --no-renames "$(git hash-object -t tree /dev/null)" HEAD)
  …
+ elif [[ -z "${in_lfs[$path]:-}" && -n "${binary[$path]:-}" ]]; then
```

Git is asked to count the lines of each file. For one it can't read as text it answers `-`, and the file's name is written down in `binary`. Such a file outside Git LFS is now reported, with what to do about it.

```diff
@@ check-repo.sh @@
+ while IFS= read -r -d '' path; do
+   if is_secret "$path" && [[ -z "${reported_secrets[$path]:-}" ]]; then
  …
+ done < <(git log -z --format= --name-only --no-renames --diff-filter=d HEAD --not --remotes)
```

`is_secret` holds a much longer list of names. This second pass runs it over every commit GitHub doesn't have yet (`HEAD --not --remotes`), so a removed key is found before it leaves your computer. The same change also made a missing `Data` folder, or a computer without Python, fail the check. Before, it passed with either one.

## The story check would have rejected two finished letters

When Mom's and Plumber's phone calls moved to stage 3, the story checking script would have claimed that the letters written for those two could never play, and failed. Now their letters still count.

*Fixed 22 December 2026.* [Pull request 171](https://github.com/SubparSalad/FeloniousActivity/pull/171), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/926ff8eb4633).

**What was broken**

```diff
@@ caught_story.py @@
  def there(row: dict[str, str]) -> bool:
      return row["Release"] == STAGE
  …
  for who, row in rows_of(CALLS).items():
-     if there(row):
          …
          needed.append((speaker, "MailFrom", "Note", …))
```

This script checks the story told after an arrest. It lists every line the game can ask for on its own, outside a scene, and complains about any written one that isn't listed. `needed.append` adds a caller's letter to that list. `there(row)` asks whether a row's stage is the same as (`==`) stage 2, the one being built. So when a phone call moved to stage 3, its letter would drop off the list and look like a line with no way to play.

**What fixed it**

```diff
@@ caught_story.py @@
+ WRITTEN_TO = "Stage3"       # and the last stage anything is written for: Mom and Plumber
  …
+     if row["WhatTheySay"] and order(row["Release"]) <= order(WRITTEN_TO):
```

`order` turns a stage's name into its place in line, so `<=` can ask whether a call arrives no later than stage 3. `row["WhatTheySay"]` is what's said on the call. Python treats empty text as "no", and `and` needs both sides to be "yes". So every call with words, up to stage 3, now asks for its letter.

## Unreal tests could pass on old code or half a run

The command that runs the tests inside Unreal could say all was well when it had tested an old build, or when a test never ran. And pressing **Play** by hand in a test level could write into your own saved run. Now the command stops if the code changed since the last build and checks that every test ran, and in the editor a level with `L_Test_` in its name never saves. All of this was caught before the new tests were merged.

*Fixed 22 December 2026.* [Pull request 113](https://github.com/SubparSalad/FeloniousActivity/pull/113), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/106aefc36348).

**What was broken**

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

**What fixed it**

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

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
