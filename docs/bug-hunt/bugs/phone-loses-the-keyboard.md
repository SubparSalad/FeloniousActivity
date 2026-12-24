In the browser prototype, somebody playing by keyboard who picked up the phone with no order on the screen to answer ended up nowhere: no button had the keyboard, and Enter did nothing until they pressed Tab. The phone put the keyboard on its highlighted button, and then the only one was the hidden "Next text" button. Picking the phone up now puts the keyboard on a button that can be seen, and it stays on one when a page of the phone changes.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Commit: 31ea4c1e0a0a
Title: The phone lost the keyboard
Page: browser-controls

## What was broken

```diff
@@ phone.js @@
! <button class="btn primary putdown next-text" data-act="next" hidden></button>
! <button class="btn putdown" data-act="down">Put the phone down</button>
```

When a screen opens for somebody on a keyboard, the game puts the keyboard on the screen's highlighted button, marked `primary`, so that Enter presses it. It takes the first one it finds, whether it can be seen or not. The phone's only one was often "Next text", which is `hidden` until somebody else has written, and a hidden button can't take the keyboard. So nothing had it, and Enter did nothing.

## What fixed it

```diff
@@ phone.js @@
+ const best = ['[data-at="page"] .btn.primary', '[data-at="page"] .notice', '.next-text', '[data-act="down"]']
+   .map((selector) => root.querySelector(selector)).find((button) => button && usable(button));
+ if (best) best.focus({ preventScroll: true });
```

The phone now chooses for itself, from a list in order: an order to answer, a text to open, the next unread one, and last "Put the phone down", which is always there. `.map` looks each of them up and `.find` takes the first that `usable` says can be seen and pressed. It does the same after a button takes its own page away, such as Accept, which is replaced by the word "Accepted".
