The long game, the script that plays eleven months to see whether the numbers are fair, showed the bank everything a front paid its owner, without taking off the soap the owner had bought. That was about a fifth more pay than the game itself would count. Now the bank is shown the pay less the soap.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/208
Commit: 73a40a9a166e
Title: The long game showed the bank too much pay
Page: balance-tools

## What was broken

```diff
@@ LongGame.cpp @@
  if (Event.Type == LaunderingSim::EEventType::BooksClosed)
  {
-     PropertySim::RecordPay(Property, World.Property.Data, Event.Amount);
```

A front is a business the player owns, and it closes its books every week. `BooksClosed` is the message that says so, and its `Amount` is all that the front paid its owner. `RecordPay` tells the bank what to count as pay, which matters for a mortgage. The long game passed on `Amount` as it was, though part of it only made up for extra soap the owner had already paid for.

## What fixed it

```diff
@@ LongGame.cpp @@
+ // What the bank counts is the pay less the soap the owner bought, …
+ PropertySim::RecordPay(…, LaunderingSim::CleanPay(Money.Fronts[…].LastWeek));
```

`CleanPay` is the game's own sum for this: what the front paid, less the extra soap in that week's books, and never below zero. The long game now uses it, so it counts pay the way the game's rules say to.
