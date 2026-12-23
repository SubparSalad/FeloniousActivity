Takings a front business declared that it could never have earned still counted as honest pay, so
padding the books also hid spending from the money investigator. Only takings the business could
have earned count now. The investigator is switched off until a later stage.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/252
Commit: 6d7f81edf72c
Title: Padded takings hid spending from the money investigator
Page: money

## What was broken

```diff
@@ InvestigatorModel.cpp @@
  ReadNew(Money.Salary, File.PayRead, …
  {
    …
!   Line.Pay = AddUp(Line.Pay, Entry.Amount);
  });
```

The investigator keeps a line for each day, with the money you were seen to spend or bank, and the honest pay that explains it. This adds what your front businesses paid you to the pay side. A front's books can declare sales it never made, if you put extra cash through the till, and that was paid out to you too. Nothing here asked whether the business could have earned that much, so the padding explained your spending like real pay.

## What fixed it

```diff
@@ InvestigatorModel.cpp @@
+ for (const LaunderingSim::FFront& Front : Money.Fronts)
  …
+ const FCents Over = std::max<FCents>(0, Books.Reported - Books.Believable);
+ const FCents Kept = Percent(Over, std::max(0.f, 100.f - MoneySetup.Laws.IncomeTaxPercent), false);
  …
+ Line.Pay = std::max<FCents>(0, Line.Pay - Kept);
```

`for` goes through your fronts one at a time and reads each one's last week of books. `Reported` is what the books declared and `Believable` is the most the business could have taken, so `Over` is the padding. `Kept` is what is left of it after income tax, and that now comes off the day's honest pay. `std::max` with a 0 stops a number going below nothing. An automated test puts far more cash through a laundromat than it could earn, buys cars, and checks that a letter still comes.
