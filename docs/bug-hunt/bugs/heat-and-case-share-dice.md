Selling, heat and the case file rolled the same random numbers in the same order, so their luck came as a set: a run where the first regular texted early was also a run where the patrol came early. Heat and the case file now each have dice of their own. Neither is in the game yet, so no run changes.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/78
Commit: 4970008009e2
Title: Heat and the case file rolled the same dice as the selling
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
- Heat.RandomState = Seed;
```

```diff
@@ CaseModel.cpp @@
- Case.RandomState = Seed;
```

A computer doesn't roll real dice. Each part of the game keeps a number, its random state, and every roll does a sum with it that moves it on to the next one. `Seed` is the one number a new run starts from, and the selling code already started its dice there. These two lines started heat and the case file there as well, so all three got the same numbers in the same order.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ constexpr std::uint64_t HeatStream = 0xE7037ED1A0B428DBull;
  …
+ Heat.RandomState = Seed ^ HeatStream;
```

```diff
@@ CaseModel.cpp @@
+ constexpr std::uint64_t CaseStream = 0x8EBC6AF09C88C6E3ull;
  …
+ Case.RandomState = Seed ^ CaseStream;
```

`^` mixes two numbers into a third one. Heat and the case file now each mix the seed with a big fixed number of their own (`constexpr` means it never changes), so each starts somewhere else. The same seed still gives the same run. A new test checks that no two of the dice come within thousands of rolls of each other.
