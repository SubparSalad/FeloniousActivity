The radio news could give things away. A rival's secret tip to the police had a story of its own, and the sheriff's tip line or a building inspection could be on the air before the player had seen the flyer or the notice. Now the secret tip never makes the news, and those two stories wait at least a day. The radio arrives in demo version 5 and isn't built yet, so nobody has heard it.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/152
Commit: aec77e6d2c3f
Title: The radio news could give away a secret call to the police
Page: people-and-words

## What was broken

```diff
@@ DT_RadioItems.csv @@
- News_TipLine,…,Heat.Tipline.Posted,0,4,…
- News_Inspector,…,Building.Inspection.Announced,0,2,…
- News_Tipped,…,RivalMove,CallItIn,1,3,…
```

Each row is one thing the radio can say. The first number in each row is `WaitDays`, how many days the radio sits on a story once something happens. With 0, the very next bulletin could read it. The last row is a news story for `CallItIn`, a rival's secret call to the police, so hearing it would have told the player that somebody had called.

## What fixed it

```diff
@@ DT_RadioItems.csv @@
+ News_TipLine,…,Heat.Tipline.Posted,1,4,…
+ News_Inspector,…,Building.Inspection.Announced,1,1,…

@@ check-data.py @@
+ ("RivalMove", "CallItIn"): "it's only a tip, …",
  …
+ if reacts == "StoryEvent" and trigger not in RADIO_AT_ONCE_TAGS and not wait:
+     problem(f"{where}, WaitDays", "has to be at least 1, …")
```

The two rows now wait a day, and the row about the call is gone, along with its words. The inspection's second number, how many days it stays news after that, went from 2 to 1, so it still goes out of date on the same day. The data check, a script that reads every table, got rules so they can't come back. The call is on its list of things the news can never say. `not wait` is true when the wait is 0, so the check also complains about a story event that would be read at once, apart from the power coming back on.
