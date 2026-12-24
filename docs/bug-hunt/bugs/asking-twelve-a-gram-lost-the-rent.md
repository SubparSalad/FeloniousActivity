Asking $12 a gram, one dollar over the best price, could lose the second rent. Lenny, who buys the most, pays
at most $11, and he walked away from the door every single time. Now a regular who's asked too much says so
and names a price of their own, to take or leave.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/447
Commit: 2a588f38872d, 0f4076d3a2fd
Title: A price one dollar too high lost every sale to the biggest buyer
Page: money

## What was broken

```diff
@@ EconomyModel.cpp @@
- if (!Setup.Rules.bPriceFollowsScore || Usual <= 0 || Order->AskPrice > UsualBudLimit)
- {
-     Walk(Economy, Setup, *Order, ELine::TooExpensive, OutEvents);
-     return EOfferResult::WalkedAway;
- }
```

`AskPrice` is what you asked for the bag, and `UsualBudLimit` is the most this person ever pays for ordinary
bud. `||` means "or". So being one cent over their most was enough for `Walk`, which sends them off with
nothing sold. Ask $12 a gram and Lenny, whose most is $11, left at every knock. Nothing on screen made it
clear that one dollar less would have worked every time.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ const double MostAsk = static_cast<double>(std::max(Limit, UsualBudLimit))
+     * (1.0 + static_cast<double>(Setup.Haggle.Rules.NamesPriceUpToShare));
+ if (!(Setup.Haggle.Rules.NamesPriceUpToShare > 0.f) || static_cast<double>(Order->AskPrice) > MostAsk)
+ {
+     Walk(Economy, Setup, *Order, ELine::TooExpensive, OutEvents);
+     return EOfferResult::WalkedAway;
+ }
+ bAskedTooMuch = true;
```

`MostAsk` is how far you can go before they give up on you. `NamesPriceUpToShare` comes from
`DT_HaggleRules`, and at 1 it means double their most. Under that line the code carries on to the part that
makes a final offer. The offer is nine tenths of their usual price (`NamedPriceShare`), so asking high is
never the clever thing to do. The review also found that a bag weighed short kept its full price in that final
offer, so it now comes off by weight.
