On a phone 320 pixels wide with Text size on Large, the big clock on the phone's home page broke into two
lines at most times of day, and pushed Texts and Price under "Put the phone down". A tap on Price then put
the phone away. The time and the day at the top also ran together, as in "11:15 AMMonday". Now the clock
stays on one line, the day goes under the time where both don't fit, and on a short screen the home page
draws itself closer together, so Texts and Price stay in reach.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: 3f7c9a39068e
Title: Large text pushed Texts and Price under "Put the phone down"
Page: browser-controls

## What was broken

```diff
@@ style.css @@
  .phone-clock {
    margin: 18px 0 14px;
-   font-size: calc(46px * min(var(--ts), 1.3));
```

This sets the size of the big clock. `46px` grew with the Text size setting, but nothing asked how wide the
phone was. On a narrow one "12:35 PM" didn't fit, so the browser put "PM" on a second line. That extra line
was as tall as the two app buttons, so they slid down behind "Put the phone down".

```diff
@@ style.css @@
  .phone-status {
    display: flex;
!   justify-content: space-between;
```

The time and the day sit in one row, and `space-between` pushes them to its two ends. It only shares out
room that is left over. With none left over there was no gap at all, and nothing said the row could become two.

## What fixed it

```diff
@@ style.css @@
+   container-type: size; /* the home page below fits itself to the room there is */
  …
+   font-size: min(46px * min(var(--ts), 1.3), 18cqi);
  …
+   white-space: nowrap;
```

`container-type: size` lets the things inside a box ask how big that box is. `18cqi` is 18 hundredths of its
width, and `min` takes the smaller of the two sizes, so the clock grows with the text but never past the
phone. `nowrap` says a line of text may not break.

```diff
@@ style.css @@
+   flex-wrap: wrap;
    justify-content: space-between;
+   column-gap: 14px;
+   white-space: nowrap;
```

`flex-wrap: wrap` lets the day move to a row of its own, and `column-gap` keeps at least 14 pixels between
the two while they share one.

```diff
@@ style.css @@
+ @container (max-height: 19.5em) {
+   .phone-clock {
+     margin: 0 0 6px;
```

These rules only apply when the page inside the phone is short. `em` is the size of the text, so larger text
counts the same page as shorter. They take out space around the clock and the buttons.
