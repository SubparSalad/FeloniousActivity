<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Browser prototype: touch, keys and screen

Taps, keys, buttons and sound in the browser version the developer tests with.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**68 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- ["Look around, or bed" wasn't a sentence](#look-around-or-bed-wasnt-a-sentence)
- [A caller sent away still slid with camera movement reduced](#a-caller-sent-away-still-slid-with-camera-movement-reduced)
- [A caller you turned down left in the middle of their sentence](#a-caller-you-turned-down-left-in-the-middle-of-their-sentence)
- [A click with no touch or key before it didn't bring the lit closet](#a-click-with-no-touch-or-key-before-it-didnt-bring-the-lit-closet)
- [A goal hint named the wrong plant](#a-goal-hint-named-the-wrong-plant)
- [A quick second press lit the old place's tab for a moment](#a-quick-second-press-lit-the-old-places-tab-for-a-moment)
- [A seed shelf that didn't download left a blank screen](#a-seed-shelf-that-didnt-download-left-a-blank-screen)
- [A text from Lenny read as a broken sentence](#a-text-from-lenny-read-as-a-broken-sentence)
- [A wet jar's words crossed the lid's arrow](#a-wet-jars-words-crossed-the-lids-arrow)
- [Captions covered the face of the person talking](#captions-covered-the-face-of-the-person-talking)
- [Enter could put every setting back](#enter-could-put-every-setting-back)
- [Five lines used a different apostrophe from the rest](#five-lines-used-a-different-apostrophe-from-the-rest)
- [Following the line at the top lost the plant](#following-the-line-at-the-top-lost-the-plant)
- [Friends couldn't deal with Val](#friends-couldnt-deal-with-val)
- [Friends couldn't tip out a seed envelope](#friends-couldnt-tip-out-a-seed-envelope)
- [Hints and messages lay on top of buttons](#hints-and-messages-lay-on-top-of-buttons)
- [Kai said they were fired, not laid off](#kai-said-they-were-fired-not-laid-off)
- [Lenny sounded British for one text](#lenny-sounded-british-for-one-text)
- [Meeting in the middle cost nothing when they were a dollar apart](#meeting-in-the-middle-cost-nothing-when-they-were-a-dollar-apart)
- [Nadia wrote numbers two ways](#nadia-wrote-numbers-two-ways)
- [One player's cut threw everybody onto the seed shelf](#one-players-cut-threw-everybody-onto-the-seed-shelf)
- [Seeds that could never sprout turned dark](#seeds-that-could-never-sprout-turned-dark)
- [Some lists had a comma the others didn't](#some-lists-had-a-comma-the-others-didnt)
- [Step through a run said "The Plumber"](#step-through-a-run-said-the-plumber)
- [Tapping a tall plant's buds did nothing](#tapping-a-tall-plants-buds-did-nothing)
- [Tapping the watering can started cutting the plant](#tapping-the-watering-can-started-cutting-the-plant)
- [The credits ran off the side of the screen](#the-credits-ran-off-the-side-of-the-screen)
- [The curing jars had two names](#the-curing-jars-had-two-names)
- [The door number and the jar labels used the phone's own fonts](#the-door-number-and-the-jar-labels-used-the-phones-own-fonts)
- [The drying line hid a new harvest](#the-drying-line-hid-a-new-harvest)
- [The grow lamp could be pushed down inside the plant](#the-grow-lamp-could-be-pushed-down-inside-the-plant)
- [The lamp timer glowed in the dark closet](#the-lamp-timer-glowed-in-the-dark-closet)
- [The lamp timer said "1 hours of light"](#the-lamp-timer-said-1-hours-of-light)
- [The Money card didn't rise on the rent's evening](#the-money-card-didnt-rise-on-the-rents-evening)
- [The phone lost the keyboard](#the-phone-lost-the-keyboard)
- [The plant food bottle glowed in the dark closet](#the-plant-food-bottle-glowed-in-the-dark-closet)
- [The power cable showed through the closet door as it faded](#the-power-cable-showed-through-the-closet-door-as-it-faded)
- [The ripe top bud drew as balls floating above the plant](#the-ripe-top-bud-drew-as-balls-floating-above-the-plant)
- [The stand-in plant drawing showed no male flowers](#the-stand-in-plant-drawing-showed-no-male-flowers)
- [The timer's Set button covered the lamp tag](#the-timers-set-button-covered-the-lamp-tag)
- [Three turned-down presses made a sound and said nothing](#three-turned-down-presses-made-a-sound-and-said-nothing)
- [A dead plant was called growing](#a-dead-plant-was-called-growing)
- [A pour started with a key kept going after you left the pot](#a-pour-started-with-a-key-kept-going-after-you-left-the-pot)
- [A second tab undid your settings](#a-second-tab-undid-your-settings)
- [Enter on the end-of-day card quit instead of waking you up](#enter-on-the-end-of-day-card-quit-instead-of-waking-you-up)
- [Holding a key down counted as many presses](#holding-a-key-down-counted-as-many-presses)
- [Large text pushed Texts and Price under "Put the phone down"](#large-text-pushed-texts-and-price-under-put-the-phone-down)
- [Large text pushed the scale's buttons off the screen](#large-text-pushed-the-scales-buttons-off-the-screen)
- [Putting the phone away cut the sound dead](#putting-the-phone-away-cut-the-sound-dead)
- [Tab reached the room behind the pause screen](#tab-reached-the-room-behind-the-pause-screen)
- [The bag sealed itself while you were away](#the-bag-sealed-itself-while-you-were-away)
- [The Decline button ran off the side of the order card](#the-decline-button-ran-off-the-side-of-the-order-card)
- [The night went by behind the pause card](#the-night-went-by-behind-the-pause-card)
- [The pot said to hold when you had to press](#the-pot-said-to-hold-when-you-had-to-press)
- [The shut closet turned see-through for a moment](#the-shut-closet-turned-see-through-for-a-moment)
- [The strip pointed at an empty scale with a customer waiting](#the-strip-pointed-at-an-empty-scale-with-a-customer-waiting)
- [The trays' names lay on top of the buds](#the-trays-names-lay-on-top-of-the-buds)
- [The words on things were not buttons](#the-words-on-things-were-not-buttons)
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

## "Look around, or bed" wasn't a sentence

The goal strip said "Nobody's due. Look around, or bed", which isn't a sentence. It now says "Look around, or go to bed".

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ goals.js @@
-  … waiting ? "Nobody's due. Look around, or bed" : 'Nothing left today. Go to bed', …
```

This line picks one of two hints. `waiting ? a : b` means: if something is still drying, show `a`, otherwise `b`. The first had lost its verb.

**What fixed it**

```diff
@@ goals.js @@
+  … waiting ? "Nobody's due. Look around, or go to bed" : 'Nothing left today. Go to bed', …
```

`go to` was added. The first text sits in double quotes because it holds an apostrophe, which would end a single-quoted text early.

## A caller sent away still slid with camera movement reduced

On a phone set to reduce motion, a caller drawn flat still slid out of the doorway when you sent them away, about 70 px to the side in two thirds of a second. That was the stand-in you see until the caller's moving pictures have come, or without a signal. The moving pictures held still, and so did everything else. The slide (`.caller-off` in `web/style.css`) was missing from the list of movements that calm mode switches off. With Camera movement on Reduced the stand-in is now gone at once. Watched in Chromium, with the real style sheet, before and after.

*Fixed 24 December 2026.* [Pull request 411](https://github.com/SubparSalad/FeloniousActivity/pull/411), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/97954c3a3695).

**What was broken**

```diff
@@ Tools/prototype/web/style.css @@
  .caller-off {
    animation: leave 0.65s ease-in 1 forwards;
  }
```

These lines are still there; what was missing is a second rule for calm mode. A style sheet is a list of rules: which things on the page they're for, then how those things look or move. `.caller-off` is the stand-in's drawing once you've sent the caller away, and `animation: leave …` moves it 70 px sideways while it fades out.

Choosing Reduced camera movement, which a phone set to reduce motion starts on, puts the word `calm` on the whole page. Rules that start `:root.calm` then apply, and there is a list of them that switch movements off. The slide into the doorway (`.caller`) was on that list. The slide out wasn't.

**What fixed it**

```diff
@@ Tools/prototype/web/style.css @@
+ :root.calm .caller-off {
+   animation: none;
+   opacity: 0;
+ }
```

The new rule needs both lines. The fade is part of the movement, so `animation: none` alone would stop the slide and also the fade, leaving the caller standing in the doorway until the game took the drawing away. `opacity` is how solid something looks, from 1 (all there) to 0 (unseen), so `opacity: 0` hides them at once instead. It wins over the older rule because its name is more exact.

## A caller you turned down left in the middle of their sentence

When a deal fell through at the door, the caller turned and left about two seconds later, while their line about why was still being read. It looked as if they just vanished. Now they stand there until the line has been said.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 421](https://github.com/SubparSalad/FeloniousActivity/pull/421), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/afc7220de905).

**What was broken**

```diff
@@ callerscript.js @@
- return [{ head: 'letdown1', ms: 170 }, { head: 'letdown2', body: 'slump', ms: 900, key: true }, ...walkOff()];
```

This is the list of what somebody does when there is no deal: make a disappointed face for 0.9 seconds, then walk off. `ms` is thousandths of a second. It didn't know how long their line was, and the longest takes about 7 seconds to say.

**What fixed it**

```diff
@@ callerscript.js @@
+ if (how === 'WalkedAway') return [{ head: 'letdown1', ms: 170 }, { head: 'letdown2', ms: 900, key: true, hear: true }, { body: 'slump', ms: 460, key: true }, ...walkOff()];
@@ callerstage.js @@
+ function heard() {
+   if (!held || said < owed) return;
+   clearTimeout(stepTimer);
+   stepTimer = setTimeout(next, Math.max(held, quietAt - performance.now()));
```

`hear: true` marks the step that has to wait. `said` counts the lines that have come up at the top of the screen, and `owed` is the count at which this person's own lines are all up. `quietAt` is the moment their mouth will stop. Until both have happened, the next step (slump, then walk) isn't started. The slump moved after the talking, so it reads as turning to go.

## A click with no touch or key before it didn't bring the lit closet

A click that comes with no pointer or key event before it doesn't bring the closet's lit pictures. The page fetches them at the first press of a finger, a mouse or a key, and a screen reader on a PC can press a button with a click alone. After such a click the built page fetched its sounds and none of the closet's files, so the lit closet only arrives with the next real tap or key. Seen in headless Chromium.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 351](https://github.com/SubparSalad/FeloniousActivity/pull/351), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/47d877873044).

**What was broken**

```diff
@@ closet.js @@
!   const touches = ['pointerdown', 'keydown'];
    const fetchThem = () => {
      for (const kind of touches) removeEventListener(kind, fetchThem, true);
      import('./closetstage.js').then((made) => made.createClosetStage(stage)).catch(() => {});
    };
    for (const kind of touches) addEventListener(kind, fetchThem, true);
```

The game starts with a flat drawing of the closet, and fetches the rendered pictures the first time you do something. "Do something" was written as a list of two events: `pointerdown` (a finger or a mouse button goes down) and `keydown` (a key goes down). The loop at the bottom tells the page to run `fetchThem` at the first of either.

A browser also has a third event, `click`, which means "this button was pressed, however that happened". A finger or a mouse makes a `pointerdown` first and a `click` after it, so the list caught those. A screen reader on a PC can press a button for you with a `click` and nothing before it. That click wasn't in the list, so the game went on with the flat drawing until a real tap or key came along. It was found by pull request 343's check of what the page fetches.

**What fixed it**

```diff
@@ closet.js @@
+   // A click is in the list for a screen reader on a PC: it presses a button with a click alone.
+   const touches = ['pointerdown', 'keydown', 'click'];
```

`click` is in the list now, so the pictures are fetched whichever of the three comes first. `fetchThem` takes itself off all three as its first step, so a tap, which makes a `pointerdown` and then a `click`, still fetches them once. A new test reads the list and fails if one of the three is missing.

## A goal hint named the wrong plant

The goal strip called the quick plant "Northern Lights", which is a different plant that flowers on long nights. It now says "Northern Lights Auto".

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ goals.js @@
-  … return goal('dial', 'Northern Lights flowers by age. The lamp can stay on', 'closet', 'timer');
```

This is the hint shown when the quick plant is growing. The text is typed by hand, so it didn't follow the name used on the seed packet.

**What fixed it**

```diff
@@ goals.js @@
+  … return goal('dial', 'Northern Lights Auto flowers by age. The lamp can stay on', 'closet', 'timer');
```

Only the words between the quotes changed. `'closet'` and `'timer'` still say which place and which thing the hint points at.

## A quick second press lit the old place's tab for a moment

Press a place's tab just as the room finishes sliding to another place, and the lit tab jumps back to the place before for about 0.4 seconds, then forward again. The room itself goes the right way. A timer waits 90 thousandths of a second after the last movement and then lights the tab of the place the room stands at, even when a newer press is already under way (`web/room.js`, the `scroll` listener). Seen with presses 330 and 360 thousandths of a second apart. Now the newest press calls off the wait that was left over from the slide before it, and the lit tab goes straight to the new place.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e753cd8052b7).

**What was broken**

```diff
@@ room.js @@
  const calm = document.documentElement.classList.contains('calm');
! host.scrollTo({ left: part.section.offsetLeft, behavior: instant || calm ? 'auto' : 'smooth' });
  setSpot(id);
```

While the room slides, the page keeps setting a timer of 90 thousandths of a second, and each movement starts it over. When it finally runs out, the room has stopped, so it lights the tab of the place on screen. A press that came after the last movement, but before the timer ran out, didn't stop it. The timer then looked at the room before the new slide had moved, and lit the old tab again.

**What fixed it**

```diff
@@ room.js @@
  const calm = document.documentElement.classList.contains('calm');
+ // The wait that follows the last movement (below) may still be running. This press is newer.
+ clearTimeout(scrollTimer);
  host.scrollTo({ left: part.section.offsetLeft, behavior: instant || calm ? 'auto' : 'smooth' });
  setSpot(id);
```

`clearTimeout` calls off a timer that hasn't run out yet. The new slide starts a timer of its own as soon as it moves, so a finger that slides the room still lights the right tab.

## A seed shelf that didn't download left a blank screen

If the code of the seed shelf screen couldn't be downloaded, such as with the connection gone, the game showed an empty screen with no button to leave it. Now it goes back to the room, and tries the shelf again after the next cut of a seeded plant, the next run or a reload.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ later.js @@
! }).catch(() => { asked = false; if (root.parentNode?.id === 'overlay') app.game.back(); });
```

Some screens are downloaded only when they are first opened. `.catch` runs when that download fails. It took the empty screen down only if it sat over the room (`overlay`), and the seed shelf covers the whole page. It also has no Escape and no other way out, so the player was left looking at nothing.

**What fixed it**

```diff
@@ later.js @@
+ }).catch(() => { asked = false; if (root.parentNode) app.game.back(); });
@@ envelopes.js @@
+ const fetched = () => load().catch((error) => { fresh = -1; throw error; });
+ wants: (view) => ((fresh > 0 || (!fresh && view.envelopes?.over > 0)) && view.phase === 'awake' && app.open !== 'bud' ? 'envelopes' : null),
```

Now any screen that is up and has no code is taken down. That alone would not be enough: the shelf opens by itself, so it would open again at once, fail again, and go round for ever. `fresh = -1` is a note that the download failed, and while it is there `wants` doesn't ask for the screen. `throw` passes the failure on, so `later.js` still hears of it. The next cut or run clears the note.

## A text from Lenny read as a broken sentence

One of Lenny's texts read "you no longer have to ask Lenny who", which looks broken. It now puts "Lenny who?" in quotation marks.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ DT_Barks.csv @@
! … "As someone you no longer have to ask Lenny who, may I suggest {OfferPrice}? - Lenny",1,,
```

Lenny means the question "Lenny who?", but nothing marked where the question began and ended.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ … "As someone you no longer have to ask ""Lenny who?"", may I suggest {OfferPrice}? - Lenny",1,,
```

In a CSV table, a cell with commas is wrapped in `"` marks. To put a real `"` inside such a cell you type it twice, so `""` shows on screen as one.

## A wet jar's words crossed the lid's arrow

On a jar that's still sweating, the message "Still sweating. A quick lift won't clear it." lies on top of the orange arrow above the lid, so the words and the arrow cross each other. Seen on the jar try-out page, which runs the game's jar screen, 390 pixels wide.

*Fixed 24 December 2026.* [Pull request 432](https://github.com/SubparSalad/FeloniousActivity/pull/432), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/32099bbfb7fd).

**What was broken**

```diff
@@ jars.js @@
- at('feel').style.top = `${Math.max(2, mouth - 66)}px`;
```

This placed the message by its **top** edge, a fixed distance above the jar's mouth. One line of words fitted. A long message wraps to two lines, and the second line grew downward onto the arrow.

**What fixed it**

```diff
@@ jars.js @@
+ at('feel').style.bottom = `${Math.min(H - 46, H - mouth + 58)}px`;
```

Now the message is held by its **bottom** edge, just above the arrow, so a second line grows upward into empty space. `H` is the height of the jar's part of the screen, and `bottom` is measured up from its lower edge, which is why it reads `H - mouth`. `Math.min` picks the smaller number, so on a very short screen the words don't leave the top.

## Captions covered the face of the person talking

When somebody at the door had two lines to say, the second caption came up under the first one while that was still there, and together they covered the face of the person talking. On a small phone even one was enough. Now a person says one line at a time, and on a short screen the line takes the place of the goal strip at the top while it is up.

*Found 23 December 2026, fixed 24 December 2026.*

**What was broken**

```diff
@@ captions.js @@
- show(who + escapeHtml(item.text), item.who ? 'speech' : 'thought', ms * (waiting.length ? 1.25 : 1));
- if (waiting.length) timer = setTimeout(next, ms * 0.75);
```

`ms` is how long a line needs to be read. The first line stayed up for one and a quarter times that, and the next one came after three quarters of it. So for half a reading time both were on the screen, one above the other.

**What fixed it**

```diff
@@ captions.js @@
+ show(who + escapeHtml(item.text), item.who ? 'speech' : 'thought', ms * (waiting.length && !item.who ? 1.25 : 1));
+ if (waiting.length) timer = setTimeout(next, item.who ? ms : ms * 0.75);
```

`item.who` is the name of the person speaking, and it is empty for your own thoughts. When there is a name, the line stays for exactly its reading time and the next one waits for exactly as long, so they take turns. Your own thoughts still overlap a little, because there is no face to cover.

```diff
@@ style.css @@
+ @media (max-height: 640px) {
+   #app.goals #captions:has(.speech) { top: 8px; … }
+   #app.goals:has(#captions .speech) #goalstrip { opacity: 0; }
+ }
```

The first line is a question to the browser: is the screen 640 points high or less? Only then do the rules inside count. `:has(.speech)` means "while there is something a person says in it". So on a small phone the line moves up to where the goal strip is, and the strip can't be seen until the line is gone.

## Enter could put every setting back

Settings opened before its file had arrived put the keyboard on "Put everything back" once it did, so one more press of Enter reset every setting.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ later.js @@
- if (focused) made.el.querySelector('.btn')?.focus();
```

While a screen's file is still on its way, a small "Opening…" card stands in for it, and the keyboard sits on that card. When the real screen arrives, the keyboard has to move to a button on it. `querySelector('.btn')` picks the first button it finds, whatever it does. In Settings the first one is "Put everything back".

**What fixed it**

```diff
@@ later.js @@
+ const buttons = [...made.el.querySelectorAll('.btn:not(:disabled)')].filter((button) => !button.closest('[hidden]'));
+ (buttons.find((button) => button.classList.contains('primary')) || buttons[0])?.focus();
```

Now it gathers every button that can be pressed, and takes the highlighted one (`primary`) when there is one, which in Settings is "Done". That is the same choice the game makes for a screen that was already there. Only when none is highlighted does it fall back to the first.

## Five lines used a different apostrophe from the rest

Most lines use a straight apostrophe, but five used a curly one, so the same word looked two ways: "they're dry in time to sell" and "A jar hasn't been aired yet" on the drying screens, and "A quick lift won't clear it", "The lid's on. Open it first." and "The lid's on." on the jars. All five use the straight one now.

*Fixed 24 December 2026.* [Pull request 432](https://github.com/SubparSalad/FeloniousActivity/pull/432), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/015350d017a8).

**What was broken**

```diff
@@ jars.js @@
- const SWEATING = 'Still sweating. A quick lift won’t clear it.';
  …
-       if (capped) { nag('The lid’s on. Open it first.'); return; }
  …
-       if (capped) { nag('The lid’s on.'); return; }
```

The words a player reads sit in the code between quote marks. These lines were typed with the curly apostrophe `’`, which looks a little different on screen from the straight `'` that every other line uses.

**What fixed it**

```diff
@@ jars.js @@
+ const SWEATING = "Still sweating. A quick lift won't clear it.";
  …
+       if (capped) { nag("The lid's on. Open it first."); return; }
  …
+       if (capped) { nag("The lid's on."); return; }
```

A straight apostrophe is also a single quote mark, so inside `'…'` the computer would think the sentence ended at "won". Putting the whole sentence between double quotes `"…"` instead lets the apostrophe be an ordinary letter. The two lines in `drying.js` were changed the same way.

## Following the line at the top lost the plant

Somebody who did only what the line at the top said lost their first plant within the week. After the first watering the line never spoke of the plant again, so it dried out while the line talked about texts, rent and bed. Now the line speaks up once the leaves hang, and once the buds are past their best.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 388](https://github.com/SubparSalad/FeloniousActivity/pull/388), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/64e1b285d65d).

**What was broken**

```diff
@@ goals.js @@
  const lesson = lessonGoal(view);
  if (lesson) return lesson;
```

`nextGoal` makes the line at the top. It asks one question after another and stops at the first that gives an answer.
None of the questions after the first watering looked at the plant. That was on purpose, because reading the plant is
the skill of the game, but it left out the player who trusts the line and nothing else: their plant hung on day 4 and
the line said nothing.

**What fixed it**

```diff
@@ goals.js @@
+  const rescue = rescueGoal(view, page, goal);
+  if (rescue) return rescue;
+
  const lesson = lessonGoal(view);
  if (lesson) return lesson;
```

`rescueGoal` is one more question, asked after customers, texts and bags and before everything that can wait. It
answers in two cases only:

```diff
@@ goals.js @@
+  if (pot.soilLook === 'pale' && pot.droop >= HANGS) {
+    if (page.held === 'can') return goal('wilt', 'Pour until the soil turns dark', 'closet', 'pot');
+    return goal('wilt', 'The leaves hang. Fetch the watering can', page.canAt, 'can');
+  }
+  return pot.harvest === 'late' ? goal('late', 'The buds are past their best. Harvest', 'closet', 'pot') : null;
```

`droop` says how far the leaves hang, from 0 (up) to 1 (all the way down), and `HANGS` is 0.3, where anybody can see
it. The soil has to be pale as well, because leaves also hang from too much water, and more water would make that worse.
Both lines come late on purpose: the plant has already lost some of its harvest, so reading it yourself is still better.

## Friends couldn't deal with Val

In a game shared with friends, nobody who joined could answer Val or sell to her: every line about her came back refused. A host who had taken over in another seat couldn't use her tin either. Found by the review of the change that added her, before it merged.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/dba387326111).

**What was broken**

```diff
@@ friends/member.js @@
-   'offer', 'hold', 'middle', 'theirs', 'count', 'sleep', 'wake', 'letgo', 'saw', 'switch', 'dial', 'pick', 'clip', 'weigh', 'down', 'fill', 'lid']);
```

This is the list of commands a friend's window is allowed to send. It's a safety list: anything not on it is turned away. Val brought a new command, `val`, and the list never heard of it.

**What fixed it**

```diff
@@ friends/member.js @@
+   'offer', 'hold', 'middle', 'theirs', 'count', 'sleep', 'wake', 'letgo', 'saw', 'switch', 'dial', 'pick', 'clip', 'weigh', 'down', 'fill', 'lid', 'val']);
+     if (!PLAYER_VERBS.has(line.split(' ')[0]) || line === 'val now' || stopped()) { // `val now` is the tester's line
```

`val` is on the list now. One of its lines, `val now`, makes her text on the spot for testing, so that one is still turned away when a friend sends it. A new command for players has to be added to this list too, and `friends.test.mjs` now plays a sale by a friend.

## Friends couldn't tip out a seed envelope

In a room with friends, a friend who tapped "Tip it out" twice on a full seed shelf was refused, so only the host could choose. Now a friend can tip one out.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ member.js @@
! export const PLAYER_VERBS = new Set(['closet', 'look', 'soil', 'packet', 'seed', 'feed', 'pour', 'lamp', 'cut', 'trim', 'clear', 'stash',
!   …'joint', 'pull', 'val']);
```

A friend's window sends its commands to the host's window, which runs only the ones on this list. That stops a friend from starting the run over or speeding up the clock. The new command `tip` was never added to the list, so the host turned it down as unknown.

**What fixed it**

```diff
@@ member.js @@
+ …'joint', 'pull', 'tip', 'val']);
```

`tip` is now on the list. A command a player can give has two homes: the game that runs it, and this list that lets a friend ask for it.

## Hints and messages lay on top of buttons

The words on a thing in the room could lie on another thing you press, on another hint or across their own thing: "Harvest" covered the watering can and the plant food, "Pick up" covered the stash jar, "Weigh and bag" covered the tray. The short message near the bottom covered the scale's buttons and "Your price on the phone". A tap there could land on the wrong one, or you couldn't read what you were pressing.

*Fixed 24 December 2026.* [Pull request 434](https://github.com/SubparSalad/FeloniousActivity/pull/434), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/9d8a8dea56c0), [2](https://github.com/SubparSalad/FeloniousActivity/commit/3483810ff685).

**What was broken**

```diff
@@ room.js @@
- const left = Math.max(4, Math.min(SCENE_W - width - 4, cx - width / 2));
- const top = Math.max(4, Math.min(cy, SCENE_H) - height);
```

Each hint had one spot, picked by hand (`cx`, `cy`). These two lines only kept it inside the room. They
never asked what else was there, and bigger text or a smaller phone makes a hint larger or its neighbours
closer, so a spot that was clear on one screen covered a button on another.

**What fixed it**

```diff
@@ room.js @@
+ : placeChip([wantX, wantY, width, height], hits, [...boxes.values()], {
+   left: 4, right: SCENE_W - 4, top: Math.min(wantY, edges.top), bottom: Math.max(wantY + height, edges.bottom),
+ }, hits[index]);
```

`placeChip` is handed the hand-picked box, the areas you can press (`hits`), the hints already placed
(`boxes`), the edges of the room and the hint's own thing. It hands back the same box when that is clear.
Otherwise it tries spots further and further away, and answers the nearest clear one that is still beside
its own thing. A hint under your finger keeps its place, so it doesn't jump away from a second press.

The message near the bottom does the same in `parts/toast.js`: it looks at where the buttons are and moves
up or down just far enough to miss them.

## Kai said they were fired, not laid off

In one haggle Kai said "we got fired by the same robot", when the story says laid off. They now say "laid off".

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ DT_Barks.csv @@
- Kai_Haggle_01,Kai,Haggle,Door,… we got fired by the same robot,1,,
```

`DT_Barks.csv` is the table of single lines people say, one per row. Fired means you did something wrong; laid off means the job went away.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ Kai_Haggle_01,Kai,Haggle,Door,… we got laid off by the same robot,1,,
```

Only the row's text changed. Its name at the start, `Kai_Haggle_01`, is how the game finds it, so that stays.

## Lenny sounded British for one text

Lenny texted "a walk round the kitchen", which is how a British speaker says it. Lenny now says "around".

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ DT_Barks.csv @@
- … so I'll take them for a walk round the kitchen - Lenny …
```

This is one of Lenny's texts in the table of single lines. Everybody in the game is American.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ … so I'll take them for a walk around the kitchen - Lenny …
```

The one word changed. [The word list](../../browser/word-list.md) now settles this kind of choice.

## Meeting in the middle cost nothing when they were a dollar apart

When a customer offered one dollar less than your price, "Meet in the middle" showed your own full price and called it a sure sale, right beside "Hold your price", which may lose them. Where customers push for less, that button now stays away when there is no middle, and you hold or let them have it.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ parts/haggle.js @@
- hold + button('middle', 'Meet in the middle', money(caller.middleCents), 'a sure sale')
```

This line puts the two buttons on the card. `caller.middleCents` is the price half way between yours and theirs, rounded to whole dollars. Between $32 and $31 the half way point is $31.50, which rounds up to $32: your own price. The line never asked whether there was a middle at all, so it offered your full price with no risk.

**What fixed it**

```diff
@@ parts/haggle.js @@
+ hold + (caller.push && caller.middleCents >= caller.askCents ? '' : button('middle', …))
```

`>=` means "the same or more". When the middle comes out at your own price, the `?` picks the empty text `''` in place of the button, so the card only shows the answers that differ.

## Nadia wrote numbers two ways

Nadia wrote numbers as figures in the texts sent while you are away, and as words everywhere else. Those three texts use words now.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ DT_Barks.csv @@
- … I've finished a crossword in 11 minutes …
- … has been out for 4 days. …
- … closes at 9. I found this out at 9:04.…
```

These are the three rows `Nadia_WhileOut_01` to `03`. Part of how Nadia sounds is writing numbers out.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ … I've finished a crossword in eleven minutes …
+ … has been out for four days. …
+ … closes at nine. I found this out at four minutes past.…
```

The numbers are now words. The last line says "four minutes past" instead of repeating the hour.

## One player's cut threw everybody onto the seed shelf

In a room with friends, when one player cut a seeded plant, the seed shelf came up in everybody's window, whatever they were doing. Now a new envelope is shown only to the player who cut. A shelf with one too many still comes up for everybody, since anybody may choose which to tip out.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ member.js @@
- export const personal = (cue) => cue.cue === 'NameSuggested' || cue.cue === 'JarCount' || (cue.cue === 'Say' && cue.where === 'thought');
```

A "cue" is the game saying that something just happened. Every window in a room plays the same game, so every window hears every cue. `personal` lists the ones meant only for the player who did it. The new `Seeds` cue, which opens the shelf, was not on the list.

**What fixed it**

```diff
@@ member.js @@
+ export const personal = (cue) => cue.cue === 'NameSuggested' || cue.cue === 'JarCount' || cue.cue === 'Seeds' || (cue.cue === 'Say' && cue.where === 'thought');
```

`===` asks "is it the same?", and `||` means "or". With `Seeds` on the list, only the window of the player who cut passes it on to the screens. The others still get the envelope on their shelf, without the screen jumping up.

## Seeds that could never sprout turned dark

In a Sandbox run with loose seeds, a female that seeded herself after broken nights was later marked as having dark seeds, the colour that means they can sprout, although none of them can. Now they stay pale, and cutting her keeps none.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ GameView.cpp @@
- Json.Str("seeded", PlantSim::SeedRipeness(InPot.Genes, InPot.Plant, *W.GeneticsRules) >= 1.f ? "dark" : "pale");
```

This line tells the page what colour a seeded plant's seeds are. `? :` picks one of two answers: `"dark"` if the question before it is true, `"pale"` if not. The question was only how old the seeds are (`SeedRipeness` reaches 1 after four weeks). But seeds a female made with her own pollen never sprout, at any age, so a plant left standing showed the sign of good seeds over seeds that were no good.

**What fixed it**

```diff
@@ GameView.cpp @@
+ const bool bCanSprout = !InPot.Genes.bFatherSexReversed || W.GeneticsRules->bPlayerBreeding;
+ Json.Str("seeded", bCanSprout && PlantSim::SeedRipeness(InPot.Genes, InPot.Plant, *W.GeneticsRules) >= 1.f ? "dark" : "pale");
```

`bFatherSexReversed` is the simulation's note that the pollen came from a female. `!` means "not", `||` means "or" and `&&` means "and". So now the seeds are dark only if they can sprout at all and are old enough. It is the same question the simulation asks when it counts the seeds to keep, and the page had asked only half of it.

## Some lists had a comma the others didn't

Some lists put a comma before the last "or" or "and" and most didn't: the controls card, a haggle hint and Step through a run had one. None of them does now.

*Fixed 24 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7), [2](https://github.com/SubparSalad/FeloniousActivity/commit/aa6ba09a90f0).

**What was broken**

```diff
@@ goals.js @@
-  push: 'Hold, meet halfway, or give in',
@@ cards.js @@
-  ['Tap', 'Pick up, open, put down, or use what you hold'],
```

These are lists of things you can do, typed by hand in different files. Some had a comma before "or" and most didn't.

**What fixed it**

```diff
@@ goals.js @@
+  push: 'Hold, meet halfway or give in',
@@ cards.js @@
+  ['Tap', 'Pick up, open, put down or use what you hold'],
```

Only the commas inside the quotes went. The commas outside the quotes are part of the code: they separate one entry from the next.

## Step through a run said "The Plumber"

Step through a run said "The Plumber left a branch to dry", when the name is just Plumber. The "The" is gone.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ walk.js @@
-      case 'Craft.Branch.Given': news(step, 'The Plumber left a branch to dry'); return;
```

Each `case` here turns one kind of event in a run's log into a sentence. This one is for the branch Plumber leaves, and it treated the name like a job title.

**What fixed it**

```diff
@@ walk.js @@
+      case 'Craft.Branch.Given': news(step, 'Plumber left a branch to dry'); return;
```

The sentence now uses the name the same way the rest of the game does.

## Tapping a tall plant's buds did nothing

In the browser game's rendered closet, the place you tap to harvest or clear out a plant stayed the size of the pot, however tall the plant had grown: a tap on its leaves or buds did nothing. It now reaches up to the top of the plant, and the sparkles and the "+N cm" tag sit over the plant.

*Fixed 24 December 2026.* [Pull request 441](https://github.com/SubparSalad/feloniousactivity/pull/441), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/78c0b9c2ca9b).

**What was broken**

```diff
@@ closet.js @@
- const top = Math.min(SOIL.y - 8, SOIL.y + topY);
```

`topY` is where the top of the plant is, and `top` is where the tappable box should start. Screen heights count downwards from the ceiling, and `SOIL.y` is how far down the soil is. The drawn closet gives `topY` as a distance above the soil (a minus number), so adding the soil's height was right there. The rendered pictures give it already counted from the ceiling, so the soil's height was added a second time, which put the top far below the floor. `Math.min` then fell back to `SOIL.y - 8`, a box no taller than the pot.

**What fixed it**

```diff
@@ closet.js @@
+ const top = Math.min(SOIL.y - 8, stage.shown ? topY || SOIL.y : SOIL.y + topY);
```

`stage.shown` is true when the pictures are on screen. `a ? b : c` means "b if a is true, otherwise c", so each way of drawing the closet now gets the sum that fits its own numbers. `topY || SOIL.y` covers the moment before there is a plant to measure.

## Tapping the watering can started cutting the plant

Once the plant can be cut, the pot's "Harvest" tag and its touch area lie over the watering can and the plant food, so a tap meant for the can opens the trim screen and starts cutting the plant. On a 390 by 844 screen the pot takes 60% of the can's touch area and 40% of the food's; on 360 by 640 it takes 70% and 50%. The pot's box is set in `Tools/prototype/web/closet.js`.

*Fixed 24 December 2026.* [Pull request 431](https://github.com/SubparSalad/feloniousactivity/pull/431), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/2da288eea84e), [2](https://github.com/SubparSalad/FeloniousActivity/commit/5c63d3d736a4).

**What was broken**

```diff
@@ closet.js @@
! const base = { id: 'pot', name: pot.planted ? 'Plant' : 'Pot', box: [146, 416, 88, 70], chipAt: [SOIL.x, 512], mode: 'tap' };
@@ room.js @@
- const top = Math.max(4, Math.min(cy, SCENE_H) - height); // the bar for what you hold has its own room below
- set(area, { x: x - padX, y: y - padY, width: w + padX * 2, height: h + padY * 2 });
```

`chipAt` is the spot the pot's words stand on, and `cy - height` means they grow upward from it. "Harvest (early)" with its warning is two lines, so it reached up over the can and the plant food on the floor. Words are touched before the things under them, and each gets a little extra room around it (`padY`), so a finger on the can meant "Harvest".

**What fixed it**

```diff
@@ closet.js @@
+ const CHIP_UNDER = 504;
+ const base = { id: 'pot', name: pot.planted ? 'Plant' : 'Pot', box: [146, 416, 88, 70], chipAt: [SOIL.x, 512], chipUnder: CHIP_UNDER, mode: 'tap' };
@@ room.js @@
+ const wantY = Math.max(4, thing.chipUnder ? Math.min(thing.chipUnder, SCENE_H - height) : Math.min(cy, SCENE_H) - height);
+ const under = el('g', { class: 'words', 'aria-hidden': 'true' }, svg);
+ const hots = el('g', { class: 'hots' }, svg);
+ const layer = thing.chipUnder ? part.under : part.words;
```

Two changes. The pot's words now hang from a line below the floor things and grow downward. `a ? b : c` reads "if `a`, then `b`, otherwise `c`". Moving them wasn't enough on its own: with something in your hand the room gets shorter, and at the largest text the words are pushed back up over the can. So the second change: in a drawing, whatever was added last lies on top, and the pot's words are now touched through a layer (`under`) added before the things (`hots`). Wherever the words end up, a finger on the can gets the can. `build/harvest-tag.test.mjs` lays the closet out in six sizes of room at three text sizes and taps all over the can and the plant food.

## The credits ran off the side of the screen

The first credit under Settings, About runs off the side of the screen. It names the web address of MakeHuman's asset packs, 52 letters with no space among them, and a browser won't break a line inside a word. On a 320-wide phone the line ends 62 px past the edge, and 416 px with the largest text. On a 390-wide phone it is 8 px and 346 px, and on a tablet with the largest text the whole About page slides sideways by 256 px. Found by playing 38 screens at three sizes for the fonts. It is the same with the game's own fonts and without them.

*Fixed 24 December 2026.* [Pull request 380](https://github.com/SubparSalad/FeloniousActivity/pull/380), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d1f04e7bf58a).

**What was broken**

```diff
@@ about.js @@
! <div class="set-row credits"><p><strong>Credits</strong></p>…
```

A browser only starts a new line at a space or a hyphen. The web address in the first credit has a long stretch
with neither, so the browser drew it on one line, however narrow the phone was.

**What fixed it**

```diff
@@ about.js @@
+ <div class="set-row credits" style="overflow-wrap: anywhere"><p><strong>Credits</strong></p>…
```

`overflow-wrap: anywhere` tells the browser that, when a word can't fit on a line of its own, it may break it
between any two letters. Ordinary words still move to the next line whole.

## The curing jars had two names

The curing jars had two names: a screen reader said "Cure jars" and their screen said "Curing jars". Both say "Curing jars" now.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ drying.js @@
-      id: 'jars', name: 'Cure jars', box: [136, 146, 214, 56], …
```

`name` is what a screen reader says for a thing in the room. It was written apart from the screen's heading in another file, and the two drifted.

**What fixed it**

```diff
@@ drying.js @@
+      id: 'jars', name: 'Curing jars', box: [136, 146, 214, 56], …
```

The name now matches the heading, which is also the one in [the word list](../../browser/word-list.md).

## The door number and the jar labels used the phone's own fonts

The number on the hall door and the labels in the jar close-ups were written in whatever font the phone had. The door's "4A" asked for Georgia, and the jars for an iPhone's or Windows' handwriting, so each phone showed something else, and an Android showed a plain cursive. The game brings its own three fonts, and these two still named their own. Found by the new scoring command (`build/quality.mjs`, its line U1), which reads what font every word on its tour is written in, and by the review of the fonts before that.

*Fixed 24 December 2026.* [Pull request 380](https://github.com/SubparSalad/FeloniousActivity/pull/380), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6f4949b8b12f).

**What was broken**

```diff
@@ caller.css @@
- font: 700 12px/1 Georgia, serif;
@@ jars.js @@
- const HAND = "font-family: 'Bradley Hand', 'Noteworthy', 'Segoe Print', casual, 'Comic Sans MS', cursive";
```

A browser can only draw a font it has. Naming `Georgia` or `'Bradley Hand'` asks the phone for its copy, and a
phone without one draws the next name in the list, or its own default. So the game looked different from one
phone to the next, and the jars' handwriting was meant for Apple and Windows only. `HAND` is a piece of text
the page puts into the `style` of each label it draws.

**What fixed it**

```diff
@@ caller.css @@
+ font: 700 12px/1 var(--ui);
@@ jars.js @@
+ const HAND = 'font-family: var(--hand); font-weight: 400';
```

`var(--ui)` and `var(--hand)` are names the style sheet `kit.css` gives to the game's own fonts, so every phone
draws the same ones. The handwriting font has a single weight, 400. The labels used to ask for bold (700), and a
browser fakes bold by drawing each letter twice a little apart, which smears it, so they now ask for 400. A test
(`build/fonts.test.mjs`) now reads every file of the page and fails when one names a font of its own.

## The drying line hid a new harvest

The drying line opens on whatever you did there last. After taking branches down, it opens on "Take down" the next time too, which hides the basket, so a new harvest is nowhere to be seen while the top line says to hang it. The screen says "Pull a branch down till it comes off" over two empty rails, until you find the "Hang" button.

*Fixed 24 December 2026.* [Pull request 431](https://github.com/SubparSalad/feloniousactivity/pull/431), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/32099bbfb7fd).

**What was broken**

```diff
@@ line.js @@
- setMode(mode);
```

`opened()` runs each time the drying line's screen comes up. `mode` is the screen's note of which of its four jobs is showing: Hang, Bend, Weigh or Take down. The screen is kept between visits, so the note still held the last job you used. The basket is only drawn for Hang, so opening on Take down left a new harvest out of sight.

**What fixed it**

```diff
@@ line.js @@
+ setMode(view.line.branches.some((b) => b.place === 'basket') ? 'hang' : mode);
```

`view.line.branches` is the list of every branch. `.some(...)` answers yes if at least one of them passes the test, here "is it still in the basket?". The part `a ? b : c` means "if `a`, use `b`, otherwise `c`". So anything waiting opens the screen on Hang, and with an empty basket it opens on your last job as before.

## The grow lamp could be pushed down inside the plant

The grow lamp could be dragged down past the top of the plant, and the game then gave the gap between them as less than nothing, as if the lamp hung inside the plant. The lamp now stops on top of the plant, and a plant that grows up into it reads a gap of 0 cm.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 426](https://github.com/SubparSalad/feloniousactivity/pull/426), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3bee33eb51a8).

**What was broken**

```diff
@@ Game.cpp @@
- R.LampCm = static_cast<float>(std::clamp(Height, W.Tune("LampMinCm"), W.Tune("LampMaxCm")));
```

This line takes the height you asked for and writes it down as the lamp's height. `std::clamp(value, low, high)` hands
back the value, but never less than `low` or more than `high`. Both ends here belong to the lamp's chain. Nothing on
the line knows how tall the plant is, so a lamp at 25 cm was accepted over a plant of 55 cm.

**What fixed it**

```diff
@@ Game.cpp @@
+ R.LampCm = static_cast<float>(std::clamp(std::max(Height, static_cast<double>(PlantHeight())), W.Tune("LampMinCm"), W.Tune("LampMaxCm")));
```

`std::max(a, b)` picks the larger of two numbers, so the height you asked for is first lifted to the plant's height if
it was below it. An empty pot has height 0, which changes nothing. Only then are the chain's two ends applied, so a
plant taller than the chain still can't pull the lamp higher than it goes. The page's drag stops at the same place,
or the chain would tick on while your finger kept pulling.

## The lamp timer glowed in the dark closet

With the closet lamp off, the light timer looks brighter than everything around it. Now with the lamp off the timer is dimmed to suit the dark closet, and can still be found and tapped.

*Fixed 24 December 2026.* [Pull request 405](https://github.com/SubparSalad/FeloniousActivity/pull/405), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6c96fd6e23d7).

**What was broken**

```diff
@@ closet.js @@
  root.classList.toggle('door-shut', !view.closet.opened);
```

The closet you see is rendered pictures, with a few things drawn over them as flat shapes. The pictures get dark when
the lamp goes off. The timer is one of the flat shapes, and nothing ever told it: it kept its daylight cream color.

**What fixed it**

```diff
@@ closet.js @@
+       const timer = root.querySelector('[data-part="timer"]');
+       const dim = lamp.on ? 'none' : 'url(#closet-unlit)';
+       if (timer && timer.getAttribute('filter') !== dim) timer.setAttribute('filter', dim);
```

`querySelector` finds the timer in the drawing. `if (timer && …)` means "only if there is one, and only if it needs
changing", since this runs ten times a second. A `filter` changes a shape's colors as it is drawn. `closet-unlit` turns each color into about a fifth of
itself plus a little gray, so the cream box goes dim and the near-black cord stays as it was. `lamp.on ? a : b` picks
`a` when the lamp is on and `b` when it is off.

## The lamp timer said "1 hours of light"

The lamp timer said "1 hours of light" when you turned it down to a single hour. It now says "1 hour of light".

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4e4ea99d3ca7).

**What was broken**

```diff
@@ dialscreen.js @@
-      : `${lit} hours of light, ${24 - lit} of dark`;
```

This line builds the sentence under the timer. `${lit}` drops the number of lit hours into the text. The word after it was always `hours`, even when the number was 1.

**What fixed it**

```diff
@@ dialscreen.js @@
+      : `${lit} ${lit === 1 ? 'hour' : 'hours'} of light, ${24 - lit} of dark`;
```

`lit === 1 ? 'hour' : 'hours'` asks a question: is the number exactly 1? If so it takes the word before the colon, and if not the one after it.

## The Money card didn't rise on the rent's evening

On the evening the rent came due, the Money card on the end-of-day card showed up in its place while the cards around it rose into theirs. It rises with the others now.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b536cc263093).

**What was broken**

```diff
@@ moments.js @@
- staged(later(card, [{ translate: '0 0' }, { translate: '0 4px', offset: 0.3 }, { translate: '0 0' }], 200, lands + 165, 'ease-out'));
```

This line makes the Money card jolt 4 pixels down when the rent stamp lands on it. `later` starts a movement after a delay, and holds the thing at the movement's first picture while it waits. Here the first picture is "where the card belongs". The card also had a second movement, rising from below, and the jolt's waiting picture won over it. So the card sat in place instead of rising.

**What fixed it**

```diff
@@ moments.js @@
+ staged(card.animate?.([{ translate: '0 0' }, { translate: '0 4px', offset: 0.3 }, { translate: '0 0' }], { delay: lands + 165, duration: 200, easing: 'ease-out' }));
```

`animate` is the browser's own way to start a movement. Without being told to, it holds nothing while it waits, so the card is free to rise, and the jolt starts when the stamp lands.

## The phone lost the keyboard

In the browser prototype, somebody playing by keyboard who picked up the phone with no order on the screen to answer ended up nowhere: no button had the keyboard, and Enter did nothing until they pressed Tab. The phone put the keyboard on its highlighted button, and then the only one was the hidden "Next text" button. Picking the phone up now puts the keyboard on a button that can be seen, and it stays on one when a page of the phone changes.

*Found 23 December 2026, fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/31ea4c1e0a0a).

**What was broken**

```diff
@@ phone.js @@
! <button class="btn primary putdown next-text" data-act="next" hidden></button>
! <button class="btn putdown" data-act="down">Put the phone down</button>
```

When a screen opens for somebody on a keyboard, the game puts the keyboard on the screen's highlighted button, marked `primary`, so that Enter presses it. It takes the first one it finds, whether it can be seen or not. The phone's only one was often "Next text", which is `hidden` until somebody else has written, and a hidden button can't take the keyboard. So nothing had it, and Enter did nothing.

**What fixed it**

```diff
@@ phone.js @@
+ const best = ['[data-at="page"] .btn.primary', '[data-at="page"] .notice', '.next-text', '[data-act="down"]']
+   .map((selector) => root.querySelector(selector)).find((button) => button && usable(button));
+ if (best) best.focus({ preventScroll: true });
```

The phone now chooses for itself, from a list in order: an order to answer, a text to open, the next unread one, and last "Put the phone down", which is always there. `.map` looks each of them up and `.find` takes the first that `usable` says can be seen and pressed. It does the same after a button takes its own page away, such as Accept, which is replaced by the word "Accepted".

## The plant food bottle glowed in the dark closet

With the closet lamp off, the plant food bottle keeps its bright green and cream and stands out from the dark around it, the way the light timer did. Now with the lamp off the bottle is dimmed to suit the dark closet, and can still be found and picked up.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f20d4eb263da).

**What was broken**

```diff
@@ parts/feed.js @@
  paint(root, 'food', there, () => (there ? `<g transform="translate(${AT.x} ${AT.y})">${bottle()}</g>` : ''));
```

The closet you see is rendered pictures, with a few things drawn over them as flat shapes. The pictures get dark when
the lamp goes off. The bottle is one of the flat shapes, and this line only said whether to draw it, never how bright:
it kept its daylight colors.

**What fixed it**

```diff
@@ parts/feed.js @@
+         const shelved = root.querySelector('[data-part="food"]');
+         const dim = view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
+         if (shelved && shelved.getAttribute('filter') !== dim) shelved.setAttribute('filter', dim);
```

`querySelector` finds the bottle's group in the drawing. A `filter` changes a shape's colors as it is drawn, and
`closet-unlit` is the one the closet's drawing already holds for the timer: each color becomes about a fifth of
itself plus a little gray. `a === b ? x : y` picks `x` when the two are the same and `y` when they are not.
`if (shelved && …)` means "only if there is one, and only if it needs changing", since this runs ten times a second.

## The power cable showed through the closet door as it faded

When the rendered closet takes over from the flat drawing with the door shut, the last bit of the drawn power cable can show faintly through the door's lower left corner for a third of a second. The fix for the see-through closet hid what is inside the closet during that fade, and the cable is drawn with the frame, outside it: its last 8 units reach under the door (`paint(root, 'frame', ...)` in `Tools/prototype/web/closet.js`). Seen in the numbers of the fade, not yet by eye. Now the end of the cable is taken away at once, with everything else behind the door.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 334](https://github.com/SubparSalad/FeloniousActivity/pull/334), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6c96fd6e23d7).

**What was broken**

```diff
@@ closet.js @@
-         <path d="M-300 474 C-120 478 20 486 104 480" fill="none" stroke="#16181b" stroke-width="3"/>`);
```

A `path` is a line in a drawing, and the numbers after `d=` say where it runs: here from far off to the left to a point
8 units past the door's left edge. While the drawn closet fades into the rendered pictures, every part of the drawing
turns see-through at once, the door too, so the 8 units under it showed through.

**What fixed it**

```diff
@@ closet.js @@
+         <path d="M96 480.52 C98.72 480.36 101.39 480.19 104 480" fill="none" stroke="#16181b" stroke-width="3"/></g>
+         <path d="M-300 474 C-125.6 477.88 11.25 485.51 96 480.52" fill="none" stroke="#16181b" stroke-width="3"/>`);
```

The one line is cut in two where the door starts, with the same curve as before. The end piece moved inside the group
marked `data-inside` (a `<g>` is a group of shapes), which the style sheet already hides at once when the shut door fades.

## The ripe top bud drew as balls floating above the plant

The top bud of a flowering or ripe plant in the closet drew as separate balls floating above the stem, with gaps of wall between them, instead of one bud. It was the plain drawing, which shows until the closet's pictures have loaded and on a phone that can't show them. Now it is one solid bud, and so are the small side buds.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 427](https://github.com/SubparSalad/FeloniousActivity/pull/427), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/beeea5b5ee19).

**What was broken**

```diff
@@ plant.js @@
  const count = Math.max(2, Math.round(length / Math.max(3, width * 0.55)));
  …
    const r = (width / 2) * lerp(1, 0.5, t) * (0.9 + random() * 0.2);
    shapes += `<ellipse cx="${f1(cx)}" cy="${f1(cy)}" rx="${f1(r)}" ry="${f1(r * 0.82)}"/>`;
  …
- let out = `<g fill="${base}" stroke="${shade}" stroke-width="0.7">${shapes}</g>`;
```

A bud is drawn as a row of ovals, one for each calyx, the little pod a bud is made of. `count` is how many ovals there are, and it was picked from the bud's widest `width`, so they sit a bit more than half a width apart. `t` runs from 0 at the bottom of the bud to 1 at the top, and `lerp(1, 0.5, t)` shrinks each oval to half size on the way up. The spacing stayed the same while the ovals got smaller, so near the top they no longer reached each other and the wall showed through.

**What fixed it**

```diff
@@ plant.js @@
+ const low = width * 0.36;
+ const high = width * 0.18;
+ const core = `<path class="bud-core" d="M${point(0, low)}Q…Z"/>`;
+ let out = `<g fill="${base}" stroke="${shade}" stroke-width="1.4">${core}${shapes}</g><g fill="${base}">${core}${shapes}</g>`;
```

`core` is one long shape under the ovals, `low` wide each way at the bottom and `high` at the top, with a rounded tip. In a drawing like this a `path` is a line with instructions: `M` puts the pen down, `Q` draws a curve and `Z` closes the shape. Because the core runs the whole length, there is nothing to see through.

Then the shapes are drawn twice. The first pass gives each one a thick outline. The second pass paints the same shapes on top without one, which covers every line that was inside the bud and leaves only the outside edge. A short curve under each oval (`creases` in the code) keeps the bud looking bumpy.

The check in `plain-plant.test.mjs` walks from the middle of each oval to the middle of the next and fails if any step is outside every filled shape.

## The stand-in plant drawing showed no male flowers

When the plant's rendered pictures haven't loaded, the plain drawing that stands in for them shows no male flowers and no white hairs, so there is nothing to see of either.

*Fixed 24 December 2026.* [Pull request 405](https://github.com/SubparSalad/FeloniousActivity/pull/405), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f3ad2558528f).

**What was broken**

```diff
@@ plant.js @@
! export function drawPlant(look) {
!   return { svg: out, topY };
```

`drawPlant` draws the plant from the values in `look`. The game already put `maleFlowers`, `malesOpen` and `waitingForNight` in there, and the picture version of the plant read them. This plain drawing never did, so whatever they said, it drew the same plant.

**What fixed it**

```diff
@@ plant.js @@
+     if (look.maleFlowers) {
+       const open = clamp01(look.malesOpen) >= 1;
+       for (const site of sites.slice(-MALE_BUNCHES)) out += maleBunch(site.x, site.y, open);
+     }
+   if (look.waitingForNight && !dead) {
```

The drawing now asks for them. While `maleFlowers` is true it adds up to six bunches of little balls (`slice(-MALE_BUNCHES)` takes the last six places in the list, which are the highest ones), pale once `malesOpen` reaches 1. While `waitingForNight` is true it adds two white lines where a leaf meets the stem.

## The timer's Set button covered the lamp tag

On a small phone, with the lamp pulled low on a run that has the timer, the timer's **Set** button lay over the words of the lamp's height tag. The tag now stops above it.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/14be6aa0b9b4).

**What was broken**

```diff
@@ lamptag.js @@
! y: Math.round(over ? lampY - OVER : Math.max(HIGHEST, lampY - TAG.high / 2)),
```

`y` is how far down the screen the tag is drawn. Over the lamp it was always a fixed distance above it, so a lamp pulled low took the tag down to where the timer's **Set** button is.

**What fixed it**

```diff
@@ lamptag.js @@
+ const hung = view.dial ? Math.min(lampY - OVER, OVER_TIMER) : lampY - OVER;
```

`view.dial` is only there when the run has a timer. `Math.min` picks the smaller of two numbers, and a smaller `y` is higher up, so the tag follows the lamp down and then stops above the button. The first check missed it because no saved game used for it had both a timer and a low lamp.

## Three turned-down presses made a sound and said nothing

A press that came too late, or a second time, only made the "no" sound. That could happen with the seed packet on the door handle, an answer to a caller's offer, or the end of a trim. Now each one says why.

*Found 23 December 2026, fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5af6cee275be).

**What was broken**

```diff
@@ words.js @@
- NotTrimming: '',
- NotHaggling: '',
```

`words.js` is the page's list of what to say when the game turns a press down. Each line is a short code from the game and the words for it. Two codes had empty words, and a third, `NoPacket`, had no line at all. The page shows nothing when the words are empty.

**What fixed it**

```diff
@@ words.js @@
+ NoPacket: 'Nothing on the door handle',
+ NotHaggling: 'The haggling is over',
+ NotTrimming: "You're not trimming now",
```

Each code now has words, so the message comes up at the same moment as the sound. A small test, `refusals.test.mjs`, fails if one of them loses its words again.

## A dead plant was called growing

Tapping the seed packet while a dead plant was in the pot said "Something is growing already", right beside the words "Clear it out". Now the packet and the pot both say "Clear it out first". A living plant still gets "Something is growing already".

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a4660fb3b0e9).

**What was broken**

```diff
@@ closet.js @@
- if (page.held === 'seeds') return { ...base, verb: 'Plant a seed', reason: reasonText(view.can.seed), hintKey: 'seed', onTap: () => game.plantSeed() };
```

`reason` is the grey prompt that says why something can't be done. `view.can.seed` is what the game rules
answered, and they have one name, `AlreadyPlanted`, for any pot with a plant in it, dead or alive. The page
turned that name straight into "Something is growing already". The packet on the shelf did the same.

**What fixed it**

```diff
@@ closet.js @@
+ const takenText = (pot) => reasonText(pot.stage === 'Dead' ? 'DeadPlant' : 'AlreadyPlanted');
+ if (page.held === 'seeds') return { ...base, verb: 'Plant a seed', reason: view.can.seed === 'AlreadyPlanted' ? takenText(pot) : reasonText(view.can.seed), hintKey: 'seed', onTap: () => game.plantSeed() };
```

`takenText` is a small function, a named piece of code that hands back an answer. It looks at the plant's
`stage` and picks the words to match: "Clear it out first" for a dead one. The `?` asks a yes or no question:
the part after it is used for yes, the part after the `:` for no. The shelf and the pot both use `takenText`,
so they can't disagree.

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

## A second tab undid your settings

With the game open in two tabs, changing any setting in one wrote that tab's whole old list of settings over what the other had just changed, so a setting you had switched off came back on. Now a tab writes only what you changed in it.

*Fixed 23 December 2026.* [Pull request 284](https://github.com/SubparSalad/FeloniousActivity/pull/284), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/161892541c98).

**What was broken**

```diff
@@ settings.js @@
-   const keep = () => store.write(KEY, { values, uses });
```

`keep` saves the settings in the browser's storage, where every tab of the game reads and writes the same list. It
wrote `values`, this tab's own copy from when it was opened. A tab open since before you switched something off
still held the old answer, and put it back the next time it saved anything at all.

**What fixed it**

```diff
@@ settings.js @@
+   const keep = (changed = {}) => {
+     const now = store.read(KEY) || {};
+     store.write(KEY, { values: { ...values, ...now.values, ...changed }, uses: { ...now.uses, ...uses } });
+   };
+       keep({ [key]: value });
```

It reads what is stored first, then lays three lists on top of each other: this tab's copy, then the stored one, then
only what was just changed. `...` pours one list into another, and the last one wins. So another tab's change stays,
and your newest change still counts.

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

## Large text pushed Texts and Price under "Put the phone down"

On a phone 320 pixels wide with Text size on Large, the big clock on the phone's home page broke into two lines at most times of day, and pushed Texts and Price under "Put the phone down". A tap on Price then put the phone away. The time and the day at the top also ran together, as in "11:15 AMMonday". Now the clock stays on one line, the day goes under the time where both don't fit, and on a short screen the home page draws itself closer together, so Texts and Price stay in reach.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3f7c9a39068e).

**What was broken**

```diff
@@ style.css @@
  .phone-clock {
    margin: 18px 0 14px;
-   font-size: calc(46px * min(var(--ts), 1.3));
```

This sets the size of the big clock. `46px` grew with the Text size setting, but nothing asked how wide the
phone was. On a narrow one "12:35 PM" didn't fit, so the browser put "PM" on a second line. That extra line
was as tall as the two app buttons, so they slid down behind "Put the phone down".

```diff
@@ style.css @@
  .phone-status {
    display: flex;
!   justify-content: space-between;
```

The time and the day sit in one row, and `space-between` pushes them to its two ends. It only shares out
room that is left over. With none left over there was no gap at all, and nothing said the row could become two.

**What fixed it**

```diff
@@ style.css @@
+   container-type: size; /* the home page below fits itself to the room there is */
  …
+   font-size: min(46px * min(var(--ts), 1.3), 18cqi);
  …
+   white-space: nowrap;
```

`container-type: size` lets the things inside a box ask how big that box is. `18cqi` is 18 hundredths of its
width, and `min` takes the smaller of the two sizes, so the clock grows with the text but never past the
phone. `nowrap` says a line of text may not break.

```diff
@@ style.css @@
+   flex-wrap: wrap;
    justify-content: space-between;
+   column-gap: 14px;
+   white-space: nowrap;
```

`flex-wrap: wrap` lets the day move to a row of its own, and `column-gap` keeps at least 14 pixels between
the two while they share one.

```diff
@@ style.css @@
+ @container (max-height: 19.5em) {
+   .phone-clock {
+     margin: 0 0 6px;
```

These rules only apply when the page inside the phone is short. `em` is the size of the text, so larger text
counts the same page as shorter. They take out space around the clock and the buttons.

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

## Putting the phone away cut the sound dead

Putting the phone away cut the sound off in the middle, and the lamp went on humming under the pause card. Now the sound fades out when you leave and back in when you return, and the room is quiet while the game is paused.

*Fixed 23 December 2026.*

**What was broken**

```diff
@@ sound.js @@
  stop() {
    if (!audio) return;
-   audio.close().catch(() => {});
    audio = null;
```

`stop()` runs when you leave the page. `audio` is the browser's whole sound machine, and `close()` switches it off at once, whatever it is playing. A speaker that jumps from a sound to nothing makes a click. The hum had its own fault: the page set it by where you stood, and never asked whether the game was paused.

**What fixed it**

```diff
@@ soundmix.js @@
  function stop() {
    if (!audio) return;
+   const old = audio;
+   const { gain } = bus.door;
+   gain.setValueAtTime(gain.value, old.currentTime);
+   gain.linearRampToValueAtTime(0, old.currentTime + LEAVE_S);
+   setTimeout(() => old.close().catch(() => {}), LEAVE_S * 1000 + 100);
    audio = null;
  …
  function places() {
+   const here = scene.phase === 'awake' && !scene.still;
```

Everything you hear now goes through one last volume knob, `bus.door`. Leaving turns that knob from where it is down to 0 over `LEAVE_S` seconds, and only then switches the machine off. `old` remembers which machine to switch off, because a new one may have been started by then. And `places()`, which sets the sounds of the room, now asks first whether the game is running: `still` is true while a card stops it, and then every one of them goes to 0.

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

## The bag sealed itself while you were away

Leaving the page in the middle of "Hold to seal" lets go of the bag. It used to be sealed anyway when you came back, at whatever weight was on the pan, though you had let go long before the ring was full. A sealed bag can't be opened again, so a light one was lost. Escape during the hold had the same fault. The phone was imitated in a browser for this; it hasn't been tried on a real one.

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ dom.js @@
! const start = performance.now();
  const step = () => {
-   if (button.closest('[inert]')) { stop(); return; } // something came up over the button
    const share = (performance.now() - start) / length;
```

`step` runs for every picture the screen draws, and fills the ring by how long ago you pressed. A browser draws nothing while its page is hidden, so `step` stops, but the clock doesn't. The finger's "I let go" went to the other app and never got here. Back on the page the next `step` found that a minute had gone by, so the ring was full, and the bag was sealed.

There was a check for a card on top of the button: `inert` marks things that can't be used for now. But opening the pause card takes the whole scale off the page, and a button that isn't on the page has nothing marked `inert` around it.

**What fixed it**

```diff
@@ dom.js @@
+ const ends = [[button, 'pointerup'], [button, 'pointerleave'], [button, 'pointercancel'], [window, 'blur'], [document, 'visibilitychange']];

+ if (!button.isConnected || button.closest('[inert]')) { stop(); return; }
```

`ends` is the list of everything that lets go of the button. `visibilitychange` is the browser saying that the page went out of sight, and `blur` that another window is in front, so both now end the hold at once. `isConnected` says whether the button is still on the page at all, and `!` turns it around: not on the page, so stop.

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

## The night went by behind the pause card

Pressing Escape while the mattress hold is filling lets go of the mattress. The pause card used to open with the finger still down, and the night went by behind it all the same.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8d8e4eb8c7e9).

**What was broken**

```diff
@@ room.js @@
  const step = () => {
!   const share = (performance.now() - started) / length;
    setRing(thing.id, share);
```

`step` fills the ring on the mattress, a little more for every picture the screen draws, until you lift your finger. It assumed that only a finger could end a hold. A key can open the pause card at the same moment, and the ring went on filling underneath.

**What fixed it**

```diff
@@ room.js @@
+ if (host.closest('[inert]')) { letGo(); stop(); return; } // something came up over the room
```

While a card is up, the page marks the room behind it `inert`, which means "can't be used for now". `closest` looks for that mark on the room and on everything around it. If it is there, the hold lets go, and `return` leaves before the ring is filled any further.

## The pot said to hold when you had to press

With "Hold to use" set to "Press on and off", the pot still said "Hold to pour". Whoever did that poured nothing while holding, and started the water by letting go: it then ran until the next press and soaked the pot. Now the pot says "Press to pour" with that setting, and "Hold to pour" without it.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a4660fb3b0e9).

**What was broken**

```diff
@@ closet.js @@
- ...base, box: [128, 396, 124, 92], mode: 'pour', verb: 'Hold to pour', stopVerb: page.toggles ? 'Press to stop' : 'Pouring', hintKey: 'pour',
```

`verb` is the word on the pot before you start, and `stopVerb` the word while the water runs. Only the
second one asked about the setting: `page.toggles` is true when it's "Press on and off". The first was fixed
text, so it said "Hold" to everybody.

**What fixed it**

```diff
@@ closet.js @@
+ ...base, box: [128, 396, 124, 92], mode: 'pour', verb: page.toggles ? 'Press to pour' : 'Hold to pour', stopVerb: page.toggles ? 'Press to stop' : 'Pouring', hintKey: 'pour',
```

Now both words ask the same question. When a setting changes what a button does, every word on that
button has to look at the setting.

## The shut closet turned see-through for a moment

The first time you touched a new game, the shut closet turned see-through for about a third of a second: the lamp, the shelf and the pot showed through its door while the rendered pictures took over from the flat drawing. What is behind the shut door now goes at once, and only the door, its frame and the wall fade.

*Fixed 23 December 2026.* [Pull request 334](https://github.com/SubparSalad/FeloniousActivity/pull/334), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/56ff93a2a8c5).

**What was broken**

```diff
@@ closet.css @@
! .pictures-in [data-part="shelf"],
! .pictures-in [data-part="lamp"],
! .pictures-in [data-part="door"],
  …
!   opacity: 0;
!   transition: opacity 0.38s ease;
```

The game starts out showing a flat drawing of the closet, and the rendered pictures arrive at your first touch. The drawing then fades away over the pictures. This is the stylesheet that does it. `opacity` says how solid something looks, from 1 (solid) to 0 (invisible), and `transition` makes the change from 1 to 0 take 0.38 seconds.

The rule names each part of the drawing, so each part fades **by itself**. The shelf, the lamp and the pot are drawn first and the door is drawn on top of them. While everything was solid, the door hid them. Halfway through the fade the door was half see-through, and so were the things under it, so you could see them through it.

**What fixed it**

```diff
@@ closet.js @@
+ root.classList.toggle('door-shut', !view.closet.opened);
  …
+         <g data-inside><rect x="96" y="${CEILING}" width="246" height="${FLOOR - CEILING}" fill="url(#closet-back)"/>
+         <path d="M96 ${FLOOR} L120 462 H320 L342 ${FLOOR} Z" fill="#23211d"/></g>
```

```diff
@@ closet.css @@
+ .door-shut.pictures-in [data-inside],
  …
+ .door-shut.pictures-in [data-part="shelf"],
+ .door-shut.pictures-in [data-part="lamp"],
  …
+   visibility: hidden;
```

The first line puts the label `door-shut` on the drawing while the closet is shut and takes it off when it's open. `!` means "not", so `!view.closet.opened` is "the closet is not opened".

The new rule applies only when the drawing has both labels: the door is shut **and** the fade is running (`.door-shut.pictures-in`, written with no space between them). `visibility: hidden` takes a part away at once, with no fading, so there is nothing left under the door to show through. The dark back wall and floor inside the closet were drawn in the same part as the door's frame, which still has to fade. They now have a mark of their own, `data-inside`, so the rule can take away just those.

With the door open there is no `door-shut` label, and everything fades as it did before. A new test reads which parts `closet.js` draws under the door, and fails if the rule leaves out one that is inside the closet.

## The strip pointed at an empty scale with a customer waiting

With a customer at the door and nothing on the table to weigh, the line at the top said to weigh their bag and pointed at the empty scale, while the product sat in the stash jar in the closet. Now it says to carry the jar to the table first.

*Fixed 23 December 2026.* [Pull request 284](https://github.com/SubparSalad/FeloniousActivity/pull/284), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/161892541c98), [2](https://github.com/SubparSalad/FeloniousActivity/commit/4dc0c112c852).

**What was broken**

```diff
@@ goals.js @@
!     return goal('rush', `${who} is waiting. Weigh ${size}`, 'table', 'scale');
```

`goal` makes the hint for the top line: what to say, and which thing to point at. When somebody is waiting and no bag
is ready, this answered "weigh it" every time. It took for granted that something was on the table to weigh, but the
harvest you start with sits in the stash jar in the closet until you carry it over.

**What fixed it**

```diff
@@ goals.js @@
+     const way = waysToFill(view, ui.rules.packages, [asked, ...accepted]).get(asked.id);
+     if (way.tray?.where === 'closet') return carry();
+     if (way.tray) return goal('rush', `${who} is waiting. Weigh ${size}`, 'table', 'scale');
```

`waysToFill` works out what each customer's bag can come from: a bag that is already sealed, or a tray with enough in
it, counting what is on the scale. If the only tray that can fill it is still in the closet, `carry()` gives the hint
that fetches the jar. Otherwise the line says weigh, as before. The first fix for this bug asked the same question its
own way, and was replaced by this one when the two changes met.

## The trays' names lay on top of the buds

With two trays on the table, their names lay on top of the buds at the bottom of the scale. A tap on the buds you could still see around them changed the tray instead of picking buds up, and on a small phone the names hid nearly all of them. Now the names have a row of their own under the table, and every bud you can see picks buds up.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3f7c9a39068e).

**What was broken**

```diff
@@ style.css @@
  .tray-tabs {
-   position: absolute;
-   left: 8px;
-   bottom: 6px;
-   right: 8px;
```

`.tray-tabs` is the row with the trays' names. `position: absolute` takes something out of the page's
ordinary stacking and pins it where you say, here 6 pixels above the bottom of the table. Nothing moves out
of its way, so it lay over whatever was drawn there, which was the tray with its buds. What is on top gets
the tap.

**What fixed it**

```diff
@@ style.css @@
  .station-table {
+   flex: 1;
+   display: flex;
+   flex-direction: column;
+ }
+ 
+ .station-board {
    position: relative;
```

The table is now a `column`: things inside it stand one under another. The first is a new box,
`station-board`, which holds the drawing and the two places you tap. The names come after it, so they can't
be on top of it.

```diff
@@ station.js @@
        <button class="zone tray-zone" data-act="add" tabindex="-1" aria-label="Add buds to the pan"></button>
+       </div>
```

`</div>` closes the new box right after the tap places, which leaves the row of names outside it.

## The words on things were not buttons

Every label in the room is a button now: pressing the words does the same as pressing the thing they are on. "Hold to pour", "Pick up", "Fill the pot", "Weigh and bag" and "Sleep until morning" looked like buttons, but only the drawing beside them worked. Somebody playing for the first time lost 5 of 12 presses to that before the first seed was in. The label over the scale also moved aside, so it no longer lies on a fresh harvest.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/11c134ec2c37).

**What was broken**

```diff
@@ room.js @@
  const hots = el('g', { class: 'hots' }, svg);
! const chips = el('g', { class: 'chips', 'pointer-events': 'none' }, svg);
```

The room is drawn in layers. `hots` holds an invisible touch area for every thing you can use, and `chips` holds the dark labels with the words. `pointer-events: none` means "let every touch go through", and it was put on the labels on purpose: a label must not get in the way of the thing behind it. The mistake was to think of a label as only a sign. It has round corners, a dark face and a verb, so everybody takes it for a button, and most of the time there was nothing behind it to catch the touch.

**What fixed it**

```diff
@@ room.js @@
+ const words = el('g', { class: 'words', 'aria-hidden': 'true' }, svg);

+ if (!area) area = el('rect', { class: 'word', 'data-thing': thing.id }, part.words);
```

There is a new layer, `words`, on top of the touch areas. For every label it holds an invisible rectangle of the same size and a little more. `data-thing` is the name of the thing the label belongs to, and the room already looks for that name wherever a finger comes down. So the rectangle needs no rules of its own: tapping, holding and dragging the words all work as they do on the thing.

```diff
@@ room.js @@
+ if (gapX >= gapY) padX = Math.min(padX, Math.max(0, gapX / 2));
+ else padY = Math.min(padY, Math.max(0, gapY / 2));
```

Two labels can stand close together. Each one's rectangle then stops half way to the other, so a finger between them always gets the nearer one.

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
