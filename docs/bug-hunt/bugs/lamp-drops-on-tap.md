The lamp in the browser prototype stays where it is when you only tap it. Until you had moved it once, a tap used to drop it to its lowest point, close enough to burn the plant. And a tall plant no longer blocks a low lamp. Once it could be cut, or had died, touches meant for the lamp used to go to the plant instead.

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

`lampWanted` is the page's note of the height your finger is pulling the lamp to. It started at 0. `lampEnd` runs when you let go, and it always sent that note to the game, even if you never moved. So until your first drag, a plain tap told the game "put the lamp at 0", and the game hung it as low as it goes.

Getting it back up could be hard too, because of the order the closet's things were laid out in:

```diff
@@ closet.js @@
- const list = [things.lamp(ui)];
  const pot = things.pot(ui);
- if (pot) list.push(pot);
```

Where two things overlap, the one later in this list lies on top and gets your finger first. The pot came after the lamp. Once a plant could be cut, or had died, the pot's touch area stretched up to the top of the plant, so a tall one caught the touches meant for a low lamp.

## What fixed it

```diff
@@ main.js @@
+ let lampWanted = null; // where the hand has the lamp, while it moves

+ lampEnd() {
+   if (lampWanted === null) return; // only touched, not moved
+   send(`lamp ${lampWanted.toFixed(1)}`);
+   lampWanted = null;
+   send('lamp end');
+ },
```

`null` means "nothing here", which isn't the same as the number 0. The note now starts empty, and only moving the lamp writes a height in it. Let go with the note still empty, and `return` leaves before anything is sent. After a drag the note is emptied again, ready for the next touch.

```diff
@@ closet.js @@
+ // The lamp hangs in front: a plant that has grown past it can't be in the way of moving it.
+ const list = [things.pot(ui), things.lamp(ui)];
```

The lamp now comes after the pot. That puts it on top, so you can always take hold of it.
