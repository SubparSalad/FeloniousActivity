// Hints and the toast keep off what you can press (web/chips.js and web/parts/toast.js). Quality
// line R5, docs/browser/mobile-quality.md, which measures the same on the real screens.
//
// Usage: node chips.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const { placeChip, gap, MOST_HIDDEN, NEAR } = await import(pathToFileURL(`${folder}/chips.js`));
const { toastBottom } = await import(pathToFileURL(`${folder}/parts/toast.js`));

const ROOM = { left: 4, right: 356, top: 60, bottom: 560 };
const shared = ([x, y, w, h], [ox, oy, ow, oh]) => Math.max(0, Math.min(x + w, ox + ow) - Math.max(x, ox)) * Math.max(0, Math.min(y + h, oy + oh) - Math.max(y, oy));
const hidden = (chip, thing) => shared(chip, thing) / (thing[2] * thing[3]);
const inside = ([x, y, w, h]) => x >= ROOM.left && x + w <= ROOM.right && y >= ROOM.top && y + h <= ROOM.bottom;

// A clear spot picked by hand is kept.
{
  const want = [100, 100, 80, 24];
  assert.deepEqual(placeChip(want, [[100, 200, 50, 50]], [], ROOM), want);
}

// A hint over its own thing, or a neighbour's, moves off it, and not far.
{
  const things = [[160, 286, 44, 48], [200, 300, 44, 44]];
  const at = placeChip([150, 298, 90, 24], things, [], ROOM);
  for (const thing of things) assert.ok(hidden(at, thing) <= MOST_HIDDEN, `hides ${hidden(at, thing)}`);
  assert.ok(Math.hypot(at[0] - 150, at[1] - 298) <= 60, `went to ${at}`);
  assert.ok(inside(at));
}

// Two hints picked for the same spot don't lie on each other.
{
  const first = [150, 200, 70, 24];
  const second = placeChip([160, 204, 70, 24], [], [first], ROOM);
  assert.equal(shared(second, first), 0);
}

// A moved hint stays off the strip at the top.
{
  const thing = [100, 66, 80, 60];
  const at = placeChip([100, 66, 80, 24], [thing], [], ROOM);
  assert.ok(inside(at), `went to ${at}`);
  assert.ok(hidden(at, thing) <= MOST_HIDDEN);
}

// It doesn't wander off to a clear spot that is nearer somebody else's thing.
{
  const own = [160, 300, 44, 44];
  const crowd = [own, [0, 220, 360, 80], [0, 344, 360, 80], [0, 300, 160, 44]];
  const at = placeChip([150, 290, 70, 24], crowd, [], ROOM, own);
  assert.ok(gap(...at, own) <= NEAR, `went ${gap(...at, own)} from its thing`);
}

// With nowhere clear, it still answers a box inside the room.
{
  const at = placeChip([100, 100, 80, 24], [[0, 0, 20, 20]], [[0, 0, 360, 580]], ROOM);
  assert.ok(inside(at));
}

// The toast: its usual spot when that is clear, else the nearest one that is.
{
  const toast = { left: 80, width: 200, height: 40 };
  assert.equal(toastBottom(152, toast, [], 800), 152);
  assert.equal(toastBottom(152, toast, [{ left: 0, right: 60, top: 600, bottom: 660 }], 800), 152); // beside it
  const button = { left: 20, right: 340, top: 610, bottom: 660 }; // the toast's own spot is 608 to 648
  const bottom = toastBottom(152, toast, [button], 800);
  const top = 800 - bottom - toast.height;
  assert.ok(top + toast.height <= button.top || top >= button.bottom, `lies on the button from ${top}`);
  assert.equal(toastBottom(152, toast, [{ left: 0, right: 360, top: 0, bottom: 800 }], 800), 152);
}

console.log('chips: hints and the toast keep off what you can press');
