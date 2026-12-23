When Mom's and Plumber's phone calls moved to stage 3, the story checking script would have claimed that the letters written for those two could never play, and failed. Now their letters still count.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/171
Commit: 926ff8eb4633
Title: The story check would have rejected two finished letters
Page: checks-and-scripts

## What was broken

```diff
@@ caught_story.py @@
  def there(row: dict[str, str]) -> bool:
      return row["Release"] == STAGE
  …
  for who, row in rows_of(CALLS).items():
-     if there(row):
          …
          needed.append((speaker, "MailFrom", "Note", …))
```

This script checks the story told after an arrest. It lists every line the game can ask for on its own, outside a scene, and complains about any written one that isn't listed. `needed.append` adds a caller's letter to that list. `there(row)` asks whether a row's stage is the same as (`==`) stage 2, the one being built. So when a phone call moved to stage 3, its letter would drop off the list and look like a line with no way to play.

## What fixed it

```diff
@@ caught_story.py @@
+ WRITTEN_TO = "Stage3"       # and the last stage anything is written for: Mom and Plumber
  …
+     if row["WhatTheySay"] and order(row["Release"]) <= order(WRITTEN_TO):
```

`order` turns a stage's name into its place in line, so `<=` can ask whether a call arrives no later than stage 3. `row["WhatTheySay"]` is what's said on the call. Python treats empty text as "no", and `and` needs both sides to be "yes". So every call with words, up to stage 3, now asks for its letter.
