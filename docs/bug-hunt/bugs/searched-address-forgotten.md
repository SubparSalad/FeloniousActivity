If you lost a place to a debt or a long sentence, police forgot they had ever searched it, and buying a place you rented took your deposit off the price, so street money could end up in a clean purchase. Now police remember the address, and the deposit comes back in cash. These places belong to stage 3 and later updates, which aren't in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/176
Commit: c73af19c1e45
Title: Losing a place made police forget they had searched it
Page: police

## What was broken

```diff
@@ PropertyModel.cpp @@
  const int Row = Place.Row;
! Place = FPlace{};
  Place.Row = Row;
  …
- if (bRenting) // the landlord takes your deposit off the price
- {
-     Out.Now = std::max<FCents>(0, Out.Now - (Had->bHoles ? 0 : Had->Deposit));
- }
```

The first lines run when a place is taken from you. `FPlace{}` is a brand-new, empty record, so every note about the place was wiped, including `Searches`, the number of searches that found a grow there, so the next one counted as the first. Moving out on your own already kept that number, but this didn't. The last block took your old deposit off the price of buying (`Out.Now` is what you pay today). That price can ask for clean money, and the deposit may have been street money.

## What fixed it

```diff
@@ PropertyModel.cpp @@
+ const int Searches = Why == ELost::Search ? 0 : Place.Searches;
  Place = FPlace{};
  Place.Row = Row;
+ Place.Searches = Searches;
  …
+ Out.Back = bRenting && !Had->bHoles ? Had->Deposit : 0;
```

```diff
@@ PropertyMoney.cpp @@
+ TakeBack(Out.Back, EMoney::Dirty, Purse); // apart from the price, or a street deposit would come out clean
```

The count is now noted before the record is wiped and put back afterwards. `a ? b : c` means b if a is true and c if not, so when a search is what took the place, the count starts at zero as before. Buying now costs the full price, and unless the place has holes in it, the deposit comes back separately as street cash. The same change gives older saves their studio, counts a notice from the day you get home if you're let out early, and writes down that a booking has to put a notice on hold too, or it could run out in the cell.
