// The screens for the timer, the shut closet, the dark and the male flowers.
// Run: node Tools/prototype/build/nightscreens.test.mjs

import assert from 'node:assert/strict';

const node = () => ({ rel: '', href: '' });
globalThis.document = { createElement: node, head: { append() {} } };
const { default: dark, shade } = await import('../web/nights/dark.js');
delete globalThis.document; // the parts' screens need a real page: here they are left out
const { default: dial } = await import('../web/nights/dial.js');
const { default: males } = await import('../web/nights/males.js');
const { hidden } = await import('../web/malesscreen.js');
const { plantParts } = await import('../web/plantshape.js');
const { default: nights } = await import('../web/parts/nights.js');

const scene = (things = []) => ({ id: 'x', build: () => '', update() {}, things: () => things });
const view = (more = {}) => ({ clock: { day: 3, minute: 720 }, closet: { opened: true }, lamp: { on: true }, light: { switchOn: true, lit: true }, dial: null, pot: {}, ...more });

// The dark: a lamp lights the open closet, the room's light everything else.
const night = view({ light: { switchOn: false, lit: false } });
assert.equal(shade(night, 'closet'), 0, 'the lamp lights the open closet');
assert.ok(shade(night, 'table') > 0.5, 'and nothing else');
assert.ok(shade({ ...night, lamp: { on: false } }, 'closet') > 0.5, 'dark hours and no light: dark');
assert.ok(shade(view({ lamp: { on: false } }), 'closet') > 0, 'unlit lamp in a lit room: a little dim');
assert.equal(shade({ ...view(), light: undefined }, 'bed'), 0, 'a build without the switch never dims');

// The closet door and the switch are there once the rules have them.
const sent = [];
const app = { view: { light: { switchOn: true } }, page: {}, send: (line) => { sent.push(line); return { ok: true }; }, sound: { play() {} }, refuse() {}, draw() {}, game: {} };
const d = dark(app);
Object.assign(app.game, d.game);
const closet = d.scenes.closet(scene()).things({ view: view(), page: {} });
assert.equal(closet.at(-1).id, 'closet-shut');
closet.at(-1).onTap();
assert.deepEqual([sent.at(-1), app.page.shutOnce], ['closet shut', true]);
assert.equal(d.scenes.closet(scene()).things({ view: { ...view(), light: undefined }, page: {} }).length, 0);
const door = d.scenes.door(scene()).things({ view: view(), page: {} });
assert.equal(door.at(-1).verb, 'Light off');
door.at(-1).onTap();
assert.equal(sent.at(-1), 'switch off');
const bed = d.scenes.bed(scene([{ id: 'mattress', warning: null }]));
const late = view({ dial: { alwaysOn: false }, pot: { strain: 'RentParty' } });
assert.equal(bed.things({ view: late })[0].warning, 'The closet is still open');
assert.equal(bed.things({ view: view() })[0].warning, null);

// The timer hangs in the closet once it is owned.
const timer = dial(app).scenes.closet(scene());
assert.equal(timer.things({ view: view() }).length, 0, 'no timer, no dial');
assert.equal(timer.things({ view: view({ dial: { alwaysOn: true } }) })[0].id, 'timer');

// Male flowers: a thing to tap while there are some, six of them to find.
const flowers = males(app).scenes.closet(scene());
assert.equal(flowers.things({ view: view() }).length, 0);
assert.equal(flowers.things({ view: view({ pot: { maleFlowers: true } }) })[0].id, 'males');
for (let day = 1; day <= 14; day++) assert.equal(new Set(hidden(day).map((b) => b.i)).size, 6, `six places on day ${day}`);

// Two white hairs while the plant waits for its nights, and not once it flowers.
const plant = { planted: true, stage: 'Vegetative', size: 0.4, heightCm: 30 };
assert.ok(plantParts({ ...plant, waitingForNight: true }).males.some((m) => m.hairs));
assert.ok(!plantParts(plant).males.some((m) => m.hairs));
assert.ok(!plantParts({ ...plant, stage: 'Flowering', budFill: 0.3, waitingForNight: true }).males.some((m) => m.hairs));
// The way in: nothing is fetched until the rules have the timer, and then each place gets its own.
let fetched = 0;
let drawn;
const redrawn = new Promise((done) => { drawn = done; });
const way = nights({ ...app, game: {}, draw: () => drawn() }, () => {
  fetched += 1;
  globalThis.document = { createElement: node, head: { append() {} } };
  return import('../web/nights/all.js');
});
const front = way.scenes.door(scene([{ id: 'door' }]));
const root = { querySelector: () => null };
assert.match(front.build(), /data-part="switch".*data-part="veil-door"/, 'the switch is drawn under the dark');
front.update(root, { view: view({ dial: undefined }), page: {} });
assert.equal(fetched, 0, "today's rules fetch nothing");
front.update(root, { view: view({ door: { open: false } }), page: {} });
await redrawn;
assert.equal(fetched, 1);
assert.deepEqual(front.things({ view: view({ door: { open: false } }), page: {} }).map((t) => t.id), ['door', 'switch']);
console.log('nights: all good');
