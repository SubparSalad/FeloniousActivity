Time you spent away counted toward the ten police-free minutes before an arrest, so police
could come sooner than they should after you got back. Now only your time on counts.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: Time away used up the police-free minutes before an arrest
Page: police

## What was broken

```diff
@@ AwayModel.cpp @@
- if (Held.SuspectBackAt > 0)
- Held.SuspectSpent += Since(Held.SuspectBackAt, Now);
```

`SuspectSpent` was how much of the police-free time the suspect had used. When the server noticed they were gone, it added everything from the start of their visit up to `Now`, the moment it noticed. `+=` means "add to what is there". If it noticed late, the time they had already been away was added too.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ for (FHeld& Held : Away.Held)
+ TargetGone(Held, Now);
  …
+ Held.SeenAt = 0; // they left since the last tick: …
```

The first two lines run at the moment the last member leaves. `for` goes through every warrant the server is holding, and `TargetGone` adds the time on up to that moment and no further. The last line is for a suspect who leaves while others stay on. `SeenAt = 0` means "not here", and nothing is added for the part nobody saw. The most this can lose is one tick, one small step of the server's clock.

A later review changed when an arrest starts waiting: its suspect now has to be gone 15 minutes first. The count begins at nothing then, and still only time on is added.
