On the balance page, each "before the changes" step sat next to "now" numbers that came from far fewer games, so part of the gap between the two could be chance. Now both sides of every comparison come from the same number of games.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/138
Commit: 2f33561b7cbb
Title: The balance page compared 40 games with 16
Page: balance-tools

## What was broken

```diff
@@ page.html @@
  … now = LONG.results.now, same = LONG.results.same_games;

- const a = same[p.id], b = got[p.id];
```

The balance page lets you pick a change and shows each simulated player's numbers with it, with the "now" numbers underneath. Here `b` is the number with the change and `a` is "now". `same` holds "now" worked out from only 16 games, which fits a change you try out, since that plays 16. A "before the changes" step plays 40, but it was set beside `same` like everything else.

## What fixed it

```diff
@@ page.html @@
+ const a = (one.kind === "Step" ? now : same)[p.id], b = got[p.id]; // …
```

`? :` picks one of two things. If the change is one of those steps, the page takes `now`, which holds all 40 games. If it isn't, the page takes `same`, which holds 16. Each pair now comes from the same number of games.
