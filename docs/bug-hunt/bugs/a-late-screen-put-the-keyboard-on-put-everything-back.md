Settings opened before its file had arrived put the keyboard on "Put everything back" once it did, so one more press of Enter reset every setting.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: Enter could put every setting back
Page: browser-controls

## What was broken

```diff
@@ later.js @@
- if (focused) made.el.querySelector('.btn')?.focus();
```

While a screen's file is still on its way, a small "Opening…" card stands in for it, and the keyboard sits on that card. When the real screen arrives, the keyboard has to move to a button on it. `querySelector('.btn')` picks the first button it finds, whatever it does. In Settings the first one is "Put everything back".

## What fixed it

```diff
@@ later.js @@
+ const buttons = [...made.el.querySelectorAll('.btn:not(:disabled)')].filter((button) => !button.closest('[hidden]'));
+ (buttons.find((button) => button.classList.contains('primary')) || buttons[0])?.focus();
```

Now it gathers every button that can be pressed, and takes the highlighted one (`primary`) when there is one, which in Settings is "Done". That is the same choice the game makes for a screen that was already there. Only when none is highlighted does it fall back to the first.
