The sticker book's new parents and generation were saved without saying the book was newer, so an older copy of the game would have opened it and written it back without them.

Found: 2026-12-24
Fixed: 2026-12-24
Where: saves
Title: An older copy would forget a cross's family
Page: saves-lost

## What was broken

```diff
@@ Stickers.cpp @@
- return SaveSim::FinishSection(StickersVersion, Out);
```

Every part of a save carries a version number. A game that meets a number higher than the one it knows refuses the save and leaves it alone. The book was still marked version 1 after it learned to hold a cross's parents, so an older copy read it happily, skipped what it didn't know and saved the book without it.

## What fixed it

```diff
@@ Stickers.cpp @@
+ const bool bFamily = std::any_of(Names.begin(), Names.end(), [](const FNamedProduct& Product) { return !Product.Parents.empty(); });
+ return SaveSim::FinishSection(bFamily ? StickersVersion : std::uint16_t(1), Out);
```

`any_of` asks whether any name in the book has parents. Only then is the book marked 2, which an older copy refuses. A book without a family is marked 1 and is saved exactly as before.
