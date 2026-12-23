The guide's rule that stops the lamp gliding to its place when the game starts switched itself off too early on a second player's PC, so their lamp could slide up from its lowest notch in the first second. The guide now keeps the rule on for the first two seconds on every PC. Not tried in Unreal.

Found: 2026-12-23
Fixed: 2026-12-23
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/235
Commit: 73decbb9a059
Title: A friend's lamp would have slid up as the game started
Page: guides-and-art

## What was broken

```diff
@@ docs/animation/README.md @@
- … Add a Boolean `bPlaced`, off, not replicated. While it's off, set the chain and the lamp straight to their place, turn it on, and play nothing.
```

The lamp hangs at one of several heights, called notches, and glides when somebody moves it. When the game starts it should be in its place already. `bPlaced` is a yes or no note for that: while it is off, the lamp jumps instead of gliding. This rule turned it on at the very first placing. On a second player's computer that happens before the host's notch has arrived, while the notch is still 0, the lowest. The real one came next, with the note already on, so the lamp glided up to it.

## What fixed it

```diff
@@ docs/animation/README.md @@
+ … While it's off, set the chain and the lamp straight to their place and play nothing. Turn it on from **Event BeginPlay**, on every PC, after a **Delay** of 2 seconds, and not inside `OnRep_Notch`: …
```

`bPlaced` is now turned on by a wait, not by the first placing. A **Delay** of 2 seconds holds back what comes after it for that long, so a notch that arrives in the first two seconds of the game still jumps straight to its place.
