The crew of Update 2, which isn't in the game yet, had one text each for missing a shift, so somebody who is often out would have sent the same words over and over. One of them, as manager, also joked about giving lifts in a van with only one seat. Now most of the crew have two texts for a missed shift, and Lenny, who misses the most, has four. The van also has a spare seat now.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/177
Commit: 9d824954c671
Title: The crew had one excuse each, and a one-seat van gave lifts
Page: money

## What was broken

```diff
@@ crew_story.py @@
! needed = {name: 1 for name in SITUATIONS if …}

@@ DT_CrewLines.csv @@
- OddJobs_GoodShift_Manager_01,…The van's only got the one seat.,Update2,
```

This script makes sure everybody on the crew has words for the situations they can be in, and `name: 1` starts each situation off at one line. That works for things that happen now and then. Somebody like Lenny misses about twenty shifts in half a year, and would have sent the same apology each time. And a van with one seat has none left over for a passenger.

## What fixed it

```diff
@@ crew_story.py @@
+ def no_show_lines(hire: …
+   in_half_a_year = (1 - float(hire["Reliability"]) / 100) * … * 26
+   return 1 if in_half_a_year < 5 else 2 if in_half_a_year < 15 else 4

@@ DT_CrewLines.csv @@
+ OddJobs_GoodShift_Manager_01,…The van's only got the one spare seat.,Update2,
```

A new function, `no_show_lines`, works out from how reliable somebody is how many shifts they're likely to miss in half a year. It asks for one line under five misses, two under fifteen and four beyond that. The lines were written to match, and the design now says that once somebody's are used up, only the day's summary mentions a missed shift. The same change reworded other lines too, among them ones about routes through town and some that didn't fit what their speaker would know.
