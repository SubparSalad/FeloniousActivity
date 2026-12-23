On a phone 320 pixels wide with the largest text size, the Decline button on an order ran off the side of the
card. Now the two buttons stack when they don't fit side by side.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/246
Commit: eed34db33e75
Title: The Decline button ran off the side of the order card
Page: browser-controls

## What was broken

```diff
@@ style.css @@
! .pair {
!   display: grid;
!   grid-template-columns: 1fr 1fr;
!   gap: 8px;
! }
```

This file says how the page looks. `.pair` is a row of two buttons, such as Accept and Decline on an order. `grid` lays things out in columns, and `1fr 1fr` asks for two columns with an equal share each. A column like that won't get narrower than the longest word in it. With the largest text on a 320 pixel screen, the two columns needed more room than the card had, so Decline, in the second one, stuck out past the edge.

## What fixed it

```diff
@@ style.css @@
  .order .pair {
+   display: flex;
+   flex-wrap: wrap;
    margin-top: 10px;
  }

+ .order .pair .btn {
+   flex: 1 1 40%;
+ }
```

For the buttons on an order, the fix swaps the grid for `flex`, another way of laying things out in a row. `flex-wrap: wrap` lets a button move down to a new line when the row is full. The last rule starts each button at 40 percent of the row, or wider if its word needs it, and lets it grow into what is left. So the two sit side by side while they fit, and stack when they don't.
