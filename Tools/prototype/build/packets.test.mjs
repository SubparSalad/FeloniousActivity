// The second seed packet's screens: it hangs on the door's handle, and with two kinds the bar says
// which one is in your hand. Run: node Tools/prototype/build/packets.test.mjs

import assert from 'node:assert/strict';

globalThis.document = { createElement: () => ({}), head: { append() {} } };
const { default: packets } = await import('../web/nights/packets.js');

const kinds = [{ seed: 'ShortNotice', left: 2, can: '' }, { seed: 'RentParty', left: 2, can: '' }];
const sent = [];
const app = {
  view: { door: { open: false }, dial: null, packets: { atDoor: { seed: 'RentParty', seeds: 2 }, kinds }, pot: { soil: true, planted: false, seeds: 2 } },
  page: { held: '' },
  rules: { seeds: [{ seed: 'ShortNotice', displayName: 'Northern Lights Auto', flowersBy: 'age', blurb: 'a' }, { seed: 'RentParty', displayName: 'Maui Wowie', flowersBy: 'light', blurb: 'b' }] },
  send: (line) => { sent.push(line); return { ok: true }; },
  sound: { play() {} },
  screens: { trim: { forget() {} } },
  draw() {},
  game: {},
  refuse() {},
  toast() {},
};
const part = packets(app);
app.game = { ...part.game, done: (reply) => reply.ok };

const door = part.scenes.door({ build: () => '', update() {}, things: () => [] });
const hanging = door.things({ view: app.view });
assert.equal(hanging[0].id, 'packet', 'the packet hangs on the handle');
hanging[0].onTap();
assert.deepEqual(sent, ['packet'], 'and is taken in');
assert.equal(door.things({ view: { ...app.view, dial: undefined } }).length, 0, 'not before the rules have the timer');
assert.equal(door.things({ view: { ...app.view, packets: { atDoor: null, kinds } } }).length, 0, 'gone once it is in');

assert.equal(part.hand(), null, 'nothing in the hand, nothing in the bar');
app.page.held = 'seeds';
assert.match(part.hand().html, /Northern Lights Auto[\s\S]*Maui Wowie/, 'both packets to read');
part.acts.kind({ dataset: { kind: 'RentParty' } });
assert.match(part.hand().html, /data-kind="RentParty" aria-pressed="true"/);

const closet = part.scenes.closet({ things: () => [{ id: 'pot', potKey: 'Pot1', reason: '' }, { id: 'seeds', reason: 'No seeds left' }] });
const things = closet.things({ view: app.view, page: app.page });
assert.equal(things[1].reason, '', 'the packet can be picked up while any kind has seeds');
things[0].onTap();
assert.equal(sent.at(-1), 'seed RentParty', 'the chosen kind goes in the pot');
assert.equal(app.page.held, '', 'and the hand is empty');

// Planting the last seed of all: the bar is drawn once more before the hand is emptied.
app.page.held = 'seeds';
app.view = { ...app.view, packets: { atDoor: null, kinds: kinds.map((k) => ({ ...k, left: 0 })) } };
assert.equal(part.hand(), null);

// Without a second packet in the run (version one) nothing changes.
const plain = packets({ ...app, view: { door: { open: false }, pot: { seeds: 3 } }, page: { held: 'seeds' } });
assert.equal(plain.hand(), null);
console.log('seed packets: all good');
