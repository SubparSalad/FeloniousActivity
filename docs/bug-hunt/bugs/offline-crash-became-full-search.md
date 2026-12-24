If the server crashed and stayed off for more than a day, a search warrant that was waiting could be
served as a full search as soon as it came back, before anyone had a chance to log in. Now the
time the server was off doesn't count.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
Title: A long server crash could turn a waiting search into a full one
Page: police

## What was broken

```diff
@@ AwayModel.cpp @@
- void AfterLoad(FAway& Away, const FRules& Rules)
- if (!Rules.bEnabled || Away.Online <= 0)
```

`AfterLoad` runs when the server has started again and read its save. It was never told what time it was, so it couldn't know how long the server had been off. And with nobody marked as on, `return` left at once. A waiting search counts real seconds from the moment it was signed, so the hours the server was dead counted too, and the wait was over before anyone could log in.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ void AfterLoad(FAway& Away, const FRules& Rules, FSec Now)
+ const FSec Down = Away.SeenAt > 0 ? Since(Away.SeenAt, Now) : 0;
  …
+ Away.LeftAt = Away.LeftAt > 0 ? Later(Away.LeftAt, Down) : 0;
+ Away.VacationFrom = Away.VacationFrom > 0 ? Later(Away.VacationFrom, Down) : 0;
+ Away.VacationAgainAt = … Later(Away.VacationAgainAt, Down) : 0;
  …
+ Held.SignedAt = Later(Held.SignedAt, Down);
+ Held.GoneAt = Held.GoneAt > 0 ? Later(Held.GoneAt, Down) : 0;
```

Now it is given the server's clock. `Down` is how long ago the server was last up. Every saved moment is moved later by that much: when you left, your vacation, when each warrant was signed and, for an arrest, when its suspect was first seen gone. It is as if the clock had stopped with the server. The short form `a > 0 ? b : 0` means "if there is a time here, use b, otherwise keep nothing".

For this to work the server now notes the time on every tick, even with nobody on:

```diff
@@ AwayModel.cpp @@
+ Now = Clock(Now);
+ Away.SeenAt = Now;
```

A later review also changed what happens to anybody who was on when the server crashed:

```diff
@@ AwayModel.cpp @@
+ const bool bCutOff = Away.Online > 0;
  …
+ Away.VacationFrom = 0;
  …
+ Away.LeftAt = std::max<FSec>(Now - Seconds(Rules.OfflineAfterMinutes, 60), 1);
```

`bCutOff` is a yes-or-no value (a `bool`): was anybody on when the server stopped? If so, they count as away as soon as it is back. Somebody who logs out is treated as still there for 15 minutes, and can be raided live or robbed in that time. That isn't fair to somebody the server threw off. A vacation they had declared doesn't start either, because they didn't leave. It stays declared for when they do.
