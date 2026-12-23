In the browser prototype, a thumb swiping up or down the page that landed on a slider moved the slider instead, so a volume or the price you were about to set could change by accident. Now the page scrolls and the slider stays where it was.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/120
Commit: 9e1bcf9664a6
Title: Scrolling with a thumb could move a slider
Page: browser-controls

## What was broken

```diff
@@ style.css @@
  input[type="range"] {
  …
-   touch-action: none;
  }
```

This styles the sliders in the browser version, such as the price on the phone and the volumes in Settings. `touch-action` says what the browser may do with a finger that lands here, besides working the slider, and `none` means nothing else. So a thumb on its way down the page that happened to start on a slider didn't scroll the page. It dragged the slider about instead.

## What fixed it

```diff
@@ style.css @@
  input[type="range"] {
  …
+   touch-action: pan-y;
  }
```

`pan-y` means that a swipe up or down, even one that starts on a slider, scrolls the page. The browser may still move the slider before it works out that you're scrolling, which is what the second half of the fix is for.

```diff
@@ dom.js @@
+ … 'pointerdown', … touched = … { input: target, value: target.value } …
+ document.addEventListener('pointercancel', () => {
+   if (touched && touched.input.value !== touched.value) {
+     touched.input.value = touched.value;
+     touched.input.dispatchEvent(new Event('input', { bubbles: true }));
```

The first line notes where a slider stood when your finger landed on it. `pointercancel` is the browser calling a touch off, as it does when the touch turns out to be a scroll. If the slider moved in the meantime, the old value is put back, and the last line tells the rest of the screen about it.
