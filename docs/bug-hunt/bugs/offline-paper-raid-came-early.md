In the rules for while you're away, police could search an empty home on paper before that
search was due. Now it only happens once the wait is over.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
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

This is what the question asks now:

```diff
@@ AwayModel.cpp @@
+ bool SearchWaits(const FRules& Rules, const FAway& Away, …
  …
+ && Away.Online == 0 && Away.LeftAt > 0 && Since(Held.SignedAt, Now) >= …
```

`&&` means "and", so every part has to be true. Two of them: nobody is on, and a day has passed since the warrant was signed. A later review took out one more condition, that the crew no longer counted as on, because popping in every quarter of an hour could hold a search off for good. The change after that (commit 8faf36b54ed1) asks it again in one case only: somebody was home since the warrant began waiting and their ten minutes weren't up, so a dropped connection isn't treated as an empty home.
