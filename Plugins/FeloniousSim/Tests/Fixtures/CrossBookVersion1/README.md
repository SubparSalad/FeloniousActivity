# Save fixture: the cross book, version 1

A save with the first version of what the player bred, written as hex text: the cross book (section 13), a pot whose plant is a cross that pollen reached (field 300 of section 10) and a tray that holds a cross (field 300 of section 11). Every section was written by the game's own writers. The values are made up, from `Tests/SaveSystems/CrossBook.h` and `Tests/SaveSamples.h` as they were that day.

The test *the save in CrossBookVersion1 loads with the values it was made with* (`Tests/CrossBookSaveTests.cpp`) holds every value it loads with against `Values.txt`, written the day the save was frozen.

**Never edit or regenerate `Run.fasave.hex` or `Values.txt`.** It stands for every player's save made with these sections at version 1. When one of their versions goes up, add a new folder beside this one and keep this one loading. See [Saving.md](../../../Saving.md).
