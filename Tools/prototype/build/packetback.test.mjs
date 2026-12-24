// The back of the seed packet: the Read chip by the packet, and what is printed there.
// Run: node Tools/prototype/build/packetback.test.mjs

import assert from 'node:assert/strict';

globalThis.document = { createElement: () => ({}), head: { append() {} } };
const { default: packetback, packetBack, packetsHeld } = await import('../web/parts/packetback.js');
// The screen itself needs a real page: the part makes one, so it gets the least of one here.
globalThis.document.createElement = () => ({ querySelector: () => ({ addEventListener() {} }) });

const rules = { seeds: [
  { seed: 'ShortNotice', displayName: 'Northern Lights Auto', flowersBy: 'age', lineage: 'Northern Lights x an autoflower', peopleReport: 'Sleepy, relaxed, hungry', blurb: 'The old pine-scented classic.' },
  { seed: 'RentParty', displayName: 'Maui Wowie', flowersBy: 'light', lineage: 'Hawaiian x unknown', peopleReport: 'Energetic, uplifted, happy', blurb: 'A tall Hawaiian <from> the 1970s.' },
] };
const view = (more = {}) => ({ closet: { opened: true }, pot: { soil: true, seeds: 3 }, ...more });

// Before there is a second packet, the pot counts the only packet's seeds.
assert.deepEqual(packetsHeld(view(), rules).map((p) => [p.words.seed, p.left]), [['ShortNotice', 3]]);
// After it is in, every kind the run has had, in the run's order; one with no words is left out.
const two = view({ packets: { kinds: [{ seed: 'ShortNotice', left: 0 }, { seed: 'RentParty', left: 2 }, { seed: 'OwnCross', left: 1 }] } });
assert.deepEqual(packetsHeld(two, rules).map((p) => [p.words.seed, p.left]), [['ShortNotice', 0], ['RentParty', 2]]);

const [quick, big] = packetsHeld(two, rules).map(packetBack);
assert.match(quick, /Northern Lights Auto[\s\S]*Northern Lights × an autoflower[\s\S]*By age, on its own[\s\S]*The old pine-scented classic\.[\s\S]*No seeds left/);
assert.match(big, /Maui Wowie[\s\S]*Hawaiian × unknown[\s\S]*When the nights get long[\s\S]*&lt;from&gt;[\s\S]*2 seeds left/);
assert.match(packetBack({ words: rules.seeds[0], left: 1 }), /1 seed left/);
// No drug effects anywhere.
for (const card of [quick, big]) assert.doesNotMatch(card, /Sleepy|relaxed|hungry|Energetic|uplifted|happy/);

const opened = [];
const app = { rules, game: { open: (name) => opened.push(name), close() {} }, sound: { play() {} } };
const closet = packetback(app).scenes.closet({ things: () => [{ id: 'seeds' }, { id: 'closet-shut' }] });
const ids = (v, page = {}) => closet.things({ view: v, page }).map((thing) => thing.id);

assert.deepEqual(ids(view()), ['seeds', 'closet-shut', 'packet-back'], 'last, so the tall shut target doesn\'t take its taps');
const read = closet.things({ view: view(), page: {} }).at(-1);
assert.equal(read.verb, 'Read');
read.onTap();
assert.deepEqual(opened, ['packetback']);
assert.equal(ids(view({ pot: { soil: true, planted: true, seeds: 0 } })).at(-1), 'packet-back', 'still readable once planted or used up');

const absent = (v, page, why) => assert.ok(!ids(v, page).includes('packet-back'), why);
absent(view({ closet: { opened: false } }), {}, 'the closet is shut');
absent(view({ pot: { soil: false, seeds: 3 } }), {}, 'the soil bag\'s chip has that spot');
absent(view({ pot: { soil: true, maleFlowers: true, seeds: 2 } }), {}, 'male flowers can\'t wait');
absent(view(), { held: 'seeds' }, 'the packet is in your hand');
absent(view(), { pouring: true }, 'not while pouring');
console.log('the back of the seed packet: all good');
