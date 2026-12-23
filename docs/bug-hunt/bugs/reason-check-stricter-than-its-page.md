The data check refused a greyed reason longer than 24 letters, such as "Too damp to bag. The stems still bend", though the page on screen texts had measured room for 40. Now both say 40.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Commit: fe1552ccd9b4
Title: The data check refused reasons that fit on the screen
Page: checks-and-scripts

## What was broken

```diff
@@ check-data.py @@
! SCREEN_TEXT_FITS = {"Verb": 24, "Reason": 24, "Hint": 40, "Tip": 110}
```

This is a small table of the longest text each kind of screen row may have. A verb, such as *Pick up watering can*, sits on a narrow line and has room for 24 letters. A reason, the greyed line under it, has a wider line, and [its page](../../ui/screen-text.md#how-long-a-row-may-be) had measured 40. The table had the verb's number for both. Nobody noticed, because the longest reason until now was exactly 24 letters.

## What fixed it

```diff
@@ check-data.py @@
+ SCREEN_TEXT_FITS = {"Verb": 24, "Reason": 40, "Hint": 40, "Tip": 110}    # docs/ui/screen-text.md, "How long a row may be"
```

Only the number changed. The note after the `#` is for people, and Python skips it: it says where the numbers come from, so the next person can compare the two.
