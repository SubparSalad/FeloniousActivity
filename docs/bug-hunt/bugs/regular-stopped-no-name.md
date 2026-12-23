When a regular stopped texting, the playtest log wrote it down as a nameless "Selling.Event" with a number, so whoever read the log had to work out what had happened. Now the log calls it "Regular.Stopped".

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/94
Commit: 54178c55deb3
Title: A regular who stopped texting had no name in the playtest log
Page: balance-tools

## What was broken

```diff
@@ SessionLog.cpp @@
  case EType::Remembered: return "Regular.Remembered";
! default: return nullptr;
```

This part gives everything that happens while selling a name for the log. `switch` picks the `case` that matches, and `default` catches whatever has none, here with `nullptr`, which means no name. A regular going quiet was a new kind of thing to happen, and it had no `case`.

```diff
@@ SessionLogTests.cpp @@
- const int Known = static_cast<int>(EconomySim::EEventType::Remembered) + 1;
```

A test was there to catch a kind with no name. It counted the kinds up to `Remembered`, which used to be the newest, so it never looked at the one added after it.

## What fixed it

```diff
@@ SessionLog.cpp @@
+ case EType::StoppedTexting: return "Regular.Stopped";
```

```diff
@@ SessionLogTests.cpp @@
+ #pragma GCC diagnostic error "-Wswitch"

+ const int Known = static_cast<int>(LastSellingEvent()) + 1;
```

The new kind has a `case` now. The test no longer names the newest kind by hand. It asks a small function that lists every kind, and the `#pragma` line tells the compiler to refuse to build while one is missing from that list. The next new kind can't slip past.
