# Save fixture: Val, who buys the extra, version 1

A save with the first version of the cheap buyer's section (section 36), written as hex text by the game's own writers. The values are made up, from `Tests/SaveSystems/BulkBuyers.h` as it was that day: she is at the door, and bought 7.5 g on day 6.

The test *the save in BulkBuyerVersion1 loads with the values it was made with* (`Tests/BulkBuyerSaveTests.cpp`) holds every value it loads with against `Values.txt`, written the day the save was frozen.

**Never edit or regenerate `Run.fasave.hex` or `Values.txt`.** It stands for every player's save made with this section at version 1. When its version goes up, add a new folder beside this one and keep this one loading. See [Saving.md](../../../Saving.md).
