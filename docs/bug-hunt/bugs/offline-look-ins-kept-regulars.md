Looking in for a moment every few days, without selling anything, kept every regular customer,
because the three days they wait started over each time. Now looking in doesn't start them over.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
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
+ const FSec Waited = std::clamp<FSec>(Away.Unserved, 0, Most);
+ const FSec WaitedOn = … (bServed ? Absence.Vacation : Absence.Away), Most);
+ double Kept = Remaining(Rules, WaitedOn) / Remaining(Rules, Waited); …
+ Away.Unserved = WaitedOn;
  …
+ void ServedRegulars(FAway& Away)
+ Away.Unserved = 0;
```

`Unserved` is now kept with the crew and saved, so it grows from one absence to the next, even a very short one. `Waited` is what it was, and `WaitedOn` adds this absence. `Remaining` says how many of every 100 regulars are still yours after a wait that long, so dividing one by the other gives the share who stay this time.

If dealers you left behind served the regulars (`bServed`), only vacation time is added, and the count starts again from when your businesses shut. It also goes back to 0 when you sell to a regular, which is what `ServedRegulars` is for. Logging in alone doesn't touch it.
