On the evening the rent came due, the Money card on the end-of-day card showed up in its place while the cards around it rose into theirs. It rises with the others now.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: b536cc263093
Title: The Money card didn't rise on the rent's evening
Page: browser-controls

## What was broken

```diff
@@ moments.js @@
- staged(later(card, [{ translate: '0 0' }, { translate: '0 4px', offset: 0.3 }, { translate: '0 0' }], 200, lands + 165, 'ease-out'));
```

This line makes the Money card jolt 4 pixels down when the rent stamp lands on it. `later` starts a movement after a delay, and holds the thing at the movement's first picture while it waits. Here the first picture is "where the card belongs". The card also had a second movement, rising from below, and the jolt's waiting picture won over it. So the card sat in place instead of rising.

## What fixed it

```diff
@@ moments.js @@
+ staged(card.animate?.([{ translate: '0 0' }, { translate: '0 4px', offset: 0.3 }, { translate: '0 0' }], { delay: lands + 165, duration: 200, easing: 'ease-out' }));
```

`animate` is the browser's own way to start a movement. Without being told to, it holds nothing while it waits, so the card is free to rise, and the jolt starts when the stamp lands.
