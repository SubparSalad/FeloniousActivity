On a phone set to reduce motion, a caller drawn flat still slid out of the doorway when you sent them away, about 70 px to the side in two thirds of a second. That was the stand-in you see until the caller's moving pictures have come, or without a signal. The moving pictures held still, and so did everything else. The slide (`.caller-off` in `web/style.css`) was missing from the list of movements that calm mode switches off. With Camera movement on Reduced the stand-in is now gone at once. Watched in Chromium, with the real style sheet, before and after.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/411
Commit: 97954c3a3695
Title: A caller sent away still slid with camera movement reduced
Page: browser-controls

## What was broken

```diff
@@ Tools/prototype/web/style.css @@
  .caller-off {
    animation: leave 0.65s ease-in 1 forwards;
  }
```

These lines are still there; what was missing is a second rule for calm mode. A style sheet is a list of rules: which things on the page they're for, then how those things look or move. `.caller-off` is the stand-in's drawing once you've sent the caller away, and `animation: leave …` moves it 70 px sideways while it fades out.

Choosing Reduced camera movement, which a phone set to reduce motion starts on, puts the word `calm` on the whole page. Rules that start `:root.calm` then apply, and there is a list of them that switch movements off. The slide into the doorway (`.caller`) was on that list. The slide out wasn't.

## What fixed it

```diff
@@ Tools/prototype/web/style.css @@
+ :root.calm .caller-off {
+   animation: none;
+   opacity: 0;
+ }
```

The new rule needs both lines. The fade is part of the movement, so `animation: none` alone would stop the slide and also the fade, leaving the caller standing in the doorway until the game took the drawing away. `opacity` is how solid something looks, from 1 (all there) to 0 (unseen), so `opacity: 0` hides them at once instead. It wins over the older rule because its name is more exact.
