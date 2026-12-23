The handover took a bag's weight and grade from whatever called it, so a light bag could have passed as full, or a modified game could have passed a gram off as an eighth. A price or cash amount that wasn't a real number could set the price or the cash to something nobody asked for. Now the server reads the sealed bag's true weight and grade itself, and an impossible number is refused.

Found: 2026-12-21
Fixed: 2026-12-21
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/40
Commit: 26ddb8dc31b7
Title: A light bag could be sold as a full one
Page: growing

## What was broken

```diff
@@ EconomyComponent.cpp @@
- EEconomyOfferResult UEconomyComponent::OfferBag(int32 OrderId, float Grams, EProductGrade Grade)

-     Bag.Grams = Grams;
-     Bag.Grade = static_cast<PlantSim::EGrade>(Grade);
```

This is the handover, where a bag is offered to the customer at the door. The weight (`Grams`) and the grade were handed in by whatever called it, and the code believed them without looking at the bag the player holds. So if the numbers came from a player's game, a changed game could sell a gram as an eighth. If they came from the scale, a bag it read high could pass as full.

```diff
@@ EconomyComponent.cpp @@
- const EconomySim::FCents Set = … EconomyRows::ToCents(PricePerGramUSD));

- Model.Cash = FMath::Max<int64>(0, EconomyRows::ToCents(CashUSD));
```

Money is kept in whole cents, and `ToCents` turned dollars into cents without asking what it had been given. Computers have special values for "not a number" and infinity, and C++ makes no promise about what whole number comes out of one.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ FBag BagForSale(const CraftSim::FBag& Sealed)

+     Bag.Grams = Sealed.TrueGrams;
+     Bag.Grade = Sealed.Quality.Grade;

+ if (!std::isfinite(Dollars) || std::fabs(Dollars) > MaxDollars)
+ {
+     return false;
+ }
```

The handover now takes the server's own sealed bag, and `BagForSale` reads what is really in it (`TrueGrams`) and the grade it was sealed with, whatever the scale showed. The old way of passing in a weight stays only as `DebugOfferBag`, a test tool that gameplay doesn't call. `isfinite` is false for "not a number" and infinity, `!` means "not" and `||` means "or". So those, and absurdly large amounts, are turned away, and the price or the jar stays as it was. The automated tests check that a one gram bag can't be sold as an eighth.
