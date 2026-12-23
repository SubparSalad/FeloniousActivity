The rule for when a run ends and what its result card says, in plain C++, and the card itself for the browser game
(slice 8 of [the perfect weed simulator](../proposals/perfect-weed-simulator.md)). The card is taken once, so playing on
doesn't change it, and money stops counting when the last day ends. Nobody can see it in the game yet: the card
(`Tools/prototype/web/resultcard.js`) isn't joined to it, and what it counts isn't saved. Its two targets are in
`Data/Core/DT_RunCard.csv`, measured from simulated runs.

Coming: a card at the end of your two weeks that says how you did.
