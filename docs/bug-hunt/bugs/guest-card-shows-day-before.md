The guide had the end-of-day card filled the moment the "day ended" message arrives. On a second player's PC that message comes before the day's numbers do, so their card would have shown the day before: nothing at all after day 1, then day 1's money after day 2. A stand-in for Unreal showed it on 7 nights of 7. The guide now fills the card when the numbers arrive, which is right for both players. Not tried in Unreal.

Found: 2026-12-23
Fixed: 2026-12-23
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/235
Commit: 73decbb9a059, 78305a6fc4cc
Title: A friend's end-of-day card would have shown the day before
Page: guides-and-art

## What was broken

```diff
@@ docs/ui/README.md @@
- **Build it in UMG:** … Fill it once, from the economy's **Day Ended** event, and never update it while it's up.
```

```diff
@@ weeks-19-22.md @@
- … and every player sees WBP_DaySummary, filled once from the Day Ended event, …
```

The first line is the design of the card shown when a day is over. The second is the request the build week hands to Claude. Both said to fill the card when **Day Ended** arrives, a one-off message that the day is over. The day's numbers travel separately, in a bundle called the view. The host's computer has the new view by then, but a second player's computer gets the message first. It would have filled the card from the old view and never updated it.

## What fixed it

```diff
@@ docs/ui/README.md @@
+ **Build it in UMG:** … Fill it from the economy's **On View Changed**, the first time `LastDay`'s **Day** is a day this PC hasn't shown yet, not from the **Day Ended** event: …
```

```diff
@@ weeks-19-22.md @@
+ … filled once from the view's Last Day when that shows the day that just ended (not at the Day Ended event, which a guest's PC gets before that view), …
```

**On View Changed** runs each time a new view arrives. The card now waits for a view whose `LastDay`, its record of the finished day, is one this computer has not shown yet, so an older day's numbers can't slip in. The same rule works on the host's computer.
