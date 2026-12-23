The rule for when a run ends and what its result card says, in plain C++ (slice 8 of
[the perfect weed simulator](../proposals/perfect-weed-simulator.md)). The card is taken once, so playing on doesn't
change it unless you're evicted later, and money stops counting when the last day ends. Nobody can see a card in the
game yet, and what it counts isn't saved yet. Its two thresholds are in `Data/Core/DT_RunCard.csv`, measured from
simulated runs.

Coming: a card at the end of your two weeks that says how you did.
