<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Checks and scripts

The scripts that test, check and package the project.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**45 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [Links on the bug hunt pages went nowhere](#links-on-the-bug-hunt-pages-went-nowhere)
- [A made-up plant problem passed the dialogue check on the wrong channel](#a-made-up-plant-problem-passed-the-dialogue-check-on-the-wrong-channel)
- [A speed test passed with the customers missing from the save](#a-speed-test-passed-with-the-customers-missing-from-the-save)
- [An emptied planning table passed every check](#an-emptied-planning-table-passed-every-check)
- [Nothing tested that the size check weighs a picture GitHub never downloaded](#nothing-tested-that-the-size-check-weighs-a-picture-github-never-downloaded)
- [Packaging without a home folder didn't say what to set](#packaging-without-a-home-folder-didnt-say-what-to-set)
- [The browser check was cut off after passing](#the-browser-check-was-cut-off-after-passing)
- [The check allowed a custody release the game refuses](#the-check-allowed-a-custody-release-the-game-refuses)
- [The packaging and test scripts didn't start through a link](#the-packaging-and-test-scripts-didnt-start-through-a-link)
- [The score saw text sizes that weren't there](#the-score-saw-text-sizes-that-werent-there)
- [The score's robot never dried its harvest](#the-scores-robot-never-dried-its-harvest)
- [The size check refused a page that showed its title before its pictures arrived](#the-size-check-refused-a-page-that-showed-its-title-before-its-pictures-arrived)
- [A bondsman could take more than the whole bail off](#a-bondsman-could-take-more-than-the-whole-bail-off)
- [A build for others could come from code that was never pushed](#a-build-for-others-could-come-from-code-that-was-never-pushed)
- [A damaged table could stop other checks with a Python error](#a-damaged-table-could-stop-other-checks-with-a-python-error)
- [A folder where a table belongs stopped the data check with a Python error](#a-folder-where-a-table-belongs-stopped-the-data-check-with-a-python-error)
- [A patch note line with no empty line above it went missing](#a-patch-note-line-with-no-empty-line-above-it-went-missing)
- [A percent sign in a folder name broke the app launcher](#a-percent-sign-in-a-folder-name-broke-the-app-launcher)
- [A row called none slipped past the data check](#a-row-called-none-slipped-past-the-data-check)
- [A skipped tool test was counted as passed](#a-skipped-tool-test-was-counted-as-passed)
- [A spreadsheet cut cells in two and the check blamed a comma](#a-spreadsheet-cut-cells-in-two-and-the-check-blamed-a-comma)
- [A test took a correct refusal for a bug](#a-test-took-a-correct-refusal-for-a-bug)
- [Bail hours could run backwards and pass the data check](#bail-hours-could-run-backwards-and-pass-the-data-check)
- [Gathering a release could empty or double the changelog](#gathering-a-release-could-empty-or-double-the-changelog)
- [Killing the tool tests left their helper programs running](#killing-the-tool-tests-left-their-helper-programs-running)
- [One stray comma could cut the list of made art short](#one-stray-comma-could-cut-the-list-of-made-art-short)
- [Renaming a row broke a later check without saying which row](#renaming-a-row-broke-a-later-check-without-saying-which-row)
- [Scripts ended in an error dump instead of saying what was wrong](#scripts-ended-in-an-error-dump-instead-of-saying-what-was-wrong)
- [Swapped plant stages or grades would have passed every check](#swapped-plant-stages-or-grades-would-have-passed-every-check)
- [The browser game built without its sounds and hardly said so](#the-browser-game-built-without-its-sounds-and-hardly-said-so)
- [The browser game's check could hang after everything passed](#the-browser-games-check-could-hang-after-everything-passed)
- [The changelog check vouched for what it never compared](#the-changelog-check-vouched-for-what-it-never-compared)
- [The data check and the game disagreed about half a minute](#the-data-check-and-the-game-disagreed-about-half-a-minute)
- [The data check refused reasons that fit on the screen](#the-data-check-refused-reasons-that-fit-on-the-screen)
- [The repository check passed without checking anything](#the-repository-check-passed-without-checking-anything)
- [The save tests in the editor never read the journal](#the-save-tests-in-the-editor-never-read-the-journal)
- [Unreal scripts started through a link lost their settings](#unreal-scripts-started-through-a-link-lost-their-settings)
- [Without Chrome the size check counted main.js twice](#without-chrome-the-size-check-counted-mainjs-twice)
- [A mistyped option was read as letters to look up](#a-mistyped-option-was-read-as-letters-to-look-up)
- [Advice about a made-up plant problem passed the dialogue check](#advice-about-a-made-up-plant-problem-passed-the-dialogue-check)
- [The after-arrest tests would not build with Clang](#the-after-arrest-tests-would-not-build-with-clang)
- [The data check passed tables the game would refuse](#the-data-check-passed-tables-the-game-would-refuse)
- [The repository check let secrets and binary files slip through](#the-repository-check-let-secrets-and-binary-files-slip-through)
- [The story check would have rejected two finished letters](#the-story-check-would-have-rejected-two-finished-letters)
- [Unreal tests could pass on old code or half a run](#unreal-tests-could-pass-on-old-code-or-half-a-run)

## Links on the bug hunt pages went nowhere

Four links on the bug hunt pages went nowhere. A bug's own file can link to a plan or to another bug, and the script copied that link to a page in a different folder without changing it. Now the script works out where the link leads and writes the way there from the new page.

*Fixed 25 December 2026.* [Pull request 488](https://github.com/SubparSalad/FeloniousActivity/pull/488), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a4e14e335e50).

**What was broken**

```diff
@@ Tools/bugs.py @@
- return f"- **{named(self.where)}.** {self.words}{link}"
```

`self.words` is the bug's text, exactly as its file has it. A link such as `../../proposals/save-plan.md` means "go up two folders, then into proposals". That is right from the folder the bug's file is in. The bug hunt page is one folder higher, so from there the same directions end up outside `docs/`, where there is no such page.

**What fixed it**

```diff
@@ Tools/bugs.py @@
+ return f"- **{named(self.where)}.** {moved(self.words, HUNT)}{link}"
+     place = posixpath.normpath(posixpath.join(BUGS, path))
+     return f"]({posixpath.relpath(place, folder)}{hash_}{heading})"
```

`moved` is a new helper. The first new line hands it the text and the folder the page is in (`HUNT` is `docs/bug-hunt`). The second works out the real address: it starts in the folder with the bug files (`BUGS`) and follows the link. The third asks for the way to that address from the page's own folder (`relpath` is short for relative path). Full web addresses and quoted code stay as they are.

## A made-up plant problem passed the dialogue check on the wrong channel

The dialogue check (`Tools/story.py`) passed a line about a plant problem that doesn't exist, such as a made-up `Trouble_` line, when the line was on the wrong channel for its kind, so it never played and nobody was told. A wrong speaker got through the same way. The check now names the line, whoever says it and on whatever channel. Grow journal lines are still left alone, because the journal has pages about other things.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 417](https://github.com/SubparSalad/FeloniousActivity/pull/417), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e0156a35ba82).

**What was broken**

```diff
@@ story.py @@
- if (row["Speaker"], row["Channel"]) == (speaker, channel) and row["Situation"].startswith(start) and row["Situation"][len(start):] not in problems:
```

Every line of dialogue names a speaker, a channel (a thought, a text and so on) and a situation, such as `Trouble_BudRot`. The part after `Trouble_` has to be a plant problem from the table. The check only asked about that when the speaker and the channel were already the expected ones. `and` means every part has to be true, so a `Trouble_Aphids` line sent as a text was never looked at.

**What fixed it**

```diff
@@ story.py @@
+ starts = {start for _, start, _, _ in PROBLEM_LINES} - {"Journal_"}  # a set, so "Advice_" is tried once
  for row in barks:
+     for start in starts:
+         if row["Situation"].startswith(start) and row["Situation"][len(start):] not in problems:
```

Now only the situation decides. `starts` collects the beginnings that always mean a plant problem (`Trouble_`, `Advice_`, `Summary_Trouble_`). The curly brackets make a set, which keeps one copy of each, so a line is named once. Who says it and how no longer matter.

## A speed test passed with the customers missing from the save

The speed test that saves the game and opens it again counted a whole town of customers as read back even when the save had no part for them at all. So if the game had stopped saving its customers, the test would still have passed. Now it also looks for that part of the save, and fails when it isn't there.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 363](https://github.com/SubparSalad/FeloniousActivity/pull/363), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c8bf43b35022).

**What was broken**

```diff
@@ SimSpeed.cpp @@
  … Opened.Find(Section::Regulars, ""), Seller.Setup, Loaded, Notes, Problem);
! return bAll && bRead ? Back + static_cast<int>(Loaded.Regulars.size()) : 0;
```

This reads the town back from the save and then says how much came back: `return` hands that number to the test, and 0 means something was lost. `Loaded.Regulars` is the list of customers, and `.size()` is how many are on it. The list starts out already holding every customer in the game's tables, and a save with no customers in it leaves them as they are. So the count was a whole town either way.

**What fixed it**

```diff
@@ SimSpeed.cpp @@
+ // The customers read back are a whole town even with no section for them, so look for it.
+ bAll = bAll && Opened.Find(Section::Regulars, "") != nullptr;
  return bAll && bRead ? Back + static_cast<int>(Loaded.Regulars.size()) : 0;
```

`Find` looks for one part of the save and gives back `nullptr`, which means "nothing here", when there is none. `bAll` is the test's note that everything so far came back, and `&&` means "and". Now a save with the customers missing turns `bAll` off, and the count is 0.

## An emptied planning table passed every check

Emptying the room's layout table, the suggested-names table or the play-test targets table still ended the repository check with "All clean", although nothing in them was checked. Now the data check names the emptied file.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b8c11a157209).

**What was broken**

```diff
@@ check-data.py @@
  place = row.get("Place", "")
! if place != "Room" and places:
```

The check looks up where each sound plays in the room's layout table. `and places` means "only if the table had any
rows", so an emptied table skipped the lookup instead of failing it. The other two tables were read the same way: a
check that walks through every row has nothing to complain about when there are no rows.

**What fixed it**

```diff
@@ check-data.py @@
+ if not any(cell == value if value else cell for cell in cells):
+     problem(table, f"{lost}. {BRING_BACK}")
```

`cells` is one column of the table, read from top to bottom. `any` answers "is at least one of these what I need?".
For an emptied table the answer is no, and `not` turns that into a reported problem that says which check had nothing
to work with. The lesson: a check that loops over rows also has to ask whether there were any.

## Nothing tested that the size check weighs a picture GitHub never downloaded

It was reported that GitHub's check of the browser game's start counts every picture kept in Git LFS as about 130 bytes. GitHub's checks fetch the repository without its LFS files, so a picture there is a few lines of text that say where the real one is, and the worry was that `Tools/prototype/build/budget.mjs` weighs that text. It doesn't: since 23 December the check reads those lines and weighs the file by the size they state. GitHub's own log of pull request 351 lists `title/room.webp` at 4.5 KB, its real weight, not 0.1. What was wrong is that no test held the check to it. One changed line and it would have weighed the stand-in, with every check still green while the real start grew past its 450 KB.

*Fixed 24 December 2026.* [Pull request 380](https://github.com/SubparSalad/FeloniousActivity/pull/380), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ec96ea95c4e5).

**What was broken**

```diff
@@ budget.mjs @@
  function contentOf(name) {
    if (!contents.has(name)) {
      const data = readFileSync(join(folder, name));
!     const pointer = data.length < 1024 ? data.toString('latin1').match(LFS) : null;
!     contents.set(name, pointer ? randomBytes(Number(pointer[1])) : data);
    }
```

These lines were right, and they are still there. `contentOf` reads a file of the page. If the file is short
and reads like Git LFS's stand-in ("version https://git-lfs…", then `size 4536`), `pointer[1]` is that size, and
the check weighs 4,536 bytes of noise in its place. Noise doesn't zip, so it weighs what the real picture
does. What was missing is around them: no test in `budget.test.mjs` made a page with such a stand-in, so
no test ever ran the half of the last line that deals with one.

**What fixed it**

```diff
@@ budget.test.mjs @@
+ const lfsPointer = (bytes) => `version https://git-lfs.github.com/spec/v1\noid sha256:${'a'.repeat(64)}\nsize ${bytes}\n`;
+   'a file that is only its place in Git LFS, as on GitHub, weighs what the real file does'() {
+     const { code, said } = checked({ 'title.js': 2 * KB, 'title/room.webp': lfsPointer(80 * KB) }, ['title.js', 'title/room.webp']);
+     const over = checked({ 'title/room.webp': lfsPointer(500 * KB) }, ['title/room.webp']);
```

`lfsPointer` writes the same few lines Git LFS leaves in a picture's place. The test makes a page whose
picture is only that stand-in, saying 80 KB, and wants the check to list the picture at 80 KB. Then it makes one
that says 500 KB and wants the start to be over its limit. With the two lines above broken on purpose, the
test fails and says the picture was listed at 0.1 KB.

## Packaging without a home folder didn't say what to set

`Tools/package-game.sh` ended in "HOME: unbound variable" where the home folder setting (HOME) wasn't set, unless BUILDS_DIR was set too, and didn't say which setting it needed. Now it stops before Unreal starts and says to set BUILDS_DIR, and with BUILDS_DIR set it packages. Tried with stand-ins for Unreal and the project.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 412](https://github.com/SubparSalad/FeloniousActivity/pull/412), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5a718b3fdaaf).

**What was broken**

```diff
@@ package-game.sh @@
- BUILDS_DIR="$(realpath -m "${BUILDS_DIR:-$HOME/Dev/Builds}")"
```

`${BUILDS_DIR:-$HOME/Dev/Builds}` means "use BUILDS_DIR, and if it's empty, the Dev/Builds folder in your home folder". HOME is the setting that names your home folder. The script runs with `set -u`, which stops it when it reads a setting that doesn't exist, and the message only names that setting.

**What fixed it**

```diff
@@ package-game.sh @@
+ if [[ -z "${BUILDS_DIR:-}" && -z "${HOME:-}" ]]; then
+   stop "HOME isn't set, so the usual place for builds (~/Dev/Builds) can't be worked out. Set BUILDS_DIR to the folder they go in."
+ fi
  BUILDS_DIR="$(realpath -m "${BUILDS_DIR:-$HOME/Dev/Builds}")"
```

`-z` asks "is this empty?", and `&&` means both have to be true. When there is neither a named builds folder nor a home folder to work one out from, `stop` prints what to set and ends the script.

## The browser check was cut off after passing

GitHub cancelled the check "Browser and PC agree" at its 15-minute limit, even on a run where every check had passed. The run showed as cancelled, so nobody could tell from the list that the change was fine.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/81f865564440).

**What was broken**

```diff
@@ prototype-tests.yml @@
     runs-on: ubuntu-latest
-    timeout-minutes: 15
```

This file tells GitHub how to run one of the automatic checks. `timeout-minutes` is how long GitHub lets it run
before stopping it. The tests had grown until a run took 10 to 15 minutes or more, so on a slower machine a good
change ran out of time and was marked cancelled.

**What fixed it**

```diff
@@ prototype-tests.yml @@
     runs-on: ubuntu-latest
+    timeout-minutes: 25
```

The limit is now 25 minutes. It still stops a run that hangs, and leaves room for a slow machine.

## The check allowed a custody release the game refuses

Putting a custody row off to a later version, with `Later` in its `Release` column, passed the data check, and the game's custody loader then refused the tables. Now the data check reports it, in every custody table the loader reads.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b8c11a157209).

**What was broken**

```diff
@@ check-data.py @@
  "Custody/DT_Lawyers.csv": {
-     "Release": RELEASE,
```

This line says what may be typed in the `Release` column. `RELEASE` is the list most tables use, and it includes
`Later`. The custody loader in the game uses the case file's shorter list, which has no `Later`, so the check said
yes to a word the game says no to.

**What fixed it**

```diff
@@ check-data.py @@
  "Custody/DT_Lawyers.csv": {
+     "Release": ("enum", CASE_RELEASES),
```

`CASE_RELEASES` is the shorter list, and `"enum"` means "only one of these words". The same change is made for each
of the 11 custody tables the loader reads. The other three keep `Later`, because nothing refuses it there. A check in
front of a loader has to allow exactly what the loader allows.

## The packaging and test scripts didn't start through a link

Started through a link (a shortcut made with `ln -s`), `Tools/package-game.sh` and `Tools/test-unreal.sh` stopped at once with "unreal-env.sh: No such file or directory". Now both follow the link to their real folder, as the scripts that open and build the project do. Tried with stand-ins for Unreal.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 412](https://github.com/SubparSalad/FeloniousActivity/pull/412), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5a718b3fdaaf).

**What was broken**

```diff
@@ package-game.sh @@
- source "$(dirname "${BASH_SOURCE[0]}")/unreal-env.sh"
```

`source` reads in a second file, `unreal-env.sh`, which works out where the project and Unreal are. `${BASH_SOURCE[0]}` is the path the script was started by, and `dirname` takes the folder part of it. Through a link that is the link's folder, where `unreal-env.sh` isn't.

**What fixed it**

```diff
@@ package-game.sh @@
+ source "$(dirname "$(realpath "${BASH_SOURCE[0]}")")/unreal-env.sh"
```

`realpath` follows a link to the real file before `dirname` takes its folder, so the settings are found next to the script. `test-unreal.sh` got the same line.

## The score saw text sizes that weren't there

The quality score counted text sizes that the game doesn't have: a small or tilted label measured a few percent bigger or smaller than it is, and was taken for a size of its own. A difference that small is left out now.

*Fixed 24 December 2026.* [Pull request 445](https://github.com/SubparSalad/FeloniousActivity/pull/445), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5334c3b15d1e).

**What was broken**

```diff
@@ looks.mjs @@
! } else if (p.offsetWidth) scale = p.getBoundingClientRect().width / p.offsetWidth || 1;
```

The score finds out how much a label is enlarged by dividing its width on the screen by `offsetWidth`, the width
the browser laid it out at. `offsetWidth` is always a whole number, and a tilted label takes up a wider box than
its letters. A 30 px arrow read as 29 px, and a tilted stamp as 31 px.

**What fixed it**

```diff
@@ looks.mjs @@
+ if (!svg && Math.abs(scale - 1) < 0.08) scale = 1;
```

A change of less than 8 percent is now read as no change. Real enlargements, such as the Text size setting, change
the size itself and are still counted.

## The score's robot never dried its harvest

The quality score's robot plays the browser game to reach screens to measure. Since fresh buds go on the drying line, it never dried its harvest, so it had nothing to sell, was put out on day 8 and stopped with "The robot never got to haggle". The lines that use that tour went unmeasured.

*Fixed 24 December 2026.* [Pull request 434](https://github.com/SubparSalad/FeloniousActivity/pull/434), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9d8a8dea56c0).

**What was broken**

```diff
@@ stages.mjs @@
  if (v.naming?.open) { note('screen', 'naming'); send('name Test Batch'); continue; }
```

This is the robot's list of things to do, one `if` after another. Nothing in it touched the drying line, so
the buds stayed wet in the basket for good.

**What fixed it**

```diff
@@ stages.mjs @@
+ if (v.drying && !only) {
+   for (const { id, stem, place } of v.drying.line.branches) if ((place === 'line' || place === 'lamp') && ['snaps', 'crumbles'].includes(stem)) send(`down ${id}`);
```

Now it takes down each branch whose stem snaps (dry enough), and the lines after this one weigh and clip
each wet branch from the basket onto the rail, spaced apart so they don't touch and go moldy. The dry weed
then reaches the table, where the robot already knew what to do with it.

## The size check refused a page that showed its title before its pictures arrived

The check of the browser game's start could not time a page whose title is up before its pictures have arrived. To see that Chrome really slowed the network down, the check compares what has arrived with what a slow connection can carry in the time the title took. But it added up everything that had arrived by a quiet second after the title, and held that against the time to the title alone. A page that showed its title at once and then fetched 80 KB was refused with "The slow network didn't take hold", and the check failed. The game's own page fetches next to nothing right after its title, so it never hit this. Had a job moved 190 KB of pictures to just after the title, every pull request would have failed for no reason anybody could see.

*Fixed 24 December 2026.* [Pull request 380](https://github.com/SubparSalad/FeloniousActivity/pull/380), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ec96ea95c4e5).

**What was broken**

```diff
@@ budget.mjs @@
!       if (method === 'Network.loadingFinished') received += params.encodedDataLength;
        if (method === 'Runtime.bindingCalled' && params.name === 'titleIsUp') {
          done({ titleAt: Number(params.payload) });
        }
-     const result = { ms: titleAt - started, files, elsewhere, received, wrong };
      if (result.ms < (result.received / DOWN_BYTES_PER_S) * 1000 * 0.9) throw new Error(`The slow network didn't take hold: …`);
```

`received` is a running total: every time a file has fully arrived, its size is added. `ms` is how long the title
took. The last line is the sanity test: if more arrived than a slow connection can carry in `ms`, the slowing
down can't have worked, and the time is thrown away. The trouble is when the two numbers were read. `ms` stops
at the title. `received` kept growing for the quiet second the check waits afterwards, so it also held files
that arrived after the title, which have nothing to do with how long the title took.

**What fixed it**

```diff
@@ budget.mjs @@
+   let byTheTitle = 0; // and how many of them when the title came up
        if (method === 'Runtime.bindingCalled' && params.name === 'titleIsUp') {
+         byTheTitle = received;
          done({ titleAt: Number(params.payload) });
        }
+     const result = { ms: titleAt - started, files, elsewhere, received: byTheTitle, wrong };
```

`byTheTitle` is a second note that copies the running total at the moment the page says its title is up. The
sanity test now compares two numbers taken at the same moment: the bytes that had arrived by the title, and
the time to the title. What arrives afterwards is still counted as part of the start's size, as before. It just
no longer counts against the time. A test builds exactly such a page, a title at once and 80 KB after it, and
fails if the two notes are ever mixed up again.

## A bondsman could take more than the whole bail off

The `BondReady` phone call in `Data/Custody/DT_PhoneCalls.csv` could take more than 100 percent off the bail and pass every repository check, and the game then refused to load the custody tables. The data check now names the row.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/1311a338ea57).

**What was broken**

```diff
@@ Tools/check-data.py @@
! def check_custody(rows_of):
```

This function checks the tables for life after an arrest. The amount on a phone call means different things for
different calls, so its column allowed large numbers. For `BondReady` it is a percentage, and nothing held it to 100.

**What fixed it**

```diff
@@ Tools/check-data.py @@
+ def check_bond_discount(calls):
  …
+         if row.get("Effect") == "BondReady" and (num(row, "EffectAmount") or 0) > 100:
```

`row.get("Effect")` reads what the call does. `and` means both halves must be true: it is the bondsman's call, and the
number is over 100. `or 0` stands in zero when the cell is empty.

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

## A damaged table could stop other checks with a Python error

A damaged table could stop the other repository checks with a Python error: a folder or a looping link where one of the cast, style or play-test tables belongs, a table saved as something other than text, or a single cell hundreds of thousands of letters long. Each now gets a message that names the file.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a048f8d54513).

**What was broken**

```diff
@@ Tools/tablekit.py @@
! with path.open(encoding="utf-8-sig", newline="") as file:
```

Several scripts open a table and read it straight away. That works for a healthy file. For a folder, a link that
leads back to itself or a file that isn't text, Python stops and prints where in the script it was, which says nothing
useful about the table.

**What fixed it**

```diff
@@ Tools/tablekit.py @@
+ def reading(path: Path):
  …
+     except (OSError, UnicodeError, csv.Error, KeyError):
```

`reading` is a wrapper the scripts now put around that opening. `try` and `except` mean "attempt this, and if it fails
in one of these ways, do this instead": here, print one line with the file's name and stop. A cell is also limited to
10,000 letters, far more than any real one.

## A folder where a table belongs stopped the data check with a Python error

If a data table's place was taken by a folder, or by a link that points to itself, the data check ended in a Python error. It now says which file it is, that it is not a table, and how to bring it back.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/1311a338ea57).

**What was broken**

```diff
@@ Tools/check-data.py @@
! if relative not in on_disk:
!     problem(where, f"is missing. {BRING_BACK}")
! elif relative not in TABLES:
```

The data check makes a list of everything under `Data/` that ends in `.csv`, then reads each one. It only asked
whether a name was on the list, and a folder can have that name too. Reading a folder as if it were a file makes
Python stop with its own long error, which doesn't say what to do.

**What fixed it**

```diff
@@ Tools/check-data.py @@
+ elif relative in TABLES and not on_disk[relative].is_file():
+     problem(where, f"is a folder or a broken link, not a table. Delete it, then bring the table back. {BRING_BACK}")
```

`is_file()` asks "is this really a file?". It answers no for a folder, and for a link that leads nowhere or back to
itself. The check then adds one plain message to its list and goes on to the next table.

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

## A row called none slipped past the data check

A row named `none` or `NONE` passed the data check. The game reads row names without minding capitals, so it takes that for no name at all. The data check now refuses it like `None`.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a048f8d54513).

**What was broken**

```diff
@@ Tools/check-data.py @@
- if not ROW_NAME.match(name) or name == "None":
```

`None` is the word the game uses for "nothing here", so no row may be called that. `==` compares letter by letter,
capitals included, so only that one spelling was refused.

**What fixed it**

```diff
@@ Tools/check-data.py @@
+ if not ROW_NAME.match(name) or name.lower() == "none":
```

`lower()` turns every capital into a small letter before comparing, so all spellings of the word are caught.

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

## A test took a correct refusal for a bug

The test that plays thousands of random games called a correct answer a mistake. While one customer at the door is still thinking about your price, a bag offered to somebody else is refused with "answer them first". The test didn't know that answer and reported a broken rule. The few games GitHub plays never ran into it. A wider run did, in 4 of 100 games. The game itself was right all along.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9e481335c1ab).

**What was broken**

```diff
@@ FuzzSellTests.cpp @@
- [&] { if (Tracks[Id].Stage != EStage::Ended) { Tracks[Id].bOpened = true; } });
```

The test keeps its own notes on every customer, in `Tracks`, and compares them with the game's. `bOpened` is its note that you opened the door to this one. It wrote that down for every bag you offered. But when somebody else is waiting on your answer, the game doesn't open the door yet. From then on the two disagreed, and the test blamed the game.

**What fixed it**

```diff
@@ FuzzSellTests.cpp @@
+ [&] { if (!bSomebodyHaggles && Tracks[Id].Stage != EStage::Ended) { Tracks[Id].bOpened = true; } });
+ RULE((Result == EOfferResult::AnswerFirst) == bSomebodyHaggles, "a bag was offered past somebody waiting on an answer, or refused with nobody waiting");
```

The test now looks first if anybody else is waiting, and leaves its note alone if so. `!` means "not". The second line is a new rule: the game must say "answer them first" when somebody is waiting, and never when nobody is. So what used to be a blind spot is now something the test checks.

## Bail hours could run backwards and pass the data check

A bail condition in `Data/Custody/DT_Conditions.csv` could start at or after the hour it ends and pass every repository check, and the game then wouldn't load the custody tables. The data check now names the row.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/1311a338ea57).

**What was broken**

```diff
@@ Tools/check-data.py @@
! def check_custody(rows_of):
```

This function holds the data check's rules for what happens after an arrest. It never compared the two hours of the
phone calls or the deputy's visits. Each hour was fine on its own, so a row that ended before it started went through,
and only the game's own loader refused it.

**What fixed it**

```diff
@@ Tools/check-data.py @@
+ def check_condition_hours(conditions):
+     for name in ("BondCalls", "DeputyVisits"):
  …
+         if None not in (start, end) and not start < end:
```

`for` runs the lines below it once for each of the two names. `start < end` is true when the first hour is earlier,
and `not` turns that around, so the message appears exactly when it isn't. `None` means a cell that couldn't be
read, which another rule already reports.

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

## Renaming a row broke a later check without saying which row

Renaming a row that the repository's scripts look up by name, such as `PayInFull`, `PublicDefender` or `KeepYourSide`, got past the data check, and a later check then stopped with a Python error or said only that something couldn't be read. The data check now says which table needs which row. A sweep renamed every row of every table to find them all.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/1311a338ea57), [2](https://github.com/SubparSalad/FeloniousActivity/commit/a048f8d54513).

**What was broken**

```diff
@@ Tools/check-data.py @@
! LOOKED_UP = {
!     "Deputy/DT_DeputyRules.csv": {"TestHour": "the one-hour deputy test plays by it"},
```

`LOOKED_UP` is the data check's list of rows that code finds by their name. A name in quotes in a script is a promise
that the table has that row. Many such rows weren't on the list, so nothing noticed when one was renamed, and the
script that wanted it was the first to find out.

**What fixed it**

```diff
@@ Tools/check-data.py @@
+ "Custody/DT_Lawyers.csv": {"PublicDefender": "it's the lawyer everybody gets", "Retained": "it's the lawyer you pay for"},
+ "Rivals/DT_RivalDeals.csv": {"KeepYourSide": "the rival crews and their story play by it"},
```

Each entry is a table, the row it needs, and why. These are two of them. If a listed row is missing, the data check
says so before any other script runs, and the scripts that play with those numbers wait.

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

## The browser game built without its sounds and hardly said so

On a copy of the project where the sound files were never downloaded, the browser game built without a warning anybody would see, and then played only its made-up tones instead of the recordings. Git LFS leaves a small text file in place of each sound, and the build copies those. The published page has the real sounds. A short note had been added to the middle of the build's messages the same day. Now the build ends with one warning that says how many sounds are missing and to run "git lfs pull". It still builds, because GitHub's checks build without the sounds.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/c6e05401491c), [2](https://github.com/SubparSalad/FeloniousActivity/commit/3f7c9a39068e).

**What was broken**

```diff
@@ build-prototype.sh @@
- if grep -rqs "^version https://git-lfs.github.com/spec/v1" "$OUT/sounds"; then
-   echo "Note: the sounds here are still Git LFS placeholders, so the page plays its tones instead. Get them with: git lfs pull"
- fi
```

Big files such as sounds are kept by Git LFS. Until they are downloaded, each is a few lines of text with the
same name, and copying one works like copying any file, so nothing failed. These lines looked for that text
and printed a note. The note came before the list of what was built, began with "Note", and looked like
every other line.

**What fixed it**

```diff
@@ build-prototype.sh @@
+     IFS= read -r -n 23 First < "$Sound" || true
+   fi
+   if [[ "$First" == "version https://git-lfs" ]]; then
+     POINTERS=$((POINTERS + 1))
```

`read -n 23` takes the first 23 characters of a file, and no more. A file that starts with those words is a
placeholder, not a sound, and `POINTERS` counts them.

```diff
@@ build-prototype.sh @@
+ if ((POINTERS > 0)); then
+   echo >&2
+   echo "WARNING: $POINTERS of the sounds were never downloaded, so this page plays made-up tones in their place. To get them, run: git lfs pull  (then build again)" >&2
```

This runs after everything else, so the warning is the last thing on the screen. `>&2` sends it where error
messages go. The script doesn't stop with an error, so a check that builds without sounds still passes.

## The browser game's check could hang after everything passed

GitHub's check of the browser game could print that every test passed and then sit there until it was cancelled after 15 minutes. Node 24, the program that runs those tests, can hang while it closes. The tests now run without the part of Node that causes it, and a script that doesn't end within five minutes is stopped and named.

*Fixed 23 December 2026.* [Pull request 314](https://github.com/SubparSalad/FeloniousActivity/pull/314), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6dce735937e6).

**What was broken**

```diff
@@ test-prototype.sh @@
- "$NODE" "$Test" "$WEB" || FAILED=$((FAILED + 1))
```

This starts one test in Node and waits for it to end, for as long as that takes. The test did end: its last
line tells Node to close. While closing, Node waits for its helper threads. One helper can be waiting for
memory that only the main thread could free, and the main thread is waiting for that helper, so both wait
forever. It's [a known fault in Node](https://github.com/nodejs/node/issues/64274), and it's rare: over 280
runs of these tests here never hit it. A setting made for testing Node did bring on the same standstill.

**What fixed it**

```diff
@@ test-prototype.sh @@
+   run_node "$Test" "$WEB" || FAILED=$((FAILED + 1))
@@ run-node.sh @@
+   timeout --foreground --kill-after=5 "$Limit" "$NODE" --no-maglev --no-concurrent-sparkplug "$@" || Answer=$?
```

The helpers that ask for memory are two compilers, called Maglev and Sparkplug, that make long-running
JavaScript faster. The two words that start with `--no-` leave them out, and the tests come out the same
without them. `timeout` is the second safety net: it stops a script after five minutes, and a script that
was stopped counts as failed, never as passed.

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

## The data check and the game disagreed about half a minute

The data check turned a time such as 22.875 o'clock into minutes a little differently from the game, so near a neighbor's bedtime it could pass a visit the game refuses, or refuse one the game takes. It now rounds as the game does.

*Fixed 23 December 2026.* [Pull request 279](https://github.com/SubparSalad/FeloniousActivity/pull/279), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a048f8d54513).

**What was broken**

```diff
@@ Tools/check-data.py @@
- return round(num(row, "FromHour") * 60) - slack, round(num(row, "ToHour") * 60) + slack
```

The tables write times in hours, and both checks multiply by 60 to get minutes. Python's `round` sends a value
exactly halfway to the even number, so 1372.5 became 1372. The game always sends a half up, to 1373.

**What fixed it**

```diff
@@ Tools/check-data.py @@
+ return math.floor(single(single(single(hour) * 60) + 0.5))
```

`floor` drops everything after the point, so adding 0.5 first rounds halves up. `single` keeps only as many digits as
the game's smaller kind of number holds, so both arrive at the same minute.

## The data check refused reasons that fit on the screen

The data check refused a greyed reason longer than 24 letters, such as "Too damp to bag. The stems still bend", though the page on screen texts had measured room for 40. Now both say 40.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/fe1552ccd9b4).

**What was broken**

```diff
@@ check-data.py @@
! SCREEN_TEXT_FITS = {"Verb": 24, "Reason": 24, "Hint": 40, "Tip": 110}
```

This is a small table of the longest text each kind of screen row may have. A verb, such as *Pick up watering can*, sits on a narrow line and has room for 24 letters. A reason, the greyed line under it, has a wider line, and [its page](../../ui/screen-text.md#how-long-a-row-may-be) had measured 40. The table had the verb's number for both. Nobody noticed, because the longest reason until now was exactly 24 letters.

**What fixed it**

```diff
@@ check-data.py @@
+ SCREEN_TEXT_FITS = {"Verb": 24, "Reason": 40, "Hint": 40, "Tip": 110}    # docs/ui/screen-text.md, "How long a row may be"
```

Only the number changed. The note after the `#` is for people, and Python skips it: it says where the numbers come from, so the next person can compare the two.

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

## Without Chrome the size check counted main.js twice

On a PC without Chrome, the browser game's size check said the game's start was 11 KB heavier than it is. With no browser to visit the page, it reads `index.html` to guess what a phone downloads before the title, and `index.html` names `main.js` twice: once to fetch it early and once to run it. The guess added it up twice, though a browser fetches it once. A start above 439 KB would have failed there and passed on GitHub. Now a file that is named twice counts once.

*Fixed 23 December 2026.* [Pull request 343](https://github.com/SubparSalad/FeloniousActivity/pull/343), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9935c417cf24).

**What was broken**

```diff
@@ budget.mjs @@
-   return ['index.html', ...linked].filter((name) => name !== null && isFile(join(folder, name)));
```

`linked` is the list of every file that `index.html` names, in the order it names them. This line put `index.html` in front and kept the names that are real files in the folder. A list can hold the same name twice, and this one did: `main.js` stands in `index.html` on a line that tells the browser to fetch it early, and again on the line that runs it. The check then added up the size of every name in the list, so `main.js` was weighed twice.

**What fixed it**

```diff
@@ budget.mjs @@
+   // A file that index.html names twice, once to fetch it early and once to run it, is fetched once.
+   return [...new Set(['index.html', ...linked])].filter((name) => name !== null && isFile(join(folder, name)));
```

A `Set` is a collection that holds each thing once: put `main.js` in twice and it is in there once. `new Set(list)` makes one from the list, and the three dots inside `[...]` turn it back into a list, in the same order and without the repeats. A new test builds a made-up page whose `index.html` names a file twice, runs the check with no browser to find, and reads the size it prints.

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
