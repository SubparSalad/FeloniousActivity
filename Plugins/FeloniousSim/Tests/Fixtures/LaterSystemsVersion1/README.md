# Save fixture: the later systems that had no frozen save, version 1

A save with the first version of eight sections, written as hex text: pre-rolls (26), what the regulars remember (33), an arrest (63), the rival crew (64), the places rented and owned (65), the shops behind the fronts (66), the investigator's file (67) and the deputy's hour (70). Every section was written by the game's own writers. The values are made up, one of everything, from `Tests/SaveSamples.h` as it was that day.

The test *the save in LaterSystemsVersion1 loads with the values it was made with* (`Tests/SaveFixtureTests.cpp`) checks values in each section against numbers written in the test. It then holds every value the save loads with against `Values.txt`, 404 lines such as `Custody: PriorArrests = 2`, written the day the save was frozen.

It was made once by `MakeFrozenSave` in `Tests/SaveFixtureMaker.h`, which writes nothing unless `SAVE_FIXTURE=add` is set and the file isn't there. `MakeFrozenValues` beside it wrote the list of values the same way.

**Never edit or regenerate `Run.fasave.hex` or `Values.txt`.** It stands for every player's save made with these sections at version 1. When one of their versions goes up, add a new folder beside this one and keep this one loading. See [Saving.md](../../../Saving.md).
