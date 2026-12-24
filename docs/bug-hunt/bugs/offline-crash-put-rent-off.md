If the server crashed just after you joined, before it had noted the day again, your rent
could be put off for weeks. Now the day is noted the moment you join.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: A crash just after joining could put rent off for weeks
Page: money

## What was broken

```diff
@@ AwayModel.cpp @@
- FCameBack Joined(… FSec Now, bool bDealers)
  …
- Away.SeenAt = Now;
```

`Joined` runs when a member logs in. It noted the time, in `SeenAt`, but not the in-game day, in `SeenDay`, because nobody gave it the day. After a crash the server takes `SeenAt` and `SeenDay` as the moment you left. So it had a new time with an old day, and thought you left weeks before you did. The rent was then pushed along by all those weeks.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ FCameBack Joined(… FSec Now, int Day, bool bDealers)
  …
+ Beat(Away, Now, Day);
```

`Joined` now takes the day, `int Day` (an `int` is a whole number). It hands it to `Beat`, the function that notes "the server is up, and this is the time and the day". The two are always written together, so one can't be older than the other.
