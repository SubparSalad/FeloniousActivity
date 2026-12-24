Nadia wrote numbers as figures in the texts sent while you are away, and as words everywhere else. Those three texts use words now.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: Nadia wrote numbers two ways
Page: browser-controls

## What was broken

```diff
@@ DT_Barks.csv @@
- … I've finished a crossword in 11 minutes …
- … has been out for 4 days. …
- … closes at 9. I found this out at 9:04.…
```

These are the three rows `Nadia_WhileOut_01` to `03`. Part of how Nadia sounds is writing numbers out.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ … I've finished a crossword in eleven minutes …
+ … has been out for four days. …
+ … closes at nine. I found this out at four minutes past.…
```

The numbers are now words. The last line says "four minutes past" instead of repeating the hour.
