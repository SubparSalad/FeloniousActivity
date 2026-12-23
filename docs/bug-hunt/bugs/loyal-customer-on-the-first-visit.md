Lenny could ask for a discount "for a loyal customer" on the very first visit, before buying anything. It
happened on 22 of 60 first visits. Now that line waits until Lenny's second knock, and a first visit only gets
a haggle line that makes sense from a stranger.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: fce2af0a5b5b
Title: Lenny asked for a loyalty discount on the first visit
Page: people-and-words

## What was broken

```diff
@@ DT_Barks.csv @@
- Lenny_Haggle_02,Lenny,Haggle,Door,{OfferPrice}? For a loyal customer? …
@@ Game.cpp @@
- if (Row.Speaker == Speaker && Row.Situation == Situation)
```

The first line is a row of the dialogue table. Its third column, `Haggle`, says when it can be said. The second
line is how the game picks: it takes every row with the right speaker and the right moment, and then one of
them at random. Nothing there asked how often the speaker had been, so both of Lenny's haggling lines were fair
game on day one.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ Lenny_Haggle_02,Lenny,Haggle_Again,Door,{OfferPrice}? For a loyal customer? …
@@ Game.cpp @@
+ bBeenBefore = bBeenBefore || (Setup().Customers[Index].Name == Speaker && R.Economy.Customers[Index].Visits > 1);
  …
+ if (Row.Speaker == Speaker && (Row.Situation == Situation || (bBeenBefore && Row.Situation == Situation + "_Again")))
```

The row now says `Haggle_Again`. `Visits` counts a customer's knocks, the one going on included, so `> 1` means
they have been here before. `||` means "or" and `&&` means "and": a row joins the pick when it is the plain
moment, or when the customer has been before and it is that moment with `_Again` on the end. It isn't written
for Lenny, so any line that only fits a returning customer can be marked the same way.
