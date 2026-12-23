The lamp in the browser prototype stays where it is when you only tap it. A tap used to drop it to its lowest point, close enough to burn the plant. And once the plant has grown past a low lamp, you can still take hold of the lamp: every touch there used to go to the plant.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: Tapping the lamp dropped it onto the plant
Page: browser-controls

## What was broken

```diff
@@ main.js @@
- let lampWanted = 0;

- lampEnd() { send(`lamp ${lampWanted.toFixed(1)}`); send('lamp end'); },
```

`lampWanted` is the page's note of the height your finger is pulling the lamp to. It started at 0. `lampEnd` runs when you let go, and it always sent that note to the game, even if you never moved. So a plain tap told the game "put the lamp at 0", and the game hung it as low as it goes.

Getting it back up was hard too, because of the order the closet's things were laid out in:

```diff
@@ closet.js @@
- const list = [things.lamp(ui)];
  const pot = things.pot(ui);
- if (pot) list.push(pot);
```

The last thing in this list lies on top and gets your finger first. That was the pot, so a plant that had grown past the lamp caught every touch meant for it.

## What fixed it

```diff
@@ main.js @@
+ let lampWanted = null; // where the hand has the lamp, while it moves

+ lampEnd() {
+   if (lampWanted === null) return; // only touched, not moved
    send(`lamp ${lampWanted.toFixed(1)}`);
+   lampWanted = null;
+   send('lamp end');
+ },
```

`null` means "nothing here", which isn't the same as the number 0. The note now starts empty, and only a real drag writes a height in it. Let go with the note still empty, and `return` leaves before anything is sent. After a drag the note is emptied again, ready for the next touch.

```diff
@@ closet.js @@
+ // The lamp hangs in front: a plant that has grown past it can't be in the way of moving it.
+ const list = [things.pot(ui), things.lamp(ui)];
```

The lamp now comes last, so it lies on top and you can always take hold of it.
