# Writing down a change

Every change worth telling gets a small file of its own in this folder. When patch notes go out, a script moves them all into the [changelog](../../CHANGELOG.md) and drafts the [patch notes](../patch-notes/README.md) from them.

**Why not one list?** Every pull request used to add its line at the same spot in `CHANGELOG.md`, so any two of them collided. Two new files never do.

## Write one

1. **Make a file here.** Its name starts with `added-`, `changed-` or `fixed-`, then says what it's about in a few small words with dashes between them, such as `added-cash-machine.md`.
2. **Write one paragraph** for people who work on the project. Say what a player can now do or see. If it's not in the game yet, say so, and for which stage. A link starts from this folder, such as `../fronts.md`.
3. **Add a line for the patch notes,** after an empty line, if a stranger would care:

   | It starts with | Use it when |
   | --- | --- |
   | `Players:` | Somebody would notice it in what can be played today: the browser prototype now, a build later |
   | `Coming:` | It's being built, and nobody can play it yet |
   | No line | It only matters to the project: tools, tests, guides, plans |

A whole file:

```text
A cash machine at the corner store, for stage 3, not in the game yet and switched off until then. Clean money
comes out of the bank and into the jar, so somebody with savings doesn't lose the room over a late rent.

Coming: a bank account you can actually pay the rent from.
```

Then commit it together with the change. `python3 Tools/changes.py` shows everything that's waiting, as it would come out. `bash Tools/check-repo.sh` says so if a file can't be read, or if somebody added a line to `CHANGELOG.md` by hand.

**Skip it** for a typo, a test that only got tidier, or a fix to something that never left your branch.

**Two changes in one pull request** are two files.

## The line for the patch notes

It's public, and it may be the only thing somebody ever reads about the game.

- **One or two sentences, in a player's words.** "Tapping the lamp no longer drops it onto the plant", not "fixed the drag threshold".
- **Only what's true today.** Something that's written or tested but switched off is `Coming:`, never `Players:`.
- **Don't spoil the story.** No endings, no secrets, no "it turns out that". Say what kind of thing it is, not what happens.
- **No numbers that tuning will change,** unless the number is the news.
- **The [content rules](../content-rules.md) and the [house rules](../marketing/README.md#house-rules-for-anything-you-publish) count here too.**
- **Links are written out in full,** starting with `https://`, because the same text goes into a GitHub release. The check looks.

## When the notes go out

- **With every build** somebody else gets.
- **Without a build,** when what can be played has changed in a way players would notice, or when a few good `Coming:` lines have collected. Once a week at most.

One person or one Claude session does it, in a pull request of its own:

1. **Gather.** The name is short and says what these notes are about:

   ```fish
   python3 Tools/changes.py --gather "A knock at the door"
   ```

   For a build, add its number: `--build 0.1.0`. The changes move into `CHANGELOG.md`, a draft appears in `docs/patch-notes/`, its row goes into [the table](../patch-notes/README.md), and the small files are gone.
2. **Rewrite the draft.** It's a list of lines by different people. Make it something a stranger would enjoy in a minute: join lines that belong together, drop the dull ones, put the best one first, and say at the top what can be played and what can't. For a build, use these headings as well where they fit: *Balance* (prices, timings and growth rates that moved), *Law changes* (once the law side exists) and *Known issues*.
3. **Add a picture** if something new can be seen, in `docs/patch-notes/pictures/`. Nothing private in it, and no hiding spots.
4. **Check and merge:** `bash Tools/check-repo.sh`, then the pull request.
5. **Put it on GitHub.** For a build, [Mark it on GitHub](../guides/making-a-build.md#mark-it-on-github) goes click by click. Without a build, open [a new release](https://github.com/SubparSalad/FeloniousActivity/releases/new) and:
   1. Click **Choose a tag**, type `notes-` and the date, such as `notes-2026-12-22`, and click **Create new tag**. It must not start with `v` and a number: those are builds, and [the version check](../builds-and-releases.md#versions-and-saves) counts them.
   2. In **Release title**, type the notes' name.
   3. Paste the notes into the big box, without the title.
   4. Attach nothing, and click **Publish release**.

   Claude does the same with one command, after the merge:

   ```bash
   tail -n +3 docs/patch-notes/2026-12-22.md > /tmp/notes.md
   gh api repos/SubparSalad/FeloniousActivity/releases -f tag_name=notes-2026-12-22 -f target_commitish=main -f name="A first week, on a phone" -F body=@/tmp/notes.md
   ```
