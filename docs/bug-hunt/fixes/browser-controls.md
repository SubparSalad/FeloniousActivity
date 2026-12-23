<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Browser prototype: touch, keys and screen

Taps, keys, buttons and sound in the browser version the developer tests with.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**16 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A pour started with a key kept going after you left the pot](#a-pour-started-with-a-key-kept-going-after-you-left-the-pot)
- [Enter on the end-of-day card quit instead of waking you up](#enter-on-the-end-of-day-card-quit-instead-of-waking-you-up)
- [Holding a key down counted as many presses](#holding-a-key-down-counted-as-many-presses)
- [Large text pushed the scale's buttons off the screen](#large-text-pushed-the-scales-buttons-off-the-screen)
- [Tab reached the room behind the pause screen](#tab-reached-the-room-behind-the-pause-screen)
- [The Decline button ran off the side of the order card](#the-decline-button-ran-off-the-side-of-the-order-card)
- [A click could get lost and a double tap could accept an order](#a-click-could-get-lost-and-a-double-tap-could-accept-an-order)
- [A fifth kind of bag was hidden and couldn't be picked up](#a-fifth-kind-of-bag-was-hidden-and-couldnt-be-picked-up)
- [A sideways drift stopped whatever you were holding](#a-sideways-drift-stopped-whatever-you-were-holding)
- [A tap picked up the bag next to the one you touched](#a-tap-picked-up-the-bag-next-to-the-one-you-touched)
- [Scrolling with a thumb could move a slider](#scrolling-with-a-thumb-could-move-a-slider)
- [Tapping the lamp dropped it onto the plant](#tapping-the-lamp-dropped-it-onto-the-plant)
- [The end-of-day buttons covered part of the page](#the-end-of-day-buttons-covered-part-of-the-page)
- [The scale wouldn't open while there were still buds](#the-scale-wouldnt-open-while-there-were-still-buds)
- [The scrollbars came out light on a computer](#the-scrollbars-came-out-light-on-a-computer)
- [The sound was lost when you left the page on an iPhone](#the-sound-was-lost-when-you-left-the-page-on-an-iphone)

## A pour started with a key kept going after you left the pot

A pour started with a key kept running after you moved on from the pot with Tab. Now it stops when the keyboard leaves the pot.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/703beca8dd77).

**What was broken**

```diff
@@ room.js @@
! if (thing.mode === 'hold' || thing.mode === 'pour') pressToggle(thing);
```

With a finger you normally pour by holding, and lifting the finger stops the water. With a key, `pressToggle` works like a light switch: one press starts the pour and the next press on the pot stops it. Tab moves the keyboard on to the next thing in the room, and nothing told the pour that you had gone. The can kept pouring behind your back.

**What fixed it**

```diff
@@ room.js @@
+ // A pour switched on with a key ends when the keyboard moves on from the pot.
+ host.addEventListener('focusout', (event) => {
+   const found = state.running && findThing(event.target);
+   if (found && found.thing.id === state.running.thing.id) stopRunning();
+ });
```

`focusout` is the browser saying that the keyboard has left something. If a pour is running and the thing the keyboard left is the one doing the pouring, `stopRunning` ends it. `&&` means "and": the thing is only looked up while a pour is running, and the `if` needs both its sides to be true.

## Enter on the end-of-day card quit instead of waking you up

A card put the keyboard on its first button instead of its main one, so Enter on the end-of-day card quit to the title instead of waking up. Now a card starts on its main button.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8a9b8d22eef3).

**What was broken**

```diff
@@ main.js @@
- const focus = next.el.querySelector('.btn.primary, .btn');
  if (focus && lastInput === 'keyboard') focus.focus();
```

When a card opens for somebody using a keyboard, this code picks which button the keyboard starts on. `.btn.primary` means the highlighted button and `.btn` means any button. With a comma between them, `querySelector` takes whichever comes first on the card, whatever order the two are written in. On the end-of-day card, Save and quit comes before the highlighted Wake up, so Enter quit to the title.

**What fixed it**

```diff
@@ main.js @@
+ const focus = next.el.querySelector('.btn.primary:not(:disabled)') || next.el.querySelector('.btn');
  if (focus && lastInput === 'keyboard') focus.focus();
```

Now the code asks twice. First it looks for the highlighted button, as long as that one isn't switched off. `||` means "or else", so only when the first search finds nothing does it settle for the first button of any kind.

## Holding a key down counted as many presses

A key held down counted as many presses: holding Enter on the mattress went to sleep, then quit to the title, then continued the run. Now a held Enter or Space is one press. On the mattress and the cash jar, keeping it down long enough still works as a hold.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8a9b8d22eef3).

**What was broken**

```diff
@@ room.js @@
! host.addEventListener('keydown', (event) => {
!   if (event.key !== 'Enter' && event.key !== ' ') return;

-   if (thing.mode === 'hold' || thing.mode === 'pour') pressToggle(thing);
```

`keydown` is the browser saying that a key went down. Keep the key down and it says so again and again, many times a second. This code never asked whether a press was one of those repeats. From the keyboard, a hold is one press and then a second, so on the mattress the first repeat counted as the second press and you went to sleep. The repeats then went on pressing buttons on each card that opened.

**What fixed it**

```diff
@@ room.js @@
+ host.addEventListener('keyup', () => clearTimeout(keyHold));

+   if (event.repeat) return; // a key held down is one press, not one for every repeat

+     keyHold = setTimeout(() => { … pressToggle(thing); }, …);

@@ main.js @@
+ if (event.repeat && … && event.target.closest('button')) event.preventDefault();
```

`event.repeat` is true for every `keydown` after the first, so `return` leaves before a repeat can do anything. The buttons on the cards are the browser's own, and `preventDefault` stops it from clicking one again for a repeat. On something in the room a key can still be held: `setTimeout` waits as long as the hold lasts and then makes the second press, unless you let go first and `keyup` cancels it. The scale's Hold to seal button has no such wait, so with a key it still takes two presses.

## Large text pushed the scale's buttons off the screen

With large text, some of the scale's buttons hung off the screen on a small phone and on a phone held sideways, so Handful, Pinch or Hold to seal couldn't be reached. Now every button at the scale can be reached at every text size, by scrolling where the screen is too small.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8a9b8d22eef3).

**What was broken**

```diff
@@ style.css @@
! .station {
    flex: 1;
    min-height: 0;
    display: flex;
    flex-direction: column;
```

`.station` sets the layout of the scale screen: choices at the top, the table in the middle and buttons at the bottom. Nothing here said what to do when the three are taller than the screen. With large text on a small phone they were, so the bottom buttons hung off the screen with no way to scroll to them.

```diff
@@ style.css @@
  .station-foot {
-   align-content: end;
    overflow-y: auto;
  }
```

On a phone held sideways the buttons stand in a column beside the scale, and `align-content: end` packs them against the bottom of it. When they were too tall for the column, the extra stuck out at the top. Scrolling can't go above the start, so the first buttons were out of reach, even though `overflow-y: auto` asks for scrolling.

**What fixed it**

```diff
@@ style.css @@
  .station {
    …
+   overflow-y: auto;
  }
```

`overflow-y: auto` means "if this is too tall, let it scroll up and down". With that on the whole scale screen, you can now scroll down to the bottom buttons on a small phone held upright.

```diff
@@ style.css @@
  .station-foot {
+   display: flex;
+   flex-direction: column;
    overflow-y: auto;
  }

+ .station-foot > :first-child {
+   margin-top: auto;
  }
```

For a phone held sideways, the column of buttons is now packed another way. A top margin of `auto` on the first row takes up any spare room, which still pushes the buttons to the bottom. When there is no spare room it shrinks to nothing, so the buttons start at the top, where scrolling can reach all of them.

## Tab reached the room behind the pause screen

With a keyboard, Tab went on into the room behind the pause screen or any other card, so you could open the closet door while the game was paused. Now the room can't be reached while a card is open.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/703beca8dd77).

**What was broken**

```diff
@@ main.js @@
  function show(name) {
  …
! $('overlay').hidden = !next || next.region !== 'room';
! $('full').hidden = !next || next.region !== 'full';
```

`show` changes which screen is up: the pause screen, the phone, the scale and so on. It laid the new screen over the room, which is enough to stop a finger or a mouse. A keyboard works differently, because the Tab key steps through things on the page whether or not something covers them. So you could Tab to the closet door behind the pause screen and press Enter to open it.

**What fixed it**

```diff
@@ main.js @@
+ for (const id of ['spots', 'pause-button', 'handbar']) $(id).inert = Boolean(next);
+ $('spotstrip').inert = Boolean(next) && next.region === 'full';
```

`inert` is a switch a web page has for parts that should be left alone, with no clicks and no keyboard. `Boolean(next)` is true whenever a screen is up, so the room, the pause button and the bar for what's in your hand are switched off then. The row of places at the bottom is only switched off by screens that cover the whole page, so it still works beside the phone and the scale.

## The Decline button ran off the side of the order card

On a phone 320 pixels wide with the largest text size, the Decline button on an order ran off the side of the card. Now the two buttons stack when they don't fit side by side.

*Fixed 23 December 2026.* [Pull request 246](https://github.com/SubparSalad/FeloniousActivity/pull/246), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/eed34db33e75).

**What was broken**

```diff
@@ style.css @@
! .pair {
!   display: grid;
!   grid-template-columns: 1fr 1fr;
!   gap: 8px;
! }
```

This file says how the page looks. `.pair` is a row of two buttons, such as Accept and Decline on an order. `grid` lays things out in columns, and `1fr 1fr` asks for two columns with an equal share each. A column like that won't get narrower than the longest word in it. With the largest text on a 320 pixel screen, the two columns needed more room than the card had, so Decline, in the second one, stuck out past the edge.

**What fixed it**

```diff
@@ style.css @@
  .order .pair {
+   display: flex;
+   flex-wrap: wrap;
    margin-top: 10px;
  }

+ .order .pair .btn {
+   flex: 1 1 40%;
+ }
```

For the buttons on an order, the fix swaps the grid for `flex`, another way of laying things out in a row. `flex-wrap: wrap` lets a button move down to a new line when the row is full. The last rule starts each button at 40 percent of the row, or wider if its word needs it, and lets it grow into what is left. So the two sit side by side while they fit, and stack when they don't.

## A click could get lost and a double tap could accept an order

In the browser prototype, a mouse click on the phone could do nothing if the clock moved at that moment, a quick double tap with large text could accept an order you hadn't read, and coming back to the page took you away from the scale or the phone. A keyboard also lost its place when the screen redrew. Those are fixed, and tapping the place you're already in now puts the phone down.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e7c96633f15d).

**What was broken**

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

**What fixed it**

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

## A fifth kind of bag was hidden and couldn't be picked up

In the browser prototype, a fifth kind of sealed bag, such as a second size of a second product, was there but hidden, so it couldn't be picked up from the table. Now every kind of bag shows and can be picked up.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e7c96633f15d).

**What was broken**

```diff
@@ table.js @@
- const MOST_BAGS = 4; // piles of bags that fit on the table's front edge

- paint(root, 'bags', piles, () => piles.slice(0, MOST_BAGS).map((pile, i) => {

- bagPiles(…).slice(0, MOST_BAGS).forEach((pile, i) => {
```

The table shows sealed bags in piles, one pile for each kind of bag. `slice(0, MOST_BAGS)` keeps the first four piles in the list and drops the rest, because four was how many fit along the table's front edge. One line used it to draw the piles and another to give each pile a spot to tap. So a fifth pile was never drawn and had nowhere to be tapped.

**What fixed it**

```diff
@@ table.js @@
+ function pileSpots(count) {
+   const [first, gap] = count > 4 ? [152, 182 / (count - 1)] : [178, 52];
+   return { gap, x: (index) => first + index * gap };
+ }

+ paint(root, 'bags', piles, () => piles.map((pile, i) => {

+ piles.forEach((pile, i) => {
```

The cut to four is gone, so every pile is drawn and gets a spot. `pileSpots` works out where each one stands. Up to four piles stand where they did before. With more, the row starts a little further left and the gap between piles shrinks, so they all fit. The scale's screen also showed only four piles, and it shows them all now too.

## A sideways drift stopped whatever you were holding

On a phone, in the browser prototype, a finger that drifted sideways while pouring, moving the lamp, sleeping or counting the jar started turning the room, and whatever you were holding stopped. Now the room stays put and what you are holding carries on.

*Fixed 22 December 2026.* [Pull request 168](https://github.com/SubparSalad/FeloniousActivity/pull/168), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7eb2b3ff1c3d).

**What was broken**

```diff
@@ style.css @@
- .hot.holds .hit {
-   touch-action: none;
- }
```

The room is a drawing, and swiping sideways across it turns you to the next place. This rule was meant to say that a finger on something you hold is not a swipe, because `touch-action: none` tells a browser to leave a touch alone. But browsers ignore it on the parts inside a drawing. So a sideways drift was taken for a swipe: the room started turning, and what you were doing was cut off.

**What fixed it**

```diff
@@ room.js @@
+ let kept = false;
+ host.addEventListener('pointerdown', (event) => { … kept = event.defaultPrevented; });
+ host.addEventListener('touchstart', (event) => { if (kept && …) event.preventDefault(); }, { passive: false });
```

`preventDefault` tells the browser not to do what it usually would. The room already calls it when a finger lands on something to hold or drag, and the new `pointerdown` line notes that in `kept`. The browser then reports the same touch a second time, as `touchstart`. Calling `preventDefault` on that one too says the touch belongs to the room, so it can't become a swipe. `passive: false` tells the browser that this listener may make that call. The same change also stops the room from swapping out the part under your finger when it redraws.

## A tap picked up the bag next to the one you touched

In the browser prototype on a phone held sideways, with six kinds of bags on the table, tapping one bag could pick up the bag next to it. The scale could also open on an empty tray while another still had buds. Now a tap picks up the bag under your finger, and the scale opens on a tray that has buds.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ca27fea5dc64).

**What was broken**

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

**What fixed it**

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

## Scrolling with a thumb could move a slider

In the browser prototype, a thumb swiping up or down the page that landed on a slider moved the slider instead, so a volume or the price you were about to set could change by accident. Now the page scrolls and the slider stays where it was.

*Fixed 22 December 2026.* [Pull request 120](https://github.com/SubparSalad/FeloniousActivity/pull/120), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9e1bcf9664a6).

**What was broken**

```diff
@@ style.css @@
  input[type="range"] {
  …
-   touch-action: none;
  }
```

This styles the sliders in the browser version, such as the price on the phone and the volumes in Settings. `touch-action` says what the browser may do with a finger that lands here, besides working the slider, and `none` means nothing else. So a thumb on its way down the page that happened to start on a slider didn't scroll the page. It dragged the slider about instead.

**What fixed it**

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

## Tapping the lamp dropped it onto the plant

The lamp in the browser prototype stays where it is when you only tap it. Until you had moved it once, a tap used to drop it to its lowest point, close enough to burn the plant. And a tall plant no longer blocks a low lamp. Once it could be cut, or had died, touches meant for the lamp used to go to the plant instead.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e7c96633f15d).

**What was broken**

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

**What fixed it**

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

## The end-of-day buttons covered part of the page

On a small phone or with large text, the buttons on the browser prototype's end-of-day page covered part of it. Now the page scrolls above the buttons, so all of it can be read.

*Fixed 22 December 2026.* [Pull request 120](https://github.com/SubparSalad/FeloniousActivity/pull/120), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9e1bcf9664a6).

**What was broken**

```diff
@@ style.css @@
  .screen-body {
!   flex: 1;
!   min-height: 0;
    padding: 4px 16px 16px;
  }
```

The end-of-day page has two parts: the body, with the day's story and numbers, and below it a strip with the buttons. `flex: 1` gives the body whatever room the buttons leave, and `min-height: 0` lets it stay that small even when its words need more. Nothing said what to do with the words that didn't fit. They spilled out of the bottom of the body, and the buttons were drawn on top of them.

**What fixed it**

```diff
@@ style.css @@
  .screen-body {
    flex: 1;
    min-height: 0;
    padding: 4px 16px 16px;
+   overflow-y: auto;
+   overscroll-behavior: contain;
+   touch-action: pan-y;
  }
```

`overflow-y: auto` tells the body to keep its words inside its own edges and to scroll when they don't fit. The other two new lines let a finger drag it up and down without moving anything behind it. The buttons stay below the words now.

## The scale wouldn't open while there were still buds

If you stepped away from the scale in the browser prototype with all your buds on the pan, or used up one tray while another was still full, the scale said "Nothing left on the tray" and wouldn't open. Now it opens as long as there are buds on the pan or on any tray on the table.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e7c96633f15d).

**What was broken**

```diff
@@ Game.cpp @@
  std::string FGame::WhyNotWeigh() const
  {
!   const FTray* Tray = TrayInUse();
    …
!   return LooseGrams(*Tray) > 0.f ? "" : "TrayEmpty";
  }
```

This function, a named piece of code, answers one question: why can't you use the scale right now? An empty answer, `""`, means you can. It looked only at the one tray the scale takes from (`TrayInUse`), and only at the buds still lying on it, not the ones on the pan. With every bud on the pan, or that one tray used up, the answer was `TrayEmpty`, which the screen shows as "Nothing left on the tray". Opening the scale asked this same question, so you couldn't get back to your buds or switch to the other tray.

**What fixed it**

```diff
@@ Game.cpp @@
  std::string FGame::WhyNotWeigh() const
  {
+   const bool bBuds = R.Pan.TrueGrams > 0.f
+     || std::any_of(… Tray.bOnTable && LooseGrams(Tray) > 0.f; });
+   return bBuds ? "" : WhyNotAdd();
  }

+ std::string FGame::WhyNotAdd() const
```

The game now asks a wider question first. `bBuds` is a yes or no: is anything on the pan, or (`||`) is there a tray on the table with loose buds on it? `std::any_of` goes through the trays looking for one. If the answer is yes, the scale opens, and if not, `WhyNotAdd` gives the reason. That is the old one-tray check under a new name, and pressing Add still asks it directly, because adding from an empty tray should be refused.

## The scrollbars came out light on a computer

On a computer, the browser prototype showed light scrollbars that stood out against its dark screens. Now the scrollbars are dark too.

*Fixed 22 December 2026.* [Pull request 120](https://github.com/SubparSalad/FeloniousActivity/pull/120), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a852832d2b37).

**What was broken**

```diff
@@ style.css @@
! :root {
    --world: #30343b;
```

This is the top of the style sheet, the file that says how the browser version looks. `:root` is where it keeps settings for the whole page, such as its colors. The screens were painted dark, but nothing told the browser that this was a dark page. So the parts the browser draws by itself, such as scrollbars, came out in its usual light look.

**What fixed it**

```diff
@@ style.css @@
  :root {
+   color-scheme: dark; /* scrollbars on a desktop browser */
```

`color-scheme: dark` tells the browser that the page is dark, so it draws its scrollbars to match. The words between `/*` and `*/` are a comment, a note for people that the browser skips.

## The sound was lost when you left the page on an iPhone

On an iPhone, the browser prototype could stay silent after you left the page and came back. Now your next touch starts the sound again.

*Fixed 22 December 2026.* [Pull request 168](https://github.com/SubparSalad/FeloniousActivity/pull/168), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7eb2b3ff1c3d).

**What was broken**

```diff
@@ sound.js @@
- hush(quiet) {
    if (!audio) return;
-   if (quiet) audio.suspend();
-   else audio.resume();
  },

@@ main.js @@
- document.addEventListener('pointerdown', () => { … sound.unlock(); }, true);
```

`hush` paused the sound with `suspend` when you left the page, and asked for it back with `resume` when you returned. An iPhone takes a page's sound away when you leave, and often never gives the same one back. A finger also counts for starting sound only as it lifts, and the last line here asked as the finger landed.

**What fixed it**

```diff
@@ sound.js @@
+ function wake() {
+   if (!audio) begin();
+   if (audio && audio.state !== 'running') audio.resume().catch(() => {}); …
+ }

+ for (const type of [… 'pointerup', 'touchend', …]) target.addEventListener(type, wake, true);

+ stop() {
    if (!audio) return;
+   audio.close().catch(() => {});
+   audio = null;
+   hum = null;
+   pour = null;
  },
```

The new `stop` runs when you leave the page. It closes the old sound for good and puts `null`, which means nothing, in `audio`. At your next touch, `!audio` means "there is none", so `begin` makes a new one and `resume` asks it to start. The page also listens for the finger lifting, not only landing, so the iPhone accepts the request. An automated test plays this through with a pretend iPhone.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
