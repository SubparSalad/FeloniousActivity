# How each bug was fixed

For every fixed bug: the code that was broken, the code that replaced it, and what both of them do, in plain words.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · **How each bug was fixed** · [All docs](../../README.md)

> [!NOTE]
> No fix has been tried in Unreal Engine yet, because the game hasn't been built there. They were checked with automated tests, in the browser version, or by reading.

## Find a fix

<!-- The list: made by Tools/bugs.py -->

| Page | What's on it | Fixes |
| --- | --- | --- |
| [Browser prototype: touch, keys and screen](browser-controls.md) | Taps, keys, buttons and sound in the browser version the developer tests with. | 68 |
| [Browser prototype: warnings, words and your run](browser-runs.md) | What the browser version tells you, and how it keeps the run you are playing. | 43 |
| [Growing, drying and bagging](growing.md) | The rules for the plant, the lamp, the jar, the scale and the bags. | 34 |
| [People, texts and the game's words](people-and-words.md) | The rules for who knocks, who texts and when, and lines that said the wrong thing. | 37 |
| [Heat, police and arrests](police.md) | The rules for how much the police notice, and for what happens when they come. Most of this is for later versions. | 31 |
| [Money, crew and rivals](money.md) | The rules for cash, the bank, the people you pay and the crew across town. Most of this is for later versions. | 24 |
| [Saves that lost something](saves-lost.md) | Ordinary play, quitting and loading, where something was missing or changed afterwards. | 25 |
| [Damaged saves and impossible numbers](saves-damaged.md) | What the game does with a save file that was damaged or edited by hand, and with numbers too wild for any save to hold. | 22 |
| [Balance tools, the long game and playtest logs](balance-tools.md) | The scripts that play the game thousands of times to see whether its numbers are fair, and the ones that play a tester's sitting again. | 16 |
| [Checks and scripts](checks-and-scripts.md) | The scripts that test, check and package the project. | 45 |
| [Guides, art and sound](guides-and-art.md) | Written guides with wrong instructions, and pictures and models that looked wrong. | 12 |

**Fixed, but not explained yet (18):**

- [Pressing the phone's Back button in the browser game left the game, even with only the phone or a menu open](../bugs/back-button-leaves-the-game.md)
- [With the game open and the phone's clock set back, the browser game stopped saving as you played: it saved at most once a second by that clock, so nothing more was kept until the clock caught up, a night passed or the page was put away](../bugs/browser-stops-saving-when-clock-set-back.md)
- [The closet looked wide open before it had been opened: the door covered only the right side](../bugs/closet-drawn-open-before-it-is.md)
- [A tray with nothing left on it stayed as a tab at the scale](../bugs/empty-trays-stay-on-the-scale.md)
- [Where a browser couldn't keep the run, the end of the day still showed "Save and quit" and said nothing](../bugs/end-of-day-silent-when-run-is-not-kept.md)
- [With a keyboard, Enter pressed straight after Tab had moved to a thing in another place was lost while the room turned](../bugs/enter-after-tab-is-lost.md)
- [The front businesses and the rival crew each use one row of dice for what the world does and for what you do, so a free action of yours moves the world's next roll](../bugs/free-action-after-loading-rerolls-the-dice.md)
- [The pulsing ring round the chip that says what to do next made a slow phone paint the whole room again for every frame, so just waiting kept its processor busy almost half of every second](../bugs/goal-ring-kept-old-phones-busy.md)
- [While a customer haggled over a bag bigger than they asked for, with a right-sized one still on the table, a text for that bigger size showed no "not enough bud" warning, though the sale would leave nothing to fill it](../bugs/haggled-bag-counts-as-spare.md)
- [With a bag or the can in your hand, the bar for it lay over the bottom of the room, and on a small phone the phone, the bags and the mattress couldn't be touched until you put it down](../bugs/hand-bar-covers-the-room-on-small-phones.md)
- [A lamp hung high could sit under the goal strip on a small phone, where it could no longer be dragged down](../bugs/high-lamp-hides-under-the-goal-strip.md)
- [On a phone held upright, the count on the right-most pile of bags was half off the edge](../bugs/last-bag-count-off-the-screen.md)
- [Nobody was thrown out of a place while they were locked up: a notice waited until you've been home two weeks (eight for a place on a loan)](../bugs/lock-up-every-two-weeks-keeps-a-place-for-free.md)
- [Someone on your crew counts as paid on paper, with a real job, by how their last payment was made](../bugs/one-cent-through-payroll-is-a-job-on-paper.md)
- [Putting street money into the bank was noticed, but not by how much: one deposit of $13,200, one of $270,000 and one of $5,000,000 each left the same small bank report, so once police had a case open, a single giant deposit weighed far less than the same money paid in bit by bit](../bugs/one-deposit-of-any-size-is-the-same-evidence.md)
- [In a browser that keeps nothing, an update of the page while you were on the title screen lost the run](../bugs/page-update-on-the-title-loses-an-unkept-run.md)
- [With one run open in two tabs, each kept its own copy and the last one closed won, without a word](../bugs/two-tabs-overwrite-each-other.md)
- [Closing the page while naming your product lost what you had typed, and closing it while trimming lost the cuts you had made](../bugs/typed-name-and-cuts-lost-on-closing.md)

<!-- End of the list -->

## How to read a fix

Every fix is told in the same order: what went wrong, the code that did it, and the code that put it right. Here is the heart of one, [Tapping the lamp dropped it onto the plant](browser-controls.md#tapping-the-lamp-dropped-it-onto-the-plant):

**What was broken**

```diff
@@ main.js @@
- let lampWanted = 0;
```

The note of where your finger has the lamp started at 0, so a tap sent the lamp to 0.

**What fixed it**

```diff
@@ main.js @@
+ let lampWanted = null; // where the hand has the lamp, while it moves
```

`null` means "nothing here". A tap leaves the note empty, and an empty note moves nothing.

| You see | It means |
| --- | --- |
| `@@ main.js @@` | The file the lines are from. In VS Code, **Ctrl+P** and the name opens it |
| `-` and red | This line was wrong, and the fix took it out |
| `!` and orange | The trouble was here, though the line itself is still there. Often something was missing next to it |
| `+` and green | The fix put this line in |
| no sign and no color | A line around it, so the others make sense |
| `…` | Something left out to keep it short |
| `//` or `#`, then words | A note for people. The computer skips it |

## The mistakes that keep coming back

Most of these bugs are one of eight mistakes in a new coat. Knowing them helps you spot the next one, in this game or anywhere else.

| The mistake | See it in |
| --- | --- |
| **"Nothing" was taken for something.** An empty note, a missing file or a "not yet" was used as if it were a real answer. | [Tapping the lamp dropped it onto the plant](browser-controls.md#tapping-the-lamp-dropped-it-onto-the-plant)<br>[A visitor on the way gave up at the first knock](people-and-words.md#a-visitor-on-the-way-gave-up-at-the-first-knock)<br>[A save that couldn't be opened was treated as no save](saves-lost.md#a-save-that-couldnt-be-opened-was-treated-as-no-save) |
| **The question was too small.** The code did ask, but about one thing when it should have asked about all of them. | [The scale wouldn't open while there were still buds](browser-controls.md#the-scale-wouldnt-open-while-there-were-still-buds)<br>[The phone let you promise bud you didn't have](browser-runs.md#the-phone-let-you-promise-bud-you-didnt-have)<br>[An arrest scared off a regular who had already left you](police.md#an-arrest-scared-off-a-regular-who-had-already-left-you) |
| **It said "done" without looking.** A message or a check reported success for work that never happened. | [Copy the save copied nothing, yet said Copied](browser-runs.md#copy-the-save-copied-nothing-yet-said-copied)<br>[The repository check passed without checking anything](checks-and-scripts.md#the-repository-check-passed-without-checking-anything)<br>[A skipped tool test was counted as passed](checks-and-scripts.md#a-skipped-tool-test-was-counted-as-passed) |
| **It happened in the wrong order.** Each step was fine, but one ran before the step it needed. | [A saved plant could vanish when the lamp started before the pot](saves-lost.md#a-saved-plant-could-vanish-when-the-lamp-started-before-the-pot)<br>[One plant could fill two drying trays](growing.md#one-plant-could-fill-two-drying-trays)<br>[Gathering a release could empty or double the changelog](checks-and-scripts.md#gathering-a-release-could-empty-or-double-the-changelog) |
| **The way in was looser than the way back.** The game accepted and saved a value that loading then refused. | [A giant lamp number made the saved plant impossible to load](saves-damaged.md#a-giant-lamp-number-made-the-saved-plant-impossible-to-load)<br>[A bag with a made-up grade stopped the cash and orders loading](saves-damaged.md#a-bag-with-a-made-up-grade-stopped-the-cash-and-orders-loading)<br>[A full week at a front could make a save that wouldn't load](saves-damaged.md#a-full-week-at-a-front-could-make-a-save-that-wouldnt-load) |
| **The number was too big, too small or not a number.** Computers have a biggest number, and rounding can turn a little into nothing. | [Two huge piles of cash counted as no cash at all](money.md#two-huge-piles-of-cash-counted-as-no-cash-at-all)<br>[Paying wages a few cents at a time cost no tax](money.md#paying-wages-a-few-cents-at-a-time-cost-no-tax)<br>[One impossible number could ruin the plant and its save](growing.md#one-impossible-number-could-ruin-the-plant-and-its-save) |
| **One copy changed and its twin didn't.** The same fact lived in two places, and only one was updated. | [The scale showed buds that had already left the jar](growing.md#the-scale-showed-buds-that-had-already-left-the-jar)<br>[Saving the closet's air stopped two scripts from building](balance-tools.md#saving-the-closets-air-stopped-two-scripts-from-building)<br>[Lenny's years on the buses didn't add up](people-and-words.md#lennys-years-on-the-buses-didnt-add-up) |
| **It was written for one player.** With a friend in the game, their computer did work that belongs to the host. | [Every guest's computer grew a plant of its own](growing.md#every-guests-computer-grew-a-plant-of-its-own)<br>[Guests ran their own drying tray and money](growing.md#guests-ran-their-own-drying-tray-and-money)<br>[A second window or copy of the game could write over the save](saves-lost.md#a-second-window-or-copy-of-the-game-could-write-over-the-save) |

---

*A script makes the pages and the list above from one small file for each bug. The rest of this page is written by hand. [How to explain a fix](../how-to.md#explain-the-fix).*
