The rival crew isn't in the game yet, but under its rules a regular who left might never come back, a deal you were keeping could break over sales from before you signed it, and reloading often enough put off the crew's next move for ever. Now regulars try you again in the end, old sales can't break the deal, and a move waits after loading only once.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/174
Commit: 963268beb5a2
Title: Regulars could leave for good, and reloading held off a rival
Page: people-and-words

## What was broken

```diff
@@ RivalModel.cpp @@
- if (Rivals.bFolded || (Tie.DaysAway >= Data.Rules.AwayDays && bBetter))
```

A regular who left came back if the crew went under, or after a while if you were now at least as reliable a seller as the crew (`bBetter`). `||` means "or" and `&&` means "and". You show you're reliable on visits, so with your regulars gone there might be nobody left to show.

```diff
@@ RivalModel.cpp @@
- Rivals.QuietUntil = std::max(Rivals.QuietUntil, Rivals.Minute + …);
```

This ran on every load, to give you a few quiet minutes before the crew's next move. `std::max` keeps the later of two times, so loading again before the quiet ran out pushed its end further away, every time.

```diff
@@ RivalModel.cpp @@
- const bool bOver = 100.f * SalesShareOfAll(Rivals, Data) > …
```

A deal lets you sell up to a set share of the neighborhood. This counted the last two weeks, including what you sold before you signed, so customers you had already given up could break it.

## What fixed it

```diff
@@ RivalModel.cpp @@
+ if (… || Tie.DaysAway >= Data.Rules.SecondChanceDays)
  …
+ if (… && !Next.bPutOff && Next.At < Quiet)
+ {
+     Next.At = Quiet;
+     Next.bPutOff = true;
+ }
  …
+ const bool bOver = 100.f * ShareUnderDeal(…) > …
```

After `SecondChanceDays`, which is 28 days, a regular tries you again whatever they've heard. A move due during the quiet time waits until it ends. `bPutOff` notes that it has, and `!` means "not", so it can't wait twice. The deal now counts days before you signed as no more than its limit. The same change also made anybody about to leave over bad visits say so first, had the crew offer a deal only when they'd sign it, and stopped a few tiny cheap bags from making your prices look low.
