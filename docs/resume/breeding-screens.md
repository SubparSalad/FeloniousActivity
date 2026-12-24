# Resume: breeding screens

**Status (24 December 2026):** the page steps P1-P6 are built. Merged: P1 and P2 (pull request 448), the pollen rules (469), the envelope, P4 (479). P5 and P6, the family, are not merged. All in the Sandbox only.
**Decisions:** loose seeds come only from the Sandbox's `breeding` command; a male gets no buds in the simulation. Picks: [to review](../to-review/breeding-screens.md).
**Done:** close look and Pull him, pollen in the rules, envelopes, `tip` and `sow`, names that belong to the cross, the puff, the seeded buds and the card's line, F2 and later on the envelope, parents in the book, tests `loose-seeds`, `joint`, `pollen`, `pollen-screen`, `envelope`, `crossname`.
**Open:** none for the director.
**Next 3 actions:** 1) merge P5 and P6; 2) try planting, naming, the puff, the seeds and the book on a real phone; 3) once step B1 is in, measure the month with breeding robots (the proposal, under the step table).
**Waits on:** block step B1 (a run's own slices) before breeding reaches real runs; not started.
**Risks:** the session replay can't replay a breeding sitting ([bug](../bug-hunt/bugs/replay-plants-a-loose-seed-as-a-packet-one.md)). The kept book's family is only reached in tests until a run that counts can breed. Not tried on a real phone.
