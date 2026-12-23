A place remembers whether it was bought with street money by the way it was bought, and one bought with street money sells for street money ([buying never washes money](../../world/README.md)). A row in the places table whose paper purchase took either kind of money would have taken cash from the jar and paid clean money back at the sale. No place in today's tables is like that, and the table check let such a row through. Now it refuses one: buying with papers has to ask for clean money and buying for cash for street money.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: 4c7f1200bc26
Title: A wrong table row could have turned street cash clean
Page: money

## What was broken

```diff
@@ PropertyModel.cpp @@
! Place->bStreetMoney = Out.Money == EMoney::Dirty;

@@ PropertyModel.h @@
! Route(Row.Buy, Where);
! Route(Row.BuyCash, Where);
```

When you buy a place, the game notes whether it was street money, and a later sale pays you back the same way. It goes by what the row in the places table asks for, not by where your cash really came from. `==` asks whether two things are the same, and a row that said "either" is not "dirty", so the place was noted as clean even if you paid from the jar. `Route` is the table check for each way of getting a place. It looked at things like the price, and never at which kind of money the way takes.

## What fixed it

```diff
@@ PropertyModel.h @@
+ Require(!Row.Buy.bActive || Row.Buy.Money == EMoney::Clean, …
+ Require(!Row.BuyCash.bActive || Row.BuyCash.Money == EMoney::Dirty, …
```

`Require` reports a mistake in the tables when what is in its first part isn't true. The first line reads "paper buying is switched off for this place, or it asks for clean money", with `!` meaning "not" and `||` meaning "or". The second does the same for cash and street money. The automated tests spoil a row on purpose to make sure the check speaks up.
