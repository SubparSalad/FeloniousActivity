The court is meant to leave you your last $260, so that collecting a late bill doesn't cost you the rent. But it counted your bank money when working that out, then took the payment from your jar first, so the rent money could go while the bank stayed full. Now a collected payment comes from the bank first, then the stash, and from the jar last. This is what happens after an arrest, from stage 2, which isn't in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/170
Commit: 3647630558f0
Title: A late court bill could take the rent money out of the jar
Page: money

## What was broken

```diff
@@ CustodyModel.cpp @@
! const FCents Spare = Cash > Data.Rules.BrokeBelow ? Cash - … : 0;

@@ CaughtKeeps.cpp @@
! const FCents FromJar = std::clamp<FCents>(Has.Economy->Cash, 0, Amount);

-     PayFrom(Has, Now - std::max<FCents>(Purse, 0), OutSignals);
```

`Spare` is what the court may take, everything above $260 (`A ? B : C` picks B when A is true and C when it isn't). `Cash` there is all your money added together, bank included, so the bank counted toward the $260. The taking happened somewhere else, in `PayFrom`, which dips into the jar first, and the rent comes out of the jar. `std::clamp` holds a number between two limits, so `FromJar` is what the jar has, but no more than the amount. With plenty in the bank and little in the jar, a late payment came out of the rent.

## What fixed it

```diff
@@ CustodyModel.cpp @@
+ Custody.Collected += Taken;

@@ CaughtKeeps.cpp @@
+ const FCents FromBank = std::min(InBank(Has), Collected);
+ const FCents FromStash = std::min(InStash(Has), Collected - FromBank);
+ Hand(Has, Collected - FromBank - FromStash, FromStash, FromBank, OutSignals);
```

The court code now writes down what it collected, in `Collected`, so the paying code can tell it apart from money you hand over yourself. For that money, `std::min` picks the smaller of what the bank holds and what was collected, so the bank goes first. The stash covers what it can of the rest, and only what is still missing comes out of the jar. An automated test tries several mixes of jar, stash and bank.
