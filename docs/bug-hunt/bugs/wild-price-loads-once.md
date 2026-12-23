A damaged save with a wild price or a wild week at the laundromat loaded once, but the game then saved numbers it would not read back, so it never loaded again. Now a wild price is remembered and still loads, and a wild week is refused as damaged from the start.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/139
Commit: 83e492584bd7
Title: A damaged save with wild money loaded once and never again
Page: saves-damaged

## What was broken

```diff
@@ RegularsSave.cpp @@
- || !Limits::IsAmount(Regular.LastPaidPerGram)
@@ BankSaveSections.cpp @@
! Fields.Cents(1, RealSales);
! Fields.Cents(2, CashThroughTill);
! Fields.Cents(3, ExtraSupplies);
```

A regular remembers the price per gram they last paid. An order may cost as much as the most money a save can hold, but the loader let that memory be no bigger than a trillion cents. The laundromat closes its books every week, and extra supplies make room for four times their cost in sales. So a week with huge amounts loaded fine, then closed on books bigger than a save allows.

## What fixed it

```diff
@@ SaveLimits.h @@
+ inline bool IsCentsNumber(double Value) { … && Value <= static_cast<double>(HighestCents); }
@@ RegularsSave.cpp @@
+ || !Limits::IsCentsNumber(Regular.LastPaidPerGram)
@@ BankSaveSections.cpp @@
+ inline constexpr std::int64_t HighestInAWeek = Limits::HighestCents / 1000;
  …
+ Fields.Check(RealSales <= HighestInAWeek && CashThroughTill <= HighestInAWeek && ExtraSupplies <= HighestInAWeek);
```

The two fixes pull in opposite directions. The remembered price may now be as big as the most money a save can hold, using a new question, `IsCentsNumber`: a real number, not below zero and not past `HighestCents`. A week's sales, till money and extra supplies are now held to a thousandth of that, so even four times over they stay far below the limit. A memory about a price or a debt got the same wider room.
