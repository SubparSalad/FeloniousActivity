The midweek plea deal's screen text had `{Day}` where it meant the offer's last day, so it would have shown the
wrong day. Now it uses `{OfferEnds}`, like the matching phone call. Arrests aren't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: The midweek deal would have shown the wrong day
Page: people-and-words

## What was broken

```diff
@@ DT_Deals.csv @@
- Midweek,…"This is good until {Day}. After {Day} it's a different conversation.",…
```

A word in braces is a gap that the game fills in before it shows the sentence. Other screen texts use `{Day}` for
the number of the day you are on, but this sentence is about the day the offer runs out.

## What fixed it

```diff
@@ DT_Deals.csv @@
+ Midweek,…"This is good until {OfferEnds}. After {OfferEnds} it's a different conversation.",…
```

The list of gaps, `Data/Story/Tokens.csv`, says `{OfferEnds}` is the last day the midweek offer is good, taken
from the deal's own row. The screen and the phone call now use the same gap.
