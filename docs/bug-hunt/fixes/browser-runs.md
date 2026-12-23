<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Browser prototype: warnings, words and your run

What the browser version tells you, and how it keeps the run you are playing.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**16 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A bag of the wrong size was handed over without a word](#a-bag-of-the-wrong-size-was-handed-over-without-a-word)
- [A continued run always opened at the closet](#a-continued-run-always-opened-at-the-closet)
- [A full device hid the run it was still holding](#a-full-device-hid-the-run-it-was-still-holding)
- [A session log's label could hold any characters](#a-session-logs-label-could-hold-any-characters)
- [Full storage lost progress while the page said your run was saved](#full-storage-lost-progress-while-the-page-said-your-run-was-saved)
- [One damaged value left the page on Starting for good](#one-damaged-value-left-the-page-on-starting-for-good)
- [The phone let you promise bud you didn't have](#the-phone-let-you-promise-bud-you-didnt-have)
- [The summary promised a harvest from a plant that had died](#the-summary-promised-a-harvest-from-a-plant-that-had-died)
- [When the seeds ran out, nothing said so](#when-the-seeds-ran-out-nothing-said-so)
- [A run saved in the middle of a haggle would not open](#a-run-saved-in-the-middle-of-a-haggle-would-not-open)
- [Copy the save copied nothing, yet said Copied](#copy-the-save-copied-nothing-yet-said-copied)
- [One full watering was called drowning](#one-full-watering-was-called-drowning)
- [The bed didn't warn you about somebody at your door](#the-bed-didnt-warn-you-about-somebody-at-your-door)
- [The button "Try other numbers" didn't say what it was](#the-button-try-other-numbers-didnt-say-what-it-was)
- [The page promised your run was saved, and an iPhone forgot it](#the-page-promised-your-run-was-saved-and-an-iphone-forgot-it)
- [The playtest page called a sick plant fine and an open door shut](#the-playtest-page-called-a-sick-plant-fine-and-an-open-door-shut)

## A bag of the wrong size was handed over without a word

A quarter could be handed to somebody who ordered an eighth, for the eighth's price, and nothing at the door said so. Now the Hand over prompt says which size they want whenever the bag in your hand is marked with another.

*Fixed 23 December 2026.* [Pull request 246](https://github.com/SubparSalad/FeloniousActivity/pull/246), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/eed34db33e75).

**What was broken**

```diff
@@ door.js @@
- list.push({ id: 'gap', … verb: 'Hand over', reason: page.heldBag ? '' : 'Bring a bag', … });
```

This line puts the gap in the door on the screen, the thing you tap to hand over the bag you hold. `page.heldBag` is the number of that bag, and the only question asked about it was whether there is one. The line never looked at the bag's size, and the game's rules only turn away a bag that is too light. So a quarter could go out for an order of an eighth without a word.

**What fixed it**

```diff
@@ door.js @@
+ const held = view.bags.find((b) => b.number === page.heldBag);
+ const asked = held && held.size !== door.caller.package
+   ? `They …` : '';
+ list.push({ id: 'gap', warning: asked, …
```

`find` goes through your bags for the one with that number, and `!==` means "is not the same as". When the size written on the bag isn't the one the caller ordered, `asked` holds a short message naming the size they want, and `warning` shows it at the gap. It warns without stopping you. It reads the size marked on the bag and never the true weight, which you couldn't know.

## A continued run always opened at the closet

A run you came back to always opened at the closet, even with somebody waiting at the door in the middle of a haggle, or with buds on the scale. Now Continue opens at the door when it stands open with somebody there, and at the table when buds are on the scale.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/703beca8dd77).

**What was broken**

```diff
@@ main.js @@
- room.goTo('closet', true);
```

This line is in `start`, the code that opens a run, whether it is new, continued or pasted in. `room.goTo` turns your view to one of the four places, and `true` means at once, without sliding there. The place was written in as `'closet'`, so what you had been doing made no difference.

**What fixed it**

```diff
@@ main.js @@
+ const at = … view.door.open && view.door.caller ? 'door' : … view.scale.reading > 0 ? 'table' : 'closet';
+ room.goTo(at, true);
```

Now the run itself picks the place. `a ? b : c` reads as "if a, then b, otherwise c", and `&&` means "and". With the door open and somebody there, you are at the door. If not, but the scale reads more than 0, there are buds on it, so you are at the table. Otherwise it is the closet, as before.

## A full device hid the run it was still holding

On a device whose storage was full to the last character, the browser prototype offered no Continue, though the run was still on the device. Now a full device is still read, and the run is there to go on with.

*Fixed 23 December 2026.* [Pull request 231](https://github.com/SubparSalad/FeloniousActivity/pull/231), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/edec5f57c5fc).

**What was broken**

```diff
@@ core.js @@
  try {
    real = globalThis.localStorage;
    real.setItem(`${KEY}try`, '1');
    real.removeItem(`${KEY}try`);
  } catch (error) {
-   real = null;
  }
```

When the page opens, it tests the browser's storage by writing a tiny value and taking it out again. `try` runs lines that might fail, and `catch` says what to do if they do. `real = null` means "there is no storage here". A full device refuses the test write but can still be read. The page took "no room to write" for "no storage at all", so it never looked for your run.

**What fixed it**

```diff
@@ core.js @@
+ const isFull = (error) => error?.name === 'QuotaExceededError' || …
  …
+   if (!isFull(error)) real = null; // a full device still holds what it held, and can be read
```

`isFull` looks at the name of the error to see whether it means there is no room left. Browsers use one of two names for that. Now only some other failure makes the page give up on storage, so a full device is read like any other and Continue is there. An automated test fills a pretend device to the last character and checks that the run is still offered.

## A session log's label could hold any characters

The C++ behind the browser prototype kept any characters it was sent as the label on a session log (the record of one sitting), though a label is meant to be letters and digits. Nobody playing would have met this, because the screens always send P1 and the page's JavaScript already removes other characters. Now the C++ keeps only letters and digits too, when it starts a new run.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8a9b8d22eef3).

**What was broken**

```diff
@@ Game.cpp @@
  void FGame::NewRun(std::uint64_t Seed, const std::string& Tester)
  {
      …
-     R.Tester = Tester;
```

`NewRun` sets up a fresh run. `Tester` is the label it is handed, something short such as F1 that stands for a play tester and is never a name. This line copied the text into the run exactly as it came. The only cleaning was in the JavaScript in front, so a command sent straight to the C++ skipped it.

**What fixed it**

```diff
@@ Game.cpp @@
+ R.Tester.clear();
+ for (const char Letter : Tester)
+ {
+     if ((Letter >= '0' && Letter <= '9') || … (Letter >= 'a' && Letter <= 'z'))
+     {
+         R.Tester += Letter;
```

The label now starts empty. `for` goes through the text one character at a time. `&&` means "and" and `||` means "or", so only a digit, a capital or a small letter gets added. The rule now sits in the C++ itself, where every new run is made, so it holds whoever sends the command. An automated test sends a label with an equals sign and a quote in it and checks that only letters and digits are left.

## Full storage lost progress while the page said your run was saved

When the device's storage filled up while you played, what no longer fit was kept only in the page's memory and was lost once the page closed, while the pause screen still said "Your run is saved as you play". Now the logs of older sittings make room for the run, oldest first. Where even that isn't enough, the pause and title screens say the run won't be kept and how to keep a copy.

*Fixed 23 December 2026.* [Pull request 231](https://github.com/SubparSalad/FeloniousActivity/pull/231), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/edec5f57c5fc).

**What was broken**

```diff
@@ core.js @@
  set(name, value) {
    if (real) {
      try {
        real.setItem(KEY + name, value);
        …
      } catch (error) {
-       // Full: keep it for as long as the page is open.
      }
    }
!   memory.set(name, value);
```

```diff
@@ core.js @@
- lasts: real !== null && !forgetsWhenItQuits(),
  …
- storageLasts: storage.lasts,
```

`set` writes one thing to the device. When the device refused because it was full, it tucked the thing into `memory`, which empties when the page closes, and told nobody. `lasts`, the page's answer to "will my run still be here later?", was worked out once, as the page opened. So the pause screen went on promising that the run was saved.

**What fixed it**

```diff
@@ core.js @@
  set(name, value) {
+   let full = false;
    …
+       return true;
      } catch (error) {
+       full = isFull(error); …
    …
+   return !full;
```

```diff
@@ core.js @@
+ const put = (name, text) => {
+   while (!storage.set(name, text())) {
+     const oldest = others.findIndex((entry) => !storage.waits(`log.${entry.id}`));
+     if (oldest < 0) break;
+     storage.remove(`log.${others.splice(oldest, 1)[0].id}`);
+   }
+ };
```

```diff
@@ core.js @@
+ lasts: (name) => !forgets && !memory.has(name),
  …
+ get storageLasts() { return storage.lasts('save'); }, // false too once storage is too full for the run
```

`set` now answers `false` when the device is full, because `!` means "not" and `full` is yes only then. `put` is new. `while` repeats for as long as there is no room for the write. Each round finds the oldest session log the device really holds, deletes it and tries again, and `break` stops when none is left. `lasts` is now asked again every time, so the pause and title screens can warn you when the run is only in memory.

## One damaged value left the page on Starting for good

One unreadable value in what the browser prototype keeps on your device, its list of sittings, left the page on "Starting…" for good. Now a list that can't be read counts as an empty one, and the page opens.

*Fixed 23 December 2026.* [Pull request 231](https://github.com/SubparSalad/FeloniousActivity/pull/231), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/edec5f57c5fc).

**What was broken**

```diff
@@ core.js @@
- const logIndex = () => JSON.parse(storage.get('logs') ?? '[]');
```

`logIndex` reads the list of your past sittings from the browser's storage, and `??` hands it an empty list to read when nothing is saved. `JSON.parse` turns the saved text back into a list. Given text it can't read, it raises an error, which stops whatever was running. The title page asks for this list while the game is still starting, so the start stopped halfway, before "Starting…" was taken off the screen. Reloading met the same value again.

**What fixed it**

```diff
@@ core.js @@
+ function logIndex() {
+   try {
+     const list = JSON.parse(storage.get('logs') ?? '[]');
+     return Array.isArray(list) ? list.filter(…) : [];
+   } catch (error) {
+     return [];
+   }
+ }
```

`try` runs the lines inside it, and if one of them raises an error, `catch` takes over and the page carries on. Text that can't be read now gives `[]`, an empty list. Text that can be read but isn't a list gives the same, and `filter` drops any entry that doesn't look like a sitting. The automated tests try several damaged values.

## The phone let you promise bud you didn't have

The phone let you say yes to an order you could not fill, with no word of it: a quarter with 5.8 g left, or two quarters with 13.2 g. The customer then came for nothing, or got a short bag. Now the order's card says there is not enough bud for it, counting the bags already promised to others, and Accept still works.

*Fixed 23 December 2026.* [Pull request 246](https://github.com/SubparSalad/FeloniousActivity/pull/246), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/eed34db33e75).

**What was broken**

```diff
@@ phone.js @@
! const cannot = reasonText(ui.view.can.accept);
  const answer = texted
-   ? `<div class="pair"><button class="btn primary" data-act="accept" …
```

This code draws an order's card on the phone, with its Accept button. The only thing it asked first was `cannot`, the game's one reason to refuse: having too little to sell to anyone. With any sealed bag, or enough bud for the smallest order, every order looked fine. It never compared this order's size with what you had, or counted what you had already promised.

**What fixed it**

```diff
@@ goals.js @@
+ export function canFill({ bags, trays, scale, orders }, packages, order) {
+   const promised = orders.filter((o) => ['Accepted', 'AtDoor', 'Haggling'].includes(o.status));
  …
+   return [...promised, order].map((o) => grams(o.package)).sort((a, b) => b - a).every((want) => {
```

`canFill` is a new function that answers yes or no. It takes the orders you have already said yes to, adds this one, and works through them from the biggest down. Each needs a sealed bag that is big enough, or else enough bud on one tray and an empty baggie to put it in. `every` gives a yes only if no order is left out.

```diff
@@ phone.js @@
+ const short = texted && !cannot && !canFill(ui.view, ui.rules.packages, order);
+   ? `${short ? '<p class="small bad">Not enough bud for this one yet</p>' : ''}<div class="pair">…
```

`!` means "not" and `&&` means "and". So `short` is true when the order still waits for your answer, nothing else stops you, and `canFill` says no. The card then prints the warning above its buttons. Accept is not switched off, because you may have a plant to cut before the knock.

## The summary promised a harvest from a plant that had died

A plant that died in the night could still be promised a harvest by the morning's summary, because the summary's line about the plant was picked at bedtime. Now the summary you wake up to says the plant died.

*Fixed 23 December 2026.* [Pull request 217](https://github.com/SubparSalad/FeloniousActivity/pull/217), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/703beca8dd77).

**What was broken**

```diff
@@ Game.cpp @@
  R.Summary = FSummary();
! WritePlantLine();
  …
  while (Now() < Morning && !R.Economy.bEvicted)
  {
      Advance(…);
  …
          HourPassed();
```

This runs when you go to bed. `WritePlantLine` picks the summary's one sentence about your plant, and it ran before the night had happened. Only then does the `while` loop, which repeats for as long as its test is true, move the clock on an hour at a time until morning. A plant can die in one of those hours, and nothing picked the sentence again. So a plant that was ripe at bedtime was still called ready in the morning, and the news of its death waited a whole day for the next summary.

**What fixed it**

```diff
@@ Game.cpp @@
+ if (R.Today.bPlantDied)
+ {
+     // It died in the night. The line from bedtime may promise a harvest, …
+     WritePlantLine();
+ }
  WriteMoneyLine(bPassedOut);
```

`if` runs the lines between the braces only when the thing in the brackets is true. `bPlantDied` is a yes or no note that the game sets when the plant dies, and `//` starts a note for whoever reads the code, which the computer skips. Once the night is over, a death now makes the game pick the sentence a second time, so the summary says what happened. The automated tests check this.

## When the seeds ran out, nothing said so

The seed packet holds three, and when they were gone nothing said so: the closet, the goal strip and the end of the day stayed quiet while the run went on to eviction. Now all three say there are no seeds left. The goal strip still puts other jobs first, and also a rent that is nearly due and not yet covered.

*Fixed 23 December 2026.* [Pull request 246](https://github.com/SubparSalad/FeloniousActivity/pull/246), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/eed34db33e75), [2](https://github.com/SubparSalad/FeloniousActivity/commit/443eaf20c378).

**What was broken**

```diff
@@ closet.js @@
- … name: 'Seed packet', … view.pot.seeds < 1 ? reasonText('NoSeeds') : '', …
@@ morning.js @@
- if (!pot.planted) return 'Nothing planted';
@@ goals.js @@
! return goal('rent', days <= 0 ? 'Rent is due today' : …);
```

The packet on the closet shelf knew why it couldn't be picked up, but a reason like this one only appeared when you tapped. The card at the end of the day asked whether anything was planted and never how many seeds were left. The goal strip, the line that says what to do next, had nothing for an empty packet, so when nothing else came first it went on telling you about the rent.

**What fixed it**

```diff
@@ closet.js @@
+ … showReason: !view.pot.planted && view.pot.seeds < 1, …
@@ morning.js @@
+ if (!pot.planted) return seeds === 0 ? 'No seeds left' : 'Nothing planted';
@@ goals.js @@
+ const rentPressing = view.rent.daysUntil <= 1 && view.jar.cents < view.rent.cents;
+ if (!pot.planted && pot.seeds === 0 && !rentPressing) return goal('noseeds', 'No seeds left to plant');
```

`showReason` puts the words on the shelf without waiting for a tap, here when the pot is empty and so is the packet. `!` means "not", `&&` means "and", `===` asks whether two things are exactly the same, and `? :` picks the first phrase on a yes and the second on a no. `return` hands back an answer and stops there, so with an empty pot and no seeds the strip doesn't reach the rent line. The `rentPressing` test, added by a second commit, lets the rent line through when rent is due within a day and the jar is short.

## A run saved in the middle of a haggle would not open

A change to the browser prototype would have stopped a run saved in the middle of a haggle from opening: the page would have gone round in circles. A second look caught it before anybody met it. Such a run now opens, and the haggle goes on.

*Fixed 22 December 2026.* [Pull request 111](https://github.com/SubparSalad/FeloniousActivity/pull/111), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/91e9f10e5926).

**What was broken**

```diff
@@ Game.cpp @@
- if (Order != nullptr && !Order->bDoorAnswered)
  {
      Greet(OrderId);

  void FGame::Greet(int OrderId)
  {
      …
-     EconomySim::AnswerDoor(R.Economy, Setup(), OrderId, Events);
-     Handle(Events);

  void FGame::Handle(const EconomySim::FEvents& Events)
  {
      …
!     UpdateDoor();
```

The first lines are from `UpdateDoor`, which runs when something may have changed at the door. With the door open, it greeted any customer whose order was not yet marked as having seen you. `Greet` asked the selling rules to set that mark, but they refuse once a haggle has begun, and `Greet` never checked their answer. It then called `Handle`, which ends by running `UpdateDoor` again. The mark was still missing, so the three kept calling each other and never finished.

The earlier page had noted down whom it had greeted in a place of its own, so an order in its saves had no mark.

**What fixed it**

```diff
@@ Game.cpp @@
+ EconomySim::FEvents Events;
+ if (EconomySim::AnswerDoor(R.Economy, Setup(), OrderId, Events))
  {
+     Log(SessionSim::DoorAnswered(OrderId));
+     Handle(Events);
      Greet(OrderId);
```

`UpdateDoor` now does the asking itself, and `if` lets the greeting happen only when the answer is yes. `AnswerDoor` says yes only the first time, for a customer waiting at the door, so somebody already haggling is left alone and there is no circle. An automated test keeps a real save from the earlier page, opens it, finishes the haggle and plays two more days.

## Copy the save copied nothing, yet said Copied

In the browser prototype, "Copy the save" copied nothing if you pressed it before Continue, and still said "Copied". A save that a message app had broken into lines would not open, and "Copy the report", pressed too soon, copied the words "Working it out…". Now the save is copied even before Continue, a broken-up save opens, and the report button waits for the report.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e7c96633f15d).

**What was broken**

```diff
@@ core.js @@
- exportSave: () => numbers.join(ask('save').save, playing),
- importSave: (text) => open(String(text).trim()),
```

```diff
@@ cards.js @@
- copy: (button) => copyText(at('report').textContent, button, at('report')),
```

`exportSave` gives "Copy the save" its text by asking the running game for its save. Before you press Continue no game is running yet, so the text was empty, and copying empty text counts as working. `importSave` opens a pasted save. `trim` only cuts spaces and line breaks off the two ends, so one in the middle stayed and spoiled the save. The report button copied whatever the box showed at that moment.

**What fixed it**

```diff
@@ core.js @@
+ exportSave() {
+   const { save } = ask('save');
+   return save ? numbers.join(save, playing) : storage.get('save') ?? '';
+ },
+ importSave: (text) => open(String(text).replace(/\s+/g, '')),
```

```diff
@@ cards.js @@
+ at('copy').disabled = true; // until there is something to copy
  …
+ at('copy').disabled = !report;
```

With no game running, `exportSave` now takes the save stored on the device, the one Continue would open. `a ? b : c` reads as "if a, then b, otherwise c", and `??` means "if there is nothing there, use this instead". `replace(/\s+/g, '')` removes every space and line break, wherever it sits. The report button is switched off (`disabled`) until there is a report to copy.

## One full watering was called drowning

One full watering could end the day with the summary saying your plant was drowning. Now that line is only for a pot that was still soaked in the morning and got more water anyway.

*Fixed 22 December 2026.* [Pull request 111](https://github.com/SubparSalad/FeloniousActivity/pull/111), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/774afc0945d1), [2](https://github.com/SubparSalad/FeloniousActivity/commit/91e9f10e5926).

**What was broken**

```diff
@@ Game.cpp @@
- else if (Plant.RootWetness > Rules.WaterComfortMax)
  {
-     Situation = "Summary_Soggy";
  }
```

```text
The pot stayed soaked all day and the leaves are hanging. That's drowning, not thirst.
```

At bedtime the game picks one sentence about your plant, and this is how it chose the one above. `else if` means "otherwise, if this is true". `RootWetness` is how wet the roots have been lately, and `WaterComfortMax` is the most the plant likes. One full watering could leave the roots above that in the evening, and the game asked nothing else, so it reported a whole day of drowning.

**What fixed it**

```diff
@@ Game.cpp @@
+ Tomorrow.bWokeSoaked = RootsSoaked();
  …
+ R.Today.bWatered = true;
  …
+ else if (R.Today.bWokeSoaked && R.Today.bWatered && …)
```

`&&` means "and", so every part has to be true. Each night the game now notes in `bWokeSoaked` whether the roots are already too wet as the new day begins. The first commit stopped there, but watering once and then going back to bed at 8 the next morning still got the line. The second commit added `bWatered`, a note that you watered that day, so the line now means more water on a pot that was already soaked.

## The bed didn't warn you about somebody at your door

The bed in the browser prototype warned you about a customer who was still on the way, but said nothing about one already at your door. You could go to bed and lose the sale without any warning. Now the bed warns about whoever is at the door first, then about the next one on the way.

*Fixed 22 December 2026.* [Pull request 153](https://github.com/SubparSalad/FeloniousActivity/pull/153), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e7c96633f15d).

**What was broken**

```diff
@@ bed.js @@
  const { coming, prompt } = view.mattress;
  …
- warning: coming ? `… is coming at ${core.clockText(coming.visitMinute)}` : null,
```

This is where the bed gets the words of its warning. `coming` is the next order you said yes to that has yet to arrive. `a ? b : c` reads as "if a, then b, otherwise c", and `null` here means no warning. Once a customer reached the door they no longer counted as coming, and nothing here ever looked at the door.

**What fixed it**

```diff
@@ bed.js @@
+ const { knocking, caller } = view.door;
  …
+ const warning = caller ? `${nameOf(caller.customer)} is still at the door`
+   : knocking ? 'Somebody is at the door'
+     : coming ? `${nameOf(coming.customer)} is coming at ${core.clockText(coming.visitMinute)}` : null;
```

Now the bed looks at the door first. `caller` is who you can see with the door open, so the warning can name them. `knocking` means somebody is behind a shut door, so it can only say "Somebody". When there is nobody at the door, it talks about who is coming, as before.

## The button "Try other numbers" didn't say what it was

A button on the title page of the browser prototype was called "Try other numbers", which didn't say what it was. It's now called Sandbox, on every page that mentions it.

*Fixed 22 December 2026.* [Pull request 182](https://github.com/SubparSalad/FeloniousActivity/pull/182), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/b99373131369).

**What was broken**

```diff
@@ cards.js @@
- <button class="btn wide" data-act="sliders">Try other numbers</button>
```

This line puts a button on the title page, and the words before `</button>` are what you read on it. "Try other numbers" didn't say what was behind it: sliders that change a few of the game's numbers for a run of your own.

**What fixed it**

```diff
@@ cards.js @@
+ <button class="btn wide" data-act="sliders">Sandbox</button>
@@ sliders.js @@
+ root.innerHTML = `<div class="screen-head"><h2>Sandbox</h2>…
+ <div class="screen-body"><p class="dim">Play by your own rules. The normal game stays as it is.</p>
```

Only the words changed. `data-act="sliders"` says what the button does, and that part stayed the same. The screen it opens is now headed Sandbox too, with a new sentence that says what it is for.

## The page promised your run was saved, and an iPhone forgot it

In Safari, and in any browser on an iPhone, the pause screen said "Your run is saved as you play", but the run was gone once the browser was closed, because the game's page is shown inside another one. Now the page says that this browser forgets your run, and how to keep a copy.

*Fixed 22 December 2026.* [Pull request 168](https://github.com/SubparSalad/FeloniousActivity/pull/168), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7eb2b3ff1c3d).

**What was broken**

```diff
@@ core.js @@
- lasts: real !== null,
@@ cards.js @@
- <p class="dim small">Your run is saved as you play.</p>
```

`lasts` is the page's answer to "will this run still be here next time?". `real` is the browser's own storage and `null` means there is none, so any browser with storage got a yes. That took "I can write it down" for "it will still be there". Safari throws away what a page inside another site's page has stored as soon as it quits, and the pause screen printed its promise without asking anything.

**What fixed it**

```diff
@@ core.js @@
+ function forgetsWhenItQuits() {
+   const { navigator, location } = globalThis;
+   return /^Apple/.test(navigator?.vendor) && Array.from(location?.ancestorOrigins ?? []).some(…);
+ }
  …
+ lasts: real !== null && !forgetsWhenItQuits(),
@@ cards.js @@
+ ${core.storageLasts ? '<p class="dim small">Your run is saved as you play.</p>' : FORGETS}
```

A `function` is a named set of steps, and this new one asks two things: is this one of Apple's browsers, and is the page shown inside a page from another site? `&&` means both must be true. `!` means "not", so `lasts` is now a yes only where there is storage and it isn't the forgetting kind. The pause screen now asks for that answer (`storageLasts`) and uses `? :` to show the promise on a yes, or the warning named `FORGETS` on a no. The title page shows the same warning.

## The playtest page called a sick plant fine and an open door shut

The step-through page, which goes through a playtest one moment at a time, could call an unwell plant fine and could say nobody had opened the door when it was open. Some logs also had their page saved in the wrong place or over another log's page. Now it says what is wrong with the plant, knows the door was opened, and puts each log's page beside it.

*Fixed 22 December 2026.* [Pull request 119](https://github.com/SubparSalad/FeloniousActivity/pull/119), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/dc3d57760512).

**What was broken**

```diff
@@ walk.js @@
- moment.lines.push(`No text, no order, and ${…some((pot) => pot.planted) ? 'the plant was fine' : …}.`);
```

For a quiet stretch the page wrote this sentence. `some` asks whether any pot in the list passes a test, and the only test was whether something was planted in it. Nothing looked at how the plant was doing, so one with hanging leaves was still "fine".

```diff
@@ walk.js @@
- for (const open of now.orders ?? []) orders.set(…, package: open.package });
  …
! outcome(step, order.opened ? `${who} left with nothing` : `${who} gave up knocking`, …);
```

A sitting can go on from a save with somebody already at an open door. The first line noted the orders that were waiting, but not whether the door had been opened to them. If that customer then left without being shown a bag in this sitting, `order.opened` had never been set, so the page wrote that they gave up knocking and that nobody opened the door.

```diff
@@ replay-session.sh @@
- Page="$(realpath -s "${Log%.*}").walk.html"
```

This line names the page after the log. `${Log%.*}` cuts the path off at its last dot, to lose an ending such as `.log`. But the last dot can be in a folder's name, so a log with no ending inside `my.logs` got a page called `my.walk.html`, outside that folder. And `F1.log` and `F1.txt` both made `F1.walk.html`, one on top of the other.

**What fixed it**

```diff
@@ walk.js @@
+ const signs = signsOf(pot);
+ if (signs.length > 0) moment.lines.push(`The plant had ${listed(signs)}.`);
+ if (pot.soaked) moment.lines.push('The soil was soaked.');
```

`signsOf` lists what somebody looking at the plant would see wrong, such as hanging leaves or burnt tips. If the list has anything in it (`length` counts it), the page says so, and soaked soil gets a sentence of its own. And the sentence quoted above now says there was nothing to do in the pot, where it said the plant was fine.

```diff
@@ Walk.h @@
+ Json.Bool("opened", Order.bDoorAnswered || Order.Status == EconomySim::EOrderStatus::Haggling);
@@ walk.js @@
+ for (const open of now.orders ?? []) orders.set(…, opened: open.opened });
  …
+ case 'Visitor.SentAway':
+   order.opened = true;
```

`Walk.h` is the C++ that hands the game's facts to the page. For every order it now says whether the door was opened to that customer. `||` means "or", and an order being haggled over counts as well, since nobody haggles through a shut door. The page keeps that note, and sending somebody away or answering their haggle marks the door as opened too.

```diff
@@ replay-session.sh @@
+ Folder="$(realpath -s "$(dirname "$Log")")"
+ Name="$(basename "$Log")"
+ Page="$Folder/${Name%.*}.walk.html"
+ if [[ -z "${Name%.*}" || " ${PAGES[*]} " == *" $Page "* ]]; then
+   Page="$Folder/$Name.walk.html" # F1.log and F1.txt each keep a page of their own
+ fi
```

The path is now split into its folder (`dirname`) and the file's name (`basename`), and only the name loses its ending. If this run already made a page of that name, or cutting the ending would leave nothing, the whole name is kept. The same commit also stopped odd names in a damaged log from printing nonsense, and stopped pours by different players or into different pots being counted as one.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
