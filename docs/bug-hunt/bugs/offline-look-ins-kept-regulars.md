Looking in for a moment every few days, without selling anything, kept every regular customer,
because the three days they wait started over each time. Now looking in doesn't start them over.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: Looking in without selling kept every regular
Page: money

## What was broken

```diff
@@ AwayModel.cpp @@
- const FSec Unserved = Absence.Away - (bDealers ? Absence.Business : 0);
```

Regular customers wait three days without being served, then start going to rivals. This line worked out how long they had gone unserved from the absence that just ended, and nothing earlier. Six absences of two days each were six short waits, none long enough to lose anybody.

## What fixed it

```diff
@@ AwayModel.h @@
+ FSec Unserved = 0; …
@@ AwayModel.cpp @@
+ Away.Unserved = std::min((bServed ? 0 : …) + Absence.Away - …,
  …
+ void ServedRegulars(FAway& Away)
+ Away.Unserved = 0;
```

`Unserved` is now kept with the crew and saved, so it grows from one absence to the next. It goes back to 0 when dealers you left behind serve the regulars, or when you sell to one, which is what `ServedRegulars` is for. Logging in alone doesn't touch it. A new small function, `Drift`, turns that total into the share of regulars who have gone.
