# Save fixture: the later systems, version 1

A save with the first version of every section that came after version one, written as hex text: the run's seed (section 1), a plant with genes of its own and pollen from another (section 10), a scale that reads a little off (23), worn and homemade gear (24), the floorboard stash (25), cash bricks (35), a player who learned two recipes (50), the bank and the front businesses (34), the case file (60), the crew (61) and the road (62). The values are made up, one of everything, from `Tests/SaveSamples.h` as it was that day.

`Values.txt` lists every value in it that isn't what a new game has, one to a line. The test *the save in LaterVersion1 loads with every value it was made with* checks each line.

**Never edit or regenerate `Run.fasave.hex`.** It stands for every player's save made with these sections at version 1. When one of their versions goes up, add a new folder beside this one and keep this one loading. `Values.txt` may only follow a new name in the code (a value that was renamed, or a kind that moved to another place in its list), never a new number. See [Saving.md](../../../Saving.md).
