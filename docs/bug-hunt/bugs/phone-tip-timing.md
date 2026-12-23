Phone tips aren't in the game yet, but under their rules one could come a day late, tell you to buy something you already had, or come from somebody who couldn't know. When another crew tried to win over one regular, three different regulars could each text that it had happened to them. Now a tip that can't wait comes within the hour. Every tip comes from somebody who could know, and none tells you to buy what you own.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/173
Commit: f91c28dfbdb9
Title: Phone tips could come a day late, or not be true
Page: people-and-words

## What was broken

```diff
@@ phone.py @@
- if item["OnlyIf"] != "None" and item["OnlyIf"] not in true:
      return False
  …
- since = happened.get((item["ReactsTo"], item["Trigger"]))
- return since is not None and 0 <= day - since - …
```

This script picks a day's messages the way the game is meant to. These lines ask whether a message can come: whether the story has got far enough, and whether the thing it answers happened lately. `is not None` means "there is something there". Nothing asked who it happened to, or what you already owned. So Lenny could tell you to buy a filter you had, and several regulars could report the same offer as their own.

```diff
@@ phone.md @@
- The server picks each morning, once, for everybody.
```

This sentence in the design page is the rule the game will be built from. Picking only in the morning meant that anything happening later in the day had to wait for the next one.

## What fixed it

```diff
@@ phone.py @@
+ if item["Who"] == "Them":
+     return what.who == item["Contact"]
+ if item["Who"] == "CameByToday":
+     return item["Contact"] not in player.stayed_away
  …
+ if item["OnlyIf"] … or item["Unless"] in player.owns:
      return False
```

Each message now has a rule for whether its sender could know (`Who`), and can name a thing that makes it pointless once you own it (`Unless`). `return` hands back an answer, and `==` asks whether two things are the same. `Them` means it happened to the sender, and `CameByToday` means they were at your door that day.

```diff
@@ phone.md @@
+ **During the day,** when something happens … send that one within the hour. …
```

Something that can't wait now skips the morning queue. The same change also made the data check refuse phone numbers and web addresses that somebody real could answer, such as a number written with dots.
