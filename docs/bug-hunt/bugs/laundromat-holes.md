In the laundromat of stage 3, which isn't in the game yet, you could buy a second one on installments, and a week's page that added up when you wrote it still passed after more cash went through the till. The investigator could also turn up while you were locked up and couldn't answer. Now only one can be bought that way, a page that added up is trusted only while the till holds exactly what you wrote, and the investigator waits until you're home.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/195
Commit: 76593b03fba9
Title: Two loopholes let extra street money through the laundromat
Page: money

## What was broken

```diff
@@ LaunderingModel.cpp @@
      return EResult::NoSuchFront;
  }
! const FFrontType& Row = Setup.FrontTypes[static_cast<size_t>(Type)];
! const FCents Now = bOnTerms && … ? Row.DownPayment : Row.Price;
```

This is the purchase of a business, where `Now` is what you pay today. It checked that such a business exists and, further down, that the bank can pay, but never whether you already had one. On installments you pay only a small amount now, so each extra laundromat cost one down payment and gave your cash more room on the books.

```diff
@@ FrontModel.cpp @@
-     if (Shop.bPageWritten && Shop.bPageFits)
      {
!         Size = 0.f; // it was fine when you wrote it, …
```

`bPageFits` is a note made while you wrote the week's page, saying it added up then. When the week closed, that old note still let the page through, without looking at what had gone into the till since.

```diff
@@ FrontModel.cpp @@
-     if (Shop.Visit.Step == EVisitStep::Planned && Day >= Shop.Visit.LetterDay)
```

The investigator announces a visit by letter. This asked only whether the day for the letter had come, never where you were.

## What fixed it

```diff
@@ LaunderingModel.cpp @@
+ if (bOnTerms && std::any_of(Money.Fronts.begin(), Money.Fronts.end(), …
+ {
+     return EResult::AlreadyOwned;
+ }
```

`std::any_of` goes through a list and says whether any item passes a test, here whether you own this kind of business already. `&&` means "and", so this check stops a purchase only when it's on installments and you own one already. `return` leaves before any money moves. Paying the whole price still works.

```diff
@@ FrontModel.cpp @@
+ if (… && Here.Books->LastWeek.CashThroughTill == Shop.WrittenIn)
```

`CashThroughTill` is all the cash put through the till that week, and `WrittenIn` is what your page put there. When the week closes, the old note now counts only if the two are the same, and the seller's comment on the page goes by the till too.

```diff
@@ FrontModel.cpp @@
+ if (… && Day >= Shop.Visit.LetterDay && Day >= Fronts.AwayUntilDay)
```

`AwayUntilDay` is the day you get out, which the arrest code now passes on, and no letter goes out before it. A visit that was announced for a day you'll miss is put off, and one already under way goes on. The same change also makes a damaged save, where the shop's clock and the bank's disagree, go by the bank's.
