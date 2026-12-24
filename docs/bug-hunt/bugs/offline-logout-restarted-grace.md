Logging out and back in started the ten police-free minutes over, for an arrest or a search,
so you could keep putting police off. Now logging out doesn't start them again.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
Title: Logging out restarted the police-free minutes
Page: police

## What was broken

```diff
@@ AwayModel.cpp @@
- Away.BackAt = Now;
  …
- const FSec Here = bArrest ? … : Since(Away.BackAt, Now);
- return Here >= Seconds(Rules.LoginGraceMinutes, 60) ? …
```

After you log in, police wait a few minutes before they come. For a search, those minutes were measured from `BackAt`, the last time the crew came back from being away. Every new return wrote a new `BackAt`, so the wait began again. Arrests had already been given their own running total in an earlier fix, kept in a separate set of notes.

## What fixed it

```diff
@@ AwayModel.h @@
+ FSec SeenAt = 0; …
+ FSec TimeOn = 0; …
@@ AwayModel.cpp @@
+ void BeginWaiting(FHeld& Held)
+ if (!Held.bWaiting)
  …
+ Held.TimeOn = 0;
```

Each waiting warrant now keeps its own total, `TimeOn`: how long its target has been on since police began waiting. The target is the suspect for an arrest, and anybody in the crew for a search. `BeginWaiting` sets the total to 0 only once. The `!` means "not", so a warrant that is already waiting is left alone.

```diff
@@ AwayModel.cpp @@
+ Held.TimeOn = … + Since(Held.SeenAt, Now), MaxDays * SecondsPerDay);
  …
+ return Held.TimeOn >= Seconds(Rules.LoginGraceMinutes, 60) ? …
```

`Step` adds the time since it last saw the target, visit after visit. Police come when the total reaches the grace. Logging out keeps what you already used up.

A later review changed when an arrest starts waiting, which is when its total starts:

```diff
@@ AwayModel.h @@
+ FSec GoneAt = 0; …
@@ AwayModel.cpp @@
+ if (bArrest ? !bSuspectOnline && Since(Held.GoneAt, Now) >= … : !bCounted)
  …
  BeginWaiting(Held);
```

`a ? b : c` means "if a, ask b, otherwise ask c". A search still starts waiting once the crew counts as away. An arrest now waits to see that its suspect has been gone 15 minutes, counted from `GoneAt`. So a dropped connection doesn't win you ten police-free minutes, or bring police sooner. Nobody is arrested while they're gone, however briefly.
