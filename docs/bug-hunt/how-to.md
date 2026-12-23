# Writing down a bug

Every bug gets a small file of its own in [bugs/](bugs/). The [bug hunt page](README.md) is made from those files, by date. Nobody edits that page by hand, so two pull requests that each add a bug never collide.

## Write one

1. **Make a file in `docs/bug-hunt/bugs/`.** Its name says what went wrong in a few small words with dashes between them, such as `scale-says-tray-empty.md`.
2. **Write one paragraph in plain words.** Say what went wrong, the way somebody playing would tell it. Once it's fixed, say what happens now.
3. **Add the lines below it,** after an empty line:

   | Line | What goes there |
   | --- | --- |
   | `Found: 2026-12-23` | The day somebody noticed it |
   | `Fixed: 2026-12-23` | The day the fix was written. Leave the line out while the bug is still open |
   | `Where: saves` | One of: `browser prototype`, `game rules`, `saves`, `art and sound`, `guides`, `tools` |
   | `Link: https://…` | If you like: the pull request, written out in full |

A whole file:

```text
The scale said "Nothing left on the tray" when a tray was still full. Now it always lets you back
to your buds.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
```

## The rules

- **A bug you found but didn't fix** gets a file without a `Fixed:` line. It shows under *Still open*.
- **When you fix an open bug,** change its file in the same pull request: add the `Fixed:` line and say what happens now.
- **A fix for a bug nobody wrote down** gets its file with the fix, with both dates.
- **Never say a fix was tried in Unreal** unless it was. The game hasn't been built there yet.
- **Don't spoil the story,** and keep to the [content rules](../content-rules.md). This page is public.
- **A change file as well.** A fix still gets its `fixed-` file in [docs/changes/](../changes/README.md), which is where the changelog and the patch notes come from. The bug file is what keeps the date.
- **Skip it** for a typo, or for a bug that never left your own branch.

## The page

`python3 Tools/bugs.py` makes the page. A pull request that only adds a bug doesn't run it, so that two of them never change the page at once: the weekly bug checks run it on Tuesdays and commit the page with their findings, so a new bug shows up there within a week. `python3 Tools/bugs.py --show` prints it, to see how your bug will read. `bash Tools/check-repo.sh` says so if a bug file can't be read.
