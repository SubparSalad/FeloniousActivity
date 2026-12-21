# Test fixture: version one's selling tables, frozen

Copies of the tables the selling model reads (`Core/DT_GameRules.csv` and `Economy/`), as they were when the regulars' memory code was written. The test *versions 1 and 2 play exactly as they did before regulars could remember* (RegularsModelTests.cpp) plays 40 runs of 21 days of version one on these tables and checks their fingerprint against the one taken from the selling model before memory existed.

The tables are frozen so that tuning a number in `Data/` never breaks that test: it is about the code, not the balance. The same test also plays today's `Data/` with memory switched off and on-but-not-in-this-version, and checks the two play the same.

**Never edit these files** to make the test pass. If the test fails, the selling code changed what version one does. If the loader (`Tests/EconomyData.h`) one day needs a column these tables don't have, add that column here with the value that keeps the old behavior, and say so in the commit.

`DT_TrustRules.csv` and `DT_TrustEvents.csv` are only here because the loader reads them; their rows are version 3, so version one never uses them.
