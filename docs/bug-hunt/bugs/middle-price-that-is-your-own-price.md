When a customer offered one dollar less than your price, "Meet in the middle" showed your own full price and called it a sure sale, right beside "Hold your price", which may lose them. Where customers push for less, that button now stays away when there is no middle, and you hold or let them have it.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: Meeting in the middle cost nothing when they were a dollar apart
Page: browser-controls

## What was broken

```diff
@@ parts/haggle.js @@
- hold + button('middle', 'Meet in the middle', money(caller.middleCents), 'a sure sale')
```

This line puts the two buttons on the card. `caller.middleCents` is the price half way between yours and theirs, rounded to whole dollars. Between $32 and $31 the half way point is $31.50, which rounds up to $32: your own price. The line never asked whether there was a middle at all, so it offered your full price with no risk.

## What fixed it

```diff
@@ parts/haggle.js @@
+ hold + (caller.push && caller.middleCents >= caller.askCents ? '' : button('middle', …))
```

`>=` means "the same or more". When the middle comes out at your own price, the `?` picks the empty text `''` in place of the button, so the card only shows the answers that differ.
