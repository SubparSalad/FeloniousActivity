In the browser prototype on a phone held sideways, with six kinds of bags on the table, tapping one bag could pick up the bag next to it. The scale could also open on an empty tray while another still had buds. Now a tap picks up the bag under your finger, and the scale opens on a tray that has buds.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: ca27fea5dc64
Title: A tap picked up the bag next to the one you touched
Page: browser-controls

## What was broken

```diff
@@ room.js @@
- // A hit area at least a fingertip wide.
  const least = 44 / state.scale;
- const padX = Math.max(0, (least - w) / 2);
```

Everything you can tap in a room gets an invisible box to catch your finger, called a hit area. This code widened a narrow box until it was as wide as a fingertip, and on a phone held sideways the drawing is small, so a fingertip covers a lot of it. Six kinds of bags stand close together, so each bag's box spread over its neighbors. Where two boxes overlap, the one drawn later lies on top, so a tap on one bag could pick up the one to its right.

```diff
@@ station.js @@
- // One tray and nothing chosen: start weighing from it straight away.
  const trays = ui.view.trays.filter((t) => t.where === 'table');
  const chosen = trays.find((t) => t.key === ui.view.scale.tray);
- if (!chosen && trays.length) game.send(`tray …`);
```

When you walk up to the scale, this picks which tray to take buds from. It only stepped in when no tray had been chosen at all. A tray stayed chosen after its last bud was gone, so the scale could open on that empty tray with buds waiting on another one. That was new: until an earlier fix in the same pull request, you couldn't walk up to the scale at all with an empty tray chosen.

## What fixed it

```diff
@@ room.js @@
  const least = 44 / state.scale;
+ const padX = thing.packed ? 0 : Math.max(0, (least - w) / 2);
```

`packed` is a new mark that means "my neighbors stand right beside me". `a ? b : c` means "if a then b, otherwise c", so a packed thing gets no extra width.

```diff
@@ table.js @@
+ list.push({ … packed: piles.length > 1, … });
```

The table gives that mark to the bag piles whenever there is more than one. Each box is then only as wide as the space from one bag to the next, so they no longer overlap.

```diff
@@ station.js @@
+ const usedUp = !chosen || (chosen.grams <= 0 && ui.view.scale.reading <= 0);
+ if (usedUp && trays.length) game.send(`tray …`);
```

`usedUp` is true when no tray is chosen, or when the chosen one has nothing left and nothing is on the pan. `||` means "or" and `&&` means "and". The scale then moves to a tray that still has buds, if there is one.
