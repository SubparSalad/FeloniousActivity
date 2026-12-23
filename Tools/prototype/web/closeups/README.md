# Close-ups and stations

Drawings for [the browser slices](../../../../docs/proposals/perfect-weed-simulator.md#built-and-played-in-the-browser-first). **Nothing here is in the game yet.** Each function takes plain values and returns SVG markup as text, like `art.js` and `plant.js`.

**See every state:** serve `Tools/prototype/web` and open `closeups/preview.html` (from the `web` folder, `python3 -m http.server`, then `http://localhost:8000/closeups/preview.html`; it also works in the built game folder).

**Use one:** a close view is the inside of an `<svg>` whose viewBox is its `*_VIEW`, on a dark panel. A small room thing stands on (0, 0), the middle of its bottom edge.

```js
import { budCloseUp, BUD_VIEW } from './closeups/bud.js';
svg.setAttribute('viewBox', `0 0 ${BUD_VIEW[0]} ${BUD_VIEW[1]}`);
svg.innerHTML = budCloseUp({ trim: 0.75, health: 0.9, ripeness: 'ready', trouble: 'none' });
```

Numbers marked "0 to 1" are shares. A value left out or broken counts as its default.

## Bud (slice 1) · `bud.js`

| Function | Values | View |
| --- | --- | --- |
| `budCloseUp` | `trim` 0 to 1 (share of leaves cut clean), `health` 0 to 1, `ripeness` `'early'`, `'ready'`, `'late'` or 0 to 2 (1 is ripe), `trouble` one of `TROUBLES` (`none`, `dry`, `soaked`, `burn`, `weak`, `hungry`, `mold`), `nicks` 0 to 8, `seeds` 0 to 12, `seed` (which bud) | `BUD_VIEW` 360×400 |

## Drying line (slice 2) · `line.js`

`dry` and `mold` are 0 to 1. A clip is `null` (empty) or `{ dry, mold, tag, touch, seed }`, `tag` at most 3 characters.

| Function | Values | View |
| --- | --- | --- |
| `dryLine`, `closetRail` | `width`, `clips` (a count of empty clips, or a list, up to 12) | room thing, 108 tall |
| `lineLayout('line' or 'rail', { width, clips })` | Gives `[{ index, x, y, full, box }]` for tapping | |
| `branchCloseUp` | `dry`, `mold`, `seed`, `name`, `note` (the paper tag) | `BRANCH_VIEW` 360×420 |
| `neighborsCloseUp` | `dry`, `mold`, `touching`, `seed` | 360×420 |
| `clipTag` | `name`, `note` | room thing |
| `stemState(dry)` | `'bends'` under 0.6, `'creaks'` under 0.85, then `'snaps'`. These limits are placeholders: use the game's own when it has them | |
| `stemTest` | `dry`, `push` 0 to 1 | `STEM_VIEW` 360×300 |
| `weighBranch` | `grams`, `dry`, `exact`, `seed`. Shows the grams you give it | `WEIGH_VIEW` 360×320 |

## Cure jars (slice 3) · `jars.js`

`fill`, `fog` and `mold` are 0 to 1. `lid` is on unless `false`.

| Function | Values | View |
| --- | --- | --- |
| `jarCloseUp` | `fill`, `lid`, `fog`, `mold`, `label` (12 characters), `seed` | `JAR_VIEW` 360×440 |
| `shelfJar` | The same, label 6 characters | room thing, about 56×82 |
| `jarShelf`, `shelfLayout` | `jars` (up to 8, `null` for a gap), `width`; the layout gives tap boxes | room thing, about 94 tall |
| `squeezeCloseUp` | `feel` `'damp'`, `'crisp'` or `'moldy'` (see `FEELS`), `press` 0 to 1 | 360×340 |

## Hand lens (slice 4) · `loupe.js`

| Function | Values | View |
| --- | --- | --- |
| `loupeView` | `clear`, `cloudy`, `amber` (shares of the resin heads), `hairs` 0 to 1 (share turned orange), `seed` | `LOUPE_VIEW` 360×360 |

## Feeding (slice 5) · `leaves.js`, `things.js`

| Function | Values | View |
| --- | --- | --- |
| `leafCloseUp` | `hunger`, `burn`, `droop` 0 to 1, `seed` | `LEAF_VIEW` 360×360 |
| `foodBottle(left, capOn)` | `left` 0 to 1 | room thing, about 26×52 |
| `foodCloseUp` | `left` `'full'`, `'half'`, `'empty'` or 0 to 1, `cap` `'on'` or `'off'`, `pour` 0 to 1 (a capful going into the can) | `FOOD_VIEW` 360×340 |

## Packets and timer (slice 6) · `things.js`

| Function | Values | View |
| --- | --- | --- |
| `seedPacketCloseUp` | `kind` `'auto'` or `'light'`, `name`, `lines` (up to 3), `left`. The second strain has no name yet | `PACKET_VIEW` 360×430 |
| `timerDial` | `onHours`, `start`, `hour`, `override` (always on). The page handles the taps | `TIMER_VIEW` 360×440 |
| `wallSwitch(on)` | | room thing, 48×66 |

## Male flowers (slice 7) · `males.js`

| Function | Values | View |
| --- | --- | --- |
| `jointCloseUp` | `sex` `'female'` or `'male'`, `open` 0 to 1, `picked` (indexes already pinched off), `seed` | `JOINT_VIEW` 360×380 |
| `MALE_FLOWERS`, `openFlowers(open)` | Where each flower is, for tapping, and which are shedding | |
| `maleCluster` | `open`, `seed`. A small cluster to lay on a bud or a plant | about 36×40 |

Seeds in a bud are `budCloseUp({ seeds })`.
