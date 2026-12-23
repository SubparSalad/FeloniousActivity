The bank's rules took a deposit or a cash payment of any size. A deposit so large that the total couldn't be counted made the balance wrap around, and a smaller amount that was still more than a save holds made a game that wouldn't load again. Now the bank, and each list it adds up, holds at most a million billion dollars, and a deposit or payment that would go past that is refused before anything changes. Money that comes back from court stops there too, and the rest comes back as cash. No honest game comes near it. This is the bank of the front businesses, which isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: 4c7f1200bc26, de09166a7e30
Title: A giant deposit could wrap the bank balance below zero
Page: money

## What was broken

```diff
@@ LaunderingModel.cpp @@
  EResult DepositCash(…)

-     if (Amount <= 0)

!     Money.Bank += Amount;
```

This is the part of the bank that takes a cash deposit. It turned away zero and amounts below zero, and no other amount. `+=` adds the amount to what is already there, and the computer only has so much room for one number. A total too big for that room can wrap around to far below zero. A total that still fit, but was more than a save accepts, was kept and then refused the next time the game was loaded.

## What fixed it

```diff
@@ LaunderingModel.h @@
+ inline constexpr FCents MostOnTheBooks = 1000 * MostInAWeek;

@@ LaunderingModel.cpp @@
+ if (Amount <= 0 || Money.Bank > MostOnTheBooks - Amount || …)
  {
      return EResult::BadAmount;
  }
```

`MostOnTheBooks` is the new ceiling, a million billion dollars. The check takes the amount away from the ceiling and compares that with the balance, because adding first is the very thing that breaks. `||` means "or", so any one of these reasons turns the amount away before anything changes. Cash payments, money drawn out of the bank and what a business pays in each week are held to the same ceiling, and a second change the same day did that for money coming back from court.
