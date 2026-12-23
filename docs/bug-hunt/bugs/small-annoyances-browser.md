In the browser prototype, a mouse click on the phone could do nothing if the clock moved at that moment, a quick double tap with large text could accept an order you hadn't read, and coming back to the page took you away from the scale or the phone. A keyboard also lost its place when the screen redrew. Those are fixed, and tapping the place you're already in now puts the phone down.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: A click could get lost and a double tap could accept an order
Page: browser-controls

## What was broken

```diff
@@ phone.js @@
- return `<p class="phone-clock">${ui.core.clockText(ui.view.clock.minute)}</p>
```

This starts the home page of the phone, with the time written straight into it. So every new minute, the whole home page was thrown away and built again, buttons and all. A mouse click only counts if the button you press down on is still there when you let go, so a click caught by a new minute did nothing.

```diff
@@ phone.js @@
  const { act } = button.dataset;
  …
  if (act === 'accept') {
    …
!   game.send(`accept ${button.dataset.id}`);
  }
! if (act === 'decline') game.send(`decline ${button.dataset.id}`);
```

This is the part of the phone that answers a press on a button. Opening a text scrolls to the bottom, where Accept and Decline are, and with large text one of them could end up under the finger that opened it. The marked lines send your answer, and nothing here asked how long the text had been open. So the second half of a quick double tap counted as your answer.

```diff
@@ cards.js @@
- wire(root, { resume: () => game.close(), … });
```

Leaving the page, say to answer a message, puts the pause screen on top of whatever you had open. This line says what its Resume button does, and `close` shuts every screen at once. So pressing Resume left you in the bare room, not at the scale or the phone.

## What fixed it

```diff
@@ phone.js @@
+ return `<p class="phone-clock" data-at="clock"></p>
  …
+ show('clock');
```

The page now leaves an empty spot for the time, and `show('clock')` writes the time into that spot afterwards. Only the time changes each minute, so the buttons stay where they are.

```diff
@@ phone.js @@
+ openedAt = performance.now();
  …
+ if (… && performance.now() - openedAt < DOUBLE_TAP_MS) return;
```

The phone now notes the moment a text is opened. For the next 400 milliseconds (`DOUBLE_TAP_MS`), less than half a second, a press on Accept or Decline is ignored: `return` leaves before the order is touched.

```diff
@@ cards.js @@
+ wire(root, { resume: () => game.back(), … });
```

`back` takes away only the top screen, so Resume puts you back at the scale or the phone. Two smaller fixes came with these: tapping the place you're already in puts the phone down, and a keyboard stays on its button or on the lamp when the screen redraws.
