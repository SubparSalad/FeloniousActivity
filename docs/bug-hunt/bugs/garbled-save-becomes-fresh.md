A save with garbled or misplaced data in it could load without a word, as if parts of it were new: a cash jar back at a new game's money, or an empty pot or tray. Now the game refuses such a save with a message and leaves it as it is.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/91
Commit: d7bada0e4ecc
Title: A garbled save could load as a brand new cash jar or an empty pot
Page: saves-damaged

## What was broken

```diff
@@ EconomySaveSections.cpp @@
- Money.ReadInt64(MoneyField::Minute, Economy.Minute);
- Money.ReadInt64(MoneyField::Cash, Economy.Cash);
```

To load your money, the game builds a brand new economy and writes your saved numbers over it. `ReadInt64` answers true if it found the number and false if not, and these lines threw the answer away. So when the cash part of the save held something else, the jar kept a new game's money and nothing was said. The pot and the tray threw away their answers the same way and loaded as empty.

```diff
@@ EconomySaveSections.cpp @@
  FFieldReader Object;
- if (!In.ReadObject(Tag, Object))
  {
      return true; // not saved: keeps its fresh value
  }
```

This reads one day's totals. `!` means "not", so the code took a "no" from `ReadObject` to mean the day had never been saved. It also said no when the value was there but was the wrong kind of thing. And when the contents were garbled it said yes and handed back an empty result, which nothing checked. Either way the day started over.

## What fixed it

```diff
@@ EconomySaveSections.cpp @@
+ const bool bIsMoney = Money.ReadInt64(MoneyField::Minute, Economy.Minute) && Money.ReadInt64(MoneyField::Cash, Economy.Cash);
  …
+ if (!bIsMoney || !Limits::IsMinute(Economy.Minute) || …
  {
      OutProblem = "The cash jar in the save is damaged.";
      return false;
  }
```

The answers are kept now. `&&` means "and", so `bIsMoney` is true only when both numbers are really there. Every save has them, so without them these bytes are not a cash jar, and loading is refused.

```diff
@@ EconomySaveSections.cpp @@
+ if (!In.Has(Tag))
  {
      return true; // not saved: keeps its fresh value
  }
+ FFieldReader Object;
+ if (!In.ReadObject(Tag, Object) || !Object.IsValid())
+ {
+     return false;
+ }
```

`Has` asks only whether the value is there at all. A day that is truly missing still starts fresh. `||` means "or", so a day that is there is now refused if it can't be read or is garbled. Customers, orders, bills, regulars and the scale got checks like these.
