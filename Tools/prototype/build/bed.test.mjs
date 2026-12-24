// The bed as rendered pictures (web/bedstage.js): the list and its pictures agree, what moves stands
// where the list says, the bed is tapped and warns as it did, its light still shows over a picture,
// and its stylesheet keeps the rules of a place. No browser needed, so it runs on the source folder
// as well as the built one. What it looks like takes a browser and eyes.
//
// Usage: node bed.test.mjs [web folder]

import assert from 'node:assert/strict';
import { existsSync, readdirSync, readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import test from 'node:test';
import { pathToFileURL } from 'node:url';
import { atFirstTouch } from './first-touch.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const read = (name) => readFileSync(`${folder}/${name}`, 'utf8');
const load = (name) => import(pathToFileURL(`${folder}/${name}`));

const { createBed } = await load('bed.js');
// The bed makes its box for the pictures only where there is a page, so it is made before the
// stand-in page below: all that stage.js needs to be read is somewhere to put its stylesheet.
let slept = 0;
const bed = createBed({ sleep: () => { slept += 1; } });
globalThis.document = { createElement: () => ({}), head: { appendChild: (link) => link.onload?.() } };
const { ROOM, hourOf, lifeAt } = await load('bedstage.js');
delete globalThis.document;

const HOURS = ['day', 'dusk', 'night'];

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

test('the room has a picture for every hour, as large as its list says', () => {
  const [, , wide, high] = ROOM.view;
  assert.deepEqual(ROOM.size, [wide * ROOM.per, high * ROOM.per], 'the size is the view at so many pixels to a unit');
  assert.deepEqual(Object.keys(ROOM.hours).sort(), [...HOURS].sort());
  assert.ok(ROOM.view[0] <= 0 && ROOM.view[1] <= 0 && ROOM.view[0] + wide >= 360 && ROOM.view[1] + high >= 580, 'the picture covers the place');
  for (const hour of HOURS) {
    const path = `${folder}/pictures/${ROOM.hours[hour]}`;
    assert.ok(existsSync(path), `the picture ${ROOM.hours[hour]} isn't in pictures/`);
    const bytes = readFileSync(path);
    if (!LFS.test(bytes.toString('latin1', 0, 60))) assert.deepEqual(webpSize(bytes), ROOM.size, `${ROOM.hours[hour]} and bed-room.js disagree about its size`);
  }
});

const within = ([x, y, w, h], [left, top, wide, high]) => w > 0 && h > 0 && x >= left && y >= top && x + w <= left + wide && y + h <= top + high;

test('the television is in a window seen through ours, and the headlights keep to the wall beside it', () => {
  assert.ok(within(ROOM.glass, ROOM.view), `our window ${ROOM.glass} is in the picture`);
  assert.ok(within(ROOM.tv, ROOM.glass), `the window across the street ${ROOM.tv} is seen through ours ${ROOM.glass}`);
  const at = lifeAt(ROOM);
  assert.deepEqual(at.tv, ROOM.tv);
  const [x, y, w, h] = at.sweep;
  assert.ok(x >= ROOM.glass[0] + ROOM.glass[2], 'the light starts beside the glass, not on it');
  assert.ok(y >= ROOM.glass[1], 'the light stays clear of the goal strip at the top');
  assert.ok(x >= 0 && within([x, y, w, h], ROOM.view), `the light starts on the screen: ${at.sweep}`);
});

test('the window\'s word says which picture shows', () => {
  assert.deepEqual(['day', 'orange', 'dark', 'something'].map(hourOf), ['day', 'dusk', 'night', 'night']);
});

// ---- What a tap does

function ui({ prompt = 'Sleep', coming = null, knocking = false, caller = null, daysUntil = 3, jar = 0, rent = 10000 } = {}) {
  return {
    view: { mattress: { prompt, coming, lit: false }, door: { knocking, caller }, rent: { daysUntil, cents: rent }, jar: { cents: jar }, clock: { window: 'day' } },
    rules: { tuning: { HoldSleepMs: 900 }, contacts: [{ row: 'Kai', displayName: 'Kai' }] },
    core: { moneyText: (cents) => `$${(cents / 100).toFixed(2)}`, clockText: () => '9:00 PM' },
  };
}

test('the mattress is held to sleep, where it always was, and warns of what you would miss', () => {
  const [thing, more] = bed.things(ui());
  assert.equal(more, undefined);
  assert.deepEqual([thing.id, thing.box, thing.mode, thing.holdMs, thing.verb, thing.warning], ['mattress', [10, 440, 312, 98], 'hold', 900, 'Sleep', null]);
  thing.onDone();
  assert.equal(slept, 1);
  const warning = (over) => bed.things(ui(over))[0].warning;
  assert.equal(bed.things(ui({ prompt: 'SleepUntilMorning' }))[0].verb, 'Sleep until morning');
  assert.equal(warning({ daysUntil: 0, jar: 4000, knocking: true }), "Rent is due. You're $60 short");
  assert.equal(warning({ caller: { customer: 'Kai' }, knocking: true }), 'Kai is still at the door');
  assert.equal(warning({ knocking: true }), 'Somebody is at the door');
  assert.equal(warning({ coming: { customer: 'Kai', visitMinute: 1260 } }), 'Kai is coming at 9:00 PM');
});

test('the drawing that stands in is one group, and the light over the mattress is not in it', () => {
  const svg = bed.build();
  assert.equal((svg.match(/<g\b/g) || []).length, (svg.match(/<\/g>/g) || []).length, 'every group is closed');
  const at = svg.indexOf('<g class="bd-drawn">');
  assert.ok(at >= 0, 'bed.js draws its stand-in in a group of its own');
  let depth = 0;
  let end = 0;
  for (const found of svg.slice(at).matchAll(/<g\b[^>]*?(\/?)>|<\/g>/g)) {
    if (found[0] === '</g>') depth -= 1;
    else if (!found[1]) depth += 1;
    if (!depth) { end = at + found.index; break; }
  }
  for (const part of ['wall', 'sky', 'light']) assert.ok(svg.indexOf(`data-part="${part}"`) > at && svg.indexOf(`data-part="${part}"`) < end, `${part} fades with the drawing`);
  assert.ok(svg.indexOf('data-part="beam"') > end, 'the light over the mattress stays when the drawing has gone');
});

test('the light over the mattress shows when the day is done, with or without pictures', () => {
  const parts = {};
  const root = { querySelector: (s) => (parts[s] ??= { innerHTML: '' }) };
  const state = ui();
  state.view.mattress.lit = true;
  bed.update(root, state);
  assert.match(parts['[data-part="beam"]'].innerHTML, /class="glow-pulse".*url\(#beam\)/);
  state.view.mattress.lit = false;
  bed.update(root, state);
  assert.equal(parts['[data-part="beam"]'].innerHTML, '');
  assert.match(read('bed.js'), /\[view\.mattress\.lit, stage\.shown\]/, 'it is drawn anew when the pictures have come');
});

// ---- Fetching, and the stylesheet

test('the pictures are fetched at the first touch, a click alone too', () => {
  const source = read('bed.js');
  assert.match(source, /import\('\.\/bedstage\.js'\)/);
  const touches = /const touches = \[([^\]]*)\];/.exec(source);
  assert.ok(touches, 'bed.js lists the events that fetch its stage in `touches`');
  for (const kind of ['pointerdown', 'keydown', 'click']) assert.ok(touches[1].includes(`'${kind}'`), `bed.js fetches its stage at the first ${kind}`);
  for (const name of ['bedstage.js', 'bed.css', 'pictures/bed-room.js']) assert.ok(atFirstTouch(name), `first-touch.mjs doesn't list ${name}`);
});

const css = read('bed.css').replace(/\/\*[\s\S]*?\*\//g, '');
const keyframes = [...css.matchAll(/@keyframes\s+([\w-]+)\s*\{((?:[^{}]*\{[^{}]*\})*)\s*\}/g)];

test('every name in bed.css is its own', () => {
  const HOOKS = ['stage', 'spot', 'calm']; // the shared ones it hangs its own names on
  const mine = [...css.replace(/url\([^)]*\)/g, '').matchAll(/\.([a-zA-Z_][\w-]*)/g)].map(([, name]) => name);
  for (const name of mine) assert.ok(name.startsWith('bd-') || HOOKS.includes(name), `.${name} could be a name of another screen`);
  for (const [, name] of keyframes) assert.ok(name.startsWith('bd-'), `@keyframes ${name}`);
  for (const file of readdirSync(folder).filter((name) => name.endsWith('.css') && name !== 'bed.css')) {
    const theirs = read(file).replace(/\/\*[\s\S]*?\*\//g, '');
    for (const name of mine) assert.ok(HOOKS.includes(name) || !new RegExp(`\\.${name}(?![\\w-])`).test(theirs), `.${name} is also in ${file}`);
    for (const [, name] of keyframes) assert.ok(!new RegExp(`@keyframes\\s+${name}(?![\\w-])`).test(theirs), `@keyframes ${name} is also in ${file}`);
  }
});

test('only transform and opacity ever move, and the fades take as long as the code waits', () => {
  assert.ok(keyframes.length >= 2, 'bed.css has its motions');
  for (const [, name, body] of keyframes) {
    for (const [, property] of body.matchAll(/([\w-]+)\s*:/g)) assert.ok(['opacity', 'transform'].includes(property), `@keyframes ${name} changes ${property}`);
  }
  for (const [, value] of css.matchAll(/\btransition:([^;}]+)/g)) {
    for (const one of value.replace(/\([^)]*\)/g, '').split(',')) assert.match(one.trim(), /^(none|opacity|transform)\b/, `transition: ${value}`);
  }
  const number = (file, name) => Number(new RegExp(`const ${name} = (\\d+);`).exec(read(file))[1]);
  assert.match(css, new RegExp(`\\.bd-drawn\\.bd-out \\{[^}]*transition: opacity ${number('bed.js', 'FADE_MS') / 1000}s`));
  assert.match(css, new RegExp(`\\.bd-tv \\{[^}]*transition: opacity ${number('bedstage.js', 'DUSK_MS') / 1000}s`));
});

test('nothing moves by day, and movement on Reduced, or on the phone, stops every motion', () => {
  const rules = [...css.matchAll(/([^{}]+)\{([^{}]*)\}/g)].map(([, selector, body]) => [selector.trim(), body]);
  const starts = rules.filter(([, body]) => /animation-name:\s*bd-/.test(body));
  assert.ok(starts.length >= 2, 'bed.css has its motions');
  const moving = new Set();
  for (const [selector] of starts) {
    for (const one of selector.split(',')) {
      assert.match(one, /\[data-hour="(dusk|night)"\]/, `${one.trim()} would move by day`);
      moving.add(one.trim().split(/\s+/).pop());
    }
  }
  const reduced = css.slice(css.indexOf('@media (prefers-reduced-motion: reduce)'));
  const calm = [...css.matchAll(/([^{}]*:root\.calm[^{}]*)\{\s*animation:\s*none;\s*\}/g)].map(([, names]) => names).join(',');
  for (const name of moving) {
    assert.ok(calm.includes(name), `${name} still moves with movement on Reduced`);
    assert.match(reduced, new RegExp(`\\${name}(?![\\w-])[^{}]*\\{\\s*animation: none;`), `${name} still moves on a phone set to reduce motion`);
  }
  // A bed that isn't on the screen rests: stage.css pauses everything on a stage that is away.
  assert.match(read('stage.css'), /\.stage\.away \*[^{}]*\{[^{}]*animation-play-state: paused !important;/);
  assert.match(read('bedstage.js'), /openStage\(node\)/);
});
