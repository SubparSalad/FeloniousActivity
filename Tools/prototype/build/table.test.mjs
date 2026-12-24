// The table as rendered pictures (web/tablestage.js): the lists and their pictures agree, every
// thing and every face the stage asks for is there at every hour, words are laid exactly on their
// faces, the plain choices (how full a tray looks, what is on the table) come out right, and its
// stylesheet keeps the rules of a place. No browser needed, so it runs on the source folder as well
// as the built one. What it looks like takes a browser and eyes.
//
// Usage: node table.test.mjs [web folder]

import assert from 'node:assert/strict';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import test from 'node:test';
import { pathToFileURL } from 'node:url';
import { atFirstTouch } from './first-touch.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const read = (name) => readFileSync(`${folder}/${name}`, 'utf8');
const load = (name) => import(pathToFileURL(`${folder}/${name}`));

const art = await load('art.js');
const { createTable } = await load('table.js');
// The table makes its box for the pictures only where there is a page, so it is made before the
// stand-in page below: all that stage.js needs to be read is somewhere to put its stylesheet.
const opened = [];
const table = createTable(Object.fromEntries(['open', 'openBud', 'pickUp'].map((name) => [name, (what) => opened.push([name, what])])));
globalThis.document = { createElement: () => ({}), head: { appendChild: (link) => link.onload?.() } };
const stage = await load('tablestage.js');
const { ROOM, THINGS, arrivals, departures, faceMatrix, faceSize, hourOf, jarLevel, labelLines, tableShows, trayLevel } = stage;

const HOURS = ['day', 'dusk', 'night'];
// What the stage asks each hour's sheet for, and the faces it writes on.
const NEEDED = ['note', 'can', 'baggies', 'baggie', 'tray-0', 'tray-1', 'tray-2', 'tray-3', 'tray-4', 'tray-5', 'jar-1', 'jar-2', 'jar-3', 'scale', 'scissors', 'phone', 'bag'];
const FACES = { scale: 'display', phone: 'screen', bag: 'label', baggies: 'label' };

// ---- Pictures

// A picture kept in Git LFS is a few lines of text until "git lfs pull" fetches it.
const LFS = /^version https:\/\/git-lfs\.github\.com\/spec\/v1\n/;
// How wide and high a WebP picture is, from its first bytes. Null when it can't be told.
function webpSize(bytes) {
  if (bytes.length < 30 || bytes.toString('latin1', 0, 4) !== 'RIFF' || bytes.toString('latin1', 8, 12) !== 'WEBP') return null;
  const kind = bytes.toString('latin1', 12, 16);
  if (kind === 'VP8X') return [1 + bytes.readUIntLE(24, 3), 1 + bytes.readUIntLE(27, 3)];
  if (kind === 'VP8 ') return [bytes.readUInt16LE(26) & 0x3fff, bytes.readUInt16LE(28) & 0x3fff];
  if (kind === 'VP8L') { const bits = bytes.readUInt32LE(21); return [1 + (bits & 0x3fff), 1 + ((bits >> 14) & 0x3fff)]; }
  return null;
}
function pictureIs(file, size, what) {
  const path = `${folder}/pictures/${file}`;
  assert.ok(existsSync(path), `${what}: the picture ${file} isn't in pictures/`);
  const bytes = readFileSync(path);
  if (LFS.test(bytes.toString('latin1', 0, 60))) return; // not fetched here: its list can't be checked against it
  assert.deepEqual(webpSize(bytes), size, `${what}: ${file} and its list disagree about its size`);
}

test('the room has a picture for every hour, as large as its list says', () => {
  const [, , wide, high] = ROOM.view;
  assert.deepEqual(ROOM.size, [wide * ROOM.per, high * ROOM.per], 'the size is the view at so many pixels to a unit');
  assert.deepEqual(Object.keys(ROOM.hours).sort(), [...HOURS].sort());
  assert.ok(ROOM.view[0] <= 0 && ROOM.view[1] <= 0 && ROOM.view[0] + wide >= 360 && ROOM.view[1] + high >= 580, 'the picture covers the place');
  for (const hour of HOURS) pictureIs(ROOM.hours[hour], ROOM.size, 'table-room.js');
});

test('every hour has its sheet of things, as large as its list says, with every part on it', () => {
  for (const hour of HOURS) {
    const sheet = THINGS[hour];
    pictureIs(sheet.file, sheet.size, `table-things-${hour}.js`);
    for (const [name, part] of Object.entries(sheet.parts)) {
      const [x, y] = part.at;
      const [wide, high] = part.size;
      assert.ok(x >= 0 && y >= 0 && x + wide <= sheet.size[0] && y + high <= sheet.size[1], `${hour}, ${name}: lies on the sheet`);
      assert.ok(part.per > 0 && part.stands.every(Number.isFinite), `${hour}, ${name}: says where it stands`);
    }
    for (const name of NEEDED) assert.ok(sheet.parts[name], `table-things-${hour}.js has no "${name}"`);
  }
});

test('every face the game writes on is there at every hour, on its own thing', () => {
  for (const hour of HOURS) {
    for (const [name, face] of Object.entries(FACES)) {
      const part = THINGS[hour].parts[name];
      const corners = part.faces?.[face];
      assert.ok(corners, `table-things-${hour}.js: ${name} has no face "${face}"`);
      assert.ok(corners.length === 4 && corners.flat().every(Number.isFinite), `${hour}, ${name}.${face}: four corners`);
      for (const [x, y] of corners) {
        assert.ok(x >= part.stands[0] - 1 && x <= part.stands[0] + part.size[0] / part.per + 1 && y >= part.stands[1] - 1 && y <= part.stands[1] + part.size[1] / part.per + 1,
          `${hour}, ${name}.${face}: the corner ${x}, ${y} is off its picture`);
      }
      // Top left first and round with the clock, or the words come out turned or mirrored.
      const [a, b, c, d] = corners;
      assert.ok(a[0] < b[0] && d[0] < c[0] && a[1] < d[1] && b[1] < c[1], `${hour}, ${name}.${face}: top left, top right, bottom right, bottom left`);
    }
  }
});

test('the stage asks for no part that isn\'t checked here', () => {
  const asked = [...read('tablestage.js').matchAll(/(?:part|face)\('([\w-]+)'/g)].map(([, name]) => name);
  assert.ok(asked.length >= 8, 'tablestage.js asks for its parts by name');
  for (const name of asked) assert.ok(NEEDED.includes(name), `tablestage.js asks for "${name}"`);
});

// ---- Words on faces

// Where a matrix3d, written as CSS writes it, puts a point of its box.
function lands(matrix, x, y) {
  const m = matrix.slice('matrix3d('.length, -1).split(',').map(Number);
  assert.equal(m.length, 16);
  const w = m[3] * x + m[7] * y + m[15];
  return [(m[0] * x + m[4] * y + m[12]) / w, (m[1] * x + m[5] * y + m[13]) / w];
}

test('words are laid exactly on a face, corner to corner, slanted or not', () => {
  const faces = [[[10, 20], [50, 20], [50, 35], [10, 35]], [[2, 0], [12, 0], [10, 6], [0, 6]]];
  for (const hour of HOURS) for (const [name, face] of Object.entries(FACES)) faces.push(THINGS[hour].parts[name].faces[face]);
  for (const corners of faces) {
    const [wide, high] = faceSize(corners).map((v) => v * 4);
    const matrix = faceMatrix(corners, wide, high);
    assert.doesNotMatch(matrix, /NaN|Infinity/);
    [[0, 0], [wide, 0], [wide, high], [0, high]].forEach(([x, y], i) => {
      const [px, py] = lands(matrix, x, y);
      assert.ok(Math.hypot(px - corners[i][0], py - corners[i][1]) < 0.01, `corner ${i} of ${JSON.stringify(corners)} lands at ${px}, ${py}`);
    });
  }
});

test('a name goes on a bag\'s label on the same lines as on the drawn bag', () => {
  for (const name of ['Kai', 'Fridge Note', 'Twelve chars', 'Rent Money Gold', 'Tray Sweepings of the Month', 'Unbrokenlongnamehere', '']) {
    const drawn = [...art.bag(name, 'an eighth').matchAll(/fill="#26221c" style="font-family: var\(--hand\)">([^<]*)</g)].map(([, line]) => line);
    assert.deepEqual(labelLines(name), drawn, `"${name}"`);
  }
});

// ---- Plain choices

test('a tray looks as full as the drawn one did: none, and then five steps of buds', () => {
  const buds = (grams) => (art.tray(grams).match(/<ellipse/g) || []).length;
  const most = [0, 5, 11, 18, 28, 34];
  const seen = new Set();
  for (let grams = 0; grams <= 40; grams += 0.05) {
    const level = trayLevel(grams);
    seen.add(level);
    const n = buds(grams);
    assert.ok(n <= most[level] && (level === 0 || n > most[level - 1]), `${grams.toFixed(2)} g is ${n} buds, and level ${level}`);
  }
  assert.deepEqual([...seen], [0, 1, 2, 3, 4, 5]);
  assert.equal(trayLevel(1000), 5);
});

test('the stash jar is a third full, two thirds or full', () => {
  for (const [grams, level] of [[0, 1], [0.1, 1], [2.6, 1], [2.7, 2], [5.3, 2], [5.4, 3], [8, 3], [50, 3]]) assert.equal(jarLevel(grams), level, `${grams} g`);
});

test('the window\'s word says which pictures show', () => {
  assert.deepEqual(['day', 'orange', 'dark', 'something'].map(hourOf), ['day', 'dusk', 'night', 'night']);
});

const tray = (key, grams, more = {}) => ({ key, grams, kind: 'harvest', where: 'table', story: null, ...more });
const bag = (number, product = 'Fridge Note', size = 'Eighth', grade = '') => ({ number, product, size, from: '', grade });
function ui({ trays = [], bags = [], page = {}, baggies = 100, lit = false, reading = 0, exact = false } = {}) {
  return {
    view: { trays, bags, scale: { reading, exact, baggies }, phone: { lit }, can: { weigh: '' } },
    page: { canAt: 'table', held: '', heldBag: 0, buzzing: false, nudge: '', wanted: '', ...page },
    rules: { packages: [{ row: 'Eighth', displayName: 'an eighth' }, { row: 'Quarter', displayName: 'a quarter' }] },
    timeText: '12:20 PM',
  };
}

test('an empty table shows the can, the scale and the phone, and nothing on the trays', () => {
  const shows = tableShows(ui({ baggies: 0 }));
  assert.deepEqual([shows.can, shows.baggie, shows.jar, shows.trays, shows.piles], [true, false, null, [], []]);
  assert.deepEqual(shows.scale, { text: '0.0', exact: false });
  assert.deepEqual(shows.phone, { lit: false, time: '12:20 PM', buzzing: false });
});

test('the can shows only where it stands, and not while you hold it', () => {
  assert.equal(tableShows(ui({ page: { canAt: 'closet' } })).can, false);
  assert.equal(tableShows(ui({ page: { held: 'can' } })).can, false);
  assert.equal(tableShows(ui({ page: { nudge: 'FirstWatering' } })).nudge, true);
});

test('the newest three trays show, the newest in front, and the jar apart from them', () => {
  const trays = [tray('Tray1', 5, { kind: 'stash', story: {} }), tray('Tray2', 1), tray('Tray3', 4, { story: {} }), tray('Tray4', 8), tray('Tray5', 30, { story: {} }), tray('Tray6', 9, { where: 'closet' })];
  const shows = tableShows(ui({ trays }));
  assert.deepEqual(shows.trays.map((t) => [t.key, t.back, t.level, t.story, ...t.move]), [['Tray3', 2, 2, true, -92, -24], ['Tray4', 1, 3, false, -46, -12], ['Tray5', 0, 5, true, 0, 0]]);
  assert.deepEqual(shows.jar, { level: 2, key: 'Tray1', story: true });
  assert.equal(tableShows(ui({ trays, page: { held: 'stash' } })).jar, null, 'the jar in your hand is not on the table');
});

test('bags that look alike share a pile of up to three, and the one you hold is not in it', () => {
  const bags = [bag(1), bag(2), bag(3), bag(4), bag(5), bag(6, 'Plumber\'s Choice', 'Quarter', 'Fine')];
  const shows = tableShows(ui({ bags }));
  assert.deepEqual(shows.piles.map((p) => [p.first, p.count, p.move, p.lines, p.size]), [[1, 3, 0, ['Fridge Note'], 'An eighth'], [6, 1, 52, ['Plumber\'s', 'Choice'], 'A quarter']]);
  assert.equal(tableShows(ui({ bags, page: { heldBag: 1 } })).piles[0].first, 2);
  const many = tableShows(ui({ bags: ['A', 'B', 'C', 'D', 'E'].map((name, i) => bag(i + 1, name)) }));
  assert.equal(many.piles.length, 5);
  assert.ok(many.piles.every((p, i, all) => i === 0 || p.move > all[i - 1].move), 'five piles stand side by side');
  assert.ok(170 + many.piles.at(-1).move + 25 <= 360, 'and the last one is still on the screen');
});

test('only what has just come onto the table settles into place', () => {
  const before = tableShows(ui({ trays: [tray('Tray2', 4)], bags: [bag(1)], page: { canAt: 'closet' } }));
  assert.deepEqual(arrivals(null, before), { can: false, jar: false, trays: new Set(), bags: new Map() }, 'nothing does at the first sight of it');
  const now = tableShows(ui({ trays: [tray('Tray1', 2, { kind: 'stash' }), tray('Tray2', 3), tray('Tray3', 4)], bags: [bag(1), bag(2), bag(3, 'Kai')] }));
  const came = arrivals(before, now);
  assert.deepEqual([came.can, came.jar, [...came.trays], [...came.bags.values()]], [true, true, ['Tray3'], [1, 0]]);
  const same = arrivals(now, now);
  assert.deepEqual([same.can, same.jar, same.trays.size, [...same.bags.values()]], [false, false, 0, [2, 1]]);
});

test('a pile a bag has left lifts its front bag off, and no other', () => {
  const bags = [bag(1), bag(2), bag(3, 'Kai'), ...[4, 5, 6, 7].map((n) => bag(n, 'Night'))];
  const before = tableShows(ui({ bags }));
  assert.equal(departures(null, before).size, 0, 'nothing leaves at the first sight of it');
  assert.equal(departures(before, before).size, 0, 'nothing leaves when nothing changed');
  const names = (now) => [...departures(before, now)].map((key) => JSON.parse(key)[0]).sort();
  assert.deepEqual(names(tableShows(ui({ bags, page: { heldBag: 1 } }))), ['Fridge Note'], 'one of two is picked up');
  assert.deepEqual(names(tableShows(ui({ bags, page: { heldBag: 3 } }))), ['Kai'], 'the only one is picked up');
  assert.deepEqual(names(tableShows(ui({ bags: bags.slice(0, -1) }))), ['Night'], 'one of more than three goes');
  assert.equal(departures(before, tableShows(ui({ bags: [...bags, bag(8, 'Kai')] }))).size, 0, 'a new bag is not one leaving');
});

test('everything you can tap on the table has a picture that sinks under the finger', () => {
  const state = ui({ trays: [tray('Tray1', 5, { kind: 'stash', story: {} }), tray('Tray2', 4, { story: {} }), tray('Tray3', 4)], bags: [bag(7), bag(8, 'Kai')] });
  const shows = tableShows(state);
  // The ids tablestage.js gives its boxes (data-touch), from what it shows.
  const boxes = ['note', 'phone', 'scale', ...(shows.can ? ['can'] : []), ...[...shows.trays, shows.jar].filter((t) => t?.story).map((t) => `look-${t.key}`), ...shows.piles.map((p) => `bag-${p.first}`)];
  assert.deepEqual(table.things(state).map((thing) => thing.id).sort(), boxes.sort());
  const source = read('tablestage.js');
  for (const id of ['note', 'can', 'scale', 'phone']) assert.match(source, new RegExp(`touch\\('${id}'\\)`), `no box for "${id}"`);
  assert.match(source, /dataset\.touch = `look-\$\{/);
  assert.match(source, /dataset\.touch = `bag-\$\{/);
});

// ---- Fetching, and the stylesheet

test('the pictures are fetched at the first touch, a click alone too', () => {
  const source = read('table.js');
  assert.match(source, /import\('\.\/tablestage\.js'\)/);
  const touches = /const touches = \[([^\]]*)\];/.exec(source);
  assert.ok(touches, 'table.js lists the events that fetch its stage in `touches`');
  for (const kind of ['pointerdown', 'keydown', 'click']) assert.ok(touches[1].includes(`'${kind}'`), `table.js fetches its stage at the first ${kind}`);
  for (const name of ['tablestage.js', 'table.css', 'pictures/table-room.js']) assert.ok(atFirstTouch(name), `first-touch.mjs doesn't list ${name}`);
});

const css = read('table.css').replace(/\/\*[\s\S]*?\*\//g, '');
const keyframes = [...css.matchAll(/@keyframes\s+([\w-]+)\s*\{((?:[^{}]*\{[^{}]*\})*)\s*\}/g)];

test('every name in table.css is its own', () => {
  const HOOKS = ['stage', 'spot', 'calm']; // the shared ones it hangs its own names on
  const mine = [...css.replace(/url\([^)]*\)/g, '').matchAll(/\.([a-zA-Z_][\w-]*)/g)].map(([, name]) => name);
  for (const name of mine) assert.ok(name.startsWith('tb-') || HOOKS.includes(name), `.${name} could be a name of another screen`);
  for (const file of readdirSync(folder).filter((name) => name.endsWith('.css') && name !== 'table.css')) {
    const theirs = read(file).replace(/\/\*[\s\S]*?\*\//g, '');
    for (const name of mine) assert.ok(HOOKS.includes(name) || !new RegExp(`\\.${name}(?![\\w-])`).test(theirs), `.${name} is also in ${file}`);
    for (const [, name] of keyframes) assert.ok(!new RegExp(`@keyframes\\s+${name}(?![\\w-])`).test(theirs), `@keyframes ${name} is also in ${file}`);
  }
});

test('only transform and opacity ever move, and the fade takes as long as table.js waits', () => {
  assert.ok(keyframes.length >= 4, 'table.css has its motions');
  for (const [, name, body] of keyframes) {
    for (const [, property] of body.matchAll(/([\w-]+)\s*:/g)) assert.ok(['opacity', 'transform'].includes(property), `@keyframes ${name} changes ${property}`);
  }
  for (const [, value] of css.matchAll(/\btransition:([^;}]+)/g)) {
    for (const one of value.replace(/\([^)]*\)/g, '').split(',')) assert.match(one.trim(), /^(none|opacity|transform)\b/, `transition: ${value}`);
  }
  const fade = Number(/const FADE_MS = (\d+);/.exec(read('table.js'))[1]);
  assert.match(css, new RegExp(`\\.tb-drawn\\.tb-out \\{[^}]*transition: opacity ${fade / 1000}s`));
});

test('movement on Reduced, or on the phone, stops every motion', () => {
  const moving = new Set([...css.matchAll(/([^{}]+)\{[^{}]*\banimation(?:-name)?:\s*tb-[^{}]*\}/g)].map(([, selector]) => selector.trim().split(/\s+/).pop().split(':')[0]));
  assert.ok(moving.size >= 4, 'table.css has its motions');
  const reduced = css.slice(css.indexOf('@media (prefers-reduced-motion: reduce)'));
  const calm = [...css.matchAll(/([^{}]*:root\.calm[^{}]*)\{\s*animation:\s*none;\s*\}/g)].map(([, names]) => names).join(',');
  for (const name of moving) {
    assert.ok(calm.includes(name), `${name} still moves with movement on Reduced`);
    assert.match(reduced, new RegExp(`\\${name}(?![\\w-])[^{}]*\\{\\s*animation: none;`), `${name} still moves on a phone set to reduce motion`);
  }
});
