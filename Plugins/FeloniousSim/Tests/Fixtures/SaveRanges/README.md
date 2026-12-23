# How far each saved number may go

A file for each example the save tests play with, such as `crew.txt`, with the lowest and the highest each of its numbers may be. `Tests/SaveRangesTests.cpp` puts both in a save and checks that they come back exactly.

- **A range may grow, never shrink.** Somebody's save may hold any number in it, and a save that is refused is a lost game.
- **A new value needs a line.** Run `SAVE_RANGES=add bash Tools/test-sim.sh` once: it works out the lowest and highest and writes the line in its place by the alphabet. Then check that the game itself can never go past it.
- **A line with words instead of a range is left alone:** that number can't change without another one, or the data tables say how far it goes.

## When a merge clashes over `SaveRanges.txt`

It was one long list with that name, until two jobs kept adding their lines at the same spot. If a merge says the file was deleted on main and changed on your branch, do this before you commit the merge:

1. See which lines your branch changed:

   ```bash
   cd Plugins/FeloniousSim/Tests/Fixtures
   git diff $(git merge-base HEAD MERGE_HEAD) HEAD -- SaveRanges.txt
   ```

2. **A line with both a `-` and a `+`** is a range your branch made wider. Change it by hand in the file of its example, such as `pot.txt`. The next step can't do that for you: it only writes lines that are missing, so the old range would stay without a word.
3. Delete the old list, and let the tests write the lines that are missing:

   ```bash
   git rm SaveRanges.txt
   cd ../../../..
   SAVE_RANGES=add bash Tools/test-sim.sh
   ```

4. Compare the new lines with the ones step 1 showed.
