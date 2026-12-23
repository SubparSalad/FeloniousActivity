The written rules for endings, which can't be played yet, had gaps. An ending could hang on a door you never opened, a police raid could get tangled up with it, and money earned after the last day could still count towards moving. Now an ending waits for you, you only get one, and the jar is counted as the last day ends.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/164
Commit: 27cff0b9c8d1
Title: An ending could depend on a door you never opened
Page: people-and-words

## What was broken

```diff
@@ Story/README.md @@
- 3. `Demo.Ending.MoveUp`: …and the jar holds `MovingUpSavingsUSD` or more.
  …
- …When one starts, every other visit and order is called off. The four end scenes at the door start from these events,…
```

This is from the guide that says how endings must work, which the game's code will have to follow. The first line judged moving up by the jar as it was on the morning of the choice. If your last rent was late you would play on for a few more days, and money from those days would count too. Some ending scenes play at your front door, and the guide never said what happens if you never open it. Nor did it say to stop the clock or the heat, which is how much suspicion you've drawn, or to look for a raid already due that morning.

```diff
@@ Tokens.csv @@
- Cash,What's in the jar.,the economy
```

A token is a blank in a sentence that the game fills in. One ending's card used `{Cash}`, which is whatever is in the jar right now. Yet the story itself says that what counts is the jar when the last day ends.

## What fixed it

```diff
@@ Story/README.md @@
+ 1. **None today:** the heat model picked the raid this morning …
  …
+ …The clock stops, and with it the plant, the rent, the orders and the heat,…
+ **An ending waits for the player.** This game teaches people not to open the door, so an ending can't depend on it.…
```

A morning with a police raid already on its way no longer starts a different ending first. Once an ending starts, time stops and nothing else can happen. In an ending scene at your door, the visitor now keeps knocking, and after the third time talks through the closed door.

```diff
@@ Tokens.csv @@
+ JarAtEnd,"What was left in the jar when the last day ended, after any rent.",CashAtEnd in the economy's day ledger
```

The new token, `{JarAtEnd}`, reads a number that the game's money rules already write down as each day ends. The ending is now judged on that same number, so the card shows what you were judged on. The same change gave one ending a last moment of its own, and taught the story checking script to catch a run that could get two endings.
