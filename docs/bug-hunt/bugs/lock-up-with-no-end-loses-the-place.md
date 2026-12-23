With a release day too far away to count (a sentence with no end, or a damaged number), a notice to leave kept its old date, and the place was taken while you were still locked up. Now the last day anybody can be locked up until is day 1,000,000, and the notice comes after it. Renting and buying places starts in stage 3, so this isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: 4c7f1200bc26
Title: A sentence with no end could cost you your place
Page: police

## What was broken

```diff
@@ PropertyModel.cpp @@
! Property.InsideUntilDay = std::max(Property.InsideUntilDay, HomeDay);
  …
  else if (Place.OutDay > 0)
  {
!     Place.OutDay = std::max(Place.OutDay, HomeDay + (…));
  }
```

`HomeDay` is the day you're due out, which the first line stores unchecked, and `OutDay` is the date on an eviction notice. While you're locked up the notice is moved to a while after `HomeDay`, and `std::max` keeps the later of the two dates. But an `int`, the kind of number used here, stops at about 2 billion. C++ makes no promise about what adding past that gives, and in practice it wraps round to about minus 2 billion. That date is earlier than any real one, so `std::max` kept the old date, and you lost the place on that day.

## What fixed it

```diff
@@ PropertyModel.h @@
+ inline constexpr int LastHomeDay = 1'000'000;
```

```diff
@@ PropertyModel.cpp @@
+ HomeDay = std::min(HomeDay, LastHomeDay); // a stay with no end is the last day there is, not a date that wraps around
```

`std::min` keeps the smaller of the two, so a release day is now never later than day 1,000,000 (the `'` marks only make the number easier to read). Adding a few weeks to that still fits easily, so the notice's date comes after you're due out. A new test locks somebody up with the biggest number an `int` can hold and checks that the place waits.
