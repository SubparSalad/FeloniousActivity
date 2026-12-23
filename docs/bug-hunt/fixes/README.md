# How each bug was fixed

For every fixed bug: the code that was broken, the code that replaced it, and what both of them do, in plain words.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · **How each bug was fixed** · [All docs](../../README.md)

> [!NOTE]
> No fix has been tried in Unreal Engine yet, because the game hasn't been built there. They were checked with automated tests, in the browser version, or by reading.

## Find a fix

<!-- The list: made by Tools/bugs.py -->

| Page | What's on it | Fixes |
| --- | --- | --- |
| [Browser prototype: touch, keys and screen](browser-controls.md) | Taps, keys, buttons and sound in the browser version the developer tests with. | 16 |
| [Browser prototype: warnings, words and your run](browser-runs.md) | What the browser version tells you, and how it keeps the run you are playing. | 16 |
| [Growing, drying and bagging](growing.md) | The rules for the plant, the lamp, the jar, the scale and the bags. | 19 |
| [People, texts and the game's words](people-and-words.md) | The rules for who knocks, who texts and when, and lines that said the wrong thing. | 22 |
| [Heat, police and arrests](police.md) | The rules for how much the police notice, and for what happens when they come. Most of this is for later versions. | 12 |
| [Money, crew and rivals](money.md) | The rules for cash, the bank, the people you pay and the crew across town. Most of this is for later versions. | 11 |
| [Saves that lost something](saves-lost.md) | Ordinary play, quitting and loading, where something was missing or changed afterwards. | 18 |
| [Damaged saves and impossible numbers](saves-damaged.md) | What the game does with a save file that was damaged or edited by hand, and with numbers too wild for any save to hold. | 17 |
| [Balance tools, the long game and playtest logs](balance-tools.md) | The scripts that play the game thousands of times to see whether its numbers are fair, and the ones that play a tester's sitting again. | 14 |
| [Checks and scripts](checks-and-scripts.md) | The scripts that test, check and package the project. | 21 |
| [Guides, art and sound](guides-and-art.md) | Written guides with wrong instructions, and pictures and models that looked wrong. | 9 |

**Fixed, but not explained yet (12):**

- [With two players, one player's arrest was done to the whole room: it sent away the customer the other player was serving and cancelled tonight's order, though somebody was still home](../bugs/arrest-sends-partners-customer-away.md)
- [The accountant and the tax settlement took money even when the case had already gone cold, so a player could pay for nothing](../bugs/investigator-charged-for-a-closed-case.md)
- [Takings a front business declared that it could never have earned still counted as honest pay, so padding the books also hid spending from the money investigator](../bugs/investigator-counted-inflated-takings.md)
- [After an arrest, the money investigator ignored everything spent for the rest of that day, and a settlement or spending flag from before the arrest could come back](../bugs/investigator-forgot-spending-after-an-arrest.md)
- [The money investigator could be fooled in three ways: paying from old savings let new dirty spending pass as settlement money, repeated one-night arrests renewed the whole answer time, and one shop's padded books could eat another shop's honest pay](../bugs/investigator-gave-free-credit-and-time.md)
- [Settling a later tax letter also removed an earlier net worth analysis the investigator had already filed, so a player could clear a finding by paying for the next letter](../bugs/investigator-settling-dropped-the-analysis.md)
- [Build week 7 said that swapping the plant's model puts its own materials back](../bugs/leaf-material-stays-on-the-old-slots.md)
- [A regular used to take every moldy free sample handed over in one visit, twelve of twelve](../bugs/moldy-samples-all-taken.md)
- [With two players, one sealed bag could be paid for twice](../bugs/one-bag-two-customers.md)
- [Build week 7 never said to tick Two Sided on the plant's leaf material](../bugs/plant-leaves-vanish-from-one-side.md)
- [After eviction, when the run is over, another part of the game could still change what a customer remembers and how much they trust you](../bugs/regulars-remember-after-eviction.md)
- [When the jar dried out or was burped while buds sat on the scale, adding or taking a pinch worked from the old weight, so the pan could show more than there was](../bugs/scale-keeps-dried-weight.md)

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
