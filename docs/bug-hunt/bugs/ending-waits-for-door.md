The written rules for endings, which can't be played yet, had gaps. An ending could hang on a door you never opened, a police raid could get tangled up with it, and money earned after the last day could still count towards moving. Now an ending waits for you, you only get one, and the jar is counted as the last day ends.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/164
Commit: 27cff0b9c8d1
Title: An ending could depend on a door you never opened
Page: door-and-phone

## What was broken

```diff
@@ Story/README.md @@
- …When one starts, every other visit and order is called off. The four end scenes at the door start from these events,…
```

This is from the guide that says how endings must work, which the game's code will have to follow. Some ending scenes play at your front door, and nothing said what happens if you never open it. Nothing said to stop the clock or the heat, which is how much the police have noticed, or to look for a raid already due that morning.

```diff
@@ Tokens.csv @@
- Cash,What's in the jar.,the economy
```

A token is a blank in a sentence that the game fills in. One ending's card used `{Cash}`, which is whatever is in the jar right now. If your last rent was late you played on for a few more days, and money from those days still counted towards moving. The story had told you it was the jar on the last day that mattered.

## What fixed it

```diff
@@ Story/README.md @@
+ **An ending waits for the player.** This game teaches people not to open the door, so an ending can't depend on it.…
+ …The clock stops, and with it the plant, the rent, the orders and the heat,…
```

A visitor at the door now keeps knocking, and after the third time talks through the closed door. Once an ending starts, time stops and nothing else can happen. A morning with a police raid already on its way no longer starts a different ending first.

```diff
@@ Tokens.csv @@
+ JarAtEnd,"What was left in the jar when the last day ended, after any rent.",CashAtEnd in the economy's day ledger
```

The new token, `{JarAtEnd}`, reads a number that the game's money rules already write down as each day ends. The ending is now judged on that same number, so the card shows what you were judged on. The same change gave one ending a last moment of its own, and taught the story checking script to catch a run that could get two endings.
