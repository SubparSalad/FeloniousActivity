A card put the keyboard on its first button instead of its main one, so Enter on the end-of-day card quit to the title instead of waking up. Now a card starts on its main button.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 8a9b8d22eef3
Title: Enter on the end-of-day card quit instead of waking you up
Page: browser-controls

## What was broken

```diff
@@ main.js @@
- const focus = next.el.querySelector('.btn.primary, .btn');
  if (focus && lastInput === 'keyboard') focus.focus();
```

When a card opens for somebody using a keyboard, this code picks which button the keyboard starts on. `.btn.primary` means the highlighted button and `.btn` means any button. With a comma between them, `querySelector` takes whichever comes first on the card, whatever order the two are written in. On the end-of-day card, Save and quit comes before the highlighted Wake up, so Enter quit to the title.

## What fixed it

```diff
@@ main.js @@
+ const focus = next.el.querySelector('.btn.primary:not(:disabled)') || next.el.querySelector('.btn');
  if (focus && lastInput === 'keyboard') focus.focus();
```

Now the code asks twice. First it looks for the highlighted button, as long as that one isn't switched off. `||` means "or else", so only when the first search finds nothing does it settle for the first button of any kind.
