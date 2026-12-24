If the server crashed just after you joined, before it had noted the day again, your rent
could be put off for weeks. Now the day is noted the moment you join.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
Title: A crash just after joining could put rent off for weeks
Page: money

## What was broken

```diff
@@ AwayModel.cpp @@
- FCameBack Joined(… FSec Now, bool bDealers)
  …
- Away.SeenAt = Now;
```

`Joined` runs when a member logs in. It noted the time, in `SeenAt`, but not the in-game day, in `SeenDay`, because nobody gave it the day. After a crash, whoever was on counts as having left, and `SeenDay` is taken as the day they left. So the server had a new time with an old day, and thought you left weeks before you did. The rent, which was moved according to that day, was then pushed along by all those weeks.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ FCameBack Joined(… FSec Now, int Day, bool bDealers)
  …
+ Beat(Away, Now, Day);
```

`Joined` now takes the day, `int Day` (an `int` is a whole number). It hands it to `Beat`, the function that notes "the server is up, and this is the time and the day". The two are always written together, so one can't be older than the other.

The way rent is moved has been rewritten since. How far it moves is now measured on the crew's own game clock. The day you left still has to be right, because it decides which rent was already late then:

```diff
@@ AwayModel.cpp @@
+ bWaited[Index] = Back.LeftDay <= 0 || Economy.Bills[Index].NextDueDay >= Back.LeftDay;
```

`LeftDay` is the day you left. `>=` means "is at least" and `||` means "or". A bill due on that day or later wasn't late yet, so it waits for you. With a day weeks too old, rent you really had left unpaid would look as if it wasn't late.
