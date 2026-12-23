Nerve measures how rattled you are, and 100 is the most there is. A damaged save holding more than that loaded without a word, and could leave you as rattled as it is possible to be. Now such a save is refused as damaged. Nerve is for demo version 2, which is not in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/137
Commit: 6f52f024ae5a
Title: A save with more Nerve than there can be loaded as good
Page: saves-damaged

## What was broken

```diff
@@ PlayerSaveSections.cpp @@
  auto& [Lasting, Jolt, JoltMinute] = Nerve;
! Fields.Amount(1, Lasting);
! Fields.Amount(2, Jolt);
@@ SaveRanges.txt @@
- player: Nerve.Lasting = 0 to 9.99999996e+11
- player: Nerve.Jolt = 0 to 9.99999996e+11
```

Nerve is saved in two parts, `Lasting`, which sleep eases, and `Jolt`, a fright that soon fades. `Fields.Amount` reads a number and asks only that it's a real one, not below zero and not absurdly large. The second file is a list the tests keep of what each saved number may be, and `9.99999996e+11` is a computer's way of writing nearly a trillion. The rules capped Nerve at 100 whenever they used it, which hid the odd number.

## What fixed it

```diff
@@ PlayerSaveSections.cpp @@
+ Fields.Check(Lasting <= NerveSim::MaxNerve && Jolt <= NerveSim::MaxNerve);
@@ SaveRanges.txt @@
+ player: Nerve.Lasting = 0 to 100
+ player: Nerve.Jolt = 0 to 100
```

`MaxNerve` is the game's own name for 100, `<=` means "no more than" and `&&` means "and", so both parts have to fit. Loading now holds Nerve to the same limit as the rules do. The tests try loading 100.5 and expect it to be turned down.
