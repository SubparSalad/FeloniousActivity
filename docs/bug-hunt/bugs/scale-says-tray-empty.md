If you stepped away from the scale in the browser prototype with all your buds on the pan, or used up one tray while another was still full, the scale said "Nothing left on the tray" and wouldn't open. Now it opens as long as there are buds on the pan or on any tray on the table.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: The scale wouldn't open while there were still buds
Page: browser-controls

## What was broken

```diff
@@ Game.cpp @@
  std::string FGame::WhyNotWeigh() const
  {
!   const FTray* Tray = TrayInUse();
    …
!   return LooseGrams(*Tray) > 0.f ? "" : "TrayEmpty";
  }
```

This function, a named piece of code, answers one question: why can't you use the scale right now? An empty answer, `""`, means you can. It looked only at the one tray the scale takes from (`TrayInUse`), and only at the buds still lying on it, not the ones on the pan. With every bud on the pan, or that one tray used up, the answer was `TrayEmpty`, which the screen shows as "Nothing left on the tray". Opening the scale asked this same question, so you couldn't get back to your buds or switch to the other tray.

## What fixed it

```diff
@@ Game.cpp @@
  std::string FGame::WhyNotWeigh() const
  {
+   const bool bBuds = R.Pan.TrueGrams > 0.f
+     || std::any_of(… Tray.bOnTable && LooseGrams(Tray) > 0.f; });
+   return bBuds ? "" : WhyNotAdd();
  }

+ std::string FGame::WhyNotAdd() const
```

The game now asks a wider question first. `bBuds` is a yes or no: is anything on the pan, or (`||`) is there a tray on the table with loose buds on it? `std::any_of` goes through the trays looking for one. If the answer is yes, the scale opens, and if not, `WhyNotAdd` gives the reason. That is the old one-tray check under a new name, and pressing Add still asks it directly, because adding from an empty tray should be refused.
