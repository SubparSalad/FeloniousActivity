Leaving the page in the middle of "Hold to seal" lets go of the bag. It used to be sealed anyway when you came back, at whatever weight was on the pan, though you had let go long before the ring was full. A sealed bag can't be opened again, so a light one was lost. Escape during the hold had the same fault. The phone was imitated in a browser for this; it hasn't been tried on a real one.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: The bag sealed itself while you were away
Page: browser-controls

## What was broken

```diff
@@ dom.js @@
! const start = performance.now();
  const step = () => {
-   if (button.closest('[inert]')) { stop(); return; } // something came up over the button
    const share = (performance.now() - start) / length;
```

`step` runs for every picture the screen draws, and fills the ring by how long ago you pressed. A browser draws nothing while its page is hidden, so `step` stops, but the clock doesn't. The finger's "I let go" went to the other app and never got here. Back on the page the next `step` found that a minute had gone by, so the ring was full, and the bag was sealed.

There was a check for a card on top of the button: `inert` marks things that can't be used for now. But opening the pause card takes the whole scale off the page, and a button that isn't on the page has nothing marked `inert` around it.

## What fixed it

```diff
@@ dom.js @@
+ const ends = [[button, 'pointerup'], [button, 'pointerleave'], [button, 'pointercancel'], [window, 'blur'], [document, 'visibilitychange']];

+ if (!button.isConnected || button.closest('[inert]')) { stop(); return; }
```

`ends` is the list of everything that lets go of the button. `visibilitychange` is the browser saying that the page went out of sight, and `blur` that another window is in front, so both now end the hold at once. `isConnected` says whether the button is still on the page at all, and `!` turns it around: not on the page, so stop.
