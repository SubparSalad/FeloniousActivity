# Resume: finish the vehicle and delivery rules
**Status (23 December 2026):** done, apart from what stage 3 builds. The road stays switched off in both demo presets.

**Decisions:** a stop keeps the load found at the window. Only a reason with a ticket is covered for twelve hours. A delivery has its own memories (`BroughtLate`, `NeverBrought`, `LeftTheirDoor`). The caller asks `CanSellAtTheirs` before each sale at their door.

**Done:** both road bugs, `RunSeconds` from tables, "bring it" sales (`RoadSales`), every serious finding of four reviews, with a test for each.

**Open questions:** the choices in [the review list](../to-review/idle-github-work.md). **Assumed:** door cash goes to the jar; a drop counts even if the sale falls through.

**Next (stage 3):** a component that calls it, lines for the three memories, and the open bugs `missed-delivery-skips-next-day`, `swapping-drivers-gets-two-tickets`, `reload-gives-window-seconds-back`, `empty-stops-teach-driving`, `phone-card-wrong-after-a-delivery` and `long-game-has-its-own-run-times`.

**Risks:** the server has to stop people moving things during a stop, and call `RoadSim::AfterLoading` once after loading.
