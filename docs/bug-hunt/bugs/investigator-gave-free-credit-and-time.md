The money investigator got three sums wrong. Paying a settlement or an accountant from old savings
still excused new unexplained money, any stay in a cell gave a waiting letter its full answer time
all over again, and one shop's padded books could cancel another shop's honest pay. All three are
fixed. The investigator is switched off until a later stage.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/252
Commit: 03938bb1822b
Title: The money investigator got three sums wrong
Page: money

## What was broken

```diff
@@ InvestigatorModel.cpp @@
! const FCents Covered = std::min(Paid, std::max<FCents>(0, Shown - Pay));
  …
- const int Days = File.Stage == EStage::Asking ? Data.Rules.AnswerDays : 0;
- const std::int64_t Back = LaunderingSim::StartOfDay(HomeDay) + … Days …
- File.DueMinute = std::max(File.DueMinute, Back);
  …
- const FCents Kept = Percent(Over, std::max(0.f, 100.f - MoneySetup.Laws.IncomeTaxPercent), false);
```

The first line decides how much new money to excuse because it went on the settlement or the accountant, at most the price, `Paid`. It never asked where the payment came from, so paying from old savings excused new money too. The next three run after a stay in a cell, and moved a waiting letter's date to a full answer time after you got home, however short the stay. The last is the padding taken off a day's pay. That pay is all your shops added together, so taking off more than the padded shop had paid in ate into the others.

## What fixed it

```diff
@@ InvestigatorModel.cpp @@
+ Paid = std::min(Paid, std::max<FCents>(0, Deposited - Money.Bank));
  …
+ const int Held = std::max(0, HomeDay - LaunderingSim::DayOf(File.Minute));
+ File.DueMinute += static_cast<std::int64_t>(Held) * MinutesPerDay;
  …
+ const FCents Earned = std::max<FCents>(0, Books.Profit - Books.Tax - Books.PaidToSeller);
+ const FCents Kept = std::min(Earned, Percent(Over, …
```

`Deposited` adds up the recent cash deposits made since the letter, and `Money.Bank` is what is left after paying. So only the part of the price that old savings couldn't cover is excused. `Held` counts the days away, and `+=` adds them to the date the letter already had. `Earned` is what that one shop really paid you, and `std::min` picks the smaller number, so a shop can't cancel more than its own pay. Nothing calls the part for a stay in a cell yet, which waits for stage 3.
