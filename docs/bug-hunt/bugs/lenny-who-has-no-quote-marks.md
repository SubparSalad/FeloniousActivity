One of Lenny's texts read "you no longer have to ask Lenny who", which looks broken. It now puts "Lenny who?" in quotation marks.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: A text from Lenny read as a broken sentence
Page: browser-controls

## What was broken

```diff
@@ DT_Barks.csv @@
! … "As someone you no longer have to ask Lenny who, may I suggest {OfferPrice}? - Lenny",1,,
```

Lenny means the question "Lenny who?", but nothing marked where the question began and ended.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ … "As someone you no longer have to ask ""Lenny who?"", may I suggest {OfferPrice}? - Lenny",1,,
```

In a CSV table, a cell with commas is wrapped in `"` marks. To put a real `"` inside such a cell you type it twice, so `""` shows on screen as one.
