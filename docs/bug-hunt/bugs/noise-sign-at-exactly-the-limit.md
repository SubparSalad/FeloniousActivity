Only noise louder than the night limit makes the neighbor knock on the wall, and the same noise adds heat. At exactly the limit she used to knock although no heat was added; now that gets neither. No machine is rated at the limit today (the nearest are 35 and 44 decibels), so nobody would have seen it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: a292514f526c
Title: A knock on the wall that came with no heat
Page: people-and-words

## What was broken

```diff
@@ HallwayModel.cpp @@
! && Value(Reaction.Trigger, Scene) >= Reaction.AtLeast
```

A sign is something a person does to show they noticed. This line asks whether there is enough to notice: `>=` means "this much or more". For noise, `AtLeast` is the night limit, 40 decibels. The heat rules ask a different question of the same number: they use `>`, which means "more than". So at exactly 40 the neighbor knocked on the wall, and the police heard nothing. The player was warned about heat they never got.

## What fixed it

```diff
@@ HallwayModel.cpp @@
+ bool IsEnough(ETrigger Trigger, float Noticed, float AtLeast)
+ {
+   return Trigger == ETrigger::Noise ? Noticed > AtLeast : Noticed >= AtLeast;
+ }
  …
+ && IsEnough(Reaction.Trigger, Value(Reaction.Trigger, Scene), Reaction.AtLeast)
```

`IsEnough` is a small new function, a named piece of code that answers one question. `a ? b : c` reads "if `a`, then `b`, otherwise `c`". Noise now has to be more than its number, as in the heat rules. Every other sign still shows at its number, because some sit exactly on a line that counts: the inspector writes at the very smell that fails you. Changing `>=` to `>` for all of them would have broken those.
