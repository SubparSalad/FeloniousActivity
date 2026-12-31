# Resume: week two's balance

- **Status:** done: the balance note in pull request 339, the dusk seed fix in a second small one. Design note: [docs/balance/week-two.md](../balance/week-two.md). Picks: [docs/to-review/week-two-balance.md](../to-review/week-two-balance.md).
- **Decision (the developer's card, 23 December 2026):** no price change; a careless player may miss the second rent once every rule is on (1 of 100, or 1 to 38 with Maui Wowie).
- **Decision:** no table changed. The ten switch-on values stay as they wait; rent, budgets, grade prices, starting cash and the packet's day stay.
- **Done:** the two-week player in `WeekPlaythroughTests.cpp` knows the second packet, the dial, the closet door, capfuls and the lesson's cut; `Tools/cut-sweep.sh` plays the real switch-on values and has `--rows`; `docs/balance/grower-cut.md` remade.
- **Done:** the bug found, `docs/bug-hunt/bugs/a-seed-planted-at-dusk-is-starved-of-light.md`, is fixed in `PlantModel.cpp` (one model: the browser game is built from it): a new plant is allowed one night on its first day. The note is at version 2, measured again.
- **Decisions (the developer's two cards, 24 December 2026):** a capful too many stays deadly (nothing changes), and the hairs only hint (the last hair browns up to 3 hours early or late; not built yet). Measured in the note's section "Two findings of the exploit hunt, checked".
- **Open question:** none for d.
- **Next 0:** the hairs' own roll is a job of its own (handed to the coordinator): a new `DT_PlantRules` value, switched off in the table and 3 in `WithFeedingAndLoupe`, no new saved value. Done when `count=12` trails the loupe in `Tools/cut-sweep.sh --rows on`.
- **Next 1:** when a page half switches a rule on, copy its values from the note's table "The values that switch on", then run `bash Tools/cut-sweep.sh`.
- **Next 2:** when the dial's screen is built, check on the page that a seed planted at lights-out looks healthy the next morning.
- **Done (24 December):** the PC demo's test against this page: both right, different rows of `DT_GameRules`. The accounts are in the note; the measured repair for the PC demo's second rent (Plumber owed $110, good ending $180) waits in `docs/bug-hunt/bugs/plain-player-short-on-day-14.md`.
- **Risk:** the page halves, not the tables, decide the careless player's fate: the price before the knock, the hungry look, the pot lasting the dark, the dial, and raising the lamp as Maui Wowie grows. The note lists them.
- **Risk:** `Tools/cut-sweep.sh` reads the loupe's values from `WithFeedingAndLoupe` in `PlantData.h`. When they move into the table that function goes, and the script then uses the row as it is.
