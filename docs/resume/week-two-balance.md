# Resume: week two's balance

- **Status:** done: the balance note in pull request 339, the dusk seed fix in a second small one. Design note: [docs/balance/week-two.md](../balance/week-two.md). Picks: [docs/to-review/week-two-balance.md](../to-review/week-two-balance.md).
- **Decision (d's card, 23 December 2026, 23:39 UTC):** no price change; a careless player may miss the second rent once every rule is on (1 of 100, or 1 to 38 with Maui Wowie).
- **Decision:** no table changed. The ten switch-on values stay as they wait; rent, budgets, grade prices, starting cash and the packet's day stay.
- **Done:** the two-week player in `WeekPlaythroughTests.cpp` knows the second packet, the dial, the closet door, capfuls and the lesson's cut; `Tools/cut-sweep.sh` plays the real switch-on values and has `--rows`; `docs/balance/grower-cut.md` remade.
- **Done:** the bug found, `docs/bug-hunt/bugs/a-seed-planted-at-dusk-is-starved-of-light.md`, is fixed in `PlantModel.cpp` (one model: the browser game is built from it): a new plant is allowed one night on its first day. The note is at version 2, measured again.
- **Open question:** none for d.
- **Next 0:** check finding 4 of the exploit hunt (its page is on main, under docs/research) with `Tools/cut-sweep.sh`: a second capful at `FeedPerCapful` 0.4, and the loupe replaced by "last brown hair plus 15 hours".
- **Next 1:** when a page half switches a rule on, copy its values from the note's table "The values that switch on", then run `bash Tools/cut-sweep.sh`.
- **Next 2:** when the dial's screen is built, check on the page that a seed planted at lights-out looks healthy the next morning.
- **Next 3:** when "Offer less" and the Saturday buyer are built, teach the two-week player both and measure the careless player again.
- **Risk:** the page halves, not the tables, decide the careless player's fate: the price before the knock, the hungry look, the pot lasting the dark, the dial, and raising the lamp as Maui Wowie grows. The note lists them.
- **Risk:** `Tools/cut-sweep.sh` reads the loupe's values from `WithFeedingAndLoupe` in `PlantData.h`. When they move into the table that function goes, and the script then uses the row as it is.
