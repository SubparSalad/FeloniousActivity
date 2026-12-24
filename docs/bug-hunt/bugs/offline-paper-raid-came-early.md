In the rules for while you're away, police could search an empty home on paper before that
search was due. Now it only happens once the wait is over.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 93aa05ce0911
Title: Police could search an empty home before the search was due
Page: police

## What was broken

```diff
@@ AwayModel.cpp @@
- || … || Away.bRaidedThisAbsence || Away.Online > 0 || …
- || !Found->bWaiting || … || How != OnEmptyHome(Rules, *Found))
```

`ServeWhileAway` carries out the search of an empty home. Before doing it, this long `if` lists the reasons to stop. `||` means "or", so any one of them is enough. It checked many things but never the time, so it went ahead even when the wait wasn't over.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ || !SearchWaits(Rules, Away, *Found, Now) || How != OnEmptyHome(…
```

`SearchWaits` is the same question `Step` asks before it says a search is due, and it includes "has it waited long enough". The `!` means "not": if the search isn't ready, stop. Asking one function in both places means the two can't disagree. `ServeWhileAway` is now also given `Now`, the server's clock, so it can ask.
