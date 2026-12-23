The end-of-day card could say "Money in. Nothing went wrong." right above "Customers lost: 1", because any
sale after the first day made it a good day. Now a day with both sales and a lost customer has its own line,
which says that somebody left without any.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: fce2af0a5b5b
Title: "Nothing went wrong" above a lost customer
Page: people-and-words

## What was broken

```diff
@@ DayModel.cpp @@
  if (Day.BagsSold > 0 && (Day.Day > 1 || bNoPlant))
  {
-     return EMoneyLine::GoodDay;
```

This picks the line about money. `Day.BagsSold > 0` asks whether anything sold, and that was all it took to call
the day good. The same record of the day also counts `CustomersLost`, and nothing here looked at it.

## What fixed it

```diff
@@ DayModel.cpp @@
+ return Day.CustomersLost > 0 ? EMoneyLine::MixedDay : EMoneyLine::GoodDay;
```

`a ? b : c` reads as "if `a`, then `b`, otherwise `c`". A day with sales and a lost customer is now a `MixedDay`,
which has words of its own in the dialogue table, and only a day that lost nobody is a `GoodDay`.
