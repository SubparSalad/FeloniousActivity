# Resume: week two's balance

- **Status:** done, in one pull request. Design note: [docs/balance/week-two.md](../balance/week-two.md). Picks: [docs/to-review/week-two-balance.md](../to-review/week-two-balance.md).
- **Decision (d's card, 23 December 2026, 23:39 UTC):** no price change; a careless player may miss the second rent once every rule is on (1 of 100, or 30 to 38 with Maui Wowie).
- **Decision:** no table changed. The ten switch-on values stay as they wait; rent, budgets, grade prices, starting cash and the packet's day stay.
- **Done:** the two-week player in `WeekPlaythroughTests.cpp` knows the second packet, the dial, the closet door, capfuls and the lesson's cut; `Tools/cut-sweep.sh` plays the real switch-on values and has `--rows`; `docs/balance/grower-cut.md` remade.
- **Done:** a bug written up, `docs/bug-hunt/bugs/a-seed-planted-at-dusk-is-starved-of-light.md` (open).
- **Open question:** none for d.
- **Next 1:** when a page half switches a rule on, copy its values from the note's table "The values that switch on", then run `bash Tools/cut-sweep.sh`.
- **Next 2:** fix the dusk seed bug in both copies of the plant model (C++ and the browser's), then play `--rows on careful+capful+tonight+second+dial=planting` again.
- **Next 3:** when "Offer less" and the Saturday buyer are built, teach the two-week player both and measure the careless player again.
- **Risk:** the page halves, not the tables, decide the careless player's fate: the price before the knock, the hungry look, the pot lasting the dark, and the dial. The note lists them.
- **Risk:** `Tools/cut-sweep.sh` reads the loupe's values from `WithFeedingAndLoupe` in `PlantData.h`. When they move into the table that function goes, and the script then uses the row as it is.
