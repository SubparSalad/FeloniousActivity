# Writing down a bug

Every bug gets a small file of its own in [bugs/](bugs/). The [bug hunt page](README.md) and the pages that [explain each fix](fixes/README.md) are made from those files. Nobody edits those pages by hand, so two pull requests that each add a bug never collide.

## Write one

1. **Make a file in `docs/bug-hunt/bugs/`.** Its name says what went wrong in a few small words with dashes between them, such as `scale-says-tray-empty.md`.
2. **Write one paragraph in plain words.** Say what went wrong, the way somebody playing would tell it. Once it's fixed, say what happens now.
3. **Add the lines below it,** after an empty line:

   | Line | What goes there |
   | --- | --- |
   | `Found: 2026-12-23` | The day somebody noticed it |
   | `Fixed: 2026-12-23` | The day the fix was written. Leave the line out while the bug is still open |
   | `Where: saves` | One of: `browser prototype`, `game rules`, `saves`, `art and sound`, `guides`, `tools` |
   | `Link: https://…` | The pull request, written out in full. Add it once the pull request has a number |

4. **Once it's fixed, [explain the fix](#explain-the-fix)** in the same file.

An open bug, the whole file:

```text
The scale said "Nothing left on the tray" when a tray was still full.

Found: 2026-12-22
Where: browser prototype
```

## Explain the fix

The developer is learning to code, and these pages are part of how. So a fixed bug also shows the code that was wrong, the code that replaced it, and what both of them do, for somebody who has never written C++.

Add three more lines under `Where:` and `Link:`, then two parts:

| Line | What goes there |
| --- | --- |
| `Commit: e7c96633f15d` | The commit with the fix in it: the first 12 characters that `git log -1 --format=%H` prints. Two commits get a comma between them |
| `Title: …` | What went wrong, in a few plain words, such as *Tapping the lamp dropped it onto the plant* |
| `Page: browser-controls` | The page it goes on: `browser-controls`, `browser-runs`, `growing`, `people-and-words`, `police`, `money`, `saves-lost`, `saves-damaged`, `balance-tools`, `checks-and-scripts` or `guides-and-art` |

````text
## What was broken

```diff
@@ main.js @@
- let lampWanted = 0;
```

`lampWanted` is the page's note of the height your finger is pulling the lamp to. It started at 0, so …

## What fixed it

```diff
@@ main.js @@
+ let lampWanted = null; // where the hand has the lamp, while it moves
```

`null` means "nothing here", which isn't the same as the number 0. The note now starts empty, so …
````

A whole one: [lamp-drops-on-tap.md](bugs/lamp-drops-on-tap.md), and how it comes out on [its page](fixes/browser-controls.md#tapping-the-lamp-dropped-it-onto-the-plant).

### The code

- **Copy it from the change itself:** `git show <commit> -- <file>`. Never write it from memory, and don't tidy it up.
- **Quote only the lines that matter,** about 3 to 12 in a block. Put `…` where part of a long line is left out.
- **The first line of a block names the file:** `@@ Game.cpp @@`. If two files have that name, add the folder in front.
- **Every line starts with a sign and a space.** GitHub colors the line by it:

  | Sign | Color | Under | What it means |
  | --- | --- | --- | --- |
  | `-` | red | What was broken | The fix took this line out |
  | `!` | orange | What was broken | The trouble was here, but the line itself is still there. Use it when something was missing |
  | `+` | green | What fixed it | The fix put this line in |
  | a space | none | both | A line around it, so the others make sense |

- **Pull the code to the left,** and use two or four spaces where it is indented, not tabs. It has to fit on a phone.
- Words somebody saw on a screen, such as an error message, go in a `text` block instead.

### The words

- **Start with what the code is for,** then what it did wrong, then what that did to the player. Two to five sentences under each block.
- **Explain a word of code the first time you use it:** "`return` leaves here, so nothing below it runs."
- **Say why, not only what.** "It never asked whether the plant was dead" helps. "Added a null check" doesn't.
- **Say so if the real cause was an assumption,** such as "it took 'can't open the file' for 'there is no file'". Those are the mistakes worth remembering.

`python3 Tools/bugs.py --show lamp-drops-on-tap` prints one bug as its page will show it. `python3 Tools/bugs.py --code lamp-drops-on-tap` compares every line you quoted with the commit you named, and says which ones aren't in it.

**No time for it now?** Leave both parts out. The bug is then listed under *Fixed, but not explained yet*, and the weekly bug checks write what is missing.

## The rules

- **A bug you found but didn't fix** gets a file without a `Fixed:` line. It shows under *Still open*.
- **When you fix an open bug,** change its file in the same pull request: add the `Fixed:` line, say what happens now, and explain the fix.
- **A fix for a bug nobody wrote down** gets its file with the fix, with both dates.
- **Never say a fix was tried in Unreal** unless it was. The game hasn't been built there yet.
- **Don't spoil the story,** in the words or in the code you quote, and keep to the [content rules](../content-rules.md). This page is public.
- **A change file as well.** A fix still gets its `fixed-` file in [docs/changes/](../changes/README.md), which is where the changelog and the patch notes come from. The bug file is what keeps the date and the explanation.
- **Skip it** for a typo, or for a bug that never left your own branch.

## The pages

`python3 Tools/bugs.py` makes the pages. A pull request that only adds or fixes a bug doesn't run it, so that two of them never change the same page at once: the weekly bug checks run it on Tuesdays and commit the pages with their findings, so a new bug shows up there within a week. `python3 Tools/bugs.py --show` prints the first page. `bash Tools/check-repo.sh` says so if a bug file can't be read, and lists the fixes nobody has explained yet.

Only the middle of [fixes/README.md](fixes/README.md), its list of pages, is made by the script. The words around it are written by hand.
