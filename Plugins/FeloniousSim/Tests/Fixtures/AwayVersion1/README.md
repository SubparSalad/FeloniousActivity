# Save fixture: a crew's time away, version 1

A save with the first version of one section, written as hex text: a crew's time away from an always-on server (68). The section was written by the game's own writer. The values are made up, one of everything, from the example in `Tests/SaveSystems/Away.h` on the day it was frozen: a week's vacation, part hours carried over, a search and an arrest waiting, and a report nobody has read.

The test *the save in AwayVersion1 loads with the values it was made with* (`Tests/AwaySaveTests.cpp`) checks the values against numbers written in the test, writes the section again and compares the bytes. It then holds every value the save loads with against `Values.txt`, 48 lines such as `Away: LeftDay = 12`, written the day the save was frozen.

It was made once by `MakeFrozenSave` in `Tests/SaveFixtureMaker.h`, which writes nothing unless `SAVE_FIXTURE=add` is set and the file isn't there. `MakeFrozenValues` beside it wrote the list of values the same way.

**Never edit or regenerate `Run.fasave.hex` or `Values.txt`.** It stands for every server's save made with this section at version 1. When its version goes up, add a new folder beside this one and keep this one loading. See [Saving.md](../../../Saving.md).
