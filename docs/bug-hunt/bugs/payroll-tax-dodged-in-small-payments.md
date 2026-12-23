Wages paid through a front cost 8% tax on top, worked out on each payment and rounded to the nearest cent. On a payment of six cents that rounds to nothing, so a week's wages paid six cents at a time cost no tax at all. Now the tax on each payment is rounded up, and paying in pieces never costs less than paying at once. This is the crew of Update 2, which isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: f5e9ab28cf82
Title: Paying wages a few cents at a time cost no tax
Page: money

## What was broken

```diff
@@ CrewModel.cpp @@
  if (How == EPay::Payroll)
  {
-     OutTax = static_cast<FCents>(std::llround(static_cast<double>(OutPaid) * …
  }
```

This works out the tax on one payment, and `std::llround` rounds it to the nearest whole cent. 8% of six cents is under half a cent, which rounds down to nothing. Every payment was rounded on its own, so paying in tiny pieces repeated that over and over until a whole week's wages carried no tax.

## What fixed it

```diff
@@ CrewModel.cpp @@
+ const FCents Rate = …PayrollTaxPercent)) * 10000.0));
+ OutTax = OutPaid / 10000 * Rate + (OutPaid % 10000 * Rate + 9999) / 10000;
```

`Rate` is the tax in ten-thousandths, 800 for 8%, so the sum needs whole numbers only. Dividing whole numbers throws away the remainder, so adding 9999 before dividing by 10000 rounds any leftover up to a whole cent. `%` gives what is left after a division, and it is used here to split a huge payment so that no step grows too big. Six cents now carries one cent of tax.
