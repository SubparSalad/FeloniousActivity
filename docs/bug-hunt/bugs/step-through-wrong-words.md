The step-through page, which goes through a playtest one moment at a time, could call an unwell plant fine and could say nobody had opened the door when it was open. Some logs also had their page saved in the wrong place or over another log's page. Now it says what is wrong with the plant, knows the door was opened, and puts each log's page beside it.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/119
Commit: dc3d57760512
Title: The playtest page called a sick plant fine and an open door shut
Page: browser-runs

## What was broken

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

## What fixed it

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
