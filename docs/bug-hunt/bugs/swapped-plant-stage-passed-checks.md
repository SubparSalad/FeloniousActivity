Some plant stages and harvest grades could be swapped in the code and still pass every check, though a seedling would then have been shown as a grown plant, or a harvest given the wrong grade. Every stage and grade is now compared with the growing model's own list, so a swap stops the build.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/230
Commit: baae4f4c167a
Title: Swapped plant stages or grades would have passed every check
Page: checks-and-scripts

## What was broken

```diff
@@ PlantDataRows.cpp @@
  static_assert(static_cast<uint8>(EPlantStage::Seed) == …);
! static_assert(static_cast<uint8>(EPlantStage::Flowering) == …);
! static_assert(static_cast<uint8>(EPlantStage::Dead) == …);
  static_assert(static_cast<uint8>(EProductGrade::Shake) == …);
! static_assert(static_cast<uint8>(EProductGrade::Exotic) == …);
```

Unreal has its own list of plant stages and harvest grades, and the growing model has another. The game copies a stage or a grade across as its number in the list, so both lists must be in the same order. `static_assert` is a check made while the program is being built. Only three of the seven stages and two of the five grades had one. Each orange line had checks missing right above it.

## What fixed it

```diff
@@ PlantDataRows.cpp @@
+ static_assert(static_cast<uint8>(EPlantStage::Seedling) == …);
+ static_assert(static_cast<uint8>(EPlantStage::Vegetative) == …);
  …
+ static_assert(static_cast<uint8>(EPlantStage::Ripe) == …);
+ static_assert(static_cast<uint8>(EPlantStage::Overripe) == …);
+ static_assert(static_cast<uint8>(EProductGrade::Mids) == …);
+ static_assert(static_cast<uint8>(EProductGrade::Good) == …);
+ static_assert(static_cast<uint8>(EProductGrade::Loud) == …);
```

Now every stage and grade has its own line, which says its number is the same in both lists. `static_cast<uint8>` is what turns a name from a list into that number. If somebody swaps two, the program won't build, and the error names the two lists that have to match.
