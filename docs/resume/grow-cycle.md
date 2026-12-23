# Resume: design the demo's full grow cycle

**Status (23 December 2026):** the design is part "One grow, as it plays" of `docs/proposals/perfect-weed-simulator.md` (design version 2.1, first merged in pull request 245). Slices 6 and 7 are now designed and measured too: Rent Party is the second packet, and `docs/proposals/broken-nights.md` is at design version 3. Still design only: no rule, table or page was changed for them.

**Decisions:** no new main doc; the design lives in the proposal page. Browser first, Unreal later (the developer, 23 December). Slice order M4, M1, M2, M3, M5, M6 with M7, broken nights, the run: price first, because measured without it the shortcuts win. The preset lets rows in by a `Slice` column. Specials and D1 left out, with where each would fit. Second packet: Rent Party with `HeightAtFullFrameCm` 110 to 90 and `Hardiness` 45 to 75, not Quiet Neighbor (it loses on smell at any price rule). Nights on the cut: two broken nights to male flowers, open in half a game day, buds at 0.6 speed while the meter is full, room light counts through an open closet, long days in flower grow nothing, every night judged as the lamp comes on.

**Done:** week measured with the eight on (7 setups, 100 weeks, 5 players, curves); design attacked by a second helper (24 findings, folded in); slices 6 and 7 measured in two rounds on the scratch harness (`grow-cycle/slices-6-7-*.md` in the project's files), attacked (25 findings) and checked against the book notes (15 claims); change notes.

**Open questions:** all are assumptions the developer can reverse: Plumber's branch on day 2; Rent Party and the timer on the door handle on day 3, two seeds; no lamp switch once the timer is in; the phone is not a light; seeds from a seeded harvest can't be planted. One for the developer to weigh: in money Rent Party is a draw, because the cut sells about 49 g in two weeks whatever is grown. Somebody who buys by weight (`ContactBuysPerGramUSD`, 0 on version one's row) would change that. Dollar figures wait for slice 1's final price rule.

**Next 3 actions (for the coordinator to hand out):**
1. Rules for slices 6 and 7, one job because they share `PlantModel.cpp`: Rent Party's row, the packet's arrival on day 3, the five night rules, the cut's genetics row, self-seeding each hour. Two tests in `PlantModelTests.cpp` and two that lean on Rent Party's row change on purpose.
2. The page for slice 6: two packets, the dial, the room's switch, a closet door that shuts, a dark room, three goal-strip lines.
3. The page for slice 7: the leaf sign, male flowers picked by hand, seeds in the bud, two remarks at the door, four Sandbox jumps.

**Risks:** every target in the jobs table but these two is unmet today; the sweat rule is the riskiest; with one pot 4 of 14 days stay quiet; weight-only mistakes (broken nights, a hungry plant) cost no money on the cut; the night rule now blames a dial moved just before flowering in 7.6% of such grows (one free warning); a new player may not find the dial in time.
