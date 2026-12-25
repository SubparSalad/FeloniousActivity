<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Browser prototype: warnings, words and your run

What the browser version tells you, and how it keeps the run you are playing.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**43 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A customer who walked off left their bag on your mind](#a-customer-who-walked-off-left-their-bag-on-your-mind)
- [A finished jar was taken for a half-poured one](#a-finished-jar-was-taken-for-a-half-poured-one)
- [A friend was left on the title after the age question](#a-friend-was-left-on-the-title-after-the-age-question)
- [A friend's second pot got the first pot's answer](#a-friends-second-pot-got-the-first-pots-answer)
- [A new plant could start half trimmed](#a-new-plant-could-start-half-trimmed)
- [A new run was stuck behind the old run's seed shelf](#a-new-run-was-stuck-behind-the-old-runs-seed-shelf)
- [A pot that was taken away stayed on the page](#a-pot-that-was-taken-away-stayed-on-the-page)
- [A second tab brought the deleted sticker book back](#a-second-tab-brought-the-deleted-sticker-book-back)
- [A sleeping laptop emptied the friends room](#a-sleeping-laptop-emptied-the-friends-room)
- [Bagging from a half-poured tray stopped the jar curing](#bagging-from-a-half-poured-tray-stopped-the-jar-curing)
- [Delete everything left your own run behind on the friends page](#delete-everything-left-your-own-run-behind-on-the-friends-page)
- [One soaked pot made every pot look soaked](#one-soaked-pot-made-every-pot-look-soaked)
- [The counter missed the day after Delete everything](#the-counter-missed-the-day-after-delete-everything)
- [The game sent you to bed while Val was on her way](#the-game-sent-you-to-bed-while-val-was-on-her-way)
- [The page could not tell which seed fits which pot](#the-page-could-not-tell-which-seed-fits-which-pot)
- [The pot said "Dry by morning" two hours too early](#the-pot-said-dry-by-morning-two-hours-too-early)
- [Your friends run went old once somebody else hosted](#your-friends-run-went-old-once-somebody-else-hosted)
- ["Make rent" with the rent already made](#make-rent-with-the-rent-already-made)
- ["Not enough bud" for a bag on the table](#not-enough-bud-for-a-bag-on-the-table)
- [A bag of the wrong size was handed over without a word](#a-bag-of-the-wrong-size-was-handed-over-without-a-word)
- [A continued run always opened at the closet](#a-continued-run-always-opened-at-the-closet)
- [A full device hid the run it was still holding](#a-full-device-hid-the-run-it-was-still-holding)
- [A green tick for shutting out a customer](#a-green-tick-for-shutting-out-a-customer)
- [A new price reached the customer already at the door](#a-new-price-reached-the-customer-already-at-the-door)
- [A new text counted as read before you saw it](#a-new-text-counted-as-read-before-you-saw-it)
- [A session log's label could hold any characters](#a-session-logs-label-could-hold-any-characters)
- [A thought covered the question](#a-thought-covered-the-question)
- [Full storage lost progress while the page said your run was saved](#full-storage-lost-progress-while-the-page-said-your-run-was-saved)
- [Lenny wished you a good evening at noon](#lenny-wished-you-a-good-evening-at-noon)
- [One damaged value left the page on Starting for good](#one-damaged-value-left-the-page-on-starting-for-good)
- [The last sale's money popped up again](#the-last-sales-money-popped-up-again)
- [The phone let you promise bud you didn't have](#the-phone-let-you-promise-bud-you-didnt-have)
- [The strip asked for a bag you couldn't make](#the-strip-asked-for-a-bag-you-couldnt-make)
- [The summary promised a harvest from a plant that had died](#the-summary-promised-a-harvest-from-a-plant-that-had-died)
- [The trimming screen drew buds that weren't there](#the-trimming-screen-drew-buds-that-werent-there)
- [When the seeds ran out, nothing said so](#when-the-seeds-ran-out-nothing-said-so)
- [A run saved in the middle of a haggle would not open](#a-run-saved-in-the-middle-of-a-haggle-would-not-open)
- [Copy the save copied nothing, yet said Copied](#copy-the-save-copied-nothing-yet-said-copied)
- [One full watering was called drowning](#one-full-watering-was-called-drowning)
- [The bed didn't warn you about somebody at your door](#the-bed-didnt-warn-you-about-somebody-at-your-door)
- [The button "Try other numbers" didn't say what it was](#the-button-try-other-numbers-didnt-say-what-it-was)
- [The page promised your run was saved, and an iPhone forgot it](#the-page-promised-your-run-was-saved-and-an-iphone-forgot-it)
- [The playtest page called a sick plant fine and an open door shut](#the-playtest-page-called-a-sick-plant-fine-and-an-open-door-shut)

## A customer who walked off left their bag on your mind

When a customer who was haggling gave up and left, the game went on remembering the bag you had held out to them, so later lines about customers could name that bag's bud. The bag is now forgotten as they leave.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 403](https://github.com/SubparSalad/feloniousactivity/pull/403), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4492e7559a22).

**What was broken**

```diff
@@ Game.cpp @@
  EconomySim::AdvanceTo(R.Economy, Setup(), Minute, Events);
  Handle(Events);
```

`AdvanceTo` moves the clock on, and everything that happens in that time comes back in `Events`, a customer giving up
included. `Handle` tells you about each one. The game also keeps `R.OfferedBag`, the number of the bag in a
haggling customer's hand, and nothing here set it back to 0 when they left on their own.

**What fixed it**

```diff
@@ Game.cpp @@
+ if (R.OfferedBag != 0 && std::none_of(R.Economy.Orders.begin(), R.Economy.Orders.end(),
+ 	[](const EconomySim::FOrder& Order) { return Order.Status == EconomySim::EOrderStatus::Haggling; }))
+ {
+ 	... SettleBag(...);
+ }
```

`std::none_of` answers yes when not one item in a list passes a test, here "is this order still haggling?". If a bag
is remembered but nobody is haggling, `SettleBag` sets `R.OfferedBag` back to 0, and takes the bag off the table if
the wait ended in a sale. It came with the haggling work, and a test now guards it:
`Tools/prototype/build/lamp-and-bag.test.mjs`.

## A finished jar was taken for a half-poured one

A jar that already had its harvest, and had been bagged from, was taken for a half-poured one. The jar screen picked it and then refused every bud. Now only the jar being filled counts as half poured.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d58df5be5831).

**What was broken**

```diff
@@ jars.js @@
- const half = view.jars.find((v) => v.grams > 0 && v.grams < holds(v) - 0.05);
```

The jar screen picks which jar you stand at. It guessed that any jar with something in it, but less than it holds, was half poured. A finished jar with a bag taken out looks just like that, so the guess was wrong.

**What fixed it**

```diff
@@ jars.js @@
+ const half = view.jars.find((v) => v.pouring); // less than it holds can also mean bagged from, or dried out
@@ Drying.cpp @@
+ if (Poured > 0.f)
+ {
+   Json.Bool("pouring", true); // the one being filled: a jar with less than it holds may be done
+ }
```

The game's core knows which jar is being filled, so now it says so with a `pouring` mark, and the screen reads the mark. Ask the part that knows instead of guessing from a weight.

## A friend was left on the title after the age question

On a website that asks the age question, a friend who joined a room with the game paused, or at the end of a day, was left on the title after saying yes, until the host's game moved or they pressed **New run**. And if the host left while the friend was still on the question, the friend became the host, and saying yes opened the room with no morning card. Tried in the browser with the question switched on. The question is switched off today.

*Fixed 24 December 2026.* [Pull request 455](https://github.com/SubparSalad/FeloniousActivity/pull/455), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/8fa418bd56cb), [2](https://github.com/SubparSalad/FeloniousActivity/commit/11a53686ad46).

**What was broken**

```diff
@@ member.js @@
- if (at.view.phase === 'title') {
-   if (!entered && !hosting && at.open !== 'age') at.game.resume(); // a website asks its age question first
- } else at.take(answer(true, '', changed, cues));
```

A friend's screens are let into the run by `show`, and `show` only runs when something new arrives from the room. While the age question was up, `show` rightly did nothing. Saying yes then led to the title, but saying yes sends nothing to the room. With the game paused, or a day over, nothing new arrived, so nobody ever looked again.

**What fixed it**

```diff
@@ member.js @@
+ function walkIn(at) {
+   if (at.view.phase === 'title' && !entered && !asking() && (!hosting || (running() && !stalled()))) at.game.resume();
+   if (at.view.phase !== 'title') entered = true;
+ }
  …
+ const at = page();
+ if (at && inRoom && !catching && real.view().phase !== 'title') walkIn(at);
```

`walkIn` does the letting in, and it is now also called from `beat`, the room's clock, which runs ten times a second whether or not anything arrives. `entered` remembers that the screens have been in, so quitting to the title stays there. `asking()` is true while the question is up, and until the page has walked in, the screens are no longer told anything of the run (`tellPage`), so the morning card isn't skipped.

## A friend's second pot got the first pot's answer

A friend's window decided what to refuse by looking at the first pot only, even when the command named another. It now looks at the pot the command names.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/78c0b9c2ca9b).

**What was broken**

```diff
@@ friends/member.js @@
- return !line.endsWith(' end') && CAN.has(verb) ? view.can?.[verb] : '';
```

`view.can` holds why each thing can't be done right now, such as "the pot already has soil". It is about the first pot. A command like `soil Pot2` was checked against it, so a full first pot refused soil for an empty second one.

**What fixed it**

```diff
@@ friends/member.js @@
+ const one = /^Pot\d$/.test(words.at(-1)) ? view.pots?.find((pot) => pot.key === words.pop()) : null;
+ return words.at(-1) !== 'end' && CAN.has(verb) ? one?.can[verb] ?? view.can?.[verb] : '';
```

The first line looks at the last word of the command. `/^Pot\d$/` is a pattern meaning "Pot followed by one digit", and if it matches, `one` becomes that pot. The second line then asks that pot first; `??` means "if there is no answer there, use the next one".

## A new plant could start half trimmed

With a friend in the room, the cuts of a trim you stopped half way are kept on your own device. If your friend harvests that plant and a new one grows, your next trim may start with the old plant's cuts already made. It was read from the code, and a test then showed it. Now the trim screen notes which plant the cuts came from, and a new plant starts with none.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 414](https://github.com/SubparSalad/FeloniousActivity/pull/414), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/3995c5e5b6fe), [2](https://github.com/SubparSalad/FeloniousActivity/commit/0b54c0a0a532).

**What was broken**

```diff
@@ trim.js @@
  const saved = store.read(TRIM_DRAFT);
- if (!results.length && Array.isArray(saved)) results = saved.slice(0, total);
```

The cuts of a trim you stopped half way are kept, so they are still there when you come back. The code that brought
them back never asked which plant they were cut from. They were thrown away when your own window sowed a seed or
finished a trim. With friends, somebody else's window can do both, and yours was never told.

**What fixed it**

```diff
@@ trim.js @@
+ const plantIn = (view, run) => ({
+   run,
+   harvests: view.trays.filter((t) => t.key.startsWith('Tray')).length,
+   seeds: view.packets ? view.packets.kinds.reduce((sum, kind) => sum + kind.left, 0) : view.pot.seeds,
+ });
+ const newPlant = (was, now) => was.run !== now.run || was.harvests !== now.harvests || now.seeds < was.seeds;
  …
+ const now = plantIn(ui.view, ui.core.truth().seed);
+ if (plant && newPlant(plant, now)) forget();
```

The game gives a plant no number, so `plantIn` notes three things. Every harvest adds a tray. Sowing uses up a
seed, which covers a plant that died and was cleared. The run's own number (the seed its dice start from) covers a
run somebody else started. The trim screen keeps the three beside the cuts, and when it opens it compares them with
what they are now. `||` means "or": if any one says this is
a new plant, `forget` throws the old cuts away. One case still slips through: a plant that dies and is sown again
after more seeds have arrived in between.

## A new run was stuck behind the old run's seed shelf

Starting a new run after one with a full shelf of seed envelopes brought the old shelf up again. The new run has no envelopes, so there was nothing to tip out and no way past the screen. Now a new run starts with no shelf.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ GameView.cpp @@
  if (HasLooseSeeds())
  {
    …
!   Part("envelopes", Json.Close().Close().Text());
  }
```

The game tells the page what to draw in parts, and the page keeps each part until it is told something new. This told the page about the shelf when the run had loose seeds, and said nothing at all when it had none. So after a new run the page still held the old shelf, with its "one too many", and opened it.

**What fixed it**

```diff
@@ GameView.cpp @@
+ else
+ {
+   Part("envelopes", "null"); // said when there is none too: the page keeps the last run's shelf otherwise
+ }
```

`else` runs when the `if` above it didn't. `null` means "nothing here", so the page is now told that the old shelf is gone. Leaving something out is not the same as saying it is empty.

## A pot that was taken away stayed on the page

After the extra pots or the second lamp were taken away in the Sandbox, or a new game was started, the page was still told about them. It is now told that they are gone.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/78c0b9c2ca9b).

**What was broken**

```diff
@@ GameView.cpp @@
- Part("lamps", Lamps.Close().Text());
- }
```

The list of pots was only sent while there was more than one. The page keeps whatever it was last told about a part, so when the list simply stopped coming, the page went on believing in the second pot.

**What fixed it**

```diff
@@ GameView.cpp @@
+ else
+ {
+ 	Part("pots", "null");
+ 	Part("lamps", "null");
+ }
```

`else` is what happens when the `if` above it isn't true: here, when there is only one pot and one lamp. It now sends `null`, which means "nothing here", and that replaces the old list.

## A second tab brought the deleted sticker book back

With the game open in two tabs, **Delete everything** in one used not to last: a new run in the other stored the old sticker book again, with the names in it. The other tab now starts over. With a run on, it first shows that the run was deleted, and reloads at the button.

*Fixed 24 December 2026.* [Pull request 435](https://github.com/SubparSalad/FeloniousActivity/pull/435), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c91188131deb).

**What was broken**

```diff
@@ cover.js @@
! window.addEventListener('storage', check); // another tab took the run, or deleted it
```

A `storage` event is the browser telling a tab that another tab changed what is stored. This line only used it to put a card over the game. The tab still held its own copy of the sticker book in memory, and its next run wrote that copy back, so names you had deleted came back.

**What fixed it**

```diff
@@ cover.js @@
+ if (deletedElsewhere(event) && shown !== 'deleted') window.location.reload();
```

`reload` opens the page afresh, so nothing held in memory survives it. `deletedElsewhere` asks whether the change was a deletion of everything: it looks for the removal of things the game never removes otherwise, such as the sticker book. If the card that says the run was deleted is up, its button does the same reload, so you get to read the card first.

## A sleeping laptop emptied the friends room

When the computer that runs the room went to sleep for a while (a closed laptop, say) and woke up, the room thought every player had been silent all that time. It took them all out, without telling them. In 23 of 25 tries the room was still empty a minute later. Found by the second reader of the steadiest-host change, by stopping the pretend clock for 60 seconds.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/579a7261e5a0).

**What was broken**

```diff
@@ room.js @@
  beat() {
    for (const [id, p] of players) if (now() - p.heard > time.GoneMs) this.leave(id);
```

This is in `Tools/prototype/web/friends/room.js`. `beat` runs twice a second. `p.heard` is when the room last heard from a player, and anybody quiet for longer than `GoneMs` is taken out. After a sleep, "now" has jumped ahead, so everybody looks as if they had been quiet for the whole sleep.

**What fixed it**

```diff
@@ room.js @@
+ const slept = now() - lastBeat;
+ lastBeat = now();
+ if (slept > time.GapMs) {
+   for (const p of players.values()) {
+     p.heard += slept;
+     p.asked = [];
+   }
+ }
```

The room now remembers when it last ran. If that is much longer ago than half a second, the room itself was asleep. It adds the lost time to each player's `heard`, as if the clock had stopped, and forgets the questions it was still waiting on. So nobody is taken out, and nobody's connection gets the blame.

## Bagging from a half-poured tray stopped the jar curing

Sealing bags out of a half-poured tray could leave the jar expecting more bud than was left, so the harvest never counted as jarred and couldn't cure. Now the jar is trimmed to what is left, and closes when nothing more can go in.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d58df5be5831).

**What was broken**

```diff
@@ Game.cpp @@
  Cue(FJson().Object().Str("cue", "BagSealed").Int("number", Sealed.Number).Close().Text());
! Saved();
```

This runs after a bag is sealed. It saved the game without telling the half-poured jar that bud had left the tray. The jar's count of poured grams could then be bigger than the whole harvest, and the rest it waited for didn't exist.

**What fixed it**

```diff
@@ Game.cpp @@
+ ClampPour(*Tray);
@@ Drying.cpp @@
+ const float Loose = LooseGrams(Tray);
+ Look->second.Poured = Loose < Crumbs ? 0.f : std::min(Look->second.Poured, Loose);
+ if (Look->second.Poured > 0.f && Loose - Look->second.Poured <= PourDone)
+ {
+   JarHarvest(Tray);
+ }
```

`std::min` takes the smaller of two numbers, so the jar never holds more than there is. If nothing is left to pour, `JarHarvest` moves the harvest into its jar, where it cures.

## Delete everything left your own run behind on the friends page

On the page for playing with friends, **Delete everything** used to say "Everything is deleted" and delete only the friends run, leaving your own run, sticker book, settings and logs on the device. It now deletes all of it, from either page.

*Fixed 24 December 2026.* [Pull request 435](https://github.com/SubparSalad/FeloniousActivity/pull/435), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c91188131deb).

**What was broken**

```diff
@@ settings.js @@
! for (const key of keys) if (key.startsWith(OURS) || key.startsWith('crew/')) localStorage.removeItem(key); …
```

This line deletes what the game keeps: it goes through the names of everything stored for the page and removes the game's. The friends page changes what those functions do, so that a friends run never touches your own. It shows your own run under other names, so the deleting never recognized it. The message said everything was gone when half of it was still there.

**What fixed it**

```diff
@@ settings.js @@
+ for (const key of Object.keys(localStorage)) if (OURS.some((start) => key.startsWith(start))) delete localStorage[key];
```

`Object.keys` lists the names exactly as they are stored, and `delete` removes one by that name. The friends page doesn't change either of them, so this line sees every run from both pages. `OURS` is the list of beginnings the game's names have, and `some` asks whether the name starts with any one of them.

## One soaked pot made every pot look soaked

Soaking one pot showed soaked roots on every pot. Each pot now shows its own.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ GameView.cpp @@
- Json.Bool("rootsSoaked", RootsSoaked());
```

`RootsSoaked()` with nothing between the brackets answers for the whole closet: is any pot soaked? Every pot was given that one answer.

**What fixed it**

```diff
@@ GameView.cpp @@
+ Json.Bool("rootsSoaked", DaySim::RootsSoaked(Pot(Index), *W.PlantRules));
```

Now the question is asked about the one pot being described, `Pot(Index)`.

## The counter missed the day after Delete everything

With the visitor counter on, pressing **Delete everything**, leaving the page open on the title and starting a run the next day didn't count that day's visit. It does now. The counter is switched off today.

*Fixed 24 December 2026.* [Pull request 435](https://github.com/SubparSalad/FeloniousActivity/pull/435), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c91188131deb).

**What was broken**

```diff
@@ count.js @@
! forget() { if (days) days = 1; },
! if (!on() || now <= days) return;
```

The counter counts a visit when your number of days has gone up. After deleting, the game's own number of days starts again at 1, and the counter also set its memory to 1. The next day the number was 1 again, which is not higher than 1, so `return` left without counting.

**What fixed it**

```diff
@@ count.js @@
+ if (deletedOn && dayOf(clock()) > deletedOn) {
+   days = 0;
+   deletedOn = '';
+ }
```

`deletedOn` is the date you pressed **Delete everything**, kept only while the page is open. Once the calendar shows a later date, the counter lowers its memory to 0, so day 1 counts as higher. On the same date it stays at 1, so one day is never counted twice. The mistake was to think a day number alone can tell two days apart.

## The game sent you to bed while Val was on her way

After saying yes to Val, a quiet evening lit the mattress and said there was nothing left to do, though she was due an hour later. Lying down lost the visit without a warning. Found by the review of the change that added her, before it merged.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/dba387326111).

**What was broken**

```diff
@@ core/Game.cpp @@
-     return bPotsAreFine && bNoOrders && bTextsAreOver && Unread() == 0 && !R.bNaming && !Held(SeatSim::EThing::Trim);
```

This decides that nothing in the room needs you, which is what lights the mattress. It looks at the plants, the orders and your texts. Val's visit isn't an order, so it counted for nothing.

**What fixed it**

```diff
@@ core/Game.cpp @@
+     return bPotsAreFine && bNoOrders && !ValExpected() && bTextsAreOver && Unread() == 0 && !R.bNaming && !Held(SeatSim::EThing::Trim);
```

`ValExpected()` is true from your yes until she leaves. `!` means "not", so while she's expected the answer is no. The mattress also names her now in its warning about who's coming.

## The page could not tell which seed fits which pot

With two packets of seeds and several pots, the game could not tell the page which packet could go into which pot, so a packet could look unusable when another pot was free. Each pot now says so for every packet.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ GameView.cpp @@
  Pots.Raw("pot", PotText(Index)).Raw("can", Can1).Close();
```

Each pot sent one answer for seeds, about the starter packet only. The other packet's answer was about the first pot only.

**What fixed it**

```diff
@@ GameView.cpp @@
+ Pots.Array("kinds");
  …
+   Pots.Object().Str("seed", Kind.Row).Str("can", Can("seed", WhyNotSeed(Kind.Row, Index))).Close();
```

Each pot now carries a short list: for every packet owned, whether it can be planted here, and if not, why.

## The pot said "Dry by morning" two hours too early

From 5 in the afternoon the pot said a harvest cut now would be dry by morning. A ripe one cut then had gone past dry and crumbled by 7. The pot now says it from 7 in the evening.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f48e1776f459).

**What was broken**

```diff
@@ Tools/prototype/web/drying.js @@
! export const cutWarning = (hour) => (hour >= 17 || hour < 4 ? 'Wet when cut. Dry by morning' : 'Wet when cut. Cut in the evening');
```

`cutWarning` picks the words on the ripe pot by the hour of the day. A ripe harvest's branches snap about twelve hours after they are hung and crumble about two hours later. Hung at 17:00, that is crumbled by 7:00, when the next day starts.

**What fixed it**

```diff
@@ Tools/prototype/web/drying.js @@
+ export const cutWarning = (hour) => (hour >= 19 || hour < 4 ? 'Wet when cut. Dry by morning' : 'Wet when cut. Cut in the evening');
```

A new test in `drying.test.mjs` cuts a ripe plant at the first hour the pot says "Dry by morning", sleeps, and checks that the branches snap. It failed with 17 and passes with 19.

## Your friends run went old once somebody else hosted

In a friends game only the host's device kept the run's save. When the hosting moved to a friend, the player who had opened the run kept the save from that moment, and it never changed again. If everybody left and that player pressed **Continue** more than ten minutes later, everything played after the move was gone from their device. Found by the second reader of the steadiest-host change, with two real games on a pretend network: 20 minutes after the move the game was at minute 1860 and the save still opened at minute 420.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/579a7261e5a0).

**What was broken**

```diff
@@ core.js @@
- stopKeeping: () => { sitting = null; },
```

This line is in `Tools/prototype/core/core.js`. It runs when a window stops being the host. `sitting` is the game's note of which run it is writing down. With `null` in it (which means "nothing"), the code that writes the save stops at its first line. That was on purpose, so that two devices never wrote the same save. But a friend's device has a storage of its own, so nothing was left to bring yours up to date.

**What fixed it**

```diff
@@ core.js @@
+ keepSave() {
+   if (sitting || view.phase === 'title' || !storage.ours() || view.saves === writtenSaves) return;
+   writtenSaves = view.saves;
+   if (view.phase === 'evicted') storage.remove('save');
+   else storage.set('save', numbers.join(ask('save').save, playing));
+ },
```

Every window plays the whole game, so your device already knew everything it needed. Now it writes the save every few seconds while somebody else hosts. The first line lists when it shouldn't: this window is the host (which writes its own), no run is open, another window has the run, or nothing has changed. `Tools/prototype/web/friends/member.js` asks one more thing first: is the save here of this same run? If it is of another run, it is left alone.

## "Make rent" with the rent already made

Once the jar holds the rent, the goal strip says "Rent is covered. The rest is yours". It used to go on saying "Make rent by Sunday" right above the words "rent covered".

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ goals.js @@
! return goal('rent', days <= 0 ? 'Rent is due today' : days === 1 ? 'Rent is due tomorrow' : `Make rent by ${weekday}`);
```

This is the strip's last line, for when there is nothing else to do. It looks at how many days are left (`days`) and picks one of three sentences. `a ? b : c` means "b if a is true, otherwise c". All three ask for money, and none of them looks at how much is in the jar. The bar below does, so the two disagreed.

**What fixed it**

```diff
@@ goals.js @@
+ if (rentProgress(ui).made) return goal('rent', 'Rent is covered. The rest is yours');
```

`rentProgress` is what draws the bar, and its `made` says whether the jar covers the rent. The line above now asks it first, so the words and the bar come from the same answer and can't disagree.

## "Not enough bud" for a bag on the table

A text for a bag you already have on the table no longer says "Not enough bud for this one yet". It used to when you had also said yes to a bigger order that you couldn't fill.

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ goals.js @@
- return [...promised, order].map((o) => grams(o.package)).sort((a, b) => b - a).every((want) => {
    …
-   if (tray < 0 || baggies < 1) return false;
```

To know whether a new order can be filled, the page hands out your bags and buds on paper: to everybody you said yes to and to the new customer, the biggest order first. `every` asks whether all of them got something, and stops at the first "no". So one promise that couldn't be kept made the whole answer "no", for every other text as well.

**What fixed it**

```diff
@@ goals.js @@
+ const kept = filled(promised);
+ const both = filled([...promised, order]);
+ return both.includes(order) && kept.every((one) => both.includes(one));
```

`filled` hands things out the same way, but gives back the list of orders that got something, and passes over those that can't. It runs twice, without the new order and with it. The answer is yes when the new one gets something and nobody loses out who would have been served before.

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

## A green tick for shutting out a customer

Shutting the door on a waiting customer no longer gets the green tick and the cheerful sound of a finished step. Neither does losing one who walks away over the price.

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ goals.js @@
- export function stepDone(from, to) {
-   if (!from || !to || from === to) return false;
```

`stepDone` decides whether you finished something when the strip's line changes. It got the line before (`from`) and the line after (`to`), and nothing else. "Weigh an eighth for Kai" followed by "Make rent by Sunday" looks the same whether you sold the eighth or shut the door, so both got the tick.

**What fixed it**

```diff
@@ goals.js @@
+ const turnedAway = lastCaller !== 0 && caller !== lastCaller && ui.view.jar.cents <= lastCents;

+ export function stepDone(from, to, turnedAway = false) {
+   if (!from || !to || from === to || turnedAway) return false;
```

The strip now remembers who stood at the door and how much was in the jar. If that customer is gone and there isn't more in the jar, they left without buying, and `turnedAway` is true. `||` means "or": any one of these is reason enough for no tick.

## A new price reached the customer already at the door

The price page says "Applies to the next knock", but a new price also counted for the customer who was already standing at the door. Somebody who was told $70 was asked for $210, and walked away. Now the price is fixed as they knock: the order card and the door keep showing it, and a new price starts with the next knock.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/fce2af0a5b5b).

**What was broken**

```diff
@@ EconomyModel.cpp @@
- Order->AskPrice = BagPrice(Economy.PricePerGram, Grams);
```

This ran when you offered the bag. `Economy.PricePerGram` is whatever the phone says at that moment, so changing
it with somebody at the door changed what they were asked for. The order card worked its price out the same
way, from the phone's number, every time it was drawn.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ Order.AskPrice = BagPrice(Economy.PricePerGram, Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams);
  …
+ if (Order->AskPrice <= 0) // a save from before the price was fixed at the knock
+ {
+     Order->AskPrice = BagPrice(Economy.PricePerGram, Grams);
+ }
```

The first line now runs as the knock happens, and writes the price on the order. When you offer the bag, the game
only works a price out if the order has none (`<= 0`), which is the case for a game saved before this fix. The
page reads the same written price for the order card, so what you're shown and what they pay agree.

## A new text counted as read before you saw it

A new text stays unread until you have seen it. If you had last put the phone down inside somebody's texts, their next one used to count as read the moment you picked the phone up. It then opened on its home page, with no number on Texts. It also swallowed the first text of a new run.

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ phone.js @@
  update(next) {
    …
    const thread = page === 'thread' && threadOf(contact);
!   if (thread && thread.unread) game.send(`read ${contact}`);
```

`update` runs every time something in the game changes. If you're looking at somebody's texts, a new one from them is read right away, which is right. But `page` and `contact`, the phone's notes of what it shows, were never cleared when you put it down. Picking it up is itself a change in the game, so `update` ran first, thought you were still in Lenny's texts and marked the new one as read. Only then did the phone look for unread texts to open, and found none.

**What fixed it**

```diff
@@ phone.js @@
+ closed() {
+   page = 'home';
+   contact = '';
+ },
```

The page calls `closed` on a screen when it goes away. The phone now forgets what it was showing, so it is on its home page until it has picked what to open. The unread text is still unread by then, and that is the one it opens.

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

## A thought covered the question

A line of narration no longer lies over the question what to call your harvest, or over the trimming screen. It used to stay up for some seconds and cover the very words that say what to do.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/11c134ec2c37).

**What was broken**

```diff
@@ main.js @@
  under = open && !forced.includes(open) && wanted === 'naming' ? [open] : [];
! show(wanted);
```

This part opens the screens the game brings up by itself, such as trimming and naming. When you open a screen, such as the phone, the page first takes away a thought that is still on it. That lives in the code for *your* press, and these screens don't come from a press. They went straight to `show`, and the thought stayed on top.

**What fixed it**

```diff
@@ main.js @@
+ captions.quiet(); // nor may a thought lie over what it asks
```

`captions` are the lines at the top of the screen, and `quiet` takes away the narrator's, but never cuts off a person who is talking. It now runs for these screens too.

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

## Lenny wished you a good evening at noon

Lenny's texts say "Good day". They used to say "Good evening" at any hour, one in the afternoon included.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/11c134ec2c37).

**What was broken**

```diff
@@ DT_Barks.csv @@
- Lenny_Order_01,Lenny,Order,Text,"Good evening. {Amount} of the {ProductName} please, …
```

This is a row of the table with everything anybody says. The words in curly brackets are filled in when the text is sent: how much, of what, and for when. "Good evening" isn't in brackets, so it is sent as it stands. Customers write from morning to night, and the game picks a line without looking at the clock.

**What fixed it**

```diff
@@ DT_Barks.csv @@
+ Lenny_Order_01,Lenny,Order,Text,"Good day. {Amount} of the {ProductName} please, …
```

"Good day" is true at any hour, and it still sounds like Lenny. A line that may be used at any time can't name one.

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

## The last sale's money popped up again

The green "+$35" of a sale shows once. It used to pop up again whenever the goal strip came back into view, as if you had just been paid: after the pause screen, the phone, the scale and the next morning, and even in a new run. The money in the jar was always right.

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ goals.js @@
! el.hidden = !goal;
- if (!goal) { settle(); return; }
```

A little animation, such as the green pill floating up, is started by giving the strip a class: a name that the style sheet has a rule for. The strip got the name `gain` at a sale and kept it. That did no harm while the strip was in view, because the animation plays once. But the strip is hidden behind every screen, and a browser starts the animations of a hidden part from the beginning when it comes back. With `gain` still on it, that meant the same pill again.

**What fixed it**

```diff
@@ goals.js @@
+ const ONE_SHOTS = ['next', 'ticked', 'gain', 'paid'];

+ if (!goal) { settle(); el.classList.remove(...ONE_SHOTS); return; }
```

`ONE_SHOTS` lists every name that is only for a moment. When there is no goal to show, the strip hides, and now it takes all of them off first. It comes back with nothing left to play. The tick for a finished step and the jump of the sum had the same fault, and went the same way.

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

## The strip asked for a bag you couldn't make

The goal strip only asks for a bag you can make. It used to say "Bag an eighth for Kai by 8:00 PM" with one gram left, for hours, and never mentioned that the quarter you already had could be handed over. Now it says "Hand Kai a quarter at 8:00 PM" then, or "Not enough bud for Kai at 8:00 PM" if there is nothing to give, and at the open door it sends you for the bag you have.

*Fixed 23 December 2026.* [Pull request 280](https://github.com/SubparSalad/FeloniousActivity/pull/280), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e12a43b34ca2).

**What was broken**

```diff
@@ goals.js @@
- const spare = view.bags.map((b) => b.size);
- for (const order of accepted) {
-   const at = spare.indexOf(order.package);
-   if (at < 0) {
-     return goal('bag', `Bag ${sizeOf(ui, order.package)} for ${nameOf(ui, order.customer)} by …
```

This is the part that picks the strip's words when somebody is on their way. `spare` is a list of the sizes you have in bags. For each order it looks its size up in that list, and `indexOf` answers -1 when it isn't there. Everything below 0 then meant "so go and weigh one". It never asked whether there was enough bud left to weigh, and it only knew bags of exactly the right size, though a customer takes a bigger one too.

**What fixed it**

```diff
@@ goals.js @@
+ const tray = near >= 0 ? near : fits(loose, want);
+ if (tray >= 0 && baggies > 0) {
+   loose[tray] -= want;
+   baggies -= 1;
+   ways.set(order.id, { tray: view.trays[tray] });
+   continue;
+ }
+ const bigger = fits(bags.map((b) => gramsOf(packages, b.size)), want);
+ if (bigger >= 0) ways.set(order.id, { bigger: bags.splice(bigger, 1)[0] });
```

The strip now works out how each order could be filled before it says anything. `fits` looks for the smallest thing that is big enough: first among the trays, by weight, then among the bags with more in them than was asked for. Whatever an order takes is subtracted, so two orders can't count on the same gram. An order that finds nothing gets no entry in `ways`, and the strip then says so instead of asking for it.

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

## The trimming screen drew buds that weren't there

The trimming screen drew a tall stem full of buds for a plant that had hardly any. An 8 cm plant that had only just begun to flower filled the screen and took all eight snips, then left almost nothing on the tray. Now a plant with less than about a gram on it shows a short stem with a few small buds, asks for two or four snips, and says there's hardly anything on it, while Stop is still there to leave it growing. Plants with more on them look and trim as before.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a4660fb3b0e9).

**What was broken**

```diff
@@ trim.js @@
- for (let row = 0; row < 9; row += 1) {
    const y = 300 - row * 27;
-   const width = 92 - Math.abs(row - 3.2) * 9;
-   out += `<g transform="translate(180 ${y})">${buds(9, width, 20, 31 + row, 12.5)}</g>`;
```

This is a loop: it runs the lines inside once for each row of the stem, counting `row` from 0 to 8. The
numbers were all fixed, so every plant got nine rows of nine buds. The page did know how much was on the
plant, `budFill`, the share of the most it could carry, but it only used it to draw the stem a bit thinner.

**What fixed it**

```diff
@@ trim.js @@
+ const rows = 1 + Math.round(8 * amount);
+ for (let row = 0; row < rows; row += 1) {
    const y = 300 - row * 27;
+   const width = (92 - Math.abs(row - 3.2) * 9) * (0.25 + 0.75 * amount);
+   out += `<g transform="translate(180 ${y})">${buds(Math.max(3, Math.round(9 * amount)), width, 20, 31 + row, 7 + 5.5 * amount)}</g>`;
```

`amount` is a number from 0 to 1: how much of a whole stem this plant has, worked out from `budFill`. It
now decides how many rows there are, how wide they are, and how many buds of what size. At 1 every sum gives
the old number, so a good plant is drawn exactly as before. The number of snips shrinks with it, and because
the game rules always count eight cuts, the page tells them the same share: 1 clean snip of 2 is 4 of 8.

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
