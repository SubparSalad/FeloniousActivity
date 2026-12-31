# GitHub sync: choices made

Thread: publish the combined work to GitHub as one commit on a new branch.
Status: committed locally on `claude/combined-sync`. Not pushed.

## Choices

1. **Push held.** Standing rule: nothing goes to GitHub until the usage limit clears.
   Picked: commit locally and ask the owner before pushing.
   Other option: push now. The branch is not main, so no Actions run would start.

2. **Co-author line.** Picked: a generic `Claude` line with no model name, because pushed artifacts must not name a model.
   Other option: a line that names the model.
   Easy to change: amend the commit before the push.

3. **Status page.** Picked: `docs/status.md` stays as origin/main's copy, because the branch check refuses edits to it.
   Effect: the 7 private claude.ai artifact links stay. They are already on main.
   Other option: remove them in a separate change on main.

4. **Tool entry points.**
   - `Tools/build-sounds.py` exits with a clear message outside Unreal's Python. No argparse, because the editor passes its own flags in argv.
     Other option: argparse with `parse_known_args`.
   - `Tools/wall-song.py` uses argparse with an optional list of WAV files; the default is the usual folder.
     Other option: default folder only.

5. **Sound model list.** Picked: one row added to `Tools/speed/models.csv` for Audio/SoundTakes, which the models test expects.
   Other option: drop the model from the test's expected list.

6. **Unreal stand-in headers.** Picked: an `ESearchCase` enum and an `FString::Equals` overload in `CoreMinimal.h`, plus a new `Misc/Parse.h` stand-in. These are declarations only.
   Other option: change the game call site. Not done.

## Not run

- prototype-tests: node is not installed on the machine that made this commit.
