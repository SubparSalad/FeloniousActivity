# Try-out: the loupe and feeding by touch

A page of its own for trying the hand games of slices 4 and 5 of
[the perfect weed simulator](../../../docs/proposals/perfect-weed-simulator.md) before they
go into the game. It isn't part of the game and doesn't touch its save.

```
bash Tools/prototype/tryout-loupe-feed/build.sh      # makes Saved/TryOut/loupe-feed/
node Tools/prototype/tryout-loupe-feed/loupe.test.mjs
node Tools/prototype/tryout-loupe-feed/feed.test.mjs
```

The build puts every file into one flat folder, as the game's build does, so imports are
written as if all files sat side by side (`./art.js`).

## Who owns what

| File | What it is |
| --- | --- |
| `../web/loupe.js`, `../web/loupe.css` | The loupe screen. The page half of slice 4 uses it as it is. |
| `../web/feed.js`, `../web/feed.css` | The feeding screen. The page half of slice 5 uses it as it is. |
| `loupe-stand.js`, `feed-stand.js` | Stand-ins for the core: made-up ripening and feeding rules, the clock buttons, the answer after the cut. Thrown away once the real rules are in. |
| `index.html`, `shell.js`, `shell.css` | The tabs and the choice between variants. |
| `phone.mjs`, `*.test.mjs` | Tests with real touch events on upright phone sizes. |

## What a screen is

The same shape as `createTrim` in `../web/trim.js`:

```js
createLoupe(game, { variant })  // and createFeed(game, { variant })
// returns { el, region: 'full', opened(ui), update(ui), forget(), closed(), get state() }
```

- `el` is a `<div class="screen loupe">` (or `screen feed`).
- The screen **reads** `ui.view.pot` and `ui.rules.tuning` and **never decides anything**: no
  ripening, no feeding rules, no score. It never says whether the bud is ripe or the plant
  is hungry. It only draws what it is given.
- `state` is for tests only.

What it may call on `game` (all but `send` exist in `main.js`, which also has `send`):

| Call | Meaning |
| --- | --- |
| `game.send(line)` | A command to the core. Returns `{ ok, why }`. |
| `game.refuse(why)` | Say why a command was refused. |
| `game.sound(name)`, `game.buzz()` | A sound and a short vibration. |
| `game.cut()` | Start the harvest (the loupe's **Cut now**). |
| `game.close()` | Put it down and go back to the room. |

What it reads from `ui.view.pot` (0 to 1 unless said):

| Screen | Fields |
| --- | --- |
| Loupe | `clearShare`, `cloudyShare`, `amberShare` (add up to 1, as the simulation's `FLook`), `hairShare` (hairs that have turned), `budFill`, `seed` (whole number, so the same bud looks the same each time) |
| Feed | `yellowing`, `tipBurn`, `size`, `budFill`, `stage` (`'Seedling'`, `'Vegetative'` or `'Flowering'`), `seed` |

Feeding sends one command: `feed <capfuls>`, `0.00` to `1.50` with two decimals, when the cap
is tipped into the can.

## What a stand-in is

```js
export const VARIANTS = [{ id: 'A', label: 'Short name' }, { id: 'B', label: 'Short name', pick: true }];
export function mount(container, variant, tools) // returns { destroy() }
// tools: { toast(text), sound(name), buzz() }
```

`container` is an empty flex column that fills the phone under the tabs.
