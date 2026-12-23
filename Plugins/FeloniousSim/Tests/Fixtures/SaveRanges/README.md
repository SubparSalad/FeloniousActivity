# How far each saved number may go

A file for each example the save tests play with, such as `crew.txt`, with the lowest and the highest each of its numbers may be. `Tests/SaveRangesTests.cpp` puts both in a save and checks that they come back exactly.

- **A range may grow, never shrink.** Somebody's save may hold any number in it, and a save that is refused is a lost game.
- **A new value needs a line.** Run `SAVE_RANGES=add bash Tools/test-sim.sh` once: it works out the lowest and highest and writes the line in its place by the alphabet. Then check that the game itself can never go past it.
- **A line with words instead of a range is left alone:** that number can't change without another one, or the data tables say how far it goes.

It was one long list, `SaveRanges.txt`, until two jobs kept adding their lines at the same spot. If a merge says that file was deleted here and changed on your branch, delete it with `git rm`, run `SAVE_RANGES=add bash Tools/test-sim.sh` once, and compare the lines it writes with the ones you had.
